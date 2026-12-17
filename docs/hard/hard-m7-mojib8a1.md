# F086 Moji_cmd_B8_answer_list_build, cross-jump lever (B5)

**FUNCTIONAL retained.** The count-switch lever untried in fableswarm2 w4 tied the best known form at 35 differing lines (916/928 B, score 850); 124 switch forms in all, none produced the target store join. Task m7-mojib8a1 r1 (mml-coder7, Astra max; tail triage tailtriage2 H2/B5). Trials ran on lane7 053241b082, where the function's body is identical to mml1-1.0's (the task's Step 0 merge was refused by the coder's sandbox, so nothing else was edited). Copied from the task report by the orchestrator.

`src/main/game_800485E4.c`, 928 B. Earlier work: `docs/hard/hard-m7-fableswarm2.md`, `docs/hard/hard-m7-mojicmd1.md`.

The historical job `261207-090303-33c124` was no longer available from MJS. `86-A1-5adds-nopos` was reconstructed from `docs/hard/hard-m7-fableswarm2.md` and the checked-in body. The loop has five accepting append sites, preserves the list-1 count rollback and uses the plain equality test. The tails reread `slot->w6C` instead of caching the cursor. Counts 1–4 select byte 7 relative to the cursor minus the count. Count zero selects byte 2. Other counts and entry 255 advance the cursor by seven. The target has two separate nonzero-base halfword loads, one shared `Moji_script_table` fallback and a common group of five stores.

The comparisons and trace runs used `tools/mjs/run.py` with `--code-portable -d -c 4 -m 8G -t 15m`, `bash -ec` and pipefail. Each ran `ninja -j4`, `ninja -j4 expected` and a Python harness. For each temporary C form, `gprobe.compile_c` used the unit compiler and `NON_MATCHING`. The harness called `tools/diff.py` via `diff.diff_function` and `diff.verdict(nonmatching=True)` for F086 against the expected object with fresh ELF and original addresses, with name-only mode disabled. All counts are displayed diff lines, including relocation and branch target differences.

### Count dispatch and shared tails

MJS `261215-144405-d5c2db` ran the checked-in control (57 lines, 920/928 B, score 2220), the reconstructed seed (35 lines, 916/928 B, score 850) and 48 switch trials. The seed reproduces the prior best measurements. The switch trials represent 44 distinct C forms because the four `to0` pairs have identical exits.

| Switch | Copies | Shared stores | Shared fallback | Both shared |
| --- | ---: | ---: | ---: | ---: |
| 1D0 | 39/43 | 48/52 | 58/62 | 60/62 |
| 10D | 55/51 | 63/60 | 76/69 | 66/68 |
| D0 | 35/39 | 44/46 | 54/57 | 55/55 |
| 0D | 58/67 | 65/65 | 72/68 | 66/66 |
| guard0 | 45/44 | 56/55 | 65/65 | 63/63 |
| to0 | 43/43 | 52/52 | 62/62 | 62/62 |

Cells give `break` / `return 1` exits. 1 groups cases 1–4, D is default and 0 is case zero in source order. With no explicit 1 group, D handles the small counts with an unsigned less-than-five test. `guard0` handles counts at least five first. `to0` dispatches through three labels. The Copies column keeps both complete tails. The remaining columns use forward jumps to the common stores, to the fallback with its stores, or to both labels, respectively.

`D0-copies-break` tied the seed at 35 lines and 916 B, score 850. `D0-stores-break` reached 928 B with 44 lines still different. The `cc1 -dj -dJ` dumps explain the tie. Before cross-jumping, D0 has two fallback references and two store groups. In `jump2` both nonzero paths reach L661, the fallback is L567 and the stores start at L581. The seed does the same at L657/L569/L583. Even with an explicit store join in `1D0-stores-break`, both nonzero paths converge at L664 before L589 (48 lines, 936 B). These labels are local to their respective dumps. The auxiliary assembly suffix counter printed zeros and was discarded.

### How the two cases reach the stores

MJS `261215-151310-b8f518` retained the D0 switch with the range check inside default. Each row names the two copies in small-count / zero-count order. Plain computes the address in either arm then stores. Inside moves the stores into each arm. Inverted tests the fallback first. Early returns after the nonzero stores. For rows 8–15 and 25–27, a jump goes forward from the first copy to the corresponding code in the second.

Columns BB, RB, BR and RR select break (B) or return (R) at each case exit. E returns on a skipped entry or count before the lookup. Split gives the zero case its own byte variable, with BB exits. Rows 16–24 put one copy of the stores after the switch. Each path marked “out” breaks to those stores. The opposite path stores and returns inside the switch. Skips return directly in these rows. Dashes mark combinations omitted because a shared lookup uses one entry variable or because the switch already requires fixed exits.

| Job tag | Routes | BB | RB | BR | RR | E | Split |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | Plain / plain | 35 | 35 | 35 | 35 | 39 | 45 |
| 1 | Inside / plain | 44 | 49 | 44 | 45 | 48 | 55 |
| 2 | Plain / inside | 59 | 59 | 59 | 59 | 60 | 68 |
| 3 | Inside / inside | 48 | 48 | 48 | 48 | 50 | 57 |
| 4 | Inverted / plain | 40 | 40 | 40 | 40 | 44 | 48 |
| 5 | Plain / inverted | 43 | 43 | 43 | 43 | 47 | 50 |
| 6 | Early / plain | 73 | 73 | 68 | 68 | 76 | 77 |
| 7 | Plain / early | 78 | 78 | 75 | 75 | 81 | 82 |
| 8 | Fallback jump / plain | 43 | 45 | 43 | 43 | 47 | – |
| 9 | Nonzero jumps to stores / plain | 40 | 43 | 40 | 41 | 44 | 50 |
| 10 | Fallback jumps after lookup / plain | 36 | 39 | 36 | 37 | 40 | 47 |
| 11 | Both jump / plain | 40 | 42 | 40 | 42 | 52 | – |
| 12 | Fallback jump / inside | 54 | 54 | 54 | 54 | 56 | – |
| 13 | Nonzero stores in arm, fallback jumps / plain | 43 | 45 | 43 | 43 | 47 | – |
| 14 | Nonzero stores in arm, fallback jumps / inside | 54 | 54 | 54 | 54 | 56 | – |
| 15 | Both jump to fallback or its stores / inside | 43 | 47 | 43 | 47 | 47 | – |
| 16 | Nonzero out / both out | 54 | – | – | – | – | 63 |
| 17 | Both out / nonzero out | 62 | – | – | – | – | 69 |
| 18 | Fallback out / both out | 69 | – | – | – | – | 73 |
| 19 | Both out / fallback out | 69 | – | – | – | – | 73 |
| 20 | Nonzero out / nonzero out | 64 | – | – | – | – | 70 |
| 21 | Fallback out / fallback out | 71 | – | – | – | – | 74 |
| 22 | Nonzero out / fallback out | 79 | – | – | – | – | 83 |
| 23 | Fallback out / nonzero out | 85 | – | – | – | – | 87 |
| 24 | Both out / both out | 48 | – | – | – | – | 57 |
| 25 | Each nonzero jumps to second stores, first fallback stores locally | 40 | 43 | 40 | 41 | 44 | 50 |
| 26 | Each nonzero jumps to second stores, fallback jumps to second lookup | 40 | 42 | 40 | 42 | 52 | – |
| 27 | Fallback jumps / early with fallback after the test for a nonzero base | 69 | 69 | 66 | 66 | 73 | – |

All 124 forms differed. The four ordinary exits in row 0 reached 35 lines (916 B, score 850). Splitting the entry variable in 0-split gave 45 lines. Rows 11 and 26 BB/BR had the lowest score, 680 (40 lines, 916 B), still with a merged nonzero path. Row 10 BB/BR gave 36 lines and score 710 at 948 B, keeping two nonzero loads but also two `w48` stores. Only rows 3, 12 and 14 had the candidate `jump2` counts of two halfword loads, one fallback and one `w48` store.

### Full store paths

The supplementary job compared `jump2` branches and stores with the access order in the final objects for eight measured forms. Both timed-out attempts printed the same observations. In the expected object both nonzero paths have their own unsigned halfword load, and the five stores run once in order (`w48`, `w6C`, `color`, `colorSet`, `b72`).

- 0-bb and 11-bb share all five stores. They also combine the nonzero loads into one.
- 3-bb, 3-e, 3-split, 12-bb and 14-bb retain two loads and one table lookup. The three byte clears occur separately on each of those three paths. Only the two word stores join. In 3-bb the fallback is at L565 and the shared word stores are at L652 and L651. The single `w48` count alone missed the duplicated clears.
- 10-bb keeps two loads by doing the entire first nonzero store group separately, with the clears ahead of the word stores. The remaining paths share all five stores.

None of these switch arrangements produced the target join.

MJS GAP: stuck job 261215-153929-00e0be (portable preparation 261215-152546-6ae9ca succeeded). MJS marked this supplementary trace failed, timeout exit 124 after 15m47s (15:41:05–15:56:52). The job log records 489.9s bootstrap, all eight traces and code-entry exit 0 in 56.6s.

MJS GAP: stuck job 261215-155813-d66511, same-key `--rerun-failed` of 261215-153929-00e0be. MJS again reported failed, timeout exit 124 after 15m08s (15:59:59–16:15:07). Its log records 567.8s bootstrap, the same eight traces and code-entry exit 0 in 131.9s. Both are scheduler failures. The observations above come from their retained logs. Stopped after two infrastructure failures. MJS needs to account for staging and completion time within the job limit or reconcile the terminal timeout with the completed entry logs.
