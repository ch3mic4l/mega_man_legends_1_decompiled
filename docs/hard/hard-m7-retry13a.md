# m7-retry13a r1: free-stage FUNCTIONAL retry audit

Base: `d1e7e8e1acb02cdb07d5563d25530258fe454a04`; no master merge.
All eight assigned bodies remain unchanged FUNCTIONAL. No new candidate form,
permuter run, compiler-setting change, source edit or fixture change was made.
The brief permits only unlogged forms opened by the November 1–4 rulings;
the audit found none for this pool. In particular, the November 4 decisions
close avenues rather than authorize another scheduling device.

## Fresh measurements and ruling audit

Figures are normal linked-resolver `tools/diff.py --nonmatching --unit UNIT`
results, after `make check` passed. Sizes are candidate / target bytes.
The initial sandbox probes failed with MASPSX `FileNotFoundError: '-G0'`;
rerunning the authorized compiler outside the sandbox produced these results.
No by-name verdict is used.

| Unit | Function | Lines / score | Bytes | Result and why no new form was tried |
|---|---|---|---|---|
| st17/scene_text_groups | `func_8010787C` | 0 / 0 | 116 / 116 | Unchanged FUNCTIONAL. The target forms +0x4E0 in the dispatcher call's delay slot and passes it once after the calls. This is address arithmetic, not the November 3 early-load exception; D7 remains refused. Final-use address was already tried (108 B). |
| st1d/enemy_shots | `Stg_actor_reaction_begin_alt` | 0 / 0 | 180 / 180 | Unchanged FUNCTIONAL. The +0x348 pointer survives animation for one +0x3F store. The three tint bytes do not supply a second reaction-tail use. Arm duplication is already present; solsw16's rerouted heading/hold accesses were rejected, so no replay. |
| st19/script_actors | `func_80113048` | 1 / 5 | 236 / 236 | Unchanged FUNCTIONAL. The one scratch difference is the section-relative helper call after other NON_MATCHING definitions change the unit layout. Even an exact linked result would retain the one-use +0x4E0 address across calls. The multi-use motion view and late argument were already measured. |
| st19/script_actors | `func_80113460` | 12 / 539 | 120 / 132 | Unchanged FUNCTIONAL. The current final-use typed address already removes D7. Restoring the target's early saved +0x4E0 pointer gives only one argument pass and is still refused. Switch/condition forms were already tried. |
| st1a/terminal_messages | `func_8012C1C0` | 17 / 405 | 104 / 104 | Unchanged FUNCTIONAL. Separate player-array loads, byte sign extensions and register order remain. The newly allowed consumed-local reuse was already tried in singlerule1: 18 lines / 150, not a match; masked forms 20 / 355, 112 B. Old 15-line source commentary is historical, not this fresh measurement. |
| st0f/area_spawns_and_near_actors | `func_80103A74` | 40 / 1623 | 452 / 436 | Unchanged FUNCTIONAL. Current direct tail access and defined vector copies remain. Matching only with a saved single-use tail pointer was explicitly refused; no second distinct tail field or qualifying typed pass was found. Early-address arithmetic is not an early memory load. |
| st1b/route_actor | `func_8010A380` | 44 / 1952 | 436 / 424 | Unchanged FUNCTIONAL. Typed route, narrow headings, repeated heading loads, shared tails, consumed-local reuse and field/store orders were already logged. November 4 opens no additional form. No speculative frame pad, narrowed ABI or cast word store was introduced. |
| st1b/walker_talk_actor | `Stg_intro_step` | 50 / 1073 | 440 / 472 | Unchanged FUNCTIONAL. The target keeps zero in s2, adds it to the heading and tests it. This is the already refused always-zero s16 arithmetic device, not the named mask exception. There is no loop supporting the named-constant rule. |

## Earlier attempts consulted

Searched each assigned symbol in `docs/hard*.md` before considering forms.
Read relevant devsweep2/3, functd7, families18, stageasm26/35/38–42/46/47/52/53,
stagesingle2/3/4, stagefam1/5, stagerule1, sweep71/72/76 and farmhits7 rows.
The newer logs are absent from this branch, so they were read without modifying
the main worktree at `/home/chris/MML1/docs/`: retry2a/5a/10b, singlerule1 and
the matching `hard-m7-solsw*.md` rows. Especially relevant are solsw13/36/54
(st17), solsw5/28/43 (st19), solsw4/20/24/39 (box), solsw2/22/33/52 (st0f),
solsw21/40 (zero turn), solsw22/34/41 (route), and solsw5/16/42 (reaction).
These already cover the newer allowed angles; no logged form was repeated.

## Families and ownership

Fresh `tools/families.py --json` census: 1,096 families. Qualify members by
overlay and name; unqualified `func_8010A380` and `func_80103A74` also name
unrelated functions in other overlays. Ownership is the union of
`git diff --name-only master...BRANCH -- src` for decomp/lane3/lane4/lane6/swfix.
All seven assigned source files were free. No family form was promoted or ported.

| Family | Free members | Busy members skipped |
|---|---|---|
| 116 B | st06 `func_80115F34`; st0b `func_801028E8`, `func_80102F24`, `func_8010355C`; st17 `func_8010787C` | st17 `func_80109CA4` |
| 180 B | st0e `Stg_actor_reaction_begin`; st1d `Stg_actor_reaction_begin`, `Stg_actor_reaction_begin_alt` | st09/st13/st14 `Stg_actor_reaction_begin` |
| 236 B | st19 `func_80113048`, `func_80114CC0` | none |
| 424 B | st03 `func_8011137C`; st05 `func_80123878`; st06 `func_8011FC94`; st12 `func_80106F28`; st1b `func_8010A380` | st08 `func_8010B0A0`; st0c `func_80109974`; st19 `func_8010B64C` |
| 472 B | st03 `Stg_intro_step`; st10 `Stg_intro_step`; st12 `func_80105DA0`; st13 `func_80110E1C`; st1b `Stg_intro_step` | st08 `func_80108D18` |

The other three pool functions have no family in this census. Existing
MATCHING family members are not promotion evidence: st19 `func_80114CC0`
still holds the same early single-use block pointer, as do the 116 B siblings.
Those pre-existing sites were read only; remediation is outside this pool.

## Outcome

No MATCHING promotions, closer retained bodies, new names or new ruling
questions. Existing bodies and equivalence fixtures stay intact. No test or
mutant result is claimed for a changed body, because no body changed.
The report records all required checks and the exact-revision farm handoff.
