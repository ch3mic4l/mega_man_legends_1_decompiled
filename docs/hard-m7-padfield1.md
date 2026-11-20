# Stored pad lanes

The 2026-11-19 ruling permits a named field for each lane proved by a store. The twelve trials cover 7,440 linked PS1 bytes. Two routines advance to MATCHING (400 B) and ten stay FUNCTIONAL (7,040 B). The fourteen other ubalt1 rows have independent blockers recorded in the original census.

| Record and offset | Old field → new field | Store evidence |
| --- | --- | --- |
| `PL_WORK +0x0B` | `pad0B[0]` → `u8 f0B` | st00 `Stg_entry_setup` clears the word at +0x08 on both player setup paths. |
| `PL_WORK +0x0E/+0x0F` | `pad0E[0..1]` → `s8 f0E`, `u8 f0F` | The four state handlers and st05 `func_8012656C` clear the word at +0x0C. The st03 countdown reads +0x0E as signed. The four remaining bytes stay padding at +0x10. |
| `StgRec +0xC8/+0xCB` | `padC8[2]` → `u16 fC8`, `padCB[0]` → `u8 fCB` | The shot initializer clears +0xC8 through +0xCB with one word store. The variant initializers store a halfword at +0xC8 and the shot countdown uses +0xCB as a byte. |
| `StgRec +0x384/+0x386` | `pad384[0]` → `u8 f384`, `pad386[0]` → `s8 f386` | st00 `func_8010648C` and st09 `func_80105870` clear the word at +0x384. The actor variant initializers also store individual lanes. |
| `StgAnimBlk +0x06/+0x08` | `pad06[4]` → `u16 f06`, `u16 f08` | st05 `Stg_init_animation_block` clears the enclosing actor words at +0x504 and +0x508. |

Sizes below come from the linked ELF symbols. A MATCH entry describes a linked C trial measured before restoring its assembly wrapper where applicable.

| Overlay and function | PS1 bytes | Final tier | Linked trial and disposition |
| --- | ---: | --- | --- |
| st1d `func_80113238` | 1,080 | FUNCTIONAL | Named +0x320 halves and player +0x0C quad MATCH with the carry temporary and the cancelling state-7 multiply/divide. Direct use of the packed value gives 41 differing lines, score 1,520, 1,040 B. |
| st00 `func_80106B10` | 1,080 | FUNCTIONAL | Same trials and figures as st1d. |
| st09 `func_8010A13C` | 1,080 | FUNCTIONAL | Same trials and figures as st1d. |
| st1a `func_8010CBD4` | 1,080 | FUNCTIONAL | Same trials and figures as st1d. |
| st00 `Stg_entry_setup` | 524 | FUNCTIONAL | Named player +0x08 quads MATCH. The refused fixed stage rectangle mapping and scratchpad carry remain. |
| shl_05 `Shl05_initialize_shot` | 616 | FUNCTIONAL | Named +0xC8 half-byte-byte store MATCH with the eight-row trial declaration. The signed player byte at +0x51E selects the row. The slot reset establishes zero, and the fixture covers 0–7, but the write paths have no established bound here. |
| st00 `func_8010648C` | 248 | MATCHING | Named +0x0A pair and +0x384 quad MATCH. |
| st09 `func_80105870` | 356 | FUNCTIONAL | Named +0x35C/+0x360 pairs and +0x384 quad give 6 differing lines, score 130, same size. The signed scratchpad index also still needs a proved extent. |
| st09 `Stg_actor_variant_init` | 408 | FUNCTIONAL | Named stores MATCH with the refused early descriptor +0x0B read. Moving that read to use gives 29 lines, score 700, 412 B. |
| st0e `Stg_actor_variant_init` | 408 | FUNCTIONAL | Same MATCH and early read. Moving the read to use gives 24 lines, score 675, 412 B. |
| st13 `Stg_actor_variant_init` | 408 | FUNCTIONAL | Same MATCH and early read. Moving the read to use gives 24 lines, score 675, 412 B. |
| st05 `Stg_init_animation_block` | 152 | MATCHING | Named +0x64 pair and four animation halfword pairs MATCH. |

The four 1,080 B bodies were provisionally marked FAKEMATCH for the carry temporary. The state-7 value is masked to 15 bits, so multiplying by 10 and dividing by 10 cancels over its whole domain. The follow-up returned all four to FUNCTIONAL and uses the value directly in the PC bodies. The named vector fields and +0x308 effect view remain.

## Promotion audit

- st00 `func_8010648C` indexes the descriptor address table rooted at scalar `D_80098844` by unsigned `f02`. The st00 kind-31 dispatch reaches it through the state-0 entry of `D_8011C000`. Both linked roots set by `func_8006471C` contain word 31. Their index-31 entries point to the 16-byte descriptors `D_8008F3CC` and `D_8008F72C`, so descriptor byte 8 is within each extent. The C body uses PS1 mapped pointers, with no smaller C array declaration. `D_8011C014` is an address only. The retained fixture exercises every unsigned kind and every descriptor result, including zero, and observes zero stores at the call boundaries. The initializer has no conditional empty path.
- st05 `Stg_init_animation_block` indexes no array or extern directly. The immediate dispatch uses states 0 and 1 in the two-word `D_80131B1C` table. The frame step is gated on flag 4. It resets the frame counter on a source or flag change and wraps it to four bits, so reads at multiples of three index frames 0–5. The retained fixture supplies six frame halfwords and exercises the flag-clear, reset, zero, callback mutation and state-byte wrap cases. Its three dispatch slots include an extra synthetic state.
