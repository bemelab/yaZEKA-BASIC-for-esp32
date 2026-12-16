# Review 96 · ESP32 BASIC after the cache changes

The [19-case host probe](audit.cpp) checked 557da1a, 734c5fb and 21abc8a. Both confirmed issues appear in all three [transcripts](audit-before.txt). Use python -B test/reliability/audit.py from an x64 Visual Studio developer prompt. The host clock is simulated.

## Findings

| Priority | Area | Observation | Evidence |
|---|---|---|---|
| High · 107 | Calculator and Expressions | Numeric string calls run during conversion to postfix. A later operand can allocate a variable or replace an earlier error. | PRINT 1/0+LEN(GHOST$) leaves GHOST$ allocated. PRINT 1/0+LEN(SPACE$(256)) reports String too long. |
| High · 108 | Console and Assignments | The first equals sign can occur inside a quoted argument or a subscript. | LEN("A=B") fails with Reserved numeric name. The PRINT form returns 3. |
| Medium · 109 | Calculator and Variables | Some String concatenations and variable name copies lack a final length check under allocation failure. | Static risk only. Test before increasing capacity. |
| Medium · 110 | StringFunctions and host shim | Embedded zero handling, partial numeric strings and fractional factorial arguments need documented behavior. | Host VAL("12x") returns 12 and FACT(-0.5) returns 1. These are compatibility observations. |
| Low · 111 | Variables | The standalone stringVars array and stringVarCount have no readers. strArrayData is initialized but unused. | Check the linker map before claiming RAM savings. |

## Verification and open work

- [x] 🟢 Program and Execution retain sorted lines and statement continuations. A conditional GOSUB returned to the expected loop in the probe. Skipped IF branches with unbalanced loops remain restricted.
- [x] 🟢 Statements and PreparedLines share stack checks. Issue 94 verifies the expression key after all 100 slots are recycled.
- [x] 🟢 Arrays checks rank and bounds before offset access. Prepared stores retain automatic growth. See [timings](../stress/results-94.txt).
- [x] 🟢 Commands and Console use separate dispatch paths. Paired direct and PRINT checks exposed issue 108.
- [x] 🟢 The main loop polls serial after each numbered line. BREAK at peak depth passed in the [issue 88 run](after88.txt). One long compound statement can still delay polling.
- [x] 🟢 Host assertions, the esp32dev build and 13032 comparisons against 60fe795 passed at 21abc8a. Comparison alone cannot detect a defect shared by both versions.
- [ ] 🔴 Exercise low-memory conditions on ESP32 and validate allocation rollback.
- [ ] 🔴 Define ambiguous numeric conversions before changing them.
- [x] 🟢 Checked unused storage in the firmware map and removed it in 920652f.

## Follow-up changes

- [x] 🟢 88. At 1550e21 integer string functions no longer invoked floating formatting. [Raw measurements](after88.txt) show complete recovery after the 500-line run. The earlier eight-byte discrepancy has no separate allocation trace.
- [x] 🟢 94. At 21abc8a prepared statements verify each cached operand index. Five-run medians improved from 430 to 379 ms for the array and 299 to 287 ms for the condition.
- [x] 🟢 95. The [hour test](hour.txt) completed 80 million iterations at 21abc8a. Both clean heap samples were 308356 bytes.
- [x] 🟢 107. At 3e65efc the evaluator defers string calls to their operand position and preserves parent operands. Nested calls share a bounded 100-value stack. Direct numeric values avoid the formatting step entirely.
- [x] 🟢 108. At c2bc174 immediate and stored assignments use a quote-aware, depth-aware separator.
- [x] 🟢 111. At 920652f the ELF no longer contained the unused 800-byte string table. The variable array fell from 7200 to 6400 bytes. PlatformIO reported 57264 bytes static RAM and 351885 bytes flash.

The full host suite and 13032 comparisons against 60fe795 passed on the final source. The [physical checks](review_board.py) at 920652f verified quoted equals signs, nested operands, error order, 100 usable variables after a failed expression and retention of D(3) after rejected DIM and growth requests. The [serial log](review-board.txt) shows a 64-byte change after longer input, consistent with the input buffer. A rejected allocation above the largest block does not simulate arbitrary string allocation failures.

The [final timing and stress run](stress-96.txt) at 920652f measured medians of 379 ms for arrays and 288 ms for IF over five trials. The 500-line listing, 101st variable rejection, all three stack limits, BREAK and the six checksum trials passed. The initial and final free heap samples were both 309716 bytes. Repeat the board checks on an idle WROOM with no unsaved data using these commands from the project root.

    python -B test/reliability/review_board.py COM15
    python -B test/stress/speed.py COM15 5 array branch
    python -B test/stress/run.py COM15

## Architecture sequence

Keep the editable listing for LIST and diagnostics. Establish instruction offsets and invalidation rules for edits before expanding token storage (#97). Check peak memory and failure rollback (#98) before raising the 500-line limit (#99). Compare any bytecode implementation (#86) with the same control-flow, precision and hardware tests.
