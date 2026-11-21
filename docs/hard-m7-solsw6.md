# m7-solsw6 r1: FUNCTIONAL to MATCHING retries

Base: `b056cb15b`. Compiler settings are unchanged (`main/game_800203A8`, -G32).
Initial figures use `tools/diff.py FUNC --nonmatching` against the current linked ELF.
Explicit candidate forms use the same `gprobe.compile_c` and `diff.diff_function`
pipeline on temporary copies of the complete source file, with the current ELF's
symbol resolver. A control precedes each candidate set; scratch-build relocation
differences are not a MATCH verdict. Only an in-place matching build plus
`make check` can establish promotion. No permuter or farm jobs were run.

## func_80024BAC: unchanged (4 minutes)

Initial: 22 differing lines, 416 / 416 B, score 683. After the `Map_window_draw`
promotion and naming pass, the paired scratch control is still 22 lines and
416 B, score 823. The changed relocation context accounts for the score change.

Earlier forms reviewed: `hard-m7-mainuntried1.md`, `hard-m7-mainretry3.md`,
`hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`, `hard-m7-farmhits26.md`,
and the function's entries in `hard-m7-lane6.md` / `hard-m7-mainrule1.md`.
The already logged counted loops, typed vector, nested LOD branches and direct
record loads were not repeated.

| New form | Lines | Score | Built B |
|---|---:|---:|---:|
| Named `const` address mask, before scratchpad, before record pointer, or after callback-row declaration | 22 | 823 | 416 |
| Explicit callback-word local | 22 | 823 | 416 |
| Reuse the dead model-address word for the selected packed word | 22 | 823 | 416 |
| Select the LOD as a byte offset | 30 | 1680 | 416 |
| Walk the callback row from its table base in two pointer operations | 22 | 1014 | 416 |
| `const` callback-row pointer | 22 | 823 | 416 |
| Reuse the selected-word pointer for the final model argument | 22 | 823 | 416 |
| Immutable packed word in a block covering its real lifetime | 22 | 823 | 416 |
| Pointer to the actual 32-record group array | 28 | 1045 | 420 |
| Exploratory non-const address mask | 23 | 1002 | 416 |

A mixed-declaration spelling of the immutable word does not compile with gcc
2.7.2; the scoped declaration above is the valid replacement. The exploratory
non-const mask was not a match and was not retained; no extension of the
store-mask ruling is requested. The named-constant, dead-local reuse and typed
array forms remain plain C, but do not resolve the saved group/mask registers,
packed-word register or prologue schedule. Production is unchanged.

Family: `tools/families.py` identifies the 416 B copy `func_800267AC`; it is
outside this worker's pool and was not edited.

## func_800238B4: unchanged (4 minutes)

Initial: 115 differing lines, 812 / 852 B, score 4371. The paired control after
the map-window promotion is 113 lines, 812 B, score 4361. Prior notes read:
`hard-m7-mainretry3.md`, `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`,
`hard-m7-mainuntried2.md`, `hard-m7-mainmid1.md`, `hard-m7-swfix23.md`,
`hard-m7-mainrule1.md`, and the scene-view entry in `hard-ptrorder.md`.
The old per-word matrix loads and indexed GTE word view were not repeated.

| New form | Lines | Score | Built B |
|---|---:|---:|---:|
| Complete 0x10C-byte marker-slot type, pointer cursor | 113 | 4361 | 812 |
| Same actual slot array indexed directly | 105 | 3733 | 796 |
| Compute the current record address at each iteration | 105 | 3543 | 804 |
| Store the mode byte before the independent resets | 113 | 4361 | 812 |
| Matrix address at its two immediate GTE uses | 88 | 3821 | 812 |
| Existing whole-vector `gte_ldv0` interface | 108 | 3943 | 804 |
| Direct global byte-array indexing | 132 | 5197 | 844 |
| Global indexing plus whole-vector load | 125 | 4909 | 836 |
| Global indexing, inline matrix addresses, whole-vector load | 101 | 4374 | 836 |

The typed record uses real flag/kind/state, dimensions and the position at
+0xAC, with a complete 0x10C layout. These forms respect the typed-pointer,
array-cursor and independent-field-order rulings, but none matches. The 88-line
form has fewer lines but a worse score than the 3543-point form; neither is
retained. The handwritten GTE address registers, stack layout, loop state and
timer-address schedule remain different. No frame gap or early one-use pointer
was introduced. Production is unchanged.

## func_80020BB4: unchanged (5 minutes)

Initial: 118 differing lines, 1708 / 1700 B, score 1997. Paired control after
the map-window promotion: 116 lines, 1708 B, score 1992. Prior entries read:
`hard-m7-mainbig5.md`, `hard-m7-mainfourth1.md`, `hard-m7-lane6.md`,
`hard-m7-lane6big16.md`, `hard-m7-mainretry3.md` and `hard-m7-mainrule1.md`.
The old uninitialized-height objection was already disproved: `Map_cell_cull`
writes `pos->vy` in both arms before reading the vector. Its redundant caller
initialization was already removed by mainbig5 and was not retried. Neither
were the logged typed bounds/window/origin forms.

| New form | Lines | Score | Built B |
|---|---:|---:|---:|
| Reuse consumed sine/cosine locals for the two cell centres | 114 | 1962 | 1708 |
| Then reuse the dead centre for yaw | 136 | 2329 | 1716 |
| Then reuse dead halfwidth/radius locals for heading angles | 116 | 2204 | 1716 |
| Real typed pitch/yaw pair, both fields used | 133 | 2977 | 1684 |
| Complete depth-limit store in each branch | 112 | 1512 | 1708 |
| Branch stores plus reused centre locals | 110 | 1482 | 1708 |
| Reuse each heading angle for its final cosine result | 143 | 3194 | 1716 |
| Same angle reuse plus branch stores | 138 | 2709 | 1716 |

The dead-local-reuse, typed-subrecord and complete-arm rulings cover these
forms, but none matches. The best score still has the additional saved
register/frame, yaw-address CSE, and changed arithmetic registers. The typed
angle pair has fewer bytes than the original but a worse score. Production
is unchanged; all new forms were scratch-only.

## func_80023144: unchanged (2 minutes)

Initial: 179 differing lines, 1316 / 1320 B, score 4710. Paired control after
the map-window promotion: 179 lines, 1316 B, score 4715. Prior notes read:
the entries in `hard-m7-lane6.md`, `hard-m7-mainbig5.md`,
`hard-m7-mainretry3.md`, `hard-m7-mainrule1.md`, `hard-m7-userpath61.md`,
and `hard-ptrorder.md`. The 16 typed camera/background/coordinate-copy forms,
mode-command reorder and old local 32x32-size form were not repeated.

| New form | Lines | Score | Built B |
|---|---:|---:|---:|
| Named const mode/sprite lengths and RGB mask before the record loop | 179 | 4715 | 1316 |
| Reverse independent sprite x/y stores | 179 | 4730 | 1316 |
| Both of the preceding forms | 179 | 4730 | 1316 |
| Load the scratchpad cursor before the independent coordinate reads | 179 | 4715 | 1316 |
| Reuse the consumed x delta for ratan2's heading result | 182 | 4890 | 1316 |

The named-constant, independent-store/read-order and dead-local-reuse rulings
cover these candidates. The constants retain their original logical purpose
and are set once ahead of the loop; no dummy local or compiler setting was
added. None matches or improves on the paired control, so production is
unchanged.
