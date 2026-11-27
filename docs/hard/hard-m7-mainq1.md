# m7-mainq1 r1: the user's rulings of 2026-11-27 on m7-mainpromo6 Q2-Q4 (decomp lane)

BASE `5a4e976b4c` (the Step 0 master merge was already up to date). User 2026-11-27 ~09:15: "Go with your recommendations on 4-6"
(the mainpromo6 report's Q2-Q4; the earlier rows are in `docs/hard/hard-m7-mainpromo6.md`). Figures are `tools/diff.py` lines.

| function | file | size | figure before -> after | ruling | disposition | note |
|---|---|---|---|---|---|---|
| `Hud_draw_sprite_coloured` | `src/main/game_800485E4.c` | 292 | 43 lines (carry-temp body) -> MATCH | Q4: no carry temp, fix the fixture | FAKEMATCH(ps1-split, edited body) | Hud_draw_sprite's plain statement order (m7-frc3), no temp; the two word stores (colour word, u/v/clut) and the tag go through the registered split macros as in its sibling, since a hand cast word store is refused in plain C (M27, D16). The functest's mode 2 put `D_80098934` (the display-buffer pointer) inside the primitive, which never happens on hardware; it now places the primitive right before or right after it. Old fixture vs the new body FAIL 973 of 8,000; new fixture vs the old carry-temp body PASS 8,000; mutant `v3 = v + tw` FAIL 3,990 of 8,000 |
| `Model_draw_jointed_pools_unflagged` | `src/main/game_8002D004.c` | 144 | 12 lines (1 line in the measured end-pointer form, not committed) | Q2: stays FUNCTIONAL, no assembler setting or file split | kept FUNCTIONAL (ruling) | the last line is the counter `li` assembled as `ori` (`ori $s1, $zero, 4` / `0x10`) where GAS gives `addiu`; its sibling `Model_draw_jointed_pools` (`game_800203A8.c`) loads `0x800D9BE4` by `lui/ori` then `addu`, a form no maspsx emits: the pair likely comes from an object built by an older aspsx. Recorded in the source comment; no setting tried |
