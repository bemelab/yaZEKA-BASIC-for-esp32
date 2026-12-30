# Daragut serial transfer · protocol 1

yaZEKA BASIC 1.21 development build, 115200 baud by default, 8N1. Use an idle console. Do not reset the board or toggle DTR/RTS. A reset can erase the RAM listing before backup. Connect only when the interpreter is idle and no INPUT is pending. Do not share a port between clients.

## Dialogue

Send one command per CR or LF. Wait for a complete line containing only `Ready.` before sending the next command. Ignore the CR in CRLF. Query `ECHO` and remember the setting. With echo enabled the device also returns typed characters. Send `ECHO OFF` and wait for its acknowledgment before transfers. Restore the previous setting at the end. Echo defaults to ON at boot.

| Command | Response with echo disabled |
|---|---|
| INFO | yaZEKA BASIC 1.21 PROTOCOL 1 MAXLINES 1000 MAXINPUT 512 PATCH |
| SIZE | LINES 2 BYTES 18 |
| LIST | Numbered source lines followed by the prompt |
| CRC32 | CRC32 092ECBF6 |
| CRC32 10 | CRC32 1C33A3C6 |
| VERIFY 092ECBF6 | VERIFIED 092ECBF6 or MISMATCH followed by the actual checksum |

Example listing for the table above and the upload below:

```basic
10 PRINT 1
20 END
```

## Canonical bytes

Use printable ASCII. Each row has a positive decimal line number up to 2147483647 without leading zeros, one space, and nonempty source without surrounding whitespace. Preserve internal spaces and case. Sort strictly ascending, reject duplicate numbers and use one LF after every row including the last. The 512-byte limit includes the number and space and excludes LF and frame header. CRC-32/ISO-HDLC matches Python zlib.crc32. Render eight uppercase hexadecimal digits. The empty listing has checksum 00000000. This detects accidental corruption and provides no authentication or confidentiality.

## Transaction example

Each arrow represents a separate request and expected reply. Wait for the prompt after each reply.

```text
UPLOAD BEGIN 092ECBF6    -> UPLOAD READY
@1C33A3C6 10 PRINT 1     -> ACK 10
@C5252876 20 END         -> ACK 20
UPLOAD END              -> VERIFIED 092ECBF6
```

- Upload into a separate listing. Never send NEW before a transaction. The active listing and variables survive a rejected upload. Success replaces the listing and clears runtime state. The transaction requires enough heap for both copies.
- Only accept ACK with the expected number. Retry a damaged frame or lost acknowledgment up to three times. The last accepted frame may be repeated. On persistent failure send UPLOAD ABORT. An idle transfer expires after 30 seconds. The host read inactivity timeout is five seconds.
- A missing or incorrect final checksum discards the candidate. Empty uploads are refused. If the final reply is lost, inspect the actual listing before retrying. Never assume the commit failed.
- For Verify, compare canonical bytes from LIST as well as CRC32. Show missing, extra and changed rows in the editor. Download should confirm before replacing unsaved edits. Store a timestamped backup before Upload. Skip an identical upload.
- Full uploads remain compatible with earlier clients. Clients may negotiate the PATCH extension below.

## Reference client

From the project root with Python and pyserial, replace PORT with the idle device name. The download destination must be new. Upload automatically backs up the existing program beside the source file and checks the complete readback.

```text
python tools/transfer.py PORT download copy.bas
python tools/transfer.py PORT verify copy.bas
python tools/transfer.py PORT diff copy.bas
python tools/transfer.py PORT upload copy.bas
```

## Offline testing

In a Visual Studio developer prompt, run the following from the project root. The test uses pipes and injects a corrupt frame and a lost acknowledgment.

```bat
call test\host\run.cmd
cl /nologo /O2 /EHsc /std:c++17 /Itest\host /Iinclude /Fo.pio\host-tests\ /Fe.pio\bridge.exe test\host\transfer_driver.cpp src\*.cpp
python -B tools/test_transfer.py .pio/bridge.exe "test progs/programs/factorial5000.bas" "test progs/programs/complex_algorithms.bas"
```

## Physical validation · 17 December 2026

ESP32-WROOM-32D on COMx, 9600 baud, firmware dcedb77. Both pre-flash LIST captures matched the 448-line local example. The board reported protocol 1 after flashing. Python and pyserial exercised the protocol directly.

| Check | Observed result |
|---|---|
| Damaged row, repeated valid row | NACK CRC, then ACK 10 twice |
| Incomplete transaction | NACK PROGRAM with both empty and populated listings preserved |
| 512-byte row and explicit abort | ACK 10 then ABORTED |
| Factorial upload and readback | 25 lines, 454 bytes, CE2DBDD9 |
| Original algorithm listing restored | 448 lines, 10264 bytes, BD0D9EF6 |
| 30 seconds of inactivity after one row | NACK TIMEOUT, exact backup recovered by LIST |
| RUN after recovery | All 148 output lines matched the host reference after trimming trailing whitespace |

Echo was restored to ON and the serial connection closed. The firmware remains on the board. The restored listing is in RAM. The graphical Daragut client and its retry behavior were outside this test.

## Smart Upload � optional PATCH extension

Check for the separate PATCH token in INFO. The reference client downloads and backs up the previous listing, then selects a patch only when its outgoing frames are smaller. A full readback is still required. No extra writes occur for identical programs.

Send `UPLOAD PATCH <baseCRC> <newCRC>` using two eight-digit hex values. Wait for PATCH READY. NACK BASE means the device changed since the download. Obtain a new snapshot before attempting another edit. The board stages a copy, so peak memory still needs room for two listings.

Send deletions first as `@<CRC> <number>` with the CRC of the decimal line number plus LF. Use ordinary numbered source frames for inserts and replacements. A duplicate frame has the same effect. Finish with UPLOAD END or UPLOAD ABORT. The device checks the complete target CRC before swapping listings. Existing clients can keep sending UPLOAD BEGIN.

## Console availability

Send one raw ENQ byte (0x05) without a line ending while no request is outstanding. The public reply is STX (0x02), ASCII YZ1, a space, one of READY, RUNNING, INPUT or BUSY, and ETX (0x03). There is no newline. No command, echo change or login is involved. BUSY includes an incomplete command and an active upload. A status sample is not an authorization or a guarantee that the next command will succeed. Earlier firmware ignores ENQ. Do not substitute a printable query or blank line while waiting for input.

## Baud synchronization (#139)

At boot use the saved UART speed or 115200. Use transfer.py --baud for other
speeds. Send a single NUL with no line ending to query the current speed.
The framed reply is STX YZB <rate> <state> ETX (single spaces inside, no
space next to STX or ETX). State follows the ENQ rules. Require a matching
rate before sending commands. Probing another device or using the wrong
speed can produce unintended bytes. Use only on the dedicated console.

At READY send BAUD <rate> with CR only, signed as usual on protected builds.
Allowed rates are 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600.
After STX YZB SWITCH <rate> ETX at the old speed, change speed without
reopening the port. Within 2 seconds send 06 hex (volatile) or 07 hex
(persist in NVS). STX YZB OK <rate> ETX replaces Ready. UNSAVED instead
of OK means the active rate changed but persistence failed. No confirmation
returns the live UART to 9600 without overwriting the previous boot setting.
If the final reply is lost, rediscover the rate before sending more data.
