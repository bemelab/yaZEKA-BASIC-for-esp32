# Daragut transfer · design notes

1. Discover protocol version, limits and supported capabilities. Require explicit approval before any downgrade to plain terminal mode.
2. Authenticate the connection. Back up the existing listing with user consent and check staging capacity.
3. Begin a bounded transaction with a unique identifier. Send numbered frames with sequence numbers. Acknowledge only validated, staged data. Make retries idempotent.
4. Compare line count, byte count and digest. Define canonical bytes as ascending numbered lines, one ASCII space after each number and LF after each line. Preserve source spacing inside strings.
5. Commit only after validation. Discard incomplete transactions on timeout or disconnect. Verify the active listing again.

CRC32 can detect accidental corruption. Use authenticated integrity for hostile channels. Separate framed responses from BASIC output. Verify and Download must leave the listing intact. No new commands are implemented here.
