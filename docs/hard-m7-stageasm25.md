# m7-stageasm25 (decomp lane, r1): hard log

Overlays st09, then st08; overlay `INCLUDE_ASM` functions, smallest first. Guard skips (identical copy still assembly in another lane's overlay): st09 `func_8010F6C4`, `func_8010A148`,
`func_80109FBC`, `func_80109DF4`, `func_8010B0A0`, `func_80108F00`, `func_8010E248`, `func_8010C7F4` (every st09 function).

### func_80101604 (`src/ovl/st08/text.c`, 404 B) FUNCTIONAL
Counter D_800C4C54 (stops at 900, every 300th step allocates a pool slot), then two mask halfwords and-ed with the player-work flag fields. Best device-free form: 404 B against 404 B, 3 differing
lines (permuter score 65). In the `>= 0xC9` branch the target reloads `lhu 0x12E(pl)` after the `lui at; sh %lo(D_800C0C26)(at)` store, where the plain form hoists it. The farm permuter reached score 0
only with `do { D_800C0C26 &= ~pl->f12E; } while (0);` in that branch: a device, so not used. The counter needs the unsized extern `D_800C4C54[]` (scalar extern: 12 lines off). Functest
`st08_func_80101604` (21,600 checks; two mutants killed: `> 0xC9`, `>= 0x385`).

### func_801082F0 (`src/ovl/st08/text_801077AC.c`, 464 B) FUNCTIONAL
Four-state camera scene. The direct u8 flag clears are 3 lines off; signed-byte views were codegen devices and removed. Existing equivalence test `st08_func_801082F0` covers the scene and mutant controls.

### func_8010A418 (`src/ovl/st08/text_801077AC.c`) FUNCTIONAL
The st05 form used a six-byte probe although func_8004920C reads eight bytes. An initialized fourth halfword makes a defined eight-byte probe, but adds an instruction (312 B against 308 B). The st05 sibling is also FUNCTIONAL with the eight-byte probe and functest `st05_func_80121770` (m7-dcfix1). Functest `st08_func_8010A418` checks both probe directions, arithmetic, and a reversed-height mutant.

### func_80109BF8 (`src/ovl/st08/text_801077AC.c`) MATCHING
Form carried over from st05 `func_80120F50` (local `StgSubCCCell` typedef); 0 lines off. Only the st08 copy was converted (earlier ruling).

### func_80105F1C (`src/ovl/st08/text_80102498.c`, 420 B) not landed
Moves the record by its s16 velocity (f44/f46/f48), copies pos/fix/rot to pos2/fix2/rot2, bounces (sound 0x161/0x162, velocity -0x3C up, f09 + 1) when z >= 0x400 or bit 0x04000000 of the
word at +0x350 is set, else calls func_80105B9C(rec, rec + 0x348), then the f58 rotation and four tail calls. Best device-free form (no locals, inlined `(u8 *)rec + 0x348`, `StgMove` views for the
whole-struct copies): 416 B against 420 B, 9 differing lines (score 385), so ST08.BIN does not pack (set aside, not landed). What differs: the target hoists `addiu a2,s0,0x348` and
`addiu a1,s0,0x14` before the position update (a1 = &pos for func_8001A050, a2 = tail kept for `move a1,a2` in the delay slot of func_80105B9C), has `nop` in the func_8001A050 delay slot, and picks the
f44 sign into v0 before the f09 load. With `StgRec *tail` and/or `StgPos *pos` locals the two registers come out swapped (13 lines off, 416 B), in either declaration order. FUNCTIONAL needs a functest:
all six callees (func_8001A050, func_80105B9C, func_80032538, func_80033A28, func_8003346C, func_8002C8CC) are C that run for real on the PC and mutate the record, and the wraps hooks have none of
them but func_8001A050; not done within the time box.

### func_8010C784 (`src/ovl/st08/text_8010B248.c`, 0x3A0 B) not landed
Stage record update: copies pos/fix to pos2/fix2, then a flag word picks one of the branches (0x02000000 aims a shot at the player with func_80031198 and rsin/rcos, 0x08000000 plays 0x16B/0x16C and bumps the tail record), with
calls to func_8001A050, func_80053A08, func_800318D8. Best device-free form (typed `StgMove *m` for the two whole-struct copies): same size as the expected symbol (ST08.BIN packs), 8 differing lines (score 315). What differs: the target keeps
`move s2,s1` after the first `beqz` and uses `addiu a1,s2,0x14` for the sound position, `move a0,v1` rather than `a2` for the f0D counter. One farm permuter run (30 min, 175k iterations on big-box) reached score 280, but only with a restructured
`new_var = flags & 0x02000000` local, which is a device, so it was not applied. FUNCTIONAL would need a functest with hooks for five callees (none of them has a wrap hook but func_8001A050); not done within the time box.

### st08 functions skipped by the overlap guard (an identical copy is still INCLUDE_ASM in another lane's overlay)
`func_80109FBC`, `func_8010A54C`, `func_80109DF4`, `func_8010A148`, `func_8010F6C4` (copies in st05 and st06); `func_8010B0A0` (8 copies); `func_80108F00` (6 copies).
`func_801018CC` (1720 B, st08 `text.c`): not reached (big function, FUNCTIONAL-first, no time left).
