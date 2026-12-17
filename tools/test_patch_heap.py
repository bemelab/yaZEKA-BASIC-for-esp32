"""Exercise repeated one-row PATCH transactions on an idle ESP32 with a nonempty listing."""
import sys
import re
from pathlib import Path
import transfer as t


def check(port, cycles=100):
    reply = t.request(port, b"ECHO OFF")
    try:
        original = t.download(port)
        if not original:
            raise ValueError("Expected a nonempty listing for restoration")
        backup = Path(".pio") / ("before-patch-" + t.crc(original).decode() + ".bas")
        backup.parent.mkdir(exist_ok=True)
        if not backup.exists():
            t.save_new(backup, original)
        if backup.read_bytes() != original:
            raise ValueError("Backup mismatch")
        base = b"".join(f"{i} REM\n".encode() for i in range(1, 1001))
        current = base
        try:
            t.upload(port, base)
            print("cycle,free,largest,crc", flush=True)
            for i in range(cycles + 1):
                if i:
                    row = b"500 REM" + (b" X" * (1 + i % 100) if i % 2 else b"") + b"\n"
                    target = base.replace(b"500 REM\n", row)
                    t.expect(port, b"UPLOAD PATCH " + t.crc(current) + b" " + t.crc(target), b"PATCH READY")
                    try:
                        t.expect(port, b"@" + t.crc(row) + b" " + row[:-1], b"ACK 500")
                        t.expect(port, b"UPLOAD END", b"VERIFIED " + t.crc(target))
                    except BaseException:
                        t.request(port, b"UPLOAD ABORT")
                        raise
                    current = target
                if i in (1, cycles) or (i and i % 50 == 0):
                    if t.download(port) != current:
                        raise RuntimeError("Readback mismatch")
                heap = t.request(port, b"HEAP")
                values = re.findall(rb"\d+", heap)
                if len(values) != 2:
                    raise RuntimeError(heap)
                print(i, *map(int, values), t.crc(current).decode(), sep=",", flush=True)
        finally:
            t.upload(port, original)
            print("Restored", t.crc(original).decode(), file=sys.stderr)
    finally:
        if reply.startswith(b"ECHO OFF\nECHO OFF"):
            t.request(port, b"ECHO ON")


if __name__ == "__main__":
    import serial
    with serial.Serial(None, 9600, timeout=5, write_timeout=5) as device:
        device.dtr = device.rts = False
        device.port = sys.argv[1]
        device.open()
        check(device, int(sys.argv[2]) if len(sys.argv) > 2 else 100)
