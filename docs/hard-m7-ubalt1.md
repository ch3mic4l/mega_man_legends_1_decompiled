# m7-ubalt1 named-store retries

All 26 census entries remain FUNCTIONAL (14,052 PS1 bytes). The scratch bodies were linked with the normal PS1 flags and the `NON_MATCHING` wrappers lifted only for the candidate. MATCH below is the address-resolved `tools/diff.py` result for that candidate. Each candidate was restored. The first link for two st09 entries was inconclusive, so the results below use isolated relinks. Sizes, census history and reasons are cross-indexed in [framesib4](hard-m7-framesib4.md#named-store-retries).

## Linked trials

| Function | PS1 bytes | Trial and result | Independent reason to retain FUNCTIONAL |
| --- | ---: | --- | --- |
| `st05:Stg_init_animation_block` | 152 | +0x64 named pair MATCH. Real animation halves with explicit padding-byte clears: 7 lines, score 805, 168 B. | The +0x504 word covers the 16-bit counter and the first two bytes of `pad06`. The +0x508 word covers the rest of `pad06` and `f0A`. Neither word is a pair of declared halfword fields. |
| `st00:St00_matrix_actor_setup` | 248 | Named state/`f0B` pair MATCH with the existing +0x384 quad. Split that quad as well: 8 lines, score 520, 260 B. | The +0x384 clear has no established same-kind field pair. The quad takes padding operands and the one-word replacement view was refused. |
| `st09:func_8010DB84` | 248 | +0x35C named clear MATCH. | The ORs still read and write a word over `f35C/f35E`. The last OR uses the saved +0x348 base after two calls. |
| `st13:func_8010103C` | 248 | Use +0x4F4 at the final OR with no saved +0x4E0 base: 11 lines, score 449, 240 B. | The BASE body uses +0x4F4, distinct from +0x35C in the census family description. The early +0x4E0 base has one use after two calls, and `f4E0[0x14]` ends before the accessed word. The local `StgActorTail4E0` also has padding at +0x14. |
| `st14:func_8010BCD8` | 248 | +0x35C named clear MATCH. Low-half ORs at use with no saved base: 15 lines, score 1629, 240 B. | The exact body still needs the word OR over `f35C/f35E` and a +0x348 address used once after two calls. |
| `st1a:func_8010DDAC` | 248 | +0x35C named clear MATCH. | Same word OR over `f35C/f35E` and single use of +0x348 after two calls. The store macro cannot replace the word read. |
| `st0e:func_80100BAC` | 252 | Named scale/colour MATCH. | The 24-stride halfword writes at +0x186..+0x23E need a kind-specific array extent beyond the 11 generic `f180` entries. The +0x500 subrecord address is also held across two calls for one use. |
| `st14:func_8010E0B0` | 252 | Named scale/colour MATCH. | The same 24-entry write extent and held +0x500 subrecord address remain. The +0x22E flag access is in the unproven tail of the list. |
| `st09:func_80105870` | 356 | +0x35C/+0x360 named pairs: 6 lines, score 130. Split the +0x384 lanes as well: 21 lines, score 1070, 372 B. | The +0x384 quad takes `pad384[0]` and `pad386[0]` as operands. The real bytes at +0x385 and +0x387 do not establish the other two lanes. The isolated link supersedes the earlier inconclusive comparison. |
| `st1a:func_80110090` | 356 | Named scale/colour alone and with +0x350/+0x354 pairs both MATCH. | The saved +0x348 base still supplies raw accesses at +0x3A8/+0x3AC/+0x3AE, and the +0x1D8 timer view overlaps the generic vector region. |
| `st1d:func_8010B988` | 356 | Keep the named scale/colour and add +0x350/+0x354 pairs: MATCH. | Same +0x348 group and +0x1D8 timer issues as st1a. The raw late group word and halfword stores remain. |
| `st09:Stg_actor_variant_init`, `st0e:Stg_actor_variant_init`, `st13:Stg_actor_variant_init` | 408 each | Same scale/colour, +0x64 half pair and +0x70/+0x74 byte quads applied to all three; MATCH in each overlay. | The +0xC8 halfword writes over `padC8[2]`; the saved +0x348 base is used for a raw word clear spanning +0x350/+0x352. The +0x384 halfword also starts in generic padding. The st14 sibling's pair conversion (`88871376f`) reports the same limits and remains FUNCTIONAL. |
| `st1a:func_8010FDE0` | 504 | Named +0x64 (both stores), +0x74 and +0x15C MATCH. A single table base with a typed `f03` address: 6 lines, score 42. | The linked data at `D_80131EFC` has 24 bytes before `D_80131F14`. The +1/+2 symbols are interior aliases, and the signed `f0C` can address preceding data. The assembly-derived fixture explicitly exercises -2 and -1. A single base still does not establish a valid C extent for those reads. |
| `st17:func_80108668` | 508 | Named scale/colour MATCH. Access the scene at use and take the cursor from `f4E0`: 16 lines, score 563, 496 B. | The matching scene base is saved across calls for one +0x10 read through a view, outside D7 R2. The case-entry jump also still needs an allowed structured form. |
| `st19:func_8010556C` | 684 | Named +0x64 and +0x74 stores MATCH. | The raw +0x2E8 base still handles many distinct byte, halfword and word accesses with no verified kind view. The unchecked child load is modeled by `PS1_LOW_IF_NULL` in the retained body. |
| `st0b:Stg_init_lake_multipart_actor` | 772 | Named +0x44/+0x48/+0x64 and both +0x0A pairs MATCH. Direct `StgSub380` fA4/fAC/fB4 stores as well: 8 lines, score 190. | The loop steps a full `StgSub380` view by +0x14 for accesses to parallel slot storage. Those shifted bases have no established full object extent. |
| `st09:func_80107334` | 968 | +0x64 named pair MATCH on isolated relink. | The kind-row +8 to child +0xC cast word copy remains the 2026-11-10 refused form. The allocation unwind also walks backwards from slot zero. |
| `st1d:func_80107AF0` | 968 | Named scale/colour MATCH. | The same kind-row to child cast word copy remains, along with the backwards slot path. |
| `st1d:func_80113238`, `st00:func_80106B10`, `st09:func_8010A13C`, `st1a:func_8010CBD4` | 1,080 each | Family probe, checked on st1d and st00: named +0x320 vector halves give 1 line, score 10. The store becomes `sw zero,0x320(s0)` in place of `sw zero,0x18(s2)`. | The family also needs a word clear at `PL_WORK + 0x0C` spanning two real byte fields and the first two bytes of `pad0E`. The permitted carry class alone cannot cover that write. |

## Layout triage

| Function | PS1 bytes | Reason to retain FUNCTIONAL |
| --- | ---: | --- |
| `st00:Stg_entry_setup` | 524 | Both +0x08 player word stores cover `kind/f09/f0A/pad0B`. No named quad may include that padding. The fixed stage rectangle addresses are separate from the word-store issue. |
| `shl_05:Shl05_initialize_shot` | 616 | The +0xC8 word covers `padC8[2]`, `fCA` and `padCB`. The shot's store-only evidence does not establish named fields of one object for all four lanes. |

The section-level rule in Coder rules applies to the brief's branch-change screen. The st05 file changed on swfix at `43b1c422c` and the st1d file changed on lane6 at `89e2817bb`. Those commits touch other sections, so both rows were tried. The MojiSlot +0xB8/+0xBA union ruling does not establish any of the layouts above.
