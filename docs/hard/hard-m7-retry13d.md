# m7-retry13d: functions that stay FUNCTIONAL

Lane 6 (mml-coder6), base `f521845e9`. Each figure comes from `tools/diff.py FUNC --nonmatching` on the lane's tree, measured on 2026-11-04.
Before trying anything, I read every earlier row in `docs/hard*.md`, so no logged form was tried again. The only forms allowed were those the
2026-11-01..04 rulings opened.

| Function | Unit | Lines (bytes) | Earlier rounds | What was tried here | Why it stays |
|---|---|---|---|---|---|
| `func_80110214` | st05/vertical_scene_actors | 0 with the logged `++/--` pair; 12 (296 / 304 B) without it | devsweep1, stagesingle1, stageasm33, stageasm49 | Without the pair, case 3 still differs: the original loads the +4 countdown after the store to the +0xA wander angle, but cc1 hoists the load above the store, because two offsets from the same base never alias. The 11-03 sub-object pointer form doesn't apply, since both fields already go through one pointer. A second pointer used only for the +4 load is the second-view device (6 lines, logged); carrying the read across the store is the 11-02 carry-temp device. | No allowed form orders the load after the store. |
| `func_800D8928` | shl_05/landing_shot | 15 (608 / 616 B) | devsweep1, farmhits22, stageasm46 | none new | The original loads the flags byte at +0 before the clears and stores it back unchanged. The only C that does this is a self-assignment, which is the D2 cancelling-op device. |
| `func_800D935C` | shl_05/landing_shot (family of 9) | 38 (220 / 244 B) | devsweep1 (farm permuter best 605), stageasm44/45/49 | none new | The original stores the position halfwords back between the shifts of f1C..f24. A copy through locals is refused (11-02, local-pair copy). |
| `func_800D8854` | shl_06/spread_shot | 50 (544 / 536 B) | stageasm26, stageasm46 | none new | Register allocation and RNG/allocation order differ. No ruling opens a new form for them. |
| `func_8012B788` | st05/trial_opening | 60 (368 / 372 B) | farmhits24, smallasm2, stageasm3/21/33/49/53, stagesingle | none new | The original reserves a 16-byte frame and never stores to it. That frame gap has no sibling, so it stays under the frame-gap rule. |
| `func_80110AC4` | st0a/shots_and_particles (family) | 172 (688 / 668 B) | stageasm44 and later rounds | none new | Register allocation, frame and packet-store scheduling differ across the whole family. |
| `func_80110D60` | st0a/shots_and_particles (family) | 175 (712 / 764 B) | stageasm44 and later rounds | none new | Same as `func_80110AC4`. |
| `func_800D8AE4` | shl_04/follow_effect | 37 (352 / 352 B) | farmhits22, stageasm26/46 | none new | The matrix frame offsets differ (0x60 against 0x48). The frame pad has no sibling (D5). |

No farm permuter run was spent on these: each one already had a farm permuter run in an earlier round with no hit, and those rows are cited above.
