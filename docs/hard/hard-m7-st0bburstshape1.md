# st0b radial burst, 0x80115068 (520 bytes)

The tailtool1 legend assigns Ea/0u to 2.8.1-psx and Da/0u to 2.6.3-psx.
I measured both at f27b2a403a with the current C. The project's compiler
and settings stayed fixed for the hand forms. MJS 261216-093412-30e09c
timed out in cleanup. The linked rerun 261216-094928-2c466c completed.
The first numeric column counts differing word positions after relocation
masking. The last two columns come from diff.py in the trial build.

| Form | Words different | Bytes | Lines different | Score |
| --- | ---: | ---: | ---: | ---: |
| Project | 123 | 540 | 72 | 2982 |
| Ea/0u | 116 | 528 | 67 | 2200 |
| Da/0u | 123 | 540 | 76 | 3002 |
| arc, typed, pos, head, raw, void (each) | 0 | 520 | 5 | 25 |
| rise | 116 | 532 | 58 | 691 |
| const | 115 | 488 | 97 | 3311 |

At zero-based word 8 Ea keeps the target move to s5 where the project
spills. At 31 it stores t0. At 77, 80, 102 and 105 it leaves the target
slots idle where the project stores two words and two halves. It drops
excess positions 132 and 133 and loses 116. Da gains no masked positions.

The way to reduce live addresses came from Stg_fx_spawn_arc_burst and
the earlier failed split in hard-m7-ovlpromo3.md. Select a single row
inside the kind test and keep it for both trig calls and the motion fields.
The arc trial used the sibling union, paired tail stores and two typed
vertical stores. Typed used St0bRiseFx for all four motion stores. Pos
also read the position members directly. Rise named a separate mover
pointer, and const qualified the union pointer's target. Head used the
12-byte common prefix, raw used a byte pointer and void a generic pointer.
The five remaining trial lines were link-sensitive. MJS 261216-100102-cd2e6c
built only the radial function in place of its assembly in a normal unit
and got a linked MATCH with the head form and signed raw X/Z stores.

The committed version uses the actual array strides (16 and 20), reads f8
through the common prefix, and accesses each tail only as its own row type.
The trig products and right shifts stay signed. Conversion to the mover's
unsigned halfwords stores the low 16 bits, as read by Stg_effect_rise_to_apex
and Stg_effect_fade_step. This avoids partial stores into StgFx words.
The arc sibling keeps its existing signed raw stores. The same shared
prefix may help st0e, which was outside this trial.

At 7b8748a82d MJS 261216-101040-a4affe confirmed the normal linked
MATCH and make check. The gate failed only on the missing formlint
comment. Each kind loads f8 once into a different destination. The
lint's cached u32 variant changed 15 lines and shrank 520 to 512 bytes.
2272bb7aab records that measurement in the source. The naming pass
f87e609b5b retained the linked MATCH (261216-101148-cd7b33).

Both two-minute permuter jobs at 7b8748a82d stopped in preparation
(default 261216-101105-65c447, type passes 261216-101108-cfaea0).
Each exited 2 because the seed scored zero and matched in both the full
unit and the single-function linked comparison. Neither ran a search.
