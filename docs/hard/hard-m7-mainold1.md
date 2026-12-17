# m7-mainold1 r1: main FUNCTIONAL retries

Measured after the conflict-free master merge `d8e5a9ee6d6a09fe0bd88e885e89a293ece89c36`. Main compiler flags are unchanged. No pool member occurs in lane4 claims or lane4 commits since `f63b56a96573523fce8c6e8f31ff697bb66dbe8a` (master was still that commit).

## Step 0: complete ranked measurement before source changes

All figures below are fresh `tools/diff.py FUNC --nonmatching` results. Expected symbol sizes come from the target object, correcting stale brief sizes. The full-file NON_MATCHING mode has the previously documented relocation-offset artifact; isolated probes retain assembly neighbors to distinguish relocation-only differences. Prior rounds were read for every matching hard document, including swfix rounds. No previous permuter is repeated.

| Function | Unit (`main/`) | Lines off | Built / expected B | Earlier attempts and hard documents |
|---|---|---:|---:|---|
| `func_8005D528` | `game_800485E4` | 5 | 76 / 76 | Range/OR/early return/u8 local/store swap/switch; zero-index match rejected as device. Earlier searches exist. Sources: `hard-m7-mainleast1.md`, `hard-m7-mainretry3.md`, `hard-m7-mainsecond1.md` |
| `func_8005B5D8` | `game_800485E4` | 7 | 648 / 644 | Cached/reloaded DB and OT locals; swfix21/26, mainnear and farmhits searches already tried (including 30m). Sources: `hard-m7-farmhits26.md`, `hard-m7-farmperm4.md`, `hard-m7-mainmid1.md`, `hard-m7-mainnear1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix18.md`, `hard-m7-swfix21.md`, `hard-m7-swfix23.md`, `hard-m7-swfix24.md`, `hard-m7-swfix26.md`, `hard-m7-swfix27.md` |
| `Bearing_step_toward_angle` | `game_80031618` | 9 | 112 / 112 | Conditional returns, narrowed arguments, wrappers and register lifetime variants; earlier 566k-iteration search. Sources: `hard-m7-farmhits26.md`, `hard-m7-farmperm4.md`, `hard-m7-mainfn1.md`, `hard-m7-mainnear1.md`, `hard-m7-mainretry3.md`, `hard-m7-mainseventeenth1.md`, `hard-m7-mainsmall1.md`, `hard-m7-swfix18.md`, `hard-m7-swfix19.md` |
| `func_8001A6DC` | `game_80017618` | 11 | 96 / 104 | Interpolation expression/weighted return/postincrement; empty-do match is a device. Earlier search exists. Sources: `hard-m7-farmperm4.md`, `hard-m7-mainleast1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix21.md` |
| `Moji_start_slot_message` | `game_800485E4` | 11 | 476 / 476 | Typed Moji records, entry narrowing, split/hoisted pointers, duplicate parameters; earlier 188k search. Sources: `hard-m7-lane4l.md`, `hard-m7-mainnear1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix19.md`, `hard-m7-swfix20.md`, `hard-m7-swfix21.md`, `hard-m7-swfix22.md`, `hard-m7-swfix23.md`, `hard-m7-swfix24.md`, `hard-m7-swfix25.md`, `hard-m7-swfix28.md`, `hard-m7-userpath58.md` |
| `Moji_cmd_EC_swap_answers` | `game_800485E4` | 13 | 548 / 548 | Sum association, swapped condition blocks and shared goto tails; earlier searches found only empty-do match. Sources: `hard-m7-farmhits26.md`, `hard-m7-mainnear1.md`, `hard-m7-mainretry3.md`, `hard-m7-nearmiss1.md`, `hard-m7-swfix19.md`, `hard-m7-swfix20.md`, `hard-m7-swfix21.md`, `hard-m7-swfix22.md`, `hard-m7-swfix23.md`, `hard-m7-swfix24.md`, `hard-m7-swfix27.md`, `hard-m7-userpath58.md`, `hard-m7-userpath59.md` |
| `func_800176A4` | `game_80017618` | 18 | 80 / 56 | Struct/explicit word copies, for/while/count variants; earlier search removed body and was invalid. Sources: `hard-m7-farmperm4.md`, `hard-m7-mainretry2.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix22.md` |
| `Moji_cmd_87_wait_color` | `game_800485E4` | 20 | 204 / 204 | Flags local, count branch/if-else, complement/XOR clear; earlier search parked constants. Sources: `hard-m7-farmperm4.md`, `hard-m7-mainleast1.md`, `hard-m7-mainnineteenth1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix22.md`, `hard-m7-swfix23.md`, `hard-m7-swfix24.md` |
| `Stage_effect_pickup_test` | `game_80043F34` | 22 | 296 / 296 | Honest 2D-table row pointers were farther; assigned-in-argument row device and prior two 30m searches. Sources: `hard-m7-farmhits26.md`, `hard-m7-farmperm4.md`, `hard-m7-mainnear1.md`, `hard-m7-mainnineteenth1.md`, `hard-m7-mainretry3.md`, `hard-m7-stops9.md`, `hard-m7-swfix11.md`, `hard-m7-swfix21.md`, `hard-m7-swfix24.md`, `hard-m7-swfix25.md` |
| `func_8005B85C` | `game_800485E4` | 24 | 296 / 304 | Switch/if-else/flag ordering; alias-sensitive scratch byte rereads; earlier search exists. Sources: `hard-m7-mainretry1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix22.md` |
| `func_800664BC` | `game_80064060` | 24 | 296 / 300 | Per-global stores and typed views; early flag-pointer scheduling device rejected; prior retry inventory. Sources: `hard-m7-mainretry1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix23.md` |
| `func_80039E50` | `game_80037534` | 25 | 348 / 348 | CAMW array/extern splitting, chained/ordered stores and casts; earlier 355k search. Sources: `hard-m7-card-t9zy.md`, `hard-m7-farmhits26.md`, `hard-m7-mainnear1.md`, `hard-m7-mainninth1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix18.md`, `hard-m7-swfix20.md`, `hard-m7-swfix21.md` |
| `func_800316BC` | `game_80031618` | 26 | 124 / 120 | Loop/pointer variants; prior 222k search only extra pointer/dummy label; two real lines with original neighbors. Sources: `hard-m7-mainretry1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix19.md`, `hard-m7-swfix23.md` |
| `func_80017B24` | `game_80017618` | 27 | 260 / 268 | Scratch-byte rereads required; buffer-mask/loop variants; unused frame pad rejected. Sources: `hard-m7-d1lane1.md`, `hard-m7-mainretry1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix24.md` |
| `func_80017734` | `game_80017618` | 38 | 120 / 152 | Eight-word inline loop/struct copy; target hand assembly saves RA without call and uses temporary registers. Sources: `hard-m7-mainretry2.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix20.md`, `hard-m7-swfix23.md` |
| `func_8005DE28` | `game_800485E4` | 45 | 276 / 276 | Independent rectangles, field/store/read order; previous search matched only implausible interleaved loads. Sources: `hard-m7-mainleast1.md`, `hard-m7-mainretry3.md`, `hard-m7-mainsecond1.md`, `hard-m7-swfix18.md` |
| `func_8003450C` | `game_8003450C` | 51 | 416 / 416 | Two-argument callee draft needs stale-stack UB; keep three-argument real callee outside pool unchanged. Sources: `hard-m7-mainretry3.md`, `hard-m7-mainthird1.md`, `hard-m7-maintwentyfifth1.md`, `hard-m7-swfix23.md` |
| `func_80031AA4` | `game_80031618` | 53 | 328 / 328 | Array/typed structure layouts; scalar-as-array global match rejected as UB. Sources: `hard-m7-mainretry1.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix19.md` |
| `func_80062028` | `game_8005ECE0` | 60 | 252 / 240 | For/do/while/goto loops and constant hoisting; goto form was device, prior searches recorded. Sources: `hard-m7-lane4j.md`, `hard-m7-mainfourteenth1.md`, `hard-m7-mainretry2.md`, `hard-m7-mainretry3.md`, `hard-m7-swfix24.md` |
| `func_80016E90` | `game_800155A4` | 74 | 328 / 324 | Array base lifetime and scalar/G0 experiments; per-function flag cut is a D1 decision, unavailable here. Sources: `hard-m7-mainleast1.md`, `hard-m7-mainretry3.md`, `hard-m7-mainsecond1.md` |
| `Game_format_play_time` | `game_80064060` | 103 | 448 / 452 | Digit locals/loops and scheduling; quotient/glyph stores differ, prior digit-local trials. Sources: `hard-m7-mainleast1.md`, `hard-m7-mainretry3.md`, `hard-m7-mainuntried1.md` |

## This round: retained result and final figures

Only `func_8005D528` changed. Its pointer is the existing 0x24-byte HUD record, not an overlapping or synthetic view: `gauge` is +0x0D, `steps` +0x09 and the newly named `close_inhibit` byte +0x0F. It is used for four field accesses, with no calls, constants parked in locals, signature change or compiler-flag change. The record remains 0x24 bytes and the HUD remains 0xD8 bytes. The pointer form matches the original linked PS1 code. The previous hard rows for this function were removed; the Step 0 inventory above is retained as historical evidence.

The direct timeout fixture was committed before its retry. It independently models the assembly byte gate and mode test, checks nine literal rows against full RAM and scratchpad, rejects 18 far-store controls, then covers all 65,536 gate/mode pairs with a 64-byte collateral window and varied phase bytes. PASS: 65,564 checks. The production gate `!= 1` changed to `!= 2` is rejected (4 failing checks); restored source passes. There are no calls in the assembly, so there is no call-order trace to model.

No permuter was repeated: both initially within-eight-line functions had earlier searches, as recorded above. All other unretained drafts stayed in `/tmp/mainold1`. No prohibited function or out-of-pool function changed. The symbol and HUD global names remain proposals because their other callers/users are outside this task's ownership; the separate naming commit documents the field and behaviour.

| Function | Start lines | End lines | Form | Final built / expected B | Result / remaining difference |
| --- | ---: | ---: | --- | ---: | --- |
| `func_8005D528` | 5 | 0 | MATCHING | 76 / 76 | MATCHING: existing full HudRec owner, three genuine fields; parked zero index removed. Normal linked diff MATCH, exact 76 B. Full-file NON_MATCHING still reports five relocation-only lines. |
| `func_8005B5D8` | 7 | 7 | FUNCTIONAL | 648 / 644 | Fresh final OT-entry typed pointer (and expanded link update): 27 isolated lines, 640 B, versus isolated baseline 3 lines / 648 B. Both rejected; DB reload/register differences remain. |
| `Bearing_step_toward_angle` | 9 | 9 | FUNCTIONAL | 112 / 112 | History review only; return-register lifetime; earlier 566k search. |
| `func_8001A6DC` | 11 | 11 | FUNCTIONAL | 96 / 104 | History review only; saved argument/index lifetime; prior empty-do match rejected. |
| `Moji_start_slot_message` | 11 | 11 | FUNCTIONAL | 476 / 476 | History review only; saved-register assignment; prior typed-record/order searches exhausted. |
| `Moji_cmd_EC_swap_answers` | 13 | 13 | FUNCTIONAL | 548 / 548 | History review only; sum register assignment; prior searches found only empty-do device. |
| `func_800176A4` | 18 | 18 | FUNCTIONAL | 80 / 56 | History review only; target four loads then four stores, current copy order differs; prior copies and search exhausted. |
| `Moji_cmd_87_wait_color` | 20 | 20 | FUNCTIONAL | 204 / 204 | History review only; flag register and instruction order; prior search parked constants. |
| `Stage_effect_pickup_test` | 22 | 22 | FUNCTIONAL | 296 / 296 | History review only; honest 2D row forms were farther; existing assigned-in-argument device stays FUNCTIONAL. |
| `func_8005B85C` | 24 | 24 | FUNCTIONAL | 296 / 304 | History review only; alias-sensitive scratch-byte reloads, control-flow/register order. |
| `func_800664BC` | 24 | 24 | FUNCTIONAL | 296 / 300 | History review only; flag timing and constant/register placement; early raw flag pointer remains forbidden. |
| `func_80039E50` | 25 | 25 | FUNCTIONAL | 348 / 348 | Fresh existing full CameraWork owner gave identical code; algebraic shortest-turn tests gave 58 isolated lines / 332 B versus 348 B. Both rejected. Scheduling of distance versus angle stores remains. |
| `func_800316BC` | 26 | 26 | FUNCTIONAL | 124 / 120 | Fresh complete 0x24-byte record pointer, including the real flag word/byte union: unchanged 26 lines / 124 B. Rejected. Loop strength reduction and global reload remain. |
| `func_80017B24` | 27 | 27 | FUNCTIONAL | 260 / 268 | History review only; scratch-byte aliasing and 8-byte frame gap; no unused pad added. |
| `func_80017734` | 38 | 38 | FUNCTIONAL | 120 / 152 | History review only; original hand copy saves RA without a call and uses temporary registers. |
| `func_8005DE28` | 45 | 45 | FUNCTIONAL | 276 / 276 | No fresh retry: missing direct fixture must be added in a separate commit first; previous rectangle/store ordering variants already recorded. |
| `func_8003450C` | 51 | 51 | FUNCTIONAL | 416 / 416 | No fresh retry: missing direct fixture first; real three-argument callee is outside pool and unchanged; no stale-stack workaround. |
| `func_80031AA4` | 53 | 53 | FUNCTIONAL | 328 / 328 | History review only; array ownership/register order; scalar-for-array form remains rejected as UB. |
| `func_80062028` | 60 | 60 | FUNCTIONAL | 252 / 240 | History review only; digit primitive loop constant/frame scheduling; prior loop/goto variants exhausted. |
| `func_80016E90` | 74 | 74 | FUNCTIONAL | 328 / 324 | History review only; D1 whole-file/G settings remain unavailable; scalar/global lifetime differences. |
| `Game_format_play_time` | 103 | 103 | FUNCTIONAL | 448 / 452 | Fresh six simultaneously live u32 digits: current-ELF normal NON_MATCHING 106 lines / 452 B, versus 103 / 448 B initially; rejected and original restored. Isolated 100 versus 103 was insufficient. Narrow digits, factored quotients, normalized clock fields and alternate digit order were also farther. Quotient/register/store ordering remains. |

Final FUNCTIONAL figures are the repeated normal `--nonmatching` measurements of the unchanged bodies. The MATCHING row uses the normal linked diff, which is authoritative: full-file `--nonmatching` changes its neighbours and creates relocation-offset differences. For the clock, the initially promising 96-line result used stale relocation normalization; a repeat with a current ELF gave 106 lines and score 4800 versus the original 103 and 4720, so it was discarded. Both the candidate and original passed the existing independent fixture (48,336 checks); the candidate's hour-tens `% 100` to `% 10` mutant was rejected (36,279 failures). No clock body change is retained.

Fresh body probes were made for five functions: timeout, OT packet builder, camera adjustment, pool allocator and clock digits. The other 16 received inventory/assembly/history review but no fresh body retry. `func_8005DE28` and `func_8003450C` still need direct fixtures before any retry; neither was modified. No prior failed search or recorded dead end was rerun.

## Not freshly retried: next-round ranking

- `Bearing_step_toward_angle`: 9 lines, 112 / 112 B. History review only; return-register lifetime; earlier 566k search.
- `func_8001A6DC`: 11 lines, 96 / 104 B. History review only; saved argument/index lifetime; prior empty-do match rejected.
- `Moji_start_slot_message`: 11 lines, 476 / 476 B. History review only; saved-register assignment; prior typed-record/order searches exhausted.
- `Moji_cmd_EC_swap_answers`: 13 lines, 548 / 548 B. History review only; sum register assignment; prior searches found only empty-do device.
- `func_800176A4`: 18 lines, 80 / 56 B. History review only; target four loads then four stores, current copy order differs; prior copies and search exhausted.
- `Moji_cmd_87_wait_color`: 20 lines, 204 / 204 B. History review only; flag register and instruction order; prior search parked constants.
- `Stage_effect_pickup_test`: 22 lines, 296 / 296 B. History review only; honest 2D row forms were farther; existing assigned-in-argument device stays FUNCTIONAL.
- `func_8005B85C`: 24 lines, 296 / 304 B. History review only; alias-sensitive scratch-byte reloads, control-flow/register order.
- `func_800664BC`: 24 lines, 296 / 300 B. History review only; flag timing and constant/register placement; early raw flag pointer remains forbidden.
- `func_80017B24`: 27 lines, 260 / 268 B. History review only; scratch-byte aliasing and 8-byte frame gap; no unused pad added.
- `func_80017734`: 38 lines, 120 / 152 B. History review only; original hand copy saves RA without a call and uses temporary registers.
- `func_8005DE28`: 45 lines, 276 / 276 B. No fresh retry: missing direct fixture must be added in a separate commit first; previous rectangle/store ordering variants already recorded.
- `func_8003450C`: 51 lines, 416 / 416 B. No fresh retry: missing direct fixture first; real three-argument callee is outside pool and unchanged; no stale-stack workaround.
- `func_80031AA4`: 53 lines, 328 / 328 B. History review only; array ownership/register order; scalar-for-array form remains rejected as UB.
- `func_80062028`: 60 lines, 252 / 240 B. History review only; digit primitive loop constant/frame scheduling; prior loop/goto variants exhausted.
- `func_80016E90`: 74 lines, 328 / 324 B. History review only; D1 whole-file/G settings remain unavailable; scalar/global lifetime differences.
