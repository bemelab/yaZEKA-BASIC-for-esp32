"""Reference serial client for yaZEKA BASIC protocol 1. Requires pyserial."""
import argparse
import hmac
import difflib
from datetime import datetime
from pathlib import Path
import re
import zlib


def crc(data):
    return f"{zlib.crc32(data):08X}".encode()


def canonical(data):
    lines = []
    previous = 0
    for row in data.splitlines():
        match = re.fullmatch(rb"([1-9][0-9]{0,9}) ([!-~][ -~]*)", row)
        if not match or len(row) > 512 or row.endswith(b" "):
            raise ValueError(f"Invalid source line {row[:40]!r}")
        number = int(match[1])
        if not previous < number <= 2147483647:
            raise ValueError("Expected unique ascending line numbers")
        previous = number
        lines.append(row + b"\n")
    if len(lines) > 1000:
        raise ValueError("Too many lines")
    return b"".join(lines)


def request(port, command):
    port.write(command + b"\r")
    result = []
    while True:
        line = port.readline()
        if not line.endswith(b"\n"):
            raise TimeoutError(command[:12])
        if line.rstrip(b"\r\n") == b"Ready.":
            return b"".join(result)
        result.append(line.replace(b"\r\n", b"\n"))


def expect(port, command, reply):
    actual = request(port, command)
    if actual != reply + b"\n":
        raise RuntimeError(actual[:120])


class Authenticated:
    """Sign each request independently. The key never crosses the UART."""
    def __init__(self, port, key):
        if request(port, b"AUTH STATUS") not in (b"AUTH ON LOCKED\n", b"AUTH ON ADMIN\n"):
            raise RuntimeError("Expected a protected, idle device")
        challenge = request(port, b"LOGIN")
        if not re.fullmatch(rb"CHALLENGE [0-9a-f]{32}\n", challenge):
            raise RuntimeError("Missing challenge")
        self.nonce = challenge.split()[1]
        self.key = key
        self.counter = 0
        self.port = port
        expect(self, b"ADMIN", b"AUTH OK")

    def write(self, line):
        if not line.endswith(b"\r") or not re.fullmatch(rb"[ -~]+", line[:-1]):
            raise ValueError("Expected one ASCII command")
        counter = f"{self.counter:08x}".encode()
        tag = hmac.digest(self.key, self.nonce+counter+line[:-1], "sha256").hex().encode()
        self.counter += 1
        return self.port.write(b"!"+counter+b" "+tag+b" "+line)

    def readline(self):
        return self.port.readline()


def download(port):
    raw = request(port, b"LIST")
    data = canonical(raw)
    if raw != data:
        raise ValueError("Noncanonical listing")
    expect(port, b"VERIFY " + crc(data), b"VERIFIED " + crc(data))
    return data


def changes(previous, data):
    def rows(source):
        return {int(line.split(b" ", 1)[0]): line for line in source.splitlines(True)}
    old, new = rows(previous), rows(data)
    # Delete first so a full 1000-line listing has room for insertions.
    return ([str(n).encode() + b"\n" for n in sorted(old.keys() - new.keys())] +
            [line for n, line in new.items() if old.get(n) != line])


def upload(port, data, previous=None):
    if not data or canonical(data) != data:
        raise ValueError("Expected a nonempty canonical program")
    digest = crc(data)
    frames = data.splitlines(keepends=True)
    patch = changes(previous, data) if previous else []
    if patch and sum(len(r)+10 for r in patch)+9 < len(data)+10*len(frames):
        expect(port, b"UPLOAD PATCH " + crc(previous) + b" " + digest, b"PATCH READY")
        frames = patch
    else:
        expect(port, b"UPLOAD BEGIN " + digest, b"UPLOAD READY")
    try:
        for row in frames:
            frame = b"@" + crc(row) + b" " + row[:-1]
            ack = b"ACK " + row[:-1].split(b" ", 1)[0]
            for attempt in range(4):
                try:
                    expect(port, frame, ack)
                    break
                except (TimeoutError, RuntimeError):
                    if attempt == 3:
                        raise
        expect(port, b"UPLOAD END", b"VERIFIED " + digest)
    except BaseException:
        request(port, b"UPLOAD ABORT")
        raise
    if download(port) != data:
        raise RuntimeError("Readback mismatch")


def save_new(path, data):
    with path.open("xb") as output:
        output.write(data)


def main():
    import serial
    parser = argparse.ArgumentParser()
    parser.add_argument("--baud", type=int, default=115200, choices=(9600,19200,38400,57600,115200,230400,460800,921600))
    parser.add_argument("--key", type=Path, help="LocalAuthKey.h for a protected device")
    parser.add_argument("port")
    parser.add_argument("action", choices=["upload", "download", "verify", "diff"])
    parser.add_argument("path", type=Path)
    args = parser.parse_args()
    local = None if args.action == "download" else canonical(args.path.read_bytes())
    device = serial.Serial(None, args.baud, timeout=5, write_timeout=5)
    device.dtr = device.rts = False
    device.port = args.port
    device.open()
    with device:
        if args.key:
            from auth_key import read
            device = Authenticated(device, read(args.key))
        state = request(device, b"ECHO").splitlines()
        if state not in ([b"ECHO", b"ECHO ON"], [b"ECHO OFF"]):
            raise RuntimeError("Expected an idle protocol 1 console")
        try:
            if state[-1] == b"ECHO ON":
                expect(device, b"ECHO OFF", b"ECHO OFF\nECHO OFF")
            info = request(device, b"INFO")
            if b" PROTOCOL 1 " not in info:
                raise RuntimeError("Unsupported protocol")
            remote = download(device)
            if args.action == "download":
                save_new(args.path, remote)
            elif local != remote:
                if args.action != "upload":
                    if args.action == "diff":
                        print("".join(difflib.unified_diff(
                            remote.decode().splitlines(True), local.decode().splitlines(True),
                            "device", "local")))
                    raise SystemExit("Different programs")
                backup = args.path.with_suffix(datetime.now().strftime(".%Y%m%d-%H%M%S.bak.bas"))
                save_new(backup, remote)
                print("Backup", backup)
                upload(device, local, remote if b"PATCH" in info.split() else None)
            print("Verified", crc(remote if local is None else local).decode())
        finally:
            if state[-1] == b"ECHO ON":
                expect(device, b"ECHO ON", b"ECHO ON")
            if args.key:
                expect(device,b"LOGOUT",b"LOCKED")


if __name__ == "__main__":
    main()
