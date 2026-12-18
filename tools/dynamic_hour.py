"""Run issue 129 on an idle, echo-on ESP32. Keep power connected."""
from datetime import datetime
from pathlib import Path
import sys
import time
import serial
import transfer as t


def run(port, duration):
    source = Path(__file__).resolve().parents[1] / "test/reliability/dynamic_hour.bas"
    listing = t.canonical(source.read_bytes()).replace(b"3601000", str(duration).encode())
    checksum = sum(j + 1 + i + ord("A") + 12 for i in range(1, 33) for j in range(1, 51))

    def sample(label):
        print(label, t.request(port, b"HEAP").decode().strip())

    def line():
        raw = port.readline()
        if not raw.endswith(b"\n"):
            raise TimeoutError(raw)
        return raw.strip()

    t.expect(port, b"ECHO OFF", b"ECHO OFF\nECHO OFF")
    try:
        original = t.download(port)
        if not original:
            raise ValueError("Expected a nonempty listing")
        backup = Path(".pio") / ("backup129-" + t.crc(original).decode() + ".bas")
        backup.parent.mkdir(exist_ok=True)
        if not backup.exists():
            t.save_new(backup, original)
        if backup.read_bytes() != original:
            raise ValueError("Backup mismatch")
        print("Backup", backup)
        try:
            t.expect(port, b"NEW", b"OK")
            sample("Initial")
            t.upload(port, listing)
            sample("Loaded")
            start = time.monotonic()
            print(datetime.now().isoformat(), "RUN", duration, "ms", t.crc(listing).decode())
            port.write(b"RUN\r")
            count = 0
            while True:
                row = line()
                if row == b"DONE":
                    break
                count += 1
                if row != str(count).encode():
                    raise ValueError((count, row))
                total, free = int(line()), int(line())
                elapsed = round((time.monotonic() - start) * 1000)
                if total != checksum or free <= 0 or elapsed > duration + 120000:
                    raise ValueError((count, total, free, elapsed))
                print(count, total, free, elapsed, flush=True)
            board = int(line())
            elapsed = round((time.monotonic() - start) * 1000)
            if not count or not duration <= board < duration + 120000 or elapsed < duration - 100:
                raise ValueError((count, board, elapsed))
            print("PASS", count, "blocks", count * 1600, "calls", board, "board ms", elapsed, "host ms")
            sample("Finished")
        finally:
            port.write(b"BREAK\r")
            time.sleep(1)
            port.reset_input_buffer()
            t.expect(port, b"NEW", b"OK")
            sample("Final")
            t.upload(port, original)
            print(datetime.now().isoformat(), "Restored", t.crc(original).decode())
    finally:
        t.expect(port, b"ECHO ON", b"ECHO ON")


if __name__ == "__main__":
    with serial.Serial(None, 9600, timeout=20, write_timeout=5) as device:
        device.dtr = device.rts = False
        device.port = sys.argv[1]
        device.open()
        run(device, 5000 if "--smoke" in sys.argv else 3601000)
    print("Port closed")
