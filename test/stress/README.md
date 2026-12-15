# Combined ESP32 load and cache timing

Physical ESP32-WROOM-32D on COM15 at 9600 baud, yaZEKA BASIC v1.19 revision `c741524`. Test baseline `5bd316a`. [Serial test results](results.txt)

## Simultaneous limits

The [500-line listing](combined.bas) holds 64 strings of 255 bytes, an 8,000-cell numeric array, 32 active FOR counters and three working variables. Line 500 runs with 32 FOR, 32 WHILE and 32 GOSUB frames active. These are three distinct interpreter stacks.

- The first pass filled the array and printed 54722, 394, 255 and 1. The next run retained the array, summed all cells and printed 4031534, 394, 255 and 1. Both matched the independent Python totals.
- Adding line 501 and variable 101 produced the expected diagnostics.
- The runner replaced line 500 in turn to attempt one extra FOR, WHILE and GOSUB. Each excess frame was rejected at line 500. BREAK cancelled INPUT at peak depth. Restoring the original last line and bypassing initialization gave the initial checksum again.
- Free heap was 313,156 bytes before loading, 226,764 under load and 313,156 after NEW. The largest free block stayed at 110,580 bytes at all samples. No unexpected reset occurred.

## Cache timing

[The same 1,200-read program](cache.bas) ran twice after each prefill. All six totals were 10. Times came from MILLIS on the board and exclude serial loading.

| Distinct literal expressions preloaded | First run | Second run | Mean |
|---:|---:|---:|---:|
| 0 | 638 ms | 632 ms | 635 ms |
| 50 | 1,831 ms | 1,827 ms | 1,829 ms |
| 100 | 4,970 ms | 4,970 ms | 4,970 ms |

The full-cache case took 7.83 times as long as the empty-start case. The baseline [evaluator](../../src/Expressions.cpp) compiled the first 50 slots and stored up to 100 postfix expressions. Further misses ran uncached. These measurements apply to this workload on this board. They do not isolate the cost of each evaluator stage.

## Issue 78 retest

Two consecutive complete runs on COM15 with the fix based on e6a37fe. [Raw results](results-78.txt). All 12 sums were 10.

| Prefill | Baseline mean | Four trials (ms) | New mean |
|---:|---:|---|---:|
| 0 | 635 ms | 582, 578, 582, 578 | 580 ms |
| 50 | 1,829 ms | 582, 578, 582, 579 | 580.25 ms |
| 100 | 4,970 ms | 582, 579, 582, 578 | 580.25 ms |

Both combined workloads passed. Free heap fell by 336 bytes during the first run and stayed at 313,212 bytes across the second run after cleanup. The cause of the initial difference is unknown. The largest free block remained 110,580 bytes.

## Repeat

Use an idle board with an empty listing. The [runner](run.py) issues NEW, clears variables and sets PREC 6. The combined test and timing phase were executed consecutively. The final runner includes both by default. Use `--cache-only` to repeat only the timing phase.

```powershell
python -B test/stress/run.py COM15
```
