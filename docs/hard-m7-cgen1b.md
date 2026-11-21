# m7-cgen1b r1: codegen census retries (functriage1, blocker class codegen / codegen:ptrorder)

Base: `286364391`, no master merge (the branch holds parked work). Rulings read up to the "User 2026-11-10" block on master. No other
open branch (swfix, lane3, lane4, lane6) changes `game_80017618.c`, `game_80063BA8.c`, `game_80031618.c`, `game.c`, `game_80037534.c`,
`game_8001DDE4.c`, `game_80064060.c`, `game_800203A8.c`, `game_8002D004.c` or `actor_anim.c`. Family check (`tools/families.py`): only
`func_80024BAC` has a family (its twin `func_800267AC`, FUNCTIONAL too); no MATCHING sibling to compare with.

Result: 1 MATCHING (`Camera_run_queued_command`), 10 stay FUNCTIONAL with their functests. One of them (`func_80067E6C`) has a byte-identical form that
no ruling covers (question below). Figures are `tools/diff.py --nonmatching` on the FUNCTIONAL body (lines / score, built / expected B).

| Function | Before | After | Form tried | Why it stays FUNCTIONAL |
|---|---|---|---|---|
| `func_800176DC` (88 B) | 28 / 1150, 116 / 88 | unchanged | (a) the do-while as a `goto` loop (11-01 ruling): 25 / 855, 100 / 88 (no biased loop pointers; three parameter moves left); (b) the parameters as the cursors through casts, with the `goto`: 25 / 860 | The eight block-local temporaries take a0..a3 in local-alloc, so the cursors get copied to t-registers. The target's temporaries are v0, v1, t0..t5 and skip the free a3: hand-written register use (as retry23e said for the copy helpers). Not a near-miss: no permuter. |
| `func_80063BC8` (104 B) | 5 / 125, 100 / 104 | unchanged; farm permuter `azeh7etu` (30 min, 8 cores, 103k iterations): best 80 against a base of 110 on its scale (the +8 word stored through `D_800987B0` instead of `rec`), no match | none new by hand | The byte store at +0 needs its own `lui`, but CSE folds every defined form into the record register; only the UB `D_800987B1[-1]` matched (retry11b). No 2026-11 ruling covers it. |
| `func_80031D5C` (112 B) | 9 / 110 | unchanged | none new | Result register (a3 here, v1 in the target); a 566k-iteration search and the return shapes are logged (mainold1, mainsmall1). No new ruling applies. |
| `func_800137D4` (188 B) | 8 / 250 (the census said 13 / 275) | unchanged; farm permuter job `az8blt0r` failed at once (found work below) | nine forms of the two ordering-table addresses: `(u32 *)ot + 0xFFF`, the end recomputed from the base, index first, a `[2][0x1000]` row view for both, `db` first, an index local with `&D[buf * 0x1000 + 0xFFF]`, `D + (buf << 12) + 0xFFF`, `[buf][0xFFF]`, a pre-shifted index: all 8 / 250 (one, the reused `ot`, 25 / 480) | Every form gives the same RTL: 0x3FFC is folded onto the base before the index add, and base / index sit in a1 / a0 (the target a0 / a1). |
| `func_8001A968` (292 B) | 35 / 1135, 288 / 292 | **20 / 660** (committed `50ca516ab`) | the loop steps in the asm's order (`tone += 0x20, n--, voice++`): 28 / 1070; plus the tone index with the low nibble first (`(cmd[2] >> 4) + (cmd[1] & 0x7F) * 0x10`): 20 / 660, kept; `u8` / `u16` voice, a `(u8)` cast, a `u8` bitfield view of byte 3: 20..32 lines | Left: the VAB base `0x8014B820` added last (ours adds it to `slot * 0x1820` first) and an extra `andi 0xff` on the voice that no type gives. Farm permuter `az9m703i` (30 min, 8 cores, 349k iterations): best 300 against a base of 645 on its scale, from a `cmd` copy read before it is assigned (UB) plus a carried count temp and a `u16` voice: refused, not applied. |
| `func_8001E550` (368 B) | 60 / 2478, 364 / 368 | unchanged | none (read only) | The original leaves the fourth vector word unset (`a[3]`); the unset form is UB (10-23 ruling), so it stays FUNCTIONAL whatever the score. The load schedule differs widely as well. |
| `func_80067E6C` (396 B) | 72 / 3265, 372 / 396 | unchanged; **byte-identical form found** | (a) typed fields, loop 2 in the target's store order (a9, a12, b9, c9, b12, c12, zero9, zero12): 89 / 3360; (b) the committed `Pair` views with that order: 72 / 1905; (c) every field through one flat word index (`u32 *w`, `[i][4]` row view): 87..88 lines; (d) a `bc[2]` inner-array record view: 81 / 4555; (e) **a and zero typed (`D_800C1B94[i].a`, `.zero`), b and c through `((u32 *)D_800C1B94)[i * 4 + 1]` / `[i * 4 + 2]` (and `[(9 + i) * 4 + 1]` etc. in loop 2), loop 2 in the target's order: MATCH**, `make check` green with it as plain C | Form (e) mixes the typed record with a flat word index for two of its fields; no ruling covers that (C7: word arithmetic across record boundaries). Question 1 in the report. The b / c stores need an address the loop optimiser reduces to its own pointer (the target steps four separate pointers), which the typed field address (`sym + i * 16 + 4`) never gives. |
| `func_80024BAC` (416 B), twin `func_800267AC` | 22 / 683 each | unchanged | none new by hand (retry19c: no honest form left) | Register choice: mask / group end in s6 / s5 swapped, `fns` and the packed word. Farm permuter `azdp382c` (30 min, 8 cores, 75k iterations): best 3010 against a base of 3580 on its scale, from `bits = group_end` (overwrites the bitmap cursor: wrong behaviour) and a dead pointer store: refused. |
| `func_80033F04` (696 B) | 96 / 3473, 780 / 696 | unchanged | the seven scratch globals defined in this file instead of `extern`: 112 / 3603 | The target stores matrix and vector members with `%gp_rel(D_8009857C + 4)` etc.; our maspsx gives `lui` / `%lo` for every member at a nonzero offset, even for objects the file defines in `.sbss` (offset 0 gets `%gp_rel`). A toolchain gap (found work), not a C form. |
| `func_8002D9A0` (740 B) | 121 / 7677, 824 / 740 | unchanged | (a) `corners` without `= {0}`: 94 / 4877, 720 / 740; (b) plus the record's two GTE words (+8, +0x10) copied to a stack vector before `lwc2`, as the target does: 99 / 4621, 748 / 740 | Several structural differences (the count read and cleared with its own `lui`, the stack vector, saved-register choice for the scratchpad constants); over the time box. (b) shows the original reads no uninitialised pad: it copies the record's words. |
| `Camera_run_queued_command` (288 B) | 68 / 5615, 256 / 288 | **MATCHING** (`2f6d09f7b`, naming `7d8407eea`) | the two 0xE4-byte camera blocks copied whole as `CameraWork` (the asm's four-word unrolled block move), the mode byte +5 as a real field, cases 0 and 6 written out (the table spans 0..6) | The rodata split had already lifted the 4 mod 8 table block; `make check` proves the table's place. |

## Found work

- **maspsx: `%gp_rel` for member offsets** (`func_80033F04`). aspsx 2.56 at -G32 made `sh a0, D_8009857C+4` gp-relative; our maspsx emits
  `lui`/`%lo` for any small object accessed at a nonzero offset (offset 0 is gp-relative). Other main functions that store members of
  small (<= 32 B) globals may hit the same thing. Measure-first tool work (`docs/compiler.md`, gate D1 if it changes settings).
- **permute_farm: `tools/extern_absolute.py` missing from the toolchain manifest.** `game.c`'s compile.sh pipes cc1's output through
  `tools/extern_absolute.py` (the per-symbol absolute extern, `bb41bb555`), but `toolchain_manifest` (tools/permute_farm.py) does not list it,
  so `check_tools` passes and the job dies on the node in about a second (`func_800137D4`, job `az8blt0r`: `pfjob rc=1 secs=1`; the farm
  copy `/farm/home/chris/mml` has no `tools/extern_absolute.py`). Every farm permuter run of a `game.c` function fails until the manifest
  names the file and `permfarm.sh cluster-setup` copies it.

## m7-cgen1b r2 (review fixes)

Base `5da1faf77` (no master merge). No other open branch (farmhits, lane3, lane4, swfix, lane6) changes `game_80037534.c` or
`game_8002D004.c`.

- **`Camera_run_queued_command`, typed externs (P1).** `D_800A3958` and `D_8009A478` are now one `extern CameraWork D_800A3958, D_8009A478;`
  (`CameraWork` and `Vec16` moved ahead of their first user). Sizes: `D_800A3958` starts the 0xE4-byte camera block (splat cuts it into
  field symbols, all inside 0xE4); `D_8009A478` is 0x120 bytes of bss up to `D_8009A598`, and only `Camera_run_queued_command` uses it, as this
  record. `CameraWork` holds no pointer type (the target object's address at +0xE0 sits in a `u8` pad), so C8 needs no native
  definition. The copies are plain assignments (`D_8009A478 = D_800A3958;` and back). The `CameraWork *camera = &D_800A3958;` users
  (`Camera_reverse_transition`, `func_80039630`, FUNCTIONAL `func_8003A264`) lose their casts. The PS1-layout byte-offset macros of the FUNCTIONAL
  camera functions and of MATCHING `func_800392CC` address `(u8 *)&D_800A3958` and are otherwise unchanged. No other file declares either
  symbol. Result: `Camera_run_queued_command` MATCH; `make check` all 251 files byte-identical (`cd7c99923`). It stays MATCHING; its functest stays
  removed.
- **`func_8002D9A0`, `addPrimLen` (P2).** Both ordering-table sites are `addPrimLen(slot, rec, 9)` (`640f061a9`). The macro puts the length
  first (`(9 << 24) | *slot`), so the FUNCTIONAL score moves from 121 / 7677 to 125 / 7712 lines / score (824 / 740 B, same size). The
  stored words and their order are unchanged. Its functest passes (3,907 checks).
- **`func_80067E6C` (r1 question 1), orchestrator ruling under the existing rules.** A word read or store over typed fields through a cast
  or a flat word index is refused (11-03 cast word read, 11-04 cast word store), so the byte-identical flat-index form is not MATCHING.
  It stays FUNCTIONAL with its functest; no user question.

r2 left the functests of the MATCHING `Camera_reverse_transition` and `func_80039630` in place (the r2 review's P2).

## r3 (review of r2)

- **`Camera_reverse_transition`, `func_80039630`: functests dropped (P2).** Both are MATCHING, so they have no functest (the brief's rule, the
  orchestrator's decision). `src/pc/functest/Camera_reverse_transition.c` and `func_80039630.c` are deleted, with their declarations in
  `functest.h` and registrations in `main.c`; `Camera_reverse_transition`'s comment no longer says the test was kept. The `func_80039630` callee
  double in `wraps.c` (`FTE_39630`, used by `func_8003EEC0`'s test) and its `configure_pc.py` wrap entry stay: they belong to
  `func_8003EEC0`'s fixture, which still passes (6,047 checks). Every FUNCTIONAL fixture stays (`func_8002D9A0` included). `make check`
  all 251 files byte-identical (`62f8d3c80`).
