# Initial risk review · deferred

Assume a shared development computer with physical USB access. Ratings are qualitative priorities for review, with no accepted residual risk yet.

| ID | Priority | Evidence or exposure | Candidate treatment |
|---|---|---|---|
| R1 | High | A prior board listing contained 198 lines versus 447 expected. Cause unconfirmed. | Stage, compare, commit and retain a backup |
| R2 | High | Serial editing and LIST are available without login | Scope permissions to an authenticated session |
| R3 | Medium | Program capacity depends on heap, especially during LOAD | Bound staging and preserve active state on failure |
| R4 | High | Production boot and update trust have not been established | Verify board revision and signed recovery options |
| R5 | Medium | Host copies can expose proprietary source | Restrict access, retention and diagnostic logging |

Before release, record likelihood, affected users, impact, control owner, evidence and residual risk for each scenario.
