# Working on yaZEKA BASIC

Keep project code, comments, tests and documentation in English. Explain results to the user in their language.

## Before a correction

1. Inspect `git status --short`, the diff and `git rev-parse HEAD`. Identify the starting revision in [REGRESSIONS.md](REGRESSIONS.md). Preserve unrelated edits and keep them out of the fix commit. Use an existing clean commit as the checkpoint. If relevant work has no checkpoint, save only that work in a separate local commit first when authorized.
2. Reproduce the symptom with the smallest BASIC program possible. Classify it using the evidence rules in the register. For a new requirement, document the chosen behavior instead of calling it a defect.
3. Add a focused assertion under `test/host`. If adding a translation unit, include it in `test/host/run.cmd` and call its checks from the suite. Run the test against the starting implementation before editing the interpreter. Record the exact failure. A build error does not prove the target defect.

## After a correction

1. Run `test\verify.cmd` from the project root on Windows. Check its exit status and the failing case from the first run. Keep the regression test. Check adjacent boundaries and recovery after failure. Include output and state checks where relevant.
2. Update the register with the before and after results, test path, starting revision and issue ID. Keep hardware results separate. Do not upload firmware or run physical tests unless requested.
3. Stage only the related fix, tests and record. Inspect `git diff --cached` and `git diff --cached --check`. Commit one independently testable change group at a time, using `fix(#ID): summary` or `feat(#ID): summary`. Keep the local history intact. Report the commit hash and any remaining uncertainty. Do not push without user authorization.

Use `git log --fixed-strings --grep="#ID" --oneline` with the actual ID to find each change. If the starting implementation passes the proposed regression test, investigate before editing or claiming a regression.
