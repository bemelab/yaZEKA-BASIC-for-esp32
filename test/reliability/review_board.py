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
    send('LEN("A=B")',"3.000000")
    send('INSTR("A=B","=")',"2.000000")
    send("A(1=1)=42","A(1) = 42.000000")
    send("A(1=1)","42.000000")
    send('A(LEN("="))=7',"A(1) = 7.000000")
    send('PRINT 3+4*LEN(SPACE$(1+LEN("A )")))',"19.000000")
    send('PRINT 3+VAL("1.25")+ASC("Z")',"94.250000")
    send('PRINT 1+INSTR("A )B","B")',"5.000000")
    send("PRINT 1/0+LEN(SPACE$(256))","Division by zero")
    send("PRINT LEN(SPACE$(256))+1/0","String too long")
    send("NEW","OK")
    send("PRINT 1/0+LEN(GHOST$)","Division by zero")
    # A ghost variable would leave only 99 free slots.
    for i in range(100):
        send(f"V{i}=1", f"V{i} = 1.000000")
    send("EXTRA=1","Variable limit exceeded")
    send("NEW","OK")
    for line in ["10 A(LEN(\"=\"))=9", "20 PRINT A(1)"]:
        send(line,line)
    send("RUN","9.000000",ready=False)
    send("NEW","OK")
    send("DIM D(3)", "DIM D(3)")
    send("D(3)=77","D(3) = 77.000000")
    # This legal upper bound exceeds the available contiguous block on WROOM.
    send("DIM D(40000)", "Out of memory")
    send("PRINT D(3)","77.000000")
    send("D(40000)=1","Out of memory")
    send("PRINT D(3)","77.000000")
    send("NEW","OK")
    sample("final")
    send("LIST")
    print("PASS 107, 108 and 100 variable slots")


if __name__ == "__main__":
    with serial.Serial(None,9600,timeout=5,write_timeout=4) as port:
        port.dtr = port.rts = False
        port.port = sys.argv[1]
        port.open()
        check(port)
