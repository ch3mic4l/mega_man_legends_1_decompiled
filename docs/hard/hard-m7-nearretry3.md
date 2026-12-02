# Near-row retries, lane7, 2026-12-01

Starting revision `97d22f7802`. Distances count differing disassembly lines. A zero in a refused control records the linked bytes produced by that control. All rows below retain FUNCTIONAL.

| Function | Units | Start | Best observed | Evidence and stopping point |
|---|---|---:|---:|---|
| Stg_enemy_hit_step | st09, st13 | 4 each | 0 each, refused | The st1a donor linked identically in both units. Its private declaration passes a pointer to the f370 word where the callee takes a vector and reads its pad. Building the complete target from f370, f374 and f376 cost 27 lines each. RB3 / P5 / M11. |
| Stg_interactive_object_state | st00, st09, st1a, st1d | 41 each | 0 each, refused | The st13 donor linked identically in all four. Removing its multiply-by-ten followed by division restored the 41-line gap. The sweep duplicated a message call under equivalent arms. M1 / D10 / M34. |
| func_80048EA4 | main/game_800485E4 | 66 | 62 | The memmove snapshot scored 62. Two saved words gave 70, four saved halves 86. The sweep assigned partially overlapping records and added a neutral XOR. P5 excludes the overlap. |
| Contact_test_object | main/game_800485E4 | 65 | 11 | Restoring the height in target order gave 57. A saved unsigned halfword with the natural frame gave 32, with an eight-byte frame pad 11. The remaining register and frame differences prevent promotion. |
| func_80049C54 | main/game_800485E4 | 80 | 79 | Using memmove for the second copy gave 79. Two complete word snapshots gave 94 and halfword snapshots 126. The second copy can read the first copy's destination. P5 excludes the sweep's overlapping assignment. |
| Model_draw_jointed_pools_unflagged | main/game_8002D004 | 12 | 1 | Counting before the end-pointer test reached 144/144 bytes, score 5. The remaining constant-load encoding differs; assembler settings were kept. |
| St1d_step_burst_then_fade | st1d/text | 48 | 0, reverted under C4 | Commit `40f723eac9` matched all 520 bytes with the P-Q1 narrow selector, translated full-byte point address (record + scaled index + 0x180), same-type row copy, and flag clear before advancing state. The existing fixture passed 7,094 checks. Post-commit branchclash found src/ovl/st1d/text.c with farmhits at `bbc3c7282c`. Reapply only after the conflict clears. |
| Stg_spawn_pass_nodes | st1d/text_801108AC | 5 | 5 | Independent odd index and short-circuit key selection both gave 5 lines and 1252/1248 bytes. Moving index setup earlier gave 8 at target size. The delay-slot load remains. |
| Stg_scene_phase_step | st02/text | 10 | 10 | The direct display update gave 27, the snapshot gave 29. Moving the phase across updates gave a best of 24, three snapshot orders gave 26. The starting body remains closest. |
| func_8010D9F8 | st13/text_80104F90 | 13 | 13 | The stub emits 8/60 bytes. The scored seed adds a dead double and empty test. The separate entry uses a stale jump into the prior body, excluded under M39/M41. No new body trial. |
| St1d_step_damage_dispatch | st1d/text | 117 | 2 | The byte threshold control and three alternate expressions reached 1304/1304 bytes, score 120. The mask and delay-slot NOP still trade places at +0x734 and +0x73c. |
| Stg_init_sequence_actor_cd | st02/text | 2 | 0, refused | The three-argument cast linked identically. A direct call through the declared two-argument prototype gave 4 lines and 128/132 bytes. P5 excludes the incompatible call. |
| St03_step_idle | st03/text_8010CD68 | 1 | 1 | The starting body gave 32/28 bytes. Reversing the stores gave 6 lines and 40 bytes. The target borrows the following symbol's instruction as its return delay slot (M41). |
| Model_draw_jointed_unflagged | main/game_8002D004 | 6 | 6 | The fog-index form gave 6 lines and 1248/1252 bytes. A fog-table pointer gave 7 at target size, a real joint bound 23, and shared rotation 27. The sweep made the draw loop unreachable. |
