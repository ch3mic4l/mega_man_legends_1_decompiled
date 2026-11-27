# m7-sweep70 (decomp lane, r1)

Six functions MATCHING (no FUNCTIONAL, no new functest):

| function | size | notes |
|---|---|---|
| `st0e:Stg_interactive_object_state` | 1,080 B | the interactive stage object's state handler: the C of st00 `func_80106B10` (identical asm; also st09 `func_8010A13C`, st13 `func_8010BB8C`, st14 `func_80108290`). My own hand-written C was 114 differing lines; porting the st00 form matched at once. The state table passes a second argument, so `func_8010148C(StgRec *obj, s32 unused)` |
| `st0e:func_80107BB4` | 140 B | a per-frame wrapper (motion copy, handler row `D_801104B0[f03]`, `fD4 = 0`). With the five copies as separate stores the table index load is hoisted above them (15 differing lines, 136 vs 140 B). r1's permuter form (a pointer of its own for the first word, the copies in `do {} while (0)`, the clear through a copy of the record pointer) was not a MATCHING form: the review (r2) showed the two aliases were not needed, and the loop is a scheduling-only single-iteration loop (`docs/compiler.md`, the CD-loader ruling). Natural spellings tried in r2: the call through a local `StgFn *`, the index in a `u32` local, the index through `hdr->pad3`, the loads in locals before the stores, the stores in reverse order (no match, 15-19 lines, 136 B or more); the **four words +0x1C..+0x28 as one `StgQuad` copy** to +0x34 matches (0 lines, 140 B): the four word copies become one block move, and the scheduler then keeps the index load behind it |
| `st10:Stg_area_handler_run` | 160 B | the screen dispatch of st03 `func_8010089C` on the st10 tables; matched on the first draft. Its tables reach 16 handlers whose C types now follow the call (see below) |
| `st1a:func_8012BB54` | 152 B | a 4-byte rodata copy as the argument (`StgBlob4`, alignment 1, gives the lwl/lwr pair); a goto form and a plain early return both match |
| `st08:func_80111748` | 500 B | the palette step of an animation slot, the st17 form on the D_80118298 rows; renamed `Stg_anim_palette_step` (the family's ninth MATCHING copy) |
| `st13:func_80108530` | 756 B | the st14 `func_801044F8` GTE step (identical asm; also st09 `func_80119A5C`, st0e `func_8010CE08`, st1a `func_80125840`, still `INCLUDE_ASM`: next conversions by the same port) |

**tablecheck.** The conversions made handlers reachable through the dispatchers that tablecheck had not seen (the first run of the head showed 201 mismatches on the five units against 151 at the base: 50 new). Fixed in the
`[stage]` commit: st10's 12 `StgRec *`/`void` handlers take `TitleCtl *` (a cast local, `StgRec *arg0 = (StgRec *)h;`, as st03 does) and its four `s32 f(void)` handlers
take `TitleCtl *` and are called through `TitleFnR`; st0e's six empty handlers of `D_801104B0` and `func_801085B4` take `StgRec *`; `func_80107BB4` takes `ObjHdr *`; `func_8010148C` takes
its second argument; st1a `func_8012BB54` keeps `StgFx *` (an inline cast: a local pointer copy costs 12 bytes). Final: the five units 151 mismatches at both the base
and the head, the same identities; table-reached C functions 1,649 -> 1,655.

**Re-sweep (`ssweep.sh N`, 20,000 frames, base tree before the conversions).** No stop (frames 20000 reached): 1 3 4 5 7 10 11 12 13 15 17 21 22 23 24 25 27 28 30. SIGABRT
(not a missing function): 6 (`VectorNormal: the sum of squares is zero`), 18 (`pc_ps1_fn: R4: 0x20001300 is not a function entry`). Stops:

| stage | stop | size |
|---|---|---|
| 14 | `st0e:func_80107BB4` | 140 B (done) |
| 16 | `st10:Stg_area_handler_run` | 160 B (done) |
| 26 | `st1a:func_8012BB54` | 152 B (done) |
| 8 | `st08:func_80111748` | 500 B (done) |
| 19 | `st13:func_80108530` | 756 B (done) |
| 9 | `st09:func_80119074` | 768 B |
| 2 | `st02:func_80101CC0` | 792 B |
| 20 | `st14:func_80104B38` | 932 B |
| 29 | `st1d:func_801113A4` | 936 B (hard, below) |

After the conversions (stages 8 9 14 16 19 20 26 29 2 re-run on the new tree): 8 -> `func_8002DC84` (main, 152 B), 9 -> `st09:func_80119074`, 14 -> `st0e:func_80107C94` (332 B),
16 -> frames 20000 reached, 19 -> `st13:func_80108B70` (932 B), 20 -> `st14:func_80104B38` (932 B), 26 -> `st1a:func_8012C1C0` (104 B), 29 -> `st1d:func_801113A4`, 2 -> `st02:func_80101CC0`.

## st1d:func_801113A4 (936 B) — not converted, MATCHING draft 56 differing lines

The stage's spawn pass (the loop of `include/ovl/stgspawnpass.h`: the map row of `Game_stage`, the scratchpad tile window, the IDX chunk lookup, the
0x10-byte list rows, two class-0x34 objects per matching row). Sister functions with the same loop: st0e `func_8010D448`, st1a `func_80125E80` (both
still `INCLUDE_ASM`; `docs/hard-ptrorder.md` has their earlier attempts).

Best form: 932 B against 936 B, 56 differing lines (the sister drafts reach 55). A single `D_80114FD0[]` array for the map (rather than separate symbols
for the stage byte and the list word) took the preamble from 83 differing lines to 61, the row pointer set before the loop and the tile position copy
that is never read (`StgPos pos = *tile`, the original keeps the store) took it to 56. What is left:

- the constant 0x8015C000 (the IDX base) is hoisted by the original into stack slot 0x58 before the y loop; ours keeps it in the x loop preheader;
- one extra `move s4,v0` after `func_80031734`;
- the load of `a0` for `RotMatrixY` is scheduled differently;
- the `s2`/`s3` moves at the loop head are in the other order.

Permuter: 30-minute run at `-j10` on `func_801113A4` (base score 1400, best 1190, no zero), stopped at 12 minutes when no variant came under 1190.
Not made FUNCTIONAL: the draft is 4 B short (`ninja` refuses: "built payload is 0x1a7f8 bytes, the chunk holds 0x1a800") so it needs an `#ifdef
NON_MATCHING`, and its functest would need the models of `func_80031734`, `func_8002F9C4`, `RotMatrixY`, `func_8003AC24`, the scratchpad window and the
IDX table. It waits for the sister functions' loop form: whoever finds the matching spelling of the loop in one of the three gets the other two.
