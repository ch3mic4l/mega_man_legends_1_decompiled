# m7-solsw134 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`; branch `solsw134`.
Result: 0 promoted, 8 fresh misses, 1 screened without a new form. All nine
functions remain unchanged FUNCTIONAL. All four pool source files were restored
byte for byte against the base. No fixture, shared header, compiler setting,
foreign function, or claims row changed.

## Method and prior evidence

Ran `make expected`, a green `make check`, and the nine explicit-unit
`tools/diff.py FUNC --unit UNIT --nonmatching` baselines. These overlay units
all resolve to the configured GCC 2.7.2-psx, `-O2 -G0`; no flag override and no
`--by-name` comparison was used. Work started at 12:15 PST on 2026-11-06;
conversion probes finished at 12:19 PST, before the 17:30 cutoff. No permuter,
farm test, or local PC test was run.

Earlier logs read before probing: `hard-m7-cast15c.md` (all nine),
`hard-m7-astrasw1.md` and `hard-m7-swfix13.md` (st02),
`hard-m7-farmhits17.md` (st0d `func_80107EF8`, previously skipped), and
`hard-m7-retry15a.md` (st1b `func_80105408`, retained-cast baseline only).
The st02 P/R/S forms already appear in `hard-m7-astrasw1.md`; they were not
repeated. Its historical best typed score is 915, 8 differing lines, 88/84 B.

All nine current bodies retain the refused cast word store over f15C/f15E.
The 2026-11-04 D14 rulings refuse both that store and an overlapping word/pair
union. A byte match of the retained FUNCTIONAL body is not a promotion.
The original assembly was inspected at each scale-store sequence.

For the eight other functions, measured these fresh source forms in order of
baseline distance (all zero-score bodies before st0d `func_80109834`):

- P: keep the existing f158 word assignment, replace the +0x15C cast with
  `f15C = 0x200; f15E = 0x4210;`. Where the original writes a word value 0x200
  followed by the colour halfword, omit the transient zero colour: there is
  no intervening read or call.
- R: P with the two independent halfword assignments reversed, permitted by
  the 2026-11-01 independent-store-order ruling.
- S: use the existing `StgScale` view at `(u8 *)record + 0x158`, introduced
  immediately at the stores, with x/y/z = 0x200 and colour = 0x4210. Four
  distinct field writes, no call across the pointer's lifetime; the existing
  f158 assignment is removed. In st0d `func_80109944` this moves the f158
  stores past only the independent f56 assignment.

Only the target function body was changed for each probe. Its normal linked
unit ELF was rebuilt with `nice ninja -j8 build/us/ovl/ID.elf` before the
scratch comparison, and each miss was restored. The S view is the documented
existing layout, not a new record or overlapping union. Other inherited body
forms were not repaired or presented as independently cleared for promotion.

Sandboxed cc1 initially produced no input for MASPSX (`FileNotFoundError:
'-G0'`); the configured pipeline worked outside the sandbox. An initial
baseline loop also overlapped Ninja-file regeneration by the starting build
and saw transient `unexpected EOF` errors. Repeated all nine baselines serially
after that build completed. These setup errors are excluded from every score.

## Measurements

Cells are differing lines / score / built bytes. Expected bytes are separate;
a same-size result was confirmed by diff.py's size comparison. Timed probe
minutes exclude shared setup, history screening, and inspection.

| Unit and function | Expected B | Retained-cast baseline lines/score | P | R | S | Probe min |
|---|---:|---:|---|---|---|---:|
| st02/flight_motion `func_80103F08` | 84 | 0 / 0 | prior log | prior log | prior log | 0.00 |
| st0d/near_actors_and_awards `func_80107EF8` | 328 | 0 / 0 | 1 / 200 / 328 | 4 / 215 / 328 | 16 / 1065 / 324 | 0.11 |
| st0d/near_actors_and_awards `func_8010964C` | 200 | 0 / 0 | 1 / 200 / 200 | 4 / 215 / 200 | 5 / 760 / 196 | 0.11 |
| st0d/near_actors_and_awards `func_80109944` | 244 | 0 / 0 | 1 / 200 / 244 | 4 / 215 / 244 | 6 / 700 / 240 | 0.16 |
| st17/actor_roll `func_80100F10` | 544 | 0 / 0 | 1 / 200 / 544 | 4 / 215 / 544 | 13 / 800 / 540 | 0.12 |
| st1b/near_actor_modes `func_80104FE4` | 148 | 0 / 0 | 8 / 975 / 152 | 8 / 975 / 152 | 7 / 1260 / 148 | 0.10 |
| st1b/near_actor_modes `func_80105108` | 112 | 0 / 0 | 10 / 1035 / 116 | 10 / 1035 / 116 | 9 / 1320 / 112 | 0.09 |
| st1b/near_actor_modes `func_80105408` | 212 | 0 / 0 | 1 / 200 / 212 | 4 / 215 / 212 | 6 / 820 / 208 | 0.09 |
| st0d/near_actors_and_awards `func_80109834` | 272 | 1 / 5 | 9 / 775 / 276 | 9 / 775 / 276 | 8 / 1265 / 272 | 0.11 |

For the five score-200 P misses the sole difference is `sh` versus original
`sw` at +0x15C. None matches; do not restore a refused word store to close
that difference. The other three fresh misses also change constant materialisation
and scheduling. st0d `func_80109834` already has a one-line baseline difference;
that is not a new gain or regression. For st1b `func_80104FE4` and
`func_80105108`, S has fewer differing lines but a higher score than P/R.
No new unresolved ruling is requested.

## Families and disposition

`tools/families.py --json /tmp/m7-solsw134-families.json` found two families
containing pool members. No other pool member has a listed exact family.

- st1b `func_80105108`: out-of-pool copy st1b/npcs_and_scene_anims
  `func_8010603C` (112 B), untouched even though it shares the overlay.
- st1b `func_80105408` (212 B): out-of-pool copies st03 `func_8010BA38`,
  st05 `func_80110C64`, st06 `func_8010C5C4`, st08 `func_8010683C`,
  st0a `func_80107700`, st0c `func_80105794`, st10 `func_801054B8`,
  st11 `func_801040D0`, and st12 `func_801045E4`, all untouched.

There is no successful form to port and no naming pass to apply to a newly
promoted function. Existing comments, names, and fixtures are unchanged.
Scratch driver, timings, and full tool logs are under `/tmp/m7-solsw134/`;
baseline logs are `/tmp/m7-solsw134-FUNC.baseline.log`. They are local evidence,
not committed generated assembly or game data. Final validation is recorded
in `.team/m7-solsw134-report.md`.
