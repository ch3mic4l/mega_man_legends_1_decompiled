# m7-famport1 figures

Figures are device-free FUNCTIONAL forms, differing lines and built / expected bytes.

| Function | Form | Lines | Bytes |
|---|---|---:|---:|
| st0c `func_801086E8` | target-minus-current, signed absolute distance | 8 | 84 / 88; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| st10 `func_8010840C` | same | 8 | 84 / 88; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| st11 `func_80107024` | same | 8 | 84 / 88; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| st0c `func_801083C4` | unsigned shifts, typed effect bridge, byte clear | 30 | 244 / 260 |
| st10 `func_801080E8` | same | 30 | 244 / 260 |
| st11 `func_80106D00` | unsigned shifts, direct typed effect call, byte clear | 29 | 244 / 260 |
| st10 `func_8010A584` | PS1-addressed texture bytes and four-packet loop | 22 | 224 / 224 |
| st17 `func_801105F8` | same | 22 | 224 / 224 |
| st0d `func_8010B29C` | defined packet halfword, byte-safe record words, PS1-addressed table | 145 | 408 / 620 |
| st0d `func_8010B6E8` | defined packet halfword and byte-safe record words | 118 | 484 / 660 |
| st0c `func_80108690` | target-minus-current, signed absolute distance | 8 | 84 / 88; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| st10 `func_801083B4` | same | 8 | 84 / 88; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| st11 `func_80106FCC` | same | 8 | 84 / 88; MATCHING in m7-famport3 (see hard-m7-famport3.md) |

The farm permuter `vv2fryxd` produced score zero only with an empty `do { ... } while (0)` scheduling device; that form was rejected. The assembly-derived test `famport1_angles_toward` covers all three copies.

The effect tests compare each copy with an assembly-derived memory model. Changing st11 state 2 to 3 caused 213 of 1496 checks to fail; the original was restored. The bridge calls the real two-argument effect function without changing guarded legacy declarations in st0c/st10.

The packet tests compare each copy against a separate assembly model, including untouched packet words. Changing the st10 horizontal offset from 0x1F to 0x1E failed 600 of 614 checks; the original was restored.

The 620-byte effect model compares defined packet data; the assembly leaves the high half of packet word 4 unwritten. Changing its 0x11 threshold to 0x10 failed 6 of 716 checks, then the original was restored.

The 660-byte effect model uses the same defined-halfword rule. Changing its vertical increment from 4 to 5 failed 695 of 715 checks, then the original was restored.

For the first angle family, farm permuter vuzoto84 produced score zero with a scheduling-only `do { ... } while (0)` wrapper; that device was rejected. The model test covers all three copies; changing the st0c threshold from 0x21 to 0x22 failed 147 of 24009 checks, then the original was restored.
