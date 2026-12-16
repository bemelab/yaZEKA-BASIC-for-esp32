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
- [ ] 🔴 Check unused storage in the final firmware map.

## Architecture sequence

Keep the editable listing for LIST and diagnostics. Establish instruction offsets and invalidation rules for edits before expanding token storage (#97). Check peak memory and failure rollback (#98) before raising the 500-line limit (#99). Compare any bytecode implementation (#86) with the same control-flow, precision and hardware tests.
