# hard.md continued: m7-families6

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families6 (lane 3): the new stage 14 / 26 stops, then the families not tried

Base `6fb8606d` (lane3 `0f0637d5`, families5, with master `5ad3aa5b` merged; `make check` byte-identical).

### 1. The stops after families5: all MATCHING

The forged-card sweep (`ssweep.sh N 60000 600`, stages 14 and 26, a card saved at pass 8000, then Continue) after each conversion:

| stop | bytes | form |
|---|---|---|
| `st0e:Stg_watch_init` | 248 | MATCHING: the stage-watch record init, `st09:Stg_watch_init`'s body with st0e's tables (`D_80110544`, `D_80110CD8/9`, the watch `func_8010918C`) |
| `st1a:MainGate_spawn_companion_kind_36` | 144 | MATCHING: a companion object of kind 0x36 linked to the record through the word +0x44; the two arms of the x offset (0x300, or 0x200 when the byte +3 is 4) must keep the target's order (`!= 4` first); caching `arg0->f38.x` shrinks it to 128 B (formlint NEEDED, commented) |
| `st0e:func_80108D30` | 208 | MATCHING: an object's set-up (colours, shadow box); 13 differing lines by hand, the permuter (farm, 12 + 15 min) found the one move that matters: the stores to +0x44, +0x46, +0x48 in offset order; the constants `f88` before `f8C` |
| `st1a:MainGate_set_companion_scale_and_yaw` | 140 | MATCHING: identity matrix words, scale vector, `ScaleMatrix`, `RotMatrixY((s8 +0xD != 0) << 11)`; the signed byte +0xE has to be read into a local first (`lb` before the stores) and the vector's x stored last |
| `st1a:MainGate_shade_tile_companion` | 680 | MATCHING first try: `st1a:func_80125840`'s projection test (three points through the GTE) with its own edge point (0x200 / 0x300, half a turn); two reread sites and one cast commented (formlint) |
| `st1a:Stg_watch_init` | 248 | MATCHING: the same init as st0e's `func_80109094` with st1a's tables |
| `st1a:func_80126EA8` | 556 | MATCHING: a four-state step (wait for the flag 8, count a byte down, switch two colours by the player's z, count up); the case-2 test is one conditional expression (two copies of the colour block cost 16 B), case 1 tests `(s8)f0E == 0` (a `sll`, not an `andi`) |

Stage 14 reaches **60,000 frames** after the first two commits; stage 26 reaches it after the last. (`tools/pc/ssweep.sh` is on the decomp branch (f5e4c39c), not yet on master: I ran a copy from the scratchpad with its `cd` changed.)

`st0e:Stg_start_hit_knockback` drops its unused `s32 arg1` (and `func_801060DC` its argument): byte-identical. The `st09` and `st13` copies still carry the parameter on this tree.

### 2. The `st03:Stg_wander_pick` family (18 copies) (st03 MATCHING since m7-stagerule1 F18: the st12 C)

`tools/families.py` lists all 18 members (st03, st04 .. st1c) as MATCHING (class `done`) on this tree, st12's `func_80102E44` included; no ASM copy is left to convert.

### 3. The 804 B family (st0a `func_8010A02C`, st0c, st10, st11)

One attempt (45 min): the draft follows m2c with the `s = (u8 *)arg0 + 0x2E8` view of its sibling `func_8010A6C0` (`f180[1]` for the spawn point, `D_800B5276` / `D_800B5278` as scalar `s16`, `pl->fC4 = obj->pos`, the 0x330..0x33B bytes by `(u8 *)arg0 + off`). **Same size (804 B), 30 differing lines**, score 2080; the structure matches and what differs is scheduling:
the target loads `fAD` before `fAC` (inlining `arg0->fAC` instead of a local `anim` gives 800 B, worse), the three halfword loads of the spawn point and their stores come in a different order, and the loads of the second `func_8002FFC4` call (`pl->fC4.x`, `f56`, `f32C`) are scheduled earlier. The farm permuter was submitted (12 cores, 20 min) but the farm was full (24 queued 1-core jobs, 5 running) and the job was cancelled after 50 min in the queue without running; the local machine was loaded by other lanes' permuters, so no search was run. The draft stays out of the tree (a non-matching body changes the payload bytes); it is a candidate for a lane with a free farm. Source of the draft: this section.

### 4. The 1328 B and 716 B families

Not attempted again (the box went to the stops and to the 804 B draft); figures as in `docs/hard/hard-m7-families5.md` section 5.
