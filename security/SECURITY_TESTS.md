# Proposed security tests · pending

| Test | Expected result |
|---|---|
| R1 interrupt a staged upload, repeat or omit a frame | Active listing remains unchanged until verified commit |
| R1 compare program lines containing quotes, spaces and Ready. | Exact download without false protocol responses |
| R2 attempt LIST, NEW and pasted commands after expiry | Access denied without disclosing source |
| R2 replay a previous session frame | Rejected without side effects |
| R3 exhaust staging memory or damage a stored record | Controlled error, original listing retained |
| R4 present a modified update on a dedicated test board | Update rejected and known-good image boots |
| R5 inspect logs, backup permissions and reset behavior | Secrets absent, retention and erasure match policy |

Record firmware hash, board revision, setup, expected and actual results, evidence and reviewer. Earlier functional tests do not establish these outcomes.
