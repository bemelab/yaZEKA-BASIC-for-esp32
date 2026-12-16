"""One-hour soak on an idle ESP32. NEW clears variables. Use 9600 baud."""
from pathlib import Path
import time
import sys
import serial

root = Path(__file__).parent


def check(port):
    def send(cmd, *results, ready=True):
        port.write((cmd + "\r").encode())
        for expected in [cmd, *results] + (["Ready."] if ready else []):
            actual = port.readline().decode().rstrip("\r\n")
            if actual != expected:
                raise RuntimeError((cmd, expected, actual))

    def sample(label):
        send("HEAP", ready=False)
        value = port.readline().decode().strip()
        if not value.startswith("Free bytes: ") or port.readline().strip() != b"Ready.":
            raise RuntimeError(value)
        print(label, value, flush=True)

    send("LIST")
    send("PREC 6", "Precision: 6")
    send("NEW", "OK")
    lines = (root/"hour.bas").read_text().splitlines()
    # Warm the serial buffer with the maximum line length before measuring.
    longest = max(lines, key=len)
    send(longest, longest)
    send("NEW","OK")
    sample("initial")
    for line in lines:
        send(line,line)
    start = time.monotonic()
    port.timeout = 40
    send("RUN", ready=False)
    count = 0
    expected = f"{sum(range(1,50001)):.6f}"
    while True:
        line = port.readline().decode().strip()
        if line == "DONE":
            break
        count += 1
        actual = port.readline().decode().strip()
        if line != f"{count:.6f}" or actual != expected:
            raise RuntimeError((count,line,actual))
        elapsed = time.monotonic() - start
        if elapsed > 3720:
            raise TimeoutError("Exceeded hour test deadline")
        if count == 1 or count % 60 == 0:
            print(count,actual,round(elapsed,2),flush=True)
    duration = float(port.readline().decode())
    elapsed = time.monotonic() - start
    if not count or not 3601000 <= duration < 3720000 or elapsed < 3600:
        raise RuntimeError((count,duration,elapsed))
    print("PASS", count, "blocks", count*50000, "iterations", duration,
          "board ms", round(elapsed,2), "host seconds")
    sample("loaded")
    send("NEW","OK")
    sample("final")
    send("LIST")


if __name__ == "__main__":
    with serial.Serial(None,9600,timeout=5,write_timeout=4) as port:
        port.dtr = port.rts = False
        port.port = sys.argv[1]
        port.open()
        check(port)
