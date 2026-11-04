# m7-solsw17 r1: bounded FUNCTIONAL to MATCHING retries

Base: `89ed4096a`. Compiler settings unchanged: main pool files use -G32;
overlays use -G0. No permuter, farm suite, or local pc-test was run.
All production bodies and existing equivalence fixtures remain unchanged.

## st05 func_8011CC64: typed tail, unresolved residue

Earlier records read before selecting the new form: `hard-m7-devsweep2.md`,
`hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`,
`hard-m7-stagesingle1.md`, `hard-m7-retry7a.md`, `hard-m7-retry7b.md`.
Those records tried direct flags and separate cosine/address locals; they did
not log the following two-field tail view.

The fresh NON_MATCHING baseline is 1 differing line / score 5, 440/440 B.
The one line is a same-unit call relocation. The retained FUNCTIONAL body
contains an early one-field flags pointer and reuses its cosine local for an
address after the cosine's final use.

New normal-build scratch form: a file-local PS1-layout tail at record +0x440,
with a u16 flags field at +0 and a u32 range threshold at +0xE0, size 0xE4.
It reads the actual threshold at record +0x520 and updates the actual flags;
there are two distinct semantic fields. Replacing the one-field flags pointer
with this view is covered by the 2026-10-26 typed-subrecord ruling. The local
reuse is covered by the 2026-11-02 dead-value reuse ruling. No new read, store,
call, or unused local is introduced.

| Scratch form | Differing lines | Score | Built/target B |
| --- | ---: | ---: | ---: |
| Typed tail; first flag clear still through rec | 0 | 0 | 440/440 |
| Typed tail; every flag clear through tail | 0 | 0 | 440/440 |
| Typed tail; explicit position.w = 0 | 2 | 105 | 444/440 |
| Every flag clear through tail; explicit position.w = 0 | 2 | 105 | 444/440 |

No promotion: the exact scratch form retains `PS1_RESIDUE(position.w)`, which
writes zero on PC and emits nothing on PS1. The original copies an unwritten
stack halfword into the effect vector. The existing fixture deliberately
excludes those two bytes and only covers successful allocation; allocation
failure reaches the recorded low-address PC abort. These limitations are not
resolved by the new tail pointer. Explicitly initializing the halfword loses
the match. The scratch form is not committed as MATCHING under an inferred
exception to the uninitialized-local rule.

Question: does the existing PS1_RESIDUE policy explicitly permit promotion of
this otherwise matching two-field-tail form despite that unwritten halfword?
Until answered, the original FUNCTIONAL source and fixture remain unchanged.
`tools/families.py` identifies no exact family copy of this function.
Time spent on this candidate: approximately 4 minutes.
