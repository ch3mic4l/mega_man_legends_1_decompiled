# m7-dwaudit: every `do { } while (0)` in `src/`, audited against the scheduling-device ruling

Task m7-dwaudit r1 (2026-10-24), branch `farmhits`, range base `030517bb` (master `b81b69e1` merged in).
Rule (`docs/compiler.md` rulings; reviews of farmperm3 and families2): a one-pass `do { ... } while (0)` that exists only to steer cc1's scheduling is
not MATCHING C. A `do { } while (0)` inside a `#define` (statement macro) is fine.

## What `grep -rn "while (0)" src include` finds (143 lines in 97 files)

| where | lines | verdict |
|---|---|---|
| `include/gte.h` | 6 | statement macros: fine |
| `src/pc/**` (host code, test harnesses, functests) | 63 | statement macros / host code that no PS1 codegen sees: out of scope |
| `src/main/game_8001F23C.c:691`, `game_800203A8.c:2962`, `game_8002D004.c:709` | 3 | closing lines of statement macros (`DBG_PUT`, `MESH_RTPT3`, `POOL_STEP`): fine |
| comments only: `game.c:735`, `game_80017618.c:1610`, `:1976` (the FUNCTIONAL functions whose device was taken out), `st05/text_80110214.c:535,569`, `st00/text_80111718.c:1085`, `game_800485E4.c:5863`, `st07/text.c:172` (the opening line of the `st07` device) | 8 | no code of their own |
| **code sites in the overlays and main** | **69** | audited below |

Method: `tools/diff.py` cannot be told to drop a block, so each code site was measured with a scratch driver on `tools/formlint.py`'s compile-and-compare
(`compile_variant`, `compare`; the unit's pipeline, relocations by address; `src/` and `build/` untouched): two variants per site, `block` (the `do {`
/ `} while (0);` lines replaced by a plain `{` `}`) and `flat` (both lines deleted, the body in the enclosing block). The two agreed on every site.
"Differing lines" is `diff_function`'s count of the function with that variant against the expected object; the baseline (the file as it stands)
matches in every MATCHING row. For the FUNCTIONAL C rows the baseline is the `-DNON_MATCHING` build and "device" means the wrapper makes the C
*closer*; none of them matches, so the wrapper buys nothing there.

**Device** = removing the wrapper leaves the function not matching (a differing-line count above its baseline). It is the rule's "unless removing it
leaves the function matching".

Lane column: the files a running lane's worktree changes against its merge base (`git diff --name-only`, 2026-10-24): coder2 `decomp`, coder3
`lane3`, coder4 `lane4`, coder5 `swfix`, coder6 `lane6`. A file in that column is left for that lane (task rule).

## The table

| file:line | function | tier | what the block wraps | device? | differing lines: baseline → without | lane | outcome |
|---|---|---|---|---|---|---|---|
| `ovl/st0b/text_80101270.c:3442` | `func_80109638` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st0b/text_80101270.c:3507` | `func_80109940` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st1a/text_80117BCC.c:186` | `func_80118270` | MATCHING | four steps (`func_80117910`, `func_80117930`, `func_800322A8`, `f08 += 1`) | yes | 0 → 9 | coder3 | left for coder3 |
| `ovl/st1a/text_80107D68.c:1230` | `func_8010B8D8` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st1a/text_80107D68.c:1293` | `func_8010BBE0` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st1a/text_80105278.c:624` | `func_801066A0` | MATCHING | the flag-mask update and the player record's init stores (20 lines) | yes | 0 → 2 | - | back to `INCLUDE_ASM` (without the device 2 lines; permuter, 12 min local: best score 170, no zero) |
| `ovl/st1a/text_80103CB8.c:45` | `func_80103ECC` | MATCHING | the fog/colour word stores `D_800B55DC..` (11 lines) | yes | 0 → 7 | - | back to `INCLUDE_ASM` (without the device 7-8 lines; permuter, 10 min local: best score 110, no zero) |
| `ovl/st04/text.c:1817` | `func_801044F4` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st04/text.c:1882` | `func_801047FC` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st07/text.c:174` | `func_8010036C` | MATCHING | one `u16` copy inside the copy loop (nested in a real `do` loop) | yes | 0 → 20 | coder3 | left for coder3 |
| `ovl/st11/text.c:1453` | `func_8010398C` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st11/text.c:1518` | `func_80103C94` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st1b/text_801022D4.c:931` | `func_8010487C` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st1b/text_801022D4.c:994` | `func_80104B84` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st19/text_801106C4.c:775` | `func_80111B1C` | MATCHING | two blocks: `D_800C3570`/`D_800C3560` stores; the `D_800C3564` store | yes | 0 → 19 | - | back to `INCLUDE_ASM` (without the devices 19 and 4 lines) |
| `ovl/st19/text_801106C4.c:780` | `func_80111B1C` | MATCHING | two blocks: `D_800C3570`/`D_800C3560` stores; the `D_800C3564` store | yes | 0 → 4 | - | back to `INCLUDE_ASM` (same function as the row above) |
| `ovl/st19/text.c:113` | `Stg_entry_setup` | MATCHING | nothing: an empty `do {} while (0);` after a `break;` (dead code in the switch) | yes | 0 → 15 (436→440 B) | coder3 | left for coder3 |
| `ovl/st19/text.c:1250` | `func_8010320C` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st19/text.c:1315` | `func_80103514` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st0c/text.c:1763` | `func_80105050` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st0c/text.c:1826` | `func_80105358` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st08/text_80102498.c:1248` | `func_80104F2C` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st08/text_80102498.c:1315` | `func_80105234` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st10/text_8010558C.c:967` | `func_801083B4` | MATCHING | the whole body: the clamp of `f328` (with its `return`s) | yes | 0 → 8 (88→84 B) | coder3 | left for coder3 |
| `ovl/st10/text_8010558C.c:988` | `func_8010840C` | MATCHING | the whole body: the clamp of `f328` (with its `return`s) | yes | 0 → 8 (88→84 B) | coder3 | left for coder3 |
| `ovl/st10/text.c:1844` | `func_801046D0` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st10/text.c:1909` | `func_801049D8` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st0f/text.c:1442` | `func_8010330C` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st0f/text.c:1507` | `func_80103614` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st0e/text_8010148C.c:1519` | `func_80104F10` | MATCHING | the `fix`->`fix2` block copy (6 lines) | yes | 0 → 14 | coder3 | left for coder3 |
| `ovl/st0e/text_8010148C.c:2015` | `func_801060DC` | MATCHING | nothing: an empty statement between two stores | yes | 0 → 7 | coder3 | left for coder3 |
| `ovl/st00/text_80111718.c:1103` | `func_801129D4` | MATCHING | the object's init stores (17 lines) | yes | 0 → 5 | coder3 | left for coder3 |
| `ovl/st00/text_80102C9C.c:843` | `func_80103FAC` | MATCHING | a `loop:` / `goto done` search loop (8 lines) | yes | 0 → 6 (204→208 B) | coder3 | left for coder3 |
| `ovl/st13/text_80104F90.c:2823` | `func_8010B2AC` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st13/text_80104F90.c:2888` | `func_8010B5B4` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st05/text_8010C8A0.c:1619` | `func_8010F798` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder6 | left for coder6 |
| `ovl/st05/text_8010C8A0.c:1684` | `func_8010FAA0` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder6 | left for coder6 |
| `ovl/st05/text_80110214.c:548` | `func_8011061C` | MATCHING | three counter stores (`f0C`, `f08`) | yes | 0 → 8 | coder3,coder6 | left for coder3,coder6 |
| `ovl/st05/text_80110214.c:580` | `func_8011070C` | MATCHING | three counter stores (`f0C`, `f08`) | yes | 0 → 8 | coder3,coder6 | left for coder3,coder6 |
| `ovl/st05/text_8012BD2C.c:1303` | `func_8012D61C` | MATCHING | nothing: an empty block | yes | 0 → 11 (500→496 B) | coder3,coder6 | left for coder3,coder6 |
| `ovl/st05/text.c:668` | `func_80101A70` | MATCHING | eleven stores to the `D_80137D..` bytes | yes | 0 → 11 | coder6 | left for coder6 |
| `ovl/st15/text.c:604` | `func_80100FF0` | MATCHING | three stores (`f158`, `+0x15C`, `D_80108504`) | yes | 0 → 6 (116→112 B) | coder3 | left for coder3 |
| `ovl/st17/text_8011552C.c:1232` | `func_80117AA4` | MATCHING | five stores (`D_80122B6B..70`) | yes | 0 → 10 | coder3 | left for coder3 |
| `ovl/st12/text_801018E8.c:1063` | `func_80103EA0` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st12/text_801018E8.c:1128` | `func_801041A8` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st03/text_801048E0.c:2390` | `func_80109F1C` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | - | back to `INCLUDE_ASM` (without the device 11 lines) |
| `ovl/st03/text_801048E0.c:2456` | `func_8010A224` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | - | back to `INCLUDE_ASM` (without the device 5-7 lines; a permuter "zero" was its own re-inserted `do {} while (0)`; `volatile s8 D_800987B0` gave 6) |
| `ovl/st1c/text.c:1021` | `func_80102780` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st1c/text.c:1086` | `func_80102A88` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st06/text_80107B94.c:1415` | `func_8010B6E0` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st06/text_80107B94.c:1478` | `func_8010B9E8` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st0a/text_80108794.c:1005` | `func_8010B710` | MATCHING | `d = target - cur` and its abs | yes | 0 → 8 (88→84 B) | coder3 | left for coder3 |
| `ovl/st0a/text_80108794.c:1023` | `func_8010B768` | MATCHING | `d = target - cur` | yes | 0 → 8 (88→84 B) | coder3 | left for coder3 |
| `ovl/st0a/text_8010F1F0.c:1120` | `func_80111C3C` | MATCHING | nothing: an empty block | yes | 0 → 4 | coder3 | left for coder3 |
| `ovl/st0a/text_80103168.c:1847` | `func_80106DB0` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st0a/text_80103168.c:1913` | `func_801070B8` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `ovl/st0d/text_80104C9C.c:1292` | `func_80107764` | MATCHING | the `f56 = (f56 + Bearing_step_yaw(...)) & 0xFFF` update (family 184 B) | yes | 0 → 11 (184→176 B) | coder3 | left for coder3 |
| `ovl/st0d/text_80104C9C.c:1358` | `func_80107A6C` | MATCHING | the `if (D_800987B0 == 0) {...}` block (family 128 B) | yes | 0 → 7 (128→124 B) | coder3 | left for coder3 |
| `main/game_8003BE40.c:1320` | `Actor_action_leap_sideways` | MATCHING | one store `*(s16 *)(rec + 0x48) = vz` | yes | 0 → 4 | coder5,coder6 | left for coder5,coder6 |
| `main/game_8003BE40.c:1567` | `Actor_action_step_ledge` | MATCHING | an `if` setting record bytes +0x74..0x76 | yes | 0 → 9 | coder5,coder6 | left for coder5,coder6 |
| `main/game_80043F34.c:1249` | `func_80046438` | MATCHING | an `if` with the speed update | yes | 0 → 12 (400→396 B) | coder5,coder6 | left for coder5,coder6 |
| `main/game_80043F34.c:1282` | `func_800465C8` | MATCHING | an `if` with the speed update | yes | 0 → 12 (388→384 B) | coder5,coder6 | left for coder5,coder6 |
| `main/game_800485E4.c:5867` | `Moji_draw_AE_var_shade` | MATCHING | the compare and the shade store | no | 0 → 0 | coder4,coder5,coder6 | left for coder4,coder5,coder6 |
| `main/game_800485E4.c:6019` | `func_800564C8` | FUNCTIONAL C | the statement `entry = 0xFF;` | yes | 11 → 14 | coder4,coder5,coder6 | left for coder4,coder5,coder6 |
| `main/game_800485E4.c:6048` | `Moji_draw_DE_list_text_request` | MATCHING | the statement `entry = 0xFF;` | yes | 0 → 7 | coder4,coder5,coder6 | left for coder4,coder5,coder6 |
| `main/game_800485E4.c:6079` | `Moji_draw_E3_scenario_text_request` | MATCHING | the statement `entry = 0xFF;` | yes | 0 → 7 | coder4,coder5,coder6 | left for coder4,coder5,coder6 |
| `main/game_800485E4.c:6109` | `func_800566CC` | FUNCTIONAL C | the statement `entry = 0xFF;` | yes | 14 → 17 | coder4,coder5,coder6 | left for coder4,coder5,coder6 |
| `main/game_800485E4.c:8759` | `func_8005D8C4` | MATCHING | a state test with two early returns | yes | 0 → 8 | coder4,coder5,coder6 | left for coder4,coder5,coder6 |
| `main/game_8005ECE0.c:884` | `func_80060618` | FUNCTIONAL C | the body of case 1 (17 lines) | yes | 16 → 46 (1256→1260 B) | - | device dropped; stays FUNCTIONAL (C only needs equivalence; functest `func_80060618`) |

## Review m7-farmhits5 (addendum 1)

- **P1** (st1a `D_80132BD4`): the table is called as `void (StgRec *, StgRec *)` and every C target has that type; the
  dispatcher passes the native pointer.
- **P2 2** (tablecheck base d84f2928 against head, 18 units): no finding of the base is new except one left on
  purpose: st11 `func_80100578` returns `s32` through the void-typed `D_80109944` (a `void` return drops its
  `return 0` and changes 2 lines; the PS1 bytes pin the `s32` return). Resolved in the re-review (addendum 2): the PC
  build calls a `void (StgRec *)` typed twin that calls it and drops the result (`docs/pc-port.md`, "Typed twins"),
  st11 is back to the base's 12 tablecheck findings. st1a `func_801058F8` was made
  `void` (`MATCH`, the tail call is the same code), so it is not a residual.
- **P2 3**: `func_801019EC` (st12), `func_80126328` and `func_801263A8` (st1a) were compare chains with a dead last
  test. As honest switches with an explicit state-2 arm (`func_801019EC`: `case 2` and `default` both return) they
  match; the plain two-case switches differed by 14, 7 and 7 lines, the chains minus the dead test by 5, 3 and 3.

## Result (step 2)

69 code sites in 68 functions (72 table rows with the three that are not code):

| outcome | sites | functions |
|---|---|---|
| left for a running lane (the file is in that lane's worktree diff) | 62 | coder3 46 sites, coder6 3, coder3+coder6 3, coder5+coder6 4, coder4+coder5+coder6 6 |
| back to `INCLUDE_ASM` (no form of the C matched without the device) | 6 | `func_801066A0`, `func_80103ECC` (st1a), `func_80109F1C`, `func_8010A224` (st03), `func_80111B1C` (st19, 2 sites) |
| FUNCTIONAL body, device dropped | 1 | `func_80060618` (main; the 16-line form was closer to the asm, FUNCTIONAL needs equivalence only) |

No site could be made honest by a plain rewrite within the time box: the local permuter (10-12 min each, `-j16`) reached no zero on `func_801066A0` (best 170) or
`func_80103ECC` (best 110); a "zero" for `func_8010A224` was the permuter's own re-inserted `do { } while (0)`. `volatile s8 D_800987B0` for the family gave 6 lines.
The shift census gained 16 acknowledged sites in st1a `text_80105278.c.o` (`func_801066A0` is asm again).


## Re-run (m7-dwaudit2 r1, 2026-10-24): the 62 sites left for running lanes

Range base `34c25eb2` (master `5ad3aa5b` merged; conflicts in st10 `func_801085DC`, st11 includes: mine). Lane tips and worktree diffs re-read: lane3 `0f0637d5`, lane4, lane6, swfix (dirty), decomp.
A site stays only if its *function* is in a lane's diff or claim; a file in a lane's diff with other functions is not a reason.

### The finding: the family devices were an alias-class difference

`D_800987B0` is the 12-byte request record (main: `game_8006259C.c`; `extern s32 D_800987B0[]`), the overlays declared it as a scalar `s8`. cc1 2.7.2's scheduler treats a scalar of constant address and a
struct/array member (the `arg0->f56` store, `MEM_IN_STRUCT_P`) as independent and hoists the flag load above the store; with the incomplete array type (`extern s8 D_800987B0[]`, tested as `[0]`, the
extern ruling's form for a base of unknown extent) it keeps the target's order. 34 members (17 x 184 B, 17 x 128 B) and the two st03 copies (`func_80109F1C`, `func_8010A224`, asm again after r1) match with no `do { } while (0)`.
The 72 overlay files and 4 stage headers that declared the scalar changed in one byte-identical commit (all 242 objects unchanged); the device-free bodies came after, each family in one commit.
`volatile u16 *` on the heading store also matches, but it is a device of the same kind and is not used. For the data-store devices (st17 `func_80117AA4`) the target has separate symbols (`D_80122B6A`, ...): a struct view gives
`D_80122B68+n` and 16 differing lines, so no honest form there.

| file | function | outcome |
|---|---|---|
| `main/game_8003BE40.c` | `Actor_action_leap_sideways` | back to `INCLUDE_ASM` (figures in the table above) (file also in swfix's diff, other functions: merge conflict mine) |
| `main/game_8003BE40.c` | `Actor_action_step_ledge` | back to `INCLUDE_ASM` (figures in the table above) (file also in swfix's diff, other functions: merge conflict mine) |
| `main/game_80043F34.c` | `func_80046438` | back to `INCLUDE_ASM` (figures in the table above) |
| `main/game_80043F34.c` | `func_800465C8` | back to `INCLUDE_ASM` (figures in the table above) |
| `main/game_800485E4.c` | `func_800564C8` | left: swfix (its dirty tree converts it) |
| `main/game_800485E4.c` | `func_800566CC` | left: swfix / lane6 (a FUNCTIONAL main function; same file as the three above) |
| `main/game_800485E4.c` | `func_8005D8C4` | FUNCTIONAL (device dropped; 5 differing lines; functest `func_8005D8C4`, hand mutants fail). It first went to `INCLUDE_ASM` and the farm run then failed `Player_hit_react` (SIGABRT in `pc_missing_func`): a callee that a tested function reaches stays C |
| `main/game_800485E4.c` | `Moji_draw_AE_var_shade` | left: decomp (claimed: START-L1 stop); not a device (0 -> 0) |
| `main/game_800485E4.c` | `Moji_draw_DE_list_text_request` | left: swfix (dirty tree) |
| `main/game_800485E4.c` | `Moji_draw_E3_scenario_text_request` | MATCHING, device dropped: the call in each arm (form measured by coder5 for the twins, m7-swfix22; orchestrator note), `[main]` commit, `make check` byte-identical |
| `ovl/st00/text_80102C9C.c` | `func_80103FAC` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st00/text_80111718.c` | `func_801129D4` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st04/text.c` | `func_801044F4` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st04/text.c` | `func_801047FC` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st05/text_8010C8A0.c` | `func_8010F798` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st05/text_8010C8A0.c` | `func_8010FAA0` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st05/text_80110214.c` | `func_8011061C` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st05/text_80110214.c` | `func_8011070C` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st05/text_8012BD2C.c` | `func_8012D61C` | MATCHING again (m7-stagerule1 F68: the st00 one-store body with the parameter typed `StgAnim *`; functest `st05_Stg_anim_palette_step` kept) |
| `ovl/st05/text.c` | `func_80101A70` | back to `INCLUDE_ASM` (figures in the table above) (file also in lane6's diff, other functions: merge conflict mine) |
| `ovl/st06/text_80107B94.c` | `func_8010B6E0` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st06/text_80107B94.c` | `func_8010B9E8` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st07/text.c` | `func_8010036C` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st08/text_80102498.c` | `func_80104F2C` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st08/text_80102498.c` | `func_80105234` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st0a/text_80103168.c` | `func_80106DB0` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st0a/text_80103168.c` | `func_801070B8` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st0a/text_80108794.c` | `func_8010B710` | MATCHING again (m7-stagerule1 F403/F404: the st0c famport3 body, `u32` distance with the `(s32)` compare) |
| `ovl/st0a/text_80108794.c` | `func_8010B768` | MATCHING again (m7-stagerule1 F403/F404: the st0c famport3 body, `u32` distance with the `(s32)` compare) |
| `ovl/st0a/text_8010F1F0.c` | `func_80111C3C` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st0b/text_80101270.c` | `func_80109638` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st0b/text_80101270.c` | `func_80109940` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st0c/text.c` | `func_80105050` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st0c/text.c` | `func_80105358` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st0d/text_80104C9C.c` | `func_80107764` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st0d/text_80104C9C.c` | `func_80107A6C` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st0e/text_8010148C.c` | `func_80104F10` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st0e/text_8010148C.c` | `func_801060DC` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st0f/text.c` | `func_8010330C` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st0f/text.c` | `func_80103614` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st10/text_8010558C.c` | `func_801083B4` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st10/text_8010558C.c` | `func_8010840C` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st10/text.c` | `func_801046D0` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st10/text.c` | `func_801049D8` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st11/text.c` | `func_8010398C` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st11/text.c` | `func_80103C94` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st12/text_801018E8.c` | `func_80103EA0` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) (file also in decomp's diff, other functions: merge conflict mine) |
| `ovl/st12/text_801018E8.c` | `func_801041A8` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) (file also in decomp's diff, other functions: merge conflict mine) |
| `ovl/st13/text_80104F90.c` | `func_8010B2AC` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) (file also in lane3's diff, other functions: merge conflict mine) |
| `ovl/st13/text_80104F90.c` | `func_8010B5B4` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) (file also in lane3's diff, other functions: merge conflict mine) |
| `ovl/st15/text.c` | `func_80100FF0` | already `INCLUDE_ASM` on this tree (the row was stale) |
| `ovl/st17/text_8011552C.c` | `func_80117AA4` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st19/text.c` | `func_8010320C` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st19/text.c` | `func_80103514` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st19/text.c` | `Stg_entry_setup` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st1a/text_80107D68.c` | `func_8010B8D8` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) (file also in lane3's diff, other functions: merge conflict mine) |
| `ovl/st1a/text_80107D68.c` | `func_8010BBE0` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) (file also in lane3's diff, other functions: merge conflict mine) |
| `ovl/st1a/text_80117BCC.c` | `func_80118270` | back to `INCLUDE_ASM` (figures in the table above) |
| `ovl/st1b/text_801022D4.c` | `func_8010487C` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st1b/text_801022D4.c` | `func_80104B84` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |
| `ovl/st1c/text.c` | `func_80102780` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 184 B, commits `[stage] D_800987B0 declared...` and `family 184 B`) |
| `ovl/st1c/text.c` | `func_80102A88` | MATCHING, device dropped: `D_800987B0` as the request record `extern s8 D_800987B0[]` (family 128 B, commits `[stage] D_800987B0 declared...` and `family 128 B`) |

Totals (after the orchestrator note on E3): 35 MATCHING with the device dropped, 20 INCLUDE_ASM, 2 FUNCTIONAL (st05 Stg_anim_palette_step; main func_8005D8C4, which went back to INCLUDE_ASM first and broke Player_hit_react on the farm), 1 stale, 4 left for swfix; the rest of the table is as shown. Time spent on the family: the form was found in the first 30 minutes; the other devices got no permuter run here (their figures are the r1 ones above), the farm was not used.
