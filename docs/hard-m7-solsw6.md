# m7-solsw6 r1: FUNCTIONAL to MATCHING retries

Base: `b056cb15b`. Compiler settings are unchanged (`main/game_800203A8`, -G32).
Initial figures use `tools/diff.py FUNC --nonmatching` against the current linked ELF.
Explicit candidate forms use the same `gprobe.compile_c` and `diff.diff_function`
pipeline on temporary copies of the complete source file, with the current ELF's
symbol resolver. A control precedes each candidate set; scratch-build relocation
differences are not a MATCH verdict. Only an in-place matching build plus
`make check` can establish promotion. No permuter or farm jobs were run.

## func_80024BAC: unchanged (4 minutes)

Initial: 22 differing lines, 416 / 416 B, score 683. After the `func_80020A4C`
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
