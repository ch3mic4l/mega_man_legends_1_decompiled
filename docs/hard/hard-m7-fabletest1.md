# m7-fabletest1 r1: shl_05 `Shl05_initialize_shot` promotion trial (fable-max, 2026-12-04)

BASE `6ccaf1a605` (master), branch `fabletest`. Every build and lint ran as an MJS job on a committed revision (`--home-only`).

**Result: still FUNCTIONAL.** The body is a byte match (linked) and clean under every lint as `FAKEMATCH(ps1-split, edited body)`.
One ruled question holds it: the signed player byte +0x51E indexes the eight-row table `D_80089C6C`, the user ruled that the 0..7
range must be proved, and the proof is not complete. This task narrowed the proof and did not close it.

## The three history items of the brief

| Item | Answer |
|---|---|
| The +0xC8 store (rul28b r2) | Closed. With `PS1_SET_HALF_BYTE_BYTE(shot->fC8, shot->fCA, shot->fCB, 0, 0, 0)` ([M34]: a named macro for a constant word over three real fields) the body is `MATCH` (job M0). Promoted, it links byte-identical: `make check` green in jobs T1 and T2. |
| The index range (promo5 question 2) | Ruled: the eight-row extent is not enough, a proved range is required ("The index range" below). Not proved here. |
| The `(s16)` cast at the contact test | Allowed. It is a formlint `NEEDED` site with its figures in a comment ([P19]); formlint in jobs T1 and T2: "cast `(s16)` removed: 3 differing lines, size 616 -> 612 B; comment: yes". The callee returns `s32` and the original tests only the low halfword of the result, the width evidence [M3] asks for. The cast is none of the [M1] scheduling devices, devicelint reports nothing on it, and the MATCHING sibling `Shl05_update_flying_shot` has the same test with the same comment. |

## The index range

### What is ruled

- `docs/hard/hard-m7-promo5.md:80` asked whether the 8-row extent is enough or a proved 0..7 range is needed.
- User, 2026-11-29 09:4x (`docs/hard/hard-m7-fnlstage8.md:63`): keep both functions FUNCTIONAL, as recommended at `:67`, "until that
  bound is proved or the user explicitly admits the translated lookup".
- `docs/hard/hard-m7-fnlmain1.md:30`: "Require the bound proof or a defined fallback with the same PS1 instructions and a boundary test."
- `docs/hard/hard-m7-fnltriage1.md:78`: "+0x51E bound NOT PROVED ... Retain FUNCTIONAL (P5 bound-overrun)". [P5]
  (`docs/lane-rules-promotion.md:225`) lists `bound-overrun` under "Never FAKEMATCH, stay FUNCTIONAL".
- FC-Q1, user 2026-11-30 (`docs/hard/hard-m7-fnlcensus1.md:87`; this function is row F244, `:82`): "NO to all 18 groups; keep the rules."

So the rules settle the question: no MATCHING and no FAKEMATCH without the proof or a new user ruling.

### Proof state

The writer inventory and its two open obligations are in `hard-m7-fnlbound1.md` and `hard-m7-fnlbound2.md` (verdict NOT PROVED). I
read both against this tip and tried to close the obligations. They are not closed: what is left needs every message script decoded
(106 parse opcodes with operands of different lengths, about 83 handlers; the repo has no script decoder) and then a walk over the
scripts' control flow. That did not fit the time box.

Checked on this tip (C lines; FUNCTIONAL bodies are relied on as written, and the one whose order matters, `Moji_run_windows`, was
compared with the original):

1. Every assignment to the text flags word `D_80098A58` is in `src/main/collide_moji_hud.c` or `src/main/start_menu.c` (`:111`,
   `:209`, bit 14 only). No overlay assigns it, no label names a byte or a half of it, and every function whose asm names it has a C body.
2. Bit 17, the bit the enhancement step tests, is set by three statements only: `Moji_cmd_D4_call_by_weapon_row` (`:7046`),
   `Moji_cmd_D9_choice_answer` (`:7176`) and `Moji_cmd_E2_answer_branch` (`:7549`). D9 sets it from bit 27 (window 0 is running)
   with no price test (`:7175-7179`). It is cleared at `:7040`, `:7043`, `:7178`, `:7596`, `:7612`, by `Moji_stop_slot`
   (`:4692-4695`) and by the two whole-word clears (`:4582`, `:4679`). `Moji_run_windows` keeps it (`:4743`). The other whole-word
   writes (`:6780`, `:6783`, `:7419-7425`) rebuild the word from its old value and change only the low byte and bit 30.
3. The three handlers are reached only through the command table `D_8008A91C` (the table names each once; nothing calls them
   directly), and one dispatch only uses the table: `Moji_run_windows` (`:4781`).
4. **A text start refused under the load flag cannot leave bit 17 set.** `func_8005382C` refuses a start when the word has bit 22
   or the load flag `Frame_skip_scene_draw` is nonzero (`:4599`). The flag is set at two places only (`src/main/cd_loader.c:616`, `:652`;
   cleared at `:677`, `:694`, `:722`, `:740` and `src/main/game.c:238`, `:414`; no overlay and no asm-only function names it). Both
   call `Moji_work_stop_all()` just before (`:614`, `:650`), which zeroes the word (`collide_moji_hud.c:4679`). `Moji_run_windows`
   returns before its loop while the flag is set (`:4740-4742`; the original tests the flag before its first store), so by item 3 no
   handler can set bit 17 again until the flag is cleared. This settles the load-flag case of fnlbound2's obligation A ("which
   earlier or background text can still run when a start is refused"): none can while the flag is up. What runs after the flag
   drops is case (b) below.
5. Left of obligation A: (a) a start refused through bit 22. No statement names bit 22; the shifted forms (`0x08000000 >> slot`,
   `:4655`, `:4748`) reach it only for a slot number of 5 and the windows are 0..4 (`:4745`), but several callers pass a slot that is
   not a constant, and those are not traced. (b) A second window, active at the same time, whose script runs D9 or E2 between the
   enhancement text and the step that tests bit 17.
6. Obligation B is unchanged: the E4 / EC answer swaps can store into the player's weapon bytes, and their targets depend on list
   cursors and the shared scroll value.

For a later ruling, two facts that are not a proof:

- MATCHING code in main already reads these signed level bytes with no range test (`src/main/camera.c:57-90`:
  `Player_refill_selected_weapon`, `Weapon_get_slot_hit_value`, `Weapon_get_slot_max_charge`, `Weapon_get_slot_range`,
  `Weapon_get_attack_frame_offset`). Their form differs: the table address is a PS1 address read from a table (C1, `PS1_P`), not a
  declared C array, so no declared extent is exceeded.
- `D_80089C6C` is one of a run of adjacent 0x40-byte per-weapon tables in main's data; on PS1 an index outside 0..7 reads the
  tables next to it. The PC build compiles the `NON_MATCHING` body, so it holds this lookup today whatever the tier.

## Forms measured

Trial revisions are unreferenced commits made only for a job (never merged; their job refs expire). M0 and T3 keep the
`#ifdef NON_MATCHING` wrapper and use `tools/diff.py --nonmatching`; "promoted" means the body moved out of the wrapper and linked.

| Job | Revision | Form | Result |
|---|---|---|---|
| M0 `261204-220017-a14bd2` | `15806a59ef` (master's code) | master's FUNCTIONAL body | `MATCH` |
| T1 `261204-221058-d15d7d` | trial `944df8f720` | master's body promoted, no marker; the byte read is the hand cast `((s8 *)(PL_WORK *)D_800B51B0)[0x51E]` | `make check` green (251 files), `MATCH`; formlint 0 plain matches, 1 `NEEDED` with its comment; devicelint 0 findings; extentlint 0; xdeclcheck 0 new; tablecheck clean; `git diff --check` clean |
| T2 `261204-221103-1fd7a7` | trial `1ad749416f` | named field `PlTail.f51E` read through `PS1_GET_S8_SCALAR`, marker `FAKEMATCH(ps1-split, edited body)`, promoted | as T1, and `make pc-check` clean (228 files) |
| T3 `261204-221107-d967a4` | trial `9e8fc24bf4` | T2's code kept FUNCTIONAL (the body committed here, comments apart) | `make check` green, `MATCH`, `make pc-check` clean, functest `shl_05_Shl05_initialize_shot` PASS (432 checks) |
| T4 `261204-223336-50ed80` | trial `b8273d025e` | plain named read `((PL_WORK *)D_800B51B0)->f4F4.f51E`, three times, promoted | no match: 23 differing lines, 620 vs 616 B |
| T5 `261204-230440-e8eee4` | trial `f5a1cfb03a` | typed pointer local `s8 *level`, set to `&((PL_WORK *)D_800B51B0)->f4F4.f51E` after the three copies of `velocity` and read as `*level` (kept FUNCTIONAL) | no match: 31 differing lines, 596 vs 616 B |

`tools/fakematch.py --check --range 6ccaf1a605` exits 1 in T1 and T2 with 39 findings (73 baseline findings skipped). The two
outputs are the same apart from the scratch path, and no line names `shl_05/landing_shot.c`, `Shl05_initialize_shot` or `plwork.h`; T1
has no header change and T2 has it. The whole-tree check without a range (`make hygiene`) reports none of them. So the 39 are
inherited, not demoted ([P19]).

One finding was mine. At aff5948268 the FUNCTIONAL comment named the marker word in prose, and `tools/fakematch.py --check` takes
any comment with that word for a marker in the wrong form (`src/ovl/shl_05/landing_shot.c:76`; the range check had 40 findings and
`make hygiene` failed on this one, MJS 261204-230438-c298cb). 8f62b80eec rewords the comment and changes no code token. At
8f62b80eec `make hygiene` passes, with `fakematch --check: 0 finding(s), 71 baseline finding(s) skipped` (MJS
261204-233722-dde4b4). In that job the range run of the same tool died of a segmentation fault in the lint process after 385
output lines, each equal to the complete run's at aff5948268 with the shl_05 line gone: a crash, not a finding. Run again on its
own at the same revision, it ends with `fakematch --check: 39 finding(s), 73 baseline finding(s) skipped` (exit 1, MJS
261204-235905-48b72d), and its output is T1's line for line (the scratch path apart).

How I read the forms:

- **The hand cast read (master's body) is not a form to promote.** devicelint does not flag it (T1), but only by its shape: D22
  (`tools/devicelint.py:3613-3652`) looks for a dereferenced pointer cast over byte-offset arithmetic and skips a base whose own
  type is bytes, and this read is a subscript of a double cast over the `u8[]` symbol `D_800B51B0`. By its wording [M39] refuses a
  byte-offset cast read on a typed record, and D22's advice is "use the typed field/index, or move an admitted access into a
  registered ps1-split accessor". MATCHING `Shl03_initialize_shot` (`src/ovl/shl_03/trail_shot.c:92`) has the same kind of read; not
  touched here.
- **The named field needs a device.** The plain field read does not match (T4): the original forms the byte's address once and
  loads the byte through it for each axis. `PS1_GET_S8_SCALAR` (`include/ps1ops.h:189`, a registered ps1-split macro) gives that
  code, which makes the function `FAKEMATCH(ps1-split)` with its functest kept ([P4]). The twin `Shl09_update_attachment_matrix`
  (`src/ovl/shl_09/attached_effect.c:329-346`) has this form already.
- **A typed pointer local does not help.** [M14] allows a one-use pointer local set once from a global when the asm holds that
  address in its own register, with no call between set and use. The original does hold the byte's address in a register of its
  own, formed after the last call before the three reads. The build with such a local is 20 bytes shorter than the original (T5),
  so the question whether [M14] covers a local set in mid-function does not arise. T4 and T5 are the two plain forms tried with
  the named field; neither matches.

This branch commits T3's code with reworded comments and one compile-time line more, the offset assertion: `include/plwork.h`
names the byte (`s8 f51E`, 80648e4502) and the FUNCTIONAL body reads it through `PS1_GET_S8_SCALAR` (aff5948268; its comment
reworded in 8f62b80eec). Each commit was checked on its own afterwards: `make check` is green at 80648e4502 (MJS
261204-230538-ceb41d), at aff5948268 (261204-230438-c298cb) and at 8f62b80eec (261204-233540-dc0200, which also has `MATCH`,
`make pc-check` clean, the functest PASS with 432 checks, and formlint, devicelint, extentlint, xdeclcheck and tablecheck clean).

## For the promotion commit, once the range is settled

1. Move the body out of `#ifdef NON_MATCHING` with the marker `/* FAKEMATCH(ps1-split, edited body): ... */`, and keep the functest
   and its row in `src/pc/functest/main.c` ([P4]). T2 is this state and is lint-clean.
2. Lower the shift census list for `src/ovl/shl_05/landing_shot.c.o` in `config/shift_acknowledged.us.yaml` (`abs-sym.bss` 8 to 6,
   `abs-sym.data` 6 to 0: the notes `make check` printed in T1 and T2; `tools/absrefs.py --update`).
3. The twin `Shl09_update_attachment_matrix` (byte +0x53C) is held on the same ruling; one proof task or one ruling covers both.

## Stops

- The promotion stops at the ruled range proof (above). No device or form change can pass it.
- Plain MATCHING stops at the byte read: the named field does not match as a plain read (T4) or through a pointer local (T5).
- The proof stops at the message scripts: obligations A (b), A (a) and B need a script decoder.
