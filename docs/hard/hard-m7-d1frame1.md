# Hard: 248 B line-slot creator x 3, per-function compiler settings (m7-d1frame1-r1)

Task `mml-m7-d1frame1-r1`, D1 amendment approved 2026-10-29 ("measure first, keep only on a gain"). Family: st0e `func_8010E2D4`,
st14 `func_80105D28`, st1a `func_801292AC` (identical 248 B bodies; see `docs/hard/hard-m7-families2.md`). The target keeps `a0..a3` in their
argument home slots (`sw a0..a3` at entry, `lw` at the use), saves only `s0-s2` (frame 0x20); every C form puts the arguments in `s` registers
(frame 0x30, 264 B). Question: does any compiler or flag make the existing C form the 248 B shape?

Method: scratch compile of the st0e C copy through the repo's own pipeline (`cc1 -> maspsx -> as`, overlay base `-O2 -G0`, aspsx 2.56),
differing lines counted as `tools/diff.py` does. The st14 copy at the base setting gives the same figures (64 lines, 264 B). st1a has no C
copy; its asm is the same function. Because no setting gained, the neighbours of a contiguous cut were not measured (nothing to cut).

| Setting (cc1 2.7.2-psx unless noted) | Lines off | Bytes (built / target) |
|---|---|---|
| `-O2` (current) | 64 | 264 / 248 |
| `-O`, `-O1`, `-O3` | 64 | 264 / 248 |
| `-O0` | 91 | 404 / 248 |
| `-O2 -fno-schedule-insns` | 57 | 264 / 248 |
| `-O2 -fno-schedule-insns2` | 62 | 264 / 248 |
| `-O2 -fno-delayed-branch` | 62 | 280 / 248 |
| `-O2 -fno-omit-frame-pointer` | 66 | 280 / 248 |
| `-O2` + any of `-fno-expensive-optimizations -fno-strength-reduce -fno-caller-saves -fno-defer-pop -fno-peephole -fno-cse-follow-jumps -fno-cse-skip-blocks -fno-rerun-cse-after-loop -fno-thread-jumps -fno-gcse -fno-force-mem -fno-inline` | 64 | 264 / 248 |
| `-G8`, `-G32` (`-O2`) | 64 | 264 / 248 |
| 2.6.3-psx `-O2` / `-O1` / `-O2 -fno-schedule-insns` | 59 / 64 / 58 | 264 / 264 / 264 |
| 2.6.3-psx `-O2 -fno-schedule-insns -fno-schedule-insns2` | 64 | 264 / 248 |
| 2.7.2-cdk `-O2` / `-O1` / `-O2 -fno-schedule-insns` | 64 / 64 / 57 | 264 / 264 / 264 |
| 2.8.1-psx `-O2` / `-O1` / `-O2 -fno-schedule-insns` | 67 / 67 / 62 | 260 / 260 / 260 |
| 2.8.1-psx `-O2` + `-fno-defer-pop`, `-fno-caller-saves`, `-fno-force-mem`, `-fno-schedule-insns -fno-schedule-insns2` | 67 | 260 / 248 |

`-fno-optimize-sibling-calls`, `-fno-regmove` and `-fno-if-conversion` are not options of this cc1 ("Invalid option").

Result: no setting reaches 248 B or fewer than 57 differing lines; the frame never drops to 0x20 and the arguments never stay in their home
slots, whatever the version, level or flag (`-G` is irrelevant: the function reads no small-data global). No cut adopted, no config change;
the three copies stay as they are (st0e and st14 FUNCTIONAL with functests, st1a ASM).
