- Per commit: `make check`, `make pc-check`. At the end (range base `{{base}}`): `tools/formlint.py --range {{base}}`, `tools/extentlint.py --range {{base}}
  HEAD`, `tools/xdeclcheck.py --range {{base}} HEAD`, `git diff --check {{base}}`, `make hygiene`. The final tests run in MJS on the committed
  HEAD (`tools/mjs/run.py` or the project submit helper; MJS decides placement, no local fallback), never in the pane; park on a
  `mjswake.py` waiter (`docs/lane-rules.md`, "Parking on the final tests"). Local builds at `nice`, at most 16 jobs.
