# Hard log: m7-ps1split1 (the ps1-split FAKEMATCH class, R1/R2)

Task `mml-m7-ps1split1-r2` (lane3, 2026-11-19), BASE f769506e4. One row per pool row reached or still FUNCTIONAL; busy-file and
not-FUNCTIONAL rows are in the report's exclusions. Figure = `tools/diff.py` at the tip (MATCH = byte-identical), else the triage4
figure (`functriage4.tsv`, 2026-11-19) for a row not reached. Macros: `include/ps1ops.h` (`ps1-split macros:` registry), `PS1_RESIDUE`
(`include/ps1ptr.h`).

| function | bytes | result | figure | macro / reason |
|---|---|---|---|---|
| `main:func_8002DD1C` | 76 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: The exact local pair copy reads an incompatible Bytes8 aggregate. Copy scheduling has its own refusal. |
| `st00:func_80112F70` | 160 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `st0b:func_8010179C` | 200 | FUNCTIONAL (kept) | MATCH (historical) (triage4) | f24 is a real u32 field: the +0x24 read is the alias-class cast (Small Q4), not an access-width form a split macro covers |
| `st05:func_8012B948` | 204 | FUNCTIONAL (kept) | MATCH (triage4) | the matching form reads through the mid-record extern D_800C1BA0 (D8) or indexes past Rec16[15]: scalar-extern / bound-overrun (R3, still refused) |
| `st13:func_8010103C` | 248 | FAKEMATCH(ps1-split) | MATCH; functest PASS 20,608 checks | StgRec f4F4 (stored-lane [sym]), PS1_GET_WORD_HI_S16, STG_SET_HALF_PAIR_WORD, PS1_OR_HALF_PAIR_WORD (since m7-ps1split1fix r1: PS1_OR_WORD_VIA on the declared f4F4, review finding 1); ps1-split, D7 |
| `st14:func_8010BCD8` | 248 | FAKEMATCH(ps1-split) | MATCH; functest PASS 41,400 checks | STG_SET_HALF_PAIR, PS1_OR_HALF_PAIR_WORD, PS1_GET_WORD_HI_S16; classes ps1-split, D7 |
| `st0e:func_80100BAC` | 252 | FUNCTIONAL (kept) | MATCH (triage4) | the 0x18-entry 0x4210 loop from +0x186 runs past f180[11]: bound-overrun (R3, still refused); the +0x15C/+0x22E stores alone would split |
| `st14:func_8010E0B0` | 252 | FUNCTIONAL (kept) | MATCH (triage4) | st0e func_80100BAC's twin: the same f180[11] bound-overrun (R3, still refused) |
| `st15:func_801003A0` | 256 | not reached | 17 lines (defined mask trial) (triage4) | not reached in the time box; triage4: The historical zero retains a whole-field read over f38. The typed f38 layout remains open. |
| `st0d:func_8010BB48` | 264 | FAKEMATCH(ps1-split) | MATCH; functest PASS 339 checks | PS1_GET_HALF_PAIR_WORD, PS1_RESIDUE; ps1-split, carry-temp |
| `st0b:func_8011602C` | 264 | FAKEMATCH(ps1-split) | MATCH; functest PASS 602 checks | PS1_GET_HALF_PAIR_WORD, PS1_RESIDUE; ps1-split, carry-temp |
| `st0a:St0a_step_homing_object_fall` | 264 | FAKEMATCH(ps1-split) | MATCH; functest PASS 1,755 checks | PS1_GET_WORD_HI_U16 (added), STG_SET_BYTE_PAIR_HALF; ps1-split, parked-const |
| `st14:func_8010A02C` | 268 | FAKEMATCH(ps1-split) | MATCH; functest PASS 98,400 checks | PS1_GET_BYTE_QUAD_WORD; ps1-split, D7 |
| `st1d:Stg_chase_player_timed_b` | 268 | FAKEMATCH(ps1-split) | MATCH; functest PASS 98,400 checks | PS1_GET_BYTE_QUAD_WORD; ps1-split, D7 |
| `st13:func_80103C20` | 268 | FAKEMATCH(ps1-split) | MATCH; functest PASS 33,600 checks (a `u32 *` to fEC first: 3 differing lines) | PS1_GET_WORD_HI_S16, STG_SET_HALF_PAIR_WORD, StgSubCC f20 (stored-lane [sym]; since m7-ps1split1fix r1: PS1_OR_WORD_VIA on the declared fEC, StgSubCC f20 back to pad, review finding 1); ps1-split, D7 |
| `st17:St17_transform_18_model_points` | 292 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `main:Stage_effect_pickup_test` | 296 | not reached | MATCH (linked as written) (triage4) | not reached in the time box; triage4: Separate byte tables and intervening address uses prevent the halfword-array model. An enclosing type needs independent layout evidence. |
| `st1d:func_80111C1C` | 304 | not reached | 24 lines (typed row) (triage4) | not reached in the time box; triage4: The exact byte-offset reads use the wrong declared width. Keep the six-row physical extent and real field types. |
| `st1b:func_80108EDC` | 332 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The exact body reads a halfword from a declared byte region at f4E0. Prove the actual kind and field first. |
| `st09:func_80105870` | 356 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: Exact raw accesses include +0x38C in pad and unproven +0x384 fields. Same-kind evidence is needed for a typed split. |
| `st02:func_80105AB8` | 368 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `st0b:func_8010B118` | 368 | FAKEMATCH(ps1-split) | MATCH; functest PASS 426 checks | PS1_GET_BYTE_QUAD_WORD; ps1-split, D7 |
| `st05:func_8011CE1C` | 368 | FUNCTIONAL (kept) | MATCH (linked) (triage4) | the exact body views unestablished layout at +0x442/+0xC4 (no named field yet) beside its shifted readbacks; needs the layout first |
| `st19:func_801039B8` | 388 | not reached | MATCH (linked, older body) (triage4) | not reached in the time box; triage4: Named pairs replace D16 stores. The later exact candidate still stores inside a declared field. |
| `st05:func_8010B438` | 388 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The raw halfword reads across f2 and cnt. A split into two byte tests creates synthetic pointer uses (11-03). Use a real halfword in the proven kind a... |
| `main:func_80067E6C` | 396 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: The exact flat u32 index crosses typed Rec16 objects. Typed fields preserve the actual record and leave the lookup schedule gap. |
| `st00:func_801164A8` | 432 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact store covers the declared MATRIX padding. The 11-10 refusal stands. |
| `st05:func_8012C344` | 432 | not reached | MATCH (triage4) | not reached in the time box; triage4: The exact routes use an interior extern or index signed rows beyond Rec16[15]. Typed timer work alone does not fix table access. |
| `st05:func_8011CC64` | 440 | FUNCTIONAL (kept) | MATCH (historical) (triage4) | the exact tail consumes an unset value and its allocation-failure path aborts on PC; not an access-width split alone |
| `main:func_8001AA8C` | 460 | not reached | 5 lines (typed D7) (triage4) | not reached in the time box; triage4: The held address is now eligible for a marker. The known exact still stores a halfword through a byte-table pointer. |
| `st05:func_8011ADB4` | 492 | not reached | MATCH (linked, older body) (triage4) | not reached in the time box; triage4: Named pair stores replace four casts. The untyped +0x440 form still carries mixed widths and needs a real subrecord. |
| `st17:func_80108668` | 508 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st00:func_80114170` | 512 | FAKEMATCH(ps1-split) | MATCH; functest PASS 578,933 checks | PS1_AND_WORD_LO_U16, PS1_GET_WORD_HI_U16; ps1-split, D7 |
| `st09:func_80118DC0` | 512 | FAKEMATCH(ps1-split) | MATCH; functest PASS 1,073,536 checks | PS1_AND_WORD_LO_U16 (added), PS1_GET_WORD_HI_U16; ps1-split, D7 |
| `st00:Stg_entry_setup` | 524 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: Two matching word stores cover kind, f09 and pad; the historical fixed game address is a separate style issue. |
| `shl_05:Shl05_initialize_shot` | 616 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: Raw word spans the C8 pad and byte instead of an established kind field. Survey supports a kind-specific word candidate; no cast-free match yet. |
| `st09:func_80112E7C` | 628 | not reached | MATCH (linked) (triage4) | not reached in the time box; triage4: The exact form stores narrower values into declared s32 fields. A real kind field layout needs evidence. |
| `st00:func_8010F9F4` | 660 | not reached | MATCH (triage4) | not reached in the time box; triage4: The speed test reads f44/f46 as a word. The C also crosses subrecord fields and relies on a cross-overlay frame sibling. |
| `st19:func_8010556C` | 684 | not reached | MATCH (triage4) | not reached in the time box; triage4: Named pairs and quads would remove several remaining stores. The +0x2E8 subrecord and low-page child-read path require independent treatment. |
| `st05:St05_finish_title_player_handoff` | 712 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: Exact body carries consumed stack residue and needs an independently established player view. |
| `shl_09:func_800D8F50` | 732 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The matching store includes matrix padding. Keep the real matrix members and measure the resulting word schedule. |
| `st0b:Stg_init_lake_multipart_actor` | 772 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st17:func_80106B70` | 804 | not reached | MATCH (historical cast) (triage4) | not reached in the time box; triage4: The matching PS1 code writes byte +7 inside declared SceneRec.f04. A kind split needs the other uses of f04. |
| `st09:func_80107334` | 968 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st1d:func_80107AF0` | 968 | not reached | MATCH (triage4) | not reached in the time box; triage4: The as-written exact body contains a form the FAKEMATCH ruling excludes. See the current access and newest subject citation. |
| `st0e:func_80109DEC` | 1084 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The +0x18 word read remains in the exact bodies. A narrow copy and the lack of a same-file frame sibling are additional style issues. |
| `st14:func_80101F2C` | 1084 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The +0x18 word read remains in the exact bodies. A narrow copy and the lack of a same-file frame sibling are additional style issues. |
| `st05:Stg_init_actor_companion` | 1152 | not reached | MATCH (linked, historical) (triage4) | not reached in the time box; triage4: Named stores cover several writes. The read at +0xC spans four live byte fields and still needs a genuine same-kind representation. |
| `st06:func_8011146C` | 1232 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The cast observes both f364 and f366 as one value. Prove the actual kind and then use its named fields. |
| `st06:func_80105D20` | 2296 | not reached | MATCH (historical) (triage4) | not reached in the time box; triage4: The f38 read needs a real same-kind view. The unqualified pad remains separate. |

## m7-ps1split2

Task `mml-m7-ps1split2-r1` (lane3, 2026-11-20), BASE 88ce3739c, the 33 rows the r2 pass did not reach. Figure = `tools/diff.py` on the
unwrapped body at this task's tip (MATCH = byte-identical), "measured" where the current FUNCTIONAL body was unwrapped and diffed, else the
triage4 figure. New split macros (`include/ps1ops.h`, registered): `PS1_SET_HALF_PAD_WORD`, `PS1_SET_WORD_HALF`, `PS1_SET_WORD_BYTE`,
`PS1_COPY_BYTES8`, `PS1_GET_BYTES_HALF`, `PS1_SET_WORD_SCALAR`, `PS1_COPY_BYTES8_VIEW`, `PS1_SET_BYTE_QUAD_WORD`,
`PS1_GET_S8_SCALAR`. Result: 10 FAKEMATCH (5,768 B), 23 FUNCTIONAL kept (15,084 B), none pending.

| function | bytes | result | figure | macro / reason |
|---|---|---|---|---|
| `st00:func_80112F70` | 160 | FAKEMATCH(ps1-split, frame-pad) | MATCH; functest PASS 144 checks | PS1_SET_HALF_PAIR_WORD, PS1_SET_HALF_PAD_WORD (matrix-padding) |
| `st17:St17_transform_18_model_points` | 292 | FAKEMATCH(ps1-split) | MATCH; functest PASS 5,889 checks | PS1_SET_HALF_PAIR_WORD x4, PS1_SET_HALF_PAD_WORD |
| `st1b:func_80108EDC` | 332 | FAKEMATCH(ps1-split, D7) | MATCH; functest PASS 314,880 checks | PS1_COPY_BYTES8, PS1_GET_BYTES_HALF |
| `st05:func_8010B438` | 388 | FAKEMATCH(D7) | MATCH; functest PASS 1,983,880 checks | PS1_GET_BYTE_PAIR_HALF, STG_SET_BYTE_PAIR (pair rulings; no split form left) |
| `st17:func_80108668` | 508 | FAKEMATCH(D7) | MATCH; functest PASS 235,312 checks | STG_SET_SCALEZ_COLOUR, SceneRec f10 |
| `st09:func_80112E7C` | 628 | FAKEMATCH(ps1-split, frame-pad) | MATCH; functest PASS 25,176 checks | PS1_SET_WORD_HALF, PS1_SET_WORD_BYTE (partial-field-store) |
| `st0b:Stg_init_lake_multipart_actor` | 772 | FAKEMATCH(ps1-split) | MATCH; functest PASS 1,613 checks | PS1_SET_WORD_SCALAR (a field store is scheduled differently), pair macros |
| `st17:func_80106B70` | 804 | FAKEMATCH(ps1-split) | MATCH; functest PASS 39,937 checks | PS1_SET_WORD_BYTE into SceneRec f04, SceneRec f09/f10 |
| `st05:Stg_init_actor_companion` | 1152 | FAKEMATCH(ps1-split) | MATCH; functest PASS 45,505 checks | PS1_SET_BYTE_QUAD_WORD + PS1_GET_BYTE_QUAD_WORD, PS1_COPY_BYTES8_VIEW, pair/quad macros |
| `main:func_8002DD1C` | 76 | FUNCTIONAL (kept) | MATCH (triage4) | the Bytes8 copy would split, but the match needs the two-local word copy (local-pair copy, refused 11-02) |
| `st15:func_801003A0` | 256 | FUNCTIONAL (kept, question) | MATCH, measured (`--unit st15/epilogue`) | cast-free; the blocker is the retry45o review's register-shaping finding (no split form involved) |
| `main:Stage_effect_pickup_test` | 296 | FUNCTIONAL (kept) | MATCH (triage4) | bound-overrun (R3): flat-table rows indexed by a signed mode |
| `st1d:func_80111C1C` | 304 | FUNCTIONAL (kept) | MATCH (triage4) | bound-overrun (R3): u16 reads across the split column symbols D_80115258.. |
| `st09:func_80105870` | 356 | FUNCTIONAL (kept) | 6 lines, measured | the signed (s8) f0D index into the split columns D_8011E948/9 (bound-overrun, R3) |
| `st02:func_80105AB8` | 368 | FUNCTIONAL (kept) | 27 lines without padA/padB (measured) | D5 unused frame locals, no same-file sibling |
| `main:func_80067E6C` | 396 | FUNCTIONAL (kept) | 72 lines, 372 vs 396 B, measured | not a split-form gap |
| `st00:func_801164A8` | 432 | FUNCTIONAL (kept) | 10 lines without pad[8] (measured) | D5: frame gap sp+0x20..0x3F, no same-file sibling |
| `st05:func_8012C344` | 432 | FUNCTIONAL (kept) | MATCH (triage4) | scalar-extern / bound-overrun (R3): interior extern D_800C1BA0 or rows past Rec16[15] |
| `main:func_8001AA8C` | 460 | FUNCTIONAL (kept) | 5 lines (triage4) | no byte-identical form |
| `st05:func_8011ADB4` | 492 | FUNCTIONAL (kept) | MATCH, measured | bound-overrun (R3): 14 halfwords from +0x186 run past f180[11]; the +0x440 sub-record is untyped |
| `st00:Stg_entry_setup` | 524 | FUNCTIONAL (kept) | MATCH (triage4) | memmap constant STAGE_RECT_TABLE (refused 11-04) and the carry-temp across the 0x4C store |
| `shl_05:Shl05_initialize_shot` | 616 | FUNCTIONAL (kept, question) | MATCH, measured | split forms already in (PS1_RESIDUE x2); bound-overrun (R3) unless the +0x51E selector's 0..7 range is proven |
| `st00:func_8010F9F4` | 660 | FUNCTIONAL (kept) | MATCH (triage4) | D5 pad[4]: only cross-overlay siblings |
| `st05:St05_finish_title_player_handoff` | 712 | FUNCTIONAL (kept, question) | MATCH, measured | the interior pointer &player->f09 passed as `- 9` (the record base); no registered split macro carries it |
| `st0e:func_80109DEC` | 1084 | FUNCTIONAL (kept) | MATCH (triage4) | D5 pad[4], no same-file sibling |
| `st14:func_80101F2C` | 1084 | FUNCTIONAL (kept) | MATCH (triage4) | D5 pad[4], no same-file sibling (st0e's twin) |
| `st06:func_8011146C` | 1232 | FUNCTIONAL (kept) | MATCH (triage4) | D6 |
| `st06:func_80105D20` | 2296 | FUNCTIONAL (kept) | MATCH (triage4) | D5 pad[4] |
| `st19:func_801039B8` | 388 | FUNCTIONAL (kept) | MATCH (triage4) | overlap (R3): the +0x2C8 base held across func_800322A8 stores into f334/f336/f338/f344 and sub bytes; a st19 view over them is refused ("no st19 byte view that overlaps a sub-record", lane-rules-functions.md) |
| `shl_09:func_800D8F50` | 732 | FAKEMATCH(ps1-split) | MATCH; functest PASS 7,681 checks | PS1_GET_S8_SCALAR (PL_WORK f53C), PS1_SET_HALF_PAD_WORD, PL_WORK f248 (new fields, [sym]) |
| `st19:func_8010556C` | 684 | FUNCTIONAL (kept) | MATCH, measured | overlap (R3): the +0x2E8 byte view over the sub-record, as func_801039B8 |
| `st09:func_80107334` | 968 | FUNCTIONAL (kept) | MATCH, measured | overlap (R3): the +0x328 group view (~40 cast stores at +0x34..+0x5C) lies over declared StgRec fields; waits for the per-kind record types (post-1.0) |
| `st1d:func_80107AF0` | 968 | FUNCTIONAL (kept) | MATCH, measured | overlap (R3): st09 func_80107334's twin, the same group view |

Slips fixed in the range: d02476369 put the +0x96/+0x97 edits into the twin lines of the MATCHING st09 `func_80112C84` (a
first-occurrence replace); a later commit restored that function's BASE text. The local renames of the naming pass had to go in while
the functions were FUNCTIONAL (one-commit demotions), as `fakematch.py --check` freezes a promoted body except for default-name renames.

## m7-ps1split2fix

Task `mml-m7-ps1split2fix-r1` (lane3, 2026-11-20), BASE 6dd2882b0: the m7-ps1split2 r1 review's five findings and questions Q1-Q3.
Figure = `tools/diff.py` on the linked build (FUNCTIONAL rows: `--nonmatching`).

| Function | Size | Tier now | Figure | Note |
|---|---:|---|---|---|
| `st00:func_80112F70` | 160 | FUNCTIONAL (was FAKEMATCH) | MATCH (`--nonmatching --by-name`); functest PASS 144 checks | finding 1: the MATRIX view at record +0x18 overlaps pos and f1C..f34 (R3) until the kind has a real layout |
| `st09:func_80112E7C` | 628 | FAKEMATCH(ps1-split, frame-pad), re-promoted | MATCH; functest PASS 25,176 checks | finding 2: the second-column reads index each 12-entry table at frame * 2 + 1; cc1 leaves 16 B of the frame for them, so the frame-pad array is 8 B (24 B gives 0x48 against 0x38); the fixture saves each table apart |
| `st17:St17_transform_18_model_points` | 292 | FAKEMATCH(ps1-split), re-promoted | MATCH; functest PASS 5,889 checks | finding 3: PS1_SET_MATRIX_PAD_WORD(matrix, ..) |
| `shl_09:func_800D8F50` | 732 | FAKEMATCH(ps1-split), re-promoted | MATCH; functest PASS 7,681 checks | finding 3: PS1_SET_MATRIX_PAD_WORD(*effect_matrix, ..) |
| `st15:func_801003A0` | 256 | MATCHING (was FUNCTIONAL) | MATCH; functest PASS 44 checks | Q1 (user 2026-11-03 retry10b): one TitleCtl view of the handler record, declared after the locals (declared first: 10 lines, 264 vs 256 B); the two sub-object locals child / linked_obj |
| `st05:St05_finish_title_player_handoff` | 712 | FAKEMATCH(ps1-split) (was FUNCTIONAL) | MATCH; functest PASS 140,576 checks | Q3 (user 2026-11-20 09:35, this function only): PL_BASE_FROM_F09 (plwork.h, fakematch SCOPED_SPLIT); func_80039C54 takes VECTOR * (no cast) |
| `shl_05:Shl05_initialize_shot` | 616 | FUNCTIONAL (kept) | MATCH, measured (m7-ps1split2) | Q2 not proven: no code stores the player's byte +0x51E directly (no `%lo(D_800B56CC..CF)` store; no `0x51C..0x51F(reg)` access in main); it arrives through whole-tail (f4F4) copies, and st00/st09/st13/st1a handlers store halfwords at +0x51E of records not excluded as the second player slot. Bound-overrun (R3) stands |

Tier totals of the 33 m7-ps1split2 rows after this task: 1 MATCHING (256 B), 10 FAKEMATCH (6,320 B), 22 FUNCTIONAL (14,276 B); was
10 FAKEMATCH (5,768 B), 23 FUNCTIONAL (15,084 B). Finding 5: from this task on, each corrective promotion is its own commit and the
evidence log its own `[docs]` commit; earlier history is kept (no rewrite).

## m7-ps1split2fix2

Task `mml-m7-ps1split2fix2-r1` (lane3, 2026-11-20), BASE 91bcde7ce: the m7-ps1split2fix r1 review's three findings.

| Function | Size | Tier now | Figure | Note |
|---|---:|---|---|---|
| `shl_09:func_800D8F50` | 732 | FUNCTIONAL (was FAKEMATCH) | MATCH (asm); functest PASS 7,681 checks | finding 1: the MATRIX view at record +0x8C overlaps the declared StgRec fields f8C..fA8 (the padding at +0x9E lies in f9C), R3 as st00 |

Lead (struct work, not this task): a record layout for this shl_09 kind that declares a `MATRIX` at +0x8C (+0x8C..+0xAB, in place of
`f8C`..`fA8`) would let `func_800D8F50` and st00 `func_80112F70` (+0x18) leave the overlapping view; it needs the kind's other users of
those fields checked first (per-kind record types, `docs/PLAN.md` M12 note).

Finding 2: `PS1_SET_MATRIX_PAD_WORD`'s PC arm is a typed helper (`include/psyq/libgte.h`, offsetof and static assertions); PS1 arm
unchanged. Finding 3: `tools/fakematch.py` also flags a scoped split macro in another macro's replacement list.

Tier totals of the 33 m7-ps1split2 rows after this task: 1 MATCHING (256 B), 9 FAKEMATCH (5,588 B), 23 FUNCTIONAL (15,008 B); was
1 MATCHING (256 B), 10 FAKEMATCH (6,320 B), 22 FUNCTIONAL (14,276 B).
