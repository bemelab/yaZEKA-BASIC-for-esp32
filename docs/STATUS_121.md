# yaZEKA BASIC 1.21 review

18 December 2026. The review starts at ac4d9d7 and covers expression caching, function lifetime, error recovery and evidence from hardware. See the [regression register](../REGRESSIONS.md) and [benchmarks](../test/benchmark/README.md).

## Confirmed results

- [x] 🟢 **125** Dynamic calls use PT_CALL with offsets into cached postfix text. The 1000-iteration example dropped from 1823 to 198 ms by median. The VM still parses call arguments at runtime.
- [x] 🟢 **124** The older 916ce57 build completed 88800000 iterations. Memory returned to baseline after NEW. This result does not cover PT_CALL.
- [x] 🟢 **126** Invalidate expression bindings when DEF FN definitions disappear. Editing a line after calling a function that shadows an array could leave a stale call instruction. The focused test checks that FNQ(1) evaluates to 2, 73, 10 and 73 across definition changes and a break. Ordinary breaks retain the warm cache when no definitions exist.

## Next checks in priority order

- [ ] 🔴 **127** Force a nested miss at the exact instruction-slot collision. The 100 expression entries share 50 compiled slots. Existing churn tests exercise eviction but do not establish which branch protected the live caller. Check both the caller result and a subsequent cache hit.
- [ ] 🔴 **128** Inject allocation failures inside nested string and function arguments. Check that the first error survives, that parameter values are restored and that the next valid command succeeds without NEW.
- [ ] 🔴 **129** Repeat the [hour test](../test/reliability/README.md) with dynamic calls and changing string values. Track the largest free block separately from total free memory.
- [ ] 🔴 **130** Prototype argument compilation after those checks. Preserve late binding, quoted delimiters, left-to-right errors and fallback for long expressions. Compare against the same 81000 checksum before changing the default.
- [ ] 🔴 **131** Verify the Dragut GUI on a real board. The earlier hardware test used the transfer module via a serial adapter.

These open items are coverage gaps and planned changes. No additional failures are asserted.
