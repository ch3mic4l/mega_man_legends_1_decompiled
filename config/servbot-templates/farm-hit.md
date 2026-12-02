# Task {{id}}: {{title|permuter hits to MATCHING C}}

{{include _coder-rules}}

The permuter run's results are in `{{results}}` (HIT0 = a zero-score variant exists, IMPROVED = a better one; the variants are where that file's
rows say). Time box {{box|5 hours}}.

## The functions
{{functions}}

1. **HIT0 -> honest MATCHING C**: take the permuter's variant only with a measured reason for each residue it changes (the rulings in `docs/compiler.md`:
   no unset-local reads, no dead tests, no `do {} while (0)`); the `#ifdef NON_MATCHING` / `INCLUDE_ASM` pair becomes plain C and the function's
   functest stays and must pass (`build/pc/pc_functest --only NAME` while iterating). One function per commit (`make check` + `make pc-check` before each), then its
   naming pass if it has none.
2. **IMPROVED**: apply the better form if it is honest and smaller in diff; the function stays FUNCTIONAL otherwise. List what a second permuter round
   could still take.
3. A function that does not come out honest: leave it, say why in the report (`docs/hard.md` row).
{{include _coder-checks}}

{{include _coder-end}}
