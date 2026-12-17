# m7-camhand1: Camera_build_eye (F101, main `game_8001DDE4.c`, 368 B), tailtriage2 batch B2

Lever (tailtriage2 B2): check the typed actor read on PC against BASE first (opusswarm2 w1 saw `pc_functest` fault on
`actor_words[7]`), then seed a search from the 27-line typed view, varying the three actor words around the global stores.
BASE: ce11be5ebc (merge of mml1-1.0); claim c1f842e2aa.

## 1. PC safety of the typed actor read

Trial bfcea291ba changes only the FUNCTIONAL body: the actor is read as `s32 *actor_words = PS1_P(s32, Scene_slot_actors[i])`,
words 7/8/9, instead of BASE's `u8 *` with `*(s32 *)(t + 0x1C/0x20/0x24)`. `pc_functest` on Camera_build_eye at 627e2c1f24
(which contains the trial): **PASS, 7 checks** (build MJS 261215-081202-8b13eb, batch 261215-082120-9a47cc, farm). The test runs
256 random records over every flag combination, so about 128 of them take the actor branch, with the table pointing at 256
distinct target records. It also runs four cases with the target record at obj itself. Each case compares the whole PS1 RAM
image against the asm model. So the typed read is PC-safe. The opusswarm2 w1 segfault (gdb at the `actor_words[7]` read) does not
reproduce on this body. That body also had the two-parameter `Camera_aim_scene_at_point` and the typed `CameraEyeObj`, and
the fault was never diagnosed. Nothing in the typed read itself faults. Stop condition 1 ("unresolved PC behavior") is clear.
Earlier tries at this check failed on infrastructure only, not on the code: 261215-061342-214fd7 (`make pc` in a code-only
job: no `build/us/main.elf`) and 261215-062439-ecdac4 (code-only job: no SDL3 source pin). The functest route above replaced
both.

## 2. Why every typed view schedules the actor loads early

A first variant job (261215-084105-e41228, 19 hand forms) built the X2 view with its tail through `PS1_GET_WORD_HI_S16`,
which this file did not include on PS1 (no `ps1ops.h`), so the three halves became calls (408-440 B) and its scores are void.
Rerun with the tail as BASE's byte reads (261215-094329-ef052a, rev 627e2c1f24, X2's two-argument
`Camera_aim_scene_at_point`): **four forms MATCH**: the actor read through `u8 *` + `s32` casts (`x2-cast-no`, `x2-cast-arr`),
or through `s32 *actor_words` / `pos = actor + 7` **with `Camera_motion_pos_x` declared `[]`** like its neighbour `Camera_motion_pos_y[]`
(`x2-words-arr`, `x2-pos-arr`). The same `s32 *` read with `Camera_motion_pos_x` scalar is 27 lines off. All matches use X2's statement
order (the three sums before the shifts); BASE's order stays 22-60 lines off.

The permuter, seeded from the typed X2 view (Camera_motion_pos_x scalar), found a score-0 form in 1,061 iterations
(261215-093732-67b6b2): the y word through a pointer taken first (`s32 *y = &actor_words[8]`), an address-only device ([M1]).

## 3. The call interface stops it

The real C body (committed as 9f5c0ea286: `s32 *actor_words`, `Camera_motion_pos_x[]` file-wide, X2 order, tail through the
`ps1-split` macro `PS1_GET_WORD_HI_S16`, `PS1_RESIDUE(eye[3])`) keeps the four-argument `Camera_aim_scene_at_point(eye,
target, offset_z, obj)` of BASE. It builds 372 B, not 368 (`.text` of the object +4; ELF job 261215-102044-595f66), and `make
check` fails at the EXE packer (gate 261215-095812-9430f8: `PT_LOAD segments are not contiguous at 0x800d8800`). Reverted in
931f627a8e. Tail variants (261215-104041-d514b4, on that body): the fourth argument reloaded `obj->offset[2]`: 6 lines, 372 B;
through a `target_z_offset` local (BASE's form, plain or assigned inline): 7 lines, 368 B (`a2`/`v1` swapped and one load
moved in the target sum); **two arguments: MATCH**. With the four-argument call the permuter's pointer form is also 6 lines off
(var6 261215-095706-b9b642), and typed `StgMove` reads (`actor->fix.x`, a `StgPos32 *fix`) are 32-34 lines off.

So the original's call site is consistent with a two-argument call: `a2` is the target sum's temporary (`lw a2,0xa8(a3)`) and
`a3` the camera object, both left in place. `Camera_aim_scene_at_point` (main `game_80037534.c`, its only caller is this
function) never reads its third and fourth parameters; the four-parameter prototype is an earlier reading of those leftover
registers. The brief says to keep the call interface, so this task does not change it: a QUESTION in the report.

## Attempts

| # | Form | Result | MJS job |
| --- | --- | --- | --- |
| 1 | typed actor read (bfcea291ba), PC safety | `pc_functest` PASS, 7 checks | 261215-081202-8b13eb (build), 261215-082120-9a47cc (batch) |
| 2 | 19 X2 hand forms, tail through a macro missing on PS1 | void (tail became calls) | 261215-084105-e41228 |
| 3 | 23 X2/BASE hand forms, BASE byte-read tail, 2-arg call | 4 MATCH (`x2-cast-*`, `x2-words-arr`, `x2-pos-arr`); best scalar typed 20 lines | 261215-094329-ef052a |
| 4 | permuter, typed X2 seed (2-arg, byte-cast tail) | score 0 at 1,061 iterations (`&actor_words[8]` pointer) | prep 261215-091508-b056f9, search 261215-093732-67b6b2 |
| 5 | permuter, X2 seed with one local per word (2-arg) | best 115 (from 951), no match | prep 261215-091535-b85b67, search 261215-093739-f737d5 |
| 6 | 4-arg call + macro tail: pointer form, typed `StgMove` forms | 6 / 32-34 lines | 261215-095706-b9b642 |
| 7 | real body (9f5c0ea286): `Camera_motion_pos_x[]`, 4-arg call | 372 B; make check FAIL at the EXE; reverted 931f627a8e | gate 261215-095812-9430f8, ELF 261215-102044-595f66 |
| 8 | tail: reload, `target_z_offset` local, inline local, 2-arg | 6 / 7 / 7 lines / MATCH | 261215-104041-d514b4 |
| 9 | permuter, seed = attempt 7 with the `target_z_offset` local (4-arg) | no gain: 285 after 45,747 iterations | prep 261215-104509-8bbcb8, search 261215-105456-8f8853 |
| 10 | m7-camhand2: callee made two-parameter (60a9e6dd33, CAMHAND1-Q1 (a)), attempt 7's body with the 2-arg call (b5e9293e59) | byte-identical: FAKEMATCH(ps1-split, edited body); make check PASS at both | gates 261215-151313-c1f866 (A), 261215-151416-dff52a (B) |

Resolved by m7-camhand2 (user CAMHAND1-Q1 (a), 2026-12-15): `Camera_build_eye` is FAKEMATCH, its functest kept.
