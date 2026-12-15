# Physical ESP32 verification · 15 December 2026

**Four checks passed on one board.** The two sessions used 1,629 commands over COM15 at 9600 baud. Both started with an intentional reset. No unexpected reboot, watchdog message or serial timeout occurred.

- Module identified by the owner as ESP32-WROOM-32D. Esptool reported ESP32-D0WD-V3 revision 3.0, dual core, 40 MHz crystal and 4 MB flash via CP210x.
- Tested revision `79ab79c`, PlatformIO `esp32dev`, yaZEKA BASIC v1.19. The previous flash contents were backed up before upload. Esptool verified the written images.
- Application image SHA-256 `a32dc1fc7d62742c9ed4ea20d4cf1fffc6d9a4ea4c9d3834dc581c9edb6fcc48`.
- [Console excerpts and stack results](console.txt) · [All 67 heap samples](heap.csv) · [Standard board cases](../../board_checks.py)

## Results

- [x] 🟢 **15 · Serial console.** The firmware identified itself on both boots. HELP listed the commands, including HEAP and WHILE/WEND, and returned Ready.
- [x] 🟢 **27 · Capacity and recovery.** V0 through V99 succeeded. EXTRA was rejected and PRINT V99 still returned 99. Each 32-level program completed. Both 33- and 34-level programs stopped at the first excess frame. FOR reported line 330, WHILE line 340 and GOSUB line 1030. The board continued accepting commands.
- [x] 🟢 **18 · Heap stability.** Session 1 used a 256-element numeric array and a 255-byte string. Every run printed 297. Free bytes started at 313,556 and remained at 313,292 after every one of the 20 resets with NEW.
- [x] 🟢 **52 · Buffer release.** The 100-string program with padded REM lines left 273,164 bytes free. NEW restored 40,048 bytes, reaching 313,212. A small program followed by NEW returned the same reading.

| Session 2 phase | Free bytes | Largest block |
|---|---:|---:|
| Initial NEW | 313,604 | 110,580 |
| After a 32-byte REM line and NEW | 313,540 | 110,580 |
| After a 112-byte REM line and NEW | 313,460 | 110,580 |
| Loaded, every cycle 1–20 | 283,724 | 110,580 |
| After NEW, every cycle 1–20 | 313,196 | 110,580 |

The second session stored 20 numbered lines with five SPACE$(255) assignments per line, creating S1$ through S100$. Line 21 printed the sum of the first and last string lengths. Each RUN returned 510. HEAP was sampled before and after NEW on each cycle. A final PRINT 6*7 returned 42.

The 80-byte difference after longer input also occurred using REM lines alone. This is consistent with retained serial buffer capacity. The precise owner of each retained byte was not measured. Both workloads showed stable post-NEW readings after warm-up. These finite tests do not establish long-term stability on other boards.
