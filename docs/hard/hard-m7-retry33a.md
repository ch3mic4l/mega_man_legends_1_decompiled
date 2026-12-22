# m7-retry33a: allowed-class rows that did not match, and the rows left alone

Range base `686f9da9d` (lane4, no master merge after it). The list: the census's 176 "allowed-class-notmatch" rows by differing
lines, fewest first, less the rows a hard doc lists as tried since 2026-11-16 (21), the never-touch list (10) and the `codegen1.tsv`
rows (17): 128 workable rows (branchclash: no workable row in a section an open branch changes). Each row was first unwrapped
as written and measured in the real build (`tools/diff.py --unit`). The census's `--nonmatching` counts include relocation-addend
noise, and 19 rows were byte-identical as written. 31 functions became FAKEMATCH (the commits of the range): those 19 and 12
with a new allowed form. Of the 21 rows tried with a new form, 12 succeeded and the 9 below missed. The rows below
stay FUNCTIONAL.

## Misses (tried, no byte-identical form within the allowed classes)

| Function | Unit | Measured | Tried | Why it stays |
|---|---|---|---|---|
| `func_801129D4` | st00/ruin_objects | 4 lines | a `step` carry temp for `f08` at three positions (4 lines each); an index local (size change); the permuter's zero form (a `do { } while (0)` with `z` carried to the end) is byte-identical | the body's `record_words[6]` is a word store over `pos.z` and its pad halfword, a cast word store over narrower fields (the D16 class, lane-rules: never FAKEMATCH). `tools/devicelint.py` does not flag it (the cast sits in the `record_words` initialiser). Question in the report |
| `func_80050C2C` | main/collide_moji_hud | 10 lines | one farm permuter job (`kxzfekyk`, 8 cores, 1,680 s, 96,478 iterations) | register allocation only (`a0`/`a1` in one loop); the best output scored 180 against its base 235, never 0 |
| `func_80063C30` | main/request_screen_fx | 12 lines | the active byte tested through `D_800987B0` before the record pointers are formed | the size changes (the `main.elf` segments stop being contiguous) |
| `func_800D8854` | shl_06/spread_shot | 12 lines | the spread draw as `rand()` then the mask, the mask with K folded into the call, `spread + f64` | 12, 14 and 14 lines: the original sets `a0` before the mask |
| `func_80051F08` | main/collide_moji_hud | 47 lines | an unused 8-byte pad at each of the 13 declaration positions | best 26 lines (pad after `rot`); scheduling differences remain |
| `func_8005CCF4` | main/collide_moji_hud | size | an 8-byte pad at each declaration position | 504 vs 520 B with every pad |
| `func_80017B24` | main/cd_loader | 21 lines | `buf` as `u32`, `s32`, declared before `db` | 21 lines and 260 vs 268 B each time (`a2`/`a3` swapped) |
| `func_8001AA8C` | main/cd_loader | 5 lines | `s16 *state = Sound_sequence_fade` held across the `SsSeqPlay` calls (addr-across-call) | 5 lines, as with the plain store. The documented match uses `*(s16 *)(snd + 0x12)` with `snd = Sound_control`, a `u8[]`: a cast store wider than the object (D16) |
| `func_80100A7C` | st16/flight_scene_cues | 14 lines | the `~2` mask parked in a local (parked-const), at entry (`u32`, `s32`) and in the branch | size change at entry; 14 lines in the branch |

## Rows left FUNCTIONAL without a try (the triage)

| Function | Unit | Reason |
|---|---|---|
| `func_800221E0` | main/world_draw | 2 lines: the original never writes the vector's `pad` before `lwc2` (the excluded `unset-local` class) |
| `func_80027678` | main/world_draw | 2 lines: a fixed game-variable address by `lui`/`ori` (a `MEMMAP_PTR` constant, refused 2026-11-04; no allowed class) |
| `func_8010DD20` | st0a/woods_boss | 4 lines: the original passes `w3` as the unused second argument of `func_8010E95C(StgRec *, u8 *)`; matching it needs an int-to-pointer argument or a prototype change (`narrow-param` / `unprototyped-args` territory) |
| `func_8001DD88` | main/load_stream | 15 lines: the halfword `D_80098198` is read back over its two byte stores (`cast-read`) and its addressing is a D1 question |
| `func_80102E3C` | st1c/museum | 19 lines: one `sw` each over halfword pairs (cast word stores, refused 2026-11-04; D16) |
| `func_8010CF78` | st1d/gunner_and_patrol | size: the original stores two call results to stack words never read (write-only locals, no allowed class) |
| `func_80057A24` | main/collide_moji_hud | 11 lines: the match needs `func_8001DA8C` to return a value, a prototype change over 53 files (an open question to the user) |
| `func_80101CC0` | st02/opening_flight_scene | 42 lines: the permuter's zero form repeats a condition and reuses a store temp (permuter noise, not an honest form) |
| `func_80011DA8` | logo/main_80011A64 | 59 lines: the match needs word stores over byte globals (D16, `docs/hard.md`) |
| `func_80116C10` | st1a/actor_chaser | as written byte-identical, but its word stores go over `StgRec` pad bytes (D16) |
| `func_8010F110` | st14/boss_and_lake_group | as written byte-identical, but it reads a word over `pad502` bytes (`cast-read`) |
| `func_80108EDC` | st1b/walker_talk_actor | as written byte-identical, but it reads a halfword over `f4E0` bytes (`cast-read`) |
| `func_8002FA38` | main/model_tables | as written byte-identical, through a `MEMMAP_PTR` fixed game-variable address (refused 2026-11-04 / 11-09; no allowed class) |
| `Cd_enqueue_4_id` | main/cd_loader | as written byte-identical, with word accesses in place of `CdRequest` fields (a D10 comment; no allowed class) |
| `func_80102864` | st1d/stage_entry_and_path_actor | 12 lines in the real build (the census's 1 was relocation noise); not tried |

The other workable rows were not tried in the time box: of the 128, 69 change size when unwrapped as written (a few of them are tried above), and the rest of the measured ones differ by 18 to 474 lines.
`func_8002196C`, `func_80024BAC` and st05 `func_8012A16C` differ only in register allocation (18 to 22 lines) and are the next
permuter candidates. st1a `func_80116874` (the twin of st13 `func_80100CA0`, F789) was not on the list. The st13 form (a
`StgTabRec *` formed at entry, `f10` stored in each branch) should match it too.
