# m7-stageasm25 (decomp lane, r1): hard log

Overlays st09, then st08; overlay `INCLUDE_ASM` functions, smallest first. Guard skips (identical copy still assembly in another lane's overlay): st09 `func_8010F6C4`, `func_8010A148`,
`func_80109FBC`, `func_80109DF4`, `func_8010B0A0`, `func_80108F00`, `func_8010E248`, `func_8010C7F4` (every st09 function).

### func_80101604 (`src/ovl/st08/text.c`, 404 B) FUNCTIONAL
Counter D_800C4C54 (stops at 900, every 300th step allocates a pool slot), then two mask halfwords and-ed with the player-work flag fields. Best device-free form: 404 B against 404 B, 3 differing
lines (permuter score 65). In the `>= 0xC9` branch the target reloads `lhu 0x12E(pl)` after the `lui at; sh %lo(D_800C0C26)(at)` store, where the plain form hoists it. The farm permuter reached score 0
only with `do { D_800C0C26 &= ~pl->f12E; } while (0);` in that branch: a device, so not used. The counter needs the unsized extern `D_800C4C54[]` (scalar extern: 12 lines off). Functest
`st08_func_80101604` (21,600 checks; two mutants killed: `> 0xC9`, `>= 0x385`).

### func_801082F0 (`src/ovl/st08/text_801077AC.c`, 464 B) MATCHING
Four-state camera scene. Plain form with u8 flag clears was 3 lines off (the mask folds into `andi 0xfd`; the target keeps -3 in a register). Signed byte views `*(s8 *)&x->f00 &= ~2` give 464 B against 464 B,
0 lines off (the form of st1a `text.c` and st00 `text_80106B10.c`; NEEDED comment at the site). `s32` view: 5 lines off.
