# opuspass4 bounded promotion retries

Final bounded retries: no exact result. All eight functions remain FUNCTIONAL.
BASE: `57f0e2dedb792befcbfe9f3ad1719cb9aa1df66f`.

The before and best figures below are normal-unit linked comparisons, not permuter scores.
Expected sizes come from the brief. Source-only diffs: [variants](hard-m7-opuspass4-variants.md).

| Row | Unit / function | Linked lines before -> best | Expected bytes | Recorded minutes (lower bound) | Result | Source evidence |
|---|---|---|---|---|---|---|
| F126 | src/ovl/st00/text_8010A9C8.c:`Stg_step_sprite_sequences` | 35 -> 8 | 312 | 19.65 | stopped; no exact match; final farm queue limit; stopped | variants section F126; baseline `.team/m7-opuspass4-r1-baseline-F126-base.txt` |
| F127 | src/ovl/st00/text_8010A9C8.c:`Stg_step_sprite_sequences_alt` | 35 -> 8 | 312 | 17.86 | stopped; no exact match; final farm queue limit; stopped | variants section F127; baseline `.team/m7-opuspass4-r1-baseline-F127-base.txt` |
| F125 | src/ovl/st00/text_8010A9C8.c:`Stg_step_sequences_ab` | 40 -> 12 | 360 | 17.52 | stopped; no exact match; final farm queue limit; stopped | variants section F125; baseline `.team/m7-opuspass4-r1-baseline-F125-base.txt` |
| F136 | src/ovl/st02/text.c:`Stg_step_sequences_ab` | 46 -> 12 | 360 | 16.72 | stopped; no exact match; final farm queue limit; stopped | variants section F136; baseline `.team/m7-opuspass4-r1-baseline-F136-base.txt` |
| F137 | src/ovl/st02/text.c:`Stg_step_sequences_cd` | 46 -> 12 | 360 | 6.03 | stopped; no exact match; final farm queue limit; stopped | variants section F137; baseline `.team/m7-opuspass4-r1-baseline-F137-base.txt` |
| F088 | src/main/game_800485E4.c:`Moji_cmd_CE_name_entry` | 49 -> 28 | 1316 | 19.44 | stopped; no exact match; final farm queue limit; stopped | variants section F088; baseline `.team/m7-opuspass4-r1-baseline-F088-base.txt` |
| F139 | src/ovl/st03/text.c:`St03_step_area_2_scene_select` | 37 -> 36 | 724 | 6.12 | stopped; no exact match; final farm queue limit; stopped | variants section F139; baseline `.team/m7-opuspass4-r1-baseline-F139-base.txt` |
| F082 | src/main/game_800485E4.c:`Map_trigger_lookup` | 45 -> 34 | 1140 | 19.56 | stopped; no exact match; final farm queue limit; stopped | variants section F082; baseline `.team/m7-opuspass4-r1-baseline-F082-base.txt` |

Other-pass claims in the shared main file name different bodies (astrapass6, astrapass7, astrapass8, astrapass9fix1); the brief explicitly permits this overlap. No competing body was edited. No exact-function conflict or assigned-row hit was found in the initial live-claim and two sweep-ledger checks.

Excluded diagnostics: count-before-box moves a count load across BoxTestFn; narrow scaled durations truncate; signed address arithmetic can overflow; early ID loads cross possibly aliasing counter stores; empty boundaries and manufactured union views are not eligible. Never use these as the reported best or a promotion seed.

Timing: per-row minutes above sum the measured j2841/j2845 client wall intervals (including queues) and retained local combination seconds; they are lower bounds because the initial manual experiments were not individually timed. Concurrent client minutes must not be summed as task wall time. Initial row start was 2026-12-01 12:03:53 UTC; final search ended at 13:02:01 UTC (0.969 h). The checkpoint does not preserve exact active minutes per row; this limitation is carried, not invented.

| Row | Tried | Why stopped / next lever | Final farm job (client exit 2, 300 s queue limit) |
|---|---|---|---|
| F126 | counter/cursor locals, increment widths, F1 boundaries, forward tails | two redundant argument constants remain; 8 lines / 320 B | 4pba6y1t |
| F127 | corresponding sprite forms, branch inversion, counter clear ordering | same 8-line / 320 B near-match | 4pbaal3k |
| F125 | volatile cursor, duration widths, reset/store scheduling, F1 | 12 lines / 360 B; load-delay/branch schedule | 4pba96ew |
| F136 | same sequence-family forms | 12 lines / 360 B; family has no exact form | 4pb8r0l4 |
| F137 | sequence forms plus local honest typedef in scratch | 12 lines / 360 B; schedule remains different | 4pb8qkv1 |
| F088 | latch width, loop shape, index lifetimes, snapshot/F1 forms | 28 lines / 1308 B; no exact normal-unit result | 4pbcw8od |
| F139 | shared tails, transition factoring, branch forms and F1 | 36 lines / 728 B; no new argument or address round trip allowed | 4pb933t9 |
| F082 | matrix pair macros, store order, shared tails, position and loop forms | 34 lines / 1144 B; preserve count read after opaque callback | 4pbct44i |

All baseline runs: `.venv/bin/python tools/diff.py FUNCTION --nonmatching --unit UNIT`, retained in `.team/m7-opuspass4-r1-baseline-FNNN-base.txt`; DIFFERENT is the expected attempt outcome. Best variants were compiled with `gprobe.compile_c` using the unit compiler and `permute.single_function_source`, then measured with `diff.diff_function` against the normal linked unit. The appendix retains one measured source-only best per row. Scratch comparison listings were not committed.
Final farm commands: `.venv/bin/python farm_seed_final.py SEED FUNCTION UNIT FNNN-final`, invoking `tools/permute_farm.py FUNCTION --unit UNIT --time 15m --cores 1 --deadline 1050 --queue-wait 300 --workdir TASKDIR`; all eight clients exited 2 with no candidate. j2845 wrapper exit 0 only means the batch collector finished. j2841 supplied five nonzero-score results; F127 queue-limited and F137 failed its scratch typedef validation. No suite was run.

Production bodies, fixtures and tiers remain unchanged. No promotion commit, MATCH claim or fixture claim is made. Remaining rows return to the pool; future exact F1/volatile/narrow-latch forms require the appropriate FAKEMATCH marker and focused fixture evidence. The task closes after the final bounded pass instructed by the resumed checkpoint; it does not claim the approximately 3.5 h budget was exhausted.
