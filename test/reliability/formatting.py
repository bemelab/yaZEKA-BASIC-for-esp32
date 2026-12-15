"""Resets an idle ESP32 after LIST. NEW clears variables. Use 9600 baud."""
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
    def reboot():
        port.rts = True
        time.sleep(0.15)
        port.rts = False
        time.sleep(2)
        if not port.read_all().endswith(b"Ready.\r\n"):
            raise RuntimeError("Missing boot prompt")
        sample("boot")

    def measure(cmd, expected):
        send(cmd,expected)
        send("NEW","OK")
        sample(cmd)

    reboot()
    measure("PRINT 1","1.000000")
    measure('PRINT LEN("X")',"1.000000")
    measure('PRINT LEN("X")',"1.000000")
    measure("PRINT 5000000000","5000000000.000000")
    reboot()
    measure("PRINT 5000000000","5000000000.000000")
    measure('PRINT LEN("X")',"1.000000")
    reboot()
    line = "1 REM "+"X"*41
    send(line,line)
    send("NEW","OK")
    sample("47-char-input")
    measure("PRINT LEN(SPACE$(255))","255.000000")
    from runpy import run_path
    runner = run_path(str(root.parent/"stress"/"run.py"))
    runner["test"](port, False)


if __name__ == "__main__":
    with serial.Serial(None,9600,timeout=25,write_timeout=4) as port:
        port.dtr = port.rts = False
        port.port = sys.argv[1]
        port.open()
        check(port)
