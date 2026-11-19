# m7-union1: word accesses over halfword pairs (the 65 `refused-form:word-over-halfwords` rows)

Survey of the 65 FUNCTIONAL rows of `functriage3.tsv` (farmhits) whose blocker class is `refused-form:word-over-halfwords`, after the user's
2026-11-18 ruling (d) (MojiSlot +0xB8: a union `pad` of `h.hB8` / `h.hBA` and one `u32 w`, m7-rulings3). Measured on decomp 0cc39a3c6.

**Union codegen.** cc1 2.7.2 has no type-based alias analysis: a union member access emits the same RTL as the cast at the same offset and
width. Measured: st05 `func_8012BF74` with a local stand-in union (`((StandW48 *)&obj->f48)->w`) in place of both `*(u32 *)((u8 *)obj + 0x48)`
casts, linked `tools/diff.py`: MATCH, as the cast form does. So a union can make a row MATCH exactly when its FUNCTIONAL body already
matches with the cast, and only removes the cast device, not any other.

**The class is mostly stores.** Of the 65 rows only 10 have a word (or narrower) *read* across fields; the rest are word stores of constants
or copies (the pair macros, D14 at +0x15C, MATRIX padding, whole `StgPos` copies) or misses unrelated to the cast (register allocation).

## Main (6 rows; `func_80061C50` skipped: lane4 has it open)

Measured in place (the FUNCTIONAL body compiled into the PS1 build, linked `tools/diff.py`, reverted):

| function | B | access | in place | why it stays FUNCTIONAL |
| --- | ---: | --- | --- | --- |
| `func_800133D8` | 64 | word store 0 over `TaskRec` +0 (state, sub, two pad bytes) | 8 lines, 52/64 B | D1 per-symbol `absolute_externs` for `D_80098AA8` (user question, retry25c); a constant word over four fields, two unnamed. No read, no union. |
| `func_80027BE0` | 436 | scratchpad 0xE0/0xE4 word reads, the cursor steps | 49 lines, 416/436 B | the three record cursors and the bias reload (retry26a); not the cast. |
| `func_80035508` | 232 | two word stores 0 at near-object +0xBC/+0xC0 (the SVECTOR `gte_ldv0` reads) | MATCH | the frame pad `sxy[1]` (no same-file sibling, 10-25 rule). A union `{SVECTOR v; u32 w[2];}` would be honest for the +0xBC area (`nearobj_table.c` writes it as 8 bytes, the GTE reads it as an SVECTOR), but the objects are foreign records reached by raw offset, and the pad stays. |
| `func_8003AD14` | 1,068 | halfword stores into the STAGE_IDX scratchpad table | 50 lines, 1,088/1,068 B | register allocation (regperm3); not the cast. |
| `func_800477A0` | 1,064 | word stores over a MATRIX at rec+0x18, padding included | 72 lines | MATRIX padding (refused 11-10); a union over a libgte MATRIX is not ours to add. |
| `func_80063BC8` | 104 | word store at rec+8, byte store at +0 | 5 lines, 100/104 B | the byte store's own `lui` (CSE folds it into the record register, cgen1b); not the cast. |

No main record is read as a word over a halfword pair in these functions, so no main retype was made.

## Overlays (57 rows; measured with `tools/diff.py --unit U --nonmatching`, unlinked)

Grouped by the record the word access touches. "MATCH" is the FUNCTIONAL body as written (cast included); a union would give the same.

| group | rows | access | MATCH as written | other blocker after a union |
| --- | --- | --- | --- | --- |
| R1 StgRec word reads over halfword fields, one object kind | st05 `func_8012BF74` (+0x48 counter, RMW and compare; stand-in union MATCH linked), st05 `func_801220E8` (+0x44 test), st0e `func_8010645C` and st1a `func_80116C10` (s16 at +0x2E inside `u32 f2C`) | read | 2 of 4 (`8012BF74`, `8010645C`) | `8012BF74`: D8 (`D_800C1BA0` view); `8010645C`: D7; `801220E8` 18 lines, `80116C10` 1 line |
| R2 local / group word reads | st0b `func_8011602C` (a local `StgPos` read as two words), st09 `func_80107334` / st1d `func_80107AF0` (group +0x50 address words), st1d `func_8010B988` (group +0x60..+0x66), st0b `func_801058E4` (waypoint +0xE), st1d `func_80111C1C` (table halfwords) | read | 3 of 6 | not union cases (copies and raw group views) |
| S1 StgRec +0x15C word then f15E (D14) | st03 `func_8010E5C8`, st05 `func_8010BBFC` / `func_80117380`, st09/st0e/st13/st14 `Stg_actor_variant_init`, st1a `func_8010FDE0`, st1d `func_80100720`, `func_8010ADCC`, `func_8010D27C` | store | 8 of 11 | a union at +0x15C is refused (11-04) |
| S2 StgRec constant words over halfword/byte fields (pair-macro territory) | shl_05 `Shl05_initialize_shot` (+0xC8), st00 `func_8010648C` (+0x384), st05 `Stg_init_actor_companion`, `func_8012BD2C` (+0x48), st09 `func_80105870`, st0b `func_801045F8`, `func_801048FC`, `func_8010AE94`, st0c `func_801083C4`, st0e `func_80106380` (+0x108), st19 `func_801039B8`, st1a `Stg_actor_init`, st1c `func_80102E3C`, st04 `func_801067A8`, st05 `func_80121D68` (halfwords into s32 f90/f94), st1d `func_80113238` (SVECTOR f320) | store | 10 of 16 | stores take the pair / four-field macros, not a union |
| S3 whole `StgPos` copy to +0x364 (family x9) | st06 `func_80115BAC`, st08 `func_80107C70`, st0a `func_8010B938`, st0c `func_801088B8`, st12 `func_80105308`, st1b `func_80107334` | copy | 2 of 6 | the whole-struct view (refused 11-10) |
| S4 MATRIX words | st00 `func_801164A8`, st02 `func_80105AB8`, st1a `func_80121ED4` | store | 2 of 3 | MATRIX padding (refused 11-10) |
| S5 other records and globals | st17 `func_80106B70` (SceneRec byte +7 inside `s32 f04`), st17 `func_8010702C` (StgInit f00 halfword), st1a `func_80103ECC` (fog/colour globals) | store | 2 of 3 | `80106B70`: the SceneRec-typed forms miss by 64-70 lines (cgen1g); `8010702C`: cast at a real field (11-11 Q4) |
| X not the cast (register allocation, loop shape) | the watch family x5 (st00 `func_80111810`, st09 `func_801179AC`, st13 `func_80105088`, st1a `func_80124158`, st1d `func_801109A4`: 105 lines each), F272 (st09 `func_8011A09C` 151, st1a `func_80125E80` 145), st0b `func_80105DF4` 23 | — | 0 of 8 | the misses themselves |

The logo row (`func_80011DA8`, word stores over the logo state record's byte fields) measures 61 lines, 500/480 B.
