# m7-fableswarm2: one-off Fable promotion swarm (9 FUNCTIONAL rows, 4 promoted)

One wave of 6 Fable 5.2 medium workers (user go 2026-12-07 08:1x), each in its own worktree `~/MML1-fsw2/wN` on branch `fsw2-wN`,
all from BASE `e76d0933c5` (which holds the swarm's claim row). Integrated by m7-fsw2wrap1 on lane `farmhits` (BASE `ce3046ad6b`):
the four branches with commits were merged in the order w5 (9e17073be2), w3 (6f68592776), w1 (889cdb7786), w4 (75adf0940d), with no
conflict; `fsw2-w2` and `fsw2-w6` have no commit and were not merged. 4 rows are promoted (1 MATCHING, 3 FAKEMATCH), 5 stay FUNCTIONAL.
Figures are `tools/diff.py` differing lines (linked; `--nonmatching` where the row says so), all measured in MJS jobs. Active minutes
are the workers' own figures; wall time beyond them was MJS queue.

| Row | Function | Size | Start -> best | Forms | Outcome |
| --- | --- | --- | --- | --- | --- |
| F002 | main `Debug_draw_crash_screen` | 1228 | 196 -> MATCH | 78 | **FAKEMATCH(carry-temp, edited body)** ab1633055c |
| F032 | main `Backdrop_draw_layers` | 1320 | 174 -> 38 (0 only with three new absolute externs) | 50 | FUNCTIONAL (F032-Q1 (b), user 2026-12-07 11:5x) |
| F050 | main `Model_draw_billboard` | 1344 | 216 -> MATCH | 92 | **FAKEMATCH(ps1-split, edited body)** 139c8d1317 |
| F072 | main `func_80049C54` | 1036 | 26 -> MATCH | 10 | **FAKEMATCH(ps1-split, edited body)** e9b772d200 |
| F086 | main `Moji_cmd_B8_answer_list_build` | 928 | 55 -> 35 (`--nonmatching`) | 36 | FUNCTIONAL (near-match) |
| F135 | st02 `Stg_scene_step_start` | 792 | 42 -> 3 (0 only with a two-argument call) | 9 | FUNCTIONAL (F135-Q1 (b), user 2026-12-07 11:5x) |
| F148 | st05 `Stg_landing_sequence_step` | 792 | 20 -> MATCH | 11 + 2,608 enumerated orders | **MATCHING** bfb7491ef4 |
| F152 | st05 `Stg_hit_spin_step` | 980 | 23 -> 2 (0 only with a comma and a parked zero) | 36 | FUNCTIONAL (F152-Q1 open) |
| F246 | shl_0d `Shl_append_beam_segments` | 776 | 4 -> 2 (maspsx tool gap) | 43 | FUNCTIONAL (tool gap) |

## F002 main `Debug_draw_crash_screen` (1228 B), worker w3: FAKEMATCH

196 (BASE; astrafar3b's best 44) -> 0, 78 forms in 4 batches, about 75 active minutes (165 wall). Levers, all needed together: the frame
as three locals in asm order (`CrashNames names`, a 0x40 record block-copied from a record-typed extern; `u32 cursors[2]`; `CrashTcb
regs`, the whole 0xC0 kernel TCB, block-copied by `regs = *tcb`); scratchpad byte 0 read in place each time (no pointer local; cse
makes the one hoisted `s6`); `(cause >> 2) & 0xF` at each use (no pre-loop `code`: 78 -> 9); `db = &Display_buffers[buf]` as in
`Game_run_frame_loop`; the break code dispatched by `switch` in the reused column variable `num` ([M14]; if/else 16, own variable 26);
`page = region = 0;` and `for (i = 0, num = 0; ...)` (9 -> 4); last, the `name` temp read before the `Debug_text_page[0] = 0` store plus
the `pos` temp of the title row's position (4 -> 0). Plain forms stop at 4 lines. Outcome: FAKEMATCH(carry-temp, edited body)
ab1633055c, functest kept. MJS: 261207-084010-8f7579 (runner fault), 261207-084634-e31d3b, 261207-090058-88909e,
261207-091730-8cbc25, 261207-092358-1a3f2c, finish 261207-094413-d7db0a, 261207-105923-99688e.

Integration rule check (m7-fsw2wrap1, [M3]/[P13]/[P3]): kept. The `CrashNames` extern is the table's real type (16 PS1 addresses,
`PS1_LAYOUT` 0x40), allowed by [M3]; `CrashTcb` is an honest full layout of the same kernel record whose two-field view `Tcb` the
thread setup uses (gp = `reg[28]`, sr = `reg[35]`: the offsets agree), so neither is a dishonest view; merging the two types is
struct work, carried. Both temps (`pos`, `name`) are named in the marker as the carry-temp device, an allowed [P3] class; [M37 Q2]
is not claimed.

## F032 main `Backdrop_draw_layers` (1320 B), worker w2: stays FUNCTIONAL

174 -> 0 (byte-exact, `make check` green in a job-local tree) only with three more `absolute_externs` for `game_800203A8.c`
(`D_80098934`, `Backdrop_frame_count`, `Backdrop_parallax_drift`); 38 (1,316 B) without them (fablepass9's best: 35 at 1,324 B / 38 at 1,320 B). 50 valid
forms, 80 active minutes. New levers: the row/column origin as `(s16)(py / 32)` and `-(s16)(py % 32)` (closes fablepass9's row-start
residue); the three globals as scalars addressed absolutely (with `[]` the `++`/`-=` share an address register and the tail reloads
the buffer pointer: exactly the 38 lines). The form still has 3 devicelint D16 cast-wide-store word stores into the SPRT and the camera
block's byte-offset reads. Outcome: FUNCTIONAL, body untouched; F032-Q1 (b) (user 2026-12-07 11:5x) keeps it FUNCTIONAL. MJS:
261207-084203-d9fdd7, 261207-085236-5009cd, 261207-085559-251fa6, 261207-090541-1f61ac, 261207-091607-352b1a.

**Deviation (rule breach, recorded):** in job 261207-091607-352b1a the worker ran `git commit --no-verify` inside the job's throwaway
scratch clone so the range lints had a revision to read. The commit held only `src/` and `config/` edits, never reached a worktree or
branch of the repo and was discarded with the job's scratch, but CLAUDE.md golden rule 1 says never to use `--no-verify`. The next
swarm brief should say "never `--no-verify`, even in a job clone".

## F050 main `Model_draw_billboard` (1344 B), worker w1: FAKEMATCH

216 (committed body; astrafar3b's best 2) -> 0, 92 forms, about 85 active minutes (205 wall). Levers, all needed together: the record
stays behind the table's `u8 *rec`, its words read as scalar words through `PS1_GET_BYTE_QUAD_WORD` (a struct-member read of the
colour word let cc1 hoist it above the ordering-table slot store: astrafar3b's 2 lines); typed `POLY_FT4 *p` + `SVECTOR v[3]`, depth
stored by one chained assignment after x, y, depth are read from `mac[]` in order; a `packet_addr` local with `p` assigned after the
scratchpad store of the bumped pointer; texture words stored u0..u3 with no carried word; `u16 clut`; the `shift` local read after the
first depth test in the scaled arm; `PS1_SET_TAG_WORD` + `PSX_LINK` in place of `addPrimLen` (devicelint D17). Measured not to work:
sibling packet pointer 6, no shift local 4, shift read at the top 19, lwc2 through a record offset 9, `u32 clut` 9, combined else
test 6, typed scalar colour 36, chain in other orders 4+. Outcome: FAKEMATCH(ps1-split, edited body) 139c8d1317; 1707c0079a renamed
the locals and `fakematch --check` refused a body change after promotion, so 47a19821a6 restored them: the net naming change is the
comment and the naming row (readable locals in a FAKEMATCH body would need a ruling; carried). MJS: t1 261207-083718-ddbc94
(cancelled at 22 of 109), t2 261207-084616-57de81, t3 261207-085742-0422e0, t4 261207-091541-33bce2, t5 261207-092711-2598d8,
finish 261207-094915-531c81, tip 261207-105608-33039d; 1707c0079a's run 261207-102602-a66778 (cancelled).

Integration rule check (m7-fsw2wrap1, devicelint D17 / [P4]): kept; the four stale `Model_draw_billboard` rows of
`config/lint_baseline/extentlint.main.game_800203A8.yaml` (byte-offset reads the new body no longer has) were removed (ecf9e2a79c).

## F072 main `func_80049C54` (1036 B), worker w4: FAKEMATCH

26 -> 0 (plain-mode MATCH), 10 forms, about 55 active minutes. The lever that matched: the sibling shape of `func_80048EA4` /
`Map_probe_ceiling`: cell record, chain, boxes and parts through `MapCell`/`MapChain`/`MapBox`/`MapPart` (`include/mapcoll.h`) with a
separate `chain` pointer and the walk `if (ent->parts != 0) do { ... } while (ent->parts != 0)`, `ent++; continue;` on a refused box,
`do { ... part++; } while (--cnt != 0)`. Header-only typing with the old `for`/`while` loops or without the separate chain pointer all
stay at 31. Lint round: the file's cast macros `SP16`/`SPU16` replaced by `PS1_GET_SCRATCH_HALF`, `PS1_GET_BYTES_S16` and the
`SVECTOR` view at `MAPCOLL_SP_POINT`; `param` u16 -> u32 (formlint). Outcome: FAKEMATCH(ps1-split, edited body) e9b772d200, functest
kept, no naming pass ([P1]). The branch is four commits (240c3d8a52, f8e17db9ea, 2e22404ade back to BASE's body, e9b772d200); only
the tip passes every lint, and its tree equals f8e17db9ea's. **f8e17db9ea's message cites a wrong MJS ID ("261207-093716"); the real
MATCH run of the final body is 261207-093856-9bc693** (history not rewritten). MJS: 261207-082519-8db9c8, 261207-083720-3617e2,
261207-085359-4a1b10, 261207-090303-33c124 (first MATCH), 261207-091624-da86d2, 261207-093856-9bc693, 261207-095821-768ff4,
tip 261207-103817-31373a.

Integration rule check (m7-fsw2wrap1, FP8-Q1): kept. `PS1_COPY_OVERLAP` is its only overlap device and `tools/fakematch.py`
`SCOPED_SPLIT` already lists `func_80049C54`; the other macros (`PS1_GET_SCRATCH_HALF`, `PS1_GET_SCRATCH_WORD`, `PS1_GET_BYTES_S16`)
are registered scratchpad access macros, the same set the MC-Q1 siblings in the file use; no baseline rows were added.

## F086 main `Moji_cmd_B8_answer_list_build` (928 B), worker w4: stays FUNCTIONAL

55 -> 35 under `--nonmatching` (score 2220 -> 850; 916 vs 928 B); of the 35, 30 are display lines of relocations and jump targets, the
real difference is 5 lines in the first tail copy. 36 forms, about 80 active minutes. New levers: no `pos` variable in the tail
(`slot->w6C` read at each use: 55 -> 48); from `-dL` loop dumps, the original loop must hold about 100 to 116 RTL insns, which one
`Moji_list_items[Moji_list_count] = i; Moji_list_count++;` per accepting branch gives (5 adds, 109 insns; with plain
`Moji_list_index == 1`): loop and prologue match (48 -> 35). Tail forms that did not move it: early returns with one shared store block
(48), `count--` (41), arms flipped or `?:` (35), the stores inside each arm (44 to 59). Outcome: FUNCTIONAL, body untouched (near-match).
**Carried lever (jump.c cross-jump):** the original keeps both identical "text base non-zero" arms and shares only the `Moji_script_table`
arm and the five stores; ours shares the non-zero arm. In jump.c's cross-jump pass that needs the join label before the stores to be
one the pass made itself (jumps to a new label are not in `jump_chain`). Not tried: a `-dj`/`-dJ` dump of jump2, the tail reached from
both copies by another control shape (a `switch` on the count), `entry` held in two variables. The best body is in the worker report
(MJS 261207-090303-33c124, variant 86-A1-5adds-nopos). MJS: the F072 jobs above up to 261207-095821-768ff4.

## F135 st02 `Stg_scene_step_start` (792 B), worker w6: stays FUNCTIONAL

42 -> 3 with an admitted-shape body (796 vs 792 B); 0 only with the two-argument call. 9 forms, about 30 active minutes. Levers: an
unset local `s32 cd_extra; PS1_RESIDUE(cd_extra);` in place of `= 0`, in 4 placements: all 3 lines (the residue is `move a2,s1`
before `jal Cd_enqueue_2`); `player = D_800B51B0` in case 0: no effect alone; fablepass10's order `D_800C356C = 2` ahead of
`Stage_request_stage = 3`: needed in every best form. **Carried lever (stale-arg):** the original passes only a0, a1 and leaves a2 as
residue; the two-argument call through a cast matches, refused by [M7] and [P5] `incompatible-call` (MC-Q2's `PS1_CALL_STALE_ARG`
is scoped to main `Map_trigger_lookup`). F135-Q1 (b) (user 2026-12-07 11:5x): keep FUNCTIONAL. MJS: 261207-083522-bd3e62,
261207-095211-71eaab.

## F148 st05 `Stg_landing_sequence_step` (792 B), worker w5: MATCHING

20 -> 0 (plain `tools/diff.py`, guard removed), 11 forms by hand plus an in-job enumerator, about 85 active minutes. Levers: the
typed view `LandingActor.cycle` / `.segments[].pad` for the raw +0x440 / +0x186 views (codegen-neutral, 20 = 20); separate natural
tails, no `goto set_height` (22-23); the enumerator (cc1 + objdump per variant, about 630 compiles in 3 min) over every placement of the
three 16.16 conversions after their stores (315 + 315 orders: best 14); then a hill-climb over full statement orders of states 4 and 5,
constant stores permuted too ([M7]): state 4 matches with `prev_anim_id, vel_y, f56, f09` then the conversions in x, y, z order (309 of
1,924 orders), state 5 with `f09, prev_anim_id, vel_y`, the conversions, then `state = 1` (no `counter` temporary). Outcome:
MATCHING bfb7491ef4, naming pass 7c56810318, formlint f237921ffd, devicelint D9 comment 8708669231. W5's full `make pc-san-test`
on 4 cores hit the 3600 s deadline (0 failures in 779 functions); the sanitized `--only` run passed (261207-134429-ef39aa); the
integration tip runs it on 8 cores. MJS: 261207-083243-324670, 261207-084224-bd23ab, 261207-091732-a97157, 261207-092715-062071,
261207-095149-160255, tip 261207-120758-718872.

## F152 st05 `Stg_hit_spin_step` (980 B), worker w5: stays FUNCTIONAL

23 -> 0 only with an unruled device; best admitted-class form 2 lines (score 400). 36 forms, about 45 active minutes. Levers: a
non-const parked zero `reach` assigned late in `effectPos.x += (rsin(h) * reach) >> 12` (5 types, 4 placements, 9 shapes): always 2
lines (`lhu` for `lh` on the two reloads: cc1 narrows the sum to HImode); `const s32 reach = 0`: MATCH, but folds like the literal
`* 0` (D2, refused at 0a717778d1); two statements `rsin(h); effectPos.x += reach;`: 2 lines. **Carried lever (comma + parked zero):**
`effectPos.x += (rsin(h), reach);` with the late non-const zero matches (the comma blocks the narrowing); no ruling admits it ([P5]
device-unruled; `parked-const` alone leaves 2 lines). F152-Q1 is open; FUNCTIONAL meanwhile. MJS: 261207-084224-bd23ab,
261207-091732-a97157, 261207-092715-062071, 261207-095149-160255.

## F246 shl_0d `Shl_append_beam_segments` (776 B), worker w6: stays FUNCTIONAL

4 -> 2 (768 vs 776 B), 43 forms, about 75 active minutes. The C side is done: one reused `u8 step_index` assigned before each endpoint
group (in place of the `end_step`/`start_step` pair) closes the `ori v0,s0,1; andi v1,v0,0xff` register pair; families measured: raw
s32/u32 start with `(u8)` at use 29 (4 loop-only), truncated value in a word variable 48, one shared raw `index` 4, `segment_offset |= 1`
5, u16 start with `& 0xFF` 4; a `cc1 -da` read shows BASE's start step as a global QI pseudo preferring v1 through its zero-extension.
**Carried lever (maspsx hi/lo hazard nop):** the 2 lines left are the two hazard `nop`s after `mflo; lw; mult` that maspsx does not
emit (toolgap1, `docs/hard/hard-m7-toolgap1.md`); a maspsx patch that emits them would promote it. Outcome: FUNCTIONAL, body untouched.
MJS: 261207-083522-bd3e62, 261207-084436-8db38e, 261207-085250-4a434d, 261207-090131-7a1e54, 261207-091605-0391e9 (failed: the
worker's harness regex, no forms run), 261207-091909-0198ed (dumps), 261207-092844-ef3828, 261207-094534-f2e698.

## F032 lever (absolute_externs)

Carried for a ruling: `absolute_externs: [D_80098934, Backdrop_frame_count, Backdrop_parallax_drift]` for `src/main/game_800203A8.c` makes F032 byte-exact
(evidence 261207-091607-352b1a); F032-Q1 (b) refused it for now, and the form still needs its D16 stores and byte-offset reads typed.

## Swarm-wide notes

- Integration (m7-fsw2wrap1): `make check` byte-identical at each merge commit; the stale tier comments in the F072 and F148 functest
  headers and in `Debug_mem_view_draw`'s comment were fixed (99f7cea177).
- Carried: unify `Tcb` and `CrashTcb` in `src/main/game.c` (struct work, own commit); a ruling on readable locals in a FAKEMATCH body
  (F050); the F086, F135, F152, F246 and F032 levers above.
