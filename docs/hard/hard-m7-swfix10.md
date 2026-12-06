# hard.md continued: m7-swfix10

(`docs/hard.md` is at the 512 KB limit of `tools/check_hygiene.py`; this section continues it, as `docs/hard/hard-m7-swfix9.md` does.)

## m7-swfix10 (swfix lane, r1): main's next easiest functions

Converted (MATCHING, 12 functions): `Thread_close_slot` (`game.c`), `func_8001E390`, `func_8001E3F0`, `func_8001DFEC` (`game_8001DDE4.c`), `func_8006849C`, `Scene_start_takeoff_script` (`game_envelope.c`),
`func_80019AA4`, `Music_set_stage13_sequence`, `Music_set_stage1B_sequence` (`game_80017618.c`), `func_8001FC50` (`game_8001F23C.c`), `func_80036A88` (`game_800358F0.c`), `StgFx_step_growing_model` (`game_80043F34.c`).

What made the matches:

- **The result variable takes the call's answer first** (`func_80019AA4`, `Music_set_stage13_sequence`, `Music_set_stage1B_sequence`, `func_8001FC50`): `s32 val = Sce_flag_test(0x35) == 0; if (val) { val = 0xFFFF; } else { val = 0x2D; }`.
  The ternary, a plain `if`/`else` on the call and a separate temporary all give the value `v1` (or `s0` across the call) where the original keeps it in `v0`, the register of the call's result. The permuter found this
  form for both `func_80019AA4` and `func_8001FC50` (score 0 in a few minutes); it is the same blocker the swfix8 notes list for `func_8001997C` and the FUNCTIONAL `func_8001FB24`, but the cure there is not the same
  (see below).
- **`func_8001FC50` keeps the expanded test** `if (c != 0 && c >= 0) { if (c < 4) ... }` (the original's branch shape, measured): the outer test as `c > 0` gives 3 differing lines (80 B against 84),
  the range flattened to `c > 0 && c < 4` gives 7 differing lines (76 B against 84). The comment at the function says so.
- **`func_8001DFEC`**: the record base is kept in a pointer variable (`recs`), the slot byte read through `(recs + idx * 0x14)[0]` and the call made with `recs + idx * 0x14` again, and the table word (`Scene_slot_actors[slot]`) read
  *before* the `|=` on `Scene_spawned_actor_mask`. Every form with one `rec` pointer ends with a `move a0, v0` too few (size 120 against 124 B). Found by the permuter (score 0 after about 6 minutes at `-j 6`).
- **`func_8006849C`** is `func_8006890C`'s sibling; the record tests the word at +0xC, not the one at +0x10 (a field `word0C` in `StateRec`).
- **`Scene_start_takeoff_script`**: `D_800BC7F0` has to be declared as an incomplete array: as a scalar the store goes through `$gp` (the file is `-G32`).
  `StateRec` grew a field at +0xA4 (`wordA4`, layout size 0xA8: it is a prefix of the actor record).
- `func_8001E390`, `func_8001E3F0`, `Thread_close_slot`, `func_80036A88`, `StgFx_step_growing_model` matched at the first try. `func_8001E3F0` calls `func_800179FC(void)` although the asm sets `a0`/`a1`; the C leaves them out.

The ones that stay `INCLUDE_ASM`:

- **`func_8001EB98`** (`game_8001DDE4.c`, 116 B: spawns a record like `func_8001EAE8`, clears bit 0x20 of the actor's byte +6, puts the table word `Scene_slot_actors[rec[0]]` back): best **3 differing lines, score 20**: the second read of
  `rec[0]` goes to `v0` (the actor pointer is dead by then), the original uses `v1`. `act[6] &= 0xDF`, `act[6] = act[6] & 0xDF`, a loaded byte in a temporary, `func_8001EAE8(rec)[6]` without a variable, `*rec` for the index,
  a `s32 *` view of the table and a pointer to the slot all give the same code. Two permuter runs (6 min at `-j 8`, 10 min at `-j 4`, about 40,000 iterations): nothing below 20.
- **`func_8006888C`** (`game_envelope.c`, 48 B): `if (rec->word10 == 0xA) func_80101D94();`, a call of the **st18 overlay function** at its fixed address from main. Main's C has no way to call an overlay function by address (Done in m7-farmhits10: MATCHING behind `PC_HOOK(st18_pool_slot_make)`.)
  (`PC_HOOK`s in `src/pc/runtime/hooks.c` exist for the SUPPORT entries only); not attempted, not this lane's (`src/pc/`).
- **`func_8001F580`** (`game_8001F23C.c`, 100 B): the asm passes its first argument (a halfword id) on to `Pool_free_below_entry_area`, which ignores it (`void Pool_free_below_entry_area(u8 *unused)`); matching it needs `(u8 *)id`, an
  integer-to-pointer cast the 64-bit PC build rejects. Not attempted.
- **`func_80031E60`** (`game_80031618.c`, 144 B): the one-window twin of the FUNCTIONAL `func_80031DCC`/`func_80031EF0` (`docs/hard-ptrorder.md`): the same result-register blocker. One try in the plain form (28 differing lines,
  size 148 against 144 B); not worked further, as the two siblings took a 30-minute permuter run each.
- **`func_8001997C`** (`game_80017618.c`, 40 B), a new idea from this task: the flag test in a variable first, as for `func_80019AA4` (`val = (s8)D_800C1B63[0] == 1`: 5 lines, size 44 against 40 B), and the compare constant
  as the result variable (`s32 val = 1; if ((s8)D_800C1B63[0] == val) val = 0x29; else val = 0x108;`: 7 lines, score 45): both worse than the swfix8 form (3 lines, score 15, the value in `a0` where the original has `v0`).
- Not attempted (other lanes' files or earlier notes): the functions of `game_8002D004.c`, `game_80037534.c`, `game_800485E4.c`, `game_800203A8.c` (card lane), `func_8003354C` (overlay prototypes), `func_80017668` (loads `$sp`), `func_80064BB4`
  and `func_80064FF0` (dead, user decision), `func_80045FE4`/`func_80046008` and `func_8001DD88` (scored in swfix9).

## Lessons

- **A function stored in a dispatch table gets the table's handler type, even when it ignores the argument.** `Music_set_stage13_sequence`/`AA4`/`AE0` sit in `D_800823A0`, called through `StageHook` (`void (s32)`), and `func_8001FC50` in
  `Actor_kind_handlers`, called through `ObjCall` (`void (ObjHdr *)`); the r1 conversions took `(void)` and were incompatible indirect calls on the PC build (r2: `s32 unused`, `ObjHdr *unused`, same bytes). Check
  `tools/tablecheck.py` (overlay tables), and for main's own tables the dispatcher's call type (`StageHook`, `ObjCall`, ...), before choosing a signature. tablecheck's normal scope does not cover main's own tables.
- "projection distance", not "fog slope": the second argument of `SetFogNear(a, h)` is `h` (`include/psyq/libgte.h`); the depth-cue coefficient is computed from both.
