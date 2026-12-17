# Threat model · draft

Assets include BASIC source, stored NVS programs, live state, firmware, backups and future credentials.

| Boundary | Plausible failure | Potential consequence |
|---|---|---|
| Terminal or Daragut to USB UART | Another process sends LIST, NEW or RUN | Source disclosure, loss or unwanted execution |
| Host editor to device | Dropped bytes or an interrupted transfer | Mixed old and new program |
| Input parser to interpreter | Malformed expressions, deep loops or oversized arrays | Resource exhaustion or reset |
| Interpreter to NVS | Slot overwrite or corrupt record | Persistent program loss |
| Physical device to bootloader | Unauthorized reflashing or flash access | Bypass of application controls |
| Build dependencies to firmware | Unreviewed or vulnerable package | Compromised release |

Revisit the model if GPIO, networking, remote control or untrusted multi-user access is introduced.
