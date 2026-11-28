# m7-stageasm32: stage overlay forms

### st13 `func_80110E1C` (472 B) FUNCTIONAL
Device-free family form: 440 B vs 472 B, 46 differing lines (score 1053). The target carries a zero register through the switch and adds it to the halfword, while the C expresses the actual mask directly; register allocation, scheduling, and jump-table offsets differ. The shared `st12_func_80105DA0` assembly-model fixture covers the st13 entry; changing its mask from 0xFFF to 0xFF caused 304 checks to fail.

### st13 `func_8010D9F8` (60 B) remains ASM
This is a shared tail of `func_8010D928`, entered by 16 calls from `func_80106A9C`; its first instruction is also the preceding call's delay slot. See `docs/hard/hard-m7-stageasm18.md`: the combined FUNCTIONAL form is 264 vs 208 B, 23 differing lines, score 1640. A standalone C definition cannot express this entry and the preceding fallthrough.
