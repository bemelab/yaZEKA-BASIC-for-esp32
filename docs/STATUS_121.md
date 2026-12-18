# yaZEKA BASIC 1.21 review

18 December 2026. The review starts at ac4d9d7 and covers expression caching, function lifetime, error recovery and evidence from hardware. See the [regression register](../REGRESSIONS.md) and [benchmarks](../test/benchmark/README.md).

## Confirmed results

- [x] 🟢 **125** Dynamic calls use PT_CALL with offsets into cached postfix text. The 1000-iteration example dropped from 1823 to 198 ms by median. The VM still parses call arguments at runtime.
- [x] 🟢 **124** The older 916ce57 build completed 88800000 iterations. Memory returned to baseline after NEW. This result does not cover PT_CALL.
- [x] 🟢 **126** Invalidate expression bindings when DEF FN definitions disappear. Editing a line after calling a function that shadows an array could leave a stale call instruction. The focused test checks that FNQ(1) evaluates to 2, 73, 10 and 73 across definition changes and a break. Ordinary breaks retain the warm cache when no definitions exist. On COMx, the initial call returned 2 and the array read after editing returned 73.
- [x] 🟢 **127** Forced a collision between expression entries 0 and 50 while evaluating 51 nested calls. Two successive evaluations returned 1335. The cache admitted the next entry after the caller returned.

- [x] 🟢 **128** Forced a failed 173-character SPACE$ allocation inside LEN and DEF FN. The host reported Out of memory, preserved X=42 and R=19 and returned R=175 on retry without NEW. This covers the selected allocation site only.

## Next checks in priority order

- [ ] 🔴 **129** The [dynamic soak](../test/reliability/dynamic_hour.bas) is running on firmware built from d4b055b. The 5370 ms preliminary run passed 11200 calls, restored CRC32 7EB79A50 and returned to 314504 free bytes with a 110580-byte largest block. Await the full log.
- [ ] 🔴 **130** Prototype argument compilation after those checks. Preserve late binding, quoted delimiters, left-to-right errors and fallback for long expressions. Compare against the same 81000 checksum before changing the default.
- [ ] 🔴 **131** Verify the Dragut GUI on a real board. The earlier hardware test used the transfer module via a serial adapter.

These open items are coverage gaps and planned changes. No additional failures are asserted.
