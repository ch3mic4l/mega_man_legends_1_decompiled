# hard.md continued: m7-h1hdr1

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-h1hdr1 (lane6, r2): st00 `func_801078B8` after the pad101 split

The r1 header commit shrank `StgRec.pad101` to two bytes (`s8 f107` named), which left st00 `func_801078B8` (FUNCTIONAL, lane3's m7-cgen1c
form) writing `*(s8 *)&obj->pad101[6]`, past the array: undefined on the PC (review P2). r2 merged master (cgen1c), then wrote the store as
`obj->f107 = -1`, the padstudy1 plan item P1.

| Function | Before | After | Result |
|---|---|---|---|
| st00 `func_801078B8` (`interactive_objects.c`) | FUNCTIONAL: `*(s8 *)&obj->pad101[6] = -1`; `--nonmatching`: only relocations and branch offsets differ (score 50) | `obj->f107 = -1` | `tools/diff.py`: MATCH; `make check` byte-identical (every MATCHING function of the file unchanged); MATCHING, functest `st00_func_801078B8.c` removed |

Lints over the promotion: formlint 0 PLAIN MATCHES (two NEEDED, both commented: `grp->link38` 34 lines / 656 -> 628 B, `obj->f02` 75 lines /
656 -> 648 B); devicelint 0 findings. The `Stg4E0Grp` view at +0x4E0 (`/* PS1-layout */`) follows the header's "cast its address" note for
`f4E0`, as st19 and st07 do. No other reference indexes a pad array r1 shrank past its new bound (`pad101`..`pad150`, `pad3B5`).
This closes the open rows for this function in `docs/hard/hard-m7-st19tail1.md` and `docs/hard/hard-m7-cgen1c.md`.
