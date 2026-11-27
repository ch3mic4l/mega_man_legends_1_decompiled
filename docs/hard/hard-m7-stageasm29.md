# m7-stageasm29 r1 figures

Device-free forms; byte counts are built/expected. All FUNCTIONAL forms retain assembly for the PS1 build and have assembly-model functests. A zero permuter score is not by itself evidence of a device-free match.

| Overlay / function | Tier | Differing lines | Bytes | Main difference |
|---|---|---:|---:|---|
| st0b `func_80114DAC` | FUNCTIONAL | 12 | 144/144 | register and instruction scheduling around fade state ; superseded by master (lane3 m7-stageasm18/21) |
| st00 `func_80108C18` | MATCHING | 0 | 304/304 | device-free farm form |
| st0b `func_80113324` | FUNCTIONAL | 44 | 232/236 | drawing setup and register scheduling ; superseded by master (lane3 m7-stageasm18/21) |
| st0b `func_80114A14` | FUNCTIONAL | 11 | 272/272 | effect-update register scheduling ; superseded by master (lane3 m7-stageasm18/21) |
| st0b `func_80117B14` | FUNCTIONAL | 63 | 272/316 | bounds checks and trigger iteration scheduling ; superseded by master (lane3 m7-stageasm18/21) |
| st0b `func_80105DF4` | FUNCTIONAL | 138 | 712/748 | turret loop, branches and register scheduling; older match used invalid indexing |
| st0b `func_80116728` | FUNCTIONAL | 30 | 760/772 | encounter initialization loads and scheduling |
| st00 `func_80108220` | MATCHING (stagerule1 F687; was FUNCTIONAL) | 24 | 684/692 | patrol branches and register scheduling |
| st07 `func_80100ED0` | FUNCTIONAL | 22 | 188/188 | title-byte masks and register scheduling; superseded by master (m7-stageasm20) |
| st07 `func_80101810` | FUNCTIONAL | 6 | 188/188 | title-byte masks and register scheduling; permuter's best uses a scheduling temporary; superseded by master (m7-stageasm20) |
| st16 `func_80100A7C` | FUNCTIONAL | 25 | 164/168 | mask instructions and register scheduling; superseded by master (m7-stageasm20) |
| st16 `func_801006A8` | FUNCTIONAL | 38 | 716/712 | state dispatch and counter scheduling; superseded by master (m7-stageasm20) |
| st18 `func_80100AE8` | FUNCTIONAL | 2 | 140/140 | constant load scheduling; farm zero-score form parks a constant in a local; superseded by master (m7-stageasm20) |
| st18 `func_80101CE8` | FUNCTIONAL | 6 | 172/172 | frame layout; unused extra stack slots would be a device; superseded by master (m7-stageasm20) |
