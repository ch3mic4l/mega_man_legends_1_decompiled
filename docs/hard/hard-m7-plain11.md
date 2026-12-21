# m7-plain11 (decomp lane, r1): hard log

Range base: `f086fe2c2`. Part 2 retried the FUNCTIONAL functions of st00/st02/st03/st04/st05 that sit in files no other lane changes (lanes farmhits, lane3, lane4,
lane6, swfix checked with `git diff --name-only master...<branch>`). That pool held ten functions. One became MATCHING (`st00:func_8010038C`, 11-02 field-read
order ruling). The rest are logged here. Scores are `tools/diff.py` figures (lower is closer); permuter scores use the permuter's own scale.

| Function | Size | Before -> after | Outcome | Why |
|---|---|---|---|---|
| st00 `func_80108220` (`interactive_objects.c`) | 692 B | 41 lines (684 / 692 B, score 865) -> 33 lines (692 / 692 B, score 625) | stays FUNCTIONAL, closer draft committed (functest PASS); superseded at the master merge by the MATCHING F687 form (m7-stagerule1) | see below |
| st00 `func_80119580` (`sprite_palette_anim.c`) | 460 B | frame only | stays FUNCTIONAL | needs its `s32 pad[2]` for the 0x20 frame (question in the report: `func_80118EF4` builds the same gap without a pad); devsweep2 also notes that extentlint wants `(u32)g << 5` and the unsigned shifts change the code |
| st00 `func_8011917C` (`sprite_palette_anim.c`) | 540 B | 27 lines (528 / 540 B, score 1240) | stays FUNCTIONAL, not retried | eight earlier logs (smallasm2, stageasm19/47/48/50, sweep96, sweep100, stagesingle1) already cover the outer-loop counter spellings and a farm permuter run (best 740) |
| st00 `func_80107060` (`interactive_objects.c`) | family of 6 | - | stays | matches only with the D7 early pointer (stagefam1, stageasm19/31/47/49/52/53/55, sw29); the st09 copy is in lane3's file |
| st03 `func_8010D3E4`, `func_8010D400` | - | - | stays | shared delay-slot entry boundary (ptrorder, nearmiss1, swfix13, farmhits7) |
| st03 `func_8010AA28` | 356 B | 32 lines | stays | matches only with a single-use `StgSub *` pointer held across a call (D7; stagesingle1 row 40) |
| st03 `func_8010AB8C` | 368 B | 18 lines (364 / 368 B, score 839) | stays | a single-use `StgSub *` pointer gives 5 lines, still D7 (stagesingle1 row 38, devsweep2) |
| st03 `func_8010AFC0` | 780 B | 56 lines (score 368) | stays | 16 B frame gap with no sibling to cover it (11-02 ruling: no union of siblings, no own pad) |

### func_80108220 (`src/ovl/st00/interactive_objects.c`, 692 B)
Reading the player position through the `playerpos.h` globals (`D_800B51C4[0]`, `D_800B51C8[0]`) in the second distance test, rather than through `pl->pos`,
gives the target's lui-addressed loads there and brings the function to its true size: 41 -> 33 differing lines (692 / 692 B, score 865 -> 625). The first box test
keeps `pl->pos.x` / `pl->pos.z` (the target's t0 base). Two differences are left:
- the `bnez` after `(rec->fA4 & 3)` has a nop in its delay slot, where the target fills it with `li a0,0xc8`;
- in the last box test, the target loads `rec->pos.x` before the two stores and `D_8011C0C0` after the `fix.y` store (registers v1/v0); ours loads `D_8011C0C0` right
  after the call (a0/v1).

Seven spellings of the tail all scored 625-650: dx before the `pos.y` store, a chained `rec->pos.y = height = call`, no `u32` cast, `dx = pos.x; dx -= C0C0`, the dx
read split across the store, `fix.y = pos.y << 16`, and a nested assignment. families11 already reached 13 lines with a different draft, and its permuter's only
score-0 change was the early `&D_8011C0C0` pointer (a device). The farm permuter on this draft (30 min, white-box, 31,399 iterations) reached score 0 only through the same early `&D_8011C0C0` pointer; this draft plus that device is the target. The draft is committed as the closer FUNCTIONAL form (`st00_func_80108220` functest PASS, 760 checks). The st09 copy `func_801106F0` is in lane3's
file, so the family cannot move here.
