# m7-stageasm35

Range base: `71df6334d591813f7d7df9fc153166538f4981cb` (required master merge).

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_8011C694` | st06/text_80117290 | 508 / 508 B | 0 | MATCHING: carried the typed st05 `func_80120F50` form with the st06 table's exact `(StgRec *, u32)` entry type. Corrected the existing `func_8011CFE8` declaration and caller to pass the record. Widening `side` gives 23 differing lines, 496 B; caching `cell->blend` gives 46, 476 B; caching the three `cell->dir` reads gives 22, 488 B. |
| `func_80114F48` | st06/text_801142A8 | 96 / 96 B | 0 | MATCHING: replaced the D8 byte pointer across fields with a complete eight-byte effect-word array view. Focused test checks all nine arguments, call-time memory, post-call word clearing, and preservation of the second word. |
| `func_80104E94` | st19/text | 112 / 112 B | 0 | MATCHING: split the release-state halfword into its byte fields. The read is at +0x34D, correcting the old +0x30D prose. Callback test covers all flag bytes, state-byte wrap and flag/link mutations after calls. |
| `func_80115F34` | st06/text_801142A8 | 108 / 116 B | 9 | FUNCTIONAL: removed the early single-use sub-record pointer. Remaining differences are the saved register, frame and final address calculation. Exact-type dispatch adapters and callback snapshots check the post-handler condition and final sub-record pointer. The inverted-condition compiled mutant fails. |
| `func_80113460` | st19/text_80112D00 | 120 / 132 B | 12 | FUNCTIONAL: final-use typed sub-record argument removes D7. Frame/saved-register and address timing differ. Test covers all state bytes, stage selectors below/equal/above 10 and 30, post-animation global/state changes, and call-time record snapshots. |
| `func_80120968` | st06/text_8011FE3C | 164 / 164 B | 9 | FUNCTIONAL: the typed parent view serves two fields; unsigned shift with a masked count models sllv for all byte indices. Remaining differences are the count mask, constant placement and register allocation. Test covers all indices, three flag modes, both live-bit outcomes and matrix callback mutations. |

| `func_80106898` | st0e/text_8010148C | 168 / 168 B | 5 | FUNCTIONAL: removed the early single-use byte pointer. Direct target-halfword reads change the load base and register allocation (score 225). Exhaustive pitch and signed/wrap-boundary tests preserve the equality callback path. One 30-minute farm permuter run is pending. |

| `func_80104344` | st06/text_80103438 | 176 / 176 B | 10 | FUNCTIONAL: request stores follow the asm order, removing the unexplained early ready-byte store. Unsigned addition defines the wrapping fixed-point lift. Conservative name-based diff is 10 lines (score 250); fresh-ELF mode reports 13 including immediate/relocation rendering differences. The instruction-order miss is the early constant 1. Boundary/callback tests cover every high halfword; a 30-minute farm permuter is pending. |

The other ten primary candidates remain guarded by plain assembly copies in other lanes' overlays; the task report records each copy. The st19 `func_8010A924` / `func_8010ABC0` pair remains owned by lane1 pending its master integration.
