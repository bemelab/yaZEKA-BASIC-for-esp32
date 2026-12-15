"""Run complete BASIC examples on an idle board with an empty listing."""
from pathlib import Path
import argparse
import math
import time
import serial

ROOT = Path(__file__).resolve().parent / "programs"


def cases():
    primes = [n for n in range(2, 1001)
              if all(n % d for d in range(2, math.isqrt(n) + 1))]
    a = [[1, 2, 3], [4, 5, 6]]
    b = [[7, 8], [9, 10], [11, 12]]
    product = [sum(x*y for x, y in zip(row, col)) for row in a for col in zip(*b)]
    samples = [18 + (i * 7) % 13 for i in range(1, 41)]
    averages = [sum(samples[i:i+5])/5 for i in range(36)]
    approx = 4 * math.fsum((-1)**k/(2*k+1) for k in range(5000))
    return {
        "sieve": [len(primes), sum(primes)],
        "gcd": [math.gcd(1071, 462)],
        "factorial": [math.factorial(10)],
        "sort": sorted([9, -2, 7, 0, 7, 1, -8, 3]),
        "matrix": product,
        "cube": [sum(int(f"{x}{y}{z}") for x in range(4)
                     for y in range(5) for z in range(6)), 345],
        "reverse": ["Esp32:REM;THEN"[::-1].upper(), "Esp32:REM;THEN".index("REM")+1],
        "input_total": ["BLUE PEN", (2+3)*12.5],
        "temperature": [averages[-1], sum(t > 24 for t in averages)],
        "angles": [math.sin(math.radians(30)), 90, math.hypot(3, 4), math.cos(math.pi), 180],
        "series": [approx],
        "recovery": ["Division by zero at line 30"],
    }


def check(port):
    def send(text):
        port.write((text+"\r").encode("ascii"))

    def line(timeout=5):
        stop = time.monotonic()+timeout
        while time.monotonic() < stop:
            data = port.readline()
            if data:
                return data.decode("ascii").rstrip("\r\n")
        raise TimeoutError("No serial response")

    def expect(value):
        got = line()
        if value != got:
            raise RuntimeError(f"Expected {value!r}, received {got!r}")

    def command(text, result=None):
        send(text)
        expect(text)
        if result is not None:
            expect(result)
        expect("Ready.")

    # Never clear a listing that was already on the board.
    command("LIST")
    command("PREC 6", "Precision: 6")
    failures = []
    for name, values in cases().items():
        command("NEW", "OK")
        for source in (ROOT / (name+".bas")).read_text(encoding="ascii").splitlines():
            command(source, source)
        print(name, flush=True)
        send("RUN")
        expect("RUN")
        if name == "input_total":
            for prompt, value in [("Label? ", "blue pen"), ("Count? ", "2+3"), ("Price? ", "12.5")]:
                got = port.read(len(prompt)).decode("ascii")
                if got != prompt:
                    raise RuntimeError(f"Expected prompt {prompt!r}, received {got!r}")
                send(value)
                expect(value)
        expected = [x if isinstance(x, str) else f"{x:.6f}" for x in values]
        actual = []
        for _ in expected:
            value = line(30)
            actual.append(value)
            if " at line " in value:
                break
        # A fresh command checks recovery and detects trailing output.
        if name == "recovery":
            command("PRINT A", "42.000000")
        command("PRINT 6*7", "42.000000")
        if actual != expected:
            failures.append(name)
            print("FAIL", actual, "expected", expected, flush=True)
        else:
            print("PASS", *actual, flush=True)
    command("NEW", "OK")
    command("LIST")
    if failures:
        raise SystemExit("Failed cases: " + ", ".join(failures))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    args = parser.parse_args()
    with serial.Serial(None, baudrate=9600, timeout=0.5, write_timeout=3) as device:
        device.dtr = False
        device.rts = False
        device.port = args.port
        device.open()
        check(device)
