# hard.md continued: m7-stageasm24

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm24 (st14 and st1a `INCLUDE_ASM`, smallest first; mml-coder, r1)

Each function got the 45 min box toward a device-free MATCH. Figures: best device-free form, differing lines (`tools/diff.py --nonmatching`), bytes against
the expected symbol size. The ones that did not match are FUNCTIONAL (`#ifdef NON_MATCHING`, `INCLUDE_ASM` in the `#else`) with a passing functest.

| Function (unit) | State | Figure | What differs |
|---|---|---|---|
| `func_8010CDB0` (st14/text) | FUNCTIONAL + functest | 4 lines | `mflo t1; addu v0,a2,t1` in the target against `mflo v0; addu v0,a2,v0` at two sites |
| `func_801254E8` (st1a/text) | FUNCTIONAL + functest | 232 B vs 228 B, 29 lines | the target stores `pk[2]` first and loads `z` after it, keeps `pk` in a2 and the constants in a1/a0 |
| `func_8010D984` + `func_8010D9F8` (st14/text) | ASM (fusion abandoned) | link error | fusing the two into one C function gave a link error (the second symbol is called from outside); not retried |
| `func_8010C39C` (st14), `func_8010E470` (st1a) | skipped | none | identical copy still `INCLUDE_ASM` in another lane's overlay (overlap guard) |
| `func_80102DD8` (st1a/text) | FUNCTIONAL + functest | 180 B (size equal), 3 lines | the target hoists `move a3,zero` above `lw v1,0x28(s0)` and the `sh` lands in the `j` delay slot; only a `do{}while(0)` device reaches score 0 (rejected); farm permuter u8jp9lag best score 65 |
| `func_80117B0C` (st1a/text_80113460) | FUNCTIONAL + functest | 76 B (size equal), 1 line | the target reloads a0 from the saved copy (`move a0,s0`) and reads f08 with `lbu` through it before the `addiu`/`sb` in the second call's delay slot; no device-free form gets that (comma-argument form also 1 line off, score 5; 121,000 permuter iterations recorded earlier) |
| `func_80118270` (st1a/text_80117BCC) | FUNCTIONAL + functest | 108 B (size equal), 9 lines | register swap only: the target keeps rec in s1 and owner in s0, ours the reverse; score 0 needs three scheduling devices (refused). Functest: recording double on func_800322A8 and func_8002F9C4, 490 checks, 9 controls, mutant `f08 += 2` fails |
| `func_80121ED4` (st1a/text_8011C870) | FUNCTIONAL + functest | 292 B vs 300 B, 32 lines | the target keeps `s1 = arg0+0x88` as a held base and reads fAE as `0x26(s1)`, with `lh` where the C gives `lhu/sll/sra` |
| `func_80129714` (st1a/text_80127AE4) | FUNCTIONAL + functest | 208 B vs 252 B, 46 lines | the target parks six packet constants in s1..s6 (frame 0x38, ours 0x28) and builds the x/y/0x200 struct on the stack reading it back as two words with the upper halfword of the second never written (UB, the C stores 0); no device-free form gets either. Functest: real func_8002D464, nine packets, 618 checks, 17 controls, mutant `i * 51` fails |
| `func_80129BD8` (st1a/text_80127AE4) | FUNCTIONAL + functest | 340 B vs 336 B, 21 lines | the target reloads f0B after the `sb f22` and builds f18 with the three shifts in a fixed order; every C order (local `b`, `u8` reads, `s32 X[]` camera externs, term permutations) hoists the f0B load. Functest: real func_80036294, ratan2, rsin, rcos (synthetic sine table), 615 checks, 14 controls, mutant `* 0x3B` fails |
| `func_801022DC` (st1a/text) | FUNCTIONAL + functest | 344 B vs 348 B, 38 lines | register allocation (target: s1 = cursor address, s3 = reloaded cursor value, s2 = s3 + 0x28; mine: s3 = address, s2 = value, s1 = dm), the table base formed before the index add, an early hoisted `lbu` of the code byte, and the order of the rgb/shift computations; flat, 2-D and row-pointer table forms all 38-43 lines off. Functest: real rand (seeded per case), SetDrawMode and addPrim, 620 checks, 19 controls, mutant stride 8 fails |
| `func_80122A24` (st1a/text_8011C870) | FUNCTIONAL + functest | 428 B vs 420 B, 28 lines | frame 0x38 vs the target's 0x48 (no natural source for the extra 0x10 of locals); the `lui/addiu s1` load of D_80133160 is hoisted before the `beqz s5` guard; the tail `or` is reassociated. Unsigned and u8 counters and a `t` temporary were all worse (29, 29 and 53 lines). Functest: the real callees run in the model (sound command, pool allocator and free, ratan2/rsin/rcos on a synthetic sine table), 22 controls, a `0x33` mutant of the C is killed. |
