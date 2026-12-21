# yaZEKA BASIC 1.21 · interpreter baseline

17 December 2026 · ESP32 firmware reference tag `v1.21-benchmark-base` (0e885d1) · workloads 2384250

## Findings

The Windows x64 MSVC host ran both factorial listings for eight inputs. Each of two passes checked 192 complete results against Python math.factorial, including the profiling runs. The second pass exercised automatic comparison against the first. Neither pass used a serial device.

| Optimized listing | Cold median (µs) | Warm median (µs) | Cold misses | Warm misses |
|---|---:|---:|---:|---:|
| 10! | 63.0 | 19.3 | 11 | 0 |
| 100! | 286.1 | 237.0 | 14 | 0 |
| 500! | 4571.2 | 4539.5 | 14 | 0 |
| 1000! | 22830.2 | 22774.8 | 14 | 0 |

For 1000! the second warm median was 23063.2 µs (+1.27%). Run-to-run variation exceeds the first pass cold/warm gap. For 10! the setup cost is substantial. CLEAR also clears variables, so the gap cannot be attributed entirely to expression compilation.

### Where time goes

In the separate warm 1000! profile, each of these [BASIC statements](../../test%20progs/programs/factorial_fast.bas) ran 69,416 times.

| Line | Operation | Share of profiled statement time |
|---|---|---:|
| 180 | R(J)=X-C*B | 32.66% |
| 160 | X=R(J)*M+C | 28.36% |
| 170 | C=INT(X/B) | 22.14% |
| 190 | NEXT J | 7.52% |

The three assignments account for 83.16%. Their times include statement dispatch, arithmetic and expression evaluation. Isolate scalar evaluation, array indexing and assignment cost before selecting an optimization. Increasing cache capacity has little support here. All 283,109 warm numeric slot evaluations hit the cache, with zero streamed fallbacks. For warm 10!, line 130 takes about 34% in a single short trace. Recheck on ESP32 before relying on that estimate.

### Memory

The optimized 1000! computation made 7,650 host C++ allocation requests and 10,715 substring calls warm. The original made 590,359 requests and 1,489,139 substring calls. One substring call does not necessarily allocate. Peak additional live requested bytes for the optimized computation were 3,487 cold and 160 warm. This excludes the initial listing and DIM, which run before timing, and excludes stack, allocator overhead and direct C allocations.

The normal esp32dev build passed test/verify.cmd at 49,244 bytes static RAM and 374,041 bytes flash, unchanged from the tagged build. [User-reported ESP32 timings](esp32-user.csv) are separate observations. Only 10! has an explicit cold/warm pair. Other cache states were unspecified. Dynamic heap and line-level timing on the physical board remain unmeasured in this pass.

## Reproduce

From the project root in an x64 Visual Studio developer command prompt:

```bat
call test\benchmark\build.cmd
python -B test\benchmark\run.py --baseline test/benchmark/baseline/summary.csv
```

The default output directory is `.pio/bench/results`. Positive delta_pct means slower. Keep the same inputs, compiler, machine and workload when comparing. Use --pairs 15 for more samples. The [reference summary](baseline/summary.csv), [raw times](baseline/samples.csv) and [per-line trace](baseline/lines.csv) are preserved separately.

Each pair starts with clearRuntime and RUN, then BREAK and RUN with the same input. RUN always clears prepared lines. The warm execution retains the expression cache. Input, DIM, clock statements and printing are excluded. The time binary measures a whole calculation with a monotonic clock. Only the profile binary enables YAZEKA_PROFILE, per-line clocks and host allocation tracking. Tracing adds overhead. The Windows Arduino shim reports millisecond ticks, so the driver measures elapsed time independently.

The original and optimized BASIC loops use different arithmetic and control flow. Compare a given listing across firmware revisions to measure interpreter changes.

## Variable array indices · follow-up to 246ac32

For a paired comparison, save the original time.exe as .pio/bench/arraybase.exe before rebuilding. Run `python -B test/benchmark/arrays.py arraybase.exe` and `python -B test/benchmark/arrays.py`, then repeat in reverse order. Each entry below averages two medians of seven warm loops of 100,000 iterations. Each loop includes arithmetic, assignment and NEXT. These are host costs.

| Loop | Before (ns/iteration) | After (ns/iteration) |
|---|---:|---:|
| Scalar read | 72.12 | 70.27 |
| Array read | 95.74 | 76.08 |
| Scalar write | 85.61 | 83.73 |
| Array write | 117.62 | 90.32 |
| Computed index write | 129.33 | 121.26 |

The optimized BASIC listing ran unchanged. Warm medians fell from 237.0 to 225.8 microseconds for 100!, 4539.5 to 4080.6 for 500!, and 22774.8 to 19896.0 for 1000!. The 10! median rose from 19.3 to 19.9 microseconds. No speedup is established for that short case. See [all measurements](arrays-summary.csv).

PlatformIO reports 49,244 bytes of static RAM and 374,421 bytes of flash (+380). No device timing was collected for this change.

## Arithmetic, linked jumps and expression preparation · #118–120

The [comparison in milliseconds](compare120.csv) uses the b0c075d timer and the updated timer on the same machine. Each timer runs six cold/warm pairs per size, then repeats in reverse executable order. All 768 complete outputs matched Python. Medians include arithmetic and interpreter dispatch. They exclude listing entry, RUN setup, INPUT, DIM and output. Timings for short cases are particularly sensitive to other processes.

| Fast listing | Before (ms) | After (ms) | Reduction |
|---|---:|---:|---:|
| 10! cold | 0.064350 | 0.021100 | 67.21% |
| 10! warm | 0.019450 | 0.013650 | 29.82% |
| 100! warm | 0.229500 | 0.142700 | 37.82% |
| 500! warm | 4.068750 | 1.872100 | 53.99% |
| 1000! warm | 20.250000 | 8.296200 | 59.03% |

To reproduce, save the timing binary built at b0c075d as .pio/bench/before118.exe, build the new revision, then run `python -B test/benchmark/compare_ms.py before118.exe time.exe`. The regular benchmark prints milliseconds and retains its existing machine-readable units for historical comparisons.

The compiler recognizes short numeric sequences and stores direct assignment hints until eviction. RUN resolves literal jump destinations. Whole statements can borrow listing storage. A lazy 1,536-byte heap buffer retains selected postfix expressions across CLEAR. This moves parsing to edit or transfer time. The buffer accepts exact keys up to 64 bytes and postfix strings up to 255 bytes. Once full, other expressions use the normal parser. NEW releases the buffer. Listing replacement rebuilds it. Old keys after individual edits are harmless but can occupy space until reset. Dynamic calls, many command operands and strings still require runtime parsing. Full source-independent bytecode (#86) remains open.

ESP32 build totals are 49,252 bytes static RAM and 377,481 bytes flash (+8 and +3,060 from b0c075d). These timings are Windows host measurements. Board latency, peak heap and upload time remain to be measured.

## ESP32-WROOM-32D hardware check · 17 December 2026

COMx, 9600 baud, [fast factorial](../../test%20progs/programs/factorial_fast.bas), CRC32 7EB79A50. The installed v1.21 build was measured before flashing 698055b. The original build revision was not exposed by INFO. Cold uses CLEAR then RUN. Warm uses BREAK then RUN with the same input. Each cell is a single device measurement in ms. Python verified all digits for all sixteen results. Printing and initial DIM were outside the timed loop.

| N | Before cold | After cold | Before warm | After warm |
|---|---:|---:|---:|---:|
| 10 | 17 | 6 | 4 | 4 |
| 100 | 72 | 44 | 57 | 42 |
| 500 | 1355 | 751 | 1342 | 749 |
| 1000 | 7480 | 3683 | 7466 | 3684 |

A further [60 cold cycles](esp32-cycles.csv) at 500! took 751 to 753 ms each. All outputs matched and every post-BREAK sample showed 310420 free bytes with a largest block of 110580 bytes. This measures retained memory between cycles. Peak heap during execution is still unknown.

## ESP32 instruction placement (#123)

Same board, program, timer boundaries and cold/warm procedure as above. All times are in ms. Each result was checked against Python's exact factorial.

| N | 0439dc5 cold | 0439dc5 warm | IRAM cold | IRAM warm |
|---|---:|---:|---:|---:|
| 10 | 6 | 4 | 5 | 3 |
| 100 | 49 | 46 | 39 | 37 |
| 500 | 1153 | 1148 | 718 | 716 |
| 1000 | 6100 | 6094 | 3597 | 3595 |

The 6094 ms result repeated before the change. The IRAM column is one paired run. With the listing loaded before RUN, free heap fell from 311764 to 309032 bytes. The final ELF uses 64987 bytes in .iram0.text. Recheck performance and heap after layout or toolchain changes.

On the intermediate 1f99e67 build, a shortened hour.bas run completed 118 blocks of 50000 iterations in 241502 ms. Every checksum was 1250025000. Free heap was 313908 bytes before and 313700 bytes with variables still live at the end. The largest block stayed at 110580 bytes. The full hour and peak heap measurements remain pending.

## Dynamic calls on ESP32-WROOM-32D (#125, 2026-12-18)

[Dynamic call loop](../../test%20progs/programs/dynamic_calls.bas) ran 1000 iterations per trial on COMx. Dragut 4.3.0 protocol1.Transfer (ecddd19) used a Python serial adapter to upload the three-character version, patch row 20 to ABCD and verify the full listing. No GUI interaction was tested. Each of six results was 81000.

| Firmware | Run 1 ms | Run 2 ms | Run 3 ms |
|---|---:|---:|---:|
| 916ce57 | 1820 | 1823 | 1823 |
| PT_CALL | 203 | 198 | 198 |

The median speedup was 9.21x for this loop. The original listing was restored and verified (7EB79A50). Cold and warm factorial runs on PT_CALL were 5/3, 38/35, 706/704 and 3569/3567 ms for 10, 100, 500 and 1000 respectively. Python verified every digit. The hour soak belongs to the previous firmware.

## Argument boundaries and simple string operands (21 December 2026)

ESP32 on COMx, 9600 baud. Five consecutive RUN commands per firmware on dynamic_calls.bas. All fifteen results were 81000.

| Build | Times in ms | Median in ms |
|---|---|---:|
| Before #130 | 191, 186, 186, 186, 186 | 186 |
| #130 only | 196, 190, 191, 191, 191 | 191 |
| #130 and #132 | 91, 87, 86, 87, 86 | 87 |

On the final firmware, 100!, 500! and 1000! cold/warm times were 36/33, 696/694 and 3542/3540 ms. All digits matched Python. Two 5535 ms smoke runs each verified 14400 calls. Free heap after NEW changed from 314532 to 314484 bytes in the first trial and remained at 314484 in the second. The largest block remained 110580 bytes at phase boundaries. See the #133 investigation below. The earlier hour test predates these changes.

## ESP32 instruction storage (#133)

COMx, 64 rows with 1, 8 or 16 copies of A=1 separated by colons. After a 200-character REM payload and NEW the free heap was 314372 bytes. Each reset restored that value.

| Instructions | Before, bytes used | Packed, bytes used | Bytes saved |
|---:|---:|---:|---:|
| 64 | 6764 | 6496 | 268 |
| 512 | 24168 | 22112 | 2056 |
| 1024 | 42600 | 38496 | 4104 |

Heap deltas include allocator rounding. The 48-byte difference came from retained DEF FN storage. Run python test/host/function_heap.py COMx on a freshly booted, idle, echo-on board with a nonempty saved program. The test clears variables and restores the listing. After the fix all 12 resets returned to 314420 bytes.

On 28b492b dynamic_calls.bas took 103, 99, 98, 99 and 99 ms versus a previous 87 ms median. Cold/warm factorial times were 37/34, 702/700 and 3556/3554 ms for 100, 500 and 1000. Every digit matched.

## Statement profiling (#134)

From the project root in an MSVC developer prompt, run the following commands.

~~~bat
if not exist .pio\bench mkdir .pio\bench
cl /nologo /O2 /EHsc /std:c++17 /Itest\host /Iinclude /Fo.pio\bench\ /Fe.pio\bench\commands.exe test\benchmark\opcode_profile.cpp src\*.cpp
.pio\bench\commands.exe
~~~

The [host measurements](commands134.csv) include the timer overhead. The driver checks the result on one discarded run and five measured runs per workload. Each line contains exactly one statement. Opcode 0 denotes an implicit assignment. The dynamic assignment took 17.923 ms for 50000 visits versus 3.545 ms for the indexed addition. These are Windows measurements. Do not infer ESP32 timings from them.

## String reads on COMx (#135)

Five consecutive runs of dynamic_calls.bas and [dynamic_long.bas](../../test%20progs/programs/dynamic_long.bas), with 4 and 250 characters respectively. Times in ms, checksums 81000 and 327000.

| Characters | Before | Final |
|---:|---|---|
| 4 | 103, 99, 98, 99, 99 | 93, 89, 89, 88, 88 |
| 250 | 205, 200, 199, 200, 200 | 94, 89, 89, 89, 88 |

The first prototype always called getOrCreateVariable and took 381 ms by median. Moving two functions to IRAM did not help. The final version checks for an existing variable before entering the creation path. VAL still copies its argument for trimming.

Ten upload/run/NEW cycles of [string_heap.bas](../../test%20progs/programs/string_heap.bas) returned 47625 each time. After warming the input buffer with a 300-character REM payload, free heap and largest block were 314308 and 110580 bytes at each reset, on both builds. This shows stable endpoints, not a measured reduction in peak fragmentation. Final factorial cold/warm results for 100, 500 and 1000 were 36/35, 704/701 and 3560/3558 ms. All digits matched.
