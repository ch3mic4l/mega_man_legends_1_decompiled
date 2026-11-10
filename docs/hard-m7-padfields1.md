# m7-padfields1 r1: misses, skipped sites and the width findings

Base `d7b365a31` (the m7-d16main1 tip, in review; no master merge). Every figure is `tools/diff.py` (with `--nonmatching
--by-name` for a FUNCTIONAL body); `make check` was green before each commit.

## Step 1: `pad36E` becomes `u16 f36E`

The asm users of +0x36E in the stage overlays (every built object, direct offsets) disagree on the width:

| Width | Functions (all MATCHING) | Use |
|---|---|---|
| halfword (`sh` / `lhu`) | st00 `func_80103B58`; st09 `func_80104D3C`, `func_80107828`, `func_80107870`; st14 `func_8010770C`; st1a `func_80108C24`; st1d `func_80106E6C`, `func_80107FE4`, `func_8010802C` | a heading (`func_80031198` less the player's yaw), turned by 0x40 a frame |
| byte (`sb` / `lbu`) | st0a `func_8010AF04`, `func_8010B374`; st0c `func_80107E84`, `func_801082F4`; st10 `func_80107BA8`, `func_80108018`; st11 `func_801067C0`, `func_80106C30` (one family) | a countdown byte; the same functions also write the byte at +0x36D inside `f36C` |

The brief's rule for disagreeing users (bytes, with `PS1_SET_BYTE_PAIR` for a halfword store of a constant) does not fit: no
halfword user stores a constant (every one stores a computed heading), so bytes would leave all nine halfword users with a cast
halfword store over two named byte fields. The byte family needs its casts anyway: it also writes +0x36D, the high byte of the
`u16 f36C`. So `f36E` is a `u16`, as the header already does for `f370` (a `u16` with a signed-byte reader noted in its comment).
**Question for the orchestrator:** confirm the halfword choice, or ask for bytes (two `u8`) and the casts on the halfword side.

Sites moved: st04 `func_80104BA8` (FUNCTIONAL: its `f36C` + pad word clear is now `STG_SET_HALF_PAIR(obj->f36C, obj->f36E, 0, 0)`;
still FUNCTIONAL for its +0x44/+0x48 word stores and the state/f0B halfword: 30 lines, 264 vs 272 B; functest PASS 851968 checks);
st1d `func_80106E6C` (MATCHING, plain `rec->f36E = ...`).

Skipped: st1a `func_80108C24` (`src/ovl/st1a/text_80107D68.c`, changed by farmhits).

Follow-up (not in this brief's three sites, all free files except st1a): the other halfword users can drop their casts for
`f36E` (st00 `text_80102C9C.c` `func_80103B58`; st09 `text_80103E80.c` `func_80104D3C`, `text_801059D4.c` `func_80107828` /
`func_80107870`; st14 `text_80106850.c` `func_8010770C`; st1d `func_80107FE4` / `func_8010802C`); st09 `Stg_obj_init_links`
(`docs/hard-m7-scalez2c.md`) has an `f36C`/`f36E` word store that `STG_SET_HALF_PAIR` may now cover.

## Step 2: +0x51A (no field added: blocked by lane4)

All users agree on a halfword:

| Function | Access |
|---|---|
| st00 `func_8010AE00` | `sh` (via `LIFT_SUB(obj)->f3A`), read as `StgLiftSub.f3A` (`u16`) |
| st13 `func_80111F88` (`text_80111B50.c`) | cast `sh`, read as `StgLiftSub.f3A` |
| st13 `func_8010185C` / `func_801018E4` (`text.c`) | cast `sh` / `lhu` |
| st1a `func_80117430` / `func_801174B8` (`text_80113460.c`) | cast `sh` / `lhu` |
| shl_04 `Shl04_update_follow` | `lh` / `sh` through its own type `Shl04Near` (`s16 timer`), not StgRec |

The field (`u8 pad502[0x18]; u16 f51A; u8 pad51C[0x4C];` with a `STG_OFF` assert) was built and measured: `make check` green, st00
`func_8010AE00` and st13 `func_80111F88` MATCH with `obj->f51A` / `rec->f51A`. It was reverted, because st05
`src/ovl/st05/text_8011A194.c` indexes `pad502[0x26]`..`pad502[0x29]` by name (9 sites) and that file is changed by lane4. A
shorter `pad502` would leave those indices past the array bound (UB, refused 2026-11-01), and moving them to `pad51C[0x0C]`..
`[0x0F]` would edit lane4's file. Redo it once lane4 has merged (the st05 bytes +0x528..+0x52B may then get fields of their own).
st13 `text.c` and st1a `text_80113460.c` (cast users) are changed by lane4/farmhits too.

## Step 3: the st17 retries

Free now: `text_80106B70.c`, `text_8010702C.c`, `text_80109334.c` (st17 `text_8010C36C.c` is still changed by an open branch).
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
