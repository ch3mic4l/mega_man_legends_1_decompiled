# m7-bigcodegen2: main func_80038894, func_80053B40, func_8005ACA8, func_8005E144

2026-11-19, lane farmhits (mml-coder), base `9dd28e260` (the master merge). This is the retry pool of m7-bigcodegen1.

**How we measured.** Each function's `#ifdef NON_MATCHING` was switched to `#if 1` in the real build. Then
`ninja build/us/main.elf` was run, then `tools/diff.py FUNC` (the linked diff, by name). Each row is the figure after
that step, and it keeps the steps before it. "Q35 setting" means `absolute_externs: [D_80098934]` for
`collide_moji_hud.c` plus a sized declaration of D_80098934 in that file (user Q35, 2026-11-10: measure first, keep only on a
MATCH with every neighbour unchanged).

## func_80038894 (2,616 B, `camera.c`): FUNCTIONAL

| Step | Lines | Bytes (ours / asm) |
|---|---:|---:|
| start (m7-bigcodegen1's committed form) | 26 | 2620 / 2616 |
| an unused `s32 frame_gap[4]` after `vec[4]` (the asm's 0x40 frame; nothing touches sp+0x20..0x2F) | **20** | 2620 / 2616 |
| *the same, with `vec[3] = 0` left out (measure only: the word is read later, UB on PC)* | MATCH | 2616 / 2616 |

Commit `7b46a095b` has the 20-line form. Only the fourth vector word's store is left (`sw zero,0x1c(sp)`, 4 B; the
other 19 lines are the shifted addresses after it). The asm never writes that word, and func_80037FB4 copies it into
D_80098678[3], which func_8003A264 passes on. So the "unwritten pad" rule (no code reads the member) does not apply. The
byte-identical form needs the ps1-split R2 class (user 2026-11-19: PS1 leaves the store out, PC sets the value). That
class exists only on lane3 (m7-ps1split1). Once it is on master, the form is FAKEMATCH(frame-pad, ps1-split).

## func_8005ACA8 (1,964 B, `collide_moji_hud.c`): FUNCTIONAL

| Step | Lines | Score |
|---|---:|---:|
| start, re-measured | 77 | n/a |
| Q35 setting only (measure) | 63 | n/a |
| the setting with the first DR_MODE as a pointer `m1` of its own block | 10 | 470 |
| no setting, the first DR_MODE's packet (`u32 at = *prim_ptr`) in its own block (commit `945767b33`) | 26 | 1055 |
| the same plus the setting | 10 | 470 |
| plus the last link's buffer pointer in its own block | 4 | 230 |
| plus the first group's buffer pointer (`frame_db`) in its own block | **MATCH** | 0 |

Variants that did not help (all with the setting): the DR_MODE pointer built by `PS1_A(m1 + 1)` (the same 26 lines with
no setting, but a FAIL on the PC: KSEG1 came back as KSEG0, so the raw word `at + 0xC` stays); inline `db` reads (I, K:
+8 B, a second load); J (55); A, B, C, F, G (63); the first link's pointer block-scoped, or both links' (37 lines, +8 B);
a second named local for the first link (37). In isolation (cc1 on small test files), a `[]` extern gets its address
CSE'd into a saved register across calls. A small one (scalar or `[1]`) is read with `lw` at each use. Its load comes
after the tag read only when the pointer is block-scoped or used once.

Commits: `ab40264db` (MATCHING, the setting, the D1 amendment row, `tests/test_compilers_config.py`), `c81c56298`
(the declaration with its one-word extent `[1]` instead of a scalar, because the file's four `u32 *disp` readers take its
address; an xdecl exception entry), `60b558168` (func_8005D39C's FUNCTIONAL PC body reads the word through
`PS1_P(u32, PS1_A(D_80098934))`. Once D_80098934 has a size, host gcc assumes the primitive's stores can't reach it, and
the functest case with the primitive over the word aborts; the same happens with the scalar form). `make check` is
byte-identical: every other function of the file is unchanged. The functests of all 66 functions of the file that have
one PASS (`pc_functest --only` for each).

Review fix (m7-bigcodegen2fix r1): the historical zero-line form indexed outside `MojiDB.ot[4]` when the signed
layer was -1. The FUNCTIONAL body now computes the destination word in PS1 address space. The fixture's
layer -1 case still reaches buffer +0x6C. The normal PS1 build uses the original asm and drops the Q35 override,
the sized declaration and the PC alias workaround that depended on it.

## func_80053B40 (1,980 B, `collide_moji_hud.c`): FUNCTIONAL

| Step | Lines | Bytes (ours / asm) | Score |
|---|---:|---:|---:|
| start, re-measured (with or without the Q35 setting) | 68 | 1976 / 1980 | 2515 |
| both DR_AREA packets through `u32 at` blocks (as ACA8) | 150 | | 3980 |
| the same with the links block-scoped (148..149) | 148 | | 3565 |
| the first clip-rectangle link's buffer pointer in its own block | 62 | 1976 / 1980 | 2275 |
| both clip-rectangle links | 56 | 1976 / 1980 | 2035 |
| plus the glyph's link | 44 | 1976 / 1980 | 1965 |
| plus the final DR_MODE's link (all four; `MOJI_LINK` with a block of its own, commit `dd7b6db39`) | **44** | 1976 / 1980 | 1965 |
| the same macro as `do { } while (0)` | 104 | 1980 / 1980 | 4010 |
| the DR_AREA load through a block temp, function-scope `area` (each, both) | 44 | 1976 / 1980 | 1965 |

What is left: the flag word's `0x8000000 >> n` build order at the top (8 lines, 4 B), the two DR_AREA loads (the asm loads
into v0 and then moves to s1; ours loads into s1 directly), and the stores around the first clip rectangle (the asm keeps
the scratchpad address in v1, ours in a2).

## func_8005E144 (`collide_moji_hud.c`): FUNCTIONAL, not promotable here

Re-measured: 116 lines (score 890), with or without the Q35 setting (it was 135 in m7-bigcodegen1's rows). Its body uses the
cast word stores `*(u32 *)&q->x0 = ...` (class D16, excluded) and PS1_ORDER. So even a byte-identical form needs ps1-split
R1 (user 2026-11-19), which is only on lane3.

## Permuter jobs

All jobs were `tools/permute_farm.py --time 1500s --cores 8 --where any`. The farm was full with a test run, so none
of them started: each was still `queued` 40 to 55 minutes after it was submitted. Each was then cancelled, either because
its function's form had moved on or because it could not be promoted.

| Job | Function, start form | Final score |
|---|---|---|
| olz9ntp2 | func_80053B40, the 68-line form | none (never started; cancelled, form superseded at 44) |
| olzpi2vx | func_80053B40, the 68-line form | none (never started; cancelled, form superseded at 44) |
| om04lr0a | func_8005ACA8, 77 lines, no setting | none (never started; cancelled after the MATCH) |
| om0kgs6d | func_8005ACA8, 77 lines, no setting | none (never started; cancelled after the MATCH) |
| om74zlki | func_8005ACA8, 63 lines, Q35 setting | none (never started; cancelled after the MATCH) |
| om7obj6t | func_8005ACA8, 63 lines, Q35 setting | none (never started; cancelled after the MATCH) |
| omdb2gac | func_8005ACA8, 10 lines (variant E), Q35 setting | none (never started; cancelled after the MATCH) |
| omdub367 | func_8005ACA8, 10 lines (variant E), Q35 setting | none (never started; cancelled after the MATCH) |
| omedufta | func_8005ACA8, 10 lines (variant E), Q35 setting | none (never started; cancelled after the MATCH) |
| om1wemu7 | func_8005E144, 116 lines | none (never started; cancelled: needs ps1-split R1) |
| om2grcnu | func_8005E144, 116 lines | none (never started; cancelled: needs ps1-split R1) |

### m7-bigcodegen2fix r1: func_80038894

Five parallel searches used `--where any --cores 4 --time 900s --queue-wait 1800`. The two runs on the
26-line body were independent random searches. Each improved start initialized `vec[3]` before its first read.

| Job | Start | Queue (s) | Terminal result | Best permuter score |
|---|---|---:|---|---:|
| `oprxiaf9` | 26-line body, first search | 449 | 900 s limit, rc 124 | 40 |
| `oprxlk9i` | 26-line body, second search | 1211 | 900 s limit, rc 124 | 140 |
| `oprxe79w` | 20-line frame-gap body | 310 | 900 s limit, rc 124 | 140 |
| `oprxl64h` | Frame-gap body, `vec[3] = 0` before blending | 1182 | 900 s limit, rc 124 | 40 |
| `oprx69l1` | Frame-gap body, `vec[3] = 0` just before the `vec[2]` store | 281 | 900 s limit, rc 124 | 140 |

All five collectors and watcher `j1588` exited 0. All jobs started within the queue limit and ran once.
The scores are from the permuter. The committed 20-line FUNCTIONAL body remains in use.
