# ESP32-WROOM-32D performance measurements

One checked pass per build on COM15 with speed.py at 9600 baud. Timings in milliseconds exclude serial transfer. The lookup test preloads K+1 before 38 other expressions and reuses it 30000 times. The constant test evaluates the same numeric expression 30000 times. See [the original suite](SPEED.md) for the other workloads. Small differences may reflect measurement noise.

## Summary

| Workload | Before (ms) | Final (ms) |
|---|---:|---:|
| 10000 subroutine calls with increment | 2204 | 416 |
| 30000 repeated lookups | 1372 | 717 |
| 30000 constant evaluations | 1758 | 620 |
| 1200 three-dimensional reads | 68 | 68 |
| 10000 one-dimensional writes and reads | 422 | 433 |
| 10000 conditional increments | 297 | 303 |

The first constant-cache build took 97 ms for the three-dimensional read test. Tracking the most recent hit and placing stack helpers in instruction RAM brought this to 81 ms. The final build tracks two recent hits and runs the evaluator in instruction RAM. The one-dimensional array and conditional tests were slightly slower than the starting build on this pass.

PlatformIO reported 240 more bytes of static data RAM and 1100 more bytes of flash than the starting build. The final .iram0.text section is 61615 bytes. The [final stress log](results-84.txt) shows 308356 free heap bytes at entry, 4168 fewer than the [previous version](results-81.txt). After NEW the final build held steady at 308084 bytes. All six checked sums passed in 62 to 68 ms. Stack limits, BREAK and recovery passed.

The host suite and ESP32 build passed. Running python -B test/reliability/compare.py --working-tree from the developer prompt compared this build to 60fe795. All 13032 cases matched. Constant reuse applies to successful compiled numeric expressions with spare literal storage in the same angle mode. It does not simplify constant subtrees inside variable expressions.

## Individual measurements

### Before changes

Static RAM 58616 bytes. Flash 350501 bytes.

    empty 1039.0
    add 2385.0
    assign 2153.0
    array 422.0
    call 2204.0
    branch 297.0
    trig 542.0
    cache 68.0
    lookup 1372.0
    constant 1758.0

### Issue 93

Static RAM 58616 bytes. Flash 350809 bytes.

    empty 1039.0
    add 2385.0
    assign 2154.0
    array 421.0
    call 415.0
    branch 298.0
    trig 542.0
    cache 82.0
    lookup 1373.0
    constant 1758.0

### Issue 83

Static RAM 58840 bytes. Flash 351069 bytes.

    empty 1039.0
    add 2385.0
    assign 2153.0
    array 413.0
    call 415.0
    branch 311.0
    trig 542.0
    cache 82.0
    lookup 768.0
    constant 1759.0

### Issue 84 with recent lookups and instruction RAM

Static RAM 58856 bytes. Flash 351601 bytes.

    empty 1039.0
    add 2385.0
    assign 2154.0
    array 433.0
    call 416.0
    branch 303.0
    trig 543.0
    cache 68.0
    lookup 717.0
    constant 620.0
