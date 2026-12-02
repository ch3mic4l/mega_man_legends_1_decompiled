- Per commit: `make check`, `make pc-check`. At the end (range base `{{base}}`): `tools/formlint.py --range {{base}}`, `tools/extentlint.py --range {{base}}
  HEAD`, `tools/xdeclcheck.py --range {{base}} HEAD`, `git diff --check {{base}}`, `make hygiene`. The final tests are a parked
  `servbot job launch --kind local` job (local `make pc-test`, farm retired 12-01), not run in the pane (`docs/lane-rules.md`, "Parking on the final tests"). Builds and the permuter at `nice`, at most 16 jobs.
