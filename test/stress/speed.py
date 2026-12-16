"""Time checked BASIC loops on an idle ESP32. NEW clears variables."""
import sys
import time
from pathlib import Path
import serial


def benchmark(device, repeat=1, selected=()):
    def send(text):
        device.write((text+"\r").encode("ascii"))

    def read(timeout=6):
        end = time.monotonic()+timeout
        while time.monotonic() < end:
            data = device.readline()
            if data:
                return data.decode("ascii").rstrip("\r\n")
        raise TimeoutError("No board reply")

    def expect(wanted, timeout=6):
        actual = read(timeout)
        if actual != wanted:
            raise RuntimeError(f"Expected {wanted!r}, received {actual!r}")

    def cmd(text, result=None):
        send(text)
        expect(text)
        if result is not None:
            expect(result)
        expect("Ready.")

    def store(text):
        cmd(text, text)

    cmd("LIST")
    cmd("PREC 6","Precision: 6")
    for name, result, counter in [
        ("empty",0,100001), ("add",100000,100001), ("assign",100000,100001),
        ("array",10000,10001), ("call",10000,10001), ("branch",10000,10001),
        ("trig",1,10001), ("cache",10,None),
        ("lookup",30001,30001), ("constant",48,30001)
    ]:
        if selected and name not in selected:
            continue
        cmd("NEW","OK")
        root = Path(__file__).parent
        path = root/"cache.bas" if name=="cache" else root/"speed"/(name+".bas")
        for line in path.read_text().splitlines():
            store(line)
        for _ in range(repeat):
            send("RUN")
            expect("RUN")
            ms = float(read(180))
            expect(f"{result:.6f}")
            if counter:
                expect(f"{counter:.6f}")
            print(name, ms, flush=True)
    cmd("NEW","OK")
    cmd("LIST")


if __name__ == "__main__":
    with serial.Serial(None,9600,timeout=1,write_timeout=4) as device:
        device.dtr = device.rts = False
        device.port = sys.argv[1]
        device.open()
        benchmark(device, int(sys.argv[2]) if len(sys.argv)>2 else 1, sys.argv[3:])
