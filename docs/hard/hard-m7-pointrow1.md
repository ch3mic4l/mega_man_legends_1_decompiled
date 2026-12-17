# st19 St19_step_point_fx_then_flag (440 B) and st1d St1d_step_burst_then_fade (520 B): two row calculations (m7-pointrow1)

Trial 2 of `docs/hard/tail-census.md` ("### 2. Recover two row calculations without narrowing the slot"; pool F218, F238).
Project compiler and flags (gate D1). A scratch driver swaps the function's body per variant and runs either
`tools/diff.py FUNC --nonmatching --by-name` (a scratch `-DNON_MATCHING` compile of the whole file) or, in **plain** mode, puts the
body in place of the `#ifdef NON_MATCHING ... INCLUDE_ASM ... #endif` block, runs `ninja` and `tools/diff.py FUNC` on the linked
build. Scratch only; every run is an MJS job.

Read first, not repeated: `hard-m7-st1dburstshape1.md` (st1d forms 00base .. 73brkst, two permuter runs; it left 01fm40 at "8 lines"),
`hard-m7-nearretry3.md` row 13 (commit `40f723eac9`, the C4 revert), `hard-m7-st19shape1.md` (St19_step_aim_release_child only; no
overlap with these two bodies), the st19 sibling `St19_emit_point_fx_until_flag_52` (narrow `u8 i`, signed `s16 timer`, the table
index re-read).

## Finding: the `--nonmatching` counts were not code differences

The 8 lines st1dburstshape1 reported for 01fm40 and the 10 lines below for the st19 u8-row forms come from the scratch
`-DNON_MATCHING` compile, not from the function's code: put in as plain C and linked, both bodies are byte-identical (plain trials
below; for st1d also `make check` green at b8390f188c, commit gate MJS 261217-115346-41206c). The scratch compile builds every other
FUNCTIONAL body of the file too, so section-relative relocations (the st1d jump table in `.rodata`; the st19 copy source, which the
C names as `D_80117B84` + 2 and the target as the symbol `D_80117B86`) print differently while the linked words are the same. Use a
plain linked build to judge a near-match of a function with a jump table or a split table symbol.

## Trials

Rev f0ead29afb (Step 0 merge 99d0c14793 + claim row) unless stated.

| # | Unit | Form | Mode | Result | MJS |
| --- | --- | --- | --- | --- | --- |
| 1 | both | first submit | - | failed before any trial: the plain job route had no expected objects (`make expected` added from then on) | 261217-112738-4d1ebc |
| a | st19 | BASE FUNCTIONAL body (`u8 slot`, `*(u8 *)&f360`, byte-pointer `Bytes8` copy) | nonmatching | 29 lines, 412 / 440 B | 261217-114028-40953b |
| a | st1d | BASE FUNCTIONAL body (01fm40) | nonmatching | 8 lines, 520 B | same |
| b | st1d | the same body, plain | plain | **MATCH** | same |
| b | st19 | typed work view at +0x2E8 (`PointEffectWork`: offset, s16 countdown, `u8 selector` + `u8 selector_hi`, sound byte), `u32 slot`, signed `s16 countdown` local (the sibling's timer), row read `[selector & 7].slot`, then a separate `u8 position_row = selector & 7` for the offset copy (the second row computation) | nonmatching | 10 lines, 440 B | same |
| c | st19 | as b, the halfword owner kept (`s16 selector`), the low byte taken at each read `(u8)selector` | nonmatching | 10 lines, 440 B | same |
| d | st19 | as c, the wide form: `selector & 7` with no byte extract | nonmatching | 19 lines, 444 / 440 B | same |
| e | st19 | as d, `u16 selector` | nonmatching | 19 lines, 444 / 440 B | same |
| f | st19 | as d, `(selector & 0xFF) & 7` | nonmatching | 19 lines, 444 / 440 B | same |
| g | st19 | as c, the byte read from StgRec's own halfword `(u8)r->f360` | nonmatching | 10 lines, 440 B | same |
| b | st19 | b plain | plain | **MATCH** | 261217-115203-0e81e5 |
| c | st19 | c plain | plain | **MATCH** | same |
| g | st19 | g plain | plain | **MATCH** | same |
| b | st1d | b plain (rerun) | plain | MATCH | same |

Wide forms with `--nonmatching` (d/e/f, st19): the selector is not narrowed to a byte before `& 7`, which makes the body 4 B longer
than the target (444 / 440 B). The slot itself never needs narrowing: `u32 slot` matches (the BASE `u8 slot` was 412 B).

Trial 3, rev b8390f188c, plain linked builds only (MJS 261217-115914-acc126):

| # | Unit | Form | Mode | Result |
| --- | --- | --- | --- | --- |
| h | st19 | as g with no work view (StgRec fields `r->f30C`, `r->f35E`, `r->f36A`) | plain | 20 lines, 424 / 440 B |
| i | st19 | g with the wide row: `u32 position_row` | plain | 13 lines, 428 / 440 B |
| j | st19 | g with `s32 position_row` | plain | 13 lines, 428 / 440 B |
| k | st19 | g with no row local: the second row index read again, `D_80117B84[(u8)r->f360 & 7].offset` | plain | 13 lines, 428 / 440 B |
| l | st1d | the 01fm40 body with `u32 row_index` | plain | 24 lines, 508 / 520 B |
| m | st1d | `s32 row_index` | plain | 24 lines, 508 / 520 B |
| n | st1d | no row local, the index read again | plain | 24 lines, 508 / 520 B |

Every wide row form (i to n) is 12 B shorter in both functions. The target computes the row twice, and the second computation
goes through a byte-narrowed copy (the `u8` local). With a wide local, or with the expression read again, cc1 reuses the first
`& 7` value as a common subexpression and drops those three instructions. The driver logged only the size and line counts, not
the first changed word: the 12 B is the measured fact, and "the narrowing step" is a reading of it, not a dump.
In both functions only the register-only `u8` copy keeps two row computations, so the census's "without narrowing the slot" holds
for the **slot** (`u32 slot` matches in st19, and st1d's slot was already wide). The **row** copy must stay a `u8`. Both land
as FAKEMATCH(narrow-latch) under P-Q1 (range 0..7, never loaded or stored as a byte), with functest rows at the extremes.

## Outcome

- st1d `St1d_step_burst_then_fade`: FAKEMATCH(narrow-latch), body unchanged (b8390f188c). This reapplies 40f723eac9, which was
  reverted only for the C4 branch clash. Functest rows: selectors 0 (from 0x08) and 7, point slots 10, 11, 255.
- st19 `St19_step_point_fx_then_flag`: FAKEMATCH(narrow-latch), form c: the typed work view `PointEffectWork` at +0x2E8, the
  halfword owner `selector` read as its low byte at each read (the census's "keep the actual halfword owner"), signed `s16`
  countdown local (the sibling's timer), `u32 slot`, and the 10-byte `PointEffectRow` table. The copy is 8 bytes (`StgPos`), as in
  the asm. Commit a97a7085e3. Functest rows: rows 0 (from 0x08) and 7 (from 0xFF), point slots 0, 10, 11, 255, each with a free
  pool, and a full pool (the failed allocation). The end transition (countdown 0, gauge test) is covered by the existing cases.
  The high byte at 0x361 stays noise, and the compared record range shows that it survives.
- Sanitizer fix (6fb0919c5f): pc-san-test at 547375ef9d (MJS 261217-124857-c434a3) failed on the st19 row for point slot 11:
  `r->f180[slot]` indexes an 11-entry array, and UBSan's index-bounds check stops at 11. The body now reads the point by address,
  `PS1_P(SVECTOR, PS1_A(r) + slot * sizeof(SVECTOR) + 0x180u)`, the form St1d_step_burst_then_fade already uses (tagged PS1-layout).
  The PS1 bytes are unchanged: `make check` at 6fb0919c5f (commit gate MJS 261217-132812-42e048).
- Re-promotion (df75af86d5, then the next commit): `tools/fakematch.py --check` allows no body edit after a promotion, so the
  point-read change of 6fb0919c5f was a finding at the tip gate (MJS 261217-132919-3ad9e0). The function went back under
  `NON_MATCHING` for one commit (df75af86d5) and was promoted again with the body unchanged. The same commit gives the `u8`
  row local and the `s16` countdown local their comments: formlint measured `u8 -> u32`/`s32` 12 B shorter and `s16 -> s32`
  4 B shorter, and it requires a comment on each NEEDED local.
