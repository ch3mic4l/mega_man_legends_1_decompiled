# Astra retry of five FUNCTIONAL rows over 128 lines

BASE `8a911e19d15c003bd0df9021d442ae2be8b9f6f7` included the intake master `3a8b8bb099`. Codex GPT-6.2 Astra, lane7, December 2–3, 2026. Active C form work ran in intervals from 21:13 to 12:29 PST and totaled **112.3 minutes**. The individual times exclude assembly reading, runner setup, compilation, measurement and scheduler waits.

**Zero of five promoted (0 bytes).** After the F112 review repair, all five rows are FUNCTIONAL and account for 7,060 expected bytes. All five registered fixtures remain. The BASE column uses the official linked `tools/diff.py --nonmatching` result. The right endpoint gives the best normal link without the refused F112 helper, using the project's committed compiler settings. The historical census bests in table order were 151, 133, 135, 152 and 173. The best private NON_MATCHING counts in the original pass were 122, 107, 65, 54 and 116. Batch counts include controls carried between rounds. Each count refers to one completed batch, and each example has a measured result.

| Row | Function | Lines off at BASE → best normal link | Minutes of C form work | Measured forms and results (differing lines) | Result and stopping point |
|---|---|---:|---:|---|---|
| F039 | `Model_draw_entry_mode1` | 161 → 121 | 25.1 | 738 forms in one batch. The first sibling four-corner and copied-tag form gave 166, corner pointers alone 161, copied chain tag 160, and paired GTE loads with both tags 131 (NON_MATCHING). Normal links gave 130 with a typed CLUT record, 126 with the vertex copied at use and 121 with the last two depth words retained for texture reads. | FUNCTIONAL. Best normal link was 2,132 / 2,072 bytes, score 6,683. Moving the head-one guard or its adjacent stores broke the fixture. |
| F047 | `Model_draw_block_bounded` | 133 → 107 | 25.1 | 212 forms in the final batch. Normal links gave 173 for independent word-packed commands, 134 for separate passes with a shared tail, 113 for the typed guest texture accessor, 111 for carrying the guest address to the depth cutoff and 107 for sharing the projected vertex index across screen and depth tests. | FUNCTIONAL. Best was 1,052 / 1,088 bytes, score 4,093. Separate triangle and quad passes still differ in packet stores and the ordering-table bound. |
| F051 | `Mesh_draw_textured` | 137 → 65 | 25.1 | 503 forms in the final batch. An earlier continue on back faces gave 97 (NON_MATCHING). Normal links gave 81 for sequential packet writes and a continue, 81 for a counted FIFO walk, 74 for a separate shade result and late fog read, 75 for retaining the shade word and 65 for the fourth GTE shade result with a byte view of the face. | FUNCTIONAL. Best was 1,164 / 1,152 bytes, score 4,525. The 81-line sequential packet form had the expected byte count. Fourth-corner input precedes back-face rejection. |
| F112 | `func_8002EE90` | 152 → 10 | 11.8 | Of the original 153 forms, 11 linked exactly. The submitted form used the one-use inline player release refused under [M7]. The earlier `clean-original-plain` and `clean-shared-bank-plain` each differed on 10 lines (score 445). The direct two stores in the submitted body differed on 12 lines (score 455), reproduced below. | FUNCTIONAL, 1,304 expected bytes. The PC uses the direct two stores and keeps the registered fixture. The PS1 uses `INCLUDE_ASM`. |
| F117 | `Nearobj_pick_screen_centre` | 173 → 107 | 25.2 | 404 forms in the final batch. Normal links gave 160 for depth-first projection, 152 for a pointer to the flag member, 147 for separate vertical and depth gates, 146 for taking the effect owner from the consumed link, 131 for testing the prior winner first and 107 for independent screen windows with both cached. | FUNCTIONAL. Best was 1,384 / 1,444 bytes, score 5,852. Each effect receives the last examined point. The enable byte is read again before the second callback. |

MJS `261202-212247-75c4ad` measured the five BASE controls. MJS `261203-053235-347c41` measured all 738 F039 forms and linked the 121-line trial before a separate fixture build failed. MJS `261203-091303-14f5bb` passed the five committed fixtures (35, 9,254, 9,164, 53 and 12 checks). It also tested three faulty F039 variants. Moving the direct guard ahead of the tag write failed four checks. Storing the split slot before its guard and writing the direct tag after its guard each failed one.

F112 snapshots the two placed-player bits for iteration. Each release reloads the current membership word before clearing the slot bit and the active byte. Both class-0x80 selectors visit both 32-slot banks. Its single 30-minute permuter run, MJS `261203-010703-39edae`, improved its own score from 456 to 446 over 22,606 iterations with 783 errors. The extractor recovered no body for a linked comparison. The earlier promotion `0059b58b89` and repair `c93de2d618` both passed the normal link and the 53-check fixture with the inline release. The review found that the helper shaped code generation. MJS `261203-123034-c82639` verified that earlier repair and the last 212 F047, 503 F051 and 404 F117 measurements with zero failed comparisons. Each of the other four functions had a normal gap above the approximately 20-line permuter threshold.

The F117 source comment describes a per-record mode offset. The assembly calculates it once per nonempty scan at `0x80035008` through `0x80035010`. The record-loop backedge at `0x80035334` returns to `0x80035018`. The F112 symbol already has the proposal `Pool_apply_flags` in `docs/naming/main-80010000.md`.

## F112 fix-round measurements

MJS `261204-001510-69dea6` checked out the claim commit `9154d39b420c4a5ce4e9137cf80b23b22d31aeb6`. After `make check` and `make expected`, the driver removed `Player_release_slot` and tried the direct stores first. For each form it rebuilt `build/us/main.elf` with Ninja and ran `.venv/bin/python tools/diff.py func_8002EE90 --unit main/game_8002D004`. The target is 1,304 bytes. The direct form keeps the membership-word address in a saved register across the loop. The original addresses that word directly on each release. The active-byte store and the rest of the function agree after the player block. [Exact trial driver](astrafar7fix1_trials.py)

| Trial | Player block change | Linked bytes | Differing lines | Score |
|---|---|---:|---:|---:|
| `direct` | Clear the live membership bit and then the active byte in place | 1,304 | 12 | 455 |
| `local-slot-bit` | Name the bit used in the clear | 1,304 | 12 | 455 |
| `live-word` | Read the current word into a local before the clear | 1,304 | 12 | 455 |
| `bit-number` | Form the bit as `1u << (31 - i)` | 1,312 | 34 | 1,175 |
| `test-slot-bit` | Test the snapshot with the same slot mask | 1,308 | 37 | 1,670 |
| `shift-snapshot` | Shift the snapshot at each iteration | 1,304 | 65 | 1,013 |
| `cursor-bound` | End the loop at the player-array boundary | 1,320 | 48 | 1,447 |
| `postincrement` | Post-increment the index and the cursor | 1,304 | 12 | 455 |
| `indexed-players` | Index both the active-byte store and the hold call by player | 1,300 | 34 | 1,070 |
| `hold-first` | Put the hold call in the first branch | 1,308 | 37 | 1,355 |
| `skip-empty` | Continue immediately for an empty slot | 1,304 | 12 | 455 |
| `walk-slot-bits` | Shift one bit mask along with the cursor | 1,308 | 40 | 1,890 |
| `walk-two-player-bits` | End the mask walk after the first two bits | 1,308 | 44 | 2,305 |
| `walk-to-end` | End the mask walk at the player-array boundary | 1,308 | 42 | 2,480 |
| `unsigned-player` | Give the player loop its own unsigned index | 1,304 | 21 | 715 |
| `local-player` | Give the player loop its own signed index | 1,304 | 21 | 520 |
| `mask-per-bank` | Compute the removal flag once on entry to the player bank | 1,304 | 12 | 655 |
| `paired-slot-tests` | Use the slot mask for membership and put the hold call first | 1,312 | 41 | 2,570 |

The fix keeps F112's pre-promotion FUNCTIONAL body. Lane6's translation-unit split (`02a654c3f0`) moved that body to `src/main/game_8002E3D0.c`. The intermediate direct-store rewrite at `8628a6083b` conflicted with that move. Under [C4], lane7 restored `src/main/game_8002D004.c` to the version shared before the promotion. Its player block clears the bit in the live membership word, then writes zero to `rec[0]`. The 12-line direct-store measurement above belongs to the linked trial at `9154d39b42`.
