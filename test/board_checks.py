"""Physical ESP32 checks. Running these tests clears the BASIC program in RAM."""
import argparse
from pathlib import Path
import re
import time

ROOT = Path(__file__).resolve().parent


def heap_sample(command, phase):
    data = command("HEAP", "Largest block:")
    match = re.search(r"Free bytes: (\d+) Largest block: (\d+)", data)
    if not match:
        raise RuntimeError(data)
    print(phase, *match.groups(), sep=",", flush=True)


def check_board(command, cycles):
    help_text = command("HELP", "yaZEKA BASIC HELP")
    for keyword in ("RUN", "NEW", "BREAK", "HEAP", "WHILE/WEND"):
        if keyword not in help_text:
            raise RuntimeError(f"HELP is missing {keyword}")
    command("NEW", "OK")
    command("PREC 6", "Precision: 6")
    for kind, result, line in (("for", 4, 330), ("while", 2, 340), ("gosub", 32, 1030)):
        for depth in (32, 33, 34):
            command("NEW", "OK")
            stem = "for_next_32" if kind == "for" and depth == 32 else f"{kind}_depth_{depth}"
            for source in (ROOT / (stem + ".bas")).read_text().splitlines():
                command(source, source)
            expected = (f"{result}.000000" if depth == 32 else
                        f"{kind.upper()} stack overflow at line {line}")
            command("RUN", expected)
            print(stem, "passed")

    command("NEW", "OK")
    for i in range(100):
        command(f"V{i}={i}", f"V{i} = {i}.000000")
    command("EXTRA=1", "Variable limit exceeded")
    command("PRINT V99", "99.000000")
    command("NEW", "OK")
    print("cycle,free_bytes,largest_block_bytes")
    for cycle in range(cycles + 1):
        if cycle:
            for source in ("10 DIM A(255)", "20 A(255)=42", "30 S$=SPACE$(255)",
                           "40 PRINT A(255)+LEN(S$)", "50 END"):
                command(source, source)
            command("RUN", "297.000000")
            command("NEW", "OK")
        heap_sample(command, cycle)

    # Compare a populated listing and its reset with a subsequent small program.
    for i in range(1, 101):
        source = f"{i} S{i}$=SPACE$(255):REM " + "X" * 80
        command(source, source)
    command("101 PRINT LEN(S100$)", "101 PRINT LEN(S100$)")
    command("RUN", "255.000000")
    heap_sample(command, "large")
    command("NEW", "OK")
    heap_sample(command, "after_large")
    command("10 PRINT 7", "10 PRINT 7")
    command("RUN", "7.000000")
    command("NEW", "OK")
    heap_sample(command, "after_small")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="ESP32 serial port, for example COM5")
    parser.add_argument("--cycles", type=int, default=20)
    args = parser.parse_args()
    if args.cycles < 1:
        parser.error("At least one cycle is required")
    import serial
    with serial.Serial(args.port, 9600, timeout=0.25, write_timeout=3) as device:
        time.sleep(2)
        device.reset_input_buffer()

        def command(text, expected):
            device.write((text + "\r").encode("ascii"))
            deadline = time.monotonic() + 8
            reply = []
            while time.monotonic() < deadline:
                line = device.readline().decode("ascii", "replace").strip()
                if not line:
                    continue
                reply.append(line)
                # RUN finishes without a Ready prompt. Other commands echo
                # the input line before producing their own response.
                if text == "RUN" and line == expected:
                    return "\n".join(reply)
                if line == "Ready.":
                    break
            if not reply or reply[-1] != "Ready." or expected not in "\n".join(reply[1:]):
                raise RuntimeError(f"{text}: expected {expected!r}, received {reply!r}")
            return "\n".join(reply)

        check_board(command, args.cycles)


if __name__ == "__main__":
    main()
