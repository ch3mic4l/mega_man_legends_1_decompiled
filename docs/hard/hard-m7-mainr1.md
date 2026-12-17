# m7-mainr1 r1: main FUNCTIONAL functions against the 2026-11-11 rulings

Range base `0a8f1d5b3` (no master merge). Triage of main's FUNCTIONAL functions (`tools/pc/untested_functional.py --json`, 193 rows)
against the 2026-11-11 block (D7 R1/R2, carry Q1/Q2, frame R1/R2, small Q3/Q5), skipping the ruling studies' batch rows. Two
candidates: `func_8003D6DC` (small Q3) went MATCHING; `Cd_enqueue_4_id` did not match in the ruling's form.

| function | tried (each with real `CdRequest` fields for the word reads) | result | why not |
| --- | --- | --- | --- |
| `Cd_enqueue_4_id` (`game_80017618.c`, 188 B) | `node` as `CdRequest *`, `D_800989BC = CD_CUR()->arg8; D_800989C0 = CD_CUR()->argC; Cd_request_tail = ...` (the carry Q1 order) | 16 lines, score 730 | the field loads are struct references with a varying address, so cc1 may hoist them above the fixed global stores: both rise to the top of the tail and the `D_800989BC` store sinks |
| | the same with the natural order (`D_800989BC`, `Cd_request_tail`, `D_800989C0`) | 16 lines, score 730 (same code) | as above |

The original stores `D_800989BC` before it loads `+0xC`, so its read could not move above that store: either the reads were not
struct references (the committed FUNCTIONAL body's `*(u32 *)((u8 *)CD_CUR() + 12)`, a cast read with a D10 comment), or the three
globals `Cd_current_chunk_range` / `D_800989BC` / `D_800989C0` were one struct (an id and a range; both sides would then be struct references).
Neither is the carry Q1/Q2 form: carry Q2 needs a may-alias read, and a struct-of-globals type is struct work for a task of its own.
The body is unchanged and stays FUNCTIONAL.
