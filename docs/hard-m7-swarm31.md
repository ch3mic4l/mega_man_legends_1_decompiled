# Hard functions of wave 31 (m7-swarm31), sent back to ASM by the review fixes

Each row: function, unit, best honest figure, the device the swarm's MATCHING form needed.

| Function | Unit | Best honest figure | Device the swarm's form needed |
|---|---|---|---|
| func_80105DF4 | st0b text_80101270 | `shot->f64 = ...` then `shot->f64` as the func_8002FFC4 argument: 30 differing lines, 744 vs 748 B (caching in `heading`: 77 lines, 752 B; f64 store moved before the pos copy: 50 lines, 752 B) | the heading stored through a raw `*(s16 *)((u8 *)shot + 0x64)` view instead of the member `f64`, only to keep the D_8011ABCC..D0 loads from moving above the store |
| func_80105F1C | st08 text_80102498 | tail address at its use (`(u8 *)arg0 + 0x348` in the call, or `&arg0->sub`): 3 differing lines, 416 vs 420 B (a `tail` local assigned after the position updates: 7 lines) | `tail` formed before the position updates only to put its addiu among them (early address) |
| func_80101604 | st08 text | `pl->f12E` in both statements: 3 differing lines (the second read moves above the store to D_800C0C26); `((PL_WORK *)D_800B51B0)->f12E`: 12 lines, 400 vs 404 B | f12E read as a raw `*(u16 *)((u8 *)pl + 0x12E)` to stop the scheduler moving the read |
| func_8010C784 | st08 text_8010B248 | rand speed store right after `rand()`, then the aim pointers: 18 differing lines, 912 vs 928 B (from/target hoisted above the flag chain: 41 lines, 924 B) | the aim addresses set up between `rand()` and the store of its speed, only to keep the instruction order |
| func_80117F30 | st0b text_80116A88 | cursor read, translated and advanced together, direct `addPrim(&PS1_P(StgDB88, D_80098934[0])->ot, mv)`: 127 differing lines, 1284 vs 1228 B (the swarm's form with the split read: 0 lines) | the packet word read into a `pkt` local before `rc.w` and copied into `mv` after it, and the `disp` pointer local in the link helper only to avoid a saved register |
