# Interpreter reliability checks

## Follow-up review

See [review 96](REVIEW96.md) for fixes, board evidence and remaining work. The original observations below describe earlier builds.

- [x] Issue 95 ran [hour.bas](hour.bas) on COMx at revision 21abc8a. The [log](hour.txt) records 3602891 board milliseconds and 3602.86 host seconds, 1600 blocks of 50000 iterations and 80000000 iterations in total. Each block printed its sequence and the expected sum of 1250025000. The runner validates every block and logs the first and every 60th. Free heap was 308356 bytes before the run and after NEW. The largest free block was 110580 bytes. The later parser and storage fixes received separate board checks.
- [x] To repeat, use an idle board with an empty listing and no unsaved variables. Run python -B test/reliability/hour.py COMx using pyserial. This resets variables, sets PREC 6 and occupies the serial port for about one hour. Start shortly after boot to avoid a MILLIS wrap during the test.

## Revision comparison (87, 90, 91)

Run from the repository root in an x64 Visual Studio developer prompt with Python 3.13 and Git. Use Python without -O so assertions are enabled.

    python -B test/reliability/compare.py

Add --working-tree to compare 60fe795 against the local sources instead.

The runner extracts source files from revisions 557da1a and 60fe795 into temporary directories under .pio and compiles each with its own Arduino host shim. It does not switch the working tree. The input generator uses seed 7892. Both executables receive the same BASIC listings and edits.

- [x] 10,000 distinct randomized expressions using six templates. Python checks printed results within 0.000001. Each program also stores values in an array and conditionally accumulates the first two.
- [x] 3,000 further runs after line replacements, insertions and deletions, including 1,000 expected division errors followed by recovery.
- [x] 32 additional checks cover cache boundaries, negative and fractional steps, modified loop counters, GOSUB continuation and angle modes.

All 13,032 runs per revision matched. The comparison includes printed output, errors, executed line count, final program counter, stack positions, variable values, array dimensions and contents. These are host comparisons. The generator does not exhaust the BASIC grammar or prove that shared code is error-free.

## ESP32-WROOM-32D on COMx

Run with an empty listing and no unsaved variables. All scripts issue NEW. The heap and formatting probes also reset the board. Install pyserial first.

    python -B test/reliability/board.py COMx
    python -B test/reliability/heap.py COMx
    python -B test/reliability/formatting.py COMx

### Cycles and continuous execution (89, 92)

- [x] The [cycle program](cycles.bas) printed 6 on all 1,000 runs with a fresh listing and NEW per cycle. Free heap was 312,524 bytes before the run, after cycle 1, at each 100-cycle sample and after the continuous test. The largest free block remained 110,580 bytes.
- [x] The [continuous program](soak.bas) completed 12,000,000 iterations in 284.83 seconds. It printed 12,000,000 and final counter 12,000,001. [Serial log](cycles.txt). This is a minutes-long check, not an overnight endurance test.

### Heap investigation (88)

- [x] Isolated the first-use effect and repeated the [combined stress test](../stress/combined.bas) after warming the same formatting path.
- [ ] The exact eight-byte difference between the original cold workload and the isolated probe has not been traced to an allocation.

The [original stress run](../stress/results-81.txt) went from 312,524 to 312,252 free bytes. The [staged probe](heap.txt) started with 312,588 free bytes at boot. A 47-character input retained 64 bytes in the serial input path before the comparable baseline. Longer inputs increased the retained capacity. The console assigns an empty string to its input buffer after processing each command.

The [order reversal experiment](formatting.txt) separated ordinary PRINT from floating-point formatting. PRINT 1 had no effect. The first PRINT LEN("X") retained 264 bytes and the second retained zero more. Printing 5000000000 next retained 48 additional bytes. In the opposite order, printing the large value retained 312 bytes and LEN retained zero more. Both paths use floating-point snprintf in [Calculator.cpp](../../src/Calculator.cpp) and [Console.cpp](../../src/Console.cpp). These results support one-time runtime allocation for formatting. No allocator trace was collected.

With a 47-character input and PRINT LEN(SPACE$(255)) before loading the combined workload, the free heap measured 312,260 bytes before loading, after NEW and after all six timing trials. All checks passed, including stack overflow handling and BREAK. No continuing loss appeared in the sampled workloads.

## Repeated Smart Upload checks on 916ce57

Run from the project root on an idle, unprotected board with a nonempty saved listing. Both runners replace the listing temporarily and clear runtime state. Back up anything important before testing. The automatic restoration needs an uninterrupted serial connection and power.

- Run `python tools/test_patch_heap.py COMx 200` for two identical sequences. Each odd cycle grows row 500 of 1000 REM rows. Each even cycle restores it. Every PATCH checks its final CRC. Full listing comparisons include the first change, every 50th change and the restored user program.
- In the [first trial](patch-first.csv), free heap went from 232908 to 232548 bytes. In the [repeat](patch-repeat.csv), free heap was 232916 at baseline and 232560 at both 100 and 200 changes. The largest block started at 110580 and ended at 81908 bytes in both trials. The second sequence showed no further endpoint loss. This does not exclude fragmentation with other workloads.
- Run `python -u tools/hour_restore.py COMx` with echo enabled for the hour test. It sets PREC 6, saves the original listing under .pio and verifies it after restoration. Check for PASS, Restored and Port closed separately. A running test is not a pass.
On 2026-12-17 the [916ce57 firmware soak](hour123.txt) passed all 1776 blocks (88800000 iterations in 3602274 ms). After NEW, free heap returned to 314276 bytes and the largest block remained 90100 bytes. The runner restored CRC32 7EB79A50 and closed COMx.

## Dynamic calls on ESP32 (#129)

Run python -u tools/dynamic_hour.py COMx --smoke from the project root for a short trial. Omit --smoke for 3601000 ms. Use an idle, unprotected board with echo on and a nonempty listing. The runner clears variables, sets PREC 0 and restores only the saved listing and echo state. Keep power and the serial connection available. The backup remains under .pio.

Each block changes S$ across 32 lengths and calls FNC 50 times per length. Each term is J + 1 + I + 65 + 12. The expected sum is 192000. Log columns are block, sum, free bytes and elapsed host ms. HEAP records the largest block at phase boundaries. Check PASS, Restored and Port closed separately.
The [18 December 2026 run](hour129.txt) passed. All 4712 block samples reported 310272 free bytes. The largest free block measured 110580 bytes at all four phase boundaries. Measurements do not capture transient peaks between samples.
