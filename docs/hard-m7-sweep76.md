# m7-sweep76 (decomp lane, r1): hard log

Range base `b7842c9d` (m7-sweep75's merge), then master merged in (`e1e7ce89`, through "Merge swfix at 755e56cd"). The forged-card sweep at **60,000 frames** (`tools/pc/ssweep.sh N 60000`, at most 5 jobs, nice).

## The sweep at the tip

| stage | result | stop function (size, tier) | whose |
|---|---|---|---|
| 1-13, 15-19, 21-25, 27-30 | **60,000 frames reached** | | |
| 14 | `pc_missing_func` | `st0e:func_8010C968` (700 B, ASM, family copy) | mml-coder3's family |
| 20 | `pc_missing_func` | `st14:func_801011D4` (248 B, ASM) | the swarm's |
| 26 | `pc_missing_func` | `st1a:func_80125840` (756 B, ASM, family) | mml-coder3 |

27 of 30 stages reach 60,000 frames (sweep75: 26). Stage 18 is new: its forged card (`docs/hard-m7-sweep72.md`) indexed a one-word table through New Game's entry index 1; `pc_game --save-entry 0` makes the card with the entry a card made in the game has, and `ssweep.sh` passes it for stage 18.

## Stage 18, stop by stop (each followed by `make pc` and the stage again)

| function | bytes | tier |
|---|---|---|
| `st12:func_80105690` | 356 | MATCHING (an `ObjCall` outer handler: the motion copies, a table call by f08, the shadow flag, the `StgSubTail` clears) |
| `st12:func_801057F4` | 384 | MATCHING (the st1b `func_80107820` body with st12's tables) |
| `st12:func_80104470` | 168 | MATCHING (the player-in-a-box test, the body of st03 `func_8010A4EC`) |
| `st12:func_80104518` | 204 | MATCHING (a stage object's tick, retyped to `ObjHdr *` for its table) |
| `st12:func_80105218` | 240 | MATCHING (the same shape with the f0B countdown; a local `StgRec *` copy of the `ObjHdr *` costs a saved register: 252 against 240 B, so the casts stay at each use) |
| `st12:func_80102E44` | 552 | MATCHING: the body of st03 `func_80108EC0` (the idle-choice step, a family of 18 copies; st03 and st05 were already C) with st12's tables. My own first drafts were 48 to 26 differing lines (the `t` / `veto` register swap, the case-2 box test); two farm permuter runs (20 min, 12 and 14 cores) reached score 615 and 450, never 0. Reusing the family's matched body gave MATCH at once |
| `main:func_80052970` | 404 | MATCHING (the contact move of one target record against an object; the frame holds 0x20 bytes below and 0x10 above the four vectors that nothing uses, so two unused arrays stand in `pad0` / `pad1` with a `codegen:` comment; the stack copies are `Words4` records, the tail through one `s32 *` at +0x1C) |

Stage 18 now reaches 60,000 frames. Also retyped by `tools/tablecheck.py` (st12: 12 -> 10 mismatches): `func_80105308`, `func_80105460`, `func_80105540`, `func_80105974` (formlint's plain matches applied to the first two).

## FUNCTIONAL -> MATCHING attempts (overlays, smallest first)

| function | bytes | figure |
|---|---|---|
| `st13:func_80107D40` | 96 | only through a test of a never-set local (`docs/hard-m7-farmhits1.md`, rejected: UB); stays FUNCTIONAL |
| `st1a:func_8012C1C0` | 104 | four more hand forms this session (locals for the two cells, a `u16` difference, the signed corners first, a result variable): 15, 19, 17 (88 B), 23 differing lines; the 15-line form (permuter 395) of `docs/hard-m7-sweep71.md` stays the best. Left FUNCTIONAL |
| `st03:func_8010D3E4` | 28 | the original function shares its `jr` delay-slot `nop` with `func_8010D400` (`docs/hard-ptrorder.md`); cannot match as a function of its own |
| `st1d:func_80111AF0` | 184 | one differing line (`addu at,v0,at` against `addu at,at,v0`, the tile node address `D_8015C008 + 12 * cell`); the forms of `docs/hard-m7-sweep74.md` stand |

## Tests

`tests/test_pc_card_host.py` (the `--save-entry` option: the error cases, the accepted forms, the wrapper, and the card's entry byte with `savesum_check` valid; a mutant that makes the option do nothing is caught).
