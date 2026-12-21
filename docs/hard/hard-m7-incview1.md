# m7-incview1: census MATCH rows held by an incompatible view or matrix padding

Task m7-incview1 r1 (lane decomp, BASE `1d05185fa`, the merge of master). The pool is the 14 `incompatible-view` and 5
`matrix-padding` rows of lane1's m7-functriage4 census (`docs/hard/hard-m7-functriage4.md`). Each row started from the census's
`newest_row` body. The branch-change test ran before each file (a diff against master and a non-merge commit on the branch).

| unit | function | B | result | form / reason |
|---|---|---:|---|---|
| main | `Cd_enqueue_4_id` | 188 | **MATCHING** | The request node uses `CdRequest` fields. The three words at 0x800989B8 form one `CdChunkRange` (id, start, end). This function writes all three together. `Cd_supervise` reads id and end. No code anywhere reads start. With fields in one record, the global stores keep their written order against the node stores. Linked diff MATCH. The functest was retired, then restored in m7-incview1fix r1 (finding 3) as the targeted check of this writer: PASS 35 checks, hand mutant (start read from argC) killed, 9 of 35 fail. |
| main | `func_8002DD1C` | 76 | FUNCTIONAL | A `union { Row8 row; Bytes8 bytes; }` local assigned `t.row = tbl[i]` gives 2 lines (score 60): the frame is allocated before the loads. Two field copies give 5 lines. A union initializer gives 6 lines (92 B). A typed `Bytes8 *out` gives 2 lines. Only the refused local-pair copy (2026-11-02) matches. |
| main | `func_80067E6C` | 396 | FUNCTIONAL, **question 5** | A whole-table union `Rec16Table { Rec16 rec[15]; u32 word[60]; }` for `D_800C1B94` (`include/rec16.h`) uses typed `.rec[i].a` / `.zero` and `.word[i * 4 + 1]` / `[i * 4 + 2]`. Loop 2 follows the target's store order. All 14 lines that differ are relocation names at equal addresses, so the linked bytes are identical. The all-flat `.word[]` form gives 87 lines (384 B). This needs a new union over a shared table (main and st05 use it), so it was not committed. |
| st05 | `func_8012B948` | 204 | FUNCTIONAL, **question 5** | The honest `D_800C1B94[index * 3].zero` read matches (matchsweep5). It indexes past `Rec16[15]` for signed `f0F` bytes outside 0..4, which the functest drives. The MATCHING `func_8012BA14` already indexes the same way. The frame also needs an 8-byte slot whose only sibling is in st03 (refused 2026-11-04 / 11-07). |
| st05 | `func_8012C344` | 432 | FUNCTIONAL, **question 5** | Same as `func_8012B948` without the frame slot. The honest read builds a linked MATCH (7762d1e12, reverted 38a613e36 for the domain). It waits for the ruling on the signed `f0F` domain (0..4 in the game, -128..127 in the functest). |
| st05 | `func_80117380` | 272 | **MATCHING** | The position at +0x374 is the kind's own field: `St05HomeRec` (form 2, `docs/record-kinds.md`), declared in the unit. It is the generic record up to 0x373, then `StgPos home` at 0x374. Among this kind's handlers (state table `D_80131830`: `func_80117380`, `func_80117490`, `func_801175C8`), only the init touches 0x374..0x37B. It copies pos there and passes it to `func_8002FFC4`. m7-incview1fix r1 (finding 2): `home` is a `StgPosArr` and the local 16.16 copy a `StgPos32Arr`, passed by their `values` arrays, since `func_8002FFC4` indexes `fix[0..2]` and `func_80030150` indexes `pos[0..2]`. Linked diff MATCH. The functest was retired, then restored in the fix round with 8 real-callee cases (PASS 552 checks; mutants in the callee's index and in the copy's source killed). |
| st19 | `func_801141F4` | 1,140 | **FAKEMATCH**(addr-across-call, edited body) | The scene word is `SceneRec.f10` (`include/scene.h`, already used by MATCHING st17/st1a code). The 0x4E0 cursors are one real member, `St19ScriptRec.cur` (`St19ScriptCur`, `include/ovl/st19_scriptcur.h`; m7-incview1fix r1 finding 1, replacing the `StgInit` / `StgScriptCur` views). The steps, the four initialisers and both steppers (`func_801146B8`, `func_80116088`, now `(StgRec *, St19ScriptCur *)`) use that one type; the script indices stay `s8` and the step counter `s16`. All eight linked MATCH. The device left is the scene address kept across calls for one field (refused 2026-11-09). Linked diff MATCH. The functest is kept (PASS 2,433 checks). |
| st19 | `func_801158C4` | 1,908 | **FAKEMATCH**(addr-across-call, edited body) | The same form as `func_801141F4`. Linked diff MATCH. The functest is kept (PASS 2,859 checks). |
| st1d | `func_8010CDE4` | 404 | FUNCTIONAL, **question 5** | The copy reads `f180[child_index + 1]` (an `SVECTOR`) into the child's head `StgPos pos`. The two types differ and have the same layout. An honest copy needs a union or a kind layout of the head with an `SVECTOR` at 0x14, and neither is established. The `StgRec` head is shared by every kind. |
| st02 | `func_80105AB8` | 368 | FUNCTIONAL | Matrix padding. Four `PS1_SET_HALF_PAIR` stores over the named members (m[0][0]..m[2][1]) plus `matrix.m[2][2] = 0x1000;` leave the pad unwritten: 6 lines, 372 vs 368 B. The original's fifth word store covers m[2][2] and the pad. The unused frame locals (D5) also remain. |
| st17 | `func_8010F600` | 292 | FUNCTIONAL | It has the same five-word identity-matrix store over the pad as st02 (`point_actors_shots.c`), and the same named-member form leaves the pad unwritten. Not measured separately (time box). |
| shl_09 | `func_800D8F50` | 732 | FUNCTIONAL, **not attempted** (time box) | The matrix store at +0x8C covers its padding (census, `docs/hard/hard-m7-macretry1.md:47`). The named-member form that leaves the padding unwritten was not tried in m7-incview1 (time box) or in its fix round (the fix brief records it as not attempted). No figure. |
| st00 | `func_80112F70` | 160 | excluded: branch-changed | `src/ovl/st00/text_80111718.c` changed by lane3 (81d4e18dc) |
| st00 | `func_801164A8` | 432 | excluded: branch-changed | the same file and branch |
| st05 | `func_8010BBFC` | 272 | excluded: branch-changed | `src/ovl/st05/hoppers_and_offset_actors.c` changed by swfix (43b1c422c) |
| st05 | `func_8011ADB4` | 492 | excluded: branch-changed | `src/ovl/st05/stage_objects.c` changed by swfix (d90e3f5fa, ee9c7102a) |
| st05 | `func_8011CE1C` | 368 | excluded: branch-changed | the same file and branch |
| st05 | `func_8011DE74` | 352 | excluded: branch-changed | the same file and branch |
| st13 | `func_8010EFD4` | 828 | excluded: branch-changed | `src/ovl/st13/objects_and_actors.c`: lane6 has c351641d9 and its revert fda3b528d, and `git diff master lane6` is non-empty |

## Census question 5 (record types and unions, with the user)

1. **`D_800C1B94` as a whole-table union** (main `func_80067E6C`, 396 B). Would a `Rec16Table` union of `Rec16 rec[15]` and
   `u32 word[60]` be allowed? It is measured byte-identical. Its users are main `game_800485E4.c`, `game_80064060.c` and st05
   `trial_opening.c`.
2. **The signed `f0F` row domain** (st05 `func_8012B948`, `func_8012C344`). The honest `Rec16` reads match. They are UB only for
   `f0F` bytes outside 0..4, which the game is not shown to produce and which the functests drive. The MATCHING `func_8012BA14`
   uses the same index.
3. **A head kind with an `SVECTOR` position, or a `StgPos`/`SVECTOR` union** (st1d `func_8010CDE4`, and `func_8010CF78` from
   framesib2). Each copies an `f180` element into the child's `pos` as one 8-byte record.

## Types added or changed

- `CdChunkRange` (main `game_80017618.c`, new): `D_800989B8` is now one 12-byte record. The former scalars `D_800989BC` and
  `D_800989C0` are its `start` and `end`, and only this file used them.
- `St05HomeRec` (st05 `paprika_and_talkers.c`, new kind type from the `STG_REC_*` region macros; `include/ovl/stgrec.h` unchanged).
- `St05HomeRec.home` is a `StgPosArr` (m7-incview1fix r1).
- st19 `St19ScriptCur` and `St19ScriptRec` (`include/ovl/st19_scriptcur.h`, new in m7-incview1fix r1): the 0x14-byte cursor record at
  +0x4E0 as a real member of the scene-script kind. The steps' `StgInit` view and the unit's local `StgScriptCur` are gone from
  `group_actors.c`; the initialisers take `St19ScriptCur *`, the steppers `(StgRec *, St19ScriptCur *)` (the m7-incview1 `void *`
  parameters are gone). The functest doubles in `src/pc/functest/wraps.c` follow them. `StgInit` (shared) and st1a's own
  `StgScriptCur` are unchanged.
