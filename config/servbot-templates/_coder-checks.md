- Per commit: `make check`, `make pc-check`. At the end (range base `{{base}}`): `tools/formlint.py --range {{base}}`, `tools/extentlint.py --range {{base}}
  HEAD`, `tools/xdeclcheck.py --range {{base}} HEAD`, `git diff --check {{base}}`, `make hygiene`, and on the final tree `make pc-test-farm` and
  `make pc-san-test-farm` (farm exit 2 = no verdict: fall back to `make pc-test` / `make pc-san-test` or the runner). Builds and the permuter at
  `nice`, at most 16 jobs.
