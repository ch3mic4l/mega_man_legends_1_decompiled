# m7-retry33c r1: the last rows of retry33a's list (farmhits)

The rows of m7-retry33a's list (`/home/chris/MML1-lane4/.team/retry33a-list.tsv`, 128 workable rows) that neither retry33a (57 rows)
nor retry33b (59 rows) handled: 12 rows. When retry33b ran, all 12 were in files lane4 changed. retry33a's work has since landed on master,
so this range starts with a master merge (`5c914a8d4`), and 11 rows were workable. st14 `func_801059A8` is still in a file lane4 changes
(`text_801011D4.c`, m7-bytepair1), so it was left alone. Measured with `tools/diff.py FUNC --unit U --nonmatching`; "lines" are the
differing lines it counts, sizes are ours / the original's.

Every row stays FUNCTIONAL. Ruling pending (retry33b review finding 1): a new body that matches only through an allowed FAKEMATCH device
is not promoted. It is recorded below so it can be applied at once if the user allows it.

## FAKEMATCH candidates (ruling pending)

| function | unit | as written | form | result | device classes |
|---|---|---|---|---|---|
| `func_80115F34` | st06/text_801142A8 | 11 lines, 108 / 116 B | `StgTabRec *tab_rec = (StgTabRec *)((StgRec *)hdr)->f4E0;` at the top, then the body as written with `((StgRec *)hdr)` casts, and `func_80116AD4((StgRec *)hdr, tab_rec)` at the end | byte-identical (116 B) | `D7`: the +0x4E0 address is formed in the `jalr`'s delay slot and held in s1 across the state handler and `func_80032488` (two calls, so the 11-11 D7 R2 one-call allowance does not cover it). With a `StgRec *r = (StgRec *)hdr` local instead of the casts: 12 lines, 124 / 116 B (r and hdr in separate saved registers) |

## Misses (tried, no byte-identical form within the allowed classes)

| function | unit | as written (lines / score, size) | best (lines / score, size) | forms tried | why it misses |
|---|---|---|---|---|---|
| `func_80102B54` | st1d/text | 48 / 675, 512 / 520 | 32 / 470, 508 / 520 | (a) the point as `&rec->f180[i]` (48); (b) the point read as `rec->f180[i].vx` directly, plus the carry temp `next = rec->state + 1` before the f00 clear in case 2 (32 / 470; the carry temp is worth 6 lines: 38 / 510 without it); (c) the row index as `sub->f52 & 7` twice, `s32` row index, `u8` point index (32 each); farm permuter `l8s2b4ic` on (b) (8 cores, 1,700 s, 272,153 iterations): best 40, only through a `u8` narrow copy of the row index used for the `.pos` read (a refused device, no allowed class), not 0 | the original computes `(f52 & 7) * 10` twice (into v1 for the `.idx` byte, into v0 for the `.pos` words); cc1 shares it. The case 2 and point-read differences are gone in (b), which also needs the carry-temp class (so it would be a candidate, not MATCHING) |
| `func_8001CC7C` | main/game_80017618 | 33 / 1313, 232 / 228 | 33 / 1313 | `extern volatile u8 D_80098814[]` (unchanged) | the original rebuilds the addresses of `D_80098814` and `D_80098A98` (`lui`/`addiu`) before each call; cc1 keeps them in saved registers (s1, s0). No allowed class addresses an address being formed again |

## Rows left FUNCTIONAL without a try (the triage)

| function | unit | measured | reason |
|---|---|---|---|
| `Cd_enqueue_4_id` | main/game_80017618 | byte-identical as written (the 11 lines are relocation renderings only) | the body reads and writes the `CdRequest` node and `CD_CUR()` as raw `u32` words (`(u32 *)CD_TAIL()`, `*(u32 *)((u8 *)CD_CUR() + 8)`) over its `s32` fields, chosen for the alias class (the field form schedules the stores differently: hard-m7-mainr1.md). That is the 11-11 Small Q4 refusal (a cast at a real field's own offset and type, for its alias class), not an allowed FAKEMATCH class: a question in the report |
| `func_8001B33C` | main/game_80017618 | 20 / 682, 152 / 168 | the only matching form walks one sequence pointer past the 32-byte slot table into the flag word (bound-overrun class, never a FAKEMATCH; m7-names16-r1fix2) |
| `func_800176DC` | main/game_80017618 | 28 / 1150, 116 / 88 | the original's eight block temporaries skip the free a3 (hand-written register use, cgen1b / retry23e); no allowed class addresses register choice |
| `func_80038648` | main/game_80037534 | 86 / 3778, 628 / 588 | the original addresses `D_800A3958`'s record through one base register (`+0xC`, `+0x10`, `+0x14`, `+0x48`, `+0xE0`) where the C uses separate scalar externs (`D_800A3964`...); typing that shared global is struct work, not a device (solsw41/57: the closer forms use refused scalar-array aliases) |
| `func_80100920` | st1d/text | 117 / 7248, 1436 / 1304 | far off: ours copies the vectors through a stack temp, the original reads the record's words in place; word views throughout (retry2a, stageasm23) |
| `func_80037FB4` | main/game_80037534 | 106 / 6176, 908 / 880 | measured only: solsw96 tried 12 forms (best 86 / 3843); frame, input copy, shift and trig allocation differ, no allowed class addresses them |
| `func_8003A918` | main/game_80037534 | 122 / 8694, 808 / 780 | measured only: solsw96 tried five forms, none better |
| `func_80018BB8` | main/game_80017618 | 171 / 2460, 1620 / 1624 | measured only: 86 of the 171 lines are register renames; regperm3's permuter (1,260) got there only through invented guards, a `do { } while (0)` and a one-use `P_TAG *` together, still far from 0 |

Not worked: st14 `func_801059A8` (`text_801011D4.c` is changed by lane4's open m7-bytepair1).
