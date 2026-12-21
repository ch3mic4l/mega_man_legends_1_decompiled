# m7-retry16b: the st13/st14 split-symbol leftovers and FUNCTIONAL retries in st0b/st0e/st13/st14/st17/st1d (r1 + r2)

Base `2d44d62bd`. The user reversed the stay-ASM decision for the three split-symbol leftovers on 2026-11-07 (Part 0). The pool is
the FUNCTIONAL functions of st0b, st0e, st13, st14, st17 and st1d, in files no other lane's branch changes. The forms already
logged in `docs/hard*.md` were not repeated.

## Part 0: the split symbols

| overlay | symbol | result | note |
|---|---|---|---|
| st14 | `func_8010D984` (0x70 B) | **FUNCTIONAL** + functest `st14_func_8010D984` (0b53e2375) | The C covers the whole body (`func_8010D984` plus its tail `func_8010D9F8`, 0xA8 B together): `fx = func_80031618()`; when it is not NULL, kind 5, f2 0x17, f3 0, f0C = arg, f38.x = 0 or -0x400 (bit 1 of arg), f38.y = pos.y - 0x80, f38.z = pos.z; then always `func_8001A050(arg & 1 ? 0x195 : 0x192, &pos)`. The functest runs 10 cases (5 args × the allocator live or full), 50 checks. Four mutants fail it (pos.y - 0x7F: 5 of 50; the sound test on bit 2: 4; f0C = 0: 4; the f38.x test on bit 1: 2). On the PS1 side both symbols stay `INCLUDE_ASM` (see below) |
| st14 | `func_8010D9F8` (0x38 B) | **FUNCTIONAL** on the PC side (a C stop, functest `st14_func_8010D9F8`, r2); `INCLUDE_ASM` on the PS1 side | Its first word is the store of f38.z in the delay slot of `func_8010D984`'s last load. Its only callers are 16 `jal`s in `func_80102F6C` (`text_801011D4.c`, in the table at 0x80115534). That function is a copy of st0e code that calls st0e's own `func_8010D9F8`, the 520 B ring of sparks with the signature `(s32 kind, s32 idx, s32 count, void *pos)`. In st14 the same address is the tail, which runs with the caller's `s0`, then pops a frame that is not its own. There is no honest standalone C for it: the tail reads `s0`, `s1` and the frame of `func_8010D984` (a register read, refused by the brief). On PC the `jal`s stay `pc_missing_func` stops |
| st13 | `func_8010D9F8` (60 B) | **FUNCTIONAL** on the PC side (a C stop, functest `st13_func_8010D9F8`, r2); `INCLUDE_ASM` on the PS1 side | The same case. `func_8010D928` (FUNCTIONAL since m7-stageasm18) already covers the whole body in C. The only callers are 16 calls in `func_80106A9C` (`objects_and_actors.c`, in the table `D_80117770`), again a copy of the st0e spark-ring caller (`func_8010D9F8(0, k, 1, &p)`). The brief's premise ("the st0e copy has FUNCTIONAL C: port that form") does not hold: st0e `func_8010D9F8` is a different function at the same address, not a copy of this tail |

The PS1 build still needs the asm of both tails: the combined body matched only as one symbol (`97b00859`, m7-swfix2 in
`docs/hard.md`), and that form drops the second entry that `func_80102F6C` / `func_80106A9C` jump to. The stay-asm rows in
`docs/claims.md` are kept for the PS1 side only; on the PC side both are now a C stop (r2).

r1 asked whether the PC build should map the 32 stale calls to a stop, a no-op or the st0e spark ring. Ruling (orchestrator 2026-11-08,
under the user's "go with your recommendations"): a stop, since 1.0 is the unchanged game. r2: each symbol has a FUNCTIONAL
`#ifdef NON_MATCHING` body `PC_HOOK(stale_tail, "<unit>:func_8010D9F8")`. `pc_hook_stale_tail` (`src/pc/runtime/missing.c`) calls
the new `pc_missing_stop`, which prints the same report as a missing function (`pc_missing_func: st14:func_8010D9F8 (0x8010D9F8, tail
entered from a stale st0e copy)`, the thread and the return addresses) and aborts in every mode. With a fatal hook installed (a test) the
hook gets the line instead. The functests `st13_func_8010D9F8` / `st14_func_8010D9F8` (21 checks each) call the symbol with kinds 0, 5,
10 and 15 and check that the stop fires with that message. The mutant that returns without stopping fails (20 of 21).

## Pool

| overlay | function | before (lines / bytes) | result | form tried / why it misses |
|---|---|---|---|---|
| st17 | `func_80107478`/`80107498`, `func_801084C4`/`801084E4`, `func_801098B4`/`801098D4` (script cursor setters) | FUNCTIONAL, carry temp | **MATCHING** (cac35698b) | typed cursor record (three field uses, 10-26) + independent store order (11-01) |
| st17 | `func_80102974`, `func_801068EC`, `func_801069BC`, `func_80106AA0` (spark/glow packets) | FUNCTIONAL, carry temps for fE/f8 | **MATCHING** (191db94d3) | fields stored directly in the order of the MATCHING st0a/st0d/st0b copies (11-01) |
| st1d, st0e, st14, st09, st1a | 280 B spawn-record family (`80113CF8`, `80101F4C`, `80108D50`, `8010ABFC`, `8010D694`) | FUNCTIONAL, carry temp for f56 | **MATCHING** (19c454bff) | f64 store first (11-01); spawned record typed as `StgRec` beside its `StgMove` view (two sub-object pointers, 11-03) |
| st0b | `func_801186E8` | FUNCTIONAL, carry temp of `*Game_stage` | **MATCHING** (78894f4a8) | `Stage_request_stage` store first (11-01) |
| st0e | `func_80105228` | FUNCTIONAL, carry temp of descriptor[0xA] | **MATCHING** (90f02019e) | `motion->kind` stored from the descriptor before `state = 1` (11-01) |
| st1d, st09, st14, st1a | 716 B handler family (`80106BA0`, `80104A70`, `80107440`, `80108958`) | FUNCTIONAL, carry temp across the f32A store | **MATCHING** (dd751a8d7 + d0c1df8fb) | table byte stored to f32C before f32A = 7 (11-01); +0x328 group typed `StgGrp328` (10-26). st00 `func_8010388C` (same family) left: its file is in another lane's diff |
| st0b | `func_8011602C` | FUNCTIONAL C matches with its device | unchanged (**refused**, r2) | the two-word copy goes through `(u32 *)&p` plus a residue read; a typed two-field copy reorders the loads. Ruling (orchestrator 2026-11-08): the copy through `(u32 *)&p` is a cast word access (11-03, whole-record copy via a pointer to a local, refused), so it stays FUNCTIONAL |
| st0b | `func_8011285C` | 35 lines (jump table case 5) | unchanged | case 5 loads the c+6 halfword before byte stores that may alias it; only the refused carry temp (11-02) gives that order. Store-first and direct reads move the load after the stores |
| st17 | `func_8010D6EC` | FUNCTIONAL C matches with a carry temp | **MATCHING** (r2) | r1: the store-first form matches the function itself, but compiling it changes gcc's code for the next function, the MATCHING `func_8010D908` (10 lines). r2: with `func_8010D908` back to FUNCTIONAL (below), the store-first form (`f1C = pos.y; f18 = 0; flags = f14`, no temp; independent store order, 11-01) passes `make check` |
| st17 | `func_8010D908` | MATCHING since 45995c0f7 (before this task), `u16 base` carry temp | **FUNCTIONAL** (r2, demoted, C kept) | the carry temp across a store is refused (11-02; orchestrator ruling 2026-11-08, devicelint sweep rule: no new functest). Every order of the four temp-free statements (`f13E += 1`, `f1C = pos.y`, `f18 = 0`, `flags = f14`; all 24 measured in r2) misses: 9 lines at best, 16-17 lines with a 4 B larger body when `f18 = 0` comes before `f1C` |
| st1d | `func_80111C1C` | 19 lines | unchanged | not tried in depth (time box spent on the families) |
| st17 | `func_80117AA4` (+ st19 twin `func_80111C08`) | 3 lines (carry temp form) | unchanged (**refused**, r2) | temp-free `D_80122B70 = *(u32 *)((u8 *)D_801219B0 + table_index * 4);` stored before the 6D/6C/6B stores MATCHES; every `D_801219B0[table_index]` array form misses by 23 lines (cc1 hoists both loads). Ruling (orchestrator 2026-11-08): the byte-offset cast read is refused (11-03: a cast word read must be typed); both stay FUNCTIONAL |

Skipped: st17 `func_80102A44` (its functest is in a skip list); st00 `func_801075D0`, st13 `func_8010C64C`, st00 `func_8010388C` (files in
other lanes' diffs).
