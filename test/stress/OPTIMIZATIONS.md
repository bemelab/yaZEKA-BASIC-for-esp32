# ESP32-WROOM-32D performance measurements

One checked pass per build on COM15 with speed.py at 9600 baud. Timings in milliseconds exclude serial transfer. The lookup test preloads K+1 before 38 other expressions and reuses it 30000 times. The constant test evaluates the same numeric expression 30000 times. See [the original suite](SPEED.md) for the other workloads. Small differences may reflect measurement noise.

### Before changes

Static RAM 58616 bytes. Flash 350501 bytes.

    empty 1039.0
    add 2385.0
    assign 2153.0
    array 422.0
    call 2204.0
    branch 297.0
    trig 542.0
    cache 68.0
    lookup 1372.0
    constant 1758.0

### Issue 93

Static RAM 58616 bytes. Flash 350809 bytes.

    empty 1039.0
    add 2385.0
    assign 2154.0
    array 421.0
    call 415.0
    branch 298.0
    trig 542.0
    cache 82.0
    lookup 1373.0
    constant 1758.0

### Issue 83

Static RAM 58840 bytes. Flash 351069 bytes.

    empty 1039.0
    add 2385.0
    assign 2153.0
    array 413.0
    call 415.0
    branch 311.0
    trig 542.0
    cache 82.0
    lookup 768.0
    constant 1759.0
