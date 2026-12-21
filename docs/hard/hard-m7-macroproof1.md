# m7-macroproof1: the macro expansion swap proof (DE2ACC-Q1 (a))

User ruling DE2ACC-Q1 (a), 2026-12-07 20:4x: the tools learn a third post-promotion proof, an expression replaced by a macro call
whose preprocessed expansion gives the same tokens. Follow-up m7-de2swap1 swaps the ten baselined `(SVECTOR *)D_800B51C4` sites of
the five `Stg_chase_player_timed` copies for `PLAYER_POS_SVECTOR()` (`include/playerpos.h`, m7-de2acc1). This task changes no
`src/` file.

## The proof (`tools/fakematch.py`, `macro_expansion_swap`)

Tried in `_body_change` after the PC macro swap (`macro_swap`, unchanged and separate: a name-for-name swap with an equal token
count) and before the `PS1_RESIDUE` insertion. Every step fails closed: any exception, a missing context or any doubt returns
nothing and the old refusal (`differs from the body promoted`) stands.

1. **Sites.** The macros are the ones both preprocessors define at the definition (`macro_context`'s PS1 and PC maps), function-like
   in both or object-like in both. In the new body each outermost invocation is a candidate (a function-like name with its balanced
   argument list, an object-like name alone). A `difflib.SequenceMatcher` alignment of the raw token lists gives, for a call
   `new[s:e]`, the replaced run `old[lo:hi]` between the matched tokens just before and just after it. The change is a swap only
   when the old body is exactly the new body with each such call put back to its run (rebuilt token for token): any other changed
   token, an insertion or deletion outside a call, or an empty run means no proof.
2. **Expansion, both builds.** Each side's file is cut before the definition's first line (all the directives and includes before
   it stay, a new file-level `#include` too: it is no body token) and followed by the definition's tokens with a sentinel name
   before and after each site (`__fakematch_expansion_swap_<side>_open<k>` / `close<k>`). That text is preprocessed with the PS1
   command and the PC command of `cpp_tree` (the unit's own flags; the PC one `configure_pc.game_cpp_command`, `-DVERSION_PC`). The
   preprocessed definition with its sentinels removed must equal `macro_context`'s definition of the real file in the same mode:
   that proves the cut and the sentinels changed nothing (a sentinel stringified, pasted, swallowed or duplicated by a macro, or
   a call split from its arguments, fails here or in step 3).
3. **Comparison.** Each sentinel must appear once, in order. The runs outside the sites must be equal (old and new); inside each
   site the new expansion must equal the old run, or be the old run with one extra pair of parentheses around it, the old run a
   whole expression (non-empty, balanced in `()`, `[]`, `{}`, no `,` or `;` outside them), and the site in a place where the pair
   cannot change the parse (`_paren_place`, the preprocessed tokens around it):
   - a whole call argument: `(` after a callee (a name that is no keyword, `)` or `]`) or `,` on the left; `,` or `)` on the right;
   - a whole brace-initializer element: `{` or `,` .. `,` or `}`;
   - the whole right side of an assignment or initializer: `=` or a compound assignment operator .. `;`, `,` or `}`.
   Anything else (an operand of a binary or unary operator, a member access, a cast operand, `if (`, `sizeof (`) is not proved.
   Both modes must pass: equal only under the PS1 preprocessor (a split macro) or only under the PC one is not this proof.
4. The note names the proof: `macro expansion swap at <commit>: PLAYER_POS_SVECTOR() x2 (identical PS1 and PC preprocessed tokens)`.

**Why the extra pair is sound there.** In C's grammar (C99 6.5.1, 6.5.2, 6.5.16, 6.7.8) a call's argument, an initializer element
and an assignment's right operand are each an *assignment-expression*, delimited by `(`/`,` and `,`/`)` (or `=` and `;`/`,`/`}`,
or `{`/`,` and `,`/`}`). A parenthesized expression `( expression )` is a *primary-expression*, which is itself an
assignment-expression with the same value, type and lvalue-ness as the expression inside it. So when the old run E is a whole
assignment-expression in such a place, `(E)` there parses to the same tree: the delimiters bind to the whole of E either way, and no
operator outside E can bind into it. E's own top level may hold no comma (`f(a, b)` against `f((a, b))` would change the argument
count) and no `;`, which `_whole_expression` refuses. Where E is a type name rather than an expression (`sizeof(T)`, a cast), `(T)`
in that place is no valid C; `sizeof`, `if`, `while`, `switch`, `return` and every other keyword are refused as callees anyway. An
operand position is never accepted: `x * (a + b)` is not `x * a + b`. The lane still proves the bytes with `make check`; the PC
equality proves the functest still runs the same C.

## The baseline ([P20], `tools/lint_accepted.py`)

`Baseline.step_map`, the one place every baseline walk proves a step, takes fakematch's own verdict (`body_change`): a step whose
proved rewrite is a `macro expansion swap at <commit>:` (the step's own definitions, the function's name unchanged) is an empty
rename map, so the entry's text is compared unchanged. No second implementation. A finding the swap removes (a D17 hand cast)
simply is not printed. Its entry then takes nothing in a range; there is no unmatched-entry report in range mode today; the
existing stale path is `lint_accepted.py --baseline REV --write`/`--check` (it regenerates the files at REV and drops what REV no
longer gives), run when the orchestrator next renews the baseline. A give-back of a swap (the empty map) is not taken as the
undo of a rename (`undoes` needs a kept non-empty map): it counts again, fail closed.

## Tests (synthetic C and headers only)

`tests/test_fakematch_expansion.py`: accepted: a call argument, two swaps, an initializer, a nested macro (`POS_NESTED()` ->
`AS_SV(D_800B51C4)`), an object-like macro, a bare expansion with no extra pair, a swap whose commit adds the macro's `#include`;
refused, each with `differs from the body promoted` still printed and no `macro expansion swap` line: an operand position
(`x + POS0()`), PC-only equal, PS1-only equal, a swap plus an unrelated token change, an expansion one token off, the include
missing, a swap plus an operator after it, a hand-written paren pair with no macro; unit cases of `_paren_place`,
`_whole_expression` and a tool error (fail closed). `tests/test_lint_accepted_expansion.py`: a baselined D7 finding survives a
proved swap; an expansion one token off and a hand-written paren pair count it again.

## Real-site trial (MJS only, nothing of it on the branch)

Two MJS jobs at `ea4495e87e` (this branch's tip then), each in its own clone: `git fetch -q --no-tags origin 5163870acb...`, `git merge
--no-edit 5163870acb` (the swfix lane with `include/playerpos.h`; merged cleanly, nothing resolved by hand), then a script replaced
`(SVECTOR *)D_800B51C4` by `PLAYER_POS_SVECTOR()` inside the five definitions only (two each, ten in all; every file already includes
`playerpos.h`) and committed in the clone.

- MJS `261207-213448-49051d` (merge `f936e57b3b`, trial commit `a76c8f3a7f`): `tools/fakematch.py --check --range <merge>`:
  `fakematch --check: 0 finding(s), 46 baseline finding(s) skipped`, `body check: 5 of 388 FAKEMATCH function(s) judged`;
  `tools/devicelint.py --range <merge> HEAD`: `devicelint --range: 0 finding(s), 3 baseline finding(s) skipped` (the three D7 `tail`
  entries `bl-devicelint-ovl.st09-Stg_chase_player_timed-1`, `bl-devicelint-ovl.st0e-Stg_chase_player_timed-1`,
  `bl-devicelint-ovl.st1d-Stg_chase_player_timed-1` printed `BASELINE`); the D17 hand-cast findings of the ten sites are gone (not
  printed at all), so their entries take nothing; `make check` green (rc 0, byte-identical). That log's `tail -30` cut the first
  fakematch lines, so:
- MJS `261207-220644-91d62d` (merge `152adc436e`, trial commit `37d7f6a3ce`; fakematch only, full output grepped): rc 0, `macro
  expansion swap` printed 5 times, once per function: `src/ovl/st09/ground_objects.c: Stg_chase_player_timed: macro expansion swap at
  37d7f6a3ceb1: PLAYER_POS_SVECTOR() x2 (identical PS1 and PC preprocessed tokens)` and the same for st0e `Stg_chase_player_timed`,
  st14 `Stg_chase_player_timed`, st1d `Stg_chase_player_timed_b` (`patrol_actors.c`) and st1d `Stg_chase_player_timed`
  (`gunner_and_patrol.c`); `0 finding(s), 46 baseline finding(s) skipped`.

The ten D17 baseline entries stay in `config/lint_baseline/devicelint.ovl.*.yaml` after m7-de2swap1 until the baseline is renewed
(`lint_accepted.py --baseline REV --write` drops them); range mode has no unmatched-entry report (carried in the report).

Before this task the same trial gave 5 fakematch findings and 3 devicelint findings (m7-de2acc1, MJS `261207-173218-730418`).

## Corrections (m7-macroproof1fix1 r1, review of macroproof1 r1)

- **Stale entries (review P2 #1).** The line above ("range mode has no unmatched-entry report") no longer holds: `tools/lint_accepted.py
  --stale BASE [HEAD]` reports, with the same shared proof (the swap's empty map), each devicelint/extentlint entry carried across a
  proved macro expansion swap whose finding a fresh whole-function lint at HEAD no longer gives (`BASELINE STALE (<id>): ...`, exit 1).
  Synthetic: `tests/test_lint_accepted_expansion.py` (a swap that removes a baselined D2 finding: stale; the kept D7: not; a swap that
  keeps both: none). Trial rerun: MJS `261208-003827-301d77` at `defe2f2caa` (trial commit `59bbfa6dfd` in the job's clone only, the
  same ten replacements, `include/playerpos.h` already in BASE): `devicelint --range`: rc 0, `0 finding(s), 3 baseline finding(s)
  skipped` (the three D7 `tail` entries `BASELINE`); `lint_accepted --stale`: rc 1, `10 stale baseline entries`, all ten
  `bl-devicelint-promotion-ovl.{st09,st0e,st14,st1d}-Stg_chase_player_timed{,_b}-{1,2}` `[D17 fakematch-marker]` entries, no D7;
  `fakematch --check --range`: rc 0, 5 `macro expansion swap` lines (`PLAYER_POS_SVECTOR() x2` each), `0 finding(s), 46 baseline
  finding(s) skipped`. The range checks themselves still print nothing for a stale entry: run `--stale` beside them after a swap.
- **SystemExit (review P2 #2).** `macro_expansion_swap` now also catches `SystemExit` (a compiler-context error from
  `configure.unit_compiler` or its override validator), never `KeyboardInterrupt`: the ordinary refusal with `differs from the body
  promoted` stays and no proof note is printed (`tests/test_fakematch_expansion.py`, a patched `configure.unit_compiler`).
- **Routing (review P3 #3).** macroproof1 r1's local `python3 -m py_compile` of four edited files was a routing deviation (every
  compile and check is an MJS job, user 2026-12-02 16:5x), not "MJS GAP: none"; fix1 ran no local check.

## Corrections (m7-macroproof1fix2 r1, 2026-12-08)
- **Stale reporting after a proved rename (macroproof1fix1 review P2 #1).** fix1's `Baseline.stale` called the shared proof and the
  fresh lint with the baseline-era name; after a proved `[sym]` rename that name has no definition at HEAD, so the entry fell out of
  the report silently. `Baseline.current_names` now gives the proof the current name (the baseline name while HEAD still defines it,
  else each HEAD function whose history walk reaches the entry's base under the baseline name); the same `_proof` alone decides, and
  the fresh lint runs on the proved current name. Regression: swap `put(D_800B51C8 * 0)` -> `put(ZERO_TERM())`, then `[sym]`
  `func_80101000` -> `Stg_test_hold` with its symbol row: `--stale` reports the one D2 entry (exit 1), D7 stays baselined. The
  `BASELINE STALE` line still names the entry's baseline function. `docs/commands/lints.md`'s `--stale` clause still says "under their
  baseline function name": no flag or output line changed, so it is left for the post-tag docs sweep (brief scope).
