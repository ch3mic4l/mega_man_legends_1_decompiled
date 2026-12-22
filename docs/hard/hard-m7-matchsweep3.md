# m7-matchsweep3: per-kind record casts outside st14/st0b (lane6)

**Resolved by m7-matchsweep4 (2026-11-19):** the five rows are MATCHING on the split that keeps `pad1E0[0xE8]` whole, the four
shooters through the region struct `StgShooter308` (`docs/record-kinds.md`, "The shooter kind and the probe kinds"). The rest of
this page is the matchsweep3 record.

Range base cb7ef9458 (on m7-matchsweep2, unmerged). Ruling: user 2026-11-18 19:45, per-kind record casts (`docs/record-kinds.md`
form 2) allowed in MATCHING C; lane4's m7-rulings2 owns st14, st0b and every `StgLeashRec` user.

**Nothing in game C is committed.** Every remaining row needs a kind type whose own fields lie inside `STG_REC_HEAD`
(0x000..0x34F): at +0xC4, +0x180 or +0x2E8. Built from the region macros, as `docs/record-kinds.md` requires (no pad-prefixed
view), that means splitting `STG_REC_HEAD` in `include/ovl/stgrec.h`. lane4's open branch already reshapes the same macro
(it becomes `STG_REC_HEAD_PREFIX` + `f0F` + `STG_REC_HEAD_TAIL`). The split was measured and then reverted: a test merge
(`git merge-tree`) of the measured tree with `lane4` conflicts in `include/ovl/stgrec.h`, while HEAD merges with lane4 cleanly.
Under the branchclash skip rule a game-code conflict means revert. A split that avoids lane4's lines cannot keep `STG_REC_HEAD`
whole, since lane4's redefinition `STG_REC_HEAD = PREFIX f0F TAIL` would drop the new parts. So the split belongs on top of lane4's
layout. The measured diff is kept outside the repo, at `.team/m7-matchsweep3-r1-measure.patch` in the lane6 worktree (gitignored).

## Measured (uncommitted; `make check` green on the measured tree, all 251 files byte-identical)

Measured split (r1, retained patch): `STG_REC_HEAD` = `STG_REC_HEAD_000` (0x000..0x0C3) + `STG_REC_0C4_GENERIC` (fC4, padC8,
fCA, padCB) + `STG_REC_0CC` (0x0CC..0x17F) + `STG_REC_180_GENERIC` (f180..f1DF, `pad1E0` cut to 0x40) + `STG_REC_220`
(`pad220[0xA8]`, f2C8 .. sub). **Correction (fix r1, review P2-1):** that split is not layout-neutral for C: it shrinks the generic
array `pad1E0` from 0xE8 to 0x40 bytes, while `src/ovl/st18/takeoff.c:784` writes `*(s16 *)&rec->pad1E0[0x46]`, out of bounds of
the shortened array (the PS1 build stays byte-identical only because the next member occupies the same bytes). Do not reapply the
retained patch as it is. The split to use keeps the generic array whole: `STG_REC_180_GENERIC` = f180..f1DF + `pad1E0[0xE8]`
(0x180..0x2C7), and the declarations from +0x2C8 on are shared as their own region `STG_REC_2C8` (f2C8 .. sub). A kind that lays
out 0x180.. otherwise gives its own fields their full extent there (st0d: `SVECTOR e[41]` = 0x180..0x2C7, then `STG_REC_2C8`; size
0x350). Measured in fix r1 on that split (scratch, reverted): st0d `func_80102B14` MATCH, st18 `func_801012D8` (the 784 writer)
MATCH; the shooter rows below with the compliant countdown store.

| Row | Bytes | BASE | Kind type (in the unit) | Form | Linked `tools/diff.py` |
|---|---:|---|---|---|---|
| st0a `func_8010B0A8` | 716 | FUNCTIONAL, `--nonmatching` 8 lines, 720/716 B | `HEAD_000`, `SVECTOR probe` (0xC4), `0CC`, `180_GENERIC`, `220` (size 0x350) | `((Kind *)r)->probe = r->f180[2];` for the refused `*(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x190)`; the 0x46 store as `sub[0x66]` (the original's `sb 0x66(s3)` through the +0x308 base, the form of the MATCHING countdown siblings) | MATCH (r1, with `sub[0x66]`); see the countdown store below |
| st0c `func_80108028` | 716 | FUNCTIONAL | same | same | MATCH |
| st10 `func_80107D4C` | 716 | FUNCTIONAL | same | same | MATCH |
| st11 `func_80106964` | 716 | FUNCTIONAL | same | same | MATCH |
| st0d `func_80102B14` | 236 | FUNCTIONAL, `--nonmatching` MATCH (one-field `StgEnt18` view, refused 11-10) | `HEAD_000`, `0C4_GENERIC`, `0CC`, `SVECTOR e[20]` (0x180..0x21F; size 0x220) | `((Kind *)rec)->e[i].pad = 0x4210;` | MATCH |

**The countdown store is a separate blocker (fix r1, review P2-2).** The four shooter MATCH figures (r1) used `sub[0x66] = 0x46`
with a `/* PS1-layout */` tag in place of BASE's typed `r->f36E = 0x46`: new byte-offset arithmetic, which the brief excluded, so
those four rows are **not** promotable on that form. The form to use is the typed countdown field `f36E` (`StgRec` 0x36E, "a
countdown byte in st0a/st0c/st10/st11"). Measured in fix r1 (corrected split above, the kind view for +0xC4, `r->f36E = 0x46`,
linked `tools/diff.py`): st0a `func_8010B0A8`, st0c `func_80108028`, st10 `func_80107D4C`, st11 `func_80106964` each **8 differing
lines, 720 vs 716 B (score 195)**, the same figure as BASE's `--nonmatching`: the original stores the byte as `sb 0x66(s3)` through the
+0x308 base it already holds, and `r->f36E` forms the address from `r` (one more instruction; st10's payload then overflows its
`ST10B.BIN` chunk by 4 B). So the countdown store, not the +0xC4 cast, is BASE's whole gap. One further form measured (st0a only,
scratch): a typed view of the +0x308 base, `T *sub = (T *)&r->f308;` with `T` = `{ u8 pad0[0x5E]; s16 f5E; u8 pad60[5]; s8 burst;
u8 countdown; }` (fields at 0x366, 0x36D, 0x36E), and `sub->countdown = 0x46; sub->burst--;`: **MATCH**. That view starts with a
pad, and `docs/record-kinds.md` asks for views built from the region macros, so it is a question for the orchestrator, not a
promotion: either a region struct for 0x308..0x36F in `StgRec` (fields f308.. as members, so the kind can hold a typed pointer to
it), or a ruling on this view. Each of the four rows needs a compliant store and a fresh linked comparison before it is promotable.

Together 3,100 B (5 functions) would go FUNCTIONAL -> MATCHING once the split can land (st0d's 236 B on the split alone; the four
716 B rows only with a compliant countdown store as well). Still to do then: the kind names (the
716 B family is one shooter kind in four overlays, so its type goes in `stgrec.h` next to `StgLeashRec`; st0d's in its unit), a
check that every handler of each kind uses those bytes that way (the shooter's MATCHING siblings copy f180[0..2] into +0xC4 the
same way, and none reads fC4/fCA as a word or byte), the naming pass, and the functests unregistered per the tier rules.
Found work for the same split: each of the four overlays has three MATCHING shooter handlers that still use the same
`*(StgPos *)((u8 *)actor + 0xC4)` cast (st0a lines 1290, 1303, 1530; the same in st0c, st10, st11). The kind type would type
them too (12 sites).

## Excluded rows

| Row | Reason |
|---|---|
| st05 `func_80116668`, st08 `func_80107C70` | `StgLeashRec` users (the leash spawn set-up, 256 B), and lane4 changes both (`git diff master...lane4`) |
| st0a `func_8010B374`, st0c `func_801082F4`, st10 `func_80108018`, st11 `func_80106C30` | not FUNCTIONAL on BASE: MATCHING (the +0x308 countdown handlers, `PS1-layout` byte casts through `sub`) |
| st09 `func_8010E480` | not FUNCTIONAL on BASE: MATCHING (the `Stg09Eff` view from +0x348) |
| st19 `func_80106238` | a different blocker: codegen (hard-m7-retry34b / cgen1f). **Measured with the per-kind view (fix r1, review P2-3):** a kind type `St19DirKindRec` = `STG_REC_HEAD_000`, `StgPos probe` (0xC4), `STG_REC_0CC`, `STG_REC_180_GENERIC` (whole), `StgSaved06 f2C8`, `pad2E0[0x8]`, `St19DirectionWork dir` (0x2E8; size 0x36C), with `work = &((St19DirKindRec *)rec)->dir` and `((St19DirKindRec *)rec)->probe = rec->pos` replacing both `PS1-layout` casts: `tools/diff.py --unit st19/near_actors_and_gun_foes --nonmatching` **13 differing lines (score 455)**, output identical to the old views' run. The remaining difference is the chosen byte's zero-extension: the original `andi a0,v1,0xff` where ours has `move a0,v1`, and ours `andi v1,a0,0xff` where the original has `move v1,a0` (the `andi 0xff` placement). The kind view changes no instruction, so the row stays FUNCTIONAL on that codegen miss |
