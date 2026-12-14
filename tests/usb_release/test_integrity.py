"""Exercise real MTP staging, transport responses and delayed/faulted storage."""
import hashlib
import os
import pathlib
import select
import struct
import subprocess
import tempfile

import mtp_test as m


def reserve(h, name, size):
    p = struct.pack("<IIHH", 1, 0, 0xdc07, 0xffff) + m.mtp_str(name)
    return h.op(0x9808, (m.STORAGE, 0xffffffff, 0x3000, size >> 32, size & 0xffffffff), data_out=p)[0]


def send(h, length, chunks, tid_offset=0):
    h.tid += 1
    h.out_transfer(struct.pack("<IHHI", 12, m.CMD, 0x100d, h.tid))
    h.out_transfer(struct.pack("<IHHI", length, m.DATA, 0x100d, h.tid + tid_offset))
    for chunk in chunks:
        h.out_transfer(chunk)


def reply(h):
    ln, typ, code, tid = struct.unpack("<IHHI", h.in_transfer())
    assert (ln, typ, tid) == (12, m.RESP, h.tid)
    return code


def case(mode):
    with tempfile.TemporaryDirectory() as work:
        root = pathlib.Path(work) / "sd"
        root.mkdir()
        release = pathlib.Path(work) / "release"
        env = dict(os.environ, MTP_MPS=str(m.MPS), MTP_TEST_FAULT=mode, MTP_TEST_RELEASE=str(release))
        p = subprocess.Popen([m.BIN, root], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, env=env)
        h = m.Host(m.PipePair(p))
        try:
            assert h.op(0x1002, (1,))[0] == m.OK
            name = "fixture.bin"
            if mode == "sparse":
                chunk = b"A" + bytes((8 << 20) - 2) + b"Z"
                rep = (1 << 32) // len(chunk) + 2
                size = len(chunk) * rep
                assert reserve(h, name, size) == m.OK
                send(h, 11, (chunk for _ in range(rep)))
                assert reply(h) == m.OK
                target = root / name
                assert target.stat().st_size == size
                with target.open("rb") as fd:
                    for offset, token in ((0,b"A"),((1<<32)-1,b"Z"),(1<<32,b"A"),(size-1,b"Z")):
                        fd.seek(offset)
                        assert fd.read(1) == token
                return

            chunks = [bytes([i + 1]) * (8 << 20) for i in range(7)] if mode == "delay" else [b"payload" * 1001]
            size = sum(map(len,chunks))
            assert reserve(h, name, size) == m.OK
            if mode == "excess":
                send(h, 12 + size, [chunks[0] + b"extra"])
                assert select.select([p.stderr], [], [], 5)[0]
                assert b"connection reset" in p.stderr.readline()
                assert h.op(0x1002, (1,))[0] == m.OK
            elif mode == "short":
                send(h, 12 + size, [chunks[0][:-7]])
                assert reply(h) == 0x2007
            elif mode == "mismatch":
                send(h, 12 + size - 7, [chunks[0][:-7]])
                assert reply(h) == 0x2007
            elif mode == "wrong_tid":
                send(h, 12 + size, (), tid_offset=1)
                assert select.select([p.stderr], [], [], 5)[0]
                assert b"connection reset" in p.stderr.readline()
                assert h.op(0x1002, (1,))[0] == m.OK
            else:
                send(h, 12 + size, chunks)
                if mode == "delay":
                    assert select.select([p.stderr], [], [], 15)[0]
                    assert b"waiting for flush release" in p.stderr.readline()
                    assert not (root / name).exists()
                    assert not select.select([p.stdout], [], [], 0.15)[0]
                    release.touch()
                assert reply(h) == {"delay": m.OK, "write": 0x200c, "flush": 0x2002,
                                    "close": 0x2002, "size": 0x2002, "publish": 0x200c}[mode]
            if mode == "delay":
                expected = hashlib.sha256()
                for block in chunks:
                    expected.update(block)
                with (root/name).open("rb") as fd:
                    assert hashlib.file_digest(fd,"sha256").digest() == expected.digest()
            else:
                assert not list(root.iterdir()), (mode, list(root.iterdir()))
                assert h.op(0x1004, expect_data=True)[0] == m.OK
        finally:
            release.touch(exist_ok=True)
            p.stdin.close()
            assert p.wait(timeout=10) == 0, p.stderr.read().decode()
        assert not list(root.glob("*.part"))


for mode in ("delay","write","flush","close","size","publish","excess","short","mismatch","wrong_tid","sparse"):
    case(mode)
    print("PASS:", mode, flush=True)
