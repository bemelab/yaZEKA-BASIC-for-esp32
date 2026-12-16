"""Physical test. Requires an idle console and clears variables with NEW."""
import argparse
from pathlib import Path
import time
import serial

ROOT = Path(__file__).resolve().parent


def test(device, cache_only):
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

    def heap(phase):
        send("HEAP")
        expect("HEAP")
        print(phase, read(), flush=True)
        expect("Ready.")

    def run(expected):
        start = time.monotonic()
        send("RUN")
        expect("RUN")
        for value in expected:
            expect(value, 120)
        cmd("PRINT 6*7","42.000000")
        print("PASS", *expected, f"{time.monotonic()-start:.2f}s", flush=True)

    cmd("LIST")
    cmd("NEW","OK")
    cmd("PREC 6","Precision: 6")
    if not cache_only:
        heap("initial")
        lines=(ROOT/"combined.bas").read_text(encoding="ascii").splitlines()
        assert len(lines)==500
        for n, text in enumerate(lines,1):
            store(text)
            if not n%100:
                print("Stored",n,flush=True)
        for n in range(501,1001):
            store(f"{n} REM")
        cmd("1001 PRINT 99","Program memory full!")
        print("PASS rejected line 1001",flush=True)
        heap("listing")
        cube=[(17*k+3)%997 for k in range(8000)]
        checksum=sum(range(70,335))+cube[12*400+3*20+4]+255
        expected=[f"{v:.6f}" for v in (checksum, cube[-1],255,1)]
        run(expected)
        heap("loaded")
        cmd("EXTRA=1","Variable limit exceeded")
        print("PASS rejected variable 101",flush=True)
        # Keep the populated cube across subsequent runs. Check every cell on readback.
        store("66 REM Keep A")
        store("68 C=C+A(INT(K/400),INT(K/20)%20,K%20)")
        expected[0]=f"{checksum+sum(cube):.6f}"
        run(expected)
        store("67 GOTO 70")
        expected[0]=f"{checksum:.6f}"
        for statement,kind in [("FOR K=1 TO 1","FOR"),("WHILE 1","WHILE"),("GOSUB 500","GOSUB")]:
            store("500 "+statement)
            run([kind+" stack overflow at line 500"])
        store("500 INPUT K:RETURN")
        send("RUN")
        expect("RUN")
        if device.read(2)!=b"? ":
            raise RuntimeError("Missing INPUT prompt")
        send("BREAK")
        expect("BREAK")
        expect("")
        expect("*** BREAK ***")
        expect("Ready.")
        print("PASS BREAK at maximum combined depth",flush=True)
        store(lines[-1])
        run(expected)
        heap("recovered")
        cmd("NEW","OK")
        heap("cleared")
    # Keep the same variables and listing for each timed trial. Distinct literal
    # assignments fill expression slots without adding extra variable names.
    for fill in (0,50,100):
        cmd("NEW","OK")
        cmd("C=LEN(\"\")","C = 0.000000")
        for i in range(fill):
            literal=10000+i
            cmd(f"C={literal}",f"C = {literal}.000000")
        for src in (ROOT/"cache.bas").read_text(encoding="ascii").splitlines():
            store(src)
        for trial in (1,2):
            send("RUN")
            expect("RUN")
            elapsed=float(read(60))
            expect("10.000000")
            print("PASS cache prefill",fill,"trial",trial,"ms",elapsed,flush=True)
    cmd("NEW","OK")
    heap("final")
    cmd("LIST")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--cache-only", action="store_true")
    args=parser.parse_args()
    with serial.Serial(None,9600,timeout=1,write_timeout=4) as device:
        device.dtr=False
        device.rts=False
        device.port=args.port
        device.open()
        test(device, args.cache_only)
