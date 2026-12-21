# m7-scalez3b: STG_SET_SCALEZ_COLOUR sweep (st1d, st0b)

Lane 5, task m7-scalez3b r1, base `f2053781a`. The pool was 12 FUNCTIONAL
functions from the hard-doc triage (tables (b)): 7 in st1d, 5 in st0b. In
every one the hand-written cast word store at +0x15C is now
`STG_SET_SCALEZ_COLOUR(rec, z, colour)` (z low half, colour high half,
checked against the asm). All 12 still match with the macro
(`tools/diff.py --nonmatching`), and the functest of each passes. r1 result:
none became MATCHING (r2 changed that for one, see below): every body
holds a second blocker the brief does not let the macro clear. No function was skipped: no other lane branch changes
these files.

Where the asm stores f15E again after the word store, the C does too
(`STG_SET_SCALEZ_COLOUR(rec, z, 0); rec->f15E = ...`). Removing that
second store changes the code.

## st1d (7, all FUNCTIONAL with the macro)

The triage called these "strong" (only the f15C cast blocks), but each
body still holds other hand-written cast or byte-offset forms. Retyping
them is struct work for its own task, and several are shapes the rulings
refuse (sub-record views, pointers taken up front). So the macro was the
only change made here.

| Function | File | Other forms left |
|---|---|---|
| `func_8010ADCC` | gunner_and_patrol.c | MATRIX read at `obj + f03*32 + 0x208`, byte +8 of a per-kind record |
| `func_8010B988` | gunner_and_patrol.c | group pointer at +0x348, StgTmr at +0x1D8 taken up front, word stores at +0x350/+0x354, byte at +0x3B4 |
| `func_8010CDE4` | gunner_and_patrol.c | StgPos copy from `rec + i*8 + 0x188` (r2 attempt below) |
| `Stg_obj_init_links` | text.c | word stores at +0x64/+0x44/+0x48/+0x32C/+0x330 |
| `func_80100720` | text.c | byte at +0x73, halfword at +0x42E, signed byte store over f0E, per-kind byte reads |
| `func_80105724` | linked_obj.c | f64 as a word, StgGrp328 view at +0x328 with word stores at +4/+8 |
| `func_8011309C` | street_messages.c | StgPos store at +0x310, halfwords at +0x318/+0x31A, word at +0x30C |

## st0b scene_and_near_actors.c (5: 4 FUNCTIONAL with the macro, `Stg_near_actor_init` MATCHING since r2)

| Function | Result |
|---|---|
| `func_801035D0` | FUNCTIONAL: the PS1 build keeps the address of f4E0 in a saved register across calls (D7, refused). The inline form (`rec->f4E0` and `rec->pos`) gives 23 differing lines (324 vs 340 B). |
| `Stg_near_actor_init` | MATCHING since r2, the same form as the copies in st04, st0a, st0c, st0f, st10, st11, st12, st1b and st1c (`42d9ea230`, `76edd8895`). Its functest is removed, as for st10. |
| `func_8010295C` | FUNCTIONAL (weak). Its old extentlint reason, the +0x15C word view, is gone, but `addiu s1,s0,0x4E0` is still held across calls (D7), and the StgMove casts read pos through a second view. |
| `func_80104364` | FUNCTIONAL (weak): the D7 early `rec + 0x4E0` pointer (`addiu s1,s0,0x4E0`). |
| `func_801045F8` | FUNCTIONAL (weak): the StgSub380 view and word stores at +0x64/+0x44/+0x48 remain. |

## r2 (review fixes, base `9be361726`)

Result of the sweep after r2: 1 MATCHING (`Stg_near_actor_init`, st0b), 11
FUNCTIONAL.

`func_8010CDE4` (st1d), the one attempt the review asked for:
`child->pos = *(StgPos *)&rec->f180[i + 1];` misses, so the function stays
FUNCTIONAL and keeps the byte-offset form. `tools/diff.py --nonmatching`
reports 2 differing lines for the attempt, 400 B against 400 B. The real
difference is the operand order of the base addition: the asm has
`addu v0,s0,v0` (record + index) and this C gives `addu v0,v0,s0`. The
other flagged line is the `j` over the else arm. The kept byte-offset form
now reports that `j` alone (1 differing line, r1 reported MATCH): same
distance on both sides (0x14), and its target differs by exactly the 0x34
the function sits earlier in the scratch object, so it is not a code
difference. The brief allows one attempt, so no other spelling was tried.

The other six st1d functions got no attempt (the review's own scope).
