# m7-solsw95 r1: pool baseline audit

Outcome: **0 promoted, 0 fresh conversion misses, 20 untried**. All pool
functions remain FUNCTIONAL at source revision
`897f4a11d801ea639da51f2c7fd929d30d2514c4`.

The first local clock check was `2026-11-04 20:38:51 PST`, after the brief's
02:00 conversion cutoff and 02:30 report deadline. No conversion was started
after that cutoff. The report was therefore prepared late; these measurements
are baseline audits, not fresh form attempts. Conversion time is zero minutes
for every function. No source, fixture, compiler configuration or ABI changed.

## Measurement and prior work

`make expected` completed before scoring every pool member with
`.venv/bin/python tools/diff.py FUNC --nonmatching`. The file-specific compiler
setting in `config/compilers.yaml` is `-G0` for
`src/main/game_80017618.c`. The sandboxed first score failed because the legacy
compiler supplied no input to MASPSX (`FileNotFoundError: '-G0'`); all final
measurements use the approved execution outside the sandbox, with settings
unchanged. A nonzero diff exit means a measured mismatch, not a successful
promotion.

Earlier forms and barriers are summarized in `hard-m7-solsw55.md` (the first
eight pool entries), `hard-m7-solsw56.md` (sound/CD and ring functions),
`hard-m7-solsw58.md` (`func_8001DA8C`) and `hard-m7-solsw15.md` (full pool).
No previous form was repeated. No new form invokes a MATCHING ruling, and no
new ruling question is raised. The device, object-extent, ABI and D1 restrictions
remain applicable to any future retry.

`tools/families.py --json` found 1,102 families; none contains a main-unit
member of this pool. There are no family copies to port or list.

## Fresh baseline measurements

The table below is ordered by differing lines, then score. Every result is
**unchanged FUNCTIONAL; untried**. No fresh best-form score is claimed.

| Function | Differing lines | Score | Conversion minutes |
|---|---:|---:|---:|
| `func_800177CC` | 2 | 105 | 0 |
| `func_800177F8` | 3 | 210 | 0 |
| `func_800177E0` | 4 | 115 | 0 |
| `func_8001782C` | 7 | 65 | 0 |
| `Cd_enqueue_4_id` | 11 | 55 | 0 |
| `func_8001A6DC` | 11 | 549 | 0 |
| `func_8001AA8C` | 13 | 455 | 0 |
| `func_800176A4` | 18 | 930 | 0 |
| `func_8001B33C` | 20 | 682 | 0 |
| `func_80017B24` | 27 | 325 | 0 |
| `Cd_supervise` | 28 | 835 | 0 |
| `func_800176DC` | 28 | 1150 | 0 |
| `func_8001A968` | 35 | 1135 | 0 |
| `func_80019210` | 36 | 205 | 0 |
| `func_80017734` | 38 | 4320 | 0 |
| `func_80019DE0` | 39 | 955 | 0 |
| `func_8001AEF0` | 41 | 350 | 0 |
| `func_8001DA8C` | 50 | 1546 | 0 |
| `func_80018BB8` | 170 | 2455 | 0 |
| `func_8001BB4C` | 271 | 3990 | 0 |
