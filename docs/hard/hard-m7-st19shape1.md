# m7-st19shape1 r1: `St19_step_aim_release_child`, the Da/0u cell as a shape

Task m7-st19shape1 r1 (lane decomp, 2026-12-16/17, BASE `55ef70499c`). Seed: tailtool1's ranked trials
(`docs/hard/hard-m7-tailtool1.md`, rank 11): cell Da/0u (cc1 2.6.3-psx, aspsx 2.56, -G 0, unsigned char) reported 219 differing
lines against 222 for the project compiler, at 896 B, for `St19_step_aim_release_child` (`src/ovl/st19/near_actors_and_gun_foes.c`, FUNCTIONAL + functest,
912 B). No asm, no bytes.

Figures are `tools/diff.py FUNC --nonmatching --unit st19/near_actors_and_gun_foes --by-name` in MJS (differing lines, built / expected bytes, score),
run by a trial harness that swaps the unit's compiler settings inside the job only; nothing of it is committed. (tailtool1 counted
in its own mode; this task measured the same BASE body at 141 lines by name.)

## Result

No match, and **no improved body landed: the BASE body (`55ef70499c`, 141 lines, 888 / 912 B) is the landed FUNCTIONAL form**,
restored by m7-st19shape1fix1 (`fe86eb1a93`). The brief allowed landing a better body only at the exact size (912 B). Revisions
on the way, for the record: f7 (`6af6220c39`, 117 lines, 916 B), c6 (`0c40a17ea7`, 107 lines, 912 B, but it read the player
position through two extern names and failed `make pc-check` extern-bounds, so it is rejected), and the pc-check fix of c6
(`70e332bb7a`, 113 lines, **916 / 912 B**, MJS `261217-062143-1359f2`: off size, review of r1 [P2]). No 912-byte form that is
both pc-check clean and plain C was at hand, so the fix round restored BASE (the brief's default). The trials below stay as
measured. Next direction: c6 with all three player-position reads through `&pl->pos` (the BASE view; `70e332bb7a` is the
all-`PLAYER_POS_SVECTOR()` variant at 916 B) is unmeasured.

Correction: the trial harness measured f7 at 112 lines, 912 B, but the committed f7 measured **117 lines, 916 B** on its own
revision (MJS `261217-035753-10bfed`): the harness's f7 called `func_80031BEC` through a cast function type taking an `s32` (form
f4's change), which the committed text left out (a call through a cast type is a style device). Step 2b re-measured cast-free from
the committed text, and `s16 turn` (c6) gets the size back without the cast.

## Step 1: the Da/0u cell (MJS `261216-232816-adbde9`, re-run with the unit name fixed `261217-003915-5b8ed6`, rev `3a80481310`)

| Cell | Lines | Size | Score |
|---|---|---|---|
| project (2.7.2-psx, -G 0 overlay) | 141 | 888 / 912 | 4,466 |
| Da/0u | 141 | 896 / 912 | 5,246 |

What the cell changes, read from the two built columns: the same control flow and register plan; the `child->f1C`/`f20`/`f24`
loads become `lhu` (2.6.3 narrows the word load feeding a `(s16)` store), which adds no line gain; the 8 extra bytes are
delay-slot fill differences. The cell is not the shape. The shape was read from the target instead:

- the active test and the delay test are if/else blocks (the target falls through to one shared epilogue with `j` to it, not early
  returns), the `else { active = 1; }` arm last;
- the child's x position is two stores under `if (side == 2) ... else ...`, each reloading `work->child`;
- the player position comes from a view of `Player_work` (`PLAYER_POS_SVECTOR()`, a fresh `lui` each time) rather than `&pl->pos`;
- on the release path `active = 0` is stored twice (before the `f0B` test and again in its taken arm);
- the second `Bearing_between_svec` call recomputes `&rec->f180[side]` instead of reusing `joint`.

## Step 2: plain-C forms under the project compiler (MJS `261217-014603-6d5846`, rev `3a80481310`)

| Form | Change (cumulative where marked +) | Lines | Size |
|---|---|---|---|
| base | BASE body | 141 | 888 |
| f1 | active and delay tests as if/else | 135 | 888 |
| f2 | f1 + repeated `active = 0` store + plain `f0C - 0x80` | 135 | 892 |
| f3 | f2 + player position view | 140 | 888 |
| f4 | f3 + `func_80031BEC` called through the cast type (no s16 narrowing of `turn`) | 138 | 884 |
| f5 | f4 + child x as if/else of two stores | 134 | 896 |
| f6 | f5 without the repeated store | 133 | 892 |
| **f7** | f5 + second bearing call from `&rec->f180[side]` | **112** | **912** |
| f8 | f7 + release arm returning early | 115 | 916 |

f7 is committed (`6af6220c39`). (An earlier batch `261217-011046-233710` failed on a wrong unit name; no figures.)

## Step 2b: forms cut from the committed f7 text (MJS `261217-041543-b2c2f0`, rev `6af6220c39`)

| Form | Change from f7 as committed | Lines | Size |
|---|---|---|---|
| c0 | none (f7 as committed) | 117 | 916 |
| c1 | without the repeated `active = 0` | 113 | 912 |
| c3 | (control, same text as c0) | 117 | 916 |
| c4 | c1 + first bearing in an `s16` block local | 113 | 912 |
| c5 | `turn` declared `s16` | 111 | 916 |
| **c6** | c5 + c1 (`s16 turn`, one `active = 0`) | **107** | **912** |
| c7 | (control, same text as c0) | 117 | 916 |
| c8 | c1 + first bearing nested as the call's argument | 113 | 912 |

c6 is committed (`0c40a17ea7`). `s16 turn` changes no behaviour: every use of `turn` is masked to 12 bits (`& 0xFFF`), passed to the
`s16` parameter of `func_80031BEC`, or stored to the `s16` field `f64`. Dropping the repeated store changes nothing either (the same
value to the same field, no read between). With `s16 turn` the target's second store no longer pays: the repeated store was a
size device for the `s32` form only.

## Step 3: permuter, two runs on f7 (<= 1,800 s each, base score 1,862)

| Run | MJS ID | Iterations | Best hit | Usable? |
|---|---|---|---|---|
| 1 | `261217-031801-637156` (prep `261217-020232-384b14`) | ~39,400 | 1,076 | no: adds `else if (work->delay \|\| rec->f180) { f334--; } else { f334--; }`, two identical arms (dead-branch device) |
| 1 | same | | 1,196 / 1,256 | no: read `rec` before it is set (undefined) |
| 2 | `261217-031814-eb38f0` (prep `261217-020241-94d18b`) | ~39,100 | 1,307 | no: the same identical-arm device on `joint \|\| child->f24`, both read before set |
| 2 | same | | 1,367 | no: a redundant `if (side) side = 2; else side = 2;` plus view casts of `work` |

Every hit below 1,862 is either undefined or an identical-arm device, so none is committed. The 1,076 device was not measured on the
committed revision (MJS `261217-035753-10bfed` stopped at its first diff step). Its lesson for a later round: the gain comes from the final `f334--` path
being laid out as its own block after a test, i.e. the target's tail block order, which no plain form here reproduced.

## Remaining differences (c6, 107 lines)

Register allocation: the target keeps `rec` in s2 then s3, `work` in s3/s1 by phase; ours keeps one assignment throughout. The
release arm's store order (`delay = 10` before the `flags & 0xFE` read) differs. Next: a hand form that splits `rec`/`work` per
phase (as m7-ringlife1 did for its locals), then the tail block order.

## Tip gate fix: one player-position view (pc-check extern-bounds)

The final gate at `cbe8cbcfd4` (MJS `261217-050944-3293f3`) failed `make pc-check` with one new `extern-bounds` site at
`src/ovl/st19/near_actors_and_gun_foes.c:2091`: the body read the player position through `pl->pos` (`D_800B51B0` + 0x14) and, in the c6 form,
through `PLAYER_POS_SVECTOR()` (`D_800B51C4`), two extern names for the same eight bytes in one function (decl-vs-decl,
`docs/pc-port.md`). `70e332bb7a` passes `PLAYER_POS_SVECTOR()` at the first call too; the remaining `pl` uses (`fix` at +0x1C,
`rot.y` at +0x54) do not overlap it. The same site was the one new `make mergetests-range` failure
(`tests/test_pc_check.py::test_real_tree_lint_matches_its_acknowledged_list`). Differing lines and size at the fix: see the
report (tip gate `diff.py --nonmatching` step).
