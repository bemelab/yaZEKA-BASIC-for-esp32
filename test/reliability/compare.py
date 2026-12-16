"""Run from the project root in a Visual Studio developer prompt."""
from pathlib import Path
import argparse
import random
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[2]
rng = random.Random(7892)


def build(revision, directory, driver="driver.cpp"):
    paths = ["src", "include", "test/host/Arduino.h"]
    if revision == "working":
        files = sp.check_output(["git", "ls-files", "--cached", "--others",
                                 "--exclude-standard", "--", *paths], text=True)
    else:
        files = sp.check_output(["git", "ls-tree", "-r", "--name-only", revision,
                                 *paths], text=True)
    for name in files.splitlines():
        if name.endswith((".cpp", ".h")):
            dest = directory/name
            dest.parent.mkdir(exist_ok=True, parents=True)
            data = ((root/name).read_bytes() if revision == "working" else
                    sp.check_output(["git", "show", revision+":"+name]))
            dest.write_bytes(data)
    sp.run(["cl", "/nologo", "/O2", "/EHsc", "/std:c++17", "/Itest/host",
            "/Iinclude", "/Fedriver.exe", str(root/"test/reliability"/driver),
            *map(str, sorted((directory/"src").glob("*.cpp")))], cwd=directory, check=True)
    return directory/"driver.exe"


def cases():
    seen = set()
    for n in range(10000):
        a, b, c, d = rng.sample(range(1, 500), 4)
        expr, value = rng.choice([
            (f"({a}+{b})*({c}-{d})", (a+b)*(c-d)),
            (f"{a}*{b}+{c}*{d}", a*b+c*d),
            (f"ABS({a}-{b})+{c}%{d}", abs(a-b)+c%d),
            (f"MAX({a},{b})-MIN({c},{d})", max(a,b)-min(c,d)),
            (f"({a}-{b})^2+{c}/{d}", (a-b)**2+c/d),
            (f"SQRT({a}*{a})+{b}*{c}-{d}", a+b*c-d)])
        assert expr not in seen
        seen.add(expr)
        count = rng.randint(3, 8)
        lines = ["NEW","10 A=0","20 DIM B(8)",f"30 FOR I=1 TO {count}",
                 "40 X="+expr,"50 B(I)=X+I","60 IF I<3 THEN A=A+B(I)",
                 "70 NEXT I","80 PRINT X","90 PRINT A","RUN"]
        yield lines, (value, 2*value+3)
        if n % 10 == 0:
            yield ["40 X=I*2","45 X=X+1","RUN"], (2*count+1,11)
            yield ["45","40 X=1/(I-3)","RUN"], "Division by zero at line 40|"
            yield ["40 X=I","60 IF I=1 THEN A=7 ELSE A=A+1","RUN"], (count,6+count)


    # Force both 16-line preparation collisions and 100-slot expression eviction.
    for width in (15, 16, 17, 49, 50, 51, 99, 100, 101):
        body = [f"{100+k} A=A+{k}" for k in range(1,width+1)]
        total = 3*sum(range(1,width+1))
        yield ["NEW","10 A=0","20 FOR I=1 TO 3",*body,"300 NEXT",
               "310 PRINT A","320 PRINT I","RUN"], (total,4)
        yield ["101 A=A+5","102","RUN"], (total+6,4)
        yield ["102 A=A+2","101 A=A+1","RUN"], (total,4)

    # Include negative and fractional steps, writes to an active counter,
    # branch continuations, subroutines and changes in angle mode.
    yield ["NEW","10 A=0","20 FOR I=5 TO 1 STEP -2","30 A=A+I","40 NEXT",
           "50 PRINT A","60 PRINT I","RUN"], (9,-1)
    yield ["20 FOR I=0 TO 0.3 STEP 0.1","RUN"], (0.6,0.4)
    yield ["20 FOR I=1 TO 4","25 IF I=2 THEN I=3.5","RUN"], (4.5,4.5)
    yield ["NEW","10 A=0","20 FOR I=1 TO 6","30 IF I>2 THEN GOSUB 90:A=A+1",
           "40 NEXT","50 PRINT A","60 PRINT I","70 END","90 A=A+2","100 RETURN","RUN"], (12,7)
    yield ["NEW","10 FOR I=1 TO 4","20 DEG","30 A=SIN(90)","40 RAD",
           "50 B=SIN(0)","60 NEXT","70 PRINT A","80 PRINT B","RUN"], (1,0)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--working-tree", action="store_true",
                        help="Compare 60fe795 with the current source files")
    revisions = ("60fe795", "working") if parser.parse_args().working_tree else ("557da1a","60fe795")
    tests = list(cases())
    payload = "".join(line+"\n" for lines,_ in tests for line in lines).encode()
    (root/".pio").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root/".pio") as tmp:
        results = []
        for rev in revisions:
            exe = build(rev,Path(tmp)/rev)
            result = sp.run([exe], input=payload,stdout=sp.PIPE,check=True,timeout=180)
            results.append(result.stdout.decode().splitlines())
    assert len(results[0]) == len(results[1]) == len(tests)
    for i, ((lines, expected), old, new) in enumerate(zip(tests,*results)):
        assert old == new, (i, lines, old, new)
        output = new.split(";")[0]
        if isinstance(expected,str):
            assert output == expected, (i,lines,new)
        else:
            values = [float(x) for x in output.rstrip("|").split("|")]
            assert len(values)==2 and all(abs(a-b)<0.000001 for a,b in zip(values,expected)), (i,lines,new,expected)
    print(f"PASS {len(tests)} runs per revision including 10000 unique expressions, 3000 edited reruns, 1000 expected errors and 32 boundary checks")


if __name__ == "__main__":
    main()
