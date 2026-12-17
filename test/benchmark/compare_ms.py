"""Run the same BASIC workload on two host timing executables in both orders."""
from pathlib import Path
from statistics import median
import math
import subprocess
import sys
import csv

root = Path(__file__).resolve().parents[2]
bench = root/".pio/bench"
before, after = (bench/name for name in sys.argv[1:3])
sizes = [10, 20, 30, 40, 50, 100, 500, 1000]
output = csv.writer(sys.stdout, lineterminator="\n")
output.writerow(["program", "n", "state", "before_ms", "after_ms", "reduction_pct"])
for name, start, stop in (("fast",100,240), ("input",110,300)):
    path = root/"test progs/programs"/("factorial_"+name+".bas")
    times = {}
    for exe in (before, after, after, before):
        rows = subprocess.check_output([exe,path,str(start),str(stop),"6"],
            input="".join(f"{n}\n" for n in sizes), text=True, timeout=180)
        for row in rows.splitlines():
            kind, n, state, ns, digits = row.split(",")
            if kind != "T" or digits != str(math.factorial(int(n))):
                raise ValueError(row)
            times.setdefault((exe,int(n),state),[]).append(int(ns))
    for n in sizes:
        for state in ("0","1"):
            a,b = [times[exe,n,state] for exe in (before,after)]
            if len(a)!=12 or len(b)!=12:
                raise ValueError("Incomplete timing pairs")
            old,new = median(a)/1e6,median(b)/1e6
            output.writerow([name,n,"warm" if state=="1" else "cold",
                             f"{old:.6f}", f"{new:.6f}", f"{100*(1-new/old):.2f}"])
