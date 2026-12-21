# Ruling candidates: what each possible ruling would unlock (m7-rulingcensus1, lane4, 2026-11-17)

A decision gate for the user. All 569 FUNCTIONAL functions on master (merged at `b8f663c6b`) were measured with
`tools/functriage.py --measure`: `tools/diff.py --nonmatching` on the FUNCTIONAL body as written, plus `tools/devicelint.py` on that
body promoted alone. 98 of them (47,196 B) **already build byte-identical as written**. Each stays FUNCTIONAL only because its C holds a
form a ruling refused. Every row was given one group, from its devicelint rules, devicelint's UB walk (`source_ub_sites`) and its
newest `docs/hard*.md` row. The 98 matching rows were checked by hand against that row.

"Unlocks" counts only the functions that match today. A row unlocks only if **every** form in it is admitted. Rows that hold two
refused forms are named below, so each figure is an upper bound. The PC build is not affected: it already compiles every one of these
bodies (`#ifdef NON_MATCHING`), with `-fno-strict-aliasing` (`tools/pc/configure_pc.py`). A ruling changes what the PS1 side builds
from (C instead of asm), the tier and the % credit. It also changes what the C claims to be.

## The table (ranked by bytes that match today, as first published)

The order is the census's: group 5 now outweighs group 4 in `bytes now` (6,240 B against 5,060 B) since m7-bytepair1, and the rows keep
their numbers.

| # | form a ruling refused | refused | rows | bytes | match now | bytes now | kind | the ruling it would take |
|---|---|---|---:|---:|---:|---:|---|---|
| 1 | cast word store over narrower fields (D16) | 11-04, 11-08, 11-10 | 83 | 53,168 | 29 | 15,936 | layout | a new FAKEMATCH class `D16` (today excluded as UB) |
| 2 | cast read over narrower fields (`cast-read`): a word over halfwords/bytes, or a halfword over two bytes | 11-03 | 35 | 19,532 | 13 | 7,976 | layout | a FAKEMATCH class `cast-read` (today excluded as UB), or a read macro (group 2) |
| 3 | record views: overlapping (D8), one-field, whole `StgPos` copy, `MATRIX` | 11-09, 11-10 | 15 | 7,824 | 15 | 7,824 | layout | a FAKEMATCH class `view`, or the per-kind record types (post-1.0) |
| 4 | cast word store/read or union at StgRec +0x15C (D14, `f15C-union`) | 11-04, 11-07 | 17 | 7,004 | 12 | 5,060 | layout | a FAKEMATCH class `D14`; 8 of the 12 also need row 1 |
| 5 | FUNCTIONAL comment that names the scheduler (D10) over an allowed device | (lint) | 17 | 6,240 | 17 | 6,240 | style | "a FAKEMATCH replaces the FUNCTIONAL comment with its marker" |
| 6 | read of a never-written local (`unset-local`, PS1_RESIDUE) | 10-28, 11-01 | 7 | 4,784 | 2 | 976 | UB | none advisable (real UB) |
| 7 | identical if/else arms (D12) | 11-02 | 3 | 792 | 3 | 792 | style | a FAKEMATCH class `identical-arms` |
| 8 | in-loop scheduling temp (Frame R3) | 11-11 | 1 | 648 | 1 | 648 | style | a FAKEMATCH class `loop-temp` |
| 9 | unused local that emits no code (D5, not a sibling pad) | 10-23 | 1 | 464 | 1 | 464 | style | swfix's question: drop it, or accept D5 under the marker |
| 10 | index past an array bound (`bound-overrun`) | 10-28 | 1 | 380 | 1 | 380 | UB | none advisable |
| 11 | cancelling statements `x++; x--;` (D2) | 10-23 | 1 | 304 | 1 | 304 | style | a FAKEMATCH class `cancel-pair` |
| 12 | word parameters copied into narrower locals (`s16`, `u8`) before a call | 11-04 | 1 | 276 | 1 | 276 | style | a narrow-local form: MATCHING or a FAKEMATCH class; needs a functest first |
| 13 | local word/halfword union for a 16.16 value | 11-09 | 1 | 244 | 1 | 244 | layout | a FAKEMATCH class `local-union` |
| 14 | record copied through a pair of locals | 11-02 | 1 | 76 | 1 | 76 | style | a FAKEMATCH class `pair-copy` |
| Q1 | `func_80012A5C` rodata place (retry32a Q1) | none yet | 1 | 360 | 0 | 0 | tooling | split `Debug_exception_name_table` (a) or wait for `Debug_draw_crash_screen` (b) |
| Q2 | `[]` declarations of scalar counters (retry32a Q2) | xdecl rule | 1 | 680 | 0 | 0 | layout | an `xdecl_exceptions` entry |
| Q3 | scalar externs the original reloads (retry32a Q3) | 10-28 / 11-03 | 2 | 864 | 0 | 0 | none | close the class (nothing matches) |
| Q4 | scalar extern for an array object | 10-28 | 1 | 372 | 0 | 0 | UB | none (26 lines even with it) |
| Q5 | extra arguments through an unprototyped declaration | 11-02 | 1 | 132 | 0 | 0 | UB | none (2 lines as written) |
| | **all ruling-bound rows** | | 190 | 104,144 | 98 | 47,196 | | |
| | already-allowed FAKEMATCH devices, body not byte-identical | | 176 | 104,768 | 0 | 0 | work | none needed: matching work |
| | word-over-halfwords hard row, body not byte-identical | | 26 | 16,856 | 0 | 0 | work | rows 1/2/4 apply only once they match |
| | codegen, setting, unclassified | | 177 | 123,488 | 0 | 0 | work | no ruling helps |

Kinds: **style** means the device changes no behaviour on any build; only how the C reads. **layout** means the C is right on the PS1
and on today's PC build (little-endian, `-fno-strict-aliasing`, `PS1_LAYOUT` records). It still reaches fields through a type they
do not have, which ISO C calls undefined and a big-endian host or another compiler could break. **UB** means the result depends
on stack or memory contents the code never set.

The style-only rows (5, 7, 8, 9, 11, 12, 14) are **25 functions, 8,800 B** (the table's rows as they now stand). FAKEMATCH would fit
them with no risk to the PC build. Four of them also read a halfword over the upper half of a `u32` field, a layout dependency that
is not on the excluded list (group 5): the 820 B family (3 rows, 2,460 B, +0x32) and st0e `func_8010645C` (268 B, +0x2E). Without
those the strictly style-only part is 21 functions, 6,072 B. The layout rows (1, 2, 3, 4, 13) are **70 functions, 37,040 B** that match today. No layout row is recommended as MATCHING. As a
FAKEMATCH it would reverse the 11-16 exclusion list.

## The groups

**1. Cast word store over narrower fields (D16).** `*(u32 *)((u8 *)rec + N) = v` writes two or more typed fields at once: two
halfwords, a halfword and two bytes, or a `MATRIX`'s halfwords. The named pair macros (11-08, 11-10) cover the cases where the stored
value splits into real fields. These rows are the leftovers: a word store over padding, over an `SVECTOR`, over `PL_WORK`'s u8
fields, or of a pointer over two halfwords. Examples: shl_09 `func_800D8F50` (`MATRIX` padding), st00 `func_801164A8` (432 B: `w = (u32 *)mat`, then `w[0..4]` over the
`MATRIX` halfwords; it also carries the D10 comment of group 5), the 1,080 B family st00
`func_80106B10` / st09 `func_8010A13C` / st1a `func_8010CBD4` (the player word +0xC). Co-blockers: 3 rows also hold a cast read
(st05 `Stg_init_actor_companion`, `func_8010B438`, `func_8012BF74`), 1 holds D12 (shl_0a `func_800D8A88`), and st06
`func_801141EC` has no functest. Risk: a layout assumption, not style. The store is what the PS1 did, and today's PC build does the
same, but it writes fields through a type they do not have. Per the 11-10 ruling, the honest fix is the post-1.0 per-kind record
types.

**2. Cast read over narrower fields.** `*(u32 *)((u8 *)rec + 0x48)` reads s16 `f48`/`f4A` as one word: st0e `func_8010B9D0`
and its st13/st14 copies (no functests), and the 268 B family (st09 `func_8010BED8`, st0e `func_80103710`, ...). The read twin of
the pair macro (`PS1_GET_BYTE_PAIR_HALF`, 11-10) covers only a halfword over two bytes. A `PS1_GET_HALF_PAIR_WORD`-style macro on the
same terms is a possible ruling. It would make these rows honest C (PC: `lo | hi << 16`) instead of FAKEMATCH. This is the one
layout group where a named macro, like the 11-08/11-10 store macros, could give **MATCHING** without UB. Each site would need
measuring first.

One row here came from group 5 (the D10 comment), where the census first put it because devicelint's UB walk does not see a
cast through a raw `u8 *` local: st06 `func_80105D20` (2,296 B) reads `*(u32 *)&rec->f38` over the halfwords of the `StgPos` at 0x38.
The 820 B family st0e `func_8010A2A4` / st13 `func_80105F14` / st14 `func_801023E4` was here
too, for `*(u16 *)Game_stage` over two `s8` bytes (the stage and the area). m7-bytepair1 (lane4, 2026-11-17) rewrote that read through
`PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0])` (the 11-10 macro), nothing else in the bodies: all three still build
byte-identical (`tools/diff.py --nonmatching`: MATCH) and their functests pass. devicelint now finds only D10 and D7 in them (the raw
`u8 *` +0x2C pointer held across the two `Sce_flag_test` calls), so the family moved back to group 5 (figures above updated: group 2
-3 rows / -2,460 B, group 5 +3). Question A is not all they need: each body also reads the halfword at record offset +0x32,
the upper half of the `u32 f30` (`include/ovl/stgrec.h:165`), through the `u8 *` +0x2C pointer: `*(s16 *)(p2c + 6)` on the state-0
path (`src/ovl/st0e/switches_and_objects.c:659`, `st13/objects_and_actors.c:677`, `st14/stage_objects.c:726`) and `*(u16 *)(p2c + 6)` twice on
the others (st0e :542/:566, st13 :555/:579, st14 :604/:628), each tagged `/* PS1-layout */`. That is a halfword view of a word
field: a narrower read, not the excluded `cast-read` (a wider read over narrower fields), but a layout dependency all the same. It
needs one of: (a) a ruling that a tagged narrower halfword read is admitted under the FAKEMATCH marker (the same question as st0e
`func_8010645C`'s +0x2E read, group 5); (b) a read macro on the 11-10 pair-macro terms, e.g. `PS1_GET_WORD_HI_HALF(f30)` (PS1: the one
`lh`/`lhu` with the cast only in the macro; PC: `(s16)/(u16)(f30 >> 16)`, the little-endian upper half), which would leave only D7;
or (c) a per-kind record type with two halfwords at +0x30 (post-1.0, the 11-10 ruling). The bodies stay FUNCTIONAL. The ranking order of the table is
kept as first published, though group 5 (6,240 B) now outweighs group 4.

**3. Record views.** These rows read or write a record through a struct that overlays another one at an offset:
- the whole `StgPos` copy to +0x364: the 256 B family st10 `func_801085DC`, st03 `func_8010E5C8`, st05 `func_80116668` and two
  more copies that match;
- a view used for one field: st0d `func_80102B14`, `StgEnt18`;
- `D_800C1BA0` as a view 8 bytes into a `Rec16` (D8): st05 `func_8012BD2C`, `func_8012C344`, `func_8012C6A0`, `func_8012B948`;
- the `SceneRec` / `MATRIX` views of st17 `func_80106B70`, st1d `func_8010ADCC`, st19 `func_801141F4` and `func_801158C4`.

The 11-10 ruling sends these to the per-kind record types after 1.0. Risk: layout. The view works only while the two record types
keep their offsets.

**4. StgRec +0x15C.** A cast word store at +0x15C over f15C/f15E, or the f15C union (11-04). `STG_SET_SCALEZ_COLOUR` (11-07)
covers the scale/colour pair. These rows store or read something else there: st17 `func_80108668` and `func_80109A58` (+ the scene base
across calls), and the `Stg_actor_variant_init` family x4 (408 B, also D16 at +0x350). 8 of the 12 matching rows also hold a D16 store,
so this group alone unlocks 4 (1,672 B). Risk: layout, as row 1.

**5. A FUNCTIONAL comment that names the scheduler (D10).** Each of these 17 bodies (14 at the census, plus the 820 B family since m7-bytepair1) holds, besides the comment, only devices that
a FAKEMATCH class already allows, and none of the excluded casts (each body was read for them, not only linted). The device is D7 (an early pointer, e.g. st0b `func_801028E8`, st14 `func_801023E4`), `addr-across-call` (st17
`func_80108040` / `func_80109334`) or `frame-pad` (st06 `func_80114988`, `pad[4]`). The only finding left is D10. It fires on the
FUNCTIONAL comment, which explains the device by "saved register" or "the scheduler". The FAKEMATCH rule says "body unchanged", and the
marker does not accept D10, so m7-fakematch3 kept all of them. A ruling that the marker's one-line text replaces the old comment
would unlock all 17, each still needing a site check: st06 `func_80114988`'s `pad[4]` has no sibling (stagesingle1 calls it a
private pad) and it reads the halfwords at 0x44 as an `SVECTOR`; st0e `func_8010645C` reads `s16` at 0x2E, the upper half of the
`u32` `f2C` (a narrower read, not an excluded form); st17 `func_8010B458` has an older unclassified hard row. All 17 have functests.
Style only. The census first put 19 rows here; 5 moved out because they hold an excluded cast: st00 `func_801164A8` (group 1) and
st06 `func_80105D20` plus the st0e/st13/st14 820 B family (group 2;
the family came back after m7-bytepair1's macro rewrite, so 17 rows now; it unlocks with question A only together with one of the
+0x32 answers (a)-(c) in group 2).

**6. Unset locals.** st05 `func_80101420` and st0d `func_8010BB48` pass a stack word that is never written (`PS1_RESIDUE`) to a
callee that reads it. The value depends on what an earlier call left there. This is real UB, and the PC build models it only through
`PS1_RESIDUE`. No ruling is advised. 5 more rows (3,808 B, e.g. main `func_8001DA8C`) name the form, and none of them match.

**7. Identical arms (D12).** `if (c) A else A`: st09 `func_8010F780`, st13 `func_801102D4`, st1a `func_8010F9A8` (264 B family; two
have no functest). The arms keep a reload boundary. Style only: a FAKEMATCH candidate. Two more rows hold D12 next to a UB form
(shl_0a `func_800D8A88`, st09 `func_801131FC`), and st06 `func_8011D4AC` does not match.

**8. In-loop temp (Frame R3, 11-11).** main `Stage_idx_break_cell_step` recomputes `roff = rec * 12` inside the loop. Style only.

**9. Unused local (swfix fakematch6fix question).** st0c `Stg_entry_setup` (464 B) matches with and without its never-used local
`entry`. Its other devices are the allowed F354 pointer and a D10 comment. It is the only FUNCTIONAL row that holds D5 plus allowed
devices alone. The three other D5 rows are sibling pads under `frame-pad` (group 5), and st02 `func_80105AB8` also writes a `MATRIX`
by words (group 1). Either answer (drop the local, or accept D5 under the marker) unlocks 1 row. Style only.

**10. Bound overrun.** support `func_801D9388` indexes `D_801DC212[0x44]` into the next object, `D_801DC29A`. Declaring the two as one
record would be the honest form (struct work, not a ruling). Real UB as written.

**11. Cancelling pair (D2).** st05 `func_80110214` matches only with `countdown++; countdown--;` (12 lines without it). Style only.

**12. Narrowing locals.** st06 `Stg_linked_slot_create(StgRec *owner, s32 slot_index, s32 slot_kind)` takes word parameters,
as its callers pass. The device is in the body: it copies them into locals `s16 index` and `u8 kind` before the `func_80031418`
call, so the index is sign-extended from 16 bits before it indexes `D_8012BAAC` and shifts the mask `D_8012BAA0`, and the kind is
cut to 8 bits before it lands in the `u8` field `f03`. The body builds byte-identical, so these conversions are the original's own
instructions: the C does what the original does for every input, on the PS1 and on the PC build. With `s32 index` the body is 38
lines off, with a wider `kind` 4. The 11-04 refusal stands as recorded (the comment: "narrow param vs word callers"); what it
refuses is the form, a narrowing hidden in local copies where the original may have had narrow parameters, not a change of meaning.
The one caller (`Stg_step_city_hall_linked_slots`) passes indices 3..6. Risk: none to behaviour, so the kind is style (the census first had it as
"meaning", from a misreading of the form as a narrow prototype). It has no functest, which FAKEMATCH and the PC build's equivalence
both need first. Decision to ask: are local copies that reproduce the original's own narrowing plain C (MATCHING), or a FAKEMATCH
class `narrow-local`?

**13. Local union.** shl_09 `Shl09_spawn_forward_effect` builds a 16.16 value through a word/halfword union (refused 11-09). GNU C
defines union punning, so this is milder than the casts, but it is still a layout device. It has no functest.

**14. Pair copy.** main `Table_copy_row8` copies a record through two locals to steer registers (11-02). Style only.

## The questions already put to the user

- **Q1** (farmhits retry32a): main `func_80012A5C`, 360 B. Its new body on farmhits is 5 lines. It fails `make check` only because
  the format literal lands ahead of the `Debug_exception_name_table` blob, which is still-asm `Debug_draw_crash_screen`'s `names[16]` initializer. Option (a)
  splits the blob (tooling plus `INCLUDE_RODATA`). Option (b) waits for `Debug_draw_crash_screen`, which measures 201 lines today.
- **Q2**: main `Pool_reset_actor_pools`, 680 B (116 lines as written here). The swfix23 probe matches with the seven pools typed as record
  arrays and the eight counters declared `[]`. The counters are scalars in `game_80031618.c`, so the probe needs an `xdecl_exceptions`
  entry and about 8 files of struct work. It is one function, and the probe is not on master.
- **Q3**: main `Screen_curtain_draw` (324 B) and `Start_status_strip_draw` (540 B) reload a global before each use. Only `volatile` reproduces the
  reload, and `volatile` is already an allowed FAKEMATCH class, yet the best is 47 and 89 lines. No ruling makes either match today,
  so the honest answer is to close the class until a form appears.
- **Q4/Q5**: st00 `func_80112568` (scalar extern, 26 lines) and st02 `func_80103704` (unprototyped args, 2 lines as written). Both
  forms are UB, and neither function matches.
- No other report since 11-16 (`m7-retry3*`, `m7-fakematch*` in every lane) holds an open question.

## Method and limits

- The census is in lane4's scratchpad, not committed: `tools/functriage.py --measure --since 2026-11-10 --families`, plus a grouping
  script that reads devicelint's UB walk and a by-hand map of the 98 matching rows to their hard rows. Every FUNCTIONAL row was
  measured, not a sample.
- "Match now" uses the FUNCTIONAL body as written. A group whose form a body no longer holds (an earlier attempt matched with it, and
  the committed body is a cleaner near-miss) counts 0 here, even when its hard row says it once matched.
- Devicelint's UB walk misses casts through a raw `u8 *` local and casts of an array (`*(u16 *)Game_stage`). Those rows were sorted
  by their hard rows, and every body in the style groups was read for the excluded casts (m7-rulingcensus1fix: 5 rows moved from
  the D10 group to groups 1 and 2).
