# Optional authenticated console

The default PlatformIO environment esp32dev remains open for existing clients. The separate esp32auth environment has one administrator key. It rejects unsigned commands including BASIC input, editing and transfer frames. It does not authenticate replies or encrypt the UART link. A person with physical flash access can recover the embedded key. This experimental build does not provide user roles, remote enrollment or protection against physical access. Do not deploy it as a complete security solution.

## Build and client

1. Run `python -B tools/auth_key.py` once for a dedicated test device. It creates include/LocalAuthKey.h exclusively with a new 32-byte key. Keep a private backup. The key file is ignored by Git. Treat build artifacts as secrets.
2. Build with `pio run -e esp32auth`. The build requires the local header. Use a separate secret for every device. Rotate it by provisioning a fresh build. Do not reuse the public Windows test fixture.
3. On a provisioned idle board use `python -B tools/transfer.py PORT download copy.bas --key include/LocalAuthKey.h`. The transfer client also supports verify, diff and upload. Reconnect after timeout or signature failure. The regular Dragut console needs a signing client before it can use this mode.

## Protocol

- AUTH STATUS and LOGIN are unsigned. LOGIN invalidates the previous session and returns CHALLENGE followed by 32 lowercase hex digits. Complete login within 30 seconds.
- Use `!SSSSSSSS T PAYLOAD` with an eight-digit lowercase hex counter starting at zero. T is lowercase hex HMAC-SHA256 over the ASCII concatenation of the 32 challenge characters, the eight counter characters and PAYLOAD. Do not include spaces between these fields in the MAC input. The payload can contain spaces.
- The first signed payload is ADMIN. Expect AUTH OK. Increment the counter after each signed request, including retries. Every new session gets a fresh challenge. Idle sessions expire after 300 seconds. LOGOUT or LOCK must be signed. Invalid authentication during a session revokes it and delays login retries. Echo remains off.
- Console output can continue after a session expires. Keep the physical link private. The standalone ESP32 configuration enables the bootloader entropy source during challenge generation. Reassess ADC and RF sharing before enabling those peripherals.

## Tests

In a Visual Studio developer prompt with .pio/bench already created, run:

```bat
cl /nologo /O2 /EHsc /std:c++17 /DYAZEKA_AUTH /Itest\host /Iinclude /Fo.pio\bench\ /Fe.pio\authbridge.exe test\host\transfer_driver.cpp src\*.cpp
python -B tools/test_auth.py .pio/authbridge.exe
```

The Windows bridge uses a public fixture, BCrypt and a Python HMAC peer. ESP32 uses mbedTLS. Hardware authentication has not been verified.

References include [RFC 2104](https://www.rfc-editor.org/rfc/rfc2104) and [Espressif's ESP-IDF 4.4 RNG documentation](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/system/random.html).

## ESP32-WROOM-32D test at 916ce57

An esp32auth build with a temporary test key was flashed to COMx. The board rejected an unsigned LIST and an incorrect key. A signed full upload and one-row PATCH passed exact readback. Reusing the previous sequence number with a valid MAC was rejected. A new session produced a different challenge and returned the expected listing. LOGOUT blocked subsequent unsigned LIST. These checks did not exercise every timeout or simulate physical access.
