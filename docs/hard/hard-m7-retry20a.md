# m7-retry20a r1: match retry of the st19 FUNCTIONALs up to 600 B

Lane 4 (mml-coder4), base `965a91122`, no master merge, measured 2026-11-08. Figures come from `tools/diff.py FUNC --nonmatching --unit st19/<file>`:
differing lines, score, built and expected bytes. Score 5 with one line is a relocation-name line only, so the bytes are identical.

Open questions named below (the brief forbids both forms for now):
- **Q1**: a sub-record pointer computed once and only passed to calls (the retry18a/18b form).
- **Q2**: a generic halfword-pair word store (the pairstudy1 `STG_SET_HALF_PAIR` form).

Result: 22 functions in the pool, 2 MATCHING (one family), 20 unchanged. No function in the pool was skipped: `git diff --name-only master...<branch>` for
farmhits, decomp, lane3, lane6 and swfix named none of the four st19 files.

## MATCHING

| Function | File | Form |
|---|---|---|
| `func_8010522C` | `st19/near_actors_and_gun_foes.c` | `STG_SET_SCALEZ_COLOUR(rec, 0x200, 0)`, then `f15E` on top as in the original (precedent: scalez3a) |
| `func_801074A4` | `st19/near_actors_and_gun_foes.c` | the same; family twin of `func_8010522C`, in the same commit |

## Unchanged

| Function | File | Committed body (lines / score, bytes) | Forms tried this round | Why it misses |
|---|---|---|---|---|
| `func_801137F0` | `script_actors.c` | 5 / 25, 132 / 132 | `->f4E0` read at the call: 13 / 739, 120 / 132 | Q1: the target keeps rec+0x4E0 in a saved register from before the state test, and it is only passed to calls. Without that local, 12 B short |
| `func_80113350` | `script_actors.c` | 2 / 10, 144 / 144 | read at the call: 13 / 739, 132 / 144 | Q1, as above |
| `func_80113548` | `script_actors.c` | not measured | read at the call: 17 / 973, 168 / 180 | Q1, as above |
| `func_80113874` | `script_actors.c` | 8 / 40, 188 / 188 | read at the call: 17 / 954, 176 / 188 | Q1, as above |
| `func_8011327C` | `script_actors.c` | 3 / 15, 212 / 212 | read at the call: 17 / 973, 200 / 212 | Q1, as above |
| `func_801135FC` | `script_actors.c` | 8 / 40, 224 / 224 | read at the call: 19 / 1159, 212 / 224 | Q1, as above |
| `func_80113708` | `script_actors.c` | 8 / 40, 232 / 232 | read at the call: 19 / 1159, 220 / 232 | Q1, as above |
| `func_80113460` | `script_actors.c` | 12 / 539, 120 / 132 | none new (rows in earlier hard docs) | Q1: the only permuter match needs a pointer only passed to a call; the device-free body is 12 B short |
| `func_80113134` | `script_actors.c` | 1 / 5, 188 / 188 | macro for the +0x15C cast: 1 / 5, identical bytes with `sub` kept. Macro and `->f4E0` read at the call: 10 / 529, 176 / 188 | Q1: the macro removes the cast but the +0x4E0 pointer is only passed to a call |
| `func_80113930` | `script_actors.c` | 1 / 5, 180 / 180 | none new | Q1: `sub_rec` is formed before the calls and passed once |
| `func_80113048` | `script_actors.c` | 1 / 5, 236 / 236 | none new | Q1: `blk` (+0x4E0) is only passed to the last call. Twin of `func_80114CC0` |
| `func_80114CC0` | `group_actors.c` | 0 / 0, 236 / 236 | none new | Q1, as `func_80113048` |
| `func_80114DAC` | `group_actors.c` | 0 / 0, 180 / 180 | macro with the pointer kept: MATCH. Macro and `->f4E0` read at the call: 10 / 529, 168 / 180 | Q1: only the pointer passed once to `func_80114FC4` keeps it matching |
| `func_801039B8` | `st19/near_actors_and_gun_foes.c` | not re-measured before the macro | macro: MATCH | Q2: a cast word store over `f64` and `f66` (and further cast stores at +0x74, +0x2C8, +0x2CC) stays. Only the macro may be a cast store |
| `func_80107724` | `st19/near_actors_and_gun_foes.c` | 9 / 45, 372 / 372 | macro: 9 / 45, no change | Q2: cast word stores over `f360`/`f362` and `f37C`/`f37E`, and further cast stores at +0x358, +0x35D, +0x388, +0x38C |
| `func_80110630` | `sparks_and_particles.c` | 1 / 200, 148 / 148 | none new: earlier rounds used up typed callback, split flow, switch and goto forms | The target reloads a0 in the `jalr` delay slot, and the C keeps a0 live and leaves a `nop`. Every closer hit so far is UB or a device |
| `func_8010FCD4` | `sparks_and_particles.c` | 72 / 4021, 384 / 436 | none new | Parks constants across the loop and writes an uninitialised stack halfword, so no form without UB |
| `func_80101B4C` | `st19/near_actors_and_gun_foes.c` | 0 / 0, 364 / 364 | none new | D7, refused: the one-use countdown table pointer is formed before `rand()` and read once after it (family of about 17, famport3) |
| `func_8010720C` | `st19/near_actors_and_gun_foes.c` | 31 / 1158, 412 / 440 | read the target against the C; no new body | D7, refused: the target's early +0x2E8 pointer serves only the `f35E` decrement. It also computes the row index times 10 twice. A table of 10-byte rows may explain that (untried, and it would not remove D7) |
| `St19_fire_muzzle` | `st19/near_actors_and_gun_foes.c` | 25 / 148, 540 / 540 | locals declared player first, shot work second: 25 / 148, no change | The difference is an s3/s4 swap of the two pointers. The body also reads the position through a null piece (`PS1_P_LOW`) and uses byte-offset casts on the shot work, so no device-free form even if the swap closes |
