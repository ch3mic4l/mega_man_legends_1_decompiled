# st1a give-ups: m7-swfixst1a

Range base: `fec193f1efe8f2a4a45a7654385fb6c322679855` (master merge).
Configured overlay compiler flags are unchanged (`-G0`). FUNCTIONAL bodies retain
`INCLUDE_ASM` in the matching build. Bytes below are compiled C / original symbol
extent. `tools/diff.py` counts relocation/address differences too; these are
identified separately from instruction or frame differences.

| Function | Result / best device-free form | Differing lines (score) | C / original bytes | Remaining difference / search evidence |
| --- | --- | ---: | ---: | --- |
| `func_80117B0C` | FUNCTIONAL; exact two-argument `StgFnSub`, initializer call, reloaded phase increment, owner call | 2 (10) | 76 / 76 | One load base register plus a same-unit call-offset difference. Farm `v3xo9j79` (j330), 30 minutes, 443456 iterations / 909 errors: no accepted improvement. |
| `func_8011C080` | FUNCTIONAL; typed choice block at +0x440, signed narrow sums/indices, original selection weights | 35 (580) | 480 / 480 | Register/loop organization; raw-symbol score 300, linked-address score 580. Wide indices are 420/480 B, 85 lines (4800). Farm `v4ic8iic` (j332), 30 minutes, 230962 iterations / 3374 errors: score-170 candidate duplicates a branch and wraps a loop in empty do/while, rejected. |
| `func_80118270` | FUNCTIONAL; exact two-argument `StgFnSub`, ordered actor/owner initialization | 9 (53) | 108 / 108 | Saved-register allocation and relocation residue. Farm `v53mks7i` (j334), 4 iterations: score-zero candidate wraps the owner call in empty do/while, rejected. |
| `func_8010160C` | MATCHING; typed handler, captured phase controls dispatch and phase-2 flag mask | 0 (0) | 488 / 488 | Plain C; the real phase input replaces the previously parked mask. Targeted 30-minute farm search `v4vz01qr` (j333) was submitted for the earlier five-instruction near miss; the match was found independently. The final run ended after 245033 iterations / 12117 errors; its parked-mask/unused-assignment candidate was rejected. Reload variants and their figures are documented in the source. |
| `func_80122A24` | FUNCTIONAL; heading effects, nullable allocation, countdown and color packing | 31 (374) | 420 / 420 | Frame 0x38 versus 0x48 and color-expression registers. Raw-symbol diff is 24 lines (339); linked comparison adds seven same-unit address lines. Farm `v5gjiy31` (j335), 995 iterations / 4 errors: score-zero candidate parks color constant 0x02000000 in an unused local, rejected. |
| `func_80122268` | FUNCTIONAL; special-kind branches and typed carrier attachment/motion initialization | 13 (205) | 480 / 480 | Six frame/save/restore differences (0x18 versus 0x40), four branch addresses, one same-unit call offset, two address-relocation spellings. The earlier isolated view showed 11 (195), with no address-spelling noise. Meaningful position/direction/fixed-coordinate snapshot forms are larger; no unused frame pad retained. Farm `v5lm4t3j` (j337) returns base score zero without a candidate because the permuter ignores stack offsets; the live compiler diff still fails. |
| `func_80121418` | MATCHING; one reused eight-bit distance, defined low-word arithmetic, complete eight-byte endpoint buffers | 0 (0) | 760 / 760 | Reusing the distance after each endpoint eliminates the two register differences; no scheduling wrapper or unused local. Fourth halfwords use the existing PS1 stack-residue helper and only XYZ are defined outputs. Earlier near miss received the required 30-minute farm search `v5j3j9uo` (j336); match found independently. Farm ended after 115895 iterations / 1239 errors with no accepted improvement. |
| `func_80102DD8` | MATCHING; frame-zero initialization and rise/hold/fall brightness | 0 (0) | 180 / 180 | Plain nested control flow matches after correcting the first title flag to its real array declaration/use. The earlier scalar-extern form had three scheduling differences. Widening brightness to s32 gives 176/180 B, four lines. Plain width, initialization, early-return, common-ramp and branch forms did not match. Farm `v686tg73` (j338), 792 iterations / 7 errors: score-zero empty do/while candidate rejected. A local shared-zero goto into the nested else also scores zero, but is control-flow shaping and was rejected. |
| `func_801254E8` | FUNCTIONAL; age-based red quad through the real allocator, typed position fields | 12 (260) | 228 / 228 | Color branches and ten store/register schedules. Tried signed/unsigned age, nested/shared/ternary colors, field grouping, chained common coordinates and allocation declaration forms. XY/depth fields are grouped before UV fields; no scheduling wrapper. |
| `func_80129714` | FUNCTIONAL; nine panels with typed halfword/word point union | 44 (3180) | 204 / 252 | Frame/save registers and packet schedule. The final form groups texture fields before the coordinate fields; its restored targeted test passes. Scalar, array, union and memcpy point representations, signed/unsigned loop widths and field orders tried. The original unassigned point halfword is defined as zero in C and excluded from equivalence outputs. Widening the u8 index gives 188/252 B, 54 lines (4172); original andi at 80129758 / 801297D4 establishes its width. |
| `func_80121ED4` | FUNCTIONAL; typed matrix/depth/color sub-record, release/rotate/scale step | 22 (1650) | 300 / 300 | Signed clamp, matrix initialization order and register allocation. Tried upper/lower-first clamp, conditional clamp, matrix word grouping, late typed sub-record declaration and RGB grouping. No frame pad or parked constant retained. |
| `func_80129BD8` | FUNCTIONAL; owner position, captured camera point, trig offsets and signed frame lookup | 36 (2165) | 332 / 336 | Camera/trig temporaries, frame and color registers. Raw-symbol comparison is 33 lines (2150); linked comparison adds three address lines. Scalar camera form is 296/336 B, 56 lines (3403); StgPos/SVECTOR/VECTOR captures, angle/shade/frame widths and RGB grouping tried. Camera keeps its real array type and signed table indices use final PS1 addresses. |

## Equivalence checks

All twelve have exact production entry signatures, synthetic full-record snapshots,
and hand-derived instruction models. Callee hooks verify argument/order snapshots
and change fields across calls to exercise required reloads. Tests restore RAM,
globals, and hooks. No assembly or game data is copied into tests.

| Targeted functest | Checks | Coverage / killed real-source mutation |
| --- | ---: | --- |
| `st1a_func_80117B0C` | 4610 | All 256 phase values, separate/self/embedded owner, phase-clobber call. Increment by two killed 4608 checks; restored PASS. |
| `st1a_func_8011C080` | 27282 | 6820 valid weighted fixtures, bank/flag/life/repeat/random cases; 180 zero-total trap fixtures excluded from the defined domain. Repeat threshold >2 killed 1036 checks; restored PASS. |
| `st1a_St1a_init_actor_owner_states` | 10243 | 5120 fixtures, four clobber modes, five owner aliases and byte wrap. Owner state 5 instead of 4 killed 9728 checks; restored PASS. |
| `st1a_func_8010160C` | 15265 | 4320 fixtures: frame/phase boundaries, signed tile offsets, wrapping halfwords, aliased related records and post-call phase reload. Wrong-mask model control killed over 300 cases. |
| `st1a_St1a_spawn_heading_effects_and_fade` | 6154 | 3072 fixtures: signed height/mode boundaries, nullable allocation, call changes and countdown wrap. Strict height >-30 killed 252 checks; restored PASS. |
| `st1a_func_80122268` | 16257 | 4096 fixtures: every kind byte, special paths, signed coordinates, self/separate carrier, helper changes and sound-visible state. Phase increment by two killed 8064 checks; restored PASS. |
| `st1a_St1a_register_motion_segments` | 16385 | 8192 fixtures: every signed speed byte, extreme fixed/velocity values, bound/position/ID changes across calls and distinct link/clear strides. Start distance 2 instead of 1 killed 3840 checks; restored PASS. |
| `st1a_func_80102DD8` | 25649 | 6400 fixtures: signed frame boundaries, callback changes, self/separate linked object and title reset. Brightness 254 instead of 255 killed 272 checks; restored PASS. |
| `st1a_func_801254E8` | 112640 | 22528 fixtures: every age byte, four allocation limits, self/separate partner and ten position/packet aliases. X offset 23 instead of 24 killed 22528 checks; restored PASS. |
| `st1a_func_80129714` | 15360 | 3072 fixtures: all partial/full queue limits, signed y boundaries and record/packet alias. Eight panels instead of nine killed 4608 checks; restored PASS. |
| `st1a_func_80121ED4` | 65664 | 32768 fixtures: all state/angle bytes, 16 size boundaries, eight release/rotate/scale clobber modes; angle increment by two killed 65536 checks; restored PASS. |
| `st1a_func_80129BD8` | 32768 | 8192 fixtures: every signed frame byte, eight owner IDs, four trig clobber modes and extreme full-width trig returns; y offset 229 instead of 230 killed 16384 checks; restored PASS. |

Names remain proposals in `docs/naming.md`; shared stage fields/globals keep their
existing names where their other uses do not yet justify a single interpretation.
