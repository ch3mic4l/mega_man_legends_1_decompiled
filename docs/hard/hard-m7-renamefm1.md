# m7-renamefm1: post-promotion shared-header renames (rename-only proof)

Lane swfix, rounds renamefm1 .. renamefm1fix5 (2026-11-19). Rule: a post-promotion FAKEMATCH body edit may follow a
shared-header member rename only when the header commit is a pure rename (user 2026-11-19 21:05; ruling 8 in
`docs/lane-rules.md`). Since renamefm1fix6, `tools/fakematch.py` (`shared_header_renames`) proves it by whole-unit substitution:

- **Proven:** the old unit's whole PS1-preprocessed token list, with the header diff's rename map M applied to every token, equals
  the new one. Every new name is fresh in the old unit and every old name gone from the new one, so the substitution is a bijection
  (no collision, no shadowing, no partial rename). Every renamed name is a struct or union member, declared and used as one
  (member renames only since renamefm1fix8: no typedef, tag, macro, extern, function, enumerator or parenthesized declarator, and
  no member name a macro produces in the marked body). So the unit means the same
  thing before and after; only ruling 8's pad collapse (`x[1]` declared, `->x[0]` used, become `y`) is allowed besides.
- **Refused (by design; split the commits):** any non-identifier header edit (`u8` -> `u16`, an inserted member); one old name
  renamed two ways or also kept; a new name the old unit already has (a member of another record, a local); an old name the new unit
  still has; a link symbol, variable or enumerator in M; any other token difference in the preprocessed unit (a conditional that
  now selects other text, also through a `-D` define). One spelling in two independent records is refused unless both are renamed.
- The six review rounds' probes are test fixtures in `tests/test_fakematch.py` (`test_rename_only_proof_case_table`,
  `test_rename_only_proof_refusals`, `test_rename_only_proof_controls`).

## Known findings: padfield1's range (orchestrator choice (a), 2026-11-19)

padfield1 (merged to master as `dc50a9245`) has header commit `8c28b5294` (`[sym] Name the fields covered by the player and
actor stores`). Besides renaming `pad384[0x1]`/`pad386[0x1]` to `f384`/`f386` it retypes `u8 padC8[0x2]` to `u16 fC8` in
`STG_REC_0C4_GENERIC` (which StgRec includes) and adds STATIC_ASSERTs, all in `include/ovl/stgrec.h`. So the two
initializers that follow the 0x384 rename get no rename-only proof.

Choice (a): these stay **findings of that already-merged commit**. The rule stays strict (no same-size pad retype exception:
that would be layout reasoning again, which the user ruled out); nothing is reverted; future ranges are unaffected.

Expected result of `.venv/bin/python tools/fakematch.py --check --range 8b1d9cd4b --head 834a0994b`: exit 1,
`fakematch --check: 26 finding(s)`: the 24 historical findings the pre-renamefm1 checker (`822ee41dc`) also gives, plus
these two, each ending in the same diagnostic:

- `src/ovl/st14/interactive_and_patrol_actors.c: Stg_actor_variant_init`
- `src/ovl/st1d/patrol_actors.c: Stg_actor_variant_init`

```
FAKEMATCH body differs from the body promoted in 6325ec133f67 (... at 6325ec133f67^): `; actor -> pad386 [ 0 ]` ->
`; actor -> f386 = 0 ;`; after the promotion only comments, verified PC macro swaps, shared-header renames and [sym]
default-name renames may change; no shared-header rename proof at 8c28b5294010: `u8` -> `u16` in
include/ovl/stgrec.h (not an identifier replacement); split the rename into its own commit
```

The same two functions are findings under the pre-renamefm1 checker too (its message lacks the proof reason).

Split proof (how the commit would have passed, rechecked with the whole-unit check in renamefm1fix6): on `8c28b5294^`,
two commits. A prep commit touches only non-FAKEMATCH functions: st1d `func_80108808`'s decayed reads
`*(s8 *)rec->pad386` become `rec->pad386[0]`, and st14's local `StgRec386.f386` (in `interactive_and_patrol_actors.c`) is renamed `h386`, because
the new name `f386` must be fresh in the unit. Then the rename commit holds only the header's 0x384 hunk and `pad384[0]`/`pad386[0]` ->
`f384`/`f386` in both units. `--check --range HEAD~1` (and `HEAD~2`) gives `shared-header rename at <sha>: pad384[0] -> f384
(include/ovl/stgrec.h), pad386[0] -> f386 (include/ovl/stgrec.h)` for both functions, and 24 findings (the historical ones).
