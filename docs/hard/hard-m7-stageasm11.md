# m7-stageasm11 r1: st17 `INCLUDE_ASM` functions, the rest (decomp lane, 2026-10-29)

Smallest first. Lines off = `tools/diff.py` differing lines; size = our object vs the expected symbol size (`tools/diff.py` prints a size only when the two differ, so none printed means equal).

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_8010B68C` | `orbit_actor.c` | 280 / 280 | 10 | FUNCTIONAL + functest (`st17_func_8010B68C`). A match needs a 5-argument prototype of `func_80105530` that conflicts with its definition (UB), so it stays FUNCTIONAL. |
| `func_801033E4` | `text.c` | 316 / 316 | 0 | MATCHING, device-free. |
| `func_8010A884` | `orbit_actor.c` | 328 / 328 | 20 (score 1108) | FUNCTIONAL + functest (`st17_St17_orbit_actor_append_near_points`). Register allocation and schedule only. |
| `func_80113234` | `point_actors_shots.c` | 340 / 344 | 7 (score 530) | FUNCTIONAL + functest (`st17_St17_emit_sparks_below`, four mutants killed). Variants B-J of the jitter expressions tried; the 4 B left over are the target's one extra move. The 30 min farm permuter run was not made (time box spent). |
| `func_801136C4` | `point_actors_shots.c` | 344 / 344 | 19 (score 800) | FUNCTIONAL + functest (`st17_St17_emit_sparks_negative_z`, four mutants killed). Twin of `func_80113234` with the jitter on x/y and the byte on z; the variants A/B were worse. |
| `func_8010D908` | `point_actors_shots.c` | 396 / 396 | 0 | MATCHING, device-free. Needs the load order of the `state == 0` block `base = pos.y; f13E += 1; flags = f14; f18 = 0; f1C = base` with a narrow `u16 base` (u32/s32 changes 1 line; formlint NEEDED, commented), and `f1C + (table * 0x400 >> 16)` (lh + sra 6) as in `func_8010D6EC`. |

## Not reached (3 h box spent)

- `func_80114060` (496 B; hard row in `docs/hard/hard-m7-sweep96.md`), `func_80111AB8` (668 B), `func_80115C24` (1096 B; `docs/hard.md`): not started.
- `func_801105F8`, `func_801114E4`, `func_80111780`: still skipped by the overlap guard. Rechecked 2026-10-29: their copies `st06 func_8011C0CC`, `st0b func_8010F3B8`, `st0b func_801102A4`, `st0b func_80110540` are all still `INCLUDE_ASM`.

Naming passes: `func_80118578`, `func_8010D908` (`[sym]` 77db647d5, docs/naming.md rows); `func_8010A884` (`c32044383`); `func_80113234` and `func_801136C4` already carried a comment and readable names from their FUNCTIONAL commits (naming.md rows added with the docs commit).
