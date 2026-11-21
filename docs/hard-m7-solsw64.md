# m7-solsw64 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `3c6943086`. Result: **0 promoted / 7 fresh misses / 9 untried source forms**.
All 16 pool functions were measured and history-screened. The six st13 priority
functions were investigated first. All production sources, tiers, declarations,
symbols and existing fixtures remain unchanged. No new FUNCTIONAL body was added.
Conversion work ended before the 03:35 PST cutoff on 2026-11-04.

## Measurement method

The entry survey used `tools/diff.py FUNC --unit UNIT --nonmatching` after
`make expected`. Effective settings from `config/compilers.yaml` are -G32/-O2
for both assigned main files and -G0/-O2 for the overlays. No setting changed.
The first sandboxed compiler attempts emitted no assembly; the unchanged
configured pipeline worked outside that sandbox. Those setup failures are not
scores. An incorrect initial overlay unit prefix was also corrected before
the successful survey; st05's ambiguous function was explicitly unit-qualified.

Fresh trials compiled isolated scratch translation units through
`gprobe.compile_c` / `configure.cc_stages`: only the selected guarded C block
became plain C, with its declarations retained, and all other FUNCTIONAL blocks
remained ASM. `diff.diff_function` compared each object with its expected object
by symbol name. Each fresh form has a baseline in the same isolated mode.
Whole-unit NON_MATCHING and isolated figures are separate measurements; changes
in surrounding function offsets are not credited as instruction improvements.
Production source files were never edited. No permuter, farm test or local PC
test was run.

## Fresh misses

Figures are differing lines / score; compiled / expected bytes. Times are
approximate focused minutes, excluding shared scoring, history and checks.

| Function | Isolated baseline | Fresh form | Fresh result | Minutes |
| --- | --- | --- | --- | ---: |
| st13 `func_8010103C` | 0 / 0; 248/248, with D7 | Remove the held pointer; put the final flag update in each complete ground-handling arm, combining masks 4 and 2 on the restore path. | 23 / 1529; 240/248 | 1 |
| st13 `func_80103C20` | 0 / 0; 268/268, with D7 | Same complete ground-handling arms, preserving the saved f54 value and its final restoration. | 23 / 1533; 260/268 | 1 |
| st13 `func_8010405C` | 2 / 210; 168/168 | Reuse the consumed angle local for the later f56 value and its two arithmetic arms; no sub-record pointer. | 16 / 671; 160/168 | 1 |
| st13 `func_80100CA0` | 18 / 764; 304/316 | Existing `StgChase348` chase-array/result layout at f4E0, with result initialized to 1 and overwritten only in the call arm. Reverse the two local declarations as a second probe. | Both 21 / 1129; 300/316 | 3 |
| st13 `func_80103B44` | 21 / 1305; 212/220 | Duplicate the complete launch setup into both facing-result arms, keeping the direct countdown store. | 37 / 2390; 252/220 | 1 |
| shl_0d `func_800D8D08` | 45 / 443; 768/776 | Reuse the dead segment-offset local for the tail length, consume it in the high factor, then assign the tail segment offset. | 58 / 708; 768/776 | 1 |
| main `func_800477A0` | 72 / 3220; 1064/1064 | Reuse the consumed switch selector for each case's grey value; retain motion, matrix and call order. | 75 / 3235; 1064/1064 | 1 |

The ground and facing forms use the 2026-11-02 complete-arm duplication ruling.
No call or observable operation is moved across another. The angle, beam and
grey forms use the 2026-11-02 dead-local reuse ruling; no old value is read after
replacement. All seven remain unchanged FUNCTIONAL functions.

The chase form extends prior solsw44's joined-result probe with a default-value
assignment and a conditional overwrite. The existing layout has a real 16-byte
array passed without a cast and a following result word. `func_8003648C` delegates
to `func_800364B0`, whose chase accesses are within that array. This investigates
the 10-26 two-field rule without changing either callee or its prototype. The
previous joined-if/else form's 1-line miss was not replayed as a new result.

Earlier evidence read before these trials: `hard-m7-devsweep2.md`,
`hard-m7-stagefam1.md`, `hard-m7-stagefam2.md`, `hard-m7-stagerule1.md`,
`hard-m7-stageasm52.md`, `hard-m7-mainbig5.md`, `hard-m7-mainretry5.md`,
`hard-m7-maintwentieth1.md`, and prior solsw14/16/20/27/31/32/37/44/48 records.
The earlier result-store duplication and early-exit ground form in solsw48,
extended reaction/bearing view in solsw16, beam loop/cursor/width forms in
solsw14/27, and matrix-union forms in solsw37 were not repeated.

## Entry survey and remaining exclusions

These are whole-unit NON_MATCHING figures. Every row remains at the base source
revision. "Untried" means no fresh source form, not an unmeasured function.

| Unit / function | Lines / score; bytes | Result / disposition |
| --- | --- | --- |
| st13 `func_80102C7C` | 0 / 0; 244/244 | Untried: position self-stores are D2. Independent-store permission does not authorize them. Prior stagefam4, solsw22/48. |
| st13 `func_8010103C` | 1 / 5; 248/248 | Fresh miss above; one distinct flags field through the original held pointer. |
| st13 `func_80103C20` | 1 / 5; 268/268 | Fresh miss above; repeated flags accesses remain one distinct field. |
| st1d `func_80113238` | 3 / 15; 1080/1080 | Untried: carry-temp plus cancelling multiply/divide remain devices. Prior retry1a, solsw13/43. |
| st13 `func_8010405C` | 5 / 225; 168/168 | Fresh miss above; two target reads do not count as two fields. |
| main `func_8001DD88` | 15 / 1275; 56/56 | Untried: absolute stream addressing versus configured -G32 and overlapping-stream store order. No D1 approval for this function. Prior mainrule1, retry4a, solsw30/40. |
| shl_0d `func_800D8988` | 19 / 684; 212/228 | Untried: expressly refused one-field level pointer; no manufactured second use. Prior leftover1, solsw14/27/45. |
| st13 `func_80100CA0` | 19 / 769; 304/316 | Fresh chase/result miss above. |
| st13 `func_80103B44` | 21 / 1305; 212/220 | Fresh complete-arm miss above; no widened reaction/bearing view. |
| st05 `func_801188C0` | 24 / 1500; 788/784 | Untried: typed velocity, widened count and complete-count-arm forms already logged. Prior stagesingle1, solsw26/43. |
| shl_0d `func_800D8D08` | 45 / 443; 768/776 | Fresh local-reuse miss above. |
| main `Effect_draw_radial_lines` | 79 / 3785; 924/928 | Untried: radial record, index widths, phase accumulation and arithmetic reassociations already logged. Prior mainretry5, maintwentieth1, solsw19/37/45. |
| main `func_800477A0` | 88 / 3270; 1064/1064 | Fresh local-reuse miss above. |
| st0a `func_80110D60` | 110 / 2340; 764/764 | Untried: defined vector/packet copies and call/register scheduling; no fresh covered form. Prior retry7b, solsw21/33/40. |
| main `func_80047354` | 153 / 9548; 768/848 | Untried: mode snapshots, case stores, matrix representation and duplicated switch tails already logged. Prior mainretry5, maintwentieth1, solsw19/37/45. |
| st0a `func_80110AC4` | 164 / 11095; 656/668 | Untried: shot-family loops and copy scheduling. Prior retry7b, solsw21/33/40. |

## Exact families outside the pool

`tools/families.py --json` found these memberships. No form was promoted, so no
port was made. All listed other copies are outside this pool and untouched.

| Bytes | Pool member | Other copies |
| ---: | --- | --- |
| 244 | st13 `func_80102C7C` | st00 `func_80110070`; st05 `func_80122764`; st06 `func_8011DEA8`; st09 `func_80113878`; st0a `func_80112638`; st0b `func_80111558`; st14 `func_801107AC`; shl_05 `func_800D935C` |
| 248 | st13 `func_8010103C` | st1a `func_80116C10` |
| 316 | st13 `func_80100CA0` | st1a `func_80116874` |
| 220 | st13 `func_80103B44` | st09 `func_80116104`; st0e `func_80106380` |
| 268 | st13 `func_80103C20` | st09 `func_801161E0`; st0e `func_8010645C` |
| 168 | st13 `func_8010405C` | st09 `func_8011661C`; st0e `func_80106898` |
| 668 | st0a `func_80110AC4` | st0b `func_801102A4`; st17 `func_801114E4`; st19 `func_8010A924` |
| 764 | st0a `func_80110D60` | st0b `func_80110540`; st17 `func_80111780`; st19 `func_8010ABC0` |
| 1080 | st1d `func_80113238` | st14 `func_80108290` |

No new ruling question is raised. No compiler setting was measured for
`func_80018534` or `func_8001246C`, which are outside this pool. No naming pass,
fixture retirement, symbol change or naming-table row is due without a promotion.
