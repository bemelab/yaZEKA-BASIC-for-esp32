"""Paired scalar and one-dimensional array loop measurements."""
from pathlib import Path
from statistics import median
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
bench = root/".pio/bench"
exe = bench/(sys.argv[1] if len(sys.argv)>1 else "time.exe")
for case, statement, result, expected in [
    ("scalar read", "X=V*M+C", "X", 23),
    ("array read", "X=R(J)*M+C", "X", 23),
    ("scalar write", "V=X-C*M", "V", 14),
    ("array write", "R(J)=X-C*M", "R(J)", 14),
    ("computed index", "R(J+0)=X-C*M", "R(J)", 14),
]:
    path = bench/"micro.bas"
    path.write_text(f"""10 PREC 0
20 INPUT N
30 DIM R(2)
40 J=1:V=7:R(J)=7:M=3:C=2:X=20
50 T=MILLIS()
60 FOR I=1 TO N
70 {statement}
80 NEXT I
90 D=MILLIS()-T
95 PRINT
100 PRINT {result}
110 GOTO 20
""")
    rows = subprocess.check_output([exe,path,"50","90","7"],input="100000\n",text=True,timeout=60)
    values = []
    for row in rows.splitlines():
        _,_,warm,ns,value = row.split(",")
        if int(value) != expected:
            raise ValueError(row)
        if warm=="1":
            values.append(int(ns)/100000)
    print(case,round(median(values),2),"ns/iteration")
