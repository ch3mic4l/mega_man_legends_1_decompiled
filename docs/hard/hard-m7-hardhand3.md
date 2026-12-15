# m7-hardhand3 hand retries

BASE `4ecc1654f560`. MJS trials at `35dc37fa1e9b` (claim only) used `make expected`, the normal
unit compiler settings and the linked ELF to resolve relocations in `tools/diff.py`. Where a batch
compared instruction words first, the shortlisted bodies were compiled again individually in
their original translation unit. A word screen alone cannot certify a match.

## st02 Stg_step_sequences_ab

BASE gave **30 lines, score 803, 356/360 B** in the linked comparison.
Permhard1 seed 6 put the A counter reset and cursor address assignment together in a
`do ... while (0)` block. B instead added through `*(&St02_sequence_b_cursor)` with no address
local. MJS `261214-202454-9640c2` reproduced **2 lines, score 120, 360/360 B**. A agrees.
In B the multiply by four lands in the load delay at +0xe0, leaving the branch delay at +0xc8
empty. The two statements in the A block exceed [P3] F1. The former zero from
[fablepass10fix1](hard-m7-fablepass10fix1.md) discarded volatile on the backstep. Every new
form keeps the volatile access and adds to the stored PS1 address.

The same job screened 831 cases including the seed, yielding 64 distinct word streams and
no exact one. It crossed the reset and address order with scaling in a 32-bit temporary,
scaling the duration in place or in the add, and single-statement or empty boundaries.
One F1 around the A address assignment before the reset with B adding through its address
gave **4 lines, score 240, 360/360 B**. A now has the same delay swap at +0x24 and +0x3c.
Moving that assignment after the reset gave 6 lines, score 260.

MJS `261214-204015-eb21fc` separated the address assignment and the reset into **two
one-statement F1 loops**, in that order, then added `duration * 4` through the volatile
pointer. Of 1,084 entries including controls, 69 word streams were distinct and two
matched the target. Using a pointer per channel gave a linked **0/0, 360/360 B**.
Leaving either reset bare gave 2/120. The old plain-pointer shortcut is unnecessary.

MJS `261214-210442-9ad3ab` verified the same result with `tools/diff.py` in both
units. All six combinations of `s16` or `s32` duration and `u16`, `s32` or `u32` count
matched with two pointers. Reusing one pointer gave 21/413 for every combination.
The promotion uses `s32` for both so the full increment fits before the halfword
store and signed comparison. Removing either comparison cast costs 9 lines.
With those types, removing just one F1 gave the following linked differences.

| Statement left bare | st02 lines / score | st00 lines / score |
|---|---|---|
| A cursor address | 16 / 358 | 16 / 358 |
| A count reset | 2 / 120 | 2 / 120 |
| B cursor address | 16 / 363 | 16 / 363 |
| B count reset | 2 / 120 | 2 / 120 |

## st00 Stg_step_sequences_ab

The definition is in `src/ovl/st00/text_8010A9C8.c`. MJS `261214-202454-9640c2` compared
`objdump -drz` on the two expected objects over the 360-byte symbol. All 90 instruction
words and 28 relocation triples (relative offset, kind, target) agreed after changing only
the overlay prefix of the two cursor and two counter symbols. Both call targets agree
without renaming. Transferring the st02 forms with the st00 symbols and `StgSeq` entry type
reproduced 2/120 for seed 6 and 4/240 and 6/260 for the two address placements, all 360 B.

BASE gave **40 lines, score 3943, 356/360 B** here. The two separate F1 loops per
channel from the second st02 pass also yielded a linked **0/0, 360/360 B**. The
width, pointer and single-boundary trials above were repeated on this unit.

## main Sound_init

All six permhard1 bests at 130 shared the same change to BASE. They reused the loop
index for the six volume stores and both volume arguments of `SsSetSerialVol`. Seed 1
set it to `0x7f` just after assigning the queue tail. The earlier
[stgfamsw4](hard-m7-stgfamsw4.md#sound_init) attempt already covered an independent
volume local and a simple change of loop syntax. The queue setup and slot loop
have independent ordering differences.

MJS `261214-204140-65b691` measured **25 lines, score 885** at BASE and **5/125**
for the shared-volume change, both 436 B. In 914 initial forms and 36 combinations
I varied the queue address temporary, the point at which the volume enters the loop
index, the signed and unsigned sentinel initializers and the byte-offset loop. The best
linked result was **3 lines, score 65, 436/436 B**. Keep the volume in `i`, initialize
a signed `empty` to −1 and an unsigned `unused` to 255 before the second loop, and
give only the latter assignment a one-statement F1 boundary. Reset `i` after both and
use the two locals for the mode and slot-byte stores. This fixes the slot loop. The
remaining difference is the load of 127 at +0x2c, ahead of both serial argument clears
and the queue address. The target loads it at +0x3c, just after forming that address.

MJS `261214-213808-ae9fae` kept the slot fix and varied the code after
`SsSetTickMode`. I tried explicit serial arguments, a local for each of the other
default levels in turn, and different orders for computing the queue address,
storing the tail and setting the volume. I also varied which assignments had an
F1 boundary and whether the volume used its own local or reused the slot index.
The screen found 320 distinct instruction streams among 12,949 source forms.
None matched even with the relocation at +0x118 ignored for screening.

The linked comparisons still gave **3/65, 436/436 B** with either 16-bit or
32-bit sentinels. Initializing both serial arguments to zero before computing
and storing the queue address also gave 3/65. Putting only the first argument's
initialization inside F1 moved both argument clears after the volume load
(6/130). The slot setup now agrees, but the three operations in the queue
setup still need to appear in the order argument clears, queue address, volume.
`Sound_init` stays FUNCTIONAL.
