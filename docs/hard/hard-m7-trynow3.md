# m7-trynow3 (lane3, r1, 2026-12-12): st19 `St19_step_aim_release_child` with `PLAYER_POS_SVECTOR()`

Promotion batch D from the m7-promotriage1fix1 triage ("TRY-NOW"). The function stays FUNCTIONAL: no form reached a
byte-identical linked match, so nothing of its body is committed (the tree keeps the 140-line `#ifdef NON_MATCHING` body).

**Start:** 140 differing lines, 888 B against 912 B (score 4466; `tools/diff.py St19_step_aim_release_child --nonmatching`).

## The lever by itself

`PLAYER_POS_SVECTOR()` (`include/playerpos.h`, DE2-Q1 (b)) in place of the three `(SVECTOR *)&pl->pos` arguments, everything
else as in the tree:

| Form | Differing lines | Size |
|---|---|---|
| tree (all three `&pl->pos`) | 140 | 888 B |
| lever on the last two calls (`func_80031BEC(joint, ...)`, `Bearing_step_pitch`), `pl` kept for the first | 146 | 884 B |
| lever on all three calls (`pl` then only feeds `Bearing_in_opposed_windows_vec`) | 147 | 888 B |

MJS: 261212-225930-645bf0 (code-portable, rev 8596e20388; same job re-measured the tree at 140 lines and `v_011011` at
112). The lever **by itself makes the diff worse** (+6 / +7 lines): with `pl` no longer live across the calls the allocator
reshuffles the saved registers further from the target. It only pays together with the restructuring below, and there the
first call is better left as `&pl->pos` (`first_sym` off).

## The lever with the opusswarm2 levers (64 forms)

opusswarm2's 61-line form (`docs/hard/hard-m7-opusswarm2.md`, F217) was never landed and its text is not in the tree, so it was
rebuilt from that note's lever list on top of the lever: child loads inline after each store, `f180[side]` read directly and the
joint set after the active test, the release's flag clear in both arms, the delay test inverted. Six on/off switches on top of
that, all 64 combinations (MJS 261212-152939-74cb82, code-portable, rev 8596e20388):

| Switch | Off: mean lines (size) | On: mean lines (size) |
|---|---|---|
| `first_sym`: `PLAYER_POS_SVECTOR()` also in the first `func_80031BEC` (else `&pl->pos`) | 129.4 (892 B) | 130.4 (896 B) |
| `bec_word`: `func_80031BEC` called through an s32-argument prototype cast (removes two sign extensions) | 130.9 (896 B) | 128.9 (892 B) |
| `step`: an own `s32 step` local for `Bearing_step_pitch` | 132.9 (894 B) | 126.9 (894 B) |
| `dup_active`: `work->active = 0` repeated in the `f0B` arm | 130.0 (892 B) | 129.9 (896 B) |
| `nested`: active / child / delay tests as nested if/else (else early returns) | 132.9 (894 B) | 127.0 (894 B) |
| `rejoint`: the release reads `&rec->f180[side]` again (else the held `joint`) | 139.5 (886 B) | 120.4 (902 B) |

**Best:** `v_011011` (first call `&pl->pos`; prototype cast, own step local, early returns, re-read joint): 112 lines, 896 B
(score 2283). The all-on form `v_111111`: 114 lines, 904 B (score 2293). Every form is short of 912 B.

## What is left

- **The rec/work saved-register swap** (most lines): the target keeps `rec` in `$s3` and `work` in `$s2`; every form here gets
  the opposite. No switch above moves it (it is the global allocator's priority order, as opusswarm2 found); the lever does not
  touch it.
- **The release tail** (~10 lines, 8 B of the size gap): the target clears `flags & 0xFE` in both `f0B` arms with the
  `delay = 10` store after the flag load; the forms here share one clear.
- **One immediate:** the target's `child->f0C` update is `addiu -0x80`; the forms here emit `+0x80` (same byte result, other
  spelling).

**Carried:** a permuter run on `v_011011` (seed in this note's switches) once the rec/work swap has a lever; the
`bec_word` prototype change is [M11] struct work (its own make-check commit) and was only tried as a cast here.
Earlier sweep jobs of this task that gave no figures (harness faults, not results): MJS 261212-103543-07dbb0 (no expected
objects: `ninja expected` missing from the command), 261212-132359-20485b (diff.py refused the stale ELF: `--by-name` missing)
and 261212-143429-b46586 (its base form did not compile: an unterminated `#else` from the splice).
