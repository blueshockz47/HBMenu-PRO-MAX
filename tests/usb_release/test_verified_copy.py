"""Exercise a companion copied over MTP before the real file."""
import hashlib
import pathlib
import subprocess
import tempfile
import os
import mtp_test as m
from test_scale_cloud import send_command, response

def make_manifest(size,h):
    return f"NS2USB-VERIFY-1\n{size}\n{h}\n".encode()

with tempfile.TemporaryDirectory() as root:
    with tempfile.TemporaryFile() as logs:
        dest=pathlib.Path(root)
        p=subprocess.Popen([m.BIN,root],stdin=subprocess.PIPE,stdout=subprocess.PIPE,
            stderr=logs,env=dict(os.environ,MTP_MPS=str(m.MPS)))
        h=m.Host(m.PipePair(p))
        store=(m.STORAGE,0xffffffff)
        payload=b"upload payload!"*10000
        digest=hashlib.sha256(payload).hexdigest()
        assert h.op(0x1002,(1,))[0]==m.OK
        for name, manifest, reported, offered, rc in (
            ("good",make_manifest(len(payload),digest),0xffffffff,payload,m.OK),
            ("bad-sha",make_manifest(len(payload),"0"*64),0xffffffff,payload,0x2002),
            ("bad-format",b"not a manifest\n",0xffffffff,payload,0x2002),
            ("size-conflict",make_manifest(len(payload)+1,digest),len(payload),payload,0x2002),
            ("short",make_manifest(len(payload),digest),0xffffffff,payload[:-1],0x2007),
        ):
            assert h.op(0x100C,store,data_out=m.object_info(name+".ns2verify",len(manifest)))[0]==m.OK
            assert h.op(0x100D,data_out=manifest)[0]==m.OK
            assert h.op(0x100C,store,data_out=m.object_info(name,reported))[0]==m.OK
            send_command(h,len(payload)+12)
            h.out_transfer(offered)
            response(h,rc)
            assert (dest/name).exists()==(rc==m.OK), name
            assert not list(dest.glob(".ns2usb-*.part")), name
        assert (dest/"good").read_bytes()==payload
        assert h.op(0x100C,store,data_out=m.object_info("good",0xffffffff))[0]==0x200f
        p.stdin.close()
        assert p.wait(timeout=10)==0, os.pread(logs.fileno(),10000,0)
        print("PASS: MTP companion copied first, exact SHA, bad hash, invalid manifest, conflicting size, short copy, no overwrite")
