# m7-hardhand2 hand retries

BASE `f2a891ee1199`. Trials at `15c00e5ed485` (claim only) compiled the complete source unit with one
FUNCTIONAL body enabled. The counts below use the expected object and current link for relocations.
Each result gives differing lines, score and built/expected size. Controls count in each batch.

## Sound_mixer_step

Retained FUNCTIONAL. MJS `261214-140547-85bd6e` (215 comparisons) reproduced BASE at 19 lines, score 235,
1028/1024 B. The score-75 seed kept the raw requested reverb address across the depth and volume calls.
It also tested the uninitialised slot pointer before identical CD enqueue calls. Compiling both edits
gave 11 lines, score 75, 1024/1024 B. That read is undefined [P5]. Keeping only the saved word gave
13 lines, score 110, 1024/1024 B. Using that word for the KUSEG translation, comparison and final
store gave the same result.

The best alternative also gave **11 lines, score 75, 1024/1024 B** (`number-swap-direct`). Keep the
saved word, use `sl->acc` and `sl->mode`, read `Sound_player_slot_sequence[i * 8]` and advance
`sl++, i++` in that order. Advancing the index first gave 13 lines, score 95. This reproduces the
score without the bad CD test, but it uses an overlapping column symbol and still misses. The
original walks the access numbers and separately reads mode two bytes before the sequence byte
through a common cursor. The archived form uses a mode cursor and gets sequence from the access
record. The order of the saved registers for the record and index also differs.

The typed forms used an access cursor with indexed mode and sequence, a local row, or parallel
rows. Both indexed fields gave 17 lines, score 765, 1036/1024 B. In MJS `261214-134909-6e1355`
(125 comparisons), taking the address of the sequence field before the access check, binding both
member addresses, post-incrementing a typed row and changing the access/mode widths did not resolve
the difference. The compiler loop dump shows the indexed pair sharing a scaled byte offset, leaving
separate field bases. Do not hand-step a pointer starting at +4 through the fourth increment. It
would end at +36, beyond the 32-byte table. The following HUD word is a different object
([related slot walk](hard-m7-retry3a.md)).
