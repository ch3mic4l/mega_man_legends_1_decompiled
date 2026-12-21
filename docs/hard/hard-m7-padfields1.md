# m7-padfields1 r1/r2: misses, skipped sites and the width findings

Base `d7b365a31` (the m7-d16main1 tip, in review; no master merge). Every figure is `tools/diff.py` (with `--nonmatching
--by-name` for a FUNCTIONAL body); `make check` was green before each commit.

## Step 1: +0x36E stays `pad36E` (deferred, r2)

r1 made `pad36E` a `u16 f36E`; review r1 (P2) sent it back because the brief says bytes when users disagree and no ruling
allows the mixed-width choice. r2 restored `u8 pad36E[0x2]` and both dependent sites to their pre-r1 form (st04
`func_80104BA8` FUNCTIONAL, its two `pad36E[]` stores; st1d `func_80106E6C` MATCHING, its cast `*(s16 *)((u8 *)rec + 0x36E)`
store); no tier or functest changed. The width waits for a user ruling.

The asm users of +0x36E in the stage overlays (every built object, direct offsets) disagree on the width:

| Width | Functions (all MATCHING) | Use |
|---|---|---|
| halfword (`sh` / `lhu`) | st00 `func_80103B58`; st09 `func_80104D3C`, `func_80107828`, `func_80107870`; st14 `func_8010770C`; st1a `func_80108C24`; st1d `func_80106E6C`, `func_80107FE4`, `func_8010802C` | a heading (`func_80031198` less the player's yaw), turned by 0x40 a frame |
| byte (`sb` / `lbu`) | st0a `func_8010AF04`, `func_8010B374`; st0c `func_80107E84`, `func_801082F4`; st10 `func_80107BA8`, `func_80108018`; st11 `func_801067C0`, `func_80106C30` (one family) | a countdown byte; the same functions also write the byte at +0x36D inside `f36C` |

Evidence (built objects, `objdump`): st0a `func_8010AF04` `sb zero,878(s0)` (0x8010B03C), st0a `func_8010B374`
`lbu v0,878(s0)` (0x8010B3A0), st1d `func_80106E6C` `sh v0,878(s0)` (0x80106EB0). No halfword user stores a constant: every one
stores a computed heading, so the constant `PS1_SET_BYTE_PAIR` path does not cover them.

**Question for the user.** Options:
- **A, bytes:** `u8 f36E; u8 f36F;`, with the computed-pair macro `STG_SET_BYTE_PAIR_HALF(f36E, f36F, v)` (2026-11-10) for the
  halfword stores. The brief's rule for disagreeing users; the byte family reads and writes `f36E` plainly. But the macro covers
  stores only: the `lhu` readers (the heading turned by 0x40 a frame) keep a cast halfword read over the two bytes.
- **B, a `u16 f36E`** (r1's form): the nine halfword users plain; the eight byte users keep a low-byte view
  (`*(u8 *)&r->f36E`, `sb`/`lbu`), as code in those overlays (st0a, st0c, st10, st11) already reads `f370`'s low byte (`*(s8 *)&r->f370`).

Recommendation: B. Under A every heading reader still needs a cast halfword read, and the byte family keeps a cast for +0x36D
(the high byte of the `u16 f36C`) either way. B leaves casts only in the byte family, in the form those overlays already use for `f370`.

Sites to move once ruled: st04 `func_80104BA8` (`f36C` + pad word clear: `STG_SET_HALF_PAIR` under B, `STG_SET_HALF_BYTE_BYTE` under A); st1d `func_80106E6C`; the
other halfword users (st00 `charging_actors.c` `func_80103B58`; st09 `ground_attacker.c` `func_80104D3C`, `kind_actors.c`
`func_80107828` / `func_80107870`; st14 `actor_attacks.c` `func_8010770C`; st1a `func_80108C24` (`near_actor_modes.c`); st1d
`func_80107FE4` / `func_8010802C`); st09 `Stg_obj_init_links` (`docs/hard/hard-m7-scalez2c.md`) has an `f36C`/+0x36E word store.

## Step 2: +0x51A (no field added: blocked by lane4)

All users agree on a halfword:

| Function | Access |
|---|---|
| st00 `func_8010AE00` | `sh` (via `LIFT_SUB(obj)->f3A`), read as `StgLiftSub.f3A` (`u16`) |
| st13 `func_80111F88` (`actor4e0.c`) | cast `sh`, read as `StgLiftSub.f3A` |
| st13 `func_8010185C` / `func_801018E4` (`text.c`) | cast `sh` / `lhu` |
| st1a `func_80117430` / `func_801174B8` (`actor_chaser.c`) | cast `sh` / `lhu` |
| shl_04 `Shl04_update_follow` | `lh` / `sh` through its own type `Shl04Near` (`s16 timer`), not StgRec |

The field (`u8 pad502[0x18]; u16 f51A; u8 pad51C[0x4C];` with a `STG_OFF` assert) was built and measured: `make check` green, st00
`func_8010AE00` and st13 `func_80111F88` MATCH with `obj->f51A` / `rec->f51A`. It was reverted, because st05
`src/ovl/st05/stage_objects.c` indexes `pad502[0x26]`..`pad502[0x29]` by name (9 sites) and that file is changed by lane4. A
shorter `pad502` would leave those indices past the array bound (UB, refused 2026-11-01), and moving them to `pad51C[0x0C]`..
`[0x0F]` would edit lane4's file. Redo it once lane4 has merged (the st05 bytes +0x528..+0x52B may then get fields of their own).
st13 `text.c` and st1a `actor_chaser.c` (cast users) are changed by lane4/farmhits too.

## Step 3: the st17 retries

Free now: `group_06_scripts.c`, `scene_text_groups.c`, `orbit_actor.c` (st17 `point_actors_shots.c` is still changed by an open branch).
All six FUNCTIONAL bodies already matched; what kept them FUNCTIONAL:

| Function | Result | Why |
|---|---|---|
| `func_80107C38` | **MATCHING** | the D14 cast word store at +0x15C becomes `STG_SET_SCALEZ_COLOUR` (11-07); `t` typed `StgInit *` (its initialisers' type, no pass casts); `fAC` read plainly |
| `func_80108B28` | **MATCHING** | the same macro; the block argument read through a typed `StgInit *` (two field clears, two uncast passes: 11-08) |
| `func_8010702C` | FUNCTIONAL (typed, macro) | the bare `*(u16 *)t += 1`: `t->f00 += 1` / `t->f00++` give 17 lines, 688 vs 692 B (cc1 then hoists the `D_800C4C58` load above the store) |
| `func_80108040` | FUNCTIONAL (typed, macro, `SceneRec`) | `scene = D_800C4C48` held in a saved register for `f09` / `f10` (11-09 refusal, st19 `func_80113548`); on its one path the two reads have no call between the set and the use: **question** whether the 10-26 typed-pointer rule covers that |
| `func_80109334` | FUNCTIONAL (typed, macro, `SceneRec`) | the same scene register, read across calls (11-09); no functest, the new body is a PS1 MATCH under `--nonmatching` |
| `func_80106B70` | not tried | scene byte +7 stores inside `SceneRec.f04` (needs a union, refused) and the same scene register |

`func_8010976C` (MATCHING, same file as `func_80109334`) takes `void *cur` like its twins `func_80107330` / `func_80107EF8` /
`func_8010837C`: it reads the record as `StgScriptCur`, so its `StgTabRec *` parameter only made the typed caller need a cast.
