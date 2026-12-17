# m7-clsring1 r1: `Load_screen_close_ring` (F018), hand forms seeded from the cc1 2.6.3 Da/0u shape

Task m7-clsring1 r1 (lane decomp, 2026-12-16). Seed: tailtool1's compiler matrix (`docs/hard/hard-m7-tailtool1.md`),
cell Da/0u (cc1 2.6.3-psx, aspsx 2.56, -G0, unsigned char) reported at equal length 233 -> 158 (-75). Earlier forms:
`docs/hard/hard-m7-fnlmain4.md`, `hard-m7-fnlmain7.md`, `hard-m7-fnlmain10.md`, `hard-m7-lane6.md` (not repeated here).
No asm, no bytes.

Figures are `tools/diff.py Load_screen_close_ring --nonmatching --unit main/game_80017618 --by-name` in MJS
(differing lines, built / expected bytes 1,624, score). Each form is the body with one or more text replacements.

## Result

Best form, committed as `bb6cce10cc`: **70 lines, 1,624 B (equal size), score 1,200** (by-name diff; the body at BASE `3c8546c565`
measured 128 lines, 1,620 B, score 2,205 by name in this task's tool run; the first committed form `cf28207619`: 84 lines, score
1,095 by name). Ranked by differing lines at the exact size, as every table here; the score (diff.py's weighted figure, which the
permuter uses) is lower for `cf28207619`. No match; F018 stays FUNCTIONAL.

## Step 1: the Da/0u cell is not a better shape

MJS `261216-052636-1b9dfd` built the BASE body both ways (`261216-051951-0f30b7` failed before the build: my script ran no
`make configure`; infrastructure of the script, not of MJS):

| Build | Lines | Size (B) | Score |
|---|---|---|---|
| project compiler (Pa/0u, the real setting) | 128 | 1,620 | 2,205 |
| cc1 2.6.3-psx Da/0u (tailtool1's cell) | 177 | 1,624 | 3,015 |

Side by side, the 2.6.3 output gets **no** spot right that the project compiler gets wrong. At 0x1670-0x1674 (the
sub-state 0 initialisation loop: not sub-state 1 as fnlmain7/10's variants assumed) both compilers order the stride/a2
pair the same way and both shift the next-vertex register by one; 2.6.3 adds an s2/s3 swap and takes `mflo` into v0
where the original uses t4. It reaches the exact length only through an extra load-delay nop at 0x1804. tailtool1's -75 is
an artifact of its equal-offset metric (equal length lets more lines align), not a closer allocation.

## Step 2: hand forms for the project compiler

| Job (MJS) | Form | Lines | Size (B) | Score |
|---|---|---|---|---|
| `261216-053754-64fedc` | base (BASE body) | 128 | 1,620 | 2,205 |
| | inline_next: `j` dropped, `(i + 1) & 0x1F` inline in sub-states 1 and 2 | 100 | 1,620 | 2,060 |
| | i_eq_j, init_ipp (init loop spelling) | 128 | 1,620 | 2,205 |
| | init_j | 131 | 1,620 | 2,370 |
| | dec_b4_u8: counter decrement as `--Fade_ctl.b4` (u8) | 129 | 1,632 | 2,500 |
| | dec_b4_s8cast: `--*(s8 *)&Fade_ctl.b4` | 122 | 1,624 | 1,775 |
| | dec_ctl_idx | 128 | 1,632 | 2,300 |
| | inline + init_ipp + dec_b4_s8cast | 94 | 1,624 | 1,630 |
| `261216-054759-757170` | dec_u8left / dec_u8assign | 97 / 100 | 1,620 | 2,310 / 2,250 |
| (all on inline_next) | dec_u8pre (`(s8)--*(u8 *)&Fade_ctl_counter`) | 95 | 1,624 | 1,830 |
| | db2_inline (second `db` load inline in the `addPrim`) | 84 | 1,640 | 2,170 |
| | db_all_inline | 136 | 1,664 | 4,260 |
| | c2_storefirst / c2_s8assign / c2_u8tmp (sub-state 2 counter) | 100 / 100 / 99 | 1,620 / 1,620 / 1,624 | 2,060 / 2,250 / 2,210 |
| | init_u32p (init words through a `u32 *`) | 90 | 1,620 | 1,525 |
| | init_order (word 5 before word 3) | 100 | 1,620 | 2,055 |
| `261216-055955-e5d4e3` | u32p + pre | 85 | 1,624 | 1,295 |
| (all on inline_next) | **u32p + b4 (committed)** | **84** | **1,624** | **1,095** |
| | u32p + b4 + c2t | 83 | 1,628 | 1,385 |
| | ord + u32p + pre | 87 | 1,624 | 1,315 |
| | u32p + pre + db2 / u32p + b4 + db2 | 74 / 73 | 1,648 | 1,805 / 1,605 |
| | u32p + pre + c2t + db2 | 73 | 1,652 | 2,095 |

`261216-055614-655ebb` was the first submit of the third batch; it failed on a typo in my script's path and was resubmitted as `e5d4e3`.

The forms that inline the second `db` load cut lines but add 16-28 bytes; the committed form is the best at the
exact size. What is left: the buffer byte and the `db` pointer in swapped registers, the mask registers one off, and in
sub-state 1 the counter's address, which cc1 keeps in a register for the load and the store (the original loads it twice).

The committed form reaches the counter through `Fade_ctl.b4`, the same byte as `Fade_ctl_counter` (the `FadeCtl` comment
says so; both are PS1-layout, ps1ram-backed), so the PC behaviour is unchanged; the functest checks it.
The plain `Fade_ctl.b4` spelling failed the tip's `make pc-check` (extern-bounds, decl-vs-decl alias
`Fade_ctl_counter+Fade_ctl`; tip gate MJS `261216-071142-11b424`): `9b9e11d9e3` reaches it through
`PS1_RAM_REF(FadeCtl, Fade_ctl).b4`, as `Load_screen_expand_ring` does; on PS1 the macro is its argument (same object code).

## Permuter (on `cf28207619`)

Two MJS permuter searches (each capped at 1,800 s), base score 1,080 (prep jobs `261216-060814-eb7826`, `261216-060816-83e7ef`):

| Search (MJS) | Passes | Best | What the best does |
|---|---|---|---|
| `261216-062221-dc137c` | default | 860 | duplicates the `db` reload + `addPrim` of sub-state 1 into both arms of an `if` on the OT word: a code-duplication device, not plain C |
| `261216-062228-9076dd` | `--type-passes` | 805 | the same duplicated `if (i)` arms, plus `i <= 31`, a chained assignment and an `if (1)` in sub-state 2: devices |

The plain hints below the device scores (893-905): case 2's `left` copied into `buf` before the test and the outer radius,
the next index hoisted into a temporary, a chained store of the decremented counter. They were measured as hand forms (below).

| Job (MJS) | Form (on `cf28207619`) | Lines | Size (B) | Score |
|---|---|---|---|---|
| `261216-070032-382557` | b0 (the committed form, control) | 84 | 1,624 | 1,095 |
| | **bufl: case 2 copies `left` into `buf`, `k`, the zero test and `outer` from `buf` (committed as `bb6cce10cc`)** | **70** | **1,624** | **1,200** |
| | bufl2: only the zero test and `outer` from `buf` | 68 | 1,628 | 905 |
| | nx: next index in a temporary | 86 | 1,624 | 1,105 |
| | bufl2 + nx | 70 | 1,628 | 915 |
| | c2assign: chained store of the decremented counter | 84 | 1,624 | 1,285 |
| | bufl2 + c2assign | 90 | 1,628 | 1,420 |

`261216-065537-f0c10f` (the same set) stopped on its first `diff.py` under pipefail and is not counted. A measurement
note from `382557`: with a freshly linked `main.elf` diff.py compares by address and reports BASE `3c8546c565` as 170 lines,
1,620 B, score 2,450 (MJS `261216-080524-2021e1`, matching the brief's "170-171" starting figure), `cf28207619` as 124 lines,
score 1,320 (MJS `261216-070032-382557`), and the tip (`bb6cce10cc` / `9b9e11d9e3`) as 113 lines, score 1,430 (MJS
`261216-072432-fa5ea7`), whether or not `--by-name` is given. Every table and headline figure in this file is the by-name
comparison (BASE 128 lines -> `cf28207619` 84 lines -> tip 70 lines).

bufl2 (68 lines) is 4 B longer; the device-free plain forms of the permuter hints are exhausted at the exact size.
