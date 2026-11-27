# Task {{id}}: {{title|a batch of identical-asm families}}

{{include _coder-rules}}

Time box {{box|5 hours}}; stop at a family boundary. `tools/families.py --summary` before and after goes in the report.

## The families
{{families}}

- **Apply class** (a MATCHING member exists): the member's C into each ASM copy, symbols renamed by position (`tools/families.py --json` gives the
  sequences), the same names, comment and local names as the source. One commit per family: `[stage] family <size> B x N: <source member> -> <copies>`,
  `make check` green first.
- **Match class** (all ASM): convert one member MATCHING (45 min + 30 min permuter; the rulings of `docs/compiler.md`), then apply. A family that does
  not match within the box goes in `docs/hard/hard-m7-families.md`.
- ASM copies only; a FUNCTIONAL copy is listed in the report. Skip any function another lane claims in `docs/claims.md`.
{{include _coder-checks}}

{{include _coder-end}}
