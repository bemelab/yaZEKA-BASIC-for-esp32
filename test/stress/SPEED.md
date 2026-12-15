# ESP32-WROOM-32D speed tests

Run with an empty listing on an idle board. The runner checks LIST, clears variables with NEW and sets PREC 6. It checks the printed result and the final counter where present. The timer includes loop setup and excludes serial loading. Each column is a single pass on COM15 at 9600 baud. Small differences may reflect timing noise.

    python -B test/stress/speed.py COM15

| Workload | Iterations | 557da1a (ms) | Prepared lines (ms) | Array and IF (ms) |
|---|---:|---:|---:| ---: |
| Empty FOR | 100000 | 8065 | 2483 | 3682 |
| Addition | 100000 | 32262 | 3798 | 4425 |
| Assignment | 100000 | 31711 | 3575 | 4787 |
| Array write and read | 10000 | 6180 | 3560 | 626 |
| GOSUB, increment and RETURN | 10000 | 4311 | 1588 | 2409 |
| IF and increment | 10000 | 5430 | 4379 | 504 |
| SIN and COS squared sum | 10000 | 4351 | 685 | 1380 |
| Three-dimensional array sum | 1200 | 583 | 85 | 100 |
| Static RAM (bytes) | | 57656 | 58104 | 58360 |
| Flash (bytes) | | 348729 | 349565 | 350549 |

The [combined stress run](results-79.txt) also checked overflow, BREAK, recovery and six array sums at three different cache prefill levels.

[Array and IF stress run](results-85.txt). Array and IF workloads improved substantially. Several other loops slowed down relative to the first optimization.
