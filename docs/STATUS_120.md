# yaZEKA BASIC 1.20 · stabilization checklist

[Command guide](USER_GUIDE.md#extensions) · [Combined example](../test%20progs/programs/language120.bas) · [Regression register](../REGRESSIONS.md)

Green indicates implementation with host checks and an ESP32 build. Physical board checks are tracked separately.

## Phase 1 · Interpreter

- [x] 🟢 **109** Check allocation failures during expression conversion, variable creation and string updates. Fault injection covers selected writes.
- [x] 🟢 **110** Specify and test numeric conversion boundaries.
- [x] 🟢 **97** Encode commands, IF branches and statement boundaries at edit time.
- [x] 🟢 **98** Allocate 16-line pages on demand and release empty pages.
- [x] 🟢 **99** Accept 1000 numbered lines, reject the next insertion and retain existing content. Actual capacity depends on free heap.
- [ ] 🔴 **86** Complete source-independent bytecode. The instruction stream drives dispatch, loop scanning and branch selection. The numeric VM compiles expressions on demand. Some operands, strings and dynamic calls still require parsing.

## Phase 2 · Language and console

- [x] 🟢 **112** LIST ranges
- [x] 🟢 **113** DELETE and staged RENUM with target updates
- [x] 🟢 **114** FRE, VARS and CLEAR
- [x] 🟢 **115** STOP and CONT with edit invalidation
- [x] 🟢 **101** DATA, READ and RESTORE
- [x] 🟢 **102** ON GOTO and ON GOSUB
- [x] 🟢 **103** DO, LOOP, WHILE and UNTIL conditions, including depth 32 and overflow at 33
- [x] 🟢 **104** DEF FN with a numeric parameter and bounded nesting
- [x] 🟢 **100** SAVE and LOAD with named NVS slots, staged loading and a host storage substitute

## Verification

- [x] 🟢 Host suite and PlatformIO esp32dev build via `test\verify.cmd`.
- [x] 🟢 13,032 cases per revision against 60fe795 via `python -B test/reliability/compare.py --working-tree`. This compares existing behavior. New language cases run in [language.cpp](../test/host/language.cpp).
- [ ] 🔴 On ESP32-WROOM-32D, verify SAVE, reset, LOAD and overwrite using a disposable NVS slot. Check failure with insufficient space.
- [ ] 🔴 Measure peak heap with long lines, repeated edits, LOAD and RENUM on the board. Check stack margins for nested functions.
- [ ] 🔴 Repeat board math, stress and long-running stability tests with 1.20. Earlier results refer to previous firmware.

## Phase 3 · Decision deferred

GPIO, peripherals, general file access, Wi-Fi and Bluetooth remain outside this build. Review the hardware results before deciding whether to begin.
