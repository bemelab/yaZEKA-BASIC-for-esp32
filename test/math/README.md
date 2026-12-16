# ESP32 math verification · 15 December 2026

**672 of 672 checks passed on COM15 after fixes #75 and #76.** The physical board ran revision `c741524` at 9600 baud. All 12 former failures now report the expected domain error. The 660 other checks remained green. Both additional diagnostic programs and the 12 application examples passed. The host suite and esp32dev build also passed.

[Updated results](after_75_76.csv) · [Board diagnostics and application output](after_75_76.txt) · [Large output program](large_output.bas)

## Baseline before the fixes

**660 of 672 checks passed per run.** The board used yaZEKA BASIC v1.19 on COM15 at 9600 baud. The installed interpreter came from commit `79ab79c`. Test development started at `c7040b6`. No firmware replacement was needed.

[First run](run1.csv) · [Second run](run2.csv) · [Diagnostic transcript](pole_probe.txt)

## Coverage

The generator compares its cases with the names in Calculator.cpp. Version 1.20 adds FRE() to the generator for 62 names. The historical board results below cover the earlier 61 functions, including the four numeric string functions, NOT, RND and MILLIS. Constants, arithmetic, comparisons and logical operators have additional cases. The total counts individual checks, not distinct functions.

| BASIC listings | Checks per run | Passed before fixes |
|---|---:|---:|
| [RAD](rad_angles.bas) and [DEG](deg_angles.bas) trigonometry, inverse functions and quadrants | 172 | 172 |
| Explicit degree functions under [RAD](rad_degrees.bas) and [DEG](deg_degrees.bas) | 162 | 162 |
| [Hyperbolic, log, exponential, roots and angle conversion](rad_scientific.bas) | 110 | 110 |
| [Rounding, signs, fractions and NOT](rad_rounding.bas) | 99 | 99 |
| [Min, max, norms, powers and factorials](rad_arithmetic.bas) | 34 | 34 |
| [Operators, identities, large and small values](rad_combinations.bas) | 43 | 43 |
| [Invalid inputs, overflow and exact poles](domains.bas) | 44 | 32 |
| [Random samples and elapsed time](dynamic.bas) | 8 | 8 |

## Resolved findings and original evidence

- [x] 🟢 **75 · Reject exact trigonometric poles.** The new diagnostic stopped at line 30 and kept X = 42. The following observations describe the baseline. The same 12 cases failed in both runs. For each row, a mathematical pole should stop execution with a domain error at its BASIC line. Every case printed `ovf` instead. Each was followed by a successful recovery check.

| Radian expression | DEG expression | Explicit degrees | Lines |
|---|---|---|---|
| TAN(PI/2) | TAN(90) | TAND(90) | 330–350 |
| SEC(PI/2) | SEC(90) | SECD(90) | 360–380 |
| CSC(PI) | CSC(180) | CSCD(180) | 390–410 |
| COT(PI) | COT(180) | COTD(180) | 420–440 |

The separate [diagnostic](pole_probe.bas) stored TAN(90) in X and printed X divided by 10^16 as 1.633123935. Execution reached CONTINUED. The interpreter used a large finite approximation. The old evaluation path used a floating-point tangent or tests a computed denominator for exact zero. The new guard preserves the passing 89.9° and 90.1° cases.

- [x] 🟢 **76 · Display large finite values.** FACT(13) now prints 6227020800.000000 and FACT(170) prints 7.257416e+306 at PREC 6. Original evidence follows. The same diagnostic printed ovf for FACT(13), but FACT(13)/100 printed 62270208.000000000. The implied factorial is 6,227,020,800. The installed Arduino ESP32 Print implementation emits ovf for magnitudes above 4,294,967,040. The new renderer uses scientific notation above magnitude 2^53. This display case is separate from the 672 automated checks.

## Method and limits

Python provides the numeric references. The serial runner uses nine decimal places, absolute tolerance 1e-9 and relative tolerance 1e-10. It follows this dialect's truncating INT and FIX, signed FRAC, ties-away-from-zero ROUND and signed reciprocal ATAN convention for nonzero ACOT. Very large or small finite values are scaled before printing. The 620 finite numeric checks include both angle modes. A 1,000-sample random range and mean check is a smoke test, not a statistical certification. MILLIS measures the loop and serial output together.

## Repeat on an idle board

Save any program and variables first. The runner checks for an empty listing before NEW. It clears variables, runs the ten generated programs and two additional diagnostics, then restores RAD and PREC 6 on normal completion. It exits with status 1 if any check failed. Use a fresh CSV filename for each run. The extra diagnostics check preservation of X, both signs at the print boundary, precision settings, immediate expressions and assignment echo. In domains.bas, set T to 1 through 44 before RUN to select a case.

```powershell
python -B test/math/run.py COM15 results.csv
```

[Reference generator](cases.py) · [Serial runner](run.py). Run `python -B test/math/cases.py` only when regenerating the ten automated listings. The runner checks them against the generator before use.
