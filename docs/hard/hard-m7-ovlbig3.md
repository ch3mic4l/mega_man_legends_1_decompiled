# m7-ovlbig3: large overlay controllers

Range base: `c48a665e3cf5e8b1823ea5f926e89344b93e3498` (merge of master into lane6).
The conversions retain `INCLUDE_ASM` on the PS1 build and use defined C under
`NON_MATCHING`. No scheduling form was used to seek a byte match.

| Overlay / function | Tier | C / original bytes | Differing lines | Score | Equivalence cases / assertions |
|---|---|---:|---:|---:|---:|
| st0b `func_801058E4` | FUNCTIONAL | 1244 / 1252 | 127 | 6168 | 2592 / 7777 |
| st05 `func_80125880` | FUNCTIONAL | 920 / 980 | 98 | 3755 | 3024 / 9073 |
| st1a `func_80103ECC` | FUNCTIONAL | 880 / 876 | 61 | 1200 | 2304 / 6913 |
| st1a `func_801226E4` | FUNCTIONAL | 900 / 832 | 91 | 5016 | 3456 / 10369 |

Figures are from `tools/diff.py --nonmatching`, not a matching-build conversion.
The defined forms are outside a near-match search; no farm permuter was started.
Earlier attempts are in `hard-m7-ovlbig1.md`, `hard-m7-swarm31.md`,
`hard-ptrorder.md`, `hard-dwaudit.md` and `hard-m7-sw29.md`.

Each test calls the production entry through its exact `void (StgRec *)`
prototype. It compares the entire synthetic PS1 RAM, ordered callee arguments
and the actor state observed at each call with a separate assembly model.
Doubles include mutations that distinguish cached values from post-call reloads.
Randomized bytes surround explicit signed, wrap and branch-boundary cases.

- st0b: waypoint selection, signed cursors, distance/speed thresholds, both timer
  paths, scratchpad low bits and component retirement. A timer-mask mutant
  (`0x3F` to `0x1F`) failed 35 of 7777 assertions; the restored body passed.
- st05: dispatch, signed sound phases, hit masks, life/cooldown byte wrap,
  matrix/draw order, unsigned spin decay and effect arguments. A spin-step mutant
  (`0x100` to `0x80`) failed 1526 of 9073 assertions; the restored body passed.
- st1a intro: player saved pose, all initial states, frame 45's two effects,
  frame 31..89 child updates, frame 90 release and callee changes. Removing the
  frame-45 fallthrough failed 288 of 6913 assertions; the restored body passed.
- st1a trail: collision reset, allocator failure/alias, history copies, normalized
  direction, full-width signed speed clamp and wrapping fixed-point motion. Doubles also
  leave vector pad halfwords untouched; the defined C initializes those pads.
  A motion-cutoff mutant (`age < 60` to `age < 59`) failed 48 of 10369 assertions;
  the restored body passed.

Overlap guard: st1d `func_80100920` stays untouched because m7-stageasm7 claims
it on master/lane3/decomp/lane4. st14 `func_8010CDB0` is already FUNCTIONAL on
farmhits and is claimed by m7-stageasm5. The six required branch checks were
repeated before each remaining conversion. The old m7-farmhits12 unit listing
for st1a/boss_and_shots concerns the documented sibling `func_80122DEC`.

Proposed names, scope and remaining naming uncertainty are in `docs/naming.md`.
