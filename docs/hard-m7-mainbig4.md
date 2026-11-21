# Main give-ups: m7-mainbig4

Range base: `8e3d740971348e5e0c03d954367b2023e302fd36` (master merge).
FUNCTIONAL implementations retain the original assembly in the matching build.
Figures below use the configured compiler and `tools/diff.py --nonmatching`;
bytes are compiled C / original symbol extent. No compiler flags were changed.

| Function | Result / best device-free form | Differing lines (score) | C / original bytes | Residue |
| --- | --- | ---: | ---: | --- |
| `func_8001DD88` | FUNCTIONAL; translated stream, ordered byte stores, signed halfword result | 15 (1275) | 56 / 56 | Absolute stream-word loads/stores versus small-data selection; byte combination and registers. `PS1_ORDER` preserves native alias order and emits nothing on PS1. |
| `func_80017668` | ASM; architectural stack-pointer restore | not compiled | — / 24 | Writes `$sp`; no native runtime stack-switch interface or C representation was found. Needs a runtime policy, not a no-op substitute. |
| `func_800177F8` | FUNCTIONAL; inclusive pointer scan, fixed -1 mismatch result | 4 (220) | 40 / 40 | Loaded-word/constant registers and the constant in the branch delay slot. Farm search `usuutu6s` ended at 30 minutes; score-10 output changed the scanned address and parked a constant, so was rejected. |
| `func_80045FE4`, `func_80046008` | FUNCTIONAL; unsigned record byte +1 passed to the real class helper | 2 (260) each | 36 / 36 each | Dead result copy and return delay slot; identical pair. Representative search `usy6u3uf` reached score zero with empty/redundant branches; rejected as scheduling devices. |
| `func_80017618` | ASM; architectural stack save/relocation | not compiled | — / 80 | Reads and replaces `$sp`, with scratchpad-stack relocation. Needs the same runtime policy as the restore helper. |
| `func_80057A24` | FUNCTIONAL; typed message-slot stack push and flag call, then selector reload | 4 (170) | 116 / 112 | Table load uses v0 with an extra nop instead of v1 and the return constant in its load delay slot. Search `ut3nj93c` reached score zero with a parked constant and one-use table pointer across a call; rejected. |
| `Stage_choice_increment` | FUNCTIONAL; flat word array, unsigned pair mask and increment | 21 (295) | 132 / 132 | Address-add structure and register allocation. Prior one-line row-pointer form and negated-index device were read; this form uses the declared full word array. |
| `func_8005D6E8` | FUNCTIONAL; typed HUD rows, first match, 32-byte clear | 48 (4530) | 124 / 216 | Original has an unused frame, byte-offset induction and unreduced word stores. The clear keeps the object word at +0x20. |
| `func_8006227C` | FUNCTIONAL; decimal sprites, width and zero flags | 55 (3470) | 248 / 236 | Register allocation, division and packet cursor scheduling. |
| `func_8005BFC0` | FUNCTIONAL; ordered timer glyph stores | 40 (1490) | 296 / 292 | Divide/remainder lowering, register allocation and interleaved loads. |
| `func_8003A264` | FUNCTIONAL; camera reset and strict short heading arc | 76 (5015) | 332 / 336 | Typed position/camera views, branch layout and registers. |
| `func_80067B7C` | FUNCTIONAL; six save-clock glyphs | 52 (1635) | 404 / 404 | Divide/remainder lowering and output-store scheduling. |
| `func_80030D30` | FUNCTIONAL; wrapped low-word launch pitch | 68 (3449) | 412 / 440 | Unsigned products preserve MIPS low words; distance/cap branches and registers differ. The original INT_MIN / -1 divide trap is outside the defined-output test domain. |
| `func_80035C90` | FUNCTIONAL; full actor-pool views and first best forward target | 226 (18654) | 584 / 988 | Structured pool traversal, normalization and strict winner gate; no parked winner local or fake row pointer. |
| `func_80047354` | FUNCTIONAL; effect initialization, spawn and sound | 202 (15138) | 668 / 848 | Mode branches, typed record accesses and callee-visible reload order. |
| `Effect_draw_radial_lines` | FUNCTIONAL; radial arm state, jitter and ordered line packets | 118 (5974) | 860 / 928 | Typed player heading and separate eight-entry angle/counter arrays, structured nested loops and coordinate packing; call-visible reloads and signed counters retained. |
| `func_8002D9A0` | FUNCTIONAL; queued square projection and fog | 121 (7677) | 824 / 740 | Structured projection/depth gates, initialized GTE input storage, fog and packet linking; register allocation and scheduling differ. |
| `func_800272D0` | FUNCTIONAL; eleven textured rings, partial UV stores and OT links | 209 (15068) | 952 / 936 | Wrapped arithmetic and carried direction cursor; nested loop/register organization differs. Rejected UVs still consume packets. |
| `func_8002AEE4` | FUNCTIONAL; indexed Gouraud triangles and quads | 251 (20328) | 600 / 996 | Shared structured face loop, real GTE operations and ordered attribute/packet writes; unaligned vertex loads use memcpy. |
| `func_8001AA8C` | FUNCTIONAL; SEQ command player | 18 (1360) | 436 / 460 | Typed eight-byte slot, shared close/open flow and whole-byte repeat gate; register allocation and branch layout differ. Native API behavior beyond caller evidence is explicitly marked as an assumption in docs/pc-port.md. |

The 19 converted entries retain assembly under `#else`; each has a targeted
assembly-behavior test and a killed hand mutation. Two architectural stack
helpers remain ASM: NEEDS-CHRIS for the native stack-switch/save contract.
Near-match farm searches used the assigned 30-minute budget; the candidates
above were rejected for semantics or scheduling devices. The other final forms
are outside the eight-line threshold. No per-function compiler flags changed.
