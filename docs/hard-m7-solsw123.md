# m7-solsw123 r1: st1a FUNCTIONAL retries

Promoted: **0**. Misses: **15**. Untried: **0**. All 15 pool functions were scored and inspected; eight received a new halfword-store probe, and seven stopped after baseline/history/ruling screening. These are audit counts, not a claim that 15 new forms were compiled.

Base: `960e701b6389819d53523704c39fe2bbc4871270`. Only `src/ovl/st1a/text_8010C530.c` was temporarily edited, only inside the eight assigned functions listed below. Every source byte was restored. No source/header/config/fixture change is retained.

## Measurement and ruling boundary

- Local session: 2026-11-06, starting 11:51 PST. Conversion work ended well before the 17:30 cutoff; no function used its 45-minute allowance. No permuter.
- `make expected` succeeded. `config/compilers.yaml` resolves overlays to the unchanged GCC 2.7.2-psx, `-O2`, `-G0` pipeline.
- Every baseline ran `.venv/bin/python tools/diff.py FUNC --unit st1a/text_8010C530 --nonmatching` with the current linked ELF. The scratch NON_MATCHING object includes all FUNCTIONAL C in the file; its internal relocation/layout differences are included in the printed scores.
- Sandbox cc1 produced no assembly, reported downstream as MASPSX `FileNotFoundError: -G0`. The unchanged commands succeeded outside the sandbox. Failed setup runs are not scores.
- New probes ran the same command with `--by-name` while the temporary source made the normal object stale. Their scores are explicitly by-name scratch evidence, not comparable address-resolved promotion proof. Every probe failed, and none was promoted.
- No compiler settings, new layouts, fake views, frame gaps, ABI changes, farm jobs, or local PC tests. Existing FUNCTIONAL fixtures remain untouched.

## Closest-first dispositions

Baseline figures are the current body, including any refused devices. A baseline MATCH does not authorize promotion. Minutes are approximate active inspection/probe time; shared setup and final checks are excluded.

| Function | Baseline | New form / result | Minutes | Result and ruling |
|---|---|---|---:|---|
| `func_8010CA38` | MATCH | Explicit f15C/f15E halfwords: (by name) 1 differing line (score 200) | ~1 | unchanged FUNCTIONAL. D14: cast word store at +0x15C; explicit halfwords miss. |
| `func_8010D124` | MATCH | History/ruling screen only; no old form repeated | ~0.5 | unchanged FUNCTIONAL. D7: early +0x308 pointer has only the +0x30C store; inline form already logged (21 lines, 344/352 B). |
| `func_8010F9A8` | MATCH | History/ruling screen only; no old form repeated | ~0.5 | unchanged FUNCTIONAL. D12: identical arms preserve a single-field pointer/reload boundary. The 8-line honest form is already logged; no rerun. |
| `func_8010DDAC` | 1 differing line (score 5) | History/ruling screen only; no old form repeated | ~0.5 | unchanged FUNCTIONAL. D7: early +0x348 pointer accesses only +0x35C. Repeated accesses to one field do not meet the distinct-fields rule. |
| `func_80111E44` | 1 differing line (score 5) | Explicit f15C/f15E halfwords: (by name) 23 differing lines, size 256 vs 252 bytes (score 1235) | ~1 | unchanged FUNCTIONAL. D14 remains despite the permitted independent position-store order; explicit halfwords miss. |
| `func_80112134` | 1 differing line (score 5) | History/ruling screen only; no old form repeated | ~0.5 | unchanged FUNCTIONAL. D14: separate f15C/f15E stores are already logged in its source comment (13 lines and a size change), so not repeated. |
| `func_8011277C` | 1 differing line (score 5) | Explicit f15C/f15E halfwords: (by name) 14 differing lines, size 160 vs 156 bytes (score 1150) | ~1 | unchanged FUNCTIONAL. D14 remains after the earlier permitted ascending independent-store order; explicit halfwords miss. |
| `func_801115A0` | 2 differing lines (score 10) | Explicit f15C/f15E halfwords: (by name) 13 differing lines, size 188 vs 184 bytes (score 745) | ~1 | unchanged FUNCTIONAL. D14: replacing the word by its two typed halfwords misses. |
| `func_8010EB74` | 4 differing lines (score 20) | History/ruling screen only; no old form repeated | ~0.5 | unchanged FUNCTIONAL. D7: StgSub pointer survives calls for only flags. Its typed spelling does not supply a second field. |
| `func_8010FB10` | 4 differing lines (score 20) | History/ruling screen only; no old form repeated | ~0.5 | unchanged FUNCTIONAL. D7: ext survives calls for +0x354 alone. The allowed descriptor value load before a call does not legalize that address or the other scheduling devices. |
| `func_80110090` | 7 differing lines (score 35) | Explicit f15C/f15E halfwords: (by name) 3 differing lines, size 360 vs 356 bytes (score 305) | ~1 | unchanged FUNCTIONAL. D14 plus early timer/group pointers; removing D14 alone with halfwords still misses. |
| `func_8010FDE0` | 10 differing lines (score 50) | Explicit f15C/f15E halfwords: (by name) 35 differing lines, size 508 vs 504 bytes (score 1410) | ~1 | unchanged FUNCTIONAL. D14 remains necessary in the closest body; explicit halfwords miss. |
| `func_80112DF0` | 10 differing lines (score 50) | Explicit f15C/f15E halfwords: (by name) 21 differing lines, size 348 vs 344 bytes (score 980) | ~1 | unchanged FUNCTIONAL. D14: replacing the word by its two typed halfwords misses. |
| `func_801131DC` | 11 differing lines (score 55) | Explicit f15C/f15E halfwords: (by name) 12 differing lines (score 255) | ~1 | unchanged FUNCTIONAL. D14: replacing the word by its two typed halfwords misses. |
| `Stg_actor_init` | 24 differing lines, size 292 vs 300 bytes (score 1700) | History/ruling screen only; no old form repeated | ~0.5 | unchanged FUNCTIONAL. The 24-line body remains; halfword/life-local forms and the rejected ActorMotionWords view were already searched. No new honest view or scheduling form. |

The eight new probes replace only the refused word store with `f15C` and `f15E` assignments of its low and high halfwords. Any immediately following colour assignment remains in place. No ordering search, additional read, alias view, or helper was introduced. Best newly measured form per probed function is the sole new form shown above; it is not an improvement committed to production.

## Earlier attempts consulted

- `func_8010CA38`: hard-m7-cast15c, hard-m7-retry15c.
- `func_8010D124`: hard-m7-devsweep2, hard-m7-functd7, hard-m7-stagefam1.
- `func_8010F9A8`: hard-m7-family185c, hard-m7-retry15c.
- `func_8010DDAC`: hard-m7-devsweep2, hard-m7-retry8d, hard-m7-stagefam1.
- `func_80111E44`: hard-m7-cast15c, hard-m7-sweep90.
- `func_80112134`: hard-m7-cast15c; existing source halfword-form measurement.
- `func_8011277C`: hard-m7-cast15c, hard-m7-devsweep1.
- `func_801115A0`: hard-m7-cast15c.
- `func_8010EB74`: hard-m7-devsweep2, hard-m7-functd7.
- `func_8010FB10`: hard-m7-earlyload1, hard-m7-retry8a, hard-m7-stagefam2.
- `func_80110090`: hard-m7-cast15c.
- `func_8010FDE0`: hard-m7-cast15c.
- `func_80112DF0`: hard-m7-cast15c.
- `func_801131DC`: hard-m7-cast15c.
- `Stg_actor_init`: hard-m7-stagefam1 (r2), hard-m7-sweep82, hard-m7-walkstops1.

The 2026-11-03 non-const mask ruling has no applicable repeated-mask site in this pool. The opaque-call load ruling does not cover early address arithmetic. The typed-pointer rule still requires two distinct real fields or a typed pass; it does not reopen the one-field D7 rows. Independent stores are permitted, but that does not remove D14. No new ruling question is needed.

## Family copies outside this pool

`tools/families.py --json` found these families. Every other member is outside the pool and was left untouched; no form was ported because there was no promotion.

- `func_8010CA38` (412 B): `st00:Stg_interactive_object_setup`, `st09:Stg_interactive_object_setup`, `st0e:Stg_interactive_object_setup`, `st13:Stg_interactive_object_setup`, `st14:Stg_interactive_object_setup`, `st1d:Stg_interactive_object_setup`.
- `func_8010D124` (352 B): `st00:Stg_interactive_object_talk`, `st09:Stg_interactive_object_talk`, `st0e:Stg_interactive_object_talk`, `st13:Stg_interactive_object_talk`, `st14:Stg_interactive_object_talk`, `st1d:Stg_interactive_object_talk`.
- `func_8010FB10` (384 B): `st09:func_8010F8E8`, `st13:func_8011043C`.
- `Stg_actor_init` (300 B): `st09:Stg_actor_init`, `st14:Stg_actor_init`.
- `func_8010F9A8` (264 B): `st09:func_8010F780`, `st13:func_801102D4`.
- `func_8010DDAC` (248 B): `st09:func_8010DB84`, `st14:func_8010BCD8`.
- `func_8010EB74` (232 B): `st09:func_8010E94C`, `st13:func_8010F4A0`.
- `func_80110090` (356 B): `st1d:func_8010B988`.

The other seven assigned functions have no family in this census.

## Naming disposition

No function became MATCHING, so there is no conversion or `[sym]` commit and no new names-table row. The task section is at the end of `docs/naming-log.md`. The exact tested tip and required final check results are in `.team/m7-solsw123-report.md`.
