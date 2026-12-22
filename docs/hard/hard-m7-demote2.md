# m7-demote2 r1: refused forms demoted, cast-store sweep

MATCHING code that used forms the user has refused. A demotion keeps the C as the PC body and needs no new functest
(user 2026-10-25); the byte identity of that C at commit `93676260e` is the equivalence proof.

## Demoted to FUNCTIONAL

| Unit | Function | Refused form | Honest form tried | Result |
|---|---|---|---|---|
| st06/near_actors | `func_8010A020` | one-use row pointer formed before `rand()` (D7, 11-07) | row index, table indexed at the use | 26 differing lines, 372 vs 364 B |
| st0c/subgate_scene_and_near_actors | `func_80103990` | same | same | same family, same miss (st0c grew 8 B: 0x13008 vs 0x13000, the chunk does not resize) |
| st1a/near_actor_modes | `func_8010A218` | same | same | 26 differing lines, 372 vs 364 B |
| st1b/near_actor_modes | `func_801031BC` | same | same | 26 differing lines, 372 vs 364 B |
| st00/scene_actors | `func_8010B4B0` (MATCHING again since m7-liftsub1: `docs/hard/hard-m7-liftsub1.md`) | early `+0x4E0` pointer held across calls (D7), same as st13 `func_80112638` | offsets at the use, no local | 48 differing lines, 524 vs 536 B. No typed form: `f4E0` is 0x14 B and the code reaches +0x3E |

No permuter run: none of these is a near miss, and each miss comes from the form itself (the asm holds the address in a saved register).

## Cast stores left in place (step 3)

Files of this task, MATCHING functions, not changed because the honest field does not exist without wider struct work:

| Site | Function | Why it stays |
|---|---|---|
| `src/ovl/st1a/near_actor_modes.c`, +0x36E store | `func_80108C24` | the bytes are `pad36E`, and st04 `text.c` uses `pad36E[0..1]` by name, so naming the field reaches another lane's file |
| `src/ovl/st00/scene_actors.c`, +0x51A store | `func_8010AE00` | inside `pad502`; no field yet |
| `src/ovl/st00/scene_actors.c`, +0x92 store | `func_8010FC88` | a halfword view of `s32 f90`; retyping `f90` is struct work across overlays |
| `src/ovl/st06/near_actors.c`, `sub + 0x34` increment | `func_80108BF8` | relative to `StgTail348`, whose field at +0x34 is `u32 f34` (a word in other handlers); this is a halfword use, so naming it needs a union or retype |

## r2: st1a `func_8010BF50` (review P2)

The last halfword store over `StgSub.f2` / `cnt` went through the `(s16 *)` local. Stays MATCHING.

| Form | Result |
|---|---|
| `STG_SET_BYTE_PAIR(((StgRec *)h)->sub.f2, ((StgRec *)h)->sub.cnt, 0, 0)` (the review's form) | 1 differing line: `sh zero,0x34a(s0)` against the asm's `sh zero,2(s1)` |
| local retyped `StgSub *`, no cast at its set-up; `STG_SET_BYTE_PAIR(sub->f2, sub->cnt, 0, 0)`; `sub[0]` read as `(s16)sub->flags` | MATCH |

The pointer stands on the 10-26 rule (two distinct field uses: `flags`, and the `f2`/`cnt` pair). `func_8010C1C8` and `func_8010C254` keep `s16 *`, so
the two calls cast: the 11-02 "typed pass" ruling does not cover a cast pass, and these passes are not counted as uses. Retyping them was left out on
purpose: `func_8010C254` reads the same halfword as one `lh`, which through `StgSub` would be a refused cast read.
