# m7-retry9b: FUNCTIONAL retries, retry9a / lockmask1 leftovers and four stage files (r1)

Base `8b26240a0`. Pool: (1) what `docs/hard/hard-m7-retry9a.md` and `docs/hard/hard-m7-lockmask1.md` left (mostly functions skipped
there because their files were busy), (2) st06 `license_scene.c` / `leashed_scene_actors.c`, st09 `slam_and_throwables.c`, st1d
`patrol_actors.c`. Excluded by the brief: the `docs/hard/hard-m7-retry2a.md` list, st16 `func_80100A7C`, `Stg_entry_setup`,
`func_8012114C`, `func_8011C890`, `func_80109DF4`, `func_80121314`, `func_8011CA58`, `func_80109FBC` and the never-touch list.
Only the 2026-11-01..03 forms were used. Every file was checked free (`git diff --name-only master...<branch> -- src` for
decomp, lane3, lane4, lane6, farmhits) before each commit.

## Results

| overlay | function | result | note |
|---|---|---|---|
| st17 | `func_8010A7E4` | **MATCHING** (1b66c3cb1, [sym] 06f9349e1) | 11-01 named constant local: `u32 hit_mask = 0x00FFFFFF;`, set once, held in its own register before the loop as the asm does; functest `st17_func_8010A7E4` kept |
| st02 | `func_80100B6C` | **MATCHING** (9ed3fdd4f, [sym] 06f9349e1) | unsized `[]` extern (`extern s8 D_800BBCC0[];`, the writers use `[0]`): the scalar declaration was what kept the address in a different register; functest kept |
| st17 | `func_8010B7A4` | FUNCTIONAL, unchanged | 2 lines: the target sets i (s1), then the point-table cursor (a3 = s6), then j (t0 = 0); ours sets j before the cursor. Five hand forms (A-E: index, pointer cursor, init order, s16/s32 counters, do/while) gave no gain. Farm permuter 30 min (job 13zkya07, nfs): best score 20, not 0, only through `for (j = (i = 0), j = 0; ...)`, a redundant store that shapes the init order (a device, not offered as a form) |
| st09 | `func_80114A18` | FUNCTIONAL, unchanged | 3 lines (score 210), the order of two `addiu` address set-ups in the prologue (`s1 = s0 + 0x14` against `s4 = s2 + 0x14`). Six statement-order forms of the copies (A plpos copy first, B copy after, C mypos first, D copy at the plpos end, E mypos from the record pos, F call arguments inline): 5 lines (score 220) or 6 lines (score 135), none closer in lines |
| st02 | `func_80100694` | FUNCTIONAL, unchanged | 8 lines (score 140), the constant 3 parked in a register. Store reorder: 14 lines (335). A `const` local: 18 (355). A non-const `s32` / `s8` / `u8` local: 15 (625): gcc 2.7.2's constant propagation folds the local, so no local form can hold it |
| st1a | `func_8010160C`, st1e `func_801003A0` | already MATCHING | nothing to do |

## Not retried (device-bound or recorded exclusions)

| overlay | function | reason |
|---|---|---|
| st06 | `func_801067CC` | 3 lines (score 220/230), `move a0,s1` in the `jal` delay slot of the two-record loop; ten loop forms logged in `docs/hard/hard-m7-stagesingle1.md`; the farm zeros need a non-void prototype for main's `Camera_init_scene_motion` or `do {} while (0)` (a device) |
| st06 | `func_80114988` | unused frame-shaping locals (D5, devicelint) |
| st06 | `func_80115F34` | single saved sub-record pointer (D7); the device-free form is 108 / 116 B (families18 r2) |
| st09 | `func_80113878` | a field stored back to itself (D2); the plain form is 8-24 B short |
| st1d | `Stg_actor_variant_init`, `func_8010965C` | address held in a pointer local across a call only to land in a saved register (D7) |
| st1e | `func_80100D84` | write-only frame-pad local `StgPos pos` (D5); without it 204 / 220 B (sw29, stageasm53) |
| st15 | `func_801003A0` | file busy (`st15/epilogue.c`) |
| st1a | `func_8011BC80` | file busy (`foe_combat.c`) |
| st17 | `func_80118578`, `func_80113234`, `func_801136C4` | files busy (`air_battle_timeline.c`, `point_actors_shots.c` changed by another lane); `func_80113234` / `func_801136C4` are already MATCHING (stagesingle3) |

The retry9a leftovers that `docs/hard/hard-m7-retry9a.md` logs with a recorded device (D7 pointer locals, frame-shaping arrays,
the empty `do {} while` of st1a `func_801066A0`, the overlapping-store st06 functions) were not retried: no 11-01..03 ruling
covers them.

## Questions

None. No new form outside the rulings was committed.
