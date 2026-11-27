# Structural retries (m7-structural1)

The [functriage4 census](hard-m7-functriage4.md) supplied 24 FUNCTIONAL entries and 7,996 original bytes. Three move to MATCHING (736 bytes). Twenty-one stay FUNCTIONAL (7,260 bytes). Comparisons marked as held or scratch below measure the generated body in isolation.

## Matching

| Function | Bytes | Placement and source change |
| --- | ---: | --- |
| `main:Debug_mem_view_draw` (was `func_80012A5C`) | 360 | The exception-name table takes its own input at file offset `0x800`. The viewer matches at `-G32` with the format string in `game.c`'s `.rodata` at `0x80010040`. The `-G64` probe moved the string into `.sdata` and failed the comparison. |
| `st06:func_80113DE4`, `st06:func_801141EC` | 188 each | Moving `func_80113DE4` to the front of the adjacent unit preserves the two 0x14-byte jump table inputs at `0x3D0` and `0x3E4`. The earlier whole-file merge gave 0x2C bytes against 0x28. The two functions now share a source file and each other's original 0x28-byte frame layout. Named pair stores cover the field clears, and an unsigned shift reproduces the full 16.16 Y store. The existing stage 06 fixture still exercises both initializers. |

All three placement-only commits passed `make check` before the held guards were removed. The retained promotions passed their normal linked comparisons after the naming passes.

## Still FUNCTIONAL

Current held figures give differing lines, score, and built/expected bytes. Previous probes are identified separately.

| Function | Bytes | Exact blocker |
| --- | ---: | --- |
| `main:func_800175FC` | 24 | Restores live `$sp` from `0x80098B44` and returns using the restored stack. Placement cannot express the stack register write in C. The native hook leaves the host stack alone. [solsw96](hard-m7-solsw96.md) |
| `main:func_80017668` | 24 | Restores live `$sp` from `0x80098B68`, with no copy back. Its native hook leaves the host stack alone. [mainbig4](hard-m7-mainbig4.md) |
| `st03:St03_step_idle` | 28 | Held 1 / 100 / 32/28. The sole extra word is its own return delay-slot `nop`. The original consumes the word at the next symbol `0x8010D400`. A separate source cut still emits the delay slot. [matchsweep5](hard-m7-matchsweep5.md) |
| `main:func_800175D8` | 32 | Saves live `$sp` at `0x80098B44` and installs the scratchpad stack before returning. The native hook leaves the host stack alone. [solsw96](hard-m7-solsw96.md) |
| `st14:func_8010D9F8` | 56 | The first word is the Z store in the preceding path's delay slot. The tail uses the preceding body's saved registers and pops its frame. Sixteen stale spark-ring calls target the tail, so the existing native stop must remain. [retry16b](hard-m7-retry16b.md) |
| `st13:func_8010D9F8` | 60 | Entry is the delay slot of a call in `func_8010D928` and the tail restores that body's frame. Sixteen stale spark-ring calls reach this address. The existing native stop stays. [retry16b](hard-m7-retry16b.md) |
| `main:func_80017618` | 80 | Captures live `$sp`, installs `0x80280800` and jumps to the copy routine with the old stack bounds. Plain C has no representation for changing the active stack while preserving this return path. [mainbig4](hard-m7-mainbig4.md) |
| `st14:func_8010D984` | 112 | Held 27 / 1857 / 160/112. Its native C covers the full spawn and sound sequence, including the 56-byte tail. Treating the tail as a separate C function loses the original path's live registers and frame. [retry16b](hard-m7-retry16b.md) |
| `main:func_8002DE5C` | 144 | Held 12 / 698 / 136/144. The original separately forms both sweep ends and steps backward by 0x560. The compiler folds the first step into the base and the pinned pipeline uses different constant loads. The decision against an older assembler applies. [lane4d](hard-m7-lane4d.md), [compiler rulings](../compiler.md) |
| `st03:func_8010D400` | 192 | Held 16 / 494 / 176/192. The direct call lands on the delay-slot `nop` at `0x8010D400` and the table lands on the prologue at `0x8010D404`. Reassigning just the `nop` also leaves the saved `+0x348` tail base across calls unmatched. [matchsweep5](hard-m7-matchsweep5.md) |
| `st13:func_8010D928` | 208 | Held 21 / 1630 / 264/208. The C covers both paths and their shared epilogue. The earlier tighter draft loses a conditional call. A split still needs the delay-slot entry described above. [retry40a](hard-m7-retry40a.md) |
| `main:func_80037440` | 244 | Held 43 / 2410 / 240/244. The target has four distinct GP-relative word stores into byte counters. The earlier mapped `memset` and explicit byte clears preserve the signed indices in the fixture but miss the stores. A new word owner needs proof of the full counter backing extent and signed offset mapping. [retry34d](hard-m7-retry34d.md) |
| `st0e:func_8010E2D4`, `st14:func_80105D28`, `st1a:func_801292AC` | 248 each | Held 64 / 5020 / 264/248 each. The five-argument ABI places the first four incoming words in argument home slots in the original 0x20 frame. The compiler uses saved registers. Previous compiler and flag probes bottomed out at 260 bytes and preserved the frame mismatch. A file cut cannot change that allocation. [d1frame1](hard-m7-d1frame1.md), [stagerule1](hard-m7-stagerule1.md), [stageasm36](hard-m7-stageasm36.md) |
| `st00:func_80105DEC`, `st09:func_80109C94` | 576 each | Fresh scratch forms using `&origin` at the call give 17 / 767 / 564/576 in both units. Named flag and state pair accesses with that direct pointer give 16 / 567 / 564/576. The historical match retains the local address early, and the whole-record initializer through the local's own pointer was refused on 2026-11-03. Splitting the eight zero bytes would leave that early register lifetime and the raw hit-word and target-vector views. [rul31a](hard-m7-rul31a.md), [solsw33](hard-m7-solsw33.md) |
| `main:func_80033F04` | 696 | Held 98 / 3498 / 780/696. The target uses nonzero-offset `%gp_rel` for typed matrix and vector members. The current typed declarations emit absolute relocations. A frame sibling or text cut leaves those references unchanged. [retry38a](hard-m7-retry38a.md) |
| `st1a:func_80128F2C` | 864 | Held 92 / 2726 / 828/864. The historical one-line form changes the actual five-word call to by-value vectors and copies unwritten Z pad bits. The apparent frame sibling is in st14. [calleetype1](hard-m7-calleetype1.md), [cgen1h](hard-m7-cgen1h.md) |
| `main:func_8002DEEC` | 1,252 | Held 6 / 125 / 1248/1252. The original forms the fog-table low half with `ori $at` and has a small-constant `ori`; maspsx's supported expansion differs. The standing decision rules out the older assembler cut and patch. [mainbig5](hard-m7-mainbig5.md), [lane6](hard-m7-lane6.md), [compiler rulings](../compiler.md) |
| `main:func_8001FE38` | 1,348 | At `-G0`, plain `*format++` with `__builtin_next_arg` gave 167 differing lines, score 6,764 and 1,248/1,348 bytes in the linked trial. The removed `Debug_format_next(&format)` helper took the parameter's address at three cursor advances solely to keep it in the original `sp+0x24` argument home slot. The 2026-11-01 helper ruling refuses that form for MATCHING. The FUNCTIONAL body uses the direct cursor advance and keeps its fixture. The split zero word at `0x120C` remains a separate input after the jump tables. |

## Placement decisions

- May the formatter use its historical PS1-only `VA_START` form, `&(last) + 4`, to recover the original variadic argument home slot, and under which tier? The historical trial in [mainbig5](hard-m7-mainbig5.md) matched the instructions apart from padding, which now has its own input. The current body uses the compiler builtin.
- May the PS1 splitter or linker assign `0x8010D400` to the preceding function's delay slot and still expose callable labels at `0x8010D400` (direct call) and `0x8010D404` (table)? The native alias already covers table dispatch on PC. The PS1 extent and labels need a new rule. This would clear the first st03 row's only measured difference and provide the correct boundary for the second.
- May st13 and st14 keep a single PS1 assembly extent with its original interior tail label and expose that label separately from the native stop? That would describe the shared frames without changing the stale callers. Matching either primary body in C would still require reproducing the shared interior entry and its branch delays.
