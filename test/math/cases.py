"""Independent numeric references and reproducible numbered BASIC listings."""
import math as m
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent
groups = {}
errors = []
covered = set()


def add(group, expr, answer):
    groups.setdefault(group, []).append((expr, float(answer)))
    covered.update(re.findall(r"\b([A-Z][A-Z0-9]*)\(", expr))


def angles():
    forward = dict(SIN=m.sin, COS=m.cos, TAN=m.tan, SEC=lambda t: 1/m.cos(t),
                   CSC=lambda t: 1/m.sin(t), COT=lambda t: 1/m.tan(t))
    inverse = dict(ASIN=m.asin, ACOS=m.acos, ATAN=m.atan, ATN=m.atan,
                   ASEC=lambda x: m.acos(1/x), ACSC=lambda x: m.asin(1/x),
                   ACOT=lambda x: m.atan(1/x) if x else m.pi/2)
    for mode in ("RAD", "DEG"):
        for suffix in ("", "D"):
            group = mode.lower() + ("_degrees" if suffix else "_angles")
            degrees = mode == "DEG" or suffix
            for name, fn in forward.items():
                for a in (-390, -45, 0, 30, 60, 120, 225, 750):
                    if not a and name in ("CSC", "COT"):
                        continue
                    arg = str(a) if degrees else f"{a}*PI/180"
                    add(group, f"{name}{suffix}({arg})", fn(m.radians(a)))
            for name, fn in inverse.items():
                if suffix and name == "ATN":
                    continue
                values = [-1, -0.5, 0, 0.5, 1]
                if name in ("ASEC", "ACSC"):
                    values = [-2, -1, 1, 2]
                for x in values:
                    result = fn(x)
                    add(group, f"{name}{suffix}({x})", m.degrees(result) if degrees else result)
            for y, x in [(1,1),(1,-1),(-1,-1),(-1,1),(1,0),(0,-1),(-1,0)]:
                result = m.atan2(y,x)
                add(group, f"ATAN2{suffix}({y},{x})", m.degrees(result) if degrees else result)


def other():
    for name, fn in [('SINH', m.sinh), ('COSH', m.cosh), ('TANH', m.tanh),
                     ('ASINH', m.asinh), ('ACOSH', m.acosh), ('ATANH', m.atanh),
                     ('LN', m.log), ('LOG', m.log10), ('LOG2', m.log2),
                     ('EXP', m.exp), ('SQRT', m.sqrt), ('SQR', m.sqrt),
                     ('RAD', m.radians), ('DEG', m.degrees)]:
        for x in (-5, -1, -0.75, 0, 0.125, 0.5, 1, 2, 5, 10):
            try:
                value = fn(x)
            except ValueError:
                continue
            add("rad_scientific", f"{name}({x})", value)
    for x in (-4.9, -2.5, -1.5, -0.5, -0.01, 0, 0.01, 0.5, 1.5, 2.5, 4.9):
        for name, value in dict(ABS=abs(x), FLOOR=m.floor(x), CEIL=m.ceil(x),
                                ROUND=m.copysign(m.floor(abs(x)+0.5), x),
                                INT=m.trunc(x), FIX=m.trunc(x), FRAC=m.modf(x)[0],
                                SGN=(x>0)-(x<0), NOT=int(not x)).items():
            add("rad_rounding", f"{name}({x})", value)
    for a,b in [(3,4),(-3,4),(-2,-8),(0,0),(0.5,0.5),(8,0)]:
        for key,fn in [("MIN",min),("MAX",max),("HYPOT",m.hypot)]:
            add("rad_arithmetic", f"{key}({a},{b})", fn(a,b))
    for a,b in [(2,-3),(-2,3),(-2,4),(9,0.5),(0,1),(3,0),(0.5,-2)]:
        add("rad_arithmetic", f"POW({a},{b})", m.pow(a,b))
    for n in (0,1,2,5,10,12,25,100,170):
        scale = max(0, len(str(m.factorial(n)))-5)
        add("rad_arithmetic", f"FACT({n})/(10^{scale})", m.factorial(n)/10**scale)
    for expr, expected in [
            ("PI",m.pi),("E",m.e),("2+3*4",14),("2^3^2",512),("-2^2",-4),
            ("2^-3",0.125),("(-7)%3",-1),("5.5%2",1.5),("1/8",0.125),
            ("2<3",1),("2<=2",1),("2>3",0),("2>=2",1),("2<>2",0),("2=2",1),
            ("1 AND 0",0),("0 OR 2",1),("1 XOR 1",0),
            ("FRE()>=0",1),('LEN("ESP32")',5),('ASC("Z")',90),('VAL("-12.75")',-12.75),
            ('INSTR("ABCABC","BC")',2),('INSTR(3,"ABCABC","BC")',5),
            ("LN(EXP(3))",3),("LOG2(1024)",10),("LOG(1000)",3),
            ("SIND(90)",1),("COSD(180)",-1),("SIND(360)",0),
            ("SIN(PI/2)",1),("COS(PI)",-1),("SIN(0.8)^2+COS(0.8)^2",1),
            ("HYPOT(10^200,10^200)/(10^200)",m.sqrt(2)),
            ("HYPOT(10^-200,10^-200)/(10^-200)",m.sqrt(2)),
            ("RAD(10^308)/(10^308)",m.pi/180),("DEG(10^306)/(10^306)",180/m.pi),
            ("SIND(10^308)",m.sin(m.radians(m.fmod(1e308,360)))),
            ("POW(10,-8)*10^8",1),("SQRT(10^-100)*10^50",1),
            ("TAND(89.9)",m.tan(m.radians(89.9))),
            ("TAND(90.1)",m.tan(m.radians(90.1))),
            ("ATANH(0.999)",m.atanh(.999)),("ACOSH(1.0001)",m.acosh(1.0001))]:
        add("rad_combinations", expr, expected)


def invalid():
    domain = "Math domain or range error"
    for expr in ("SQRT(-1)", "SQR(-1)", "LOG(0)", "LN(-1)", "LOG2(0)",
                 "ASIN(1.01)", "ACOS(-1.01)", "ASIND(-2)", "ACOSD(2)",
                 "ASEC(0)", "ACSC(0.5)", "ASECD(-0.5)", "ACSCD(0)",
                 "ACOSH(0.9)", "ATANH(-1)", "ATANH(1)", "ATANH(2)",
                 "FACT(-1)", "FACT(171)", "EXP(710)", "SINH(1000)", "COSH(1000)",
                 "POW(-2,0.5)", "POW(0,-1)", "10^309", "DEG(10^308)",
                 "CSC(0)", "COT(0)", "CSCD(0)", "COTD(0)"):
        errors.append(("RAD",expr,domain))
    for expr in ("1/0","1%0"):
        errors.append(("RAD",expr,"Division by zero"))
    # Mathematical poles must not be reported as finite function values.
    for name, deg, rad in [("TAN",90,"PI/2"),("SEC",90,"PI/2"),
                           ("CSC",180,"PI"),("COT",180,"PI")]:
        errors.extend([("RAD",f"{name}({rad})",domain),("DEG",f"{name}({deg})",domain),
                       ("RAD",f"{name}D({deg})",domain)])


def listings():
    angles()
    other()
    invalid()
    for group, cases in groups.items():
        mode = group.split("_")[0].upper()
        lines = [f"10 PREC 9:{mode}"]
        lines += [f"{n*10} PRINT {expr}" for n,(expr,_) in enumerate(cases,2)]
        yield group, lines + ['4900 PRINT "DONE"']
    yield "domains", [f'{10*i} IF T={i} THEN {mode}:PRINT {expr}:END'
                      for i,(mode,expr,_) in enumerate(errors,1)]
    yield "dynamic", [
        "10 PREC 9:RAD:RANDOMIZE 2026",
        "20 T=MILLIS:C=0:L=1:H=0:S=0",
        "30 FOR I=1 TO 1000",
        "40 X=RND(1):S=S+X:L=MIN(L,X):H=MAX(H,X)",
        "50 IF X<0 OR X>=1 THEN C=C+1",
        "60 NEXT I",
        "70 PRINT C:PRINT L:PRINT H:PRINT S/1000",
        "80 PRINT RND(0):PRINT RND(-5):PRINT RND(10)",
        "90 PRINT MILLIS()-T",
        '100 PRINT "DONE"']
    covered.update(("MILLIS","RND"))


programs = dict(listings())
source = (ROOT.parent.parent / "src/Calculator.cpp").read_text()
names = set(re.findall(r'"([A-Z][A-Z0-9]*)"',source.split("f[] = {")[1].split("};")[0]))
if names - covered:
    raise RuntimeError(f"Missing function coverage: {names-covered}")
if __name__ == "__main__":
    for key,lines in programs.items():
        (ROOT / (key+".bas")).write_text("\n".join(lines)+"\n",encoding="ascii")
    print(len(names),len(programs),sum(map(len,groups.values())),len(errors))
