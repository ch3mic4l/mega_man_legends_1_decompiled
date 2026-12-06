# m7-opusform7 r1 hard log (lane4, 2026-12-05)

BASE `519be6b475` (Step 0 master merge). Rows: F156 st06 `St06_step_intro` (728 B) and F153 st05 `St05_test_gate_crossed`
(372 B). Every figure is `tools/diff.py FUNC --nonmatching` (differing lines, score), run in MJS (home-only) on scratch
commits of a throwaway branch (`opusform7-wip`, never merged); cc1 `-da` dumps come from the same jobs (the unit's own
cpp/cc1 stages with `-DNON_MATCHING`). Jobs: `261205-124356-8eadc0`, `261205-125147-db140b`, `261205-131136-aa9320`,
`261205-132029-56241f`, `261205-134030-6fbf3b`, `261205-134715-082673`; permuter `261205-132909-6adc8d` (preparation) and
`261205-133719-1a1609` (25 min search). Result: neither row matches; both bodies stay FUNCTIONAL, unchanged.

**F156 effort (fix round m7-opusform7fix1; times US Pacific, 2026-12-05, from the scratch commits on `opusform7-wip` and
MJS submit/end times).** The floor is >= 5 forms (met: 7 forms, see the F156 table) and >= 25 min of form work (**not met**).
F156-only work: 12:34:41 (claim row `ac76400bb4`) to 12:49:14 (form V1 `f03c20dd8f` 12:38:04; forms D/E/F/G
`77ecda3111`..`2f5212b725` 12:49:09-12:49:13; the first F153 form `b6a25bcd0a` is 12:49:58) = 14.5 min. That includes
building the shared job script (`d48e041de8` 12:41:31; job `261205-124356-8eadc0` 12:43:56-12:48:08 failed after it had
measured and dumped F156's base and V1). After that, F156 work was mixed with F153 work. Reading the dumps from job
`261205-125147-db140b` (ended 12:54:30) and writing alias proof form H (`a1aa276d31` 12:57:27) took about 3 min; F153's S5-S10
were committed in the same minutes (12:57:06-12:57:15). The timestamps cannot split the H dump analysis after job
`261205-131136-aa9320` (ended 13:17:07) or the write-up (`a290b74cc9` 14:10:34) between the two rows. F156 total the
timestamps can show: about 17.5 min (14.5 + 3), under 25. No new form work was done in the fix round.

## F156 `St06_step_intro`: 47 -> 18 (not applied)

| Form | Lines (score) |
|---|---|
| BASE body (`player->` everywhere) | 47 (950) |
| case 1 `kind`/`f09`, case 3 `f00`, case 6 all three as `((PL_WORK *)D_800B51B0)->` | 21 (895) |
| the same, `f09 += 1` | 21 (895) |
| swpromo1's form rebuilt: case 1 and case 3 direct, case 6 `f09` direct, `f76`/`f00` through `player` | **18 (590)** |
| case 1 and case 3 direct, case 6 `f09` through `player`, `f76`/`f00` direct | 18 (595) |
| no `player` local at all (direct everywhere, `func_80042238(D_800B51B0)`) | 65 (2342) |
| scratch proof only, refused (FM8-R R1): `extern PL_WORK X __asm__("D_800B51B0")`, the direct accesses as `X.field` | 25 (935) |

**Cause (from the dumps).** The target's case 6 keeps `&f09` (`D_800B51B0 + 9`) in `$s0` and reaches `f00` / `f76` as
-9 / +0x6D from it. That address in a register is what cc1 makes from a *declared record object*: for a `COMPONENT_REF` of a
`VAR_DECL` the field address is the constant `(const (plus sym 9))`, and `memory_address` forces a constant address into a
pseudo before CSE (`x.i.rtl`); cse1 then re-expresses the later `sym` and `sym + 0x76` addresses through it (related-value
CSE: `(mem (plus (reg 136) -9))`, `(mem (plus (reg 136) 109))` in `x.i.cse` of the proof form). With the project's only
spelling, a cast of `extern u8 D_800B51B0[]` (`include/plwork.h`), the base is an `INDIRECT_REF`: the symbol is forced
into its own pseudo and the field is `(plus (reg) 9)`, never a constant, so cse1 builds no `&f09` register (`x.i.rtl`:
three `(set (reg) (symbol_ref "D_800B51B0"))` and `(mem (plus (reg 137) 9))`). In the proof form cse2
(`-frerun-cse-after-loop`) then folds the related addresses back into constants (`x.i.cse2`: `(mem (const (plus sym 118)))`,
`(mem (symbol_ref sym))`), so even that form reaches 25, not 0; what keeps the original's register past cse2 is not found.
Lever: a `PL_WORK`-typed declaration of the player record (retyping `D_800B51B0`, repo-wide struct work, or a ruling on a
second declaration); an asm-label alias is refused (FM8-R R1). Neither is in this task's scope; no permuter run (swpromo1's
25-minute run on the 18-line form found nothing, `docs/hard/hard-m7-swpromo1.md`, and the gap is the declaration, not a
search space).

## F153 `St05_test_gate_crossed`: 49 -> 24 scratch (not applied; best plain-C form 57)

| Form (cumulative where marked) | Lines (score) |
|---|---|
| BASE body | 49 (1485) |
| S1: `a`, `b` both `s16` | 59 (1530) |
| S2: S1 + `if (e[1].x == 0) return 2; return 3;` | 57 (1415) |
| S3: S2 + `i = 0`, `pl`, `e`, `pos` assigned in that order before the loop | 57 (**840**) |
| S1 + `return e[1].x == 0 ? 2 : 3;` | 59 (1730) |
| S3 + `u32 n` / `u16 n` / `s16 n` | 57 / 57 / 57 |
| S3 + a `w = n * 64` temp after / before `mid` | 57 / 57 |
| S3 + the comparisons reversed (`mid > ...`) / `n << 6` / `n = (sub + 1) * 64` | 57 / 57 / 59 |
| S3 + `sub` read into a `u8` local first | 57 |
| S3 + `n`, `xs`, `mid` block-local, or declared first | 57 |
| S3 with the nested tail type (`Ent6 { s16 x; XTail t; }`, `XTail { s16 z; u8 sub; u8 flat; }`; `St05_spawn_kind_1F_rows` stays a MATCH) | 57 (840) |
| S3 + `u8 n` (S10) | **24 (330)** |
| S10 + `n = e->sub` and `(n + 1) * 64` in the comparisons | 29 (510) |
| S10 + `s32 a` with `(s16)a` at the test | 36 (695) |

S3 has the target's whole structure (the `xs` copy, the `e + 2` induction pointer, both arms, the tail); what is left is one
register: the target keeps `n = sub + 1` in `$a3` and forms `n << 6` in `$v1` in each arm, while cc1 gives the shift result
(one pseudo, set in both arms: `Register 110 used 6 times` in `x.i.lreg`) `n`'s own register, since `n` dies in that insn
(`REG_DEAD (reg/v:SI 78)`, global-alloc preference); every other register then shifts by one. A `u8 n` breaks the
preference (an `andi 0xFF` between) and gives the target's layout (24), but it changes behaviour when `sub == 255` and
adds two instructions, so it is no candidate. The nested `XTail` type changes nothing in this function (57 as S3), and the
measured readers do not prove it ([M33]): `Ent6` stays flat. swpromo1's 38-line nested form was not reproduced (as in
ovlpromo5); its notes name no other feature. Permuter (MJS, 25 minutes, 8 cores, on the S10 start): base score 325, best
275, no hit; the best form only adds a reuse of `a` for the `pos2.x` read (`a = (u16)pl->pos2.x; a = xs - a;`), a
register device, not a candidate.
