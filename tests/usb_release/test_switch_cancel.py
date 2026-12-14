"""Exercise the same cancellation request used by the Switch Y button."""
import os
import pathlib
import select
import signal
import struct
import subprocess
import tempfile
import time

import mtp_test as m


def wait_until(check, why, timeout=5):
    deadline = time.monotonic() + timeout
    while not check():
        assert time.monotonic() < deadline, why
        time.sleep(0.01)


def reserve(h, name, size):
    prop = struct.pack("<IHH", 0, 0xDC07, 0xFFFF) + m.mtp_str(name)
    return h.op(0x9808, (m.STORAGE, 0xffffffff, 0x3000, size >> 32, size & 0xffffffff),
                data_out=struct.pack("<I", 1) + prop)[0]


def run(direction):
    with tempfile.TemporaryDirectory() as work, tempfile.TemporaryFile() as logs:
        dest = pathlib.Path(work)
        source = dest / "download.bin"
        if direction == "download":
            with source.open("wb") as f:
                f.truncate(128 << 20)
        p = subprocess.Popen([m.BIN, work], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                             stderr=logs, env=dict(os.environ, MTP_MPS=str(m.MPS), ZILLA_USB_TEST_EJECT="1"))
        try:
            h = m.Host(m.PipePair(p))
            assert h.op(0x1002, (1,))[0] == m.OK
            # Idle cancellation must not arm or affect the next transfer.
            p.send_signal(signal.SIGUSR2)
            assert h.op(0x1004, expect_data=True)[0] == m.OK
            if direction == "download":
                rc, _, data = h.op(0x1007, (m.STORAGE, 0, 0xffffffff), expect_data=True)
                assert rc == m.OK
                handle, = m.P(data).arr32()
                h.tid += 1
                h.out_transfer(struct.pack("<IHHII", 16, m.CMD, 0x1009, h.tid, handle))
                frame, = struct.unpack("<I", h._recvn(4))
                payload = h._recvn(frame)
                assert struct.unpack_from("<IHHI", payload)[1:] == (m.DATA, 0x1009, h.tid)
            else:
                size = (128 << 20) if direction == "known" else (6 << 30) + 77
                if direction == "known":
                    assert reserve(h, "interrupted.bin", size) == m.OK
                else:
                    assert h.op(0x100c, (m.STORAGE, 0xffffffff),
                                data_out=m.object_info("interrupted.bin", size))[0] == m.OK
                h.tid += 1
                h.out_transfer(struct.pack("<IHHI", 12, m.CMD, 0x100d, h.tid))
                h.out_transfer(struct.pack("<IHHI", (size + 12) & 0xffffffff, m.DATA, 0x100d, h.tid))
                for _ in range(3):
                    h.out_transfer(b"x" * (8 << 20))
                if direction == "known":
                    def worked():
                        for path in dest.glob("*.part"):
                            with path.open("rb") as f:
                                f.seek((24 << 20) - 1)
                                if f.read(1) == b"x":
                                    return True
                        return False
                    wait_until(worked, "no SD writes reached staging")
                else:
                    # After the framed bytes were consumed, no payload is written.
                    time.sleep(.15)
                    assert all(f.stat().st_size == 0 for f in dest.glob("*.part"))
            p.send_signal(signal.SIGUSR1)
            wait_until(lambda: b"EJECT: busy" in os.pread(logs.fileno(), 65536, 0),
                       "eject accepted before transfer cleanup")
            p.send_signal(signal.SIGUSR2)
            wait_until(lambda: b"TEST: connection reset" in os.pread(logs.fileno(), 65536, 0),
                       "Y did not abort and reset USB promptly", timeout=3)
            assert not list(dest.glob("*.part")) and not (dest / "interrupted.bin").exists()
            if direction == "download":
                assert source.stat().st_size == 128 << 20
                # A physical reset drops pending device-to-host bytes. Our
                # anonymous pipe stays open, so discard that simulated tail.
                fd = p.stdout.fileno()
                while select.select([fd], [], [], 0)[0]:
                    assert os.read(fd, 65536)
            h = m.Host(m.PipePair(p))
            assert h.op(0x1002, (1,))[0] == m.OK
            data = b"New transfer after Y."
            assert reserve(h, "retry.bin", len(data)) == m.OK
            assert h.op(0x100d, data_out=data)[0] == m.OK
            assert (dest / "retry.bin").read_bytes() == data
        finally:
            p.stdin.close()
            assert p.wait(timeout=10) == 0, os.pread(logs.fileno(), 65536, 0)
        log = os.pread(logs.fileno(), 65536, 0)
        assert b"Cancelled on Switch; reconnecting USB" in log, log
        assert log.count(b"LEASE: claim") == 2 and log.count(b"LEASE: release") == 2, log
    print(f"PASS Y cancellation: {direction}, no partial published, USB recovers", flush=True)


for case in ("known", "unknown", "download"):
    run(case)
