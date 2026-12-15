"""Check the numbered BASIC programs over a real, idle 9600 baud console."""
import argparse
import csv
import math
import sys
import time
from pathlib import Path

import serial
from cases import ROOT, programs, errors, groups, names


def test(port, output):
    failures = 0
    total = 0
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(["program","line","mode","expression","expected","actual","result"])

    def record(name, number, mode, expr, expected, actual, passed):
        nonlocal total, failures
        writer.writerow([name,number,mode,expr,expected,actual,"PASS" if passed else "FAIL"])
        total += 1
        if not passed:
            failures += 1
            print("FAIL", name, number, expr, expected, actual, flush=True)

    def send(text):
        port.write((text+"\r").encode("ascii"))

    def line():
        deadline = time.monotonic()+10
        while time.monotonic()<deadline:
            data = port.readline()
            if data:
                return data.decode("ascii").rstrip("\r\n")
        raise TimeoutError("Board did not respond")

    def expect(want):
        got=line()
        if got!=want:
            raise RuntimeError(f"Expected {want!r}, got {got!r}")

    def cmd(text, reply=None):
        send(text)
        expect(text)
        if reply is not None:
            expect(reply)
        expect("Ready.")

    def run():
        send("RUN")
        expect("RUN")

    def numeric(text):
        try:
            return float(text)
        except ValueError:
            return math.nan

    cmd("LIST")
    for name, listing in programs.items():
        lines=(ROOT/(name+".bas")).read_text(encoding="ascii").splitlines()
        if listing!=lines:
            raise ValueError(f"{name}.bas differs from cases.py")
        print("Loading",name,flush=True)
        cmd("NEW","OK")
        for src in lines:
            cmd(src,src)
        if name in groups:
            mode=name.split("_")[0].upper()
            run()
            for n,(expr,target) in enumerate(groups[name],2):
                value=line()
                record(name,n*10,mode,expr,target,value,
                       math.isclose(numeric(value),target,abs_tol=1e-9,rel_tol=1e-10))
                if " at line " in value:
                    raise RuntimeError(f"Unexpected program error: {value}")
            expect("DONE")
        elif name=="domains":
            for i,(mode,expr,diagnostic) in enumerate(errors,1):
                cmd(f"T={i}",f"T = {i:.9f}")
                run()
                value=line()
                expected=f"{diagnostic} at line {10*i}"
                record(name,10*i,mode,expr,expected,value,value==expected)
                cmd("PRINT 6*7","42.000000000")
        else:
            run()
            checks=[(70,"out of range","0",lambda v:v==0),
                    (70,"minimum","[0,1)",lambda v:0<=v<1),
                    (70,"maximum","[0,1)",lambda v:0<=v<1),
                    (70,"mean","[0.4,0.6]",lambda v:0.4<=v<=0.6),
                    (80,"RND(0)","0",lambda v:v==0),
                    (80,"RND(-5)","(-5,0]",lambda v:-5<v<=0),
                    (80,"RND(10)","[0,10)",lambda v:0<=v<10),
                    (90,"MILLIS()-T","(0,10000) ms",lambda v:0<v<10000)]
            for n,expr,target,check in checks:
                value=line()
                record(name,n,"RAD",expr,target,value,check(numeric(value)))
            expect("DONE")
        output.flush()
        print("Checks",total,"failures",failures,flush=True)
    # These checks are additional to the original 672 numeric cases.
    for filename in ("pole_probe.bas", "large_output.bas"):
        cmd("NEW", "OK")
        for src in (ROOT/filename).read_text(encoding="ascii").splitlines():
            cmd(src, src)
        if filename == "pole_probe.bas":
            cmd("X=42", "X = 42.000000000")
            run()
            expect("Math domain or range error at line 30")
            cmd("PRINT X", "42.000000000")
            print("Pole diagnostic stopped at line 30 and preserved X.")
        else:
            run()
            for result in ["6227020800.000000", "4294967039.000000",
                           "4294967040.000000", "4294967041.000000",
                           "-4294967041.000000", "1.000000e+100", "-1.000000e+100",
                           "7.257416e+306", "6227020800", "4294967041.000000000000000",
                           "DONE"]:
                expect(result)
                print("Large output", result)
            cmd("FACT(13)", "6227020800.000000")
            cmd("X=-4294967041", "X = -4294967041.000000")
            cmd("PRINT X+1", "-4294967040.000000")
    cmd("NEW","OK")
    cmd("PREC 6","Precision: 6")
    cmd("RAD","Radian Mode.")
    cmd("LIST")
    print(f"{len(names)} registered functions, {total} checks, {failures} failures")
    return int(failures>0)


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("port")
    ap.add_argument("output",type=Path)
    args=ap.parse_args()
    with serial.Serial(None,9600,timeout=0.5,write_timeout=3) as device:
        device.dtr=False
        device.rts=False
        device.port=args.port
        device.open()
        with args.output.open("x",encoding="ascii",newline="") as stream:
            sys.exit(test(device,stream))
