# m7-arrarg1-r2fix: 456-byte motion-family compiler measurements

2026-11-03, lane4, base `f3170446e`. The user authorized a D1 measure-first
retry of st05 `func_8012114C` and its st06 `func_8011C890` / st08
`func_80109DF4` copies. All three retain their existing FUNCTIONAL C.

The unchanged st05 source was scratch-compiled through `configure.cc_stages`
and `gprobe.compile_c`, with `NON_MATCHING`, cc1 2.7.2-psx, unsigned char,
`-G0`, and the configured flags. Each row changes only the named setting.
`diff.diff_function` compared the target function against the expected object
using the fresh linked st05 ELF for relocation addresses. Expected size: 456 B.
The table gives differing listing lines, asm-differ score, and compiled bytes.

| Setting (added to `-O2` unless stated) | Lines | Score | Bytes |
|---|---:|---:|---:|
| `baseline` | 12 | 120 | 456 |
| `-fno-schedule-insns` | 36 | 1805 | 476 |
| `-fno-schedule-insns2` | 43 | 1679 | 468 |
| `-fno-expensive-optimizations` | 17 | 250 | 456 |
| `-fno-schedule-insns -fno-schedule-insns2` | 64 | 4004 | 520 |
| `-fno-schedule-insns -fno-expensive-optimizations` | 38 | 2110 | 488 |
| `-fno-schedule-insns2 -fno-expensive-optimizations` | 43 | 1959 | 468 |
| `-fno-schedule-insns -fno-schedule-insns2 -fno-expensive-optimizations` | 64 | 4004 | 520 |
| `-fno-cse-follow-jumps` | 16 | 430 | 464 |
| `-fno-cse-skip-blocks` | 12 | 120 | 456 |
| `-fno-strength-reduce` | 12 | 120 | 456 |
| `-fno-delayed-branch` | 37 | 2540 | 500 |
| `-fno-caller-saves` | 12 | 120 | 456 |
| `-fno-omit-frame-pointer` | 24 | 573 | 472 |
| `-fno-gcse` | 12 | 120 | 456 |
| `aspsx 2.34` | 14 | 130 | 456 |
| `aspsx 2.50` | 12 | 120 | 456 |
| `aspsx 2.67` | 12 | 120 | 456 |
| `aspsx 2.77` | 12 | 120 | 456 |

No alternative matches or improves on the baseline 12 lines / score 120.
No compiler setting, source cut, build configuration, or family promotion is
retained. The two copies need no setting propagation because the st05 gate
never passed. Their FUNCTIONAL tiers and source bodies are unchanged.

The experiment compiled the existing whole source file to measure the target;
it did not install a whole-file override. As a diagnostic, function bytes and
relocations of the other functions were also compared with the baseline object.
Only `-fno-caller-saves`, `-fno-gcse`, and aspsx 2.50/2.67/2.77 left every other
compiled function unchanged, and each retained the target's 12-line mismatch.
Because no setting matched the target, no per-function cut or acceptance build
was warranted. The final `make check` verifies the retained production tree.
