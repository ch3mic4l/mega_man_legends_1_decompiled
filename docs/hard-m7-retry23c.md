# m7-retry23c r1: stage FUNCTIONAL retries, st0b to st15 (lane4)

Pool: the `#ifdef NON_MATCHING` functions of st0b..st15 in files no open branch changes (farmhits, swfix, decomp, lane3, lane6, this
branch), minus the one m7-retry22c tried (st10 `func_80107940`): 33 functions. 8 went MATCHING (see the claims row); none of the
attempted ones missed. The rest were screened against their hard-doc rows and the rulings and not attempted:

| function | size | why it was left |
| --- | --- | --- |
| st0b `func_80103858`, `func_80104364`, `func_801028E8`, `func_80102F24`, `func_8010355C`, `func_80103D5C` | 104-160 B | the +0x4E0 pointer is passed to one call after other calls (one use: D7; the 11-08 rule needs two calls) |
| st0e `func_80100BAC` | 252 B | same one-use +0x500 pointer (D7), plus stores into StgRec padding (+0x10B, +0x117, +0x143..+0x14F) |
| st0b `func_801071D0` | 200 B | slot markers at +0x107 + 4i (StgRec padding) and a fake two-word view at +0x158: needs StgRec fields (found work, `stgrec.h` is lane6's) |
| st0b `func_8010179C` | 200 B | the +0x24 read stays behind two stores only through a cast read; typed `rec->f24` is 13 lines, 196/200 B (stagesingle2); needs the 0x800BC7xx block typed in main |
| st0f `func_80103A74` | 436 B | the player record's address held across a call (D7, 452/436 B) |
| st13 `func_80110E1C` | 472 B | the 472 B family's always-zero turn arithmetic (refused) |
| st10 `func_801080E8` | 260 B | a0/s0 base after `move a0,s0`, permuter exhausted (stagerule1 F371) |
| st0b `func_80117B14` | 316 B | comparison load order, 7 lines (retry20b) |
| st0b `Stg_rowtab_create`, st0f/st14 `Stg_entry_setup`, st0b `func_80107F78`, st0f `func_80101C4C` | 324-364 B | 5-argument call of a 3-parameter definition; F354 early pointer; the countdown row pointer before `rand()` (all refused or logged) |
| st10 `func_801081EC`, `func_80107D4C`; st0b `func_80105DF4`, `func_80117F30` | 456-1228 B | logged far misses (family pitch, 832/716 B, 23 lines, 95 lines) |
| st0b `func_801048FC` | 2076 B | the current body differs only in two register choices (`li v1/s0` order, `v0` for `v1` at the f09 test): permuter work |
| st0b `func_801058E4` | 1252 B | 27 lines with the current body |
| st0b `func_801045F8` | 772 B | several devices at once (a second local for a register, an overlapping part view, plain word stores to pin the table load) |

## Found work
- The same forms apply to the twins in other lanes' overlays: st00 `func_8010A844` (identical to st13 `func_801119CC`), st00
  `func_8010B1C0` and st03 `func_80112348` (st13 `func_80112348`), st00 `func_8010B4B0` (st13 `func_80112638`). The group's word
  clears at +4/+8/+0x34/+0x38 are halfword pairs (STG_SET_HALF_PAIR, class A2); written as such they keep the descriptor load behind
  them as in the asm.
- st0b `func_801071D0` needs StgRec fields for the slot bytes at +0x107 + 4i (i = 3..8).
