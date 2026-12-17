# Boot_start_title_task at the main unit's -G32

At the end of m7-bootg0a1 the 64-byte function remained FUNCTIONAL. At 8d1bfb9498 the isolated
compiler_matrix comparison (2.7.2-psx, aspsx 2.56, unsigned char) found a
size mismatch at -G32 and zero differing masked words at -G0. The linked
diff.py --nonmatching comparison scored 340 (52 bytes) and 45 (64 bytes)
respectively. The masked result alone cannot establish a linked match.

Each of the clears at Title_task_rec, D_80098AAC and D_80098AB0 uses absolute
addressing in the target. At -G32 the 12-byte TaskRec and two scalar
aliases get gp-relative stores instead. The Title_run_task callback and
Thread_request_reopen call need no declaration change.

## Declaration controls

MJS 261215-213032-695721 compared these scratch forms by name at -G32.
The quad uses PS1_SET_BYTE_QUAD for the four bytes of the first clear.

| Form | Bytes | Score |
| --- | ---: | ---: |
| Incomplete arrays at +4 and +8, original first store | 60 | 120 |
| Same arrays, quad | 60 | 120 |
| Three incomplete arrays, quad | 64 | 0 |
| One incomplete TaskRec array, quad and two s32 fields | 64 | 20 |
| One scalar TaskRec, quad and two s32 fields | 60 | 140 |

The last form scored 35 at -G0. Only the three-array control matched by
name. It invents overlapping arrays inside one record. Both other main
units write state_sub on that same record, Title_run_task takes its
address and the PC observer reads its state. None establishes a sequence
of records or two arrays starting inside it. The controls confer no
layout evidence.

## D1 decision

MJS 261215-212013-abcdc5 tried two private linked builds at -G32. Both
named byte lanes +2 and +3, used the quad and declared s32 fields at
+4 and +8. With three absolute_externs additions the latter stores still
used the two aliases. With only Title_task_rec added for src/main/game.c,
the stores used the fields directly and the aliases were removed.
Each linked diff matched and each make check reproduced all 251 files,
including the other users in main. These were scratch checks only.

The single-symbol form avoids the first-word cast and the overlapping
word view discussed in hard-m7-fnlmain5.md (F-Q1). On 2026-12-15 the user
approved BOOTG-Q1 (a) for this form. Boot_start_title_task is MATCHING
as of m7-bootg0a2.
