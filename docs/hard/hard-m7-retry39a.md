# m7-retry39a r1 — FUNCTIONAL codegen retries

Base `6f97fa8beaac20184bb1632fe0daebada9116831` on swfix. All 13 functions (9,200 target bytes) were FUNCTIONAL at BASE. Four were measured (2,284 bytes), and nine qualified for the brief's open-branch exclusion (6,916 bytes). MATCHING and FAKEMATCH each gained zero functions and zero bytes.

## Measured forms

The local columns give changed lines, address-resolved scratch score, and built/target bytes. The four farm jobs ran serially in increasing target-size order with automatic placement, eight cores and a 300 s cap. Farm scores use the isolated permuter scorer. All four collectors and watcher `j1467` exited 0. The st05 worker exited 0 after finding score 0. The other three workers reached their cap and exited 124.

| Function | Stock lines, score, bytes | Local trials | Farm job and score | Disposition |
|---|---|---|---|---|
| `st05:func_80116A2C` | 25, 1351, 356/324 | Destination pointer 25, 1351, 356/324. Four separate snapshot field loads/stores 34, 1551, 360/324. | `mzvdp02m`, stock snapshot 960 → 0 in 192 iterations | FUNCTIONAL. The zero-score draft assigns the aggregate directly. Source and destination partly overlap at the fixture's `rec = FIX - 0x20` placement, making the assignment undefined. See [retry25f](hard-m7-retry25f.md). |
| `st11:func_80106E04` | 25, 240, 452/456 | Split the call-result assignment and mask 40, 1655, 476/456. Inline the watched-word address to remove the one-use pointer 43, 736, 444/456. | `mzvwmkqd`, direct-store seed 665 → 335 | FUNCTIONAL. The best farm draft adds a copy of the current angle and still misses. The stock one-use D7 address also misses. See [retry28b](hard-m7-retry28b.md). |
| `st04:func_80107264` | 71, 2559, 740/744 | Hold the countdown byte's address across the turn call or fold the yaw mask into its store. Both tie stock at 71, 2559, 740/744. | `n02t9d8u`, stock 2850 → 1060 | FUNCTIONAL. The best farm draft wraps the flags update in a `do { ... } while (0)` device and still misses. The F1 ruling allows the device for byte-identical FAKEMATCH. See [retry16d](hard-m7-retry16d.md). |
| `st06:func_8011EEBC` | 6, 320, 756/760 | Park the height mask 6, 320, 756/760. Express the x offset as a signed delta 40, 1360, 752/760. Store the shifted z value in an `s16` before masking 6, 320, 756/760. Shift the unsigned random halfword 12, 755, 756/760. | `n09tj3uv`, stock 300 → 10 | FUNCTIONAL. The closest draft parks `0xF` for the z offset, reproducing the refused MATCHING form from [stagesingle1](hard-m7-stagesingle1.md). The address-resolved scratch comparison scores 30 with two register differences in the sign-extension shift pair. |

## Open-branch exclusions

The BASE screen compared the source paths in `git diff --name-only master...<branch>` for farmhits, lane3, decomp, lane4 and lane6. The brief allows the following exclusions.

| Function | Target bytes | Source | Branches from the screen |
|---|---:|---|---|
| `main:func_800545C8` | 204 | `src/main/collide_moji_hud.c` | lane3, decomp |
| `st0e:func_801081AC` | 300 | `src/ovl/st0e/ruins_actors.c` | lane6 |
| `st08:func_80105F1C` | 420 | `src/ovl/st08/near_actors.c` | lane3 |
| `st13:Stg_row_spawn_walk` | 700 | `src/ovl/st13/objects_and_actors.c` | lane6 |
| `st03:func_80100BF8` | 724 | `src/ovl/st03/area_spawns_and_forest_scenes.c` | lane3 |
| `main:func_80027F78` | 932 | `src/main/world_draw.c` | lane3, decomp |
| `st0d:func_80108040` | 1064 | `src/ovl/st0d/near_actors_and_awards.c` | lane6 |
| `st0b:func_80117F30` | 1228 | `src/ovl/st0b/lake_encounter.c` | decomp |
| `main:func_8002626C` | 1344 | `src/main/world_draw.c` | lane3, decomp |
