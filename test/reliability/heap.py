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
    port.rts = True
    time.sleep(0.15)
    port.rts = False
    time.sleep(2)
    if not port.read_all().endswith(b"Ready.\r\n"):
        raise RuntimeError("Missing boot prompt")
    sample("boot")
    source = (root.parent/"stress"/"combined.bas").read_text().splitlines()

    def trial(label, lines, expected=()):
        for line in lines:
            send(line,line)
        if expected:
            send("RUN", *expected, ready=False)
        send("NEW","OK")
        sample(label)

    trial("47-char-input",["1 REM "+"X"*41])
    trial("simple",["1 PRINT 1"],["1.000000"])
    trial("string",["1 S$=STRING$(255,66)","2 PRINT LEN(S$)"],["255.000000"])
    trial("64-strings",source[:65]+["66 PRINT LEN(S64$)"],["255.000000"])
    trial("cube",source[65:69]+["70 PRINT A(0,0,0)"],["3.000000"])
    trial("constants",["1 C=0"]+source[69:334]+["335 PRINT C"],[f"{sum(range(70,335))}.000000"])
    trial("stacks",["1 C=0:W=0","2 S1$=STRING$(255,66)","3 DIM A(19,19,19)"]+
          source[334:464]+["465 END"]+source[468:],["255.000000"])
    trial("500-lines",source,["54722.000000","394.000000","255.000000","1.000000"])
    trial("106-char-input",["1 REM "+"X"*100])
    trial("256-char-input",["1 REM "+"X"*250])
    send("LIST")


if __name__ == "__main__":
    with serial.Serial(None,9600,timeout=25,write_timeout=4) as port:
        port.dtr = port.rts = False
        port.port = sys.argv[1]
        port.open()
        check(port)
