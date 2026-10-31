# m7-famport2 r2

The opening merge left six plain assembly functions in the owned overlays. Exact C twins are carried into this lane with their original assembly retained under `#else`. Overlay compiler flags remain `-G0`.

| Function | Form | Differing lines | Built / expected bytes | Difference |
| --- | --- | ---: | ---: | --- |
| st0c `func_80109974` | FUNCTIONAL | 81 | 504 / 424 | Correctly typed local vectors replace overlapping record views; code allocation and copy setup differ. The movement helper now accepts its actual `StgRec` record. |
| st0c `func_80101E90` | FUNCTIONAL | 90 | 684 / 644 | Typed actor access and byte-safe transform copies change register allocation; original state/collision/effect ordering is retained. |
| st10 `func_80101510` | FUNCTIONAL | 90 | 684 / 644 | Same actor family, with this overlay's state table and damage helper. |
| st11 `func_801007CC` | FUNCTIONAL | 90 | 684 / 644 | Same actor family, with this overlay's state table and damage helper. |
| st11 `func_801090A8` | FUNCTIONAL | 124 | 740 / 920 | Typed scroll rows, double-buffer selection and GPU packet macros replace the assembly's scalar address/packet operations. |

The walker test checks 1,200 cases against a byte-image assembly model and call snapshots, including explicit below/equal/above cases at the `0x800` wrap threshold and `0x14` turn step. The st0c fixture checks both complete vectors passed to the bearing routine. Other overlays keep their existing fixture behavior.
