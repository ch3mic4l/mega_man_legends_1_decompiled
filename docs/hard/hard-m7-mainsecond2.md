# m7-mainsecond2: second device-free tries on ten main FUNCTIONALs (2026-10-28)

Brief: retry a device-free MATCHING form for ten `src/main` FUNCTIONALs with a hard row, smallest first, 30 min each, using the
form rulings since 2026-10-23; a near miss (<= 8 differing lines) gets one farm permuter run.
Result of r1: 1 MATCHING (`func_800640F0`, now `Fx_strip_draw`), 9 stay FUNCTIONAL (the eight below plus `func_800441CC`).
No other function reached <= 8 differing lines, so no permuter run was made.

| Function | Unit | Size | Best device-free figure | Why it stays |
|---|---|---|---|---|
| `func_80067D10` | game_80064060 | 264 B | frame 0x30 with `u8 pad[8]`, 0x28 with `pad[1]` | only an unused local reproduces the frame; no named sibling can share the slot (ruling: unused pad is not MATCHING) |
| `func_8002C794` | game_8002C794 | - | 21 differing lines, score 408 (byte-offset `off` for ACE00/02/04 plus a scalar count) | the scalar count changes the aliasing the functest relies on; left: s-register permutation (target `off`=s0, arg0=s1, n=s2) and where `n * 12` is recomputed. Old row `docs/hard.md:636` |
| `func_80067E6C` | game_80064060 | 396 B | 84 differing lines, 392 vs 396 B, score 3100 (baseline 88, score 3560) | explicit running pointers with a byte-offset biv tagged `/* PS1-layout */`; the index form is worse (86 lines, 3490). Old row `docs/hard.md:587` |
| `func_80027BE0` | game_800203A8 | 436 B | 65 differing lines, 412 vs 436 B, score 4210 (baseline 80, score 5060) | mask-then-shift macro, `gte_swc2(n,p,off)` and running pointers bumped by 0x44; the loop constants t4..t9 are not hoisted and are rebuilt in the conditional block, `| PS1_KSEG0_BASE` gives `lui 0x8000`/`or`, prologue scheduling and bump register differ. Old row `docs/hard.md:651` |
| `func_80027D94` | game_800203A8 | 484 B | 67 differing lines, 468 vs 484 B, score 3950 (baseline 75, score 4840) | same cause as `func_80027BE0`. Old row `docs/hard.md:654` |
| `Actor_bone_pose_build` | actor_anim | - | single vector without pad: frame 0x70, 22 lines (score 164); two used vectors: 4 lines (score 29) | the target uses ONE `SVECTOR` at sp+0x38 for both phases (`moved` 0x10, `scale` 0x20, hole 0x30..0x37, vector 0x38, `rot_matrix` 0x40, frame 0x78). Only an unused 8-byte pad reproduces the hole. Old row `docs/hard/hard-m7-devsweep2.md:79` |
| `func_80061E0C` | game_8005ECE0 | 540 B | 64 differing lines, 548 B, score 1308 (baseline 97, score 4741) with the whole-word tag forms | the entry pointer sits in s1 where the target has a3 + `move s0,a3`; frame 0x20 vs 0x18; `Game_play_frames` is hoisted into s0, the target reloads it. Old rows `docs/hard-ptrorder.md` ~262-269, 291 |
| `func_80061A2C` | game_8005ECE0 | 548 B | 108 differing lines, 524 B, score 7008 (baseline 111, 528 B, score 7778) with `u32 *prim` + `catPrimLen` | gcc folds the packet addresses into offsets of one base; the target keeps a pointer register (`move t8,t3`, `addiu t3,t8,0x28`) and a start copy in s2 (frame 0x10 vs 8). Same cause for `func_80061C50`. Old row `docs/hard-ptrorder.md:439` |
| `func_800441CC` | game_80043F34 | 592 B | 62 differing lines, 560 vs 592 B, score 3185 (older best 23 lines, score 405, four explicit call sites) | the target reaches `D_800B5338` with the assembler's direct-symbol form (`lui`/`lw %lo`, `lui at`/`sw %lo`) in the first access, `la a1` + `0(a1)` in the second; no extern form reproduces it (see notes) |

## func_800640F0 (MATCHING, for the record)

`Fx_strip_draw` (commits `70a000027`, `f201b9188`, `44bba915a`). The first attempt left 22 lines; the three things that closed it are
listed in the notes below.

## Notes for a later try

- **Whole-word tag stores (libgpu macros):** gcc cse deletes an earlier `PSX_TAG_WORD(prim) = n << PSX_TAG_LEN_SHIFT;` if no load
  intervenes before the next store to the same word. Reading a record byte (`draw_param = rec->param;`) between the two stores keeps the
  target's extra first store (22 -> 6 lines in `func_800640F0`). Try the same read in `func_80061E0C` / `func_80061A2C`.
- **Halfword mode read:** `(s16)ent->modehw >> 8` for the mode and `(s16)ent->modehw >= 0` for the end test, with
  `FxStripEntry { u16 modehw; s8 pad2[2]; u32 pos, tex, size; }`, reproduces the target's `lh`.
- **Gauge scale:** write it as one expression, `g = ((g - 0x41) >> 4) * 5;`. Splitting it into `g = ...; g *= 5;` leaves 3 register lines.
- **`func_800441CC` `D_800B5338`:** all of these give `la a0` + `lw 0(a0)` / `sw 0(a0)` in the first access (62 lines, score 3185):
  `u32 D_800B5338[]`, `u32 D_800B5338[9]`, a 36-byte struct with a `.w` member, a distinct alias symbol for the first access only,
  and `x = x | c` instead of `x |= c`. A plain `extern u32 D_800B5338;` goes gp-relative at -G32 (`lw %gp_rel(..)(gp)`): 68 lines, 548 B,
  score 3225. Open hypotheses: the original reached it as a field of the big `Player_work` struct (0x800B5338 = 0x800B51B0 + 0x188; 0x800B51C4/C6/C8 and 0x800B5224 may be its neighbours), or a -G0 cut (needs gate D1 approval; -G0 alone gave 60+ lines, untested with the struct form).
- **`func_800441CC` target order:** case 0 -> `f03 & 0x40` (a3=0xa000) -> `f03 != 6` (a3=0xc000, `li` in the delay slot) -> `f0F == 0` with its own call copy (`lui v0,0x3100` in a delay slot) jumping into the shared `sw 0x18(sp)` tail; the case-1 stub (a3=0x4000) falls into the shared tail at `lhu 0x3e`. Our output branches `beqz v1` first and `bnez` on `f03 & 0x40`, and assigns a2/a1/a0 for the distance maths where the target has a1/a0/t0.
- **`Actor_bone_pose_build`:** two used `SVECTOR`s in the order `bone_pos`, `rec_pos` give 4 lines; the reverse order 5. A form that uses the first vector for both phases but still leaves the 0x30..0x37 hole is the open question.
