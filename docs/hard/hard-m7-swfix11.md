# hard.md continued: m7-swfix11

(`docs/hard.md` is at the 512 KB limit of `tools/check_hygiene.py`; this section continues it, as `docs/hard/hard-m7-swfix10.md` does.)

## m7-swfix11 (swfix lane, r1): main's next easiest functions

Converted (MATCHING, 12 functions): `func_800629F0`, `func_80062A50`, `func_80062C6C` (`game_8006259C.c`), `Scene_prepare_takeoff_entry_1`, `func_80068BE4` (`game_envelope.c`), `Effect_scale_spray_step` (`game_80047318.c`),
`Thread_reload_current_program` (`game.c`), `StgFx_spray_hop`, `StgFx_spray_tumble`, `StgFx_spray_test_reach` (`game_80043F34.c`), `Stage_set_apple_market_sound_ids` (`game_8001F23C.c`), `Weapon_step_special_recoil` (`game_800426F8.c`).

What made the matches:

- **Handler tables are `u32` code addresses** (`func_800629F0`, `func_80062A50`, `func_80062C6C`): `extern u32 D_8008DBE0[5]` and `PS1_FN(InitFn, D_8008DBE0[i])(rec)`. The first compile used `void (*D_8008DBD4[])(s32 *)` (the codegen is the
  same) and `make pc-check` refused it (`extern-ptr`, C1/C8): the swfix10 dispatch-table lesson, for tables, again.
- **`func_80062A50`/`func_80062C6C` share one record** (`ChannelBlock`): a word, a union word/byte at +8 and five 8-byte channels whose first word is also a byte (`union { s32 word; u8 mode; }`); the clearing function stores
  words, the setup function bytes, so the union is what keeps the stores `sw` and `sb`.
- **`Scene_prepare_takeoff_entry_1`, `func_80068BE4`**: the `StateRec`/`StateSub` handlers of swfix10. The sub-record whose flag bit is cleared (+0x24) and the one that is only flagged last (+0x30 / +0x2C) go through a second pointer
  variable (`flagged`), the ones that get state words through `sub`; with one pointer the registers swap (`v1`/`a0`, 6 differing lines in `Scene_prepare_takeoff_entry_1`). `func_80068BE4` has to read `rec->sub28` again for its second step
  (a local cached across both steps differs by 14 lines, commented). `StateSub` gained `w20` (+0x20).
- **`Effect_scale_spray_step`**: `step` has to be a `u8` (as `u32`/`s32` the `andi` goes and the function is 192 B against 196), and the row index `step * 8` has to be written out at each use: with one `s32 i` local the row table reads go
  through `a1` and a `move` appears (10 differing lines). The word table `Effect_scale_spray_row_word14` is read as `*(u32 *)((u8 *)Effect_scale_spray_row_word14 + i)` (byte index; the byte tables are separate symbols).
- **`StgFx_spray_test_reach`**: the comparisons are written with the *player-side sum on the left*: `(u32)(dx + reach + 0x32) <= (u32)(reach * 2 + 0x64)`. The mirrored `(u32)(reach * 2 + 0x64) >= (u32)(...)` gives the same
  instructions in another order (37 differing lines, 40 after dropping the `twice` local), and `reach` has to be an `s32` (a `u16` local adds an `andi`). `reach * 2` is written at each use, not kept in a local.
  This is probably the missing piece of the FUNCTIONAL `Stage_effect_pickup_test` (same test, `game_80043F34.c`, best 10 differing lines): not tried here (the cap was 12), worth one go.
- **`StgFx_spray_tumble`** is `func_80046890`'s body (same matrix copy, `rand()` turn, `ScaleMatrix`) and matched with that function's text, including its `int ystep` local. **`StgFx_spray_hop`** is the twin of `func_8004678C`
  (an `s32` angle local, as formlint wants).
- **`Thread_reload_current_program`** (`PCopen`/`PCread`/`PCclose` development loader): matched at the first try; the incoming `a0` is the file name (`char *name`), so there is no move before the call, and the thread slot is re-read from
  `Thread_current_slot` for the last call (the symbol), after being read through `MEMMAP_PTR(THREAD_CURRENT)` earlier (the literal).
- `Stage_set_apple_market_sound_ids` (a jump-table switch) and `Weapon_step_special_recoil` (a phase switch with a fall-through pair) matched at the first try.

The ones that stay `INCLUDE_ASM`:

- **`Thread_load_slot_program`** (`game.c`, 228 B, the loader of `Thread_reload_current_program` for slot `idx`): on the final tree **7 differing lines (score 50)**: the three `addu at` of the slot-indexed reads come out `addu at, at, s0` where the original has
  `addu at, s0, at` (the index register first). Tried: `D_801F8100[idx].image`, the same through a `(u8 *)&D_801F8100[0].image` cast with the index on either side, `(D_801F8100 + idx)->image`, `idx[D_801F8100]`, two separate byte
  symbols `D_801F811C`/`D_801F8114`, a named `off = idx << 7` (worse: 18 lines, 232 B), and an 8 min permuter run at `-j 6` (37,000 iterations, nothing below the start). The rest of the function is identical.
- **`func_80012988`** (`game.c`, 212 B, a memory-viewer cursor): the front half (step 1/0x10/0x100/0x1000 by the pad bits) matches; the range check does not. Best **12 differing lines, score 785, 192 B against 212**:
  the original compares the new address with `sltu v0, 0x7FFFFFFF, new` (the constant in a register, the compare *not* turned into a sign test) and loads `*cursor` once per arm, joining the arms at one `limit < new`; gcc
  turns `new > 0x7FFFFFFF` into `bgez` whatever the form (`goto` version of the m2c output, `low`/`limit` locals, the test inside each arm). Permuter 7 min at `-j 6`: best score 760, the same shape. The limits 0x801FFF80 and
  0x1F800380 would also need names in `include/memmap.h` (C5) before it could be committed.
- **Not attempted** (outside the 12): `func_80068388` (276 B, a state handler writing many halfwords and bytes at offsets up to at least +0x21E of a sub-record: needs a layout for that record first), `func_80062CF0` (a switch with table walks; the m2c output is 144 lines; not read further), `func_8006227C`, `Start_buster_bars_add_equipped`, `Start_buster_bars_add_preview` (`game_8005ECE0.c`), `Effect_8A_init_rows`, `Effect_8A_step_rows` (`game_80047318.c`), `func_80067B7C` (`game_80064060.c`, 404 B).
- **Skipped by the brief** (files of other lanes): everything the `next.py` top 60 lists in `game_80017618.c`, `game_800485E4.c`, `game_8003BE40.c`, `game_8002D004.c`, `game_80037534.c`, and `func_8003354C`.

Lessons (from the review, `.team/m7-swfix11-r1-review.md`, fixed in the `(review P2|P3; m7-swfix11)` commits):

- A table whose handlers have a record type is called through that type (`BlockFn` is `s32 (ChannelBlock *)`, not `void (s32 *)`): `tablecheck` does not walk main's tables, so the call type is checked by hand against the definitions.
- New records get `PS1_LAYOUT`; player fields go through `PL_WORK`; every artificial form (a second pointer, a repeated expression) gets its comment at the line, with the measured cost of the plain form.
- Hand-declared SDK-style calls (`PCopen` ...) go into a project-authored `include/psyq/` header (`libpc.h`), never into the game file.
- Commits: one function per commit unless the asm is identical apart from immediates (`c8465ed9` combined `func_800629F0` and `func_80062C6C`, which are not a family; finding 7, waived by the orchestrator: no history rewrite).
