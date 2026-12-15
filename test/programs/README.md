# BASIC programs tested on ESP32

**24 of 24 program runs passed.** Two consecutive rounds on COM15 at 9600 baud produced identical results. The ESP32 ran yaZEKA BASIC v1.19 from revision `79ab79c`. The test additions started at `3957042`. No firmware upload or deliberate reset occurred between rounds.

| BASIC source | Output in both rounds |
|---|---|
| [sieve.bas](sieve.bas) | `168.000000 76127.000000` |
| [gcd.bas](gcd.bas) | `21.000000` |
| [factorial.bas](factorial.bas) | `3628800.000000` |
| [sort.bas](sort.bas) | `-8.000000 -2.000000 0.000000 1.000000 3.000000 7.000000 7.000000 9.000000` |
| [matrix.bas](matrix.bas) | `58.000000 64.000000 139.000000 154.000000` |
| [cube.bas](cube.bas) | `20700.000000 345.000000` |
| [reverse.bas](reverse.bas) | `NEHT;MER:23PSE 7.000000` |
| [input_total.bas](input_total.bas) | `BLUE PEN 62.500000` |
| [temperature.bas](temperature.bas) | `24.000000 18.000000` |
| [angles.bas](angles.bas) | `0.500000 90.000000 5.000000 -1.000000 180.000000` |
| [series.bas](series.bas) | `3.141393` |
| [recovery.bas](recovery.bas) | `Division by zero at line 30` |

The [serial runner](../run_programs.py) compares the program output in order, at six decimal places. Each program is followed by PRINT 6*7 to check that the interpreter accepts the next command. Sorting preserves duplicates. The prime test reports both the count and the sum. The matrix result is in row order.

For input_total the runner supplies `blue pen`, `2+3` and `12.5`. The series example approximates π with 5,000 Leibniz terms. The expected value is the finite sum. The recovery example intentionally divides by zero. It must stop at line 30, retain A = 42 and skip the final PRINT.

## Repeat the suite

Save any work first. The runner requires an idle console with an empty listing. It uses NEW between programs, clears variables, sets precision to six places and leaves the board in radian mode with an empty listing. Close other serial clients. With Python and pySerial installed, run this from the PlatformIO project root.

```powershell
python test/run_programs.py COM15
```
