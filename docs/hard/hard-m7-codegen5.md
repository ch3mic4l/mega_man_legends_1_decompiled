# m7-codegen5 r1: the next 20 nearest free codegen census rows (lane3)

Base `dcca5a061` (lane3 after `git merge master`). Branch-change test after step 0 (`git diff master <b>` and
`git log --no-merges master..<b>` per file, branches decomp, lane3, lane4, lane6, swfix): no pool file is changed by another
branch (`src/ovl/support/support_screen.c` is changed only by lane3 itself). Every row was FUNCTIONAL on BASE. Hand passes were
scratch edits of the real file measured in the linked build (`tools/diff.py`), each file restored afterwards.

## Result

main `func_80046F38` (now `StgFx_refill_spray_entries`, 528 B) is MATCHING: a `static inline` helper that fills one
five-word entry, called four times through one walking entry pointer (`entry += 5`), the same pointer then walking
`Stage_pickup_spray_second_entry` in a plain loop. The original's 0x28-byte frame, which holds nothing, is what cc1 2.7.2 leaves of the four
inlined bodies; the loop form (208 B, 131 lines) and the hand-unrolled forms of earlier tasks (78-134 lines) never gave it.
Measured forms (linked, before the MATCH): explicit 20 stores 90 lines / 540 B; inline helper with indexed second loop
117 / 540 B; helper with a row pointer for the second loop 98 lines / 528 B; helper with the walking pointer for both parts
and the `D_800986D0` store first: MATCH (store after the fills: 58 lines); a `fill4` inline for the second part 113 / 524 B;
a pointer pair walking both tables 134 / 568 B; a four-pass loop round the helper 133 / 284 B.

The same footprint (an unused hole in the asm frame) is in `func_800289A0` (sp+0x18..0x2F) and `func_8002D9A0`
(sp+0x3C..0x47). For `func_800289A0` two forms were measured: `clip_area` / `average_depth` at function scope (the asm
shares their slots between the two face loops): 130 lines, 1076 / 1088 B, frame 0x30 against 0x48; the vertex projection
as a `static inline` helper with its own `group_depth[3]`: 130 lines, frame unchanged. Not committed.

## Rows

| function | disposition | figure (linked) | note |
|---|---|---|---|
| main `func_80046F38` | MATCHING | MATCH | as above; functest kept (`StgFx_refill_spray_entries.c`) |
| main `func_800289A0` | FUNCTIONAL | 130 lines, 1076 / 1088 B (function-scope face locals) | frame 0x30 against 0x48; the inline projection helper did not move it; farm permuter `oetgpba8` (1500 s): best 27070, no zero |
| main `func_800203A8` | FUNCTIONAL | not attempted | |
| main `func_80022A94` | FUNCTIONAL | not attempted | |
| main `func_80023144` | FUNCTIONAL | not attempted | |
| main `func_80024F30` | FUNCTIONAL | not attempted | |
| main `func_80025900` | FUNCTIONAL | not attempted | |
| main `func_80029608` | FUNCTIONAL | not attempted | |
| main `func_8002AEE4` | FUNCTIONAL | not attempted | |
| main `func_8002D9A0` | FUNCTIONAL | not attempted | unused frame hole sp+0x3C..0x47: an inline-helper candidate |
| main `func_800346AC` | FUNCTIONAL | not attempted | |
| main `func_80034EB8` | FUNCTIONAL | not attempted | |
| main `func_80038648` | FUNCTIONAL | not attempted | |
| st00 `func_80111810` | FUNCTIONAL | not attempted | |
| st08 `func_801018CC` | FUNCTIONAL | not attempted | |
| st09 `func_801196C0` | FUNCTIONAL | not attempted | |
| st09 `func_8011A09C` | FUNCTIONAL | not attempted | |
| st1a `func_80125E80` | FUNCTIONAL | not attempted | |
| st1d `func_801113A4` | FUNCTIONAL | not attempted | |
| support `func_801DA7DC` | FUNCTIONAL | not attempted | |

m7-codegen5 r1 ran no farm permuter job (every row's earlier permuter runs, retry38a, cgen1g/1h, frc4, solsw94, ended
without a zero). m7-codegen5fix r1 ran it on `func_800289A0`: farm job `oetgpba8` (servbot j1565), 8 cores, 1500 s search
(`--time 25m --where nfs --deadline 1800`), 117,708 iterations, no zero; best score 27070 (`output-27070-1`). No seed:
`tools/permute_farm.py` passes the permuter no `--seed` and logs none. The row stays FUNCTIONAL.
