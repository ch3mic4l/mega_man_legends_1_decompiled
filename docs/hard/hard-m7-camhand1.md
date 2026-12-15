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

<!-- filled from the variant job -->

## Attempts

| # | Form | Result | MJS job |
| --- | --- | --- | --- |
