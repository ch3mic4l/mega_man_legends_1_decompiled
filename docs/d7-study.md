# D7 study: a pointer local held across a call

Task m7-repromote3 r1 (2026-10-26). Scope: the D7 rows of `docs/hard/hard-m7-devsweep2.md` (97 table rows; repromote2 counted
them as "80" in `docs/claims.md`). No conversion and no settings change: this is a measurement and a question for the user.

## What D7 is

The original keeps an address (`arg0 + K`, `&arg0->sub`, a table row, a parent's sub-record) in a callee-saved register across a
call, for one later use. Our matching form keeps the address in a pointer local. The "plain" form re-derives the address at the
use site, and cc1 then compiles it +4 to +16 B longer, with 2 to 29 differing lines.

## Groups

| Group | What the pointer is | Call it crosses | Rows |
|---|---|---|---|
| A | `u8 *sub = (u8 *)arg0 + K` (K = 0xCC, 0x348, 0x4E0, ...) | the stage object's init/spawn helper or `rand()` | 17 |
| B | `StgSub *sub / *s2 = &arg0->sub` | an `Stg_*` helper or sound/effect call | 13 |
| C | `u32 *p = &arg0->f2C`, `word_2c = &obj->f2C` (`Stg_obj_init_child`) | the child-spawn call | 7 |
| D | table row `u8 *row = D_xxxxxxxx[0]` (the st1c twin family) or a row chosen by `rand()` | `rand()` / the row loader | about 14 |
| E | `PL_WORK *pl` plus a `u8 *p2c` into it | player helpers | 3 |
| F | `u8 *p` / `u8 *cnt = (u8 *)arg0 + K` | counter helpers | 4 |
| G | a parent's sub-record address, `saved = &parent->f2C8` | the parent lookup call | few (counted inside H) |
| H | misc (`u16 *flags = &arg0->f440`, `StepWork *w`, `StgMove *m`, ...) | various | about 39 (the rest) |

21 rows declare the pointer uninitialised and assign it later (`func_80120968`, `func_8010DB84`, `func_801161E0`,
`func_80102724`, `func_80104A80`, `func_80105228`, ... ); they fall in groups A, B and G by what the pointer is.

## Measured plain forms (one row per group; sources restored after each run)

| Group | Row | Plain form | Result |
|---|---|---|---|
| A, `+0xCC` (repromote2) | st09 `func_8011661C` | inlined | 2 differing lines |
| A, `+0x348` (repromote2) | st09 `func_8010BED8` (and 5 siblings) | inlined | 4 lines, 264 vs 268 B |
| A, `rec = (u8*)arg0+0x348` | st0e `func_80102724` | `*(s32*)(rec+8)` -> `*(s32*)((u8*)arg0+0x350)` | 19 lines, 392 vs 408 B |
| A, `s1 = (u8*)arg0+0x348` | st0e `func_80105228` | `*(s16*)(s1+0x30)` -> `*(s16*)((u8*)arg0+0x378)` | 11 lines, 188 vs 196 B |
| A, `temp_s1 = (u8*)r+0xCC` | st0e `func_8010645C` | `*(u32*)(temp_s1+0x20) \|= 2` -> `*(u32*)((u8*)r+0xEC) \|= 2` | 11 lines, 260 vs 268 B |
| B, `&arg0->sub` | st03 `func_8010641C` | `sub->flags \|= 1` -> `arg0->sub.flags \|= 1` | 16 lines, 224 vs 236 B |
| B, `&arg0->sub` | st09 `func_8010E94C` | same | 16 lines, 220 vs 232 B |
| B, `StgSub *s2` / PL_WORK (repromote2) | st05 `func_8010B438` | inlined | 11 lines, 376 vs 388 B |
| C, `word_2c = &obj->f2C` | st0e `Stg_obj_init_child` | `*word_2c = 0x1000` -> `obj->f2C = 0x1000` | 12 lines, 296 vs 308 B |
| D, table row | st03 `func_8010885C` (a) | row pointer inlined | 18 lines, 352 vs 364 B |
| D, table row | st03 `func_8010885C` (b) | row index `ri`, `D_80116F70[ri][rand()&0xF]` | 24 lines, 372 vs 364 B |
| G, parent sub-record | st06 `func_80120968` | `saved->f10` -> `parent->f2C8.f10` | 5 lines |

No plain form is byte-identical.

## Reading

- The original's code holds the address in a callee-saved register across the call. That is what a pointer local in the
  source produces, and the inlined form does not reproduce it. The simplest explanation is that Capcom's source had the
  named pointer (not proven: no other form was found either).
- The residue is cc1's CSE and register allocation of an address expression, not a `-G`, small-data or `-O` effect: the
  differing lines are the address arithmetic and the register choice, not `$gp`-relative loads. So a `-G` or per-file `opt`
  cut (the D1 tools in `config/compilers.yaml`) has no obvious lever here.
- Closest groups: A at 2 lines (`func_8011661C`, `func_80106898`, `func_8010405C`) and 4 lines (5 rows), about 8 rows. Everything
  else is 5 to 24 lines and +4 to +16 B.

## Question for the user (no change made)

1. Rule on the form: is a **named sub-record pointer local used for field access** (`StgSub *sub = &arg0->sub; ... sub->f`)
   MATCHING, not a D7 device? It is what the original most plausibly had, and it would take most of groups A, B and C
   back from FUNCTIONAL without any settings change. Rows where the pointer exists only to be kept across one call stay as
   D7 unless the user says otherwise.
2. A compiler-side experiment (a per-file `opt` flag affecting CSE across calls) is not worth a ruling: the measured
   residue is not near enough, and an untested flag would need a full `make check` per file. Ask again only if the
   user rules for (1) and a residue of the 2-line and 4-line rows remains.

## Outcome of the typed sub-record ruling (m7-d7conv1, 2026-10-26)

User ruling: a named, typed pointer to a sub-record with 2+ field accesses is MATCHING, also across a call; a raw `(u8 *)obj + K`
pointer must first become a typed sub-record; a pointer used once only to survive a call stays the D7 device. `tools/devicelint.py`
D7 now exempts a struct-pointer local reaching 2+ distinct fields across the function (`sub->f04 = sub->f04 + 1` is one field). Measured over all 97 FUNCTIONAL D7 rows (107 pointer
locals): none qualifies. Every pointer reaches exactly one field (a typed `StgSub` / `StgSubTail` / `StgSaved06` / `StepWork`
pointer has 0 or 1 `->` accesses, or is passed whole; a raw `u8 *` / `s8 *` / `u16 *` / `u32 *` pointer names one offset, a
read-modify-write of one field counting once), so typing the sub-record would not give 2 accesses. Pointers that do reach several
fields over several statements were never flagged by D7. All rows stay FUNCTIONAL, each annotated in `hard/hard-m7-devsweep2.md`.
