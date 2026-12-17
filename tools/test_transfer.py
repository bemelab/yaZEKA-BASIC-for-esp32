"""Exercise the real C++ console without opening a serial device."""
from pathlib import Path
import subprocess
import sys
import transfer as t


class Bridge:
    def __init__(self, child):
        self.child = child
        self.corrupt = True
        self.lose = True

    def write(self, line):
        if line.startswith(b"@") and self.corrupt:
            line = line[:-1] + b"X\r"
            self.corrupt = False
        elif line.startswith(b"@") and self.lose:
            self.lose = False
            assert t.request(self, line[:-1]).startswith(b"ACK ")
            self.pending = True
            return
        self.child.stdin.write(line[:-1] + b"\n")
        self.child.stdin.flush()

    def readline(self):
        if getattr(self, "pending", False):
            self.pending = False
            self.lost = True
            return b""
        return self.child.stdout.readline()


with subprocess.Popen([sys.argv[1]], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as child:
    try:
        device = Bridge(child)
        t.expect(device, b"ECHO OFF", b"ECHO OFF\nECHO OFF")
        for file in sys.argv[2:]:
            source = t.canonical(Path(file).read_bytes())
            t.upload(device, source)
            assert t.download(device) == source
            print(file, len(source.splitlines()), t.crc(source))
        assert device.lost
        t.expect(device, b"ECHO ON", b"ECHO ON")
    finally:
        child.stdin.close()
