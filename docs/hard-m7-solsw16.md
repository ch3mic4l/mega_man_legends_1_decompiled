# m7-solsw16 r1 retry log

6 pool copies promoted, 3 fresh misses/withheld forms, 8 untried after scoring and history screening (17 total).
All production changes are in the four pool source files. Overlay settings remain -G0/-O2 from
`config/compilers.yaml`; no compiler setting, claim, fixture, shared header or foreign source changed.
No permuter, farm suite or local pc-test ran. The existing st1d_func_8010D27C fixture stays registered.

## Promotions

| Pool member | Conversion | Naming | Allowed form |
|---|---|---|---|
| st0e Stg_actor_reaction_begin | 139ee48aa | 2322e812d | Typed +0x348 tail reaches saved heading (+0x380) and tint hold (+0x387); StgBytes64 reaches three distinct channels. |
| st1d Stg_actor_reaction_begin | 139ee48aa | 2322e812d | Same two-field tail and three-channel view. |
| st1d Stg_actor_reaction_begin_alt | 139ee48aa | 2322e812d | Same two-field tail and three-channel view. |
| st0e Stg_actor_variant_init | effe3ac49 | 92d2f03c2 | Typed tail reaches +0x350 damage, +0x384 byte and +0x385 countdown. Direct descriptor flags store precedes the independent reset stores; no early-load temporary remains. |
| st1d Stg_actor_variant_init | effe3ac49 | 92d2f03c2 | Same three-field tail and direct descriptor flags store. |
| st1d func_8010D27C | 4879ffb64 | 3132dbcaa | Same three real tail fields; its descriptor flags were already stored directly. Existing fixture retained. |

These use the 2026-10-26 typed sub-record ruling (2+ distinct fields) and the 2026-11-01/02 independent
store/field-order rulings. The reaction and variant tail ranges agree with the existing tail views in
include/ovl/stgrec.h. Each promotion drops its NON_MATCHING/INCLUDE_ASM alternative. All conversion and separate naming
commits passed make check before commit. A final naming clarification leaves the +0x384 byte explicitly
uncertain instead of calling it a phase. Linked func_8010D27C
is MATCH: its two remaining scratch differences were section-relative relocations caused by compiling
surrounding FUNCTIONAL bodies, not final linked-code differences.

Prior rows read: hard-m7-functd7 (blk64 family), hard-m7-devsweep2, hard-m7-stagerule1 (F228/F285),
hard-m7-stageasm18/39/45/49/52, hard-m7-retry2a/5a, hard-m7-stagefam8 and hard-m7-stageasm42.
The fresh reaction form accesses the heading through the typed tail as well as the hold byte;
the earlier StgBytes64-only experiment still left a separate one-field D7 pointer.
The variant direct descriptor read at the old final store position was 21 lines, score 660, 412/408 B;
placing that complete independent store before the reset stores produced MATCH with no carry temp.

## Fresh misses and withheld form

### st0e func_80106380 (unchanged)

A scratch LaunchBlock view at +0xCC with fields at +8 (actor +0xD4) and +0x3C (actor +0x108), size 0x3E,
compiled to MATCH (score 0). It replaces the raw early pointer and writes both distinct fields. Not
promoted: the established StgSubCC view is only 0x28 bytes, and +0x108 is in the bearing area passed
at actor +0x100. The existing ruling does not clearly establish that combining those regions is one
real sub-record. Question: may that extended view count, or must this remain a one-field D7 case?
No such view is committed; the original FUNCTIONAL body is byte-for-byte unchanged.
Earlier: hard-m7-families6/7, hard-m7-functd7, hard-m7-farmhits23, hard-m7-stagerule1 F510.

### st1d func_8010B77C (unchanged)

Fresh form: cache the signed countdown for the two initial tests, retain the post-call reread at the
decrement, and cast the point coordinates to u16 before adding the stored offsets. Result: 44 lines,
score 2886, 288/340 B in --by-name mode, versus the unchanged baseline of 44 lines / score 3026 /
288 B in the same mode. This small score gain is not a MATCH; no source change was retained.
The target still has the early +0x308 pointer and duplicated table-index arithmetic. No one-field
pointer, write-only local or compiler setting was introduced. Earlier: hard-m7-smallasm2,
hard-m7-sw29, hard-m7-stageasm7/23/42, hard-m7-stagesingle4 and hard-m7-solsw2.

### st0e func_801081AC (unchanged)

Fresh typed target/direction view at +0xCC (target +0xF4, direction +0xFA): 34 lines, score 1295,
276/300 B, identical distance to baseline. Restored the original body; no new view retained.
Earlier: hard-m7-farmhits24 and hard-m7-stageasm8 (toggle/load order, branch duplication and frame).

## Scored and history-screened without a fresh form

Figures below are the initial tools/diff.py --nonmatching displays, including relocation display
differences when surrounding FUNCTIONAL bodies change section offsets. MATCH here describes the
old scratch body only; it does not approve its recorded device.

| Unit | Function | Initial figure | Reason no new form was tried |
|---|---|---|---|
| st0e | func_801019DC | MATCH, 352 B | One +0x30C store through early +0x308 pointer; F164 / farmhits23 / sw29 retain D7. |
| st0e | func_80103710 | MATCH, 268 B | Only f382 through the +0x348 pointer; two distinct fields are still absent. F298 / functd7 / farmhits25 exhausted the raw-pointer and junk-local paths. |
| st1d | func_8010965C | MATCH, 268 B | Same F298 family and single-field limitation. |
| st1d | func_8010E278 | 5 lines, score 25, 268 B | Same F298 family; retry2a/farmhits25 gains used junk locals/chained assignments. |
| st0e | func_8010645C | MATCH, 268 B | Only fEC through the +0xCC pointer; repeated reads/writes are one distinct field. F487 / farmhits23 / stagerule1. |
| st0e | func_80106898 | 2 lines, score 210, 168 B | Only +0xD6 through the sub-record, read twice; stagerule1/F534 and the 11-02 distinct-field ruling refuse that as two uses. |
| st1d | func_8010CF78 | 9 lines, score 247, 260/268 B | The missing write-only spills require the refused two-pointer frame array (sw29/sweep91/stagesingle4). No single original sibling was found that justifies the full gap. |
| st0e | func_8010714C | 75 lines, score 4176, 728/772 B | F272 / families4 / stagefam5 / stageasm8: dead frame/SVECTOR paths remain refused; no one sibling covering the entire gap was established. |

## Family boundaries

Promoted reaction family members outside the pool remain untouched: st09, st13 and st14
Stg_actor_reaction_begin. Variant family outside the pool: st09, st13 and st14 Stg_actor_variant_init.
The tools/families.py inventory has no exact family for func_8010D27C.

Unchanged families outside the pool: F164 st00:func_80107060, st09:func_8010A68C,
st13:func_8010C0DC, st14:func_801087E0, st1a:func_8010D124, st1d:func_80113788;
F298 st09:func_8010BED8 and st14:func_8010A02C; F487 st09:func_801161E0 and
st13:func_80103C20; F510 st09:func_80116104 and st13:func_80103B44; F534
st09:func_8011661C and st13:func_8010405C; F272 st03:func_801125F8,
st05:func_8012478C, st14:func_801115E0 and st1a:func_80120950.

The task report records the exact final review/test SHA and required check results.
