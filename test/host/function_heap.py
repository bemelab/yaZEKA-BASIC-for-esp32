"""Check an idle, echo-on ESP32. Restores the listing but clears variables."""
from pathlib import Path
import sys

import serial

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import transfer as t


def reset(port):
    t.expect(port, b"NEW", b"OK")
    return int(t.request(port, b"HEAP").split()[2])


def check(port):
    original = t.download(port)
    if not original:
        raise ValueError("Expected a nonempty listing")
    backup = Path(".pio") / ("fn-" + t.crc(original).decode() + ".bas")
    backup.parent.mkdir(exist_ok=True)
    if not backup.exists():
        t.save_new(backup, original)
    if backup.read_bytes() != original:
        raise ValueError("Backup mismatch")
    try:
        # Warm the serial buffer before measuring retained definition storage.
        reset(port)
        t.request(port, b"10 REM " + b"X" * 200)
        initial = reset(port)
        print("Initial", initial)
        samples = []
        for padding in (0, 22):
            for count in (1, 2, 4, 8, 16, 16):
                for i in range(count):
                    row = f'{i+1} DEF FNZ{i}(X)=X+LEN(S$)+ASC(S$)+VAL("12")'
                    t.request(port, row.encode() + b"+1" * padding)
                t.request(port, b'100 PRINT "DONE"')
                port.write(b"RUN\r")
                if port.readline().strip() != b"DONE":
                    raise RuntimeError("Definition program failed")
                samples.append(reset(port))
                print(padding, count, samples[-1])
        if min(samples) < initial:
            raise AssertionError((initial, samples))
    finally:
        t.upload(port, original)
        print("Restored", t.crc(original).decode())


if __name__ == "__main__":
    with serial.Serial(None, 9600, timeout=5, write_timeout=5) as device:
        device.dtr = device.rts = False
        device.port = sys.argv[1]
        device.open()
        t.expect(device, b"ECHO OFF", b"ECHO OFF\nECHO OFF")
        try:
            check(device)
        finally:
            t.expect(device, b"ECHO ON", b"ECHO ON")
