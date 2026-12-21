# m7-retry18a: st06 sub-record-pass FUNCTIONALs retried

Lane 4, task m7-retry18a r1, base `5dd42edc2`. The pool was 13 st06 functions in
`src/ovl/st06/leashed_scene_actors.c`, demoted in `4c4fc8279` and its d7recall siblings as
"D7 early address held across calls refused". Scores are `tools/diff.py` scores
against the expected symbol (0 = byte-identical).

## Now MATCHING

None.

## Retried, still FUNCTIONAL

All 13 share one shape. Each one calls `func_800322A8(r, ...)` when `r->state == 0`, then
passes the StgTabRec at `r + 0x4E0` to `func_80116A8C`. Some also pass it on frame-counter
(`D_800C4C58`) hits. The asm computes `addiu s1,s0,0x4E0` once, in the delay slot of the
`state` branch, before any call. It keeps that address in saved `s1` for every pass. No
function reads or writes a field through it: the address only goes to `func_80116A8C`.

**Form tried.** Each pointer local was removed and `(StgTabRec *)r->f4E0` written at every
call site. Each function then loses `s1`: 12 bytes shorter, with an 8-byte smaller frame and
`addiu a1,s0,0x4E0` at each call. gcc does not hoist the address above the branch or keep it
across the calls.

**Why no permuter run.** To match, the address has to be formed before the first call and
held in a saved register across it, with no field use. That is the D7 device the rulings
refuse (lane-rules: "a pointer used once, only to survive a call"). The d7recall also refused
pass-only pointers used two or more times (`func_8011620C`, `func_8011680C`, `func_80116994`
in `4c4fc8279`). So any permuter match would be a device form.

| Function | Size | Passes | Inline-at-call score | Why it stays |
| --- | ---: | ---: | ---: | --- |
| `func_80116048` | 108 | 1 | 529 (96 B) | single pass after a call: D7 device |
| `func_801160B4` | 104 | 1 | 529 (92 B) | single pass after a call: D7 device |
| `func_8011611C` | 240 | 4 | 1159 (228 B) | pass-only pointer (d7recall refused) |
| `func_8011620C` | 136 | 2 | 744 (124 B) | pass-only pointer (d7recall refused) |
| `func_80116294` | 112 | 1 | 529 (100 B) | single pass after a call: D7 device |
| `func_80116304` | 144 | 2 | 744 (132 B) | pass-only pointer (d7recall refused) |
| `func_80116394` | 144 | 2 | 744 (132 B) | pass-only pointer (d7recall refused) |
| `func_80116488` | 152 | 2 | 744 (140 B) | pass-only pointer (d7recall refused) |
| `func_80116570` | 172 | 2 | 749 (160 B) | pass-only pointer (d7recall refused) |
| `func_80116760` | 172 | 1 | 539 (160 B) | single pass after a call: D7 device |
| `func_8011680C` | 212 | 3 | 959 (200 B) | pass-only pointer (d7recall refused) |
| `func_8011692C` | 104 | 1 | 529 (92 B) | single pass after a call: D7 device |
| `func_80116994` | 172 | 2 | 754 (160 B) | pass-only pointer (d7recall refused) |

**Families.** `tools/families.py` puts none of the 13 in a family. `func_80116304` also has a
namesake in st0b (`effects_and_shots`), but it is a different function, not a copy.

**Open question (report).** Should a typed sub-record pointer passed to two or more calls,
with no field access, count like "two or more field accesses"? If so, eight of these could go
back to MATCHING with their old C: `func_8011611C`, `func_8011620C`, `func_80116304`,
`func_80116394`, `func_80116488`, `func_80116570`, `func_8011680C`, `func_80116994`. The
1-pass ones stay devices either way.
