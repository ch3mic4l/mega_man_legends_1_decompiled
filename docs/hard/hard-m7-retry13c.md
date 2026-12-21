# m7-retry13c: FUNCTIONAL retries, st06 free files (r1)

Base `3d1c475ee`. Pool: st06 `cutscene_stage_step.c` (`func_80105D20`), `license_scene.c` (`func_801067CC`), `contribution_talkers.c`
(`func_8010DD70`, `func_8010E234`), `path_movers_and_talkers.c` (`func_80112C9C`, `func_80112F34`), `leashed_scene_actors.c` (`func_80114988`,
`func_80115F34`). Only the 2026-11-01..04 rulings were tried; logged forms were not repeated. No st06 file was busy on decomp,
farmhits, lane3, lane4 or lane6.

## Results

| function | result | note |
|---|---|---|
| `func_801067CC` | **MATCHING** (9e43666c4, [sym] 139690e88) | goto loop (ruling 2026-11-01, goto retry loops allowed): that spelling gives the matching loop, while the C omits the asm's final record-pointer step (the increment at 0x8010683C sits in the loop branch's delay slot and is never read after the loop); for/while/do forms are 3 to 8 lines off. Functest `st06_func_801067CC` kept |
| `func_8010DD70`, `func_8010E234`, `func_80112C9C`, `func_80112F34` | FUNCTIONAL, unchanged | the asm writes a word at +0x15C (`0x200`) and later a halfword `0x4210` at +0x15E over its upper half. The plain form (independent `f15C` / `f15E` field stores) stays 1 line off (sh for sw); the cast word store is refused (2026-11-04). A union over +0x15C (u32 word / u16 pair) would build the same code as the cast, but it is still the overlapping-store device: not committed, asked in the report |
| `func_80114988` | FUNCTIONAL, unchanged | twice blocked: 0x10 unused frame bytes (sp+0x18..0x27) with no st06 sibling (the only other st06 0x48 frame with ApplyMatrix / VectorNormalS, `func_8011B998`, has other slots), and the word store `0x42100200` over `f15C` / `f15E` (cast word store, refused 2026-11-04) |
| `func_80105D20` | FUNCTIONAL, unchanged | 0x10 unused frame bytes at sp+0x10..0x1F; no other st06 function has its 0x40 frame with saved registers from sp+0x20, so the 11-01 / 11-03 single same-overlay sibling rule refuses the pad |
| `func_80115F34` | FUNCTIONAL, unchanged | the +0x4E0 sub-record address is formed in the dispatcher call's delay slot and held in s1 across the call and the optional `func_80032488` call, with one use (the final argument). Single use, so the 10-26 typed sub-record ruling (2+ field uses) and the 11-02 read+pass ruling do not apply; it stays D7. Device-free form 108 / 116 B (families18) |

## Families

- The f15C group's copies (st06 `func_8010C0F4`, st05 `func_80116A2C`) carry the same overlapping store; nothing to port.
- `func_80115F34`'s copies (st17 `func_8010787C`, st0b x3, st17 `func_80109CA4`) need the same single-use pointer.
- `func_801067CC` has no copy in another free file (tools/families.py).
