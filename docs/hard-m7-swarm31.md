# Hard functions of wave 31 (m7-swarm31), sent back to ASM by the review fixes

Each row: function, unit, best honest figure, the device the swarm's MATCHING form needed.

| Function | Unit | Best honest figure | Device the swarm's form needed |
|---|---|---|---|
| func_80105DF4 | st0b text_80101270 | `shot->f64 = ...` then `shot->f64` as the func_8002FFC4 argument: 30 differing lines, 744 vs 748 B (caching in `heading`: 77 lines, 752 B; f64 store moved before the pos copy: 50 lines, 752 B) | the heading stored through a raw `*(s16 *)((u8 *)shot + 0x64)` view instead of the member `f64`, only to keep the D_8011ABCC..D0 loads from moving above the store |
