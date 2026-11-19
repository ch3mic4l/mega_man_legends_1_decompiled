# m7-matchsweep3: per-kind record casts outside st14/st0b (lane6)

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

Measured split: `STG_REC_HEAD` = `STG_REC_HEAD_000` (0x000..0x0C3) + `STG_REC_0C4_GENERIC` (fC4, padC8, fCA, padCB) +
`STG_REC_0CC` (0x0CC..0x17F) + `STG_REC_180_GENERIC` (f180..f1DF, `pad1E0` cut to 0x40) + `STG_REC_220` (`pad220[0xA8]`, f2C8 ..
sub). `StgRec` itself is unchanged.

| Row | Bytes | BASE | Kind type (in the unit) | Form | Linked `tools/diff.py` |
|---|---:|---|---|---|---|
| st0a `func_8010B0A8` | 716 | FUNCTIONAL, `--nonmatching` 8 lines, 720/716 B | `HEAD_000`, `SVECTOR probe` (0xC4), `0CC`, `180_GENERIC`, `220` (size 0x350) | `((Kind *)r)->probe = r->f180[2];` for the refused `*(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x190)`; the 0x46 store as `sub[0x66]` (the original's `sb 0x66(s3)` through the +0x308 base, the form of the MATCHING countdown siblings) | MATCH |
| st0c `func_80108028` | 716 | FUNCTIONAL | same | same | MATCH |
| st10 `func_80107D4C` | 716 | FUNCTIONAL | same | same | MATCH |
| st11 `func_80106964` | 716 | FUNCTIONAL | same | same | MATCH |
| st0d `func_80102B14` | 236 | FUNCTIONAL, `--nonmatching` MATCH (one-field `StgEnt18` view, refused 11-10) | `HEAD_000`, `0C4_GENERIC`, `0CC`, `SVECTOR e[20]` (0x180..0x21F; size 0x220) | `((Kind *)rec)->e[i].pad = 0x4210;` | MATCH |

Together 3,100 B (5 functions) would go FUNCTIONAL -> MATCHING once the split can land. Still to do then: the kind names (the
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
| st19 `func_80106238` | a different blocker: codegen, 13 differing lines (score 455) at `--nonmatching` on BASE, the `andi 0xff` placement of the chosen byte (hard-m7-retry34b / cgen1f). Its +0xC4 copy and the `St19DirectionWork` cast from +0x2E8 are kind sites too, but a kind type cannot close the codegen miss |
