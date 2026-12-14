from ftplib import FTP,error_perm
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib,io,os,subprocess,sys,time

with TemporaryDirectory() as work:
    child=subprocess.Popen([os.path.abspath(sys.argv[1])],cwd=work)
    path=work+"/fixture.bin"
    try:
        for i in range(50):
            try:
                f=FTP();f.connect("127.0.0.1",5000,timeout=4);break
            except OSError:
                if child.poll() is not None: raise RuntimeError("loopback FTP process stopped")
                time.sleep(.04)
        else: raise RuntimeError("loopback FTP never became ready")
        with f:
            def denied(command,code):
                try:f.sendcmd(command)
                except error_perm as e:assert str(e).startswith(code),str(e)
                else:raise AssertionError(command+" should be denied")
            denied("PWD","530")
            assert f.sendcmd("USER hbmenu").startswith("331")
            denied("PASS incorrect","530")
            assert f.login("hbmenu","fixture-only-password").startswith("230")
            denied("PORT","502")
            value=bytes(range(256))*14321
            f.storbinary("STOR "+path,io.BytesIO(value))
            downloaded=io.BytesIO()
            f.retrbinary("RETR "+path,downloaded.write)
            assert Path(path).read_bytes()==downloaded.getvalue()==value
            print("PASS: session credentials, pre-login cleanup, passive upload/download SHA-256",hashlib.sha256(value).hexdigest())
            f.quit()
    finally:
        if child.poll() is None:child.terminate()
        assert child.wait(timeout=8)==0
