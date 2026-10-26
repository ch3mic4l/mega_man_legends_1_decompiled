# hard.md continued: m7-ovlbig1

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-ovlbig1 r1 (lane 3, 2026-10-25/26): overlay functions of 800-1,600 B that were still `INCLUDE_ASM`

Range base: the merge of `master` into `lane3` (`7c95b61ee`; `make check` byte-identical).

Candidate list: every `INCLUDE_ASM` overlay function of 800-1,600 B whose normalised asm has no identical copy elsewhere, smallest first. Each draft was
built from m2c; the farm permuter (`tools/permute_farm.py`, 8 cores, 2,400 s, about 200-250k iterations each) ran once per function that stayed above
about 5 lines. All eight runs ended with `rc=124` (time limit) except the one hit.

### Done (MATCHING, `make check` byte-identical)

| Function | Unit | Size | Note |
|---|---|---|---|
| `func_801197D0` | st06 | 808 B | the 7-slot group step |
| `func_80104EC8` | st1a | 824 B | init state machine at f05 |
| `func_8011DFD4` | st05 | 864 B | 10-state step of the table-driven animation object |
| `func_8010D6C0` | st0a | 1,000 B | seven-state step with four spark spawns |
| `func_80107788` | st1d | 872 B | per-frame wrapper of a slot with the group at 0x328 |
| `func_80109BD8`, `func_80109F6C` | st00 | 916 B, 872 B | twin phase handlers of the +0x4E0 slot |
| `func_80101644` | st0d | 880 B | the permuter's hit (score 0) was `pl->f09 = 1;` between the `savedPos` stores (a scheduling device, review r1 finding 1); r2: `pl->kind = 3; pl->f09 = 1;` together (the pair case 1 uses with `f09 = 0`) matches too, the `savedPos` stores in logical order |

### Left (stay `INCLUDE_ASM`; drafts are not committed)

| Function | Unit / size | Draft (differing lines) | Farm permuter job, best score | Remaining difference |
|---|---|---|---|---|
| `func_80125880` | st05 / 980 B | 18 | omilixtw, 30 (5 lines when applied) | register choice around a shared temporary |
| `func_8011E36C` | st06 / 1,008 B | 9 | onmul7t5, 160 (5 lines) | the `dx`/`dz` in-range tests; register order |
| `func_80109180` | st00 / 1,208 B | 35 | onqxlf72, 140 (13 lines) | the `fx` spawn loop and the `t`/countdown registers in cases 1-3 |
| `func_8010C784` | st08 / 928 B | 31 | omqxm12f, 375 | not examined further |
| `func_80116DD4` | st06 / 824 B | 22 | om935fvk, 585 | not examined further |
| `func_801236A4` | st1a / 960 B | 26 | omzomea0, 635 | not examined further |
| `func_801060D4` | st05 / 1,088 B | 80 | on5xtpg0, 1085 | the `(s16)` conversion of the player rotation; needs a different form |
| `func_8010CDB0` | st14 / 1,076 B | 91 | ontvz0xx, 1435 | the target reloads `0x3A(s1)` / `0x38(s1)` from memory after storing them (`lh`), where cc1 forwards the stored register (`sll`/`sra`); a struct view with `s16` fields did not change it; frame is 0x30 (the draft's is 0x20: a call-argument area is wanted) |
| `func_8012A374` | st1a / 848 B | 94 | on75081l, 2680 | far off |

Judged too hard for the time box without drafts: `func_80103ECC` (st1a; the dwaudit sends it back to ASM), `func_8010E164`, `func_801216D8`,
`func_801070D0`, `func_801226E4`, `func_8011ED6C`, `func_80113E6C` (17 gotos in m2c), `func_80102C00` (st0d; nested irregular switches),
`func_80104124` (st19; a comma-expression guard and the `ApplyMatrix` block). Not tried: `func_8010A298`, `func_80108040`, `func_80105818`,
`func_8011146C`, `func_8011A194`, `func_8011032C`, `func_801196C0`, `func_8011D1E0`, `func_801113A4`.

Pending farm results: none. All ten permuter jobs ended. The best outputs are kept in the lane's scratchpad only.
