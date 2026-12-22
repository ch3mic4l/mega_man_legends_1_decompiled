# m7-smallasm2 r1: overlay asm functions of 300-572 B (coder2, 2026-10-27)

The list holds 114 pure `INCLUDE_ASM` overlay functions of 300-572 B, mostly swarm give-ups from before the D7 ruling (2026-10-26). Each one was
triaged against its recorded blocker in `docs/hard*.md` (every function has a row there). A retry needs a pointer/struct-shape blocker that D7 or a
real type now allows, or no figure at all; none of the other blockers is one, so most are skipped. The functions that were tried again are in
"Retried now" with their figures; the rest are grouped by the reason they were not.

## Retried now

| Function | Unit | Figure | Why it stays ASM |
|---|---|---|---|
| `func_80121ED4` | st1a/boss_and_shots | 34 lines, 292 vs 300 B, score 2049 (plain fields, and the typed `StgFx88` sub-record: identical output) | The target keeps `s1 = arg0 + 0x88` held (hoisted into the first clamp's branch delay slot) and `s2 = s1 + 4` for the matrix, with `fAE` as `0x26(s1)`. cc1 2.7 folds a local `&arg0->f88` back into `arg0`-relative offsets, so only a held base with no field use of its own (a D7 device) reproduces it. The target also does `f6E -= 0x200` as lhu/addiu/sh without sll/sra. |
| `func_8010B77C` | st1d/gunner_and_patrol | 15 lines, 332 vs 340 B | `s2 = arg0 + 0x308` is held across the call and used for one field (D7 early-address device); unaligned `lwl/lwr` loads on top. |
| `func_80114E60` | st19/group_actors | 27 lines, 344 vs 356 B | The early address `(u8 *)arg0 + 0x4E0` is only passed as the argument of five `func_80114FC4` calls: that is not field access, so it is the device. |
| `func_80107060` | st00/interactive_objects | 21 lines, 344 vs 352 B | The `addiu a0,s0,0x308` is the filler of a jump-table delay slot. |
| `func_80113788` | st1d/interactive_object | 20 lines, 344 vs 352 B | Same delay-slot shape as `func_80107060`. |
| `func_80101604` | st1a/main_gate_scenes | 3 lines | The raw `f12E` read is only there to stop the scheduler moving the read: a device. |
| `func_80115270` | st0b/effects_and_shots | 2 lines, score 16 | The spill slot needs an unused pad local (D5). |
| `func_801289F4` | st1a/effects | 13 lines, score 540 | A local `StgFxBeam` view whose address is used for the call only. |
| `func_8010AC9C` (family: st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558`, 316 B each) | st0a/woods_boss | 2 lines, score 60 in plain form (the `sub` word store lands before the `lui %hi(D_80098844)` instead of after it). Farm permuter (8 cores, 81k iterations, score 0): only with `height = D_80098844[0];` placed before the `f364` statement, `((u32 *)height)[arg0->f02]` for the table, then `height` reused for the `<< 4` value and a chained `fB2 = (fB0 = (f6E = height))` | The score-0 form parks the table-pointer load in `height` and reuses that local for an unrelated value: a load hoisted into a local only to move the scheduler (D7/D10), not MATCHING. Swapping the `f364` and `sub` statements: 9 lines. Left as ASM; the family copies stay ASM. |
| `func_801022DC` | st1a/main_gate_scenes | 6-7 lines (flat `D_8012F710[arg1 * 7 + (rand() & 7)]`), the `[][7]` form is out of bounds | sweep89/sweep90 rejected both forms already. |

## Skipped: the recorded blocker is a scheduling device or a frame the C cannot reach

Unchanged from the rows in `docs/hard*.md`; none of them is a pointer-shape blocker D7 now allows.

- **Parked constant** (`~2` mask or a literal kept in a local, D4): `func_801082F0` (st08), `func_8010160C` (st1a), `func_8010441C` (st1a),
  `func_8010FCD4` (st19), `func_80100A7C`-style rows of the 300-460 B families; `func_80110E1C`, `Stg_intro_step` (the 0 halfword local, D4).
- **Unused frame-pad local** (D5): `func_80122268` (st1a, frame 0x18 vs 0x40), `func_8011137C` (st03, frame 0x48 vs 0x28),
  `func_80115068` (st0b, frame 0x48 vs 0x40), `func_80104AB8` (st02, frame 0x60 vs 0x58), `func_80115270`.
- **Statement order or an early read nothing in the logic explains** (D10): `func_801033E4`, `func_80104740`, `func_8010469C`, `func_8010CB98`,
  `func_80103CB8`, `func_80102B54`, `func_80106C5C`, `func_80109DF4`, `func_80100F88`, `func_80101A70`, `func_8011BA74`, `func_80125628`, `func_8012A118`.
- **Fake or overlapping view used only for its address / a second path through the same record**: `func_80100524` (st02), `func_80102ADC` (st02),
  `func_8010348C` (st02, 33 lines, the original updates `D_8010A610 += d * 4` through an address register), `func_80107724` (st19, 28 lines), `func_8010E8A0` (st0e,
  17 lines, dead write `i = 0` before the entry test), `func_80117D80`, `func_80129EC4`, `func_8010601C`, `func_8011917C`, `func_80114060`.
- **Rewritten again and again, large register or schedule differences** (30+ lines, or a permuter best of 250+): `func_80118090`, `func_80102864`,
  `func_8010A380`, `func_8011C890`, `func_8011C080`, `func_80120F50`, `func_80105F88`/`func_80108F00`/`func_8010925C`, `func_8010F248`,
  `func_8010F6C4`/`func_8011A59C`/`func_8012A16C`, `func_8010720C`.
- **Twins of an already logged function, with the same asm** (one row covers all copies): `func_80100CA0` (twin of st1a `func_80116874`),
  `func_801136C4` (twin of `func_80113234`), `func_80118704` (twin of st00 `func_80112568`), `func_80111004` (twin of `func_80107FB4`),
  `func_8011C694` (twin of `func_80109BF8`), `func_801218A4`, `func_80122A24`.
- **Families, one figure for all copies** (`docs/hard/hard-m7-families*.md`): 300 B x3 (`func_8010D5C0`, `func_8010B714`, `func_8010D7E8`), 304 B x2
  (`func_80108C18`, `func_801110E8`), 308 B x3 (`func_80121770`, `func_8011CEB4`, `func_8010A418`), 312 B x2 (`func_8010D9A8`, `func_8010E6E0`),
  340 B x5 (`func_8010C4A4`, `func_80103CDC`, `func_8010DEF4`, `func_8010A5F8`, `func_80109C28`), 372 B x2 (`func_80111E90`, `func_801042D0`),
  396 B x3 (`func_80121314`, `func_8011CA58`, `func_80109FBC`), 424 B x8 (`func_80123878` and its copies), 436 B x2 (`func_80122DEC`, `func_80122FA0`),
  456 B x4 (`func_8010B548` and its copies), 508 B x3.
- **Near misses whose permuter run already found no hit**: `func_8010A54C` / `func_8011CFE8` (5 lines), `func_80105F1C` (4 lines).
- **Other**: the rest of the list (`func_801081AC`, `func_80117B14`, `func_8010A884`, `func_80129BD8`, `func_80113234`, `func_8012B788`,
  `func_8010D908`, `func_80109BF8`, `func_80107FB4`, `func_8010DC00`) each has its own row in `docs/hard*.md` naming a device or a score in the hundreds to
  thousands; none was retried.
