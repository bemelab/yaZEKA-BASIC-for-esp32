# Regression register

**Checkpoint** · `4c95853` captures the modular interpreter through review 4. Its parent `2888f20` is the last committed single-file version. Intermediate edits were combined, so individual introduction commits cannot be recovered from this history alone.

## Evidence rules

| Classification | Evidence required |
|---|---|
| Pre-existing | The same behavior or faulty implementation is present in an older identified revision. |
| Regression | Identify a formerly working case and the change that broke it. Record the last passing and first failing revisions when available. |
| Enhancement | A new rule or feature is proposed. Record the compatibility decision and an acceptance test. |
| Unconfirmed | The symptom is known but attribution is incomplete. Keep this status until evidence supports a stronger claim. |

## Historical examples

| ID | Origin | Evidence | Regression coverage at 4c95853 |
|---|---|---|---|
| 40 | Pre-existing | `2888f20:src/main.cpp` line 1580 used an absolute tolerance for equality while ordering used direct comparisons. | [All six comparisons](test/host/math_checks.cpp) |
| 46 | Regression in the fractional-step rewrite | The separate product overflowed before adding the origin. A reconstructed negative control isolates that calculation. The exact introducing commit is unavailable. | [Ascending and descending endpoints](test/host/review3.cpp) |
| 48 | Pre-existing | `2888f20:src/main.cpp` line 1656 squared both operands before computing the square root. | [HYPOT scale checks](test/host/math_checks.cpp) |
| 56 | Pre-existing | `2888f20:src/main.cpp` line 3059 accepted NEW without inspecting its arguments. | [Listing and variable protection](test/host/review4.cpp) |
| 57 | Unconfirmed origin | The later skip scanner missed conditional delimiters. No archived passing revision establishes the first regression. | [Skipped IF cases](test/host/review4.cpp) |
| 59 | Unconfirmed origin | Review 4 confirmed different evaluation behavior at cache occupancies 49 and 50. | [101 cache occupancies](test/host/review4.cpp) |
| 67 | Enhancement | The language now requires integer array bounds and coordinates. | [Fractional indices and resize preservation](test/host/review4.cpp) |

## Verification

From the repository root on Windows run `test\verify.cmd`. It locates MSVC, runs the full desktop suite and builds the esp32dev target using PlatformIO. The command reports the starting revision and working tree status. A nonzero result stops the sequence. It performs no upload and does not run board tests.

At the checkpoint the host suite passed, including 21 stack cases, 2,000 malformed expressions, 1,000 mixed-loop reset cycles, 101 cache occupancies and 2,646 fractional loop cases. The build used 57,600 bytes of static RAM and 349,557 bytes of flash. Board items 15, 18, 27 and 52 subsequently passed on revision `79ab79c`. See the [physical test report](test/results/esp32-2026-12-15/README.md).

## 72 · Stop verification on test failure

- **Classification** · Defect in the new verification wrapper under development, based on `4c95853`. The interpreter was unchanged.
- **Reproduction** · In a disposable project copy only, replace `fma(++frame.steps, step, frame.origin)` in Statements.cpp with `frame.origin + (++frame.steps * step)`. Run `test\verify.cmd`. The [endpoint checks](test/host/review3.cpp) must fail for both directions and the [decimal grid](test/host/review4.cpp) must detect a mismatch.
- **Before** · Despite the failed assertion, the prototype announced success and started PlatformIO. The batch threshold check could miss a negative Windows process status.
- **After** · Both scripts check for any nonzero result. The isolated experiment returned 1 and stopped before PlatformIO. The unchanged interpreter passed the complete host suite and esp32dev build with exit code 0.

## 73 · Physical application examples

Enhancement based on `3957042`. [Twelve BASIC programs](test/programs/README.md) passed twice on the physical board, with identical results. The suite includes interactive input, recursive calls, numeric arrays, strings and deliberate error recovery. The full desktop suite and esp32dev build also passed. No interpreter code changed.

## 74 · Physical math coverage

Enhancement based on `c7040b6`. [Ten automatic programs and one separate diagnostic](test/math/README.md) cover the 61 registered functions. Both physical runs passed 660 of 672 checks. The existing host suite and esp32dev build passed. The interpreter is unchanged.

## 75 · Trigonometric poles remain finite

Pre-existing implementation in `2888f20`. Both board runs reported ovf instead of a domain error for the same 12 expressions in [domains.bas](test/math/domains.bas). [The diagnostic](test/math/pole_probe.bas) confirmed that subsequent calculations used the stored value. Starting at 42772f8 the new [pole checks](test/host/math_checks.cpp) failed with "Undefined trigonometric pole accepted". The evaluator now checks the input modulo 180 degrees or PI before calling the math library. It raises the normal domain error and preserves assignment targets. Near-pole inputs, the full desktop suite and esp32dev build passed. Fixed in `2ef5c55`. [Physical verification](test/math/after_75_76.csv) passed all 672 checks including the 12 poles.

## 76 · Display range of finite numbers

Origin unconfirmed. On the installed board, [FACT(13)](test/math/pole_probe.txt) prints ovf although dividing the result by 100 yields the correct scaled value. Starting at 2ef5c55 the [host output check](test/host/program_checks.cpp) reproduced the failure with the Arduino print limit enabled in the substitute. PRINT, immediate expressions and assignment echo now share one renderer. It preserves fixed notation through 2^53 and uses scientific notation above that magnitude, with PREC fractional digits. The stored double is unchanged. The host suite and esp32dev build passed. Fixed in `c741524`. [Board output](test/math/after_75_76.txt) confirms FACT(13), FACT(170), assignment echo and precision boundaries.

## 77 · Combined capacity tests

Enhancement based on `5bd316a`. [Physical tests](test/stress/README.md) passed with 500 lines, 100 variables and all three stacks at depth 32. Overflow and BREAK recovery passed. The host suite and esp32dev build passed. No interpreter changes.

## 78 · Repeated evaluation under cache pressure

Resolved performance improvement from clean e6a37fe. No historical regression established. After 100 distinct literal assignments the next literal was never cached. The new test/host/math_checks.cpp assertion (exprCache[i % MAX_EXPR_CACHE].infix == expr) failed at i=100 before the fix. A FIFO ring now searches newest first and tracks which expression owns each compiled slot. Limits remain 100 postfix entries and 50 compiled entries. Three cache passes with overlapping slots, the full host suite and the esp32dev build passed via test/verify.cmd.

Hardware results for the [benchmark](test/stress/README.md) show a drop from 4,970 ms to 580.25 ms with 100 expressions preloaded. Both combined stress runs passed.

## 79–82 · Reuse parsed assignments and NEXT

Performance improvement from clean 557da1a. With A=0 and FOR I=1 TO 3, the second A=A+1 and NEXT I still split the same text. The host assertion String::substringCalls == 0 failed in control_checks.cpp before the change. A 16-entry cache now retains validated assignment operands, target indices and NEXT names for whole lines. RUN and NEW discard all entries. Misses follow the existing parser. The assertion, edit and rerun check, full host suite and esp32dev build passed. See [hardware timings](test/stress/SPEED.md).

## 85 · Prepared array writes and conditional assignments

Performance improvement from clean 3734bfc. The second B(K)=K and IF K<3 THEN A=A+B(K) still split text. The new String::substringCalls == 0 check in control_checks.cpp failed before the change. Prepared one-dimensional writes and simple conditional assignments evaluate their subscript or condition on every visit. The focused assertion, ELSE, negative index, full host suite and esp32dev build passed. See [hardware results](test/stress/SPEED.md).

## 81 · Direct FOR counter access

Performance improvement from clean 5570969. The second NEXT I in the three-iteration loop still normalized the name. String::uppercaseCalls == 0 failed in control_checks.cpp before this change. FOR records the variable index. Small integral loops advance exactly by addition until the counter changes externally. The original fused calculation handles fractional, modified and large counters. The focused check, descending and reassigned counter cases, full host suite and esp32dev build passed. [Board results](test/stress/SPEED.md).

## 93 · Prepared GOSUB and RETURN

Performance improvement from clean a81e1bb. The second GOSUB 60 and RETURN still split text. The pc, stack and zero-substring assertion in test/host/control_checks.cpp failed before caching whole-line destinations. Both paths share the original stack checks and continuation handling. The focused test including target deletion, full host suite and esp32dev build passed. COMx measured 2204 to 415 ms for 10000 calls. See [measurements](test/stress/OPTIMIZATIONS.md).

## 83 · Hashed expression lookup

Performance improvement from clean 0df4249. Reading 100 cached literals in insertion order failed the cacheProbes < 5 * MAX_EXPR_CACHE assertion in test/host/math_checks.cpp. Bucket chains verify full keys, unlink FIFO victims and reset on NEW. The new assertion, repeated wraparound, host suite and ESP32 build passed. COMx lookup workload improved from 1373 ms to 768 ms. See [measurements](test/stress/OPTIMIZATIONS.md).

## 84 · Reuse successful numeric constants

Performance improvement from clean 36690a5. Five evaluations of SQRT(144)+2^5+ABS(-3)+COS(0) failed evaluatorRuns == 1 in test/host/math_checks.cpp. Cache successful pure compiled results in spare literal space for the active angle mode. Variables, arrays, string calls, MILLIS, RND and errors remain live. Added two recent lookup positions and placed the evaluation loop and stack helpers in ESP32 instruction RAM after measuring slower array reads. The focused checks, host suite, 13032 differential cases and ESP32 build passed. COMx constant workload improved from 1759 ms to 620 ms. See [measurements](test/stress/OPTIMIZATIONS.md).

## 88 · Avoid floating-point formatting for integer string results

Resource improvement from 734c5fb. LEN("AB"), ASC("A") and INSTR("AB","B") caused three floating conversions. The original combined probe in test/host/control_checks.cpp failed with floatingFormats=3 and cacheProbes=15. Integer formatting now handles all three. VAL keeps double precision. The isolated zero-format assertion, full host suite and esp32dev build passed. The [COMx retest](test/reliability/after88.txt) recovered the full 308356-byte baseline after combined stress. Printing 5000000000 still triggers first-use floating formatter storage. The earlier eight-byte discrepancy between allocation sequences was not individually traced.

## 94 · Prepared expression lookup

Performance improvement from 1550e21. The initial combined test on 734c5fb recorded 15 cache comparisons for five operand evaluations in B(1)=I, A=B(1) and IF A>0 THEN X=A+1. Per-operand slot hints now verify the full expression before reuse. test/host/control_checks.cpp checks the five-comparison bound and forced recycling of all slots while the loop is active. Host suite, 13032 differential cases and esp32dev build passed. COMx median times over five runs improved from 430 to 379 ms for the array and 299 to 287 ms for IF. See [results](test/stress/results-94.txt).

## 107 · Evaluate numeric string calls in operand order

Pre-existing in 557da1a. At f6232cb the test/host/string_checks.cpp assertion runtimeFailed && findVariable("GHOST$") < 0 failed for PRINT 1/0+LEN(GHOST$). Eager calls also replaced division errors with later string errors. The streamed VM now executes a deferred call in sequence and preserves prior operands using a bounded stack base. Nested operands share the 100-entry stack. This removes formatting and reparsing for VAL and the issue 88 integer functions. Error order, nested calls, recovery, the full host suite and esp32dev build passed. Board confirmation is tracked in the review.

## 108 · Parse only top-level assignment separators

Pre-existing in 557da1a. On 3e65efc, capture("LEN(\"A=B\")") failed to return 3.000000 in test/host/string_checks.cpp. Console and assignment dispatch now share the quote- and nesting-aware scanner. Direct calls, array index comparisons, numbered stores, the full host suite and esp32dev build passed. See the review for board confirmation.

## 111 · Unused variable storage

Resource improvement from c2bc174. The layout assertion sizeof(Variable) < payload + alignof(Variable) failed in test/host/memory.cpp. The ESP32 ELF showed 800 bytes for an unused stringVars array and 7200 for variables. Removing the unused array, counter, unused pointer and write-only isString flag reduced the variable table to 6400 bytes. The focused check, full host suite and esp32dev build passed. Static RAM fell from 58864 to 57264 bytes. The array and string APIs are unchanged.

## 109–110 · Allocation and conversion checks

At 6a98ac5 the injected 21-byte postfix reserve failure was ignored and X=12345678901234567890 replaced X=7. The test/host/memory.cpp rollback assertion failed. Check operator and postfix writes, reserve variable names and stage strings before creating slots. VAL accepts a leading numeric prefix and returns zero without one. FACT truncates before validation. CHR$(0) is consistently empty. The host suite including simulated failures and ESP32 build passed. These tests cover selected allocation sites, not exhaustive allocator failure.

## 97-99 / 86 · Paged listing and statement VM

At bc455d9 line 501 failed the extended capacity check. Compile statement opcodes and branch offsets on edit and allocate pages on demand. Host program_checks covers 1000 lines and rejection of line 1001. verify.cmd and 13032 differential runs passed. No board upload. Operand parsing still uses source text.

## 100–104, 112–115 · Program commands and storage

New behavior after 3a12fa7. See docs/USER_GUIDE.md for syntax. test/host/language.cpp covers storage rollback, range editing, renumbered branches, data types, indexed transfers, DO depth, function parameters and STOP continuations. It also runs test progs/programs/language120.bas after renumbering. Host checks and esp32dev compilation passed. The differential runner matched 60fe795 in 13032 cases. NVS uses a host substitute in tests. No hardware upload.

## 116 · Transactional serial transfer

New protocol after 338777e. See docs/DARAGUT_PROTOCOL.md. test/host/input_checks.cpp covers echo, canonical CRC32, bounds, duplicate frames, bad ordering, cancellation and rollback. verify.cmd passed. The pipe-based tools/test_transfer.py recovered from injected corruption and a lost ACK. Full readbacks matched 25 lines (CE2DBDD9) and 448 lines (BD0D9EF6). No board access or Daragut GUI test.

## 117 · Variable array indices

Performance work from 246ac32. The added control_checks.cpp assertions passed before and after the change, including changing indices, array growth, rank changes, fractional indices and calculated subscripts. Prepared stores bind the index variable slot. Compiled reads combine variable lookup with one-dimensional access. verify.cmd, 13032 differential runs and 192 complete factorial checks passed. See test/benchmark/README.md for host measurements. Board timing pending.

## 118 · Short arithmetic and prepared expressions

Starting from b0c075d, test/host/control_checks.cpp verifies intermediate overflow, division by zero, preserved destinations, array reads, truncation and mismatched counters before and after optimization. Recognize arithmetic shapes at compile time and invalidate prepared slot hints on eviction and reset. verify.cmd passed. The host warm 1000! median dropped from 19.8960 to 8.7152 ms across five pairs. No board upload.

## 119 · Branch linking, NEXT and statement copies

From b6a1e14, link valid literal jumps at RUN without reporting unreachable errors. Bind prepared NEXT to the expected counter slot. Borrow whole-line text and avoid redundant argument slicing. Control, input and language tests passed, including edits and GOSUB continuations. verify.cmd passed and the warm fast 1000! median reached 8.2018 ms on Windows. No board upload.

## 120 · Bounded edit-time postfix preparation

From 9ab5066, test/host/control_checks.cpp checks deferred errors, variable creation, CLEAR, edits, and released records. The speculative parser never evaluates operands. A failed preparation falls back to parsing at execution. Host tests, esp32dev build, 13032 differential runs and the paired comparison passed. See test/benchmark/compare120.csv. No hardware upload.

## 121 · Smart Upload

From 698055b. Clone the active listing only after a base CRC match. Apply changed rows and deletions, then check the final CRC before commit. verify.cmd and tools/test_transfer.py passed. On COMx, the device rejected a stale base and incorrect final CRC, accepted a delete, insert and replacement, then restored the original 32 lines with CRC 7EB79A50. Python client tested. Dragut GUI integration pending.

## 122 · Optional authenticated serial build

Starting from 1f99e67, add a separate esp32auth profile with a private build-time device key. Default esp32dev stays open. Windows tests in tools/test_auth.py checked rejection of unsigned commands, wrong key, replay and tampering plus authorized upload, logout and reconnection. Both ESP32 environments compiled. The authenticated firmware has not been flashed. See docs/AUTH_BUILD.md for limitations.

## 86 · Decouple the program listing from instruction execution

At 4f1485a6, removing editor text after compilation in test/host/language.cpp failed at DATA line 10. Instructions now own trimmed operands. The test, verify.cmd, 13032 differential runs, both builds, authentication, transfers and 192 host factorial checks passed. On ESP32 the 32-line listing used 1152 extra heap bytes compared with 698055b. Two 1000! warm runs took 6094 ms versus 3684 ms before the intervening changes. Investigate code placement before release. Runtime operand parsing remains for dynamic expressions.

## 123 · Recover ESP32 factorial throughput

At 0439dc5, warm 1000! took 6094 ms twice vs 3684 ms on 698055b. Moving eight frequently used functions into IRAM reduced this to 3595 ms at a cost of 2732 free heap bytes. The exact original slowdown mechanism is unconfirmed. See test/benchmark/README.md. Both firmware profiles built and verify.cmd passed. On esp32dev, the 448-line algorithm suite matched all 148 output lines. A verified one-line patch on 1000 rows changed free heap from 232896 to 232900 bytes but reduced the largest block from 110580 to 86004 bytes. Monitor repeated patches for fragmentation. Restored CRC32 7EB79A50.

## 125 · Compile dynamic numeric calls

At e63810a, test/host/language.cpp failed at exprCacheCount == 1 after evaluating 2+LEN(S$)*3. Dynamic calls bypassed the expression cache by design. This enhancement adds PT_CALL with an offset into owned postfix text, evaluates arguments on every invocation and protects live callers against eviction. Arguments still use the existing runtime parsers. Long expressions retain streaming fallback. The new tests check instruction execution, changing values, nested calls, quoted parentheses, eviction and fallback. verify.cmd and 13032 differential cases passed. See test/benchmark/README.md for separate hardware results.

## 126 · Invalidate cached function calls on definition reset

Confirmed at ac4d9d7. Run 10 DIM FNQ(2):FNQ(1)=73 and 20 DEF FNQ(X)=X+1:Y=FNQ(1), then add 30 END and enter Z=FNQ(1). The test/host/language.cpp assertion !runtimeFailed && getVariableValue("Z")==73 failed with Expected string expression. The edit discarded the definition but left the call instruction. resetFunctions now clears the expression cache only when definitions exist. The edit, redefinition, break and ordinary warm-cache checks passed with test/verify.cmd and the esp32dev build. No physical test of this change yet.

## 130 · Compile call argument boundaries

At f6be64b the new test/host/language.cpp assertion argumentScans == scans failed. Store the opening delimiter and up to three parameter ends in the existing eight-byte literal cell. Nested expressions still evaluate at runtime. Host tests, esp32dev build and 13032 differential cases passed. The ESP32 returned 81000 each time. Five runs took 191/186/186/186/186 ms before and 196/190/191/191/191 ms after. This isolated change reduced delimiter scans but cost 5 ms by median.

## 132 · Specialize single string arguments

At b73304a, stringTermScans == terms in test/host/language.cpp failed because each LEN, ASC and VAL called the general string parser. Compiled calls now mark simple quoted literals and variable names in an unused delimiter field. Values are read on each execution and nesting checks are retained. Complex arguments still use the general evaluator. The focused assertion, verify.cmd, esp32dev and 13032 differential cases passed. Device results for dynamic_calls.bas were 91/87/86/87/86 ms with checksum 81000 throughout.

## 133 · Reduce instruction metadata

At e35e8fa the new test/host/language.cpp offset assertion failed at 12 bytes. Six ten-bit fields now occupy two 32-bit words. Tests cover 512-byte spans and destination 1000. Both maxima are guarded at compile time. verify.cmd, esp32dev and 13032 differential runs passed. On COMx, 64 rows of 16 assignments used 42600 bytes before and 38496 after, with 314372 free bytes after NEW in both trials. The measured gain includes allocator effects.

## 133 · Release retained DEF FN text

At 6157b5b, test/host/function_heap.py on COMx found that increasing body lengths reduced free heap after NEW from 313652 to 312884 bytes across 16 definitions. Repeating the same sizes did not cause further loss. ESP32 String move assignment can reuse an existing buffer for an empty value. resetFunctions now releases each string explicitly. The full host suite and esp32dev build passed. After flashing, all 12 short and long trials returned to 314420 bytes. Two shortened dynamic runs returned to 314500 bytes instead of dropping 48 bytes. This addresses retained capacity in the function table only.

## 135 · Avoid copying string variables for LEN and ASC

At 71401c7, test/host/language.cpp failed stringReadsByValue == copies. The compiled path now reads the current string by reference, looks up an existing variable before creating it and checks for lookup failure. The long-to-empty transition, verify.cmd, esp32dev and 13032 differential runs passed. See test/benchmark/README.md for the long-string, heap and factorial checks on COMx.

## 136 · Reserve postfix extension banks (enhancement)

At clean checkpoint 955e522, 2+3*4 already returned 14. Reserve 0xF0..0xFF without enabling any bank. All 87 base codes retain their order. The second byte holds either a signed index/offset or a future unsigned subopcode. test/host/language.cpp checks 0xEF, 0xF0, 0xFF, both field ranges and expression compatibility. test/verify.cmd passed before and after (host and esp32dev). No hardware tests.

## 137 · Inspect compiled statements and existing postfix data (enhancement)

Starting at clean 9e24c2c, test/host/language.cpp failed the assertion that the response contained "10 12 LET A=2+3*4". The standalone idle DISASM request now reads existing instructions and expression cache entries without evaluating, linking or changing the listing. Tests cover multiple statements, both IF branches, no variable creation, preserved cache and STOP/CONT. test/verify.cmd passed the focused check, full host suite and esp32dev build. The Windows console bridge also passed the Dragut integration test. No physical board was accessed.

## 138 · Non-executing serial status probe (enhancement)

At clean ec4df59, test/host/language.cpp failed the expected framed READY reply because ENQ was ignored. ENQ now reports READY, RUNNING, INPUT or BUSY without submitting a line. The test sends ENQ between the digits of 42 during INPUT, checks partial command preservation and verifies recovery. Full host tests and esp32dev passed via test/verify.cmd. On COM15, the restored 32-line program matched the backup byte for byte (CRC32 7EB79A50). Dragut 4.5.2 detected READY automatically, enabled Upload and downloaded the same listing.

## 139 - Live serial baud negotiation (enhancement)

At clean 1752e1c, test/host/language.cpp:93 failed the expected YZB 115200 READY assertion on NUL. The default is now 115200. Confirmation is required within two seconds or the session falls back to 9600. Tests cover handshake, timeout, invalid speeds and INPUT. Host suite and esp32dev passed test/verify.cmd. Dragut passed 30 tests with the rebuilt bridge.

Hardware: COM15 backup and restored upload matched 32 lines (CRC32 7EB79A50). Dragut detected 115200 from 9600, downloaded the same listing at every supported speed, recovered to 9600 after a suppressed confirmation and disassembled 38 commands at 115200. NVS persistence across power cycles was not tested.

## 140 - Precompile numeric postfix before RUN (enhancement)

Starting at clean 101583e, test/host/control_checks.cpp:68 failed
String::literalReads == 0 for A=2 followed by B=A*4+3. The VM already
used numeric tokens, but the first evaluation parsed cached postfix text.
The existing 1536-byte bank now also holds optional numeric instructions.
Names bind after CLEAR. DISASM retains the original text. Long, dynamic
or uncached expressions retain the normal compiler and streaming paths.
The tradeoff is fewer distinct precompiled entries within the same budget.

test/verify.cmd passed host tests and esp32dev. Host tests check opcode
layout, bounded writes, shifted variable indices and no literal conversion
at RUN. Windows MSVC /O2 timing for 100! lines 110 through 230 (10 groups
of 301 cold/warm pairs per version, alternating versions, median of group
medians) was 133/119 us before and 128/118 us after. Cold numeric text
conversions fell from six to zero. Host timings do not predict ESP32 times.
No hardware was used for these measurements.

## New entry template

- ID and classification
- Starting revision and any relevant uncommitted changes
- Minimal input, expected result and actual output
- Failing assertion and test file before the correction
- Cause and compatibility impact
- Passing focused check, full host results and build result
- Commit subject with issue ID and any remaining hardware checks

See [the change workflow](AGENTS.md). Keep each entry with its correction. Use the issue ID in the commit subject to look up its hash without modifying an existing commit.
