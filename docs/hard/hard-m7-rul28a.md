# m7-rul28a: the user rulings of 2026-11-10 (questions 21-28) applied

Task m7-rul28a r1 (lane6), on top of `41be68154` (m7-retry25f r2 parked on this branch), no master merge. Figures are
`tools/diff.py FUNC` (differing lines / score). Rulings used: 11-10 questions 21-28 (computed-word macro over three fields,
`StgRec` +0x36E as two byte fields, the logo state record), 11-10 pair/quad/computed-pair macros, 10-28 and 11-02 (no scalar
extern for `D_80098844`).

| Item | Function(s) | Result | Why |
|---|---|---|---|
| Q24 | `StgRec` +0x36E, 11 files | done, byte-identical | `pad36E` is now `u8 f36E` and `u8 f36F`. Byte sites use `f36E`; the computed halfword stores (heading, `+ 0x40` steps) go through `STG_SET_BYTE_PAIR_HALF`; halfword reads stay PS1-layout casts (11-10: word reads wait for the per-kind record types). `make check`: all 251 files byte-identical, so no MATCHING function lost. r2 (review P2): in st0a / st0c / st10 / st11 the countdown byte sits behind `sub = (u8 *)r + 0x308`, so `sub[0x66]` is `f36E`. The `0x46` store in the FUNCTIONAL shot functions (st0a `func_8010B0A8`, st0c `func_80108028`, st10 `func_80107D4C`, st11 `func_80106964`; PS1 `INCLUDE_ASM`) is now `r->f36E = 0x46;` (functest `st0a_func_8010B0A8` PASS, 1089 checks). The zero test and the decrement in the MATCHING countdown handlers (st0a `func_8010B374`, st0c `func_801082F4`, st10 `func_80108018`, st11 `func_80106C30`) stay `sub[0x66]` with a comment: the original addresses the byte through the +0x308 base (`lbu`/`sb v0,0x66(s1)`), and `rec->f36E` at both sites gives `0x36e(s0)`, 2 lines / 20 in each of the four (measured whole-file, reverted). Their header comments now name `f36E`. `make check` byte-identical. |
| Q21 | st0a `func_8010AC9C`, st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558` (316 B family) | FUNCTIONAL, question | See "F360 and `D_80098844`" below: 3 / 65 in st0a with the macro; st0c, st10 and st11 MATCH only with their units' scalar `extern u32 D_80098844;`, which 11-02 refuses. No source change kept. |
| Q26 | logo `func_80011DA8` | FUNCTIONAL, question | See "The logo state record" below: the record costs three MATCHING functions. No source change kept. |
| retry | st0a `func_8010B444` (260 B) | FUNCTIONAL, 6 / 30 | `STG_SET_BYTE_QUAD` over f08..f0B and f0C..f0F removes one line (was 7 / 35). The tail reads f180[2] through `a0` instead of `s0`: sched1 hoists the call's `a0 = rec` above the three `lh` loads, and local-alloc then rewrites the loads onto `a0`. Tried: plain shifts, `* 0x10000`, store orders (x z y: 50), reading `pos` (45). Two earlier farm permuter runs (families10, retry8b) found nothing; none spent here. No source change kept. |

## F360 and `D_80098844`

**Historical (r1).** The question below was settled by the user on 2026-11-10 (question 29, `docs/lane-rules.md`; the D1 amendment of question 30 for `game_80043F34.c`): `D_80098844` is a scalar `u32` in every unit. The r1 figures are kept as measured. The scalar conversion and the remaining F360 blocker (devicelint D16 on `STG_SET_HALF_PAIR(r->f320.vz, r->f320.pad, 0, 0)`, the SVECTOR `pad` question) are in `docs/hard/hard-m7-rul29a.md` (m7-rul29a).

The plain form with the existing macros plus a new three-field computed macro (`STG_SET_HALF_BYTE_BYTE_WORD(sub.flags, sub.f2,
sub.cnt, r->f80)`: one word store on PS1, three plain stores on PC) leaves 3 lines / 65 in st0a: the `sw a0,0x348(s0)` store
lands before `lui v1,%hi(D_80098844)` instead of after `sll v0,v0,2`. A position search over all 37 statement slots for that
store gives 65 at best (after `f368 = f328`).

What decides it is alias analysis (gcc 2.7 `true_dependence`): the original's table load may pass the `sub` store only when the
store is a struct-member MEM and the load a fixed scalar. Measured with the same body:

| Unit | `D_80098844` declaration | store spelling | result |
|---|---|---|---|
| st0a | `extern u32 D_80098844[];` (read `[0]`) | `*(u32 *)&sub.flags` | 3 / 65 |
| st0a | same | `((struct { u32 w; } *)&sub.flags)->w` | 3 / 65 |
| st0c, st10, st11 | `extern u32 D_80098844;` (each unit's existing one) | `*(u32 *)&sub.flags` | st10, st11: 3 / 65 |
| st0c, st10, st11 | same | `((struct { u32 w; } *)&sub.flags)->w` | **MATCH** (all three) |

So the family matches with the three-field macro when its PS1 branch is written as a struct-member store (the cast only in the
macro), and only where `D_80098844` is a scalar. The 10-28 / 11-02 rulings treat `D_80098844` as an array object (main declares
`u32 D_80098844[1]`, "one word each") and refuse the scalar extern (st09 `func_801088B0` was demoted for it). The object is
one word that holds the address of the per-kind table. Every overlay family that matches only with the scalar (F360 here, F730
st00 `func_80104A08` / st09 `func_801088B0`, st09 `Stg_ground_obj_init` 400 vs 408 B with the array) points the same way:
the original declares it a scalar. This was the r1 question for the user (historical: settled by question 29, see the note above).

## The logo state record (Q26)

`LogoState Logo_state` (8 bytes at 0x80059C50: `scene`, `scene_step`, `f2`, `f3`, `fade_level`, `fade_hold`, `f6`, `f7`) in
place of the four `u8` globals (41 uses in `src/logo/main_80011A64.c`, the symbols file, the functest), re-split: the layout is
unchanged, but `make check` fails on `SLUS_006.03`. Three MATCHING functions change:

| Function | Result with the record |
|---|---|
| `Logo_scene_wait` | 20 lines / 1180 |
| `Logo_scene_movie` | 20 lines / 1180 |
| `Logo_scene_launch` | 33 lines / 1575, 744 vs 736 B |

cc1 makes `&Logo_state + 1` a common subexpression held in a saved register (`lui s0; addiu s0` then `lbu 0(s0)`); the original
addresses each byte through its own `%hi/%lo` pair, which separate symbols give. So the original code has separate globals,
and the only record that keeps those three functions is one used by `func_80011DA8` alone (the overlapping-view device, already
refused). Reverted; `func_80011DA8` stays FUNCTIONAL (8 / 235) with its functest.
