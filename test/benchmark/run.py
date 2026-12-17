"""Compare timed factorial runs and separately instrumented host binaries."""
import argparse
import csv
import math
from pathlib import Path
from statistics import median
import subprocess

root = Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser()
parser.add_argument("--output", type=Path, default=root/".pio/bench/results")
parser.add_argument("--baseline", type=Path)
parser.add_argument("--pairs", type=int, default=5)
args = parser.parse_args()
if args.pairs < 1:
    parser.error("positive pair count required")
sizes = (10, 20, 30, 40, 50, 100, 500, 1000)
args.output.mkdir(parents=True, exist_ok=True)
baseline = {}
if args.baseline:
    with args.baseline.open() as f:
        for r in csv.DictReader(f):
            baseline[r["program"], int(r["n"]), r["state"]] = float(r["median_us"])


def save(name, fields, rows):
    with (args.output/name).open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(fields.split())
        writer.writerows(rows)


summary, lines, samples = [], [], []
for name, start, stop in (("fast", 100, 240), ("input", 110, 300)):
    program = root / "test progs/programs" / ("factorial_"+name+".bas")
    runs, stats = {}, {}
    for binary, count in (("time", args.pairs), ("profile", 1)):
        result = subprocess.run([root/".pio/bench"/(binary+".exe"), program,
                                 str(start), str(stop), str(count)],
                                input="".join(f"{n}\n" for n in sizes),
                                text=True, capture_output=True, timeout=240)
        if result.returncode:
            raise RuntimeError((binary, result.returncode, result.stderr))
        for record in result.stdout.splitlines():
            kind, number, warm, *data = record.split(",")
            n = int(number)
            key = name, n, ("warm" if warm == "1" else "cold")
            if kind == "T":
                if data[1] != str(math.factorial(n)):
                    raise ValueError(f"Incorrect factorial {key}")
                if binary == "time":
                    runs.setdefault(key, []).append(int(data[0])/1000)
                    samples.append((*key, len(runs[key]), int(data[0])))
            elif kind == "P":
                stats[key] = list(map(int, data))
            elif kind == "L":
                lines.append((*key, *data))
            else:
                raise ValueError(record)
    if len(runs) != 2*len(sizes) or runs.keys() != stats.keys():
        raise ValueError("Missing measurements")
    for key, values in runs.items():
        if len(values) != args.pairs:
            raise ValueError("Incomplete sample")
        mid = median(values)
        delta = round(100*(mid/baseline[key]-1), 2) if baseline else ""
        summary.append((*key, mid, min(values), max(values), *stats[key], delta))
        print(*key, f"{mid/1000:.6f}", "ms", delta)

save("summary.csv", "program n state median_us min_us max_us hits misses dynamic fallback substrings peak_extra_bytes allocations delta_pct", summary)
save("lines.csv", "program n state line visits profile_ns", lines)
save("samples.csv", "program n state pair ns", samples)
