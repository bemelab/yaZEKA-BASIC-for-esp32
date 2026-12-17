"""Tests against a Windows YAZEKA_AUTH serial bridge using its public fixture."""
import subprocess
import sys
import transfer as t


class Wire:
    def __init__(self, child):
        self.child = child

    def write(self, row):
        self.last = row[:-1]
        self.child.stdin.write(self.last+b"\n")
        self.child.stdin.flush()

    def readline(self):
        return self.child.stdout.readline()


def run(mode):
    with subprocess.Popen([sys.argv[1]], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as proc:
        try:
            port = Wire(proc)
            for line in [b"LIST", b"10 END", b"PRINT 7", b"UPLOAD BEGIN 00000000"]:
                t.expect(port,line,b"AUTH REQUIRED")
            if mode == "wrong":
                try:
                    t.Authenticated(port,bytes(32))
                except RuntimeError:
                    t.expect(port,b"AUTH STATUS",b"AUTH ON LOCKED")
                    print("PASS wrong")
                    return
                raise AssertionError("Invalid key accepted")
            auth = t.Authenticated(port,bytes([1])+bytes(31))
            data = b"10 PRINT 1\n20 END\n"
            t.upload(auth,data)
            t.expect(auth,b"VERIFY "+t.crc(data),b"VERIFIED "+t.crc(data))
            packet = port.last
            if mode == "replay":
                t.expect(port,packet,b"AUTH REQUIRED")
            elif mode == "tamper":
                port.write = lambda row: Wire.write(port,row[:-5]+b"LIST\r")
                t.expect(auth,b"SIZE",b"AUTH REQUIRED")
                del port.write
                t.expect(port,b"AUTH STATUS",b"AUTH ON LOCKED")
            else:
                t.expect(auth,b"LOGOUT",b"LOCKED")
                t.expect(port,b"LIST",b"AUTH REQUIRED")
                other = t.Authenticated(port,auth.key)
                assert other.nonce != auth.nonce
                assert t.download(other)==data
            print("PASS",mode)
        finally:
            proc.stdin.close()


for case in ("wrong","replay","tamper","logout"):
    run(case)
