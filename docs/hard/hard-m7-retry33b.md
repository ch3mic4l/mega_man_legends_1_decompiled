# m7-retry33b r1: retry33a's list, the rows it left (farmhits)

The rows of m7-retry33a's list that retry33a did not handle, less the excluded rows, the functions in lane4's files and the sections other
branches change (59 rows; the list is kept untracked). Measured with `tools/diff.py FUNC --unit U --nonmatching` on a scratch copy of the
unit; "lines" are the differing lines tools/diff.py counts, sizes are ours / the original's.

FAKEMATCH (all with their functests kept):
- shl_0d `func_800D8988` (D7)
- main `func_8002786C` (frame-pad)
- st13 `func_80110E1C` (parked-const)
- main `func_80035C90` (frame-pad)
- the clip family, main `func_8004E750` and `func_8004ECD0` (D7). Their off-list mirrors `func_8004E490` and `func_8004EA10` were
  promoted too and are back to their base FUNCTIONAL forms (m7-retry33bfix, review finding 2: not on retry33a's list).
- the 772 B family (frame-pad): st03 `func_801125F8`, st05 `func_8012478C`, st0e `func_8010714C`, st14 `func_801115E0` and st1a
  `func_80120950`. It needed three changes:
  - the player's `fix.y` for the height test;
  - an `SVECTOR` for the dead stores of the fix words' high halves (Frame R2);
  - the f16 limit read into a local after the f14 store.

  An unused `pad[4]` gives the original's last 0x10 frame bytes. The five copies are in five files, so none counts as a same-file sibling.

| function | unit | before (lines / score, size) | best (lines / score, size) | forms tried | why it misses |
|---|---|---|---|---|---|
| `func_80121314` (+ st08 `func_80109FBC`, st06 `func_8011CA58`) | st05/stage_objects | 23, 392 / 396 | 15, 392 / 396 | reload-block do/while after both stores; six variants (15-19 lines) | register allocation and scheduling inside the loop |
| `func_80111D78` | st1d/key_door | 5, 1252 / 1248 | 4, 1248 / 1248 | `for (i = 1; ...)` after match/off in block 2; farm permuter l260l56t (1,500 s, 48,032 iterations) | the permuter's best (315) needs `(i = list[1].key)` reused inside an expression |
| `func_8010720C` | st19/near_actors_and_gun_foes | 29, 440 | 13, 428 / 440 | a one-use `u8 *area` for f35E (D7), the honest `(u8)` read of f360 | the original computes `idx * 10` twice; five more forms equal or worse |
| `func_801066A0` | st1a/finale_scene | 3 | 2 | `s32 lock_clear = ~2` (11-03 ruling); farm permuter l343erhs (1,500 s, 73,935 iterations, best 150) | the two `li` (0x80 / 2) are in the other order; the permuter's best needs `new_var` copies and a do/while device |
| `func_80042094` | main/actor_actions | 27, 184 / 192 | 27 | `&&`/`||` form (35), the held read last, a `u32` held with `!`, `^` (34) | the original keeps `held` in s1 across the calls (frame 0x28) though nothing reads it after the test; no C reason found |
| `func_80109974` (F129; + st06 `func_8011FC94`, st05 `func_80123878`) | st0c/turning_and_leashed_actors | 24, 428 / 424 | 18 / 1365, 428 / 424 (st06 20, st05 22) | `facing` reused for the reread heading (11-02); a separate `s16 next` (20); s32 widths (30-42); farm permuter l533orp5 on the 18-line form (1,500 s, 184,663 iterations, best 315 only with a self-assign `heading = (heading = ...)` device and the `facing` copy moved after a block) | the original's last store reuses the `lh` value where ours reloads with `lhu` |
| `func_800441CC` | main/stage_fx | 37, 576 / 592 | 20 / 380, 592 / 592 | the parameter typed `StgInitRec *` (no second record pointer in s1); an empty `case 2:` in the outer switch (the original's `beq 1` / `slti 2` / `bnez`); the squared distance summed into `dx` (11-02 reuse); other sum orders (21-27) | the dy/dz product registers (ours a2/a1/a0, the original a1/a0/t0) and `D_800B5338`'s address, kept in a register across the first `|=` where the original forms it twice there |
| `func_8005D6E8` | main/collide_moji_hud | 48, 124 / 216 | 31, 164 / 216 | a byte-offset loop (46, 204 / 216); goto-found with a row base (31) | the original reads the +0x20 word through `D_800BBD98`, a cross-object view (would be a question) |
| `func_8012B788` | st05/trial_opening | 49, 372 / 372 | 46 / 1270 | `pl` set after the declarations; `n` per branch (54) | register allocation throughout |
| `func_8003606C` | main/fog_chase | 58, 520 / 552 | 58 | `pad[2]` (66: the frame closes but the copy lands at sp+8) | the player position read through the separate symbols `D_800B51C4`/`D_800B51C8` with an absolute index (cross-object view); the pool base hoisted |
| `func_801214A0` (+ st06 `func_8011CBE4`, st08 `func_8010A148`) | st05/stage_objects | 59 / 2175, 716 / 720 | score 1680 (101 lines) | abs after each difference (97 / 2000); the route byte read early and masked at use (101 / 1680) | scheduling and register allocation throughout the 720 B |
| `func_80062028` | main/start_menu | 60 / 3495, 252 / 240 | 49 / 2360 | `catPrimLen` (64 / 2760: the loop motion hoists the store constants and the 0xFFFFFF mask); a goto loop (49); next-pointer, for-increment, x induction | the original keeps the constants in the loop and its own register for the tag |
| `func_80048EA4` | main/collide_moji_hud | 64, 904 / 872 | 34 / 208, 872 / 872 | a direct copy of the position to the scratchpad (20 / 122); a head/ent split; `n` before `prev`; farm permuter l44mu0b7 (1,500 s, 170,964 iterations, best 75) | global register allocation only (best in s5, ent s3, count s4); the permuter's 75 needs an if/else device around `ent += 0x10` |
| `func_80028DE0` | main/world_draw | 76 / 7222, 364 / 432 | 4 / 520, 432 / 432 | down-counting do/while loops, `s8` obj with `(u8)obj[6]`, the stage test outside and the flag test in each arm | the original forms `Draw_timer_last`'s address as a constant (`lui`/`ori`): the open timer-address question of `func_80027678`; `absolute_externs` gives `lui`/`%lo` |
| `func_80053B40` | main/collide_moji_hud | 68 / 2515, 1976 / 1980 | 68 | measured only (a 1,500 s permuter in frc3: 2,615 to 2,155 only with a narrow temp) | scheduling and store order spread over 1,980 B |
| `func_80040818` | main/actor_actions | 123 / 4029, 760 / 724 | 93 / 4236, 760 / 724 | the first floor test inline with one `y` reused for the probed height (11-02; frame 0x38 as the original, 107 lines); the edge add as `((dir & 2) ? b2 + 1 + box : b2 - 1 + box) + dist` (93) | rec/y in s1/s0 swapped, and nine load-delay `nop`s from the box-word / stack load order |
| `func_800238B4` | main/world_draw | 94 / 4306 | 94 | measured only | the original passes the scratchpad matrix pointer in `t0` to the `gte_ctc2_rt`/`tr` sequences (the macros' register, not a C form); frame 0x38 against our 0x40 |
| `func_80051BE4` | main/collide_moji_hud | 133 / 12624, 704 / 804 | 118 / 6912, 636 / 804 | the work pointer `Contact_queue_work` set once at the top (the original holds it in s1); arg/val read before the switch (140) | the original's case 4..7 block is far longer (every store pair separate) |

Skipped without a try (measured where it builds):
- st1e `func_80102FD8`: the row-zero `list[row - 1]` read is UB with a real array and has no ruling (hard-m7-retry26f.md); 62 lines,
  524 / 512.
- st1a `func_80128F2C`: its one-line form (cgen1h) declares `func_801292AC` with by-value `SVECTOR`s, and the 248 B family is on the
  brief's never-touch list.
- main `func_8005C2B8`: the D1 gp-relative scalar against the absolute array (excluded, solsw1); 155 lines, 1132 / 1128.
- the 668 B family (st17 `func_801114E4`, st19 `func_8010A924`, st0a `func_80110AC4`, st0b `func_801102A4`): 94 lines, 676 / 668. Besides the
  0x8 frame gap (a reload spill slot, cgen1g) the packet stores and the colour registers differ throughout.
- main `func_80033F04`: the maspsx `%gp_rel` with a nonzero offset (a toolchain gap, cgen1b).
- main `func_8004F150`: measured only, 138 lines / 5965, 700 / 764 (m7-retry33bfix; the row the r1 inventory missed): the
  register allocation and hoisting dead end of `docs/hard/hard-m7-mainrule1.md` (excluded there; mainretry4/5, mainclip1, retry11b), no
  fresh form.
- main `StgFx_refill_spray_entries`: 80 lines; the hand forms and a 25 min permuter run (frc4) found no zero; no fresh form.
- main `func_8002AEE4`: 151 lines; the GTE face loop, no fresh form (solsw94).
- main `func_800329D4`: its `Pose_slot` helper group is outside the authorized edit (solsw99).
- support `func_801D9C74`: an assembly fixture of 2,920 B, more than the 30 min box (cgen1h).
- main `Debug_draw_text`: its two absolute externs were measured in q35abs1 (104 lines even then); a config amendment is a decision gate.
- not buildable as plain C (PC-only code inside the function): main `func_800267AC`, `func_8005ACA8`; st02 `func_8010348C`; st17
  `func_80111780`; st19 `func_8010ABC0`; st0a `func_80110D60`; st0b `func_80110540`.
- F129 st1b `func_8010A380`, st12 `func_80106F28`, st19 `func_8010B64C`: covered by the st0c family's try.
