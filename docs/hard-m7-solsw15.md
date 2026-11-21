# m7-solsw15 r1: FUNCTIONAL-to-MATCHING retries

0 promoted, 8 misses, 47 untried beyond measurement/history screening (55 pool functions freshly scored).
All production bodies, guards, fixtures, symbols and compiler settings remain unchanged from
`89ed4096a3799e4428f0490726b41e1be27de4b2`. No permuter, farm suite or local pc-test was run.
Conversion work ended at 22:05 PST, before the 22:25 cutoff; the available clear ruling paths were exhausted.

## Measurement conventions

The census uses `tools/diff.py FUNC --nonmatching` with each file's configured flags: loader and st19 -G0,
other main files -G32. `func_80106238` requires `--unit st19/text`.
Scratch probes use the same compiler pipeline and diff implementation, compiling only the selected guarded
body as plain C, with surrounding FUNCTIONAL functions left as assembly. Whole-unit NM figures and these
plain figures are reported separately: relocation/section-offset renderings are not source-form gains.
The initial sandbox compiler failures produced no measurements; the authorized external execution path
succeeded. A stale st19 ELF was refreshed and that probe rerun before accepting its result.

## Priority retries (all unchanged FUNCTIONAL)

### Camera_move_start_scene_hold

NM baseline 6 lines / score 30; its original plain body is byte-identical but retains the zero-index device.
Remove that zero index and initialize a named scene-hold value once at declaration: const NM 12 / 260;
non-const plain 7 / 235, 80/80 B. The later named-constant ruling does not authorize the unused zero index.
The target's separate address formation for the scene-mode load/store remains unresolved.
Prior: hard-m7-devsweep1, hard-m7-mainsecond1, hard-m7-lastasm2, hard-m7-retry10a, hard-m7-solsw2.

### Cd_enqueue_4_id

NM baseline 11 / 55; original plain raw-word body matches, but its request-node word view is refused.
A typed CdRequest node plus a typed current-request pointer used for arg8/argC, retaining the scalar
selector/index/flag values, gives plain 16 / 730, 188/188 B. The saved-id store and the final range
loads/stores are ordered differently. No fake array/word view or compiler-setting change was retained.
Prior: hard-m7-devsweep2, hard-m7-mainsecond4, hard-m7-mainrule1, hard-m7-retry3a.

### St19_fire_muzzle

NM baseline 25 / 148; unchanged plain baseline 23 / 128, 540/540 B.
Player-pointer initialization before shot-work initialization: plain 25 / 605, 544/540 B.
A scratch extension of the existing St19Sub2E8 type uses a real two-element angle array and named tail
fields for the timer and selector. It remains 23 / 128, 540/540 B: no gain over the plain baseline.
Const work pointer is identical; const player pointer or both const pointers give 62 / 1591,
564/540 B; player-first initialization with that type gives 25 / 605, 544/540 B.
The legacy compiler requires named unions; the initial anonymous-union compile failed and supplied no score.
No typed-layout change was retained. The old always-true array-address branch and mixed-address paths
were not restored. Prior: hard-m7-stageasm4/39/41/47/50, hard-m7-stagesingle3, hard-m7-singlerule1.

### StgFx_spray

NM baseline 25 / 151; unchanged plain baseline 4 / 46, 764/764 B.
An explicit zero-count return after the original rand call, followed by a do-loop and a next-particle
label for allocation failure, gives plain 26 / 260, 764/764 B. Its frame is 0x50 rather than 0x58 and
argument-save ordering still differs. The old typed-view, decrementing-count and reversed-clamp probes
were not rerun. Prior: hard-m7-mainbig2, hard-m7-mainretry3, hard-m7-mainrule1, hard-m7-lane4h.

### Actor_seek_target

NM baseline 56 / 330; unchanged plain baseline 44 / 260, 788/788 B.
A named const live-mask value before the first three loops, at entry or inside the search gate, remains
44 / 260. The non-const mask inside the search gate gives 54 / 1485, 780/788 B. Combining either form
with the sine result fully consumed by its scratchpad store before reusing that local as a loop counter
leaves the respective figures unchanged. No second byte cursor was introduced. The constant-local and
11-02 dead-value-reuse rulings do not close the register allocation gap.
Prior: hard-ptrorder, hard-m7-lane6big16, hard-m7-mainninth2, hard-m7-retry11a/11b, hard-m7-farmhits26.

### Cd_supervise

NM baseline 28 / 835, 340/336 B; unchanged plain baseline 20 / 800, 340/336 B.
A named status snapshot immediately after the status call, then copied and tested, remains plain
20 / 800. The result-array address still survives calls in a saved register. The scalar-for-array
alias and the compiler cut/flag workaround are refused or outside this brief and were not repeated.
Prior: hard.md, hard-m7-d1lane1, hard-m7-maineighth1, hard-m7-mainfix1, hard-m7-mainretry3/mainrule1.

## Closest second-attempt investigations

- `func_80017B24`: the approved 0x18 leaf-frame gap with word-sized unsigned/signed buffer indices gives
  plain 9 / 45, 268/268 B in both cases. The buffer index and primitive mask still exchange registers.
  This uses the previously approved single-sibling frame evidence, not a union of different siblings.
  Prior: hard-m7-mainrule1 r2, hard-m7-swfix24, hard-m7-mainretry3.
- `func_800177F8`: a non-const named erased-word sentinel in the current early-return loop is plain
  3 / 210, 40/40 B; a retry label with postincrement termination gives 5 / 315, 44/40 B.
  The sentinel confirmation overlaps the old swfix8 form; it is not claimed as a new technique.
  No stale-pointer or changed-return-value permuter form was used.
  Prior: hard-m7-swfix8, hard-m7-mainbig4, hard-m7-mainretry3, hard-m7-retry3a.

## History-screened blockers

The remaining 47 received no fresh conversion probe. Main's latest mainrule1 census and the newer
retry3a/11b and solsw2 notes were checked; st19 also uses stageasm39/41/47/48/50 and stagesingle3.
In particular:

- `func_80037CD8` reports an NM MATCH but retains the refused loop-invariant recomputation inside its loop.
- `func_80038370` retains a private 0x60 frame gap. Original func_8003A918's local area was inspected:
  it does not prove continuous slot coverage at sp+0x2C..0x2F and sp+0x34..0x37, so it was not used as
  a new sibling justification. func_8003AD14's locals stop before the whole gap is covered.
- `func_800177CC`/`func_800177E0` retain the extra postincrement copy; the two 36-byte animation wrappers
  need redundant branch devices; `func_80039B80`'s parked 1 has no original held-register counterpart.
- `Stage_choice_increment`/`Stage_choice_set` retain their honest forms after the solsw2 address-rewrite rejection.
- `func_80106238` retains the byte selector: its exact signed-halfword form is explicitly refused.
- `func_8010720C` retains the known early single-use pointer/frame and repeated-product blockers;
  the previously measured multi-field work view was not repeated.

## Complete NM census

All rows are unchanged at base `89ed4096a3799e4428f0490726b41e1be27de4b2`.
A zero here is not a promotion; the body must also satisfy the rulings.

| Function | Lines | Score | Bytes (ours/expected) |
| --- | ---: | ---: | --- |
| `Cd_supervise` | 28 | 835 | 340/336 |
| `Cd_enqueue_4_id` | 11 | 55 | 188/188 |
| `Camera_move_start_scene_hold` | 6 | 30 | 80/80 |
| `Actor_seek_target` | 56 | 330 | 788/788 |
| `StgFx_spray` | 25 | 151 | 764/764 |
| `St19_fire_muzzle` | 25 | 148 | 540/540 |
| `func_800176A4` | 18 | 930 | 80/56 |
| `func_800176DC` | 28 | 1150 | 116/88 |
| `func_80017734` | 38 | 4320 | 120/152 |
| `func_800177CC` | 2 | 105 | 24/20 |
| `func_800177E0` | 4 | 115 | 28/24 |
| `func_800177F8` | 3 | 210 | 40/40 |
| `func_8001782C` | 7 | 65 | 52/52 |
| `func_80017B24` | 27 | 325 | 260/268 |
| `func_80018BB8` | 170 | 2455 | 1620/1624 |
| `func_80019210` | 36 | 205 | 692/692 |
| `func_80019DE0` | 39 | 955 | 436/436 |
| `func_8001A6DC` | 11 | 549 | 96/104 |
| `func_8001A968` | 35 | 1135 | 288/292 |
| `func_8001AA8C` | 13 | 455 | 460/460 |
| `func_8001AEF0` | 41 | 350 | 1028/1024 |
| `func_8001B33C` | 20 | 682 | 152/168 |
| `func_8001B89C` | 93 | 4534 | 676/688 |
| `func_8001BB4C` | 271 | 3990 | 3232/3236 |
| `func_8001DA8C` | 50 | 1546 | 584/580 |
| `func_80037CD8` | 0 | 0 | 648/648 |
| `func_80037FB4` | 106 | 6176 | 908/880 |
| `func_80038370` | 2 | 10 | 308/308 |
| `func_80038648` | 86 | 3778 | 628/588 |
| `func_80038894` | 209 | 2185 | 2628/2616 |
| `Camera_reverse_transition` | 67 | 5665 | 316/316 |
| `func_80039630` | 38 | 650 | 440/440 |
| `Camera_run_queued_command` | 68 | 5615 | 256/288 |
| `func_80039B80` | 4 | 20 | 36/36 |
| `func_80039E50` | 25 | 505 | 348/348 |
| `func_8003A264` | 28 | 590 | 336/336 |
| `func_8003A918` | 122 | 8694 | 808/780 |
| `func_8003AD14` | 50 | 277 | 1068/1068 |
| `Stage_choice_increment` | 6 | 35 | 132/132 |
| `Stage_choice_set` | 10 | 60 | 116/116 |
| `Actor_stage_reset` | 5 | 51 | 528/528 |
| `func_8003EEC0` | 6 | 225 | 712/712 |
| `func_80040818` | 125 | 4169 | 760/724 |
| `func_800414F0` | 39 | 1742 | 596/604 |
| `func_80042094` | 29 | 762 | 184/192 |
| `func_800441CC` | 65 | 2925 | 572/592 |
| `func_8004441C` | 115 | 1360 | 1308/1296 |
| `func_80045FE4` | 2 | 260 | 36/36 |
| `func_80046008` | 2 | 260 | 36/36 |
| `Stage_effect_pickup_test` | 22 | 810 | 296/296 |
| `func_80046B34` | 65 | 1875 | 1032/1028 |
| `StgFx_refill_spray_entries` | 131 | 12525 | 208/528 |
| `func_80104124` | 140 | 4466 | 888/912 |
| `func_80106238` | 12 | 450 | 616/616 |
| `func_8010720C` | 31 | 1158 | 412/440 |
