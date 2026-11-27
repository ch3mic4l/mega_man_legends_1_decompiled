# m7-swfixst1b: remaining st1a handlers

Thirteen eligible functions reached in the assigned smallest-first pool, all
FUNCTIONAL with the original ASM arm retained. Each has an independent
instruction-order model, a killed production-source mutant, and a separate naming
pass. Public names remain proposals because shared callers and tables cross lane
boundaries. No compiler flags changed and no scheduling device was promoted.

The matching searches used the normal st1a `-G0` pipeline. Figures below are
strict differing lines and compiled symbol bytes against the expected symbol;
register and instruction differences count. A farm score of zero that ignores
register allocation is not a strict match.

| Function (st1a) | Best device-free form | Lines off | Bytes / expected | Remaining difference |
| --- | --- | ---: | ---: | --- |
| `func_801022DC` | Flat 24-byte palette bank, typed TILE/DR_MODE and drawing context | 7 | 344 / 348 | Palette address/load scheduling and drawing registers. 72 + 24 + 24 plain forms; 30-minute farm `v9syum5y` reached score 175 but its volatile/redundant-local forms are devices. |
| `func_80122DEC` | Typed fade, prototyped StgFn entry, signed channel interpolation | 8 | 436 / 436 | The multiply/divide result and following addition use different registers. 192 + 288 plain forms; shared farm `vaqxs57x` stopped at register-insensitive score zero, still eight strict lines off. |
| `func_80122FA0` | Same typed fade logic as the preceding twin | 8 | 436 / 436 | Same strict register difference as DEC; no promotion based on the farm's register-insensitive score. |
| `func_8011BA74` | Typed halo records and final-address PS1 sine lookup | 4 | 528 / 524 | Ground-query argument and index/load scheduling. Farm `va5h5jpn` found a parked-constant form; rejected as a device. |
| `func_80103CB8` | Typed phase switch, captured owner, grouped effect-coordinate loads | 21 | 532 / 532 | Switch/register allocation and helper-call scheduling. 32 plain forms; partial coordinate aliases stay instruction-equivalent. |
| `func_8010441C` | Typed player, wrapping height, original byte-flags capture | 7 | 532 / 532 | Height/flags scheduling and saved registers. Farm `vay5xhed`, 30 minutes, best score 40 required reusing an unrelated flags constant for camera arguments; rejected. |
| `func_80125628` | Exact ObjCall entry, two 16-byte copy groups, typed vectors | 21 | 532 / 536 | Matrix-copy and helper argument registers; width, scope, copy-group and late-pointer forms tried. Early pointer/frame shaping was not retained. |
| `func_80129EC4` | Typed sprite/owner/player, signed table selectors and unsigned low products | 58 | 500 / 536 | Trig/table load scheduling and saved registers. Scene range/alignment form equals scenes 0x1B00 and 0x1C00; 24 alternate scene/width forms plus earlier forms tried. |
| `func_801066A0` | Typed player and child, age switch with exact track calls | 36 | 664 / 668 | Store/branch scheduling and child pointer register. Eight later case, scope and mask forms did not improve it. |
| `func_8011BDD8` | Typed 24-band table, full-width delta, sequential trig/source loads | 112 | 632 / 680 | Band arithmetic, packet registers and store scheduling. Twelve coordinate/width/shade forms tied; narrowing delta early is semantically wrong after allocator changes. |
| `func_80121968` | Typed movement record, complete saved-position copies and helper boundaries | 51 | 680 / 684 | Position stores and matrix-pointer registers. Four initial, eight signed-product/matrix-scope and eight final copy/width forms; none improves the selected form. |
| `func_80121C14` | Typed motion fields, wrapping velocity/fixed-point updates and scale clamp | 59 | 704 / 704 | Common clamp comparison, difficulty limit and grouped saved-coordinate writes. Corrected the original `slti -0x7D1` boundary during the assembly audit; 16 later pointer/copy/increment forms tied; eight final field-width/difficulty forms improved 62 to 59 lines with the natural high-difficulty branch. |
| `func_8011CB80` | Typed history, explicit probability branches, fixed dispatch and bounded retries | 45 | 724 / 716 | Repeated choice stores, half-life comparison and loop registers. Sixteen initial, eight branch, sixteen loop/dispatch and eight factored-state and four countdown forms; factoring stores or counting down increases the strict diff. |

The byte counter in the radial loop follows the original `andi 0xFF` at
0x8011C03C/0x8011C044. The plain wide-counter form is 120 lines off, 624 / 680 B
(score 5725); the byte form is 112 lines off, 632 / 680 B (score 4515).

## Equivalence coverage

Models use synthetic backing arenas, byte-wise loads/stores and wider arithmetic
where needed. They compare whole records/arenas and ordered helper-call snapshots,
including changes made by helpers and relevant exact/partial aliases. All tests
call the production entry with its actual type; table handlers use StgFn or ObjCall
as appropriate. Random draws are sequenced.

| Test | Checks | Defined domain / mutation evidence |
| --- | ---: | --- |
| `st1a_St1a_draw_screen_flash` | 147456 | 24576 palette/drawing fixtures; flat bank columns include the cross-row byte without a C subarray overrun. Stride 7 to 8 killed 16512 checks; restored PASS. |
| `st1a_colour_fades` (pre-merge snapshot; now `st1a_func_80122DEC`) | 1704452 | 524288 fixtures, channels, callback/counter wrap, zero-length release and complete fade images. DEC and FA0 strict completion changed to inclusive each killed 131070 checks; restored PASS. |
| `st1a_St1a_bob_one_cycle_then_set_flag_58` | 16212 | 3072 fixtures, every 6-bit index, states, extreme heights, child aliases and helper events. Index mask 0x3F to 0x3E killed 396 checks; restored PASS. |
| `st1a_func_80103CB8` | 238356 | 73984 fixtures, all frame values, phases/counts/ages, nullable allocation and coordinate aliases at 0/+4/-4. Age 201 to 202 killed 32776 checks; restored PASS. |
| `st1a_func_8010441C` | 417792 | 139264 fixtures, accumulator/phase/age boundaries and helper-clobbered player/child records. Age 28 to 29 killed 32772 checks; restored PASS. |
| `st1a_Stg_object_matrix_step` | 45152 | 16384 fixtures, substates/IDs, partial matrix overlap, extreme angles and callback changes. Dropping substate 2 killed 72 checks; restored PASS. |
| `st1a_func_80129EC4` | 262144 | 65536 signed-selector, scene, owner/player/record alias and extreme-trig fixtures. Shifting the scene interval by one killed 10912 checks; restored PASS. |
| `st1a_func_801066A0` | 394992 | 131664 fixtures, all 65536 ages twice plus edge/callback/alias cases. Age 0xFA to 0xFB killed 36 checks; restored PASS. |
| `st1a_func_8011BDD8` | 209409 | 8192 fixtures, all byte slots and signed ages, table/source changes, extreme trig, packet aliases. Allocation is non-null where ASM dereferences it. Twenty-three bands instead of 24 killed 5426 checks; restored PASS. |
| `st1a_func_80121968` | 197632 | 65536 fixtures, all kind/phase bytes, signed products, position copies and setup/random/rotate/scale changes. Kind threshold 2 to 1 killed 640 checks; restored PASS. |
| `st1a_func_80121C14` | 458752 | All kind bytes, signed height boundary, velocity/scale wrap and clamps, nullable/aliased effects, difficulty/player and helper changes. Changing the ASM boundary from `< -2001` to `< -2000` killed 64 checks; restored PASS. |
| `st1a_Stg_boss_step_select_attack` | 857143 | 131072 fixtures, all halfword modes, every random nibble, history repeats, sixteen-attempt cap and RNG changes to actor fields. Fifteen attempts instead of 16 killed 10913 checks; restored PASS. |

## Overlap guard

`func_80128F2C` (864 B) remains ASM. Fresh `next.py --explain` and `dupes.py --list`
show group 343 with st0e `func_8010DF54` and st14 `func_801059A8`, both still
`INCLUDE_ASM` in their other-lane files. Their historical note is in
`docs/hard/hard-m7-farmhits24.md`; it also identifies uninitialized packet halfwords,
so importing that form as a match would be unsound. No other lane's copy was
changed. The explicit lane6 and st0e-family exclusions remain untouched.

## Resumed farm regression

Farm job j356 tested `124a2231b9a39d9499550dc5000e84485c1e5e95` and
failed only `func_80053B40` (833 of its 5,066 checks). The new generic
`func_8001D878` wrapper intercepted the message-window test's real CD-ready
query whenever that test installed its unrelated generic recording hook.
The st1a phase test now uses its own typed `FtCdReady` hook, saved and restored
around each production call; the wrapper otherwise calls the real query.
The unchanged message-window suite reproduces the failure before this fix
and passes all 5,066 checks after it. The st1a phase suite still passes
238,356 checks, including its query result and callback-write cases.

The figure and coverage tables above describe the original implementation
snapshot `124a2231b`. The subsequent master merge `cb0919449` consolidated
the flash/fade duplicate definitions and suites; `23915d23e` restored the
typed stage-index access. The final report records validation and updated
figures for that integrated tree.

| Integrated form | Lines off | Ours / expected bytes | Status |
| --- | ---: | ---: | --- |
| `func_801022DC` | 39 | 344 / 348 | FUNCTIONAL |
| `func_80122DEC` | 43 | 448 / 436 | FUNCTIONAL |
| `func_80122FA0` | 43 | 448 / 436 | FUNCTIONAL |

The consolidated flash suite passes 148,076 checks; the fade suite
`st1a_func_80122DEC` covers both twins and passes 1,706,465 checks.
