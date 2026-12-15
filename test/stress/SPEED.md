# ESP32-WROOM-32D speed tests

Run with an empty listing on an idle board. The runner checks LIST, clears variables with NEW and sets PREC 6. It checks the printed result and the final counter where present. The timer includes loop setup and excludes serial loading. Each column is a single pass on COM15 at 9600 baud. Small differences may reflect timing noise.

    python -B test/stress/speed.py COM15

| Workload | Iterations | 557da1a (ms) | Prepared lines (ms) | Array and IF (ms) | Direct NEXT (ms) |
|---|---:|---:|---:| ---: | ---: |
| Empty FOR | 100000 | 8065 | 2483 | 3682 | 1039 |
| Addition | 100000 | 32262 | 3798 | 4425 | 2385 |
| Assignment | 100000 | 31711 | 3575 | 4787 | 2154 |
| Array write and read | 10000 | 6180 | 3560 | 626 | 422 |
| GOSUB, increment and RETURN | 10000 | 4311 | 1588 | 2409 | 2147 |
| IF and increment | 10000 | 5430 | 4379 | 504 | 297 |
| SIN and COS squared sum | 10000 | 4351 | 685 | 1380 | 542 |
| Three-dimensional array sum | 1200 | 583 | 85 | 100 | 67 |
| Static RAM (bytes) | | 57656 | 58104 | 58360 | 58616 |
| Flash (bytes) | | 348729 | 349565 | 350549 | 350501 |

The [combined stress run](results-79.txt) also checked overflow, BREAK, recovery and six array sums at three different cache prefill levels.

[Array and IF stress run](results-85.txt). Array and IF workloads improved substantially. Several other loops slowed down relative to the first optimization.

Prepared lines correspond to 3734bfc, array and IF to 5570969 and direct NEXT to the issue 81 commit. The final build uses 960 additional bytes of static RAM and 1772 additional bytes of flash relative to 557da1a. All eight workloads improved over baseline. The GOSUB workload remained slower than the first prepared-line build.

The [final stress test](results-81.txt) passed all checks. Six additional array timings ranged from 63 to 68 ms. Free heap went from 312524 bytes on startup to 312252 after NEW and stayed there through the timing phase. The [follow-up probe](../reliability/README.md) isolated a first-use formatting effect. The largest free block stayed at 110580 bytes.

The 16-entry line cache is indexed by program position modulo 16. Collisions fall back to parsing. It covers simple scalar assignments, NEXT, one-dimensional numeric writes and single scalar THEN assignments without ELSE. RUN and NEW reset it. General bytecode conversion, expression hashing and constant folding were not applied.
