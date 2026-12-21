# yaZEKA BASIC 1.21 review

Updated 21 December 2026. The review starts at ac4d9d7 and covers expression caching, function lifetime, error recovery and evidence from hardware. See the [regression register](../REGRESSIONS.md) and [benchmarks](../test/benchmark/README.md).

## Confirmed results

- [x] 🟢 **125** Dynamic calls use PT_CALL with offsets into cached postfix text. The 1000-iteration example dropped from 1823 to 198 ms by median. The VM still parses call arguments at runtime.
- [x] 🟢 **124** The older 916ce57 build completed 88800000 iterations. Memory returned to baseline after NEW. This result does not cover PT_CALL.
- [x] 🟢 **126** Invalidate expression bindings when DEF FN definitions disappear. Editing a line after calling a function that shadows an array could leave a stale call instruction. The focused test checks that FNQ(1) evaluates to 2, 73, 10 and 73 across definition changes and a break. Ordinary breaks retain the warm cache when no definitions exist. On COMx, the initial call returned 2 and the array read after editing returned 73.
- [x] 🟢 **127** Forced a collision between expression entries 0 and 50 while evaluating 51 nested calls. Two successive evaluations returned 1335. The cache admitted the next entry after the caller returned.

- [x] 🟢 **128** Forced a failed 173-character SPACE$ allocation inside LEN and DEF FN. The host reported Out of memory, preserved X=42 and R=19 and returned R=175 on retry without NEW. This covers the selected allocation site only.
- [x] 🟢 **129** The [one-hour dynamic test](../test/reliability/hour129.txt) passed on d4b055b firmware. All 4712 blocks returned 192000 across 7539200 calls in 3601558 ms. After NEW the heap returned to 314504 free bytes with a largest block of 110580 bytes. The original listing was restored (CRC32 7EB79A50) and the port closed.

- [x] 🟢 **130** Call instructions store argument boundaries in their existing literal slot. The VM evaluates nested expressions at runtime. See the [register](../REGRESSIONS.md) for the first timing comparison.
- [x] 🟢 **131** On 21 December 2026, Dragut 4.3.0 (ecddd19) connected to COMx at 9600 baud from its offscreen Qt source window. The test clicked Connect, INFO/SIZE, CRC32, Download, Verify, Compare / Diff and Upload. Only confirmation dialogs and the settings location were automated. A one-line comment PATCH changed 7EB79A50 to 1FFDACCE. A second PATCH restored 7EB79A50. The downloaded 32 lines matched the original 678 bytes. The packaged EXE and protected mode were not exercised here.
- [x] 🟢 **132** Simple string variables and literals in LEN, ASC and VAL use compiled operand tags. The dynamic loop median dropped from 186 to 87 ms. The Qt transfer test passed again on this firmware.
- [x] 🟢 **133** Packed instruction offsets saved 4104 heap bytes on a 1024-instruction listing. Explicitly releasing DEF FN strings removed the retained 48 bytes per tested slot.
- [x] 🟢 **134** The [command profile](../test/benchmark/commands134.csv) compares checked numeric, dynamic and control workloads on Windows.
- [x] 🟢 **135** Compiled LEN and ASC read simple variables by reference. Ten upload, run and reset cycles showed stable free heap and largest block at reset. This test does not establish peak fragmentation during execution.

## Next checks

- [ ] 🔴 **136** Review error messages and preserve the first failing line.
- [ ] 🔴 **137** Repeat the interpreter review and long-duration device test on the release candidate.
- [ ] 🔴 **138** Reconcile the guide, hardware evidence and release notes.
