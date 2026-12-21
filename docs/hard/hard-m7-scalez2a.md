# m7-scalez2a: the +0x15C scale/colour stores, second half

Task m7-scalez2a r1 (lane1, branch `farmhits`, BASE 57e87717913969ac1bad19057caadc810687c6f9). It converts the `*(u32 *)` cast
stores at +0x15C (z in the low half, colour in the high half) to `STG_SET_SCALEZ_COLOUR(rec, z, colour)` (`include/ovl/stgrec.h`,
ruling 2026-11-07) in st02, st06, st07, st10, st19 and st1e. Then each function holding one is diffed: a function that matches goes
MATCHING (its functest stays); a function that misses gets one honest attempt, and if that also misses it stays FUNCTIONAL with
the macro.

## Result: 46 functions, 23 MATCHING, 23 FUNCTIONAL

| overlay | MATCHING | FUNCTIONAL (other casts) | FUNCTIONAL (diff misses) |
|---|---|---|---|
| st02 | `func_80101FD8`, `func_80103F08` | | `func_801028C8` (1 line), `func_80102D54` (3), `func_80103704` (2) |
| st06 | `func_8010EF94` | `func_8010F35C`, `func_80117160` | |
| st07 | `func_8010212C`, `func_801026F8`, `func_80102B28`, `func_80102C18`, `func_80102D84`, `func_80102EA8`, `func_80102FCC`, `func_80103460`, `func_8010384C`, `func_80103EDC` | | |
| st10 | `func_8010619C`, `func_801085DC` | `func_80101384` | `func_80104D84` (4), `func_801054B8` (2), `Stg_near_actor_init` (`text.c`, 7) |
| st19 | `Stg_near_actor_init` (`text.c`) | `func_801039B8`, `func_801141F4`, `func_801158C4`, `func_80114DAC` | `func_80113134` (1), `func_8010522C` (2), `func_8010556C` (8), `func_801074A4` (2), `func_80107724` (9) |
| st1e | `func_80101350`, `func_801013FC`, `func_801014A8`, `func_80101554`, `func_801016EC`, `func_80101798` (one asm family), `func_80101AF0` | | `func_80101600` (1), `func_80101844` (1), `func_80101CB8` (1), `func_8010227C` (4), `func_80102A88` (4) |

The line counts are the `tools/diff.py` differing lines after the macro and the one honest attempt.

## Notes per site

- **Honest fixes needed to match.** st02 `func_80101FD8` (a typed `f78` store), st10 `func_8010619C` (`(u8)obj->fAC`) and st10
  `func_801085DC` (`obj->sub.f4`). After promotion, formlint asked for four plain matches, all applied and both functions still
  MATCH: the `ypos` local in st06 `func_8010EF94` becomes `s32`, and in st10 `func_801085DC` the `pos_y` local becomes `s32` and
  two `(s16)` casts on `rand()` expressions are dropped.
- **Accepted forms left in promoted bodies.** StgPos/StgPos32 record copies `*(StgPos *)((u8 *)p + k)` (st07 `func_80102B28`, st10
  `func_801085DC`): this PS1-layout copy form appears 381 times in `src/ovl`. Typed sub-record pointer views (ruling 10-26):
  st07 `func_8010384C` (`StgSeq` at 0x4E0), st10 `func_8010619C` (the sub at 0x2E8; `(u8 *)sub + 0x18` only as an address
  argument) and st19 `Stg_near_actor_init` (`StgSub348`). st02 `func_80103F08` keeps its `PC_HOOK` block.
- **FUNCTIONAL because of other casts.** These bodies still hold `/* PS1-layout */` word stores over two halfwords, byte-offset
  sub-record pointers or descriptor reads. Those are not the +0x15C store, and they need typed fields first:
  - st06 `func_8010F35C` (+0x64, +0x330, +0x334, `f354`, the state/f0B halfword) and st06 `func_80117160` (+0x44/+0x48/+0x64,
    +0x444..+0x45C).
  - st10 `func_80101384` (+0x44/+0x48/+0x64/+0x350, the `StgTail348` view by offset).
  - st19 `func_801039B8` (+0x64/+0x74, +0x2C8 sub-record, descriptor bytes).
  - st19 `func_801141F4` and `func_801158C4` (the `StgTabRec` at 0x4E0 by offset, scene-word reads). Both got the honest typed
    form once and both missed.
  - st19 `func_80114DAC`: the typed form needs the sub-record pointer taken early, the D7 early-pointer device, so it was not used.
- **Sites not converted.** st19 `group_actors.c` `func_80114BDC` was left in its byte-pointer form in r1; r2 converted it:
  `STG_SET_SCALEZ_COLOUR((StgRec *)h, 0x200, 0)` then the `f15E` colour store, the other offsets as `StgMove` pos2/fix2/rot2 copies
  and `StgRec` fields (`f158`, `f78`, `fAC`, `fAD`), `((StgRec *)h)` casts as in `func_801141F4` (an `obj` local costs a saved
  register); MATCHING, lints clean.
  st10 `npcs_and_shooters.c` `func_80108AC8` stores a `u16`, which is not the word store the macro writes.
- **Skipped: files that other branches change** (lane4, st06): `near_actors.c`, `contribution_talkers.c`, `charge_and_path_actors.c`,
  `leashed_scene_actors.c`, `path_movers_and_talkers.c`, `talk_npc_13.c`, `text_80113EA0.c`.
- **Asm families.** No family crosses overlays. Within a unit, st07 `func_80102C18` and `func_80102FCC` share asm, and so do the
  six st1e functions (one family commit).
- **Commit slip.** The subject of `ee23e1daa` names `func_80101FD8, func_80103F08`, but the commit holds only st02 `text.c`
  (`func_80101FD8`). `func_80103F08` (`text_80103D8C.c`) is in the follow-up `b6b0180b9`, whose message says so. The task forbids
  amending.
