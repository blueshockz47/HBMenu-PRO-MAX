"""Large-file upload, flush gate and streaming MTP readback on the host USB pipe."""
import hashlib
import os
import pathlib
import select
import struct
import subprocess
import tempfile
import time

import mtp_test as m
OP = 0x100d

def wait_log(logs, needle):
    deadline = time.monotonic() + 10
    while needle not in os.pread(logs.fileno(), 65536, 0):
        assert time.monotonic() < deadline, os.pread(logs.fileno(), 65536, 0)
        time.sleep(0.01)

def reserve(h, name, size):
    prop = struct.pack('<IHH', 0, 0xdc07, 0xffff) + m.mtp_str(name)
    code, par, _ = h.op(0x9808, (m.STORAGE, 0xffffffff, 0x3000, size >> 32, size & 0xffffffff),
                        data_out=struct.pack('<I', 1) + prop)
    assert code == m.OK and len(par) == 3 and par[:2] == [m.STORAGE, 0xffffffff]
    return par[2]

def send_command(h, length, wrong_tid=False):
    h.tid += 1
    h.out_transfer(struct.pack('<IHHI', 12, m.CMD, OP, h.tid))
    h.out_transfer(struct.pack('<IHHI', length, m.DATA, OP, h.tid + wrong_tid))

def response(h, code):
    assert struct.unpack('<IHHI', h.in_transfer()) == (12, m.RESP, code, h.tid)

CHUNK = 8 << 20

def blocks(size, gib):
    block=bytearray(CHUNK)
    for index in range((size+CHUNK-1)//CHUNK):
        struct.pack_into("<QQQ",block,0,index,gib,0xbeef00000+index)
        off=((index*117) % (CHUNK-4096))+64
        witness=hashlib.sha256(struct.pack("<QQ",gib,index)).digest()
        block[off:off+32]=witness
        block[-32:]=witness[::-1]
        yield block[:min(CHUNK,size-index*CHUNK)]
        block[off:off+32]=bytes(32)

def check_mtp_readback(h, handle, size, expected):
    # libmtp discovers the full download length from the 64-bit ObjectSize.
    code, _, data = h.op(0x9803, (handle, 0xdc04), expect_data=True)
    assert code == m.OK and struct.unpack("<Q", data)[0] == size
    h.tid += 1
    h.out_transfer(struct.pack("<IHHII", 16, m.CMD, 0x1009, h.tid, handle))
    length, = struct.unpack("<I", h._recvn(4))
    assert length >= 12
    assert struct.unpack("<IHHI", h._recvn(12)) == (0xffffffff, m.DATA, 0x1009, h.tid)
    length -= 12
    got = hashlib.sha256()
    count = 0
    while True:
        got.update(h._recvn(length))
        count += length
        # The first frame also contains the 12-byte MTP header.
        if (count + 12) % m.MPS or length == 0:
            break
        length, = struct.unpack("<I", h._recvn(4))
    response(h, m.OK)
    assert count == size and got.hexdigest() == expected
    print(f"PASS MTP GetObject readback: {count:,} bytes, SHA-256={expected}", flush=True)

def test_case(gib, header, test_retry, size_override=None, companion=False, readback=False):
    size = size_override if size_override else gib << 30
    with tempfile.TemporaryDirectory() as work, tempfile.TemporaryFile() as logs:
        dest = pathlib.Path(work)/"sd"
        dest.mkdir()
        final = dest/f"scale-{gib}.bin"
        gate = pathlib.Path(work)/"allow-flush"
        p = subprocess.Popen([m.BIN, str(dest)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=logs, env=dict(os.environ,MTP_MPS=str(m.MPS),NS2USB_SCALE_FLUSH_GATE=str(gate)))
        try:
            h=m.Host(m.PipePair(p))
            code, _, data = h.op(0x1001, expect_data=True)
            assert code == m.OK
            info = m.P(data)
            info.u16(); info.u32(); info.u16()
            descriptor = info.str()
            info.u16()
            # Upstream libmtp disables SendObjectPropList when the advertised
            # vendor extension is android.com; otherwise it selects 0x9808.
            assert "android.com" not in descriptor and 0x9808 in info.arr16()
            assert h.op(0x1002,(1,))[0] == m.OK
            if test_retry:
                reserve(h,final.name,size)
                send_command(h,header)
                # Same ~300 MiB boundary as the reported symptom, this time
                # with a 20 GiB declared size and the identical retry name.
                for _ in range(37):
                    h.out_transfer(bytes(CHUNK))
                h.out_transfer(bytes(4 << 20) + b"END")
                response(h,0x2007)
                assert not list(dest.iterdir()), "incomplete upload left staging or final file"
                print("PASS 20 GiB declared / 300 MiB+3 sent: IncompleteTransfer, no partial, same-name retry",flush=True)
            expected=hashlib.sha256()
            if companion:
                for block in blocks(size,gib):
                    expected.update(block)
                sidecar=final.with_name(final.name+".ns2verify")
                sidecar.write_text(f"NS2USB-VERIFY-1\n{size}\n{expected.hexdigest()}\n",encoding="ascii")
                assert h.op(0x100c,(m.STORAGE,0xffffffff),
                    data_out=m.object_info(final.name,0xffffffff))[0]==m.OK
            else:
                handle = reserve(h,final.name,size)
            send_command(h,header)
            started=time.monotonic()
            for block in blocks(size,gib):
                if not companion:
                    expected.update(block)
                h.out_transfer(block)
            wait_log(logs, f"SCALE: finalizing=1 received={size} written={size}".encode())
            assert not final.exists(), "file published before fsync"
            assert not select.select([p.stdout],[],[],0.2)[0], "early MTP response before flush"
            gate.touch()
            response(h,m.OK)
            ended=time.monotonic()
            assert final.stat().st_size==size
            with final.open("rb") as f:
                got=hashlib.file_digest(f,"sha256").hexdigest()
            assert got==expected.hexdigest(), (got,expected.hexdigest())
            assert set(dest.iterdir())==({final,sidecar} if companion else {final}), "unexpected extra file or staging file"
            if readback:
                assert not companion
                check_mtp_readback(h, handle, size, got)
            print(f"PASS {size/(1<<30):g} GiB ({size:,} bytes) header=0x{header:08x}, RC_OK after flush, exact SHA-256={got}, host test {ended-started:.1f}s",flush=True)
        finally:
            gate.touch(exist_ok=True)
            p.stdin.close()
            assert p.wait(timeout=15)==0, os.pread(logs.fileno(),65536,0)

def test_wrapped_without_metadata():
    with tempfile.TemporaryDirectory() as work, tempfile.TemporaryFile() as logs:
        dest=pathlib.Path(work)
        p=subprocess.Popen([m.BIN, str(dest)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=logs, env=dict(os.environ,MTP_MPS=str(m.MPS)))
        try:
            h=m.Host(m.PipePair(p))
            assert h.op(0x1002,(1,))[0] == m.OK
            assert h.op(0x100c,(m.STORAGE,0xffffffff),
                data_out=m.object_info('unknown-wrap.bin',0xffffffff))[0]==m.OK
            # Next data container has a finite but ambiguous 32-bit value.
            data=b'' * (1<<20) + b'end'
            send_command(h,len(data)+12)
            h.out_transfer(data)
            response(h,0x2007)
            assert not list(dest.iterdir())
            assert h.op(0x1004, expect_data=True)[0]==m.OK
            print('PASS: finite data header without exact metadata is not published')
        finally:
            p.stdin.close()
            assert p.wait(timeout=15)==0

if __name__=="__main__":
    test_wrapped_without_metadata()
    test_case(8,12,False,readback=True)
