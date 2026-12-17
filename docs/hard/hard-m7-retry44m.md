# m7-retry44m r1

Baseline `c824f2d9de003fda5b2dbc3bbacece2ddd241553` (decomp). The 17 main `codegen` rows of the functriage3 census last measured
before 2026-11-12, retried under the 2026-11-16 / 11-18 rulings (FAKEMATCH tiers, edited-body FAKEMATCH, F1 / F2 classes; lane1's
m7-rulings1 tool support is on this branch). Figures: `tools/diff.py --nonmatching` (`nm`, unlinked, the C at the baseline), and the
linked `tools/diff.py` after a promotion. Forms tried by swapping the definition in place (`--nonmatching --by-name`, which adds a few
`i` lines for local relocations against the address-resolved figure). Farm permuter: `tools/permute_farm.py --where nfs --cores 8
--time 25m`, one job at a time.

Open-branch test (brief: `git diff master <b> -- FILE` non-empty and `git log --no-merges master..<b> -- FILE` lists a commit):
`src/main/game.c` is changed by lane4 (`28cc1cc1a`, `caf37b04d`), `src/main/game_80017618.c` by swfix (`521f31c56`, `b06f6a476`). No
other pool file is changed by farmhits, lane3, lane4, lane6 or swfix.

## Rows

| Row | B | nm at base | Forms measured (this task) | Permuter | Result |
| --- | --- | --- | --- | --- | --- |
| `func_800177E0` | 24 | - | - | - | excluded: `game_80017618.c` changed by swfix |
| `func_800137D4` | 188 | - | - | - | excluded: `game.c` changed by lane4 |
| `func_8001E4C4` | 140 | 6 / 38 | `for` with the steps in the body 6 / 38; steps in the comma list 9 / 68; indexed 13 (136 B); `while` + break 12 (152 B); the three increments in five orders 6-9; post-increment reads 14 (144 B); `for` + break forms 8-10; one-statement F1 wraps: each statement alone 6-26, pairs and triples best 2 / 20 (`i++` and `tab_a++` wrapped; s1 / s2 only); the same with `i++` moved before `tab_b++` **MATCH** | not rerun: `ajoz4rne` (30 min) best 20, only through a two-statement `do { i++; tab_a++; } while (0)` (neither F1 nor the empty reload block) | **FAKEMATCH(F1, edited body)** (`5bee92f56`; back to FUNCTIONAL `73b878bf3` and promoted again with formlint's `a` as u32 `2e15f6b59`), linked MATCH |
| `func_8001E968` | 384 | 26 / 143 | a one-statement `do { S; } while (0)` (F1) around each of 24 statements: 25-32 lines; every brace-balanced block of the switch and of both fills in a `do { } while (0)`: best 25 / 133; seven nested `do { } while (0)` forms around the `h4` read and the zero stores (swfix26's permuter hit, made on the older 20-line body): 25 / 133 | `nqlai141` (806 s, 101,823 iterations): **score 0** with two devices: case 0x20's call in two identical arms of `if (d)` (F2 / D12) and the fill wrapped as `do { if (p) {...} return act; } while (0)`. Isolated by hand: either device alone 25 / 133; both, with the `do` around the `if` alone (one statement, F1) 5 by name (`j` relocations only); the `h4` temp dropped by writing the +0x18 store where its load is (the stores are to distinct addresses, the read first in both orders) 5; the store at its old place without the temp 9 / 205 | **FAKEMATCH(F1, D12, edited body)** (`02258ba44`), linked MATCH |
| `func_8006227C` | 236 | 53 / 4005 (248 B) | measured only | - | **not attempted** (baseline only: no allowed-form try, no farm permuter run, no exclusion code; corrected in m7-incview1 per the retry44m r1 review, finding 1) |
| `func_8003450C` | 416 | 51 / 2893 | none: the near forms read the stack residue of an earlier call (an unset local, UB: an excluded class) | - | FUNCTIONAL, unchanged |
| `func_80030D30` | 440 | 17 / 124 | the FUNCTIONAL body plus `s32 frame_gap[2]` before `work[3]`: 5 lines linked; after `work[3]`: **MATCH** | - | **FAKEMATCH(frame-pad, edited body)** (`2facb8be7`, comment `7301e3000`): the slot sp+0x1C..0x27, sibling `func_8003EEC0` in another file (refused 2026-11-07) |
| `func_800501E8` | 536 | 88 / 3209 (532 B) | preliminary measurements only (recorded; none was a qualifying retry): `dx` / `dz` read after the switch 86 (540 B); the switch as an if chain 103 (508 B); a one-statement F1 wrap around each statement 87-88 (best `pos[1] += e[1]` 87 / 3179) | - | **not attempted**: the required retry was not completed. The forms in the measured column are preliminary measurements, kept as a record; no qualifying allowed-form try was finished, no farm permuter run, no exclusion code (corrected in m7-incview1 per the retry44m r1 review, finding 1; split in m7-incview1fix r1, finding 5) |
| `Moji_cmd_EC_swap_answers` | 548 | 4 / 25 | the mark sum without the `old` copy 5 / 35 (by name); with the store in a one-statement `do { } while (0)`: 1 by name (the local `jal` relocation), **MATCH** linked; the same with `old` kept 4; with a sum temp 1 | `npoilh2h` (25 min) started before the F1 form matched; not used | **FAKEMATCH(F1, edited body)** (`890137e6a`; formlint `c93c46ab1`, which the range body check refuses after a promotion, so back to FUNCTIONAL `73b878bf3` and promoted again `2e15f6b59`) |
| `func_800598C8` | 636 | 15 / 467 (628 B) | F1 around each statement: 19-44 lines; the text read of +0x44 through a `volatile` lvalue (an allowed class) 46 / 474 (size equal; registers rotated), with four declaration orders the same; `text` declared `volatile` 56; every block of the answered tail in a `do { } while (0)`: best 24 / 512 (by name); the answered tail written out in the 0x10080000 arm (no `goto answered`) 38 (740 B); the screen-effect arms written out 29-43 | `nr82zkjq` (1,500 s, 216,029 iterations) from the `volatile` read of +0x44 (46 / 474 by name, size equal): best 180; the earlier `bnd35mv7` best 175 | FUNCTIONAL, unchanged (s0 / s3 register rotation around the text load) |
| `func_80027F78` | 932 | 116 / 4905 (860 B) | measured only | - | **not attempted** (baseline only: no allowed-form try, no farm permuter run, no exclusion code; corrected in m7-incview1 per the retry44m r1 review, finding 1) |
| `func_80058F18` | 996 | 23 / 620 (988 B) | the up and down scroll tests written out in the edge arms instead of `goto up` / `goto down` into the held-repeat arms: up only 17 (992 B), down only 13 (992 B), both 9 / 45 by name (`j` relocations only); goto-free (the rest of the pad chain in the up arm's `else`) the same; linked **MATCH** | - | **MATCHING** (`25817748b`, formlint `c93c46ab1`; arm duplication, 11-02), renamed `Moji_draw_DD_list_cursor` (`d455f7c19`) |
| `func_8002EA50` | 1088 | 68 / 2245 (1096 B) | measured only | - | **not attempted** (baseline only: no allowed-form try, no farm permuter run, no exclusion code; corrected in m7-incview1 per the retry44m r1 review, finding 1) |
| `func_800497CC` | 1112 | 87 / 1097 (1120 B) | measured only (the carried check below changed its PC-side copy) | - | **not attempted** (baseline only: no allowed-form try, no farm permuter run, no exclusion code; corrected in m7-incview1 per the retry44m r1 review, finding 1) |
| `func_8004F44C` | 1136 | 57 / 888 | `move_x_tail` written out at its `goto` 57 (1156 B); declaration orders 57; a one-statement F1 wrap around any one `pos[i] += e[i]` 38 / 645 by name, 14 / 525 linked (left: the shared `move_x_tail` reloads and negates `e[0]` after the jump, here before it); two or more wraps 38, all six 58; a second wrap anywhere else 38 | `ns4rif06` (1,501 s, 35,906 iterations) from the 14-line wrapped form: best 495 | FUNCTIONAL, unchanged (the shared tail's `e[0]` reload; the wrap not kept in the FUNCTIONAL body) |
| `func_800514FC` | 1140 | 45 / 905 (1144 B) | none: the original passes a0 only and the callee reads a1 (unprototyped-args, an excluded class) | - | FUNCTIONAL, unchanged |
| `func_8002EE90` | 1304 | 148 / 1383 | measured only | - | **not attempted** (baseline only: no allowed-form try, no farm permuter run, no exclusion code; corrected in m7-incview1 per the retry44m r1 review, finding 1) |

## Carried check (retry41mfix2): the sibling probes' 8-byte copies

`func_800497CC` (`game_800485E4.c`, the copy to scratchpad 0xC0) and `func_80049C54` (0xC0 and 0xC8). Callers: `func_800497CC` has
one, `func_8004976C` (a record's +0x14, main RAM). `func_80049C54`: main `Chase_step_toward_object` (the near-object record, then a stack
vector), `func_800364B0` / `Chase_step_toward_object` in `game_800358F0.c` (`blk`, `&dir`), `func_80038894`'s `&Camera_probe_origin` (`src/main/game_80037534.c:763`),
`StgFx_move_shot_effect` (`rec + 0x1C`), `func_80049C24` (`rec + 0x14` and `rec + 0x2C`, `src/main/game_800485E4.c:823`; added in m7-incview1); st05 `func_8011CC64` (an effect's +0x14), st06 `func_80118708` (+0x478 and `rec->pos`), st13
`func_80104C9C` (+0x1C), st1a `func_80121710` / `func_80128B28` (stack points, +0x1C), shl_0d (stack points): none in the
scratchpad. The tests do pass scratchpad sources: `func_800497CC`'s `put_args` and `func_80049C54`'s `locate` use S+0xBC for `pos`,
and S+0xC0 / S+0xC4 for `pos2`, which overlap the destinations (undefined as a C struct copy). Both copies now go through a local
snapshot read just before its own store, as the asm orders them (`30a107069`; the PS1 build keeps the asm: bytes unchanged; tests
PASS, 16,737 and 4,642 checks).
