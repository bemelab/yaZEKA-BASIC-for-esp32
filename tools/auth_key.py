"""Create an untracked, device-specific secret for the optional esp32auth build."""
from pathlib import Path
import secrets


def create(path):
    data = secrets.token_bytes(32)
    with path.open("x", encoding="ascii") as out:
        out.write("static constexpr unsigned char deviceKey[32] = {")
        out.write(",".join(str(x) for x in data))
        out.write("};\n")


def read(path):
    values = path.read_text(encoding="ascii").strip().split("{",1)[1].split("}",1)[0]
    key = bytes(int(x) for x in values.split(","))
    if len(key)!=32:
        raise ValueError("Expected a 32-byte device key")
    return key


if __name__ == "__main__":
    create(Path(__file__).resolve().parents[1]/"include/LocalAuthKey.h")
