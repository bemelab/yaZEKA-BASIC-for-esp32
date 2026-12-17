# Authentication · proposal

Use a reviewed authenticated channel with per-device credentials and a trusted enrollment process. Avoid shared factory passwords. Protect host secrets in the operating system credential store. Define loss recovery, revocation and rotation.

| Role | Candidate privileges |
|---|---|
| Unauthenticated | Minimal discovery and enrollment when physically enabled |
| Operator | Run or stop an approved program when safe |
| Administrator | Read, replace, save and manage programs and credentials |

Bind authorization to a fresh session. Expire idle sessions, rate-limit failures and clear sessions on reset. Review indirect disclosure through PRINT, variables and program output. ECHO OFF only changes terminal display.
