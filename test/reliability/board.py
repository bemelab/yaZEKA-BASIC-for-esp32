"""Idle ESP32 only. NEW clears variables. Use 9600 baud."""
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
    sample("initial")
    line = (root/"cycles.bas").read_text().strip()
    for i in range(1,1001):
        send(line,line)
        send("RUN","6.000000",ready=False)
        send("NEW","OK")
        if i == 1 or i % 100 == 0:
            sample(i)
    for line in (root/"soak.bas").read_text().splitlines():
        send(line,line)
    start = time.monotonic()
    port.timeout = 900
    send("RUN","12000000.000000","12000001.000000",ready=False)
    port.timeout = 5
    print("Soak passed, seconds",round(time.monotonic()-start,2),flush=True)
    send("NEW","OK")
    sample("final")
    send("LIST")


if __name__ == "__main__":
    with serial.Serial(None,9600,timeout=5,write_timeout=4) as port:
        port.dtr = port.rts = False
        port.port = sys.argv[1]
        port.open()
        check(port)
