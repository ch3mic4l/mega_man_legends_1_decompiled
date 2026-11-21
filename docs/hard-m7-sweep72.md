# m7-sweep72 (decomp lane, r1): hard log

Range base `616f6693`. Part 1 is FUNCTIONAL with functests, part 2 the two re-sweep aborts, part 3 the re-sweep. `tools/permute_farm.py` is not on this base: skipped.

## Part 1: FUNCTIONAL, each with a functest that catches hand mutants

| function | bytes | functest | note |
|---|---|---|---|
| `st13:func_80108B70`, `st14:func_80104B38`, `st09:func_801196C0`, `st1d:func_801113A4` | 932 / 932 / 924 / 936 | `src/pc/functest/stg_spawn_pass.c` (982 checks; one literal scene and 240 random scenes per unit, 12 model-only controls on st13 and 4 on st09) | st13, st14 and st1d have the asm of one C body (`include/ovl/stgspawnpass.h` macros; st1d spawns class 0x34, st13/st14 0x2F). **st09 is not that function** (found by the review, fixed in m7-sweep73 r1): the same pass, but its objects get class 0x21, the object index k as `f03`, the whole `kind[k]` byte as `f0C` and the offset table read at byte `4 * f03 + 8 * (s8)f0C` (0x801198A8..0x80119954); it has its own C and its own oracle in the functest (the `st9` flag of the unit). The old shared form fails the new test (27 of 982 checks); 12 hand mutants of the new st09 C are caught (class 0x2F, `f03` from the nibble or `1 - k`, `f0C` the low nibble or `| 0x80`, the table index without `f03`, with `f0C * 2`, z read from x, the rotation `<< 9`, `f0D + 1`, dz for dx). Hand mutants caught: wrong mask, dz from dy, `cell < 0`, `x <= x1`, one object, no counter bump, `f2C = rows`, `++row`, `kind >> 3`, the class byte. Not catchable (equivalent): `f0D = D_800C1B8E[0]` for the running count, `break` for `continue` on a NULL allocation, the order of `func_8002F9C4` and the `f0D` store (the double does not observe the order). Family copies st0e `func_8010D448`, st1a `func_80125E80`: still `INCLUDE_ASM`, coder3's. |
| `st1a:func_8012C1C0` | 104 | `src/pc/functest/st1a_func_8012C1C0.c` (6019 checks: 10 literal rows, 6000 random, 8 model-only controls) | the player's cell in a four-byte box. Mutants caught: shift 8, `b0` unsigned, `<=` for the x test, the z extent from `b2`, `return 1`. |

`make check` byte-identical after each. The best MATCHING forms stay in `docs/hard-m7-sweep70.md`/`sweep71.md`.

## Part 2: the two aborts

### Stage 6: `VectorNormal: the sum of squares is zero` — a PC-port bug, fixed

Cause (gdb, `func_8003A918` at `game_80037534.c:1641`, called from the stage-load pass `Light_stage_models`): the first 16-byte primitive of the first item of the fourth HED record has two equal corners, so its face normal is zero and `VectorNormal` gets (0, 0, 0). The bytes come straight from the disc (one write, `func_800176DC` from the sector buffer). The PC HLE stopped on a zero sum of squares, on the belief (docs/emulator.md, T9zz3) that the original never returns. It does: the library's code (`VectorNormalSS`, shared) for S = 0 has n = 32, table index -0x40 (it reads a halfword before the table into IR0), GPF of a zero IR gives MAC = 0 whatever IR0 is, and the shift count -1 is taken as 31 by `srav`. Measured on Redux (`tools/pc/redux_gtemat.py` with a zero vector and a vector of multiples of 0x10000): `ret 0`, the output all zero (`VectorNormalS` leaves its pad halfword), IR0 = 0x1C6C afterwards, every other register equal. The earlier "hang" was a probe artifact.

Fix (`1acf307a`): `src/pc/psyq/libgte.c` returns 0 with a zero vector (and IR0 0x1C6C); `src/pc/libgtetest/libgtetest.c` loses the two fatal cases and gets `test_vnorm_zero`; `tools/pc/redux_gtemat.py` plans the zero vectors (`make pc-gtemat` style run: 1,447 cases, VectorNormal and VectorNormalS MATCH on the return, all 64 registers and the memory); docs/emulator.md corrected. No PS1 codegen involved. Stage 6 now runs on to a real stop (below).

### Stage 18: `pc_ps1_fn: R4: 0x20001300 is not a function entry` — the forged card, not a PC bug, logged

`st12:Stg_area_handler_run` (`src/ovl/st12/text.c:111`) calls `D_80108410[D_800C1B61[0]]`, where `D_80108410` is a one-word table (`func_801007B4`) and the forged card (`--save-stage 18`, New Game's entry index 1) indexes its second word, `D_80108414`, which in the overlay's data is `0x20001300`, not code. The original reads the same word and jumps to 0x20001300 (not a code address): the stop is the forged state's, not ours. A card made in the game for stage 18 has entry 0. To reach past it the forging tool would need a `--save-entry N` (not made: `pc_main.c` `--save-stage` only sets `Game_stage`).

## Part 3: the re-sweep (`ssweep.sh N`, 20,000 frames, forged cards)

| stage | result |
|---|---|
| 6 | `st06:Stg_entry_setup` (412 B), after the VectorNormal fix |
| 9 | `st09:func_80119A5C` (756 B; a family copy of the st13 `func_80108530` GTE step, coder3's `m7-families1`) |
| 18 | abort, the forged card (above) |
| 19 | `st13:func_80105088` (1216 B) |
| 20 | `st14:func_801011D4` (248 B) |
| 26 | `st1a:func_80125840` (756 B; a family copy, coder3's) |
| 29 | `st1d:Subcity_step_spawn_nodes_or_facing_tint` (228 B) |

Next stops, easiest first: `st14:func_801011D4` (248 B), `st1d:Subcity_step_spawn_nodes_or_facing_tint` (228 B), `st06:Stg_entry_setup` (412 B), `st13:func_80105088` (1216 B). The two 756 B stops are the families lane's.
