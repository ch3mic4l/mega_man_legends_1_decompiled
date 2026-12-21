# m7-retry28b r1: functriage2 batches B1-B6 (swfix)

The ranked rest of the functriage2 census (`.team/functriage2-report.md` in the swfix tree, not committed): batches B1-B6, 54
FUNCTIONAL functions whose newest hard row named a refused form that a later ruling might lift (D7 R1/R2 and the 11-02 two-use rule,
the 11-10 pair macros, the 11-03 pointer allowance, D1 measure-first). Each site was read against the rulings, not lifted by class.
**1 MATCHING** (st1b `func_80104FE4`: the `D_8010E6EC` handlers take the real member `&obj->f328` as `u16 *`, so its halfword
store is plain), **53 kept FUNCTIONAL** (below; each keeps its functest). Figures are `tools/diff.py --nonmatching` (or a scratch
compile of the file with the one body promoted) on the PS1 build. "MATCH as written" means the FUNCTIONAL body already builds the
asm, but only through a form the rulings refuse; "MATCH in place" means the scratch diff's only lines are placement artifacts (`j`
targets, `%hi` relocations).

Flag sweep (D1, measure first): each body compiled at -O2 plus one of `-fno-schedule-insns`, `-fno-schedule-insns2`,
`-fno-expensive-optimizations`, `-fno-gcse`, `-fno-strength-reduce`, `-fno-cse-follow-jumps`, `-fno-rerun-cse-after-loop`,
`-fno-caller-saves`, `-fno-force-mem`, `-fno-thread-jumps`, `-fno-defer-pop`, `-fno-cse-skip-blocks` (and for st06
`func_8011C890` also the 2.6.3, 2.7.2-cdk and 2.8.1 cc1s), on st1a `func_80117B0C`, st06 `Stg_actor_shadow_step` and `func_8011C890`, st19 `func_80106238`,
st08 `func_80105F1C`, st11 `func_80106E04` and st09 `Stg_actor_init`: none closes a diff, so no D1 amendment is proposed.

Farm permuter (one 8-core job, 1800 s cap): st08 `func_80105F1C` (7 lines with `StgSubHit *hit`, the only honest near-miss):
score 0 only through a `do { } while (0)` around the reload, which is refused (11-03).

## Misses (each keeps its FUNCTIONAL form and functest)

| unit | function | file | B | form tried | result | why it stays |
|---|---|---|---:|---|---|---|
| st17 | `func_80109D18` | orbit_actor.c | 324 | STG_SET_SCALEZ_COLOUR + the cursor written at its one use (`(St19Ent *)obj->f4E0`) | 17 lines, 312 vs 324 B | the asm forms obj+0x4E0 in the prologue and holds it across func_8002F9C4 and func_800322A8 (2 calls): D7 R2 covers exactly one call, and the St19Ent view is not the member's own type (u8[0x14]) |
| st17 | `func_80109CA4` | orbit_actor.c | 116 | read only | not built | the StgTabRec view of f4E0 is held across the table call and func_80032488 (2 calls) and passed to func_8010A3A8: not a real member's own type, more than one call (11-11 11:25 scope) |
| st19 | `func_80114CC0` | group_actors.c | 236 | read only; promoted, `make check` green | FAKEMATCH (m7-fakematch5), `FAKEMATCH(D7)`, functest kept | `blk = obj + 0x4E0` held across the table call and up to two more calls: same as st17 St17_group_0B_actor_update |
| st09/st0e/st13/st14/st1d | `Stg_actor_reaction_begin` x5 and st1d `Stg_actor_reaction_begin_alt` | | 180 | asm read: `addiu s2,s0,0x348` before the jal, `sb 0x3F(s2)` after it | FAKEMATCH (m7-fakematch1): st09, st0e, st14, st1d and st1d `_alt`, `FAKEMATCH(D7)`; st13 stays FUNCTIONAL | the +0x348 reaction pointer is the D7 device, a style-only class (user 2026-11-16); the tint bytes are plain byte stores. st13's body is another form (168 vs 180 B, not byte-identical once promoted), so it keeps its FUNCTIONAL form |
| st03/st05/st08/st0d/st19/st1a/st1b | 364 B countdown family (`func_8010885C`, `func_8010E0D8`, `func_8010386C`, `func_801060A4`, `func_80101B4C`, `func_8010A218`, `func_801031BC`) | | 364 | read only | FAKEMATCH (m7-fakematch1), all seven, `FAKEMATCH(countdown-row)` | the countdowns row pointer formed before rand(), a style-only class (user 2026-11-16); the StgChoiceTail / StgSubTail views are the typed tail views of the 11-09 rule |
| st05 | `func_8010BBFC`, `func_80117380` | hoppers_and_offset_actors.c, paprika_and_talkers.c | 272 | read only (the +0x15C, +0x36C, +0x44, +0x48 and +0xA casts each have a pair macro) | MATCH as written (FUNCTIONAL) | `*(StgPos *)((u8 *)obj + 0x374) = pos`: a whole StgPos copy into the record tail through a view over f374..f37A, the class the 11-10 ruling keeps FUNCTIONAL until the per-kind record types |
| st17 | `func_80108040`, `func_80109334` | scene_text_groups.c, orbit_actor.c | 748, 1000 | read only | MATCH as written (FUNCTIONAL) | a global's address held in a saved register for the f09 and f10 reads across calls: refused 2026-11-09 (st19 St19_step_actor_clip_07_script_cues) |
| st17 | `func_8010702C` | scene_text_groups.c | 692 | read only (padfields1: `t->f00 += 1` is 17 lines) | MATCH as written (FUNCTIONAL) | the bare `*(u16 *)t += 1` over StgInit.f00 is a cast store at a real field; the field form lets cc1 hoist the D_800C4C58 load. A SceneRec view for that one read would be a one-field view (10-26 rule) |
| st1a | `func_80117B0C` | actor_chaser.c | 76 | the FUNCTIONAL body; `((StgRec *)record)->f08++` with the void * parameter throughout | 2 lines; 1 line | the asm reads f08 through a0 after `move a0,s0` (the argument copy); every plain form reads it through s0. Only a fresh local copy or block would steer it (a register device). The table type (void *, void *) is fixed by its table |
| st02 | `func_80103704` | text.c | 132 | read only | MATCH with the cast three-argument call | the open retry25d question (an extra argument through a cast function type, not covered by the rulings); the plain two-argument call is 128 vs 132 B. Left for the user |
| st14 | `func_8010E0B0` | boss_and_lake_group.c | 252 | read only (2 lines as written) | 2 lines | besides the 2 lines, the StgTabRec view at +0x500 is held across three calls (D7, refused) and the +0x15C / +0x186 / +0x22E stores are raw casts with no real member for the 0x18-entry table |
| st00 / st09 | `func_80114170`, `func_80118DC0` | ruin_objects.c, tile_triggers_and_shootables.c | 512 | read only (as written the diff is jump-target and %hi artifacts only) | MATCH as written in place (FUNCTIONAL) | `flag_hw = (u8 *)&obj->f2C` formed at the top and read once (+2) after several calls: D7 R2 covers one call and a real member of its own type only; plus byte casts at +0xC over f0C |
| st09/st13/st14/st1d | `Stg_actor_variant_init` (x4) | | 408 | read only | MATCH as written (st13: 8 lines) | `block = actor + 0x348` held across func_800322A8 for one word store at +0x350 over the s16 pair f350/f352 (no real member of that type: D7 R2 does not reach it); byte views at +0x64..0x67 / +0x73 over the s16 fields f64/f66/f72 (minority-kind layout, waits for the per-kind record types) |
| st08 | `func_80105F1C` | near_actors.c | 420 | `StgSubHit *hit` (one field read plus one typed pass to func_80105B9C, the 11-02 two-use rule; no call before the pass) | 7 lines, 416 vs 420 B (a1/a2 swap: the asm forms +0x348 before &pos) | farm permuter k3og4x19 (8 cores, 27 s): score 0 only with a `do { } while (0)` around the func_8001A050 call (refused 11-03); the other outputs are the old form. Stays FUNCTIONAL |
| st0e / st09 | `func_80106380`, `func_8010645C`, `func_80116104`, `func_801161E0` | ruins_actors.c, leapers.c | 220-268 | read only | MATCH as written (FUNCTIONAL) | `sub = rec + 0xCC` held across a call for a halfword store at +0xD4, inside the s32 field fD4 (no member of that type; D7 R2 needs a real member), plus the u16 cast at +0x108 and the +0x100 bearing view |
| st13/st14/st1a | `func_8010103C`, `func_8010BCD8`, `func_8010DDAC` (st19 `func_80113048` was listed here by mistake: m7-fakematch5 below) | | 236-248 | read only (as written: one jump-target artifact line, so MATCH in place) | MATCH as written (FUNCTIONAL) | `s1 = r + 0x348` formed in a saved register and used once at +0x14 (the word at +0x35C) after two calls (func_8004B414, func_80048E6C): D7 R2 covers exactly one call (11-11 11:25 scope); the +0x35C word itself is a cast over StgRec halfwords |
| st13 | `func_80103B44`, `func_80103C20` | text.c | 220, 268 | read only | 21 lines; MATCH in place | the st13 twins of st0e Stg_start_hit_knockback / func_8010645C (the +0xCC pointer across a call, as above) |
| st13 / st0c / st10 | `func_80109BEC`, `func_80103990`, `func_80103010` | | 364 | read only | 14-15 lines; st13 `func_80109BEC` FAKEMATCH (m7-fakematch1, byte-identical once promoted); st0c / st10 stay FUNCTIONAL (not byte-identical) | more of the 364 B countdown family (row pointer before rand(), refused 2026-11-07) |
| st15 | `func_801003A0` | text.c | 256 | read only | 20 lines as written | the 11-03 ruling allows the two pointers and the mask local, but its f38 word must be read as a real typed field; the only matching f38 read is the union / cast word form (refused 11-03, retry16d). A u32 f38 waits for the per-kind record types |
| st06 | `Stg_actor_shadow_step` | near_actors.c | 644 | read only | 7 lines, 640 vs 644 B | the func_800341BC argument set-up is scheduled above the `shadow.y -= 0x28` load; the family twin st0a Stg_actor_shadow_step reached only 240 in a farm permuter run, by moving the store (a device; sweep100) |
| st06 | `func_8011C890` | flyers_and_routes.c | 456 | D1 measure first (11-03 allowance for the 456 B family): the file compiled at -O2 plus each of 12 single `-fno-*` flags, and with cc1 2.6.3-psx / 2.7.2-cdk / 2.8.1-psx | 8 differing insns at the unit's setting; no flag below 8 (schedule-insns 41, expensive-optimizations 46); other cc1s 35-70 | no gain, nothing adopted (v1/a0 register choice for the f0C byte) |
| st19 | `func_80106238` | text.c | 616 | the FUNCTIONAL body, plus the same 12-flag sweep | 13 lines (4 insns) at -O2; no flag gains | stagesingle3's zero-extension placement (`choice = first`); its body also keeps the StgPos copy into a view at +0xC4 |
| main | `func_8005B85C` | collide_moji_hud.c | 304 | read only | 24 lines as written | the body orders its loads and stores with `PS1_ORDER()` barriers (the retry11b measured pair with `func_8005AB78`); no plain form is known |
| st11 | `func_80106E04` | npcs_and_shooters.c | 456 | the FUNCTIONAL body, the 12-flag sweep | 25 lines (43 insns), no flag gains | pitch packing and call set-up (retry7b, famport4) |
| st09 | `Stg_actor_init` | ground_objects.c | 300 | the FUNCTIONAL body, the 12-flag sweep; then the StgScale halfword view for 0x158..0x15E (four sh), `f6E = fB0 = ...` (one chain), the 11-10 pair macros for the 0x358/0x35C/0x368/0x36C/0x378 words | 24 lines as written; 8 lines with all three (75/75 insns): the four zero words are scheduled above the second D_80098844 load instead of after `sh fB2`; moving the type_flags read does not change it | an order-only miss in scheduling; the StgScale view itself is a cast view of the record (a scale view taken from the base, the stgrec.h form), so the form needs a ruling before it could be MATCHING even at 0 lines |
| st0d | `func_80108040` | near_actors_and_awards.c | 1064 | read only | 200 lines, 1000 vs 1064 B | far from the asm; not a lift by class |
| main | `func_80015DB4` | game_states.c | 308 | read only | 18 lines | codegen (hard-ptrorder); no new ruling covers it |

## Question (not committed as MATCHING)

- st02 `func_80103704` (132 B): MATCH with the cast three-argument call (the callee takes two). This is the open retry25d question;
  no ruling covers it, so it stays FUNCTIONAL until the user answers.

## Found work

- The 364 B countdown family (ten copies here) and the 248 B `+0x348` two-call family both MATCH as written: one ruling on each
  form would promote the whole family at once.
- `Stg_actor_init` (st09) is 8 lines (scheduling only) with the StgScale halfword view and the pair macros; a ruling on the view
  plus one permuter run could close it.
- `tools/functriage.py` (this task) keeps the census reusable: `--measure` gives each FUNCTIONAL body's diff and devicelint ids.

## m7-fakematch1 (2026-11-16): these rows under the FAKEMATCH rule

The user's 2026-11-16 ruling lets a FUNCTIONAL body that already builds byte-identical through a style-only device become plain C,
marked `/* FAKEMATCH(<class>): ... */` and keeping its functest; UB forms never qualify. Each row above was re-read for that:
- **FAKEMATCH, 13:** `Stg_actor_reaction_begin` st09 / st0e / st14 / st1d and st1d `Stg_actor_reaction_begin_alt` (`D7`); the
  countdown family st03 `func_8010885C`, st05 `func_8010E0D8`, st08 `func_8010386C`, st0d `func_801060A4`, st19 `func_80101B4C`,
  st1a `func_8010A218`, st1b `func_801031BC`, st13 `func_80109BEC` (`countdown-row`). `make check` green after each family.
- **Not byte-identical, stay FUNCTIONAL:** st13 `Stg_actor_reaction_begin` (another body: 168 vs 180 B; the promotion broke
  ST13.BIN), st0c `func_80103990`, st10 `func_80103010` (14-15 lines).
- **UB class, stay FUNCTIONAL:** st05 `func_8010BBFC` / `func_80117380` (`*(StgPos *)((u8 *)obj + 0x374) = pos`, a cast store over
  f374..f37A); st17 `func_8010702C` (`*(u16 *)t += 1`, a cast store, 11-11 Small Q4); st17 `func_80108040` / `func_80109334` (the
  `extern u8 D_800C4C48[]` object read through a `(SceneRec *)` cast); st00 `func_80114170` / st09 `func_80118DC0` (`*(u16 *)&obj->f2C`
  and the read at +0x2E: halfword accesses inside the `u32` f2C); `Stg_actor_variant_init` x4 (the word store at +0x350 over the s16
  pair f350/f352, D16); st0e `func_80106380`, st09 `func_80116104`, st13 `func_80103B44` (`*(u16 *)((u8 *)rec + 0x108) = 0` over the
  u8 pair f108/f109, D16) and st0e `func_8010645C`, st09 `func_801161E0`, st13 `func_80103C20` (`*(s16 *)((u8 *)rec + 0x2E)`, a
  halfword read inside the `u32` f2C); the 248 B `+0x348` two-call family st13 `func_8010103C`, st14 `func_8010BCD8`, st19
  `func_80113048`, st1a `func_8010DDAC` (the +0x35C word is a cast over StgRec halfwords).

## m7-fakematch5 (2026-11-17): B3-B5 of functriage2 under the FAKEMATCH rule

Each FUNCTIONAL row was measured as written (`tools/diff.py --nonmatching`, `tools/functriage.py --measure` for the devicelint ids):
- **FAKEMATCH(D7), 2:** st19 `func_80113048` and its twin `func_80114CC0` (236 B family, `tools/families.py`): the +0x4E0 block
  address is formed at the top and passed once after the table call and the animation calls. devicelint shows D7 (and D10 for the
  comment naming it) only, no UB class; byte-identical once promoted (`make check` green); functests `st19_func_80113048` and
  `st19_func_80114CC0` kept. `func_80113048` is not in the 248 B +0x348 family: it has no +0x35C access, so the row above listed it
  by mistake.
- **UB class, stay FUNCTIONAL:** st09 `func_80116104`, `func_801161E0`, st13 `func_8010103C`, `func_80103C20`, st1a `func_8010DDAC`
  (D16: a cast store or read over narrower StgRec fields, as listed above); st14 `func_8010E0B0` and st1d `Stg_actor_variant_init`
  (D14 and D16: the cast word at +0x15C / +0x350).
- **Not byte-identical as written, stay FUNCTIONAL:** st13 `func_80103B44` (21 lines, 212 vs 220 B), main `func_8005B85C` (24 lines,
  296 vs 304 B), st0c `func_80103990` and st10 `func_80103010` (14 lines each), st11 `func_80106E04` (25 lines, 452 vs 456 B).
- **Already FAKEMATCH (m7-fakematch1):** st1d `Stg_actor_reaction_begin`, `Stg_actor_reaction_begin_alt`, st03 `func_8010885C`, st05
  `func_8010E0D8`, st08 `func_8010386C`, st0d `func_801060A4`, st19 `func_80101B4C`, st1a `func_8010A218`.
