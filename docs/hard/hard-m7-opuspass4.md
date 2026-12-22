# opuspass4 bounded promotion retries

Final bounded retries: no exact result. All eight functions remain FUNCTIONAL.
BASE: `57f0e2dedb792befcbfe9f3ad1719cb9aa1df66f`.

The before and best figures below are normal-unit linked comparisons, not permuter scores.
Expected sizes come from the brief. Source-only diffs: [variants](hard-m7-opuspass4-variants.md).

| Row | Unit / function | Linked lines before -> best | Expected bytes | Concurrent client + local wall minutes (includes queue) | Result | Source evidence |
|---|---|---|---|---|---|---|
| F126 | src/ovl/st00/scene_actors.c:`Stg_step_sprite_sequences` | 35 -> 8 | 312 | 19.65 | stopped; no exact match; final farm queue limit; stopped | variants section F126; baseline `.team/m7-opuspass4-r1-baseline-F126-base.txt` |
| F127 | src/ovl/st00/scene_actors.c:`Stg_step_sprite_sequences_alt` | 35 -> 8 | 312 | 17.86 | stopped; no exact match; final farm queue limit; stopped | variants section F127; baseline `.team/m7-opuspass4-r1-baseline-F127-base.txt` |
| F125 | src/ovl/st00/scene_actors.c:`Stg_step_sequences_ab` | 40 -> 12 | 360 | 17.52 | stopped; no exact match; final farm queue limit; stopped | variants section F125; baseline `.team/m7-opuspass4-r1-baseline-F125-base.txt` |
| F136 | src/ovl/st02/opening_flight_scene.c:`Stg_step_sequences_ab` | 46 -> 12 | 360 | 16.72 | stopped; no exact match; final farm queue limit; stopped | variants section F136; baseline `.team/m7-opuspass4-r1-baseline-F136-base.txt` |
| F137 | src/ovl/st02/opening_flight_scene.c:`Stg_step_sequences_cd` | 46 -> 12 | 360 | 6.03 | stopped; no exact match; final farm queue limit; stopped | variants section F137; baseline `.team/m7-opuspass4-r1-baseline-F137-base.txt` |
| F088 | src/main/collide_moji_hud.c:`Moji_cmd_CE_name_entry` | 49 -> 28 | 1316 | 19.44 | stopped; no exact match; final farm queue limit; stopped | variants section F088; baseline `.team/m7-opuspass4-r1-baseline-F088-base.txt` |
| F139 | src/ovl/st03/area_spawns_and_forest_scenes.c:`St03_step_area_2_scene_select` | 37 -> 36 | 724 | 6.12 | stopped; no exact match; final farm queue limit; stopped | variants section F139; baseline `.team/m7-opuspass4-r1-baseline-F139-base.txt` |
| F082 | src/main/collide_moji_hud.c:`Map_trigger_lookup` | 45 -> 34 | 1140 | 19.56 | stopped; no exact match; final farm queue limit; stopped | variants section F082; baseline `.team/m7-opuspass4-r1-baseline-F082-base.txt` |

Other-pass claims in the shared main file name different bodies (astrapass6, astrapass7, astrapass8, astrapass9fix1); the brief explicitly permits this overlap. No competing body was edited. No exact-function conflict or assigned-row hit was found in the initial live-claim and two sweep-ledger checks.

Excluded diagnostics: count-before-box moves a count load across BoxTestFn; narrow scaled durations truncate; signed address arithmetic can overflow; early ID loads cross possibly aliasing counter stores; empty boundaries and manufactured union views are not eligible. Never use these as the reported best or a promotion seed.

Timing correction (opuspass4fix1): the old per-row figures combine concurrent j2841/j2845 client wall intervals (including queues) and retained local comparison seconds. They are neither active human minutes nor lower bounds on effort. They must not be summed as task wall time. Initial row start was 2026-12-01 12:03:53 UTC; final clients ended at 13:02:01 UTC (0.969 h). Historical active minutes cannot be recovered. All eight final clients exited 2 without searching; that pass did not fulfill the search/time obligation. The fix-round evidence below supplies additional bounded searches.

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

Production bodies, fixtures and tiers remain unchanged. No promotion commit, MATCH claim or fixture claim is made. Remaining rows return to the pool; future exact F1/volatile/narrow-latch forms require the appropriate FAKEMATCH marker and focused fixture evidence. The original pass ended before its required time box; its queue-only final pass did not complete a search. The fix round below addresses the missing time.


## opuspass4fix1 — missing-time retries (2026-12-01)

BASE `0d4acc3d587adf1e49da2855a9ad449724f19fd6` is the clean Step 0 master merge. Claim commit `42caf6ffc1` precedes these edits. The live queue and both claim sheets were checked before retries; no other holding task covered these four bodies. No production file, declaration, fixture or tier changed.

j2859 exit 0 was collector completion only: all four children exited 2 before searching (appendix patch context / import-root setup failures). They consume no searched minutes. j2861 corrected the setup and actually searched every row. Remote rc 124 is the assigned search timeout; all four clients exited 0 and returned nonzero-score candidates. j2865 exit 0 completed sequential local compile/link comparisons against the normal linked unit. All timestamps below are `date -u`, on 2026-12-01. Search activity is automated work, not human effort. Queue/client intervals and sequential local intervals are kept separate; the row allocations are approximately 40/40/25/25 minutes, not their sum as elapsed task time.

| Row | Farm client UTC start -> stop | Client minutes (concurrent; queue included) | Farm job / iterations / best permuter score | Active remote search minutes | Sequential local UTC start -> stop | Active local comparison minutes / trials | Combined automated search minutes | Outcome |
|---|---|---|---|---|---|---|---|---|
| F126 | 14:16:35 -> 14:48:13 | 31.63 | 4s6f3814 / 22,075 / 102 | 30 | 14:50:40 -> 14:59:10 | 8.51 / 370 | 38.51 | no exact match; FUNCTIONAL retained |
| F127 | 14:16:35 -> 14:48:12 | 31.61 | 4s6fgly5 / 18,338 / 102 | 30 | 14:59:10 -> 15:07:40 | 8.50 / 400 | 38.50 | no exact match; FUNCTIONAL retained |
| F137 | 14:16:35 -> 14:36:07 | 19.52 | 4s6ed8ek / 12,249 / 295 | 19 | 15:07:40 -> 15:13:11 | 5.51 / 432 | 24.51 | no exact match; FUNCTIONAL retained |
| F139 | 14:16:35 -> 14:36:20 | 19.75 | 4s6eo6t8 / 9,982 / 345 | 19 | 15:13:11 -> 15:18:41 | 5.51 / 328 | 24.51 | no exact match; FUNCTIONAL retained |

Commands: task-owned j2861 ran `.venv/bin/python /home/chris/.cache/mml-tmp/opuspass4fix1/retry.py`; each row invoked `tools/permute_farm.py FUNCTION --unit UNIT --time 30m --cores 2 --where any --deadline 1920 --queue-wait 480 --workdir TASKDIR/FNNN` (F126/F127), or `--time 19m --deadline 1200 --queue-wait 300` (F137/F139), with the same other options. Reconstructed appendix seeds passed intact `permute.check_start` before import. j2865 ran `.venv/bin/python /home/chris/.cache/mml-tmp/opuspass4fix1/followup.py`, comparing returned farm bodies, one-statement F1 boundary combinations and declaration orders, with per-row sequential limits 510/510/330/330 seconds. Every candidate was compiled via `gprobe.compile_c` using the unit compiler and `permute.single_function_source`, then compared by `diff.diff_function` against `diff.diff_elf`'s normal linked unit. Full row timings, commands and individual outcomes remain in `.team/m7-opuspass4fix1-r1-FNNN-{retry-timing,followup}.json` and `-retry-farm.txt`.

Eligibility matters more than a smaller diagnostic count. F126/F127 raw farm candidates show 5 differing lines, 316 vs 312 B, but move the first counter clear inside `ticks <= 0`; this changes behavior for positive next durations. They also expose raw pointer casts / early ID reads. Excluded, not the admitted best and never promotion seeds. The retained eligible best stays 8 lines, 320 vs 312 B for both. F137's 4-line candidate has no size pair from the comparison API; the original eligible 12-line, 360 B variant remains the claimed best pending a full size-confirmed relink. F139's 13-line diagnostic contains an introduced `inline_fn` call and no size pair; excluded. A size-confirmed raw farm diagnostic is 29 lines / 716 vs 724 B, but remains semantically unaudited. The eligible best stays 36 lines / 728 vs 724 B. Raw farm scores are not normal linked scores and are not promotion evidence. See the labeled source-only diagnostic appendix; no listing or assembly is committed.

P2: the additional searches used 38.51/38.50/24.51/24.51 automated active minutes, respectively (remote limits plus measured local intervals), with the four client intervals explicitly concurrent. No exact admitted form was found. P3: old timing labels and paragraph corrected here and in the original ignored report; no historical human minutes invented. No farm suite is required for this docs-only fix (explicit brief override). Future work: remove sprite redundant constant loads without changing counter-clear behavior, size-confirm the sequence schedule, and preserve scene call/control-flow order. All four rows remain FUNCTIONAL.
