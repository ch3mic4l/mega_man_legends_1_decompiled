# m7-union1: word accesses over halfword pairs (the 65 `refused-form:word-over-halfwords` rows)

Survey of the 65 FUNCTIONAL rows of `functriage3.tsv` (farmhits) whose blocker class is `refused-form:word-over-halfwords`, after the user's
2026-11-18 ruling (d) (MojiSlot +0xB8: a union `pad` of `h.hB8` / `h.hBA` and one `u32 w`, m7-rulings3). First measured on decomp
0cc39a3c6 (m7-union1); **corrected by m7-union1fix** (decomp a0236a907, review `m7-union1-r1-review.md`): branch exclusions applied, every
remaining row re-measured **linked**, and the store groups S1/S2 measured with the union **declared in the record type** itself.

## Method (m7-union1fix)

- **Exclusions.** Each row checked against `git diff master...B` for farmhits, lane3, lane4 (1ef7b3bad), lane6 (6973140d9) and swfix: a row
  is excluded when a hunk of that diff falls inside the function's span (its comment, wrapper and body) at the merge base. 13 rows are
  excluded (table below); they stay in the inventory and out of every total.
- **Baseline, cast as written.** `tools/functriage.py --only ... --inplace`: the FUNCTIONAL body compiled into the PS1 build in place of
  its wrapper, `ninja -k 0`, `tools/diff.py` against the linked ELF (relocations resolved by address), the file restored. Where the body
  did not compile in the PS1 build, a one-line scratch declaration made it compile: st05 `D_800C1BA0` (declared only under
  `NON_MATCHING`) for `func_8012BD2C` / `func_8012BF74`, st0c `Stg_effect_bind_pos` aliased to `func_80047148` (its `jal` target) for
  `func_801083C4`. A row whose in-place size differs fails only the disc packing step (`build_arc`: the chunk is not resized); its ELF
  links and the diff is real.
- **Declared-type union (S1, S2).** In scratch, a copy of `include/ovl/stgrec.h` whose `StgRec` field macros hold the unions themselves,
  `union { struct { u16 f15C; u16 f15E; } h; u32 w; } u15C;` and likewise at +0x08 (`b`: f08 f09 state f0B, `h`: h08 h0A, `w`), +0x0C,
  +0x44, +0x48, +0x64, +0x70, +0x90 / +0x94 (`s32` with `h.lo`/`h.hi`), +0xC8, +0x320 (`SVECTOR` / `w[2]`), +0x354 (`StgPos` / `w[2]`),
  +0x35C, +0x360, +0x368, +0x36C, +0x378 and +0x384 (`b` bytes, `h.h384`/`h.h386`, `w`); `STG_SET_SCALEZ_COLOUR` became
  `(rec)->u15C.w = ...`; offsets asserted with `STATIC_ASSERT`, `sizeof(StgRec)` unchanged (0x574). The 18 files of the rows included
  it and every `StgRec` field access in them was renamed to its union path (other records' fields left as they were, by the compiler's
  errors); st0b's own `StgMultipartActor` got the same +0x08/+0x0C unions (`func_801048FC`'s declared record). In each row body the
  word access of its group became the member: `obj->u15C.w = 0x200`, `shot->uC8.w = 0`, `rec->u384.w = 0`, `obj->u384.h.h384 = 0`,
  `PS1_P(StgRec, sub->comp)->u08.w = 0`, `rec->u90.h.lo = rec->pos.x`, `actor->u35C.w = 0`, `actor->u354.w[1] = 0`,
  `rec->u320.w[0] = 0`, ... (no outside union type, no cast at those sites). Then the same in-place linked measurement. All reverted;
  `git status` clean.

## Excluded rows (13; open on a lane branch)

| # | unit | function | B | branch | commits |
| ---: | --- | --- | ---: | --- | --- |
| 14 | st03 | `func_8010E5C8` | 256 | lane4 | eaef17f67, de1d5a6bb |
| 18 | st05 | `func_80117380` | 272 | lane6 | eaa4bdbe7 (pair macros) |
| 23 | st06 | `func_80115BAC` | 256 | lane4 | eaef17f67 (typed leash initializer), de1d5a6bb (renamed) |
| 24 | st08 | `func_80107C70` | 256 | lane4 | eaef17f67, de1d5a6bb |
| 30 | st0a | `func_8010B938` | 256 | lane4 | eaef17f67, de1d5a6bb |
| 35 | st0b | `func_8010AE94` | 260 | lane4 | e55518f07, de1d5a6bb |
| 38 | st0c | `func_801088B8` | 256 | lane4 | eaef17f67, de1d5a6bb |
| 40 | st0e | `func_80106380` | 220 | lane6 | 77a99fdfe, 20b5d5dea |
| 41 | st0e | `func_8010645C` | 268 | lane6 | 5af531604, d2a95af4c, 5387553c4 (typed `pos2.y` read), 686f11016 (FAKEMATCH D7) |
| 42 | st12 | `func_80105308` | 256 | lane4 | eaef17f67, de1d5a6bb |
| 45 | st14 | `Stg_actor_variant_init` | 408 | lane6 | 88871376f (pair macros) |
| 48 | st19 | `func_801039B8` | 388 | lane6 | 6f0acce7c (pair macros) |
| 56 | st1b | `func_80107334` | 256 | lane4 | eaef17f67, de1d5a6bb |

13 rows, 3,608 B (lane4 8 rows, 2,052 B; lane6 5 rows, 1,556 B). The whole S3 group (StgPos copy to +0x364, 6 rows) is lane4's.
`main func_80061C50`, skipped in m7-union1 as "lane4 has it open", is in no branch diff: measured below.

## S1 and S2: declared-type union, linked

"Cast" = the FUNCTIONAL body as written (baseline); "union" = the same body with the group's word access through the declared union
member. Honest union = whether the game treats the stored pair as one word elsewhere **in the same record kind**. The counts are distinct
instructions: each load/store at that offset from a non-`sp` base, counted once per overlay and instruction address (the split
writes some functions to two `.s` files, e.g. st05 `0x8010BC30` in both `nonmatchings/func_8010BBFC.s` and
`nonmatchings/text_8010AECC/func_8010BBFC.s`; the m7-union1fix figures counted text occurrences, about twice these; corrected
m7-union1fix2). The verdict column counts **the row's own overlay** (its kind; an overlay may still hold several kinds at that
offset, so a "mixed" there is an upper bound); figures over all overlays (st*, shl*) are named as such. Main is named where checked.

| group | unit | function | B | word access | cast | union | honest union? |
| --- | --- | --- | ---: | --- | --- | --- | --- |
| S1 | st05 | `func_8010BBFC` | 272 | +0x15C = 0x200, then f15E | MATCH | MATCH | no (below) |
| S1 | st09 | `Stg_actor_variant_init` | 408 | +0x15C = 0x100 | MATCH | MATCH | no |
| S1 | st0e | `Stg_actor_variant_init` | 408 | +0x15C = 0x100 | MATCH | MATCH | no |
| S1 | st13 | `Stg_actor_variant_init` | 408 | +0x15C = 0x100 | MATCH | MATCH | no |
| S1 | st1a | `func_8010FDE0` | 504 | +0x15C = 0x42100200 | MATCH | MATCH | no |
| S1 | st1d | `func_80100720` | 512 | `STG_SET_SCALEZ_COLOUR` (0x200, 0) | MATCH | MATCH | no |
| S1 | st1d | `func_8010ADCC` | 324 | `STG_SET_SCALEZ_COLOUR` (0x1000, 0) | MATCH | MATCH | no |
| S1 | st1d | `func_8010D27C` | 424 | +0x15C = 0x180 | MATCH | MATCH | no |
| S2 | shl_05 | `Shl05_initialize_shot` | 616 | +0xC8 = 0 over padC8[2], fCA, padCB | MATCH | MATCH | no evidence of a pair: in shl_05 this row's `sw` is the only access at 0xC8..0xCB (a word in this kind); the 132 `lbu` of fCA are st09/st0e/st13/st14/st1d |
| S2 | st00 | `func_8010648C` | 248 | +0x384 four bytes = 0 | MATCH | MATCH | no evidence of a pair: in st00 this row's `sw` is the only access at 0x384..0x387 (all overlays: 282 byte accesses, 2 `lw` / 2 `sw`) |
| S2 | st04 | `func_801067A8` | 368 | +0x384 / +0x386 halfwords = 0 (`STG_SET_BYTE_PAIR`) | 6 lines | **MATCH** | per kind: st04 uses 0x384/0x386 as halfwords (7 `lhu` / 3 `sh`, no byte or word access) |
| S2 | st05 | `Stg_init_actor_companion` | 1,152 | +0xA half, comp +0x8 word, comp +0xC = obj +0xC, +0x64 word | MATCH | MATCH | no: in st05 +0x64 is stored as a word (14 `sw`) but never loaded as one (0 `lw`; 25 halfword reads at +0x64, 21 at +0x66), the S1 pattern; +0x08 (4 `lw` / 14 `sw`) and +0x0C (16 `lw` / 35 `sw`) against 1,000+ byte accesses at 0x08..0x0F |
| S2 | st05 | `func_8012BD2C` | 584 | +0x48 = 0 | MATCH | MATCH | yes in this kind, as a word field, not a pair (R1 below) |
| S2 | st05 | `func_80121D68` | 628 | halfwords into s32 f90 / f94 | MATCH | MATCH | no: in st05 halfwords (`sh` 7/7/7 at 0x90/0x92/0x94, `lhu` 1/1/1) against 1 `lw` / 1 `sw` at 0x90 and 1 `sw` at 0x94 |
| S2 | st09 | `func_80105870` | 356 | +0x384 = 0x1000, StgWords35C +0x35C / +0x360 | MATCH | MATCH | mixed in st09: +0x35C 14 `lw` / 7 `sw` against 3 `sh` and 7 halfword accesses at 0x35E; +0x360 2 `sw` / 1 `swr` against 4 halfword accesses; +0x384 1 `lw` / 1 `sw` against 47 byte and 5 halfword accesses at 0x384..0x387 |
| S2 | st0b | `func_801045F8` | 772 | +0x64, +0x44, +0x48 words, +0xA half x2 | MATCH | MATCH | no (pairs of fields cleared together): in st0b +0x64 3 `lw` / 6 `sw` against 19 halfword accesses (none at 0x66); +0x44 1 `lw` / 2 `sw` against 87 at 0x44 and 42 at 0x46; +0x48 2 `lw` / 3 `sw` against 42 at 0x48 and 3 at 0x4A |
| S2 | st0b | `func_801048FC` | 2,076 | `StgMultipartActor` +0xA half | 4 lines | 4 lines | no: its own record type (counts at 0x08 in st0b mix kinds: 19 `lw` / 21 `sw` against 125 halfword and 723 byte accesses at 0x08..0x0B) |
| S2 | st0c | `func_801083C4` | 260 | +0x08, +0x0C words = 0 | 6 lines | 6 lines | no (byte fields): in st0c +0x08 2 `lw` / 3 `sw` against 359 byte and 40 halfword accesses at 0x08..0x0B; +0x0C 1 `lw` / 8 `sw` against 117 byte accesses at 0x0C..0x0F |
| S2 | st1a | `Stg_actor_init` | 300 | +0x358, +0x35C, +0x368, +0x36C, +0x378 words | 24 lines, 292/300 B | 24 lines | no: in st1a +0x378 is a word field (4 `lw` / 4 `sw`, no halfword access in st1a; the halfword users of +0x378 are the st0e and st19 countdowns, another kind); +0x368 mostly a word (5 `lw` / 3 `sw`, 1 `lhu`); +0x358, +0x35C, +0x36C mixed in st1a (+0x35C 7 `lw` / 4 `sw` against 14 halfword reads and 15 `sh`) |
| S2 | st1c | `func_80102E3C` | 276 | f70..f73 = 0 (`STG_SET_BYTE_QUAD`), +0x15C | 19 lines, 304/276 B | 19 lines | no evidence of a pair: in st1c this row's `sw` at 0x70 is the only access at 0x70..0x73 |
| S2 | st1d | `func_80113238` | 1,080 | +0x320 (SVECTOR f320 vx/vy) = 0, as `grp + 0x18` | MATCH | **1 line** | no: in st1d +0x320 is only ever a word (3 `lw` / 1 `sw`, no halfword access in st1d): the whole-SVECTOR copies are the struct view |

- **S1: 8 rows, 3,260 B; cast 8 MATCH, union 8 MATCH. Not an honest union:** the word at +0x15C is only ever stored (321 distinct
  overlay `sw` and 1 in main; no word load at +0x15C in any overlay or in main); its halves are read alone: f15E as the colour
  (36 `lh` + 55 `lhu` at +0x15E in the overlays, 2 `lh` in main), the scale z in main (3 `lh` / 1 `lhu` at 0x15C), and 25 overlay
  `sh` store +0x15C alone. This holds in each row's overlay (no `lw` at +0x15C anywhere), so the aggregate is also the per-kind answer. Two fields stored together, so the existing pair macro `STG_SET_SCALEZ_COLOUR` is the form, and the
  2026-11-04 refusal of a +0x15C union stands on the evidence too.
- **S2: 13 rows, 8,716 B; cast 8 MATCH, union 8 MATCH, not the same 8.** The declared union changes the code in two rows:
  - st04 `func_801067A8`: the cast form (`STG_SET_BYTE_PAIR(obj->pad384[0], obj->f385, 0, 0)`, a `*(u16 *)&` of a byte-array element)
    schedules the two `sh zero` stores at +0x384/+0x386 two slots later than the original (6 lines); with the declared-union
    header, `obj->u384.h.h384 = 0` / `h.h386 = 0` puts them where the original has them: MATCH. The MATCH is for that **combined
    variant**: the trial also changed this file's other `StgRec` accesses to their union paths and the `STG_SET_SCALEZ_COLOUR`
    expansion the function also calls (`src/ovl/st04/text_801061D8.c:448`). That the two +0x384/+0x386 stores alone move the
    schedule is a hypothesis, not measured (an st04-only halfword variant with the rest held fixed was not built). **Found work:** st04 keeps halfwords at 0x384/0x386 (the header's own
    comment), so a st04 kind view with two `u16` fields there (no union needed) may make this 368 B function MATCHING (that variant would also test the hypothesis); its other stores
    are the allowed pair macros.
  - st1d `func_80113238`: the original stores through the group base, `sw zero,0x18(s2)`; `rec->u320.w[0]` stores `0x320(s0)` from the
    record (1 line). Only a typed view of the +0x308 group record (its SVECTOR at +0x18) could keep the base register.
- So the m7-union1 claim "a union member emits the same RTL as the cast" holds for 19 of the 21 rows only: cc1 2.7.2 has no type-based
  aliasing, but a store through a member of the declared record is not always the same memory reference as a store through a cast
  pointer (st04), and the base register follows the expression (st1d).

## R1: the recommendation is withdrawn

m7-union1 asked to extend ruling (d) to "StgRec per-kind word reads" (st05 +0x48, st0e/st1a +0x2E). Corrected:
- **st0e / st1a +0x2E** is `StgMove.pos2.y` (`include/ovl/stgrec.h:888`), the named halfword of an existing member; no union is needed.
  st0e `func_8010645C` is lane6's (5387553c4 reads it as `((StgMove *)rec)->pos2.y`, linked MATCH; 686f11016 FAKEMATCH D7). st1a
  `func_80116C10` reads `*(s16 *)((u8 *)r + 0x2E)` next to `m->pos = m->pos2` through the same StgMove view; linked in place it builds
  MATCH, and its FUNCTIONAL note names one device, D7 (a pointer local across a call). **Found work:** the same change as lane6's
  st0e fix (`m->pos2.y`) may make it a FAKEMATCH(D7) like `func_8010645C`; its +0x4F4 flag word (`= 0`, `|= 1`, `|= 4`) is a word field
  inside StgRec's unnamed tail, not a pair.
- **st05 +0x48** in the kind of `func_8012BD2C` / `func_8012BF74` (the sequence object with table row f0E and entry index f0F) is a
  **32-bit timer counter**: cleared as one word in state 3 (`src/ovl/st05/text_8012BD2C.c:918`), incremented while f0D is 0 and
  decremented on the f0D multiple-of-7 path (`:978`), compared unsigned with `D_801379E4[idx].limit[D_800C1BA0[idx].count]` (`:1021`).
  Every access to +0x48 in this file is a word, in this kind and in the file's other kinds (`:918`, `:978`, `:1021`; the `W48` macro at `:807`, `:1288`), and the file's own effect
  records already declare `u32 f48` (`:767`, `:794`); no halfword consumer of +0x48 was found for this kind. Its honest form is a
  `u32` field of a st05 kind record, not a union over StgRec's s16 f48/f4A. Both rows build MATCH linked (with the `D_800C1BA0`
  declaration) and both keep D8 (the `D_800C1BA0` view 8 bytes into a Row16 element), which no retype removes.
- **st05 `func_801220E8` +0x44** is the one row where the game writes two halfwords separately (`f44` from `rsin`, `f46 = -0x1000`) and
  tests them as one word (`*(s32 *)((u8 *)rec + 0x44) != 0 || rec->f48 != 0`): a (d)-shaped read. Linked in place it builds MATCH (the
  unlinked m7-union1 figure, 18 lines, was relocation names), but its FUNCTIONAL note also names the StgPos32/StgPos views over
  +0x2C..+0x43 and the halfword stores into s32 f90/f94; a union at +0x44 alone would not promote it. No ruling is asked for now.

## Main and logo (7 + 1 rows; linked in place)

| function | B | access | linked in place | why it stays FUNCTIONAL |
| --- | ---: | --- | --- | --- |
| `func_800133D8` | 64 | word store 0 over `TaskRec` +0 (state, sub, two pad bytes) | 8 lines, 52/64 B | D1 per-symbol `absolute_externs` for `Title_task_rec` (user question, retry25c); a constant word over four fields. No read, no union. |
| `func_80027BE0` | 436 | scratchpad 0xE0/0xE4 word reads, the cursor steps | 49 lines | the three record cursors and the bias reload (retry26a); not the cast. |
| `func_80035508` | 232 | two word stores 0 at near-object +0xBC/+0xC0 (the SVECTOR `gte_ldv0` reads) | MATCH | the frame pad `sxy[1]` (no same-file sibling, 10-25 rule). The objects are foreign records reached by raw offset. |
| `func_8003AD14` | 1,068 | halfword stores into the STAGE_IDX scratchpad table | 50 lines | register allocation (regperm3); not the cast. |
| `func_800477A0` | 1,064 | word stores over a MATRIX at rec+0x18, padding included | 72 lines | MATRIX padding (refused 11-10). |
| `func_80061C50` | 444 | POLY_FT4 packet words (tag, rgb+code) | 94 lines | the packet pointer kept in a register advanced by 0x28 (its FUNCTIONAL note); not the cast. |
| `Player_post_request` | 104 | word store at rec+8, byte store at +0 | 5 lines | the byte store's own `lui` (CSE, cgen1b); not the cast. |
| logo `func_80011DA8` | 480 | word stores over the logo state record's byte fields | 59 lines | the miss. |

No main record is read as a word over a halfword pair in these functions, so no main retype.

## Overlay groups, corrected (44 measured rows; linked in place, cast as written)

| group | rows (excluded) | bytes | linked MATCH | union measured | notes |
| --- | --- | ---: | --- | --- | --- |
| R1 per-kind word reads | 3 (1: st0e `func_8010645C`) | 1,548 | 3 (`8012BF74`, `801220E8`, st1a `80116C10`) | no | recommendation withdrawn (above) |
| R2 local / group word reads | 6 | 4,112 | 5 (`8011602C`, st09 `80107334`, `80107AF0`, `8010B988`, `80111C1C`); `801058E4` 25 lines | no | not union cases (local copies, raw group views) |
| S1 +0x15C word then f15E | 8 (3) | 3,260 | 8 | union 8 MATCH | not an honest union; pair macro |
| S2 constant words over fields | 13 (3) | 8,716 | 8 | union 8 MATCH (st04 gained in the combined variant, st1d lost) | per kind, no honest pair union: st05 +0x48 and st1a +0x378 are word fields; st04 0x384/0x386 halfword fields |
| S3 StgPos copy to +0x364 | 0 (6) | 0 | — | — | all six are lane4's |
| S4 MATRIX words | 3 | 1,100 | 2 (st00 `801164A8`, st02 `80105AB8`); st1a `80121ED4` 22 lines | no | MATRIX padding (refused 11-10) |
| S5 other records / globals | 3 | 2,372 | 2 (st17 `80106B70`, `8010702C`); st1a `80103ECC` 46 lines | no | — |
| X not the cast | 8 | 8,692 | 0 (watch x5 105 lines each, F272 145 x2, st0b `80105DF4` 23) | no | the misses themselves |
| **overlays** | **44 (13)** | **29,800** | **28** | | |

Totals over the 65 rows: 13 excluded (3,608 B); 52 measured linked (33,692 B): 29 build MATCH in place with the cast as written (main 1,
overlays 28), 23 do not. A union changes no row's tier by itself: every MATCH row keeps its cast device or another (D7, D8, D14, the
pair-macro territory), and the one row a declared union turns from 6 lines to MATCH (st04 `func_801067A8`) has a typed non-union form
to try first.
