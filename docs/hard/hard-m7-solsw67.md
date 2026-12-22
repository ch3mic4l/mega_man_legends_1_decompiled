# m7-solsw67 r1: bounded MATCHING retries

Base: `3c6943086`, branch `solsw67`, 2026-11-04.
Result: **0 promoted / 4 fresh misses / 12 untried after scoring and history screening**.
A miss includes the logo representation experiment, not just a compiled replacement body.
All production source, compiler settings, declarations, symbols, fixtures and tiers remain
at the base. The logo entry stays ASM; the other fifteen entries stay FUNCTIONAL.
No permuter, farm test or local PC test ran.

## Measurement conditions

All sixteen pool entries were scored with `tools/diff.py FUNC --nonmatching`, adding
`--unit st11/area_spawns_and_near_actors` and `--unit st06/cutscene_stage_step` for the ambiguous names. Missing
expected objects were generated with `make expected`. The sandboxed legacy compiler
emitted no assembly, leading to MASPSX's misleading missing `-G0`/`-G32` input errors;
successful compiler measurements used execution outside the sandbox. Setup failures
are not source-form measurements.

The configured pipelines are unchanged: logo and overlays use -G0,
`main/game_states.c` has its existing -G0 cut, and `main/actor_anim.c` uses -G32.
The brief's measure-first exceptions `func_80018534` and `func_8001246C` are outside
this pool and were not measured or edited.

Fresh function probes used `gprobe.compile_c` and `diff.diff_function`, the same
implementations used by `tools/diff.py`. Each temporary translation unit activates
only the selected NON_MATCHING group; other groups retain their normal PS1 state.
The compiler configuration is resolved from the real source path, and the unchanged
linked ELF supplies relocation addresses. Whole-unit NON_MATCHING and isolated
normal-context scores are deliberately distinguished. All candidates and objects
were under `/tmp/m7-solsw67`; production source was never edited.

## Priority logo entry: func_80011DA8

Investigated first. Prior: `docs/hard.md`'s fade-in setup entry,
`docs/hard/hard-m7-leftover1.md`, and `.team/prior/hard-m7-solsw46.md`.
The original setup stores whole words over the scene/step and fade/hold byte pairs.
The current independent byte objects cannot legally receive those word stores.
Previously logged ordinary union, struct, byte-array and volatile layouts were not
repeated. The newer load-before-call and typed-pointer rulings do not permit
overrunning those byte objects.

Fresh layout probe: replace each pair by one four-byte union, with a `u32 word`
member and an unsigned bitfield view containing two eight-bit fields and a sixteen-bit
reserved field. `PS1_LAYOUT(LogoStateWord, 4)` checks its size. Rewrite the existing
byte-handler expressions through those real union fields, keeping the two base
symbols and removing the separate interior-byte extern declarations in the scratch
copy. This tests the representation prerequisite before drafting the setup body;
no overlapping extern or scalar-object overrun is introduced.

The unchanged scratch control matches all five handlers. Candidate object figures:

| Existing handler | Differing lines / score | Candidate / expected bytes |
| --- | ---: | ---: |
| `Logo_scene_fade` | 48 / 2665 | 276 / 324 |
| `Logo_scene_wait` | 23 / 1200 | 140 / 140 |
| `Logo_scene_movie` | 23 / 1200 | 156 / 156 |
| `Logo_scene_launch` | 49 / 2135 | 716 / 744 |
| `Logo_scene_run` | 4 / 20 | 60 / 60 |

The first four have substantive instruction/frame changes, including the same
interior-address sharing problem. The runner's four scored lines are relocation
notation, not a distinct instruction-shape failure. The other handlers already
disqualify the layout. Initial scratch compilation lacked the header defining
`PS1_LAYOUT`; adding `ps1ptr.h` corrected that setup error before these measurements.
No setup-C match is claimed: its initial 480-byte MATCH is still INCLUDE_ASM.
About 3 focused minutes; unchanged ASM.

## Fresh miss: st11 func_8010011C

Prior: `hard-m7-devsweep2.md`, `hard-m7-stageasm16.md`,
`hard-m7-stagerule1.md`, and prior solsw22/34/44.
The refused early table-address local was not restored. Fresh probes keep the
extra-word read at its final scratchpad store, after the preceding stores:

| Isolated normal-context form | Lines / score | Candidate / expected bytes |
| --- | ---: | ---: |
| Unchanged control | 6 / 460 | 360 / 360 |
| Reuse consumed `off` for the extra word, then store it immediately | 22 / 555 | 360 / 360 |
| Reuse consumed `off` for the extra-word table index at that point | 6 / 460 | 360 / 360 |
| Scoped const element pointer formed only at that final store | 8 / 480 | 360 / 360 |

The 11-02 consumed-local reuse ruling covers the first two new forms. The late
pointer crosses no call and is not the refused F354 early address. None matches;
the original six-line scheduling difference remains best. About 2 focused minutes;
unchanged FUNCTIONAL, existing fixture retained.

## Fresh miss: st11 func_801007CC

Prior: `hard-m7-stagefam3.md`, `hard-m7-stagerule1.md`,
`hard-m7-retry2a.md`, `hard-m7-solsw32.md`, and prior solsw44.
Earlier shadow pointers, direct-y temporaries, local aggregate snapshots and
compound subtraction were not repeated. No subtraction moves across its
overlapping shadow-position copy.

Two fresh terminal control-flow forms make a disabled actor return before the
effect-flag test, or make either disabled gate return before an unconditional
effect tail. Both preserve short-circuit evaluation, all prior calls and the
copy-before-subtraction order. Both tie the isolated control: **7 lines / score
285, 640 / 644 B**. These are real exits, with no empty reload block or duplicated
flag test. About 1 focused minute; unchanged FUNCTIONAL and fixture retained.

## Fresh miss: main func_80015DB4

Prior: `hard-m7-mainninth1.md`, `hard-m7-mainretry3.md`,
`hard-m7-mainrule1.md`, `hard-m7-swfix18.md`, and prior solsw21/52.
Previously logged table-row, named-table-base and head/tail pointer forms were
not repeated. Fresh probes read the display-buffer address before computing the
ordering-table head, or reverse the two existing pointer declarations without
changing their assignments. Both tie the isolated control: **8 lines / score
250, 308 / 308 B**. The independent reads occur after the final opaque call,
under the 11-02 independent-read ordering ruling. No integer pointer round trip,
OT macro change or compiler-setting change is used. About 1 focused minute;
unchanged FUNCTIONAL and fixture retained.

## Complete pool census

Figures below are whole-unit NON_MATCHING baselines, not sixteen fresh conversion
attempts. All unchanged code is at base `3c6943086`; the documentation commit does
not alter any function. Screened-only rows took under one focused minute each.

| Function / unit | Lines / score | C / expected bytes | Disposition and controlling history |
| --- | ---: | ---: | --- |
| `func_80011DA8` / logo | ASM MATCH | 480 / 480 | Fresh representation miss above; no C result. |
| `Actor_bone_pose_build` / main | MATCH | 512 / 512 | Untried: private eight-byte frame pad; no single qualifying sibling. mainsecond2, retry3a, prior solsw33/54. |
| `func_80114988` / st06 | MATCH | 352 / 352 | Untried: private sixteen-byte frame gap; prior original-sibling audit does not cover the full gap. stagesingle1, prior solsw5/29/49. |
| `func_80105D20` / st06 | MATCH | 2296 / 2296 | Untried: unsupported frame gap and global address held across a call for one update. retry2a, prior solsw30/46. |
| `func_80101218` / st11 | 3 / 15 | 388 / 388 | Untried: early sub pointer serves one random halfword; byte-split workaround explicitly refused 11-03. stagefam3, prior solsw34/44. |
| `func_800175FC` / main | 4 / 400 | 8 / 24 | Untried: native no-op cannot express machine stack restoration. mainretry3, retry3a, prior solsw52. |
| `func_800175D8` / main | 6 / 600 | 8 / 32 | Untried: corresponding machine stack save/switch. Same prior records. |
| `func_8010011C` / st11 | 6 / 460 | 360 / 360 | Fresh miss above; F354 early address remains refused. |
| `func_801007CC` / st11 | 7 / 285 | 640 / 644 | Fresh terminal-control-flow miss above. |
| `func_80115F34` / st06 | 11 / 634 | 108 / 116 | Untried: early +0x4E0 address feeds one pass across opaque calls; 11-03 permits loads only. families18, stageasm35, prior solsw49. |
| `func_80015DB4` / main | 18 / 300 | 308 / 308 | Fresh independent-read/declaration-order miss above. |
| `func_80016E90` / main | 74 / 3919 | 328 / 324 | Untried: primitive cursor, geometry constants and display-slot forms already tried. mainleast1, prior solsw10/21/52. |
| `func_80033F04` / main | 98 / 3498 | 780 / 696 | Untried: absolute extern addressing; one-member scalar wrapper refused, no D1 approval. mainsecond4, mainrule1, prior solsw54. |
| `func_80124158` / st1a | 105 / 3746 | 1216 / 1216 | Untried: typed controller and object-field forms already tied their controls. stagefam1, prior solsw13/20/49. |
| `func_80125E80` / st1a | 145 / 6532 | 892 / 932 | Untried: prior typed map/row, loop and tile-copy forms; no new covered route. stagefam2, prior solsw13/20/49. |
| `func_800329D4` / main | 474 / 45212 | 2008 / 1996 | Untried: large unpack/dispatch allocation gap; no newly applicable ruling. mainbig6, mainrule1, prior solsw33/54. |

## Exact families outside the pool

`tools/families.py --json` reports these exact memberships. There is no second
in-pool member in any group and no successful form to port. All listed copies
outside this pool remain untouched.

| Bytes | Pool member | Other reported members |
| ---: | --- | --- |
| 360 | st11 `func_8010011C` | st0a/st17/st1d `Stg_entry_setup` |
| 388 | st11 `func_80101218` | st05 `func_8010B438`; st06 `func_80108F6C`; st0a `func_801029CC`; st0c `func_801028DC`; st10 `func_80101F5C` |
| 644 | st11 `func_801007CC` | st05 `func_8010A9EC`; st06 `Stg_actor_shadow_step`; st0a `Stg_actor_shadow_step`; st0c `func_80101E90`; st10 `Stg_actor_shadow_step` |
| 116 | st06 `func_80115F34` | st0b `func_801028E8`, `func_80102F24`, `func_8010355C`; st17 `func_8010787C`, `func_80109CA4` |
| 1216 | st1a `func_80124158` | st00 `func_80111810`; st09 `func_801179AC`; st0e `func_8010918C`; st13 `func_80105088`; st14 `func_801012CC`; st1d `func_801109A4` |
| 932 | st1a `func_80125E80` | st09 `func_8011A09C`; st0e `func_8010D448`; st13 `func_80108B70`; st14 `func_80104B38` |

No unresolved ruling question or retained candidate remains. No promotion means
no fixture retirement, symbol rename or separate naming commit is due. Work ended
before the 03:35 local cutoff after the new permitted forms above failed and the
remaining entries were screened against their documented boundaries.
