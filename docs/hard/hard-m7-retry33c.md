# m7-retry33c r1: the last rows of retry33a's list (farmhits)

The rows of m7-retry33a's list (`/home/chris/MML1-lane4/.team/retry33a-list.tsv`, 128 workable rows) that neither retry33a (57 rows)
nor retry33b (59 rows) handled: 12 rows. When retry33b ran, all 12 were in files lane4 changed. retry33a's work has since landed on master,
so this range starts with a master merge (`5c914a8d4`). r1 left st14 `func_801059A8` alone because lane4's m7-bytepair1 changes its file;
the section-level rule decides (bytepair1 touches only `func_801023E4`, and `tools/branchclash.py` is clean), so m7-retry33cfix r1 worked it.
`Cd_enqueue_4_id` is not counted: m7-retry33a already asks about it (its report, Q3), so it is off this list. That leaves 11 rows. Measured with `tools/diff.py FUNC --unit U --nonmatching`; "lines" are the
differing lines it counts, sizes are ours / the original's.

Every row stays FUNCTIONAL. Ruling pending (retry33b review finding 1): a new body that matches only through an allowed FAKEMATCH device
is not promoted. It is recorded below so it can be applied at once if the user allows it.

## FAKEMATCH candidates (ruling pending)

| function | unit | as written | form | result | device classes |
|---|---|---|---|---|---|
| `func_80115F34` | st06/leashed_scene_actors | 11 lines, 108 / 116 B | `StgTabRec *tab_rec = (StgTabRec *)((StgRec *)hdr)->f4E0;` at the top, then the body as written with `((StgRec *)hdr)` casts, and `func_80116AD4((StgRec *)hdr, tab_rec)` at the end | byte-identical (116 B) | `D7`: the +0x4E0 address is formed in the `jalr`'s delay slot and held in s1 across the state handler and `func_80032488` (two calls, so the 11-11 D7 R2 one-call allowance does not cover it). With a `StgRec *r = (StgRec *)hdr` local instead of the casts: 12 lines, 124 / 116 B (r and hdr in separate saved registers) |

## Misses (tried, no byte-identical form within the allowed classes)

| function | unit | as written (lines / score, size) | best (lines / score, size) | forms tried | why it misses |
|---|---|---|---|---|---|
| `func_80102B54` | st1d/stage_entry_and_path_actor | 48 / 675, 512 / 520 | 32 / 470, 508 / 520 | (a) the point as `&rec->f180[i]` (48); (b) the point read as `rec->f180[i].vx` directly, plus the carry temp `next = rec->state + 1` before the f00 clear in case 2 (32 / 470; the carry temp is worth 6 lines: 38 / 510 without it); (c) the row index as `sub->f52 & 7` twice, `s32` row index, `u8` point index (32 each); farm permuter `l8s2b4ic` on (b) (8 cores, 1,700 s, 272,153 iterations): best 40, only through a `u8` narrow copy of the row index used for the `.pos` read (a refused device, no allowed class), not 0 | the original computes `(f52 & 7) * 10` twice (into v1 for the `.idx` byte, into v0 for the `.pos` words); cc1 shares it. The case 2 and point-read differences are gone in (b), which also needs the carry-temp class (so it would be a candidate, not MATCHING) |
| `func_801059A8` (m7-retry33cfix r1) | st14/stage_objects | 71 / 2561, 828 / 864 | 61 / 1264, 840 / 864 (honest); 40 / 782, 864 / 864 with the refused pad read | (a) the as-written call with the z words built as `vz \| pad << 16` (measure only): 67; (b) the cgen1h st1a order: entry pointer `e = &ents[i]` inside the `if`, `yaw = e->f0` first and `yaw <<= 7` after the first `rcos`, two height locals, a `u8` brightness from an if/else: 61 with the honest call; (c) (b) plus the pad read: 40, every one in the argument block before the `jal` (the `lhu` order of the eight halfwords and the brightness spill) | the target passes each `SVECTOR`'s never-written `pad` as the upper half of the z words (`lhu 0x1E` / `0x26`). Only two forms produce that: reading the unset pads (the unset-local class, never a FAKEMATCH) or calling `func_80105D28` with by-value `SVECTOR`s (cgen1h: 1 line on st1a), which changes the 248 B frame family's signature (never-touch in this brief). Permuter not run: neither block is a device it may search away |
| `func_8001CC7C` | main/cd_loader | 33 / 1313, 232 / 228 | 33 / 1313 | `extern volatile u8 Cd_read_loc[]` (unchanged) | the original rebuilds the addresses of `Cd_read_loc` and `Cd_result` (`lui`/`addiu`) before each call; cc1 keeps them in saved registers (s1, s0). No allowed class addresses an address being formed again |

## Rows left FUNCTIONAL without a try (the triage)

| function | unit | measured | reason |
|---|---|---|---|
| `func_8001B33C` | main/cd_loader | 20 / 682, 152 / 168 | the only matching form walks one sequence pointer past the 32-byte slot table into the flag word (bound-overrun class, never a FAKEMATCH; m7-names16-r1fix2) |
| `func_800176DC` | main/cd_loader | 28 / 1150, 116 / 88 | the original's eight block temporaries skip the free a3 (hand-written register use, cgen1b / retry23e); no allowed class addresses register choice |
| `func_80038648` | main/camera | 86 / 3778, 628 / 588 | the original addresses `Camera_work`'s record through one base register (`+0xC`, `+0x10`, `+0x14`, `+0x48`, `+0xE0`) where the C uses separate scalar externs (`D_800A3964`...); typing that shared global is struct work, not a device (solsw41/57: the closer forms use refused scalar-array aliases) |
| `func_80100920` | st1d/stage_entry_and_path_actor | 117 / 7248, 1436 / 1304 | far off: ours copies the vectors through a stack temp, the original reads the record's words in place; word views throughout (retry2a, stageasm23) |
| `func_80037FB4` | main/camera | 106 / 6176, 908 / 880 | measured only: solsw96 tried 12 forms (best 86 / 3843); frame, input copy, shift and trig allocation differ, no allowed class addresses them |
| `func_8003A918` | main/camera | 122 / 8694, 808 / 780 | measured only: solsw96 tried five forms, none better |
| `func_80018BB8` | main/cd_loader | 171 / 2460, 1620 / 1624 | measured only: 86 of the 171 lines are register renames; regperm3's permuter (1,260) got there only through invented guards, a `do { } while (0)` and a one-use `P_TAG *` together, still far from 0 |

Off this list: main `Cd_enqueue_4_id` (byte-identical as written through a raw `u32` word view over `CdRequest`'s `s32` fields, the
11-11 Small Q4 refusal); m7-retry33a's report already asks about it (Q3), so this task asks nothing new.

Closure (r1 + fix r1): 11 rows: 1 FAKEMATCH candidate (ruling pending), 3 misses, 7 triaged; 12 tries (r1 9, fix r1 3), 0 MATCHING,
0 FAKEMATCH, no new question. The 12th try reached the brief's early stop on the list's last row.
