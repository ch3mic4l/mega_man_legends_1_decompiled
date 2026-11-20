# m7-renamefm1: post-promotion shared-header renames (rename-only proof)

Lane swfix, rounds renamefm1 .. renamefm1fix5 (2026-11-19). Rule: a post-promotion FAKEMATCH body edit may follow a
shared-header member or type rename only when the header commit is a pure rename (user 2026-11-19 21:05; ruling 8 in
`docs/lane-rules.md`). `tools/fakematch.py` proves it token by token (`rename_pairs`, `shared_header_renames`).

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

- `src/ovl/st14/text_80108290.c: Stg_actor_variant_init`
- `src/ovl/st1d/text_80105FB0.c: Stg_actor_variant_init`

```
FAKEMATCH body differs from the body promoted in 6325ec133f67 (... at 6325ec133f67^): `; actor -> pad386 [ 0 ]` ->
`; actor -> f386 = 0 ;`; after the promotion only comments, verified PC macro swaps, shared-header renames and [sym]
default-name renames may change; no shared-header rename proof at 8c28b5294010: `u8` -> `u16` in
include/ovl/stgrec.h (not an identifier replacement); split the rename into its own commit
```

The same two functions are findings under the pre-renamefm1 checker too (its message lacks the proof reason).

Split proof (how the commit would have passed): on `8c28b5294^`, a commit holding only the 0x384 hunk of the header plus the
two initializers' body edits gives, with the current checker, `shared-header rename at <sha>: pad384[0] -> f384
(include/ovl/stgrec.h), pad386[0] -> f386 (include/ovl/stgrec.h)` for both functions, and 24 findings (the historical ones).
