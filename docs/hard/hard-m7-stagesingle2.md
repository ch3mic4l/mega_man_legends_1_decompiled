# m7-stagesingle2 r1: FUNCTIONAL singles in st0a, st0b, st0c, st0d, st0f, st10, st11, st12

Range base: `e531a588d` (master merged into `farmhits`; `make check` and `make pc-check` green on the merged tree).

## Step 0: census

Scope: every FUNCTIONAL (`#ifdef NON_MATCHING`) function in the eight overlays that is in no family of 2 or more
copies per `tools/families.py --json`. 38 FUNCTIONALs are in scope by overlay; 9 of them have a copy in another
overlay and are excluded as family members:

| st0b function | Its copy |
|---|---|
| `func_80115BCC` | st0d `func_8010B6E8` |
| `func_80115780` | st0d `func_8010B29C` |
| `func_80111E90` | st0d `func_801042D0` |
| `func_80115068` | st0e `func_8010D9F8` |
| `func_80115270` | st0e `func_8010DC00` |
| `func_80114E5C` | st0e `func_8010D7EC` (that copy is MATCHING: an easy family pickup for a family lane) |

(and their partners in st0d). st10 and st11 have no FUNCTIONAL singles. That leaves the 29 rows below.

Measurement: `tools/diff.py FUNC --unit UNIT --nonmatching` on the current source (the unit's own compiler,
`-G0`). "0 (with the device)" means the current FUNCTIONAL body matches only through a recorded device
(devicelint); the earlier-rounds cell gives the plain-form distance where one is recorded. Bytes are the target
symbol size from the asm header. A one-line distance on a `j` target alone is an artefact of the nonmatching
build's layout. Sorted by lines off, then size.

| # | Overlay | Function | Bytes | Lines off now | Earlier rounds | Permuter run | In / excluded |
|---:|---|---|---:|---|---|---|---|
| 1 | st0b | `func_80103858` | 104 | 0 (with the device) | devsweep2 D7, stageasm55: plain 10 lines, 92/104 B | n | **in**: stagesingle2 r5: current device body still 0 lines; direct field address / guard return 10 lines, 92/104 B (score 529); no distinct field access through the saved pointer |
| 2 | st0b | `func_80104364` | 160 | 0 (with the device) | devsweep2 D7, stageasm55: plain 10 lines, 148/160 B | n | **in**: stagesingle2 r5: current device body still 0 lines; direct field address / guard return 10 lines, 148/160 B (score 529); no distinct field access through the saved pointer |
| 3 | st0b | `func_8010179C` | 200 | 0 (with the device) | devsweep2, stageasm55: early one-field read; plain 14 lines, 196/200 B | n | **in**: stagesingle2 r5: current device body still 0 lines; typed `rec->f24` 13 lines, 196/200 B (score 210); six child-store orders 13-17 lines; no main/global representation changes allowed |
| 4 | st0b | `func_8010295C` | 332 | 0 (with the device) | devsweep2 D7 (raw sub-record pointer across a call), stageasm55 | n | **in**: stagesingle2 r5: current device body still 0 lines; direct `rec->f4E0` 23 lines, 316/332 B (score 1189); if/else arms 32 lines, 292/332 B (score 2464); one dynamic pointer pass per branch, no field access |
| 5 | st0b | `func_8010D118` | 368 | 0 (MATCHING; see r5 note) | devsweep2, stageasm55: early read / repeated expression, plain 4 lines | n | **MATCH in r1**; stagesingle2 r5: already settled, real PS1 diff MATCH (NON_MATCHING diff also MATCH); skipped |
| 6 | st0c | `Stg_entry_setup` | 464 | 0 (with the device) | devsweep2 (rect_off reused for the entry word), famport3/4, stageasm56 (j450) | y | excluded: recorded device, searched j450, no usable gain; the st03 copy matched through `stgrect.h`, which this copy already went through in famport3/4 |
| 7 | st0b | `func_8010B6D8` | 508 | 0 (MATCHING; see r5 note) | devsweep2, stageasm55: early read, plain 5 lines | n | **MATCH in r1**; stagesingle2 r5: already settled, real PS1 diff MATCH (NON_MATCHING diff also MATCH); skipped |
| 8 | st0b | `func_801045F8` | 772 | 0 (with the device) | devsweep1 D4 brightness constant, stageasm55: plain 2 lines | n | excluded; r2: farm yju39fi3 (30 min): its only score-0 parks the constant again; plain 2 lines (score 20); **MATCH in r4** (named constant local, ruling 2026-11-01) |
| 9 | st0b | `func_80106E4C` | 288 | 0 (MATCHING; see r5 note) | devsweep2 (D7, 359cd9866), stageasm55 | n | **MATCH in r1**; stagesingle2 r5: already settled, real PS1 diff MATCH; NON_MATCHING diff 1 relocation line (score 5); skipped |
| 10 | st0a | `func_8010CB1C` | 152 | 2 (score 60) | devsweep1 D4, stageasm12, stageasm44: plain 2 lines (`li a1,2` placement) | y | **MATCH in r2** (typed +0x440 links block, a9c150aa7) |
| 11 | st0a | `func_8010BECC` | 468 | 4 (score 30) | devsweep1 D4 (brightness-fill loop, same shape as func_80105118), stageasm12/16/44 | y (the func_80105118 run applies) | excluded; r2: farm yjut1dr8 (30 min): score 0 only with a parked constant; plain 4 lines (score 30); **MATCH in r4** (named constant local, ruling 2026-11-01) |
| 12 | st0b | `func_80117B14` | 316 | 7 (score 255) | stageasm55, farm j422 (30 min): only devices | y | excluded; r2: 6 lines (score 250), committed 28e314307 (side test as one conditional) |
| 13 | st0b | `func_80112D10` | 520 | 7 (score 35) | stageasm55: D8 fake primitive view at +0x90 | n | excluded; r2: farm yjxu9fwv (30 min) nothing better; the target frame is 0x28 against 0x18, only an unused frame local gives it; **MATCH in r4** (sibling frame slot with func_80113120, typed `StgPosUV` view: see Round 4) |
| 14 | st0b | `func_80114A14` | 272 | 12 (score 315) | stageasm55: the permuter best duplicates the colour store | y | **MATCH in r2** (grey level as one value, 408e2e917) |
| 15 | st0b | `func_80105118` | 664 | 12 (score 60) | devsweep1 D4, stageasm55 | y | excluded; r2: 3 lines (score 25): `li` order of the fill constant, parked-constant shape; **MATCH in r4** (named constant local, ruling 2026-11-01) |
| 16 | st0b | `func_801071D0` | 200 | 13, size 196 vs 200 bytes (score 281) | stageasm55: dead end, 196/200 B | y | excluded; r2: 11 lines (score 271): the target stores a fifth stack word; no plain form found |
| 17 | st0b | `func_80106278` | 728 | 0 (MATCHING; see r5 note) | devsweep2 D7, stageasm55: inline form 25 lines | n | **MATCH in r1**; stagesingle2 r5: already settled, real PS1 diff MATCH; NON_MATCHING diff 10 relocation lines (score 50); skipped |
| 18 | st0b | `func_80114DAC` | 144 | 21 (score 350) | stageasm55: ~60k permuter iterations | y | **MATCH in r2** (rec itself, no StgFx alias, acd1b0c4b) |
| 19 | st0a | `func_8010E8A0` | 188 | 0 (MATCHING; see r5 note) | stageasm12 (22 lines), devsweep2:242 D7 raw `u16 *` single use | n | **MATCH in r1**; stagesingle2 r5: already settled, real PS1 diff MATCH; NON_MATCHING diff 7 relocation lines (score 35); skipped; the st0e SRAV function is different |
| 20 | st0b | `func_801048FC` | 2076 | 22, size 2072 vs 2076 bytes (score 770) | stageasm55 r2 (276 -> 22 lines), farm j476; `docs/hard.md`:818 records a 6-line 2076 B form | y | **in** (low): recover the recorded 6-line form; no new permuter run |
| 21 | st12 | `func_801019EC` | 284 | 23 (score 313) | devsweep2 D5, stageasm26/46/54 (56 -> 23 lines, matrix union through eight words) | n | **Closed in r4**, stays FUNCTIONAL: no sibling shares its frame; stagesingle2 r5: remeasured 23 lines, 284/284 B (score 313), no new search |
| 22 | st0a | `func_80111680` | 264 | 26 (score 1830) | stageasm12, devsweep1 D4 parked limit: plain cap `> 0x3200` gives `slti 0x3201`, 24 lines | n | excluded; r2: 26 lines (score 1830) unchanged: the cap needs the parked limit; **MATCH in r4** (named constant local, ruling 2026-11-01; no loop: see Round 4) |
| 23 | st0b | `func_80113324` | 236 | 32, size 248 vs 236 bytes (score 1124) | stageasm55: searched, 248/236 B | y | excluded; r2: 18 lines, 236/236 B (score 545), committed 1810141ff (D_8011BC4C as a (u, v) pair table) |
| 24 | st0f | `func_80103A74` | 436 | 39, size 452 vs 436 bytes (score 1618) | devsweep2:262 D7 (the inlined form not measured), stageasm26/46/51: 39 lines, 452/436 B | n | **in**: the inlined / typed form was never measured |
| 25 | st0b | `func_80116728` | 772 | 47 (score 1065) | stageasm55: searched | y | excluded; r2: 29 lines (score 440), committed dfaae5d42; the rest needs the func_8005D844 return type (s8 in main, the asm uses it as u8): ruling asked; **MATCH in r4** (u8 third parameter, `s8` `PL_WORK.f449`: see Round 4) |
| 26 | st0b | `func_801058E4` | 1252 | 71, size 1244 vs 1252 bytes (score 1960) | stageasm55 r2 (98 -> 71 lines), farm j477; `docs/hard.md`:821 records an 11-line 1252 B form | y | **in** (low): recover the recorded 11-line form; no new permuter run |
| 27 | st0b | `func_80117F30` | 1228 | 120, size 1180 vs 1228 bytes (score 6131) | stageasm55: device, 1180/1228 B | n | excluded; r2: 87 lines, 2988 (was 6131), committed 41a8b7ca8 (D_80098934 as a scalar, XDECL exception); farm ylyx2had |
| 28 | st0b | `func_80105DF4` | 748 | 141, size 712 vs 748 bytes (score 8265) | stageasm55: device, 712/748 B | n | excluded; r2: 23 lines, 752/748 B (score 810, was 8265), committed 39659ce4b (typed turret block at +0x380) |
| 29 | st0d | `func_80108040` | 1064 | 200, size 1000 vs 1064 bytes (score 12790) | sw29, stageasm17/26 (farm ujq0e6z1), devsweep2, famport2/3/4, stageasm56: 1000/1064 B | y | excluded; r2: not reached (budget) |

## Results (r1, 2026-11-01)

MATCHING (device-free, functest kept, `make check` green), each with a `[stage]` and a `[sym]` commit:

| # | Function | How |
|---:|---|---|
| 5 | st0b `func_8010D118` | typed sub-record pointer with 2+ field uses replaces the early read |
| 7 | st0b `func_8010B6D8` | same angle |
| 9 | st0b `func_80106E4C` | every +0x380 field through one typed `StgSub380 *` |
| 17 | st0b `func_80106278` | typed `StgSpawnSeq` sub-record |
| 19 | st0a `func_8010E8A0` | typed +0x440 sub-record (`StgF440Blk`) |

Closer FUNCTIONAL bodies (device-free, functest passes):

| # | Function | Before | Now | What is left |
|---:|---|---|---|---|
| 20 | st0b `func_801048FC` | 22 lines, 2072/2076 B (score 770) | 10 lines, 2076/2076 B (score 60) | parts-loop `li` order, `f09` toggle register; already permuted (j476) |
| 21 | st12 `func_801019EC` | 23 lines (score 677) | 23 lines (score 313) | only frame offsets: the target frame is 0x10 larger (sp+0x10..0x1F unused); only an unused frame local (a device) gives it. Ruling asked; r4: closed, no sibling (stays FUNCTIONAL). |
| 26 | st0b `func_801058E4` | 71 lines, 1244/1252 B (score 1960) | 37 lines, 1252/1252 B (score 680) | waypoint address sum order, speed clamp register, compare block, loop add order (`docs/hard.md`) |

Tried, unchanged (no honest device-free form found):

| # | Function | Finding |
|---:|---|---|
| 1, 2 | st0b `func_80103858`, `func_80104364` | the rec+0x4E0 pointer is used once, in a delay slot; a typed sub-record has no second field use |
| 3 | st0b `func_8010179C` | needs a typed 0x800BC7xx struct in main (out of scope) |
| 4 | st0b `func_8010295C` | `sub_rec = rec->f4E0` held across a call is the device; the plain form is worse (devicelint misses it: array-decay recall gap) |
| 24 | st0f `func_80103A74` | matches only with a single-use `&rec->sub` pointer; the inlined form is worse. **Ruling asked** (is a single-use typed sub-record pointer acceptable here?) |

## Round 2 results (2026-11-01)

Range base `8d686d102` (merge of master). Every row r1 did not reach was measured again, closest first, 45 min each.

MATCHING (device-free, functest kept, `make check` green), each with a `[stage]` and a `[sym]` commit:

| # | Function | How |
|---:|---|---|
| 10 | st0a `func_8010CB1C` | the links at +0x4C0 / +0x528 through one typed `StgLinks440 *` (6 field uses), the child loop as a plain indexed `for` |
| 14 | st0b `func_80114A14` | the grey level (old `f0B` << 2) computed once and or-ed into each channel |
| 18 | st0b `func_80114DAC` | `rec` used directly (an `StgFx *` alias added a pseudo), the grey level once at the top of the else block; its `docs/hard/hard-m7-sweep92.md` heading is removed |

Closer FUNCTIONAL bodies (device-free, functest passes):

| # | Function | Before | Now | What is left |
|---:|---|---|---|---|
| 12 | st0b `func_80117B14` | 7 lines (255) | 6 lines (250) | the side test's register choice; farm j422 found only devices |
| 23 | st0b `func_80113324` | 32 lines, 248/236 B (1124) | 18 lines, 236/236 B (545) | the colour words: `or` operand order and the store order of the 0x64 word and +0x14 (a `lw a2,0xd0(a0)` read early in the target) |
| 25 | st0b `func_80116728` | 47 lines (1065) | 29 lines (440) | `func_8005D844`'s return is `s8` in main (`src/main/collide_moji_hud.c`), the asm here masks it as `u8`: a prototype ruling |
| 27 | st0b `func_80117F30` | 120 lines, 1180/1228 B (6131) | 87 lines (2988) | `D_80098934` is a scalar in this file (xdecl exception); the cc1 form uses one more saved register (s6, frame slots shift) and keeps the OT pointer in another register; farm ylyx2had (30 min, 73,000 iterations): best 2485 only with a copy local of `scroll` (a device); its device-free outputs move a `SetDrawMove` above the `rc` writes it reads |
| 28 | st0b `func_80105DF4` | 141 lines, 712/748 B (8265) | 23 lines, 752/748 B (810) | the first `f56` read is `lh` in the target, `lhu` here; the target puts the cooldown store in the null check's delay slot |

Tried, unchanged (no honest device-free form found):

| # | Function | Finding |
|---:|---|---|
| 8 | st0b `func_801045F8` | farm yju39fi3: score 0 only with the parked brightness constant (2 lines plain) |
| 11 | st0a `func_8010BECC` | farm yjut1dr8: score 0 only with a parked constant (4 lines plain) |
| 13 | st0b `func_80112D10` | farm yjxu9fwv: nothing better; the target frame is 0x28 against 0x18, so only an unused frame local (a device) matches |
| 15 | st0b `func_80105118` | 3 lines: the fill constant's `li` order (the parked-constant shape) |
| 16 | st0b `func_801071D0` | 11 lines: a fifth stack word the plain form does not need |
| 22 | st0a `func_80111680` | 26 lines: the cap `> 0x3200` needs the parked limit |

Not reached: 29 st0d `func_80108040` (exhausted camera search, no fresh angle).

## Round 3: pure ASM (2026-11-01)

Range base `de4b78ed1` (merge of master; `make check` and `make pc-check` green on the merged tree).

Census: every `INCLUDE_ASM` line of `src/ovl/{st0a,st0b,st0c,st0d,st0f,st10,st11,st12}/*.c` outside any
`#ifdef NON_MATCHING` block, minus the never-touch list and `tools/families.py --json` members (families of 2 or more copies).

| Function | Overlay | Bytes | Callees | Status |
|---|---|---:|---|---|
| (none) | | | | |

The pool is empty: each of the 96 `INCLUDE_ASM` lines of the eight overlays (st0a 21, st0b 30, st0c 10, st0d 7, st0f 2,
st10 11, st11 11, st12 4) is the `#else` arm of a `#ifdef NON_MATCHING` block with a C body, i.e. a FUNCTIONAL row (the
census of Step 0 and its family exclusions). The asm files no source line names (st0a `func_80104C14`, st0b
`func_801003E4`, `func_80114FB4`, `func_80116340`, ...) are stale splits of functions since renamed in C
(`Stg_near_actor_step`, `Stg_entry_setup`, `Stg_effect_fade_step`, ...), not unconverted code.

## Round 4 (2026-11-01)

Range base `de677b205` (merge of master). The user's named-constant-local ruling (2026-11-01, `docs/lane-rules.md`)
applied to the four functions it was raised for. In each, `const` breaks the match, so the local is a plain one
with a comment saying what it means; it is set once at its declaration and never reassigned.

| # | Function | Local | Register in the asm | `const` form | Plain form | Result |
|---:|---|---|---|---|---|---|
| 15 | st0b `func_80105118` | `u32 bright = 0x4210` (block scope; u16 before the formlint PLAIN MATCH) | `a0`, loaded ahead of the counter `v1` | 3 lines (score 25) | 11 lines, 656/664 B at function scope | **MATCH** |
| 8 | st0b `func_801045F8` | `u32 bright = 0x4210` (block scope; u16 before the formlint PLAIN MATCH) | `a0`, ahead of the counter `a1` | 2 lines (score 20) | 17 lines, 780/772 B at function scope | **MATCH** |
| 11 | st0a `func_8010BECC` | `u32 bright = 0x4210` (block scope; u16 before the formlint PLAIN MATCH) | `a1`, ahead of the counter `a0` | 2 lines (score 20) | | **MATCH**, functest kept |
| 22 | st0a `func_80111680` | `s32 cap = 0x3200` | `v1`: the `slt` and the `sh` of the cap | 24 lines (`const` folds the compare to `slti 0x3201`) | `s16`: 15 lines, 268/264 B | **MATCH**, functest kept |

`func_80111680` has no loop: the asm holds the cap in its own register for the compare and the store. devicelint D4
still reports `cap` (a constant read in 2 statements); the ruling's comment clause covers it (const breaks the
match). If the ruling is read as loops only, that one commit reverts to FUNCTIONAL (26 lines).

Round 3 had already shown for `func_80105118` that no plain loop shape puts the constant first (`do`/`while`, `i > -1`,
the counter set before the `if`, a pointer cursor, the inverted test: 2 to 20 lines; three other shapes overflow
ST0B.BIN's chunk) and that farm `ysfx3fj9` reached score 0 only with the constant in a local.

### Round 4: the prototype and frame-gap rulings

| # | Function | Before r4 | Result |
|---:|---|---|---|
| 25 | st0b `func_80116728` | 29 lines (score 440) | **MATCH**. With `func_8005D844`'s third parameter `u8` (the shared prototype, ruling 2026-11-01) the NON_MATCHING body measured 48 lines (score 340); a typed `StgRec *stage` local for the stage record gave 24 lines (score 120, relocations only), and with the guard dropped 1 line was left: `li -1` against `li 0xff` for the store to `PL_WORK.f449`. The field is signed: main `Player_records_update` reads it with `lb`, so `include/plwork.h` now has `s8 f449` (own `[sym]` commit 762515f28; `make check` green on it alone, functest `func_80063C30` PASS). Functest `st0b_Stg_setup_lake_boat_encounter` kept (PASS). |
| 13 | st0b `func_80112D10` | 7 lines (score 35, all relocations) | **MATCH**. Its frame (40 B, `s0`/`ra` at sp+32/36, sp+16..31 unused) is the same as `func_80113120` in the same unit, which has the same caller: `func_80112CA8` calls `func_80113120` directly and this function through `D_8011BC58`. The comment names the sibling. The D8 byte stores at +0x96/+0x97 became the `u`/`v` fields of `StgPosUV` (`include/stgpos.h`), the primitive head at +0x90. There was no functest (byte identity was the proof), so none was added. |
| 21 | st12 `func_801019EC` | 23 lines (score 313) | **Stays FUNCTIONAL**, no code change. Its frame is 0x60 (used 0x20..0x58, sp+0x10..0x1F unused). No other function in `st12/near_actor_modes` has a 0x60 frame (the largest is `func_8010306C`, 0x40), so no sibling shares the slot; `docs/hard/hard-m7-devsweep2.md` also notes that no same-frame sibling exists. Under the 2026-11-01 frame-gap ruling, a gap that only one function has stays FUNCTIONAL. |

## Round 5 (lane4, 2026-11-02)

Range base: `5687c4e8b6e157ce7bd17aea6c7fe46deee16ef1` (master merged into lane4).
No new MATCHING or closer FUNCTIONAL body: production source, prototypes and fixtures are unchanged.
The four open device bodies each still give MATCH with `tools/diff.py --nonmatching`; retaining those
FUNCTIONAL bodies is required rather than landing a worse direct-expression form.

| # | Function | Device-free retry | Result |
|---:|---|---|---|
| 1 | st0b `func_80103858` | Direct `rec->f4E0` at the call, with either the existing `if` or a guard return: 10 lines, 92/104 B, score 529. | The original saves +0x4E0 in s1 across the animation call, then passes it once. There are no sub-record field accesses, so neither the 2-distinct-fields rule nor the read-plus-typed-pass rule applies. Retained FUNCTIONAL. |
| 2 | st0b `func_80104364` | Direct `rec->f4E0` at the call, with either the existing `if` or a guard return: 10 lines, 148/160 B, score 529. | The same one-pass saved pointer, across two calls; no honest second field use. Retained FUNCTIONAL. |
| 3 | st0b `func_8010179C` | Replace the raw +0x24 load with typed `rec->f24`: 13 lines, 196/200 B, score 210. All six orders of the independent child stores: 13-17 lines, all 196/200 B (scores 210-395). | Typed child storage already has three distinct fields; it does not prevent the link load moving above the two reset stores. No typed view of main globals, barrier, volatile or unrelated field read was added. Retained FUNCTIONAL. |
| 4 | st0b `func_8010295C` | Direct `rec->f4E0` in each switch arm: 23 lines, 316/332 B, score 1189. Complete if/else-if arms: 32 lines, 292/332 B, score 2464. | Each selected branch passes the pointer once after an animation call, with no sub-record field access. Typing that pointer cannot supply a second honest use. Retained FUNCTIONAL. |

Direct candidates were compiled independently with the unit's unchanged `-G0` pipeline and compared
against the expected object with the fresh linked st0b ELF. The child-store and if/else control-flow
probes used one combined direct-expression scratch source; their scores include that layout context.
No device-free candidate was within 8 lines, so no farm permuter run was eligible. No compiler flags,
cuts, missing arguments, frame locals, cancelling operations or repeated loop-invariant expressions
were introduced. No new ruling is requested: the existing limits cover the four blockers.

Rows 5, 7, 9, 17 and 19 were already settled in r1: `func_8010D118`, `func_8010B6D8`,
`func_80106E4C`, `func_80106278` and st0a `func_8010E8A0` all still MATCH in the real PS1 build.
The NON_MATCHING measurements are respectively 0, 0, 1, 10 and 7 lines (scores 0, 0, 5, 50, 35);
the nonzero counts are relocation differences from compiling other FUNCTIONAL bodies. These are
not regressions in their plain-C PS1 bodies. The family census still classifies these requested
identities as singles. The st0e `func_8010E8A0` mentioned in the brief is a different 372 B function
using SRAV; st0a's 188 B function is the already-matched player-view predicate, with no variable shift.
Row 21 was closed in r4: st12 `func_801019EC` remains 23 lines (score 313), size 284/284 B;
its unique unused frame gap has no sibling evidence and was not reopened.

Remaining assigned blockers, closest plain form first: rows 1 and 2 (10 lines), row 3 (13), row 4 (23).
Other still-open census work was not part of this retry list: row 20 (`func_801048FC`, previously
10 lines; already permuted), row 26 (`func_801058E4`, previously 37), row 24 (st0f `func_80103A74`,
one-use pointer blocker). Excluded rows and family members were not changed.
