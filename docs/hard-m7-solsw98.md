# m7-solsw98 r1: bounded FUNCTIONAL to MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`; branch `solsw98`.
Result: **0 promoted / 3 fresh misses / 20 untried source forms**.
All 23 pool entries were measured and screened against earlier hard logs.
Six fresh handwritten variants were compiled across the three misses. No
production source, declaration, compiler setting, fixture or symbol changed.
Untried means no fresh source form after scoring and history screening.

## Measurement and scope

`make expected` supplied the expected objects. The complete survey used
`tools/diff.py FUNC --nonmatching`, at the source's configured settings:
main -G32/-O2, except `game_8005ECE0.c` at its existing -G0/-O2 cut.
`game.c` retains its configured absolute extern for D_80098B1C. No setting
was measured or changed outside that configuration.

The sandbox rejects the legacy compiler before it emits assembly, producing
MASPSX's misleading FileNotFoundError for -G32/-G0. The successful survey and
scratch probes ran outside that restriction with the same configured pipeline.
Failed sandbox executions are setup errors, not source scores.

Fresh probes compiled isolated temporary translation units through
`gprobe.compile_c` / `configure.cc_stages`. Only the selected NON_MATCHING group
became ordinary C; all other FUNCTIONAL groups kept their normal ASM branches.
`diff.diff_function` compared each object with its expected object using the
fresh linked main ELF and original symbols. Every candidate has a baseline in
that same context. These isolated figures are separate from the whole-unit
NON_MATCHING survey; relocation-context changes are not improvements.
Production source files were never edited. Scratch code, objects and listings
are outside the repository and are not committed.

Local time at entry was 20:47 PST on November 4. The undated 02:00 conversion
cutoff was interpreted as the next upcoming 02:00, November 5. All probes ended
well before it. No permuter, farm test, local pc-test, queue action, claim,
foreign-worktree operation, merge or push ran.

## Fresh misses

Figures are differing lines / score; compiled / expected bytes. Focused times
exclude the shared survey and history screen; each function took under three
focused minutes, within the 45-minute cap.

### func_80065384

Prior: `hard-m7-mainuntried3.md`, `hard-m7-mainbig5.md`,
`hard-m7-retry10c.md`, `hard-m7-solsw53.md`. The solsw53 matching form was
subsequently refused as a placement device; neither its early loop initializer
nor the dead assignment it disguised was repeated.

Two fresh forms reuse one fully consumed random-seed local for the word read
in the later checksum loops, with a neutral `value` name. The seed store fully
consumes that value before the loops overwrite it. Seed calls, shift/OR,
stores, loop initialization and memory access order retain their original C
positions. This uses the 2026-11-02 fully consumed local reuse ruling.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original baseline | 4 | 120 | 1828 / 1828 |
| Low seed local, then checksum word | 4 | 120 | 1828 / 1828 |
| High seed local, then checksum word | 46 | 390 | 1828 / 1828 |

No match; the final seed's shift/OR scheduling remains. Unchanged FUNCTIONAL.

### func_80060618

Prior: `hard-m7-maintwentysecond1.md`, `hard-m7-mainbig5.md`,
`hard-m7-retry11a.md`, `hard-m7-retry11b.md`, `hard-m7-solsw31.md`.
The previous flags/list-position reuse and duplicated choice-initialization
arms were not replayed. No empty one-iteration loop was introduced.

Fresh forms reuse the answer-flags local for the later case-2 player-slot
value after the flags have been consumed, or reuse the list-position local
for the initial case-3 choice before reloading ST(5). A third form combines
these two reuses. The choice is still read once, both initial stores precede
its conditional increment, and every callback-visible load/store retains
its order. Values from the choice byte fit the word local without truncation.
These use the 2026-11-02 fully consumed local reuse ruling.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original baseline | 29 | 358 | 1256 / 1256 |
| Flags, then player slot | 36 | 403 | 1256 / 1256 |
| Choice, then list position | 31 | 368 | 1256 / 1256 |
| Both reuses | 38 | 413 | 1256 / 1256 |

No match; player/list-position register allocation and choice setup remain.
Unchanged FUNCTIONAL.

### func_80067E6C

Prior: `hard-m7-mainsecond2.md`, `hard-m7-mainretry4.md`,
`hard-m7-mainretry5.md`, `hard-m7-retry10c.md`, `hard-m7-solsw53.md`.
The old pair-copy and source/destination cursor variants were not repeated.
The grouped read/store sequence refused in retry10c was not used.

Fresh form: express both fixed-count record loops with real backward gotos,
keeping the existing lexical declaration scopes, accesses and record order.
Both loops are nonempty and execute the same nine and three iterations.
This tests the 2026-11-01 goto-loop ruling without a reload barrier, frame
local, pointer advance across a record boundary or reordered memory access.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original baseline | 79 | 3305 | 372 / 396 |
| Goto record loops | 96 | 8129 | 380 / 396 |

No match; record/table addressing and the size gap remain. Unchanged FUNCTIONAL.

## Complete survey, in closest-first order

Every row remains FUNCTIONAL at the base revision above. The figures are the
whole-unit NON_MATCHING survey, not the isolated controls above. Screened-only
rows have zero conversion minutes; their scoring/history time is shared.

| Function | Lines / score | C / expected bytes | Disposition / controlling prior evidence |
| --- | --- | --- | --- |
| `func_800123FC` | 7 / 340 | 36 / 40 | Untried: counter addressing needs a D1 change; no setting change authorized. mainfix1, retry12c, solsw59. |
| `func_800133D8` | 9 / 345 | 52 / 64 | Untried: absolute-store boundary at configured -G32; prior views already exhausted. mainfix1, mainretry3, retry12c, solsw59. |
| `func_80067D10` | 10 / 50 | 264 / 264 | Untried: unused pad has no established qualifying original sibling. Removing/resizing it is already logged. retry3a, retry10c, solsw53, retry14b; 11-03/11-04 single-sibling limits. |
| `func_800137D4` | 13 / 275 | 188 / 188 | Untried: OT base/index register swap and addition order. Typed rows, table base, integer head and tail-first forms already logged. mainninth1, solsw9/59, retry12c. No C6 bypass or pointer round trip. |
| `func_80065384` | 19 / 195 | 1828 / 1828 | Fresh miss above; 11-02 local reuse. solsw53's refused placement form stays refused. |
| `func_80012BC4` | 29 / 1445 | 192 / 188 | Untried: TCB-base reload and gp allocation. Cursor, named status and kernel-table forms already logged. mainninth1, solsw9/59, retry12c. No hoisted plain read across stores (11-04). |
| `func_80060618` | 29 / 358 | 1256 / 1256 | Fresh miss above; 11-02 local reuse. No one-iteration scheduling loop. |
| `func_80037440` | 44 / 2560 | 240 / 244 | Untried: mixed gp byte/word ownership of D_8009856C; no D1 authorization. mainretry2, functd7, retry10c, solsw70. |
| `func_8003450C` | 51 / 2893 | 416 / 416 | Untried: defined third keep argument and zero policy represent original stack residue; a two-argument/unset-local form is not defined C. mainfix1, maintwentyfifth1, retry10c. |
| `func_8006227C` | 53 / 4005 | 248 / 236 | Untried: quotient/packet scheduling; goto and constant forms already logged. mainrule1, retry10d, solsw21/31. |
| `func_80062028` | 60 / 3495 | 252 / 240 | Untried: digit-loop constants and frame; structured/goto and hoisting forms exhausted. mainold1, retry10d, solsw21/31. |
| `func_80067E6C` | 76 / 3285 | 372 / 396 | Fresh miss above; 11-01 real goto loops. No grouped read/store device. |
| `func_8003606C` | 78 / 3795 | 452 / 552 | Untried: cursor/strength reduction and original frame. Typed array and paired-cursor forms already logged. mainuntried1, mainretry4/5, solsw48/70. |
| `func_80047EC8` | 79 / 3785 | 924 / 928 | Untried: radial record, index width, phase and arithmetic variants exhausted. maintwentieth1, mainretry5, solsw64. |
| `func_800477A0` | 88 / 3270 | 1064 / 1064 | Untried: matrix/call allocation; typed matrix and consumed selector-to-grey reuse already logged. mainbig5, solsw37/64. |
| `func_80061E0C` | 90 / 3661 | 552 / 540 | Untried: primitive/tag and entry-pointer allocation. Typed packet/cursor forms exhausted. mainrule1, solsw21/31. |
| `func_80061C50` | 96 / 5235 | 412 / 444 | Untried: folded packet addresses and register allocation. Prior typed packet forms did not match. mainsecond2, solsw21/31. |
| `func_80061A2C` | 111 / 7778 | 528 / 548 | Untried: packet-base folding and frame; typed packet/vertex/advance variants already logged. mainretry4, solsw21/31. |
| `func_8006430C` | 120 / 3188 | 1056 / 1040 | Untried: texture/size subrecord with distinct fields already ties; packet/entry/frame allocation remains. mainbig5, solsw53. |
| `func_80047354` | 153 / 9548 | 768 / 848 | Untried: mode snapshots, switch tails and matrix forms already logged. maintwentieth1, mainretry5, solsw64. |
| `func_80034EB8` | 173 / 7411 | 1420 / 1444 | Untried: unused SVECTOR area and independent walkers; no new single-sibling explanation. maintwentysecond1, mainbig5, solsw70. |
| `func_80035C90` | 226 / 18654 | 584 / 988 | Untried: expanded form/frame gap unsupported; typed cursor and frame investigations already logged. maintwelfth1, mainrule1, solsw48/70. |
| `func_800346AC` | 368 / 23259 | 2368 / 2060 | Untried: smaller stale-stack form reads an unset local. Defined keep argument remains; no ABI/UB workaround. mainbig5, maintwentyfifth1, retry10c. |

## Family, naming and follow-up

`tools/families.py --json` found one exact family containing an owned main
function: 40 B `main:func_800123FC`, with foreign copy `logo:Logo_vsync_cb`.
The foreign copy was untouched. No second member is inside this pool and no
promoted form exists to port.

No function finished in a new tier, so no naming pass, symbol/table proposal or
fixture retirement is due. `docs/naming-log.md` records this disposition under
`## m7-solsw98 r1`. No uncertain form is proposed as MATCHING and no new ruling
question is raised. The remaining blockers above are follow-up evidence, not
requests to reopen protected compiler settings or other lanes.

Final checks and the exact tested revision are in `.team/m7-solsw98-report.md`.
