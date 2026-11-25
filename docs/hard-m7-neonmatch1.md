# st00 `Stg_scaling_object_init`: the Neon statement order (m7-neonmatch1)

Dated 2026-11-24, measured at the task's BASE `fbd35756e8`. `tools/diff.py` lines and scores are at that text.

| Function | Size | Form measured | Result | Ruling reading | State |
| --- | ---: | --- | --- | --- | --- |
| st00 `Stg_scaling_object_init` (801129D4) | 224 B | The FUNCTIONAL body as plain C, with `obj->f08++;` (was last, `obj->f08 += 1;`) moved right after `obj->f40 = 0x2C808080;`, and `obj->f0D = 100;` after it (the 2026-11-24 Gemini 4 Neon form) | `tools/diff.py`: MATCH; devicelint `--tree src/ovl/st00`: no finding in this function; `tools/fakematch.py --check`: 0 findings; formlint: 1 NEEDED without a comment (the `obj->f03` reread x3: 15 lines, 192 B when it is cached) | Refused by the 11-04 ruling (a plain field read moved above independent stores with no call between): the move puts the `f08` read above the f0D, pos.z/pos.w pair and f1C..f34 stores. Carry Q1 (11-11) does not cover it. That ruling requires the asm's early load to be one that "cannot move above them (a may-alias read by the cc1 rule)". The FUNCTIONAL body, with `f08 += 1` last, already compiles `lbu v1,8(s0)` above `sb f0D`, `sw f40` and every matrix store (the `--nonmatching` diff: the only gap is the `lbu`'s slot before or after the `D_8011C944` table load). So cc1 moves that load above those stores freely, and the C order only picks its slot against another load: a scheduling device | FUNCTIONAL (unchanged; functest `st00_Stg_scaling_object_init` kept) |

The same reorder was found and refused before by the farm permuters (`hard-m7-stageasm19.md`, `hard-m7-stageasm40.md`,
`hard-m7-stageasm47.md`, `hard-m7-stagesingle1.md`, `hard-m7-nearperm1.md`) and by m7-ovlretry1 (`hard-m7-ovlretry1.md`).
Only a ruling that allows this order (Carry Q1 without its "cannot move" condition) would make it MATCHING.
