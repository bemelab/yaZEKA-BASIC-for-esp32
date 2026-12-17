"""Run the existing hour test after backing up an idle, echo-on board."""
from pathlib import Path
from datetime import datetime
import sys
import time
import serial
import transfer as t

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "test" / "reliability"))
import hour


def run(port):
    t.expect(port, b"ECHO OFF", b"ECHO OFF\nECHO OFF")
    try:
        source = t.download(port)
        if not source:
            raise ValueError("Use hour.py directly on an empty board")
        backup = Path(".pio") / ("hour-" + t.crc(source).decode() + ".bas")
        backup.parent.mkdir(exist_ok=True)
        if not backup.exists():
            t.save_new(backup, source)
        if backup.read_bytes() != source:
            raise RuntimeError("Backup mismatch")
    finally:
        t.request(port, b"ECHO ON")
    print(datetime.now().isoformat(), "Backup", backup, flush=True)
    try:
        t.expect(port, b"NEW", b"NEW\nOK")
        hour.check(port)
    finally:
        port.timeout = 5
        port.write(b"BREAK\r")
        time.sleep(1)
        port.reset_input_buffer()
        t.request(port, b"ECHO OFF")
        try:
            t.upload(port, source)
            print(datetime.now().isoformat(), "Restored", t.crc(source).decode(), flush=True)
        finally:
            t.request(port, b"ECHO ON")


if __name__ == "__main__":
    with serial.Serial(None, 9600, timeout=5, write_timeout=5) as device:
        device.dtr = device.rts = False
        device.port = sys.argv[1]
        device.open()
        run(device)
    print("Port closed")
