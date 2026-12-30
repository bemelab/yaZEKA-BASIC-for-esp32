# yaZEKA BASIC for ESP32

A BASIC interpreter for the ESP32 that you program over the serial port: type numbered lines, then `RUN`.

![A prime sieve in the editor, and its RUN, VARS and PRINT output in the terminal](docs/images/session.png)

*The sieve from [`test/programs`](test/programs) in Dragut IDE. The screenshot was taken with the interpreter built for the PC, connected over TCP; on a board the same session runs over the serial port.*

## First steps

Build and upload with [PlatformIO](https://platformio.org/) (environment `esp32dev`), open the serial port at 115200 baud (or the saved speed), 8N1, and wait for `Ready.`:

```basic
NEW
10 PREC 0
20 FOR I=1 TO 4
30 PRINT I;" -> ";I^2
40 NEXT I
50 END
RUN
```

## Documentation

- [User guide](docs/USER_GUIDE.md): commands, language, functions, limits
- [Example programs](docs/examples/README.md)
- [Version 1.20 checklist](docs/STATUS_120.md): what is done, and what is still to be checked on a board
