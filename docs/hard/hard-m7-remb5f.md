# m7-remb5f r1: remstudy B1/B2 stage retries

2026-11-11, farmhits; BASE `b9fb81049004a20422e19cc5e342723d00c85b22`.
No master merge, push or shared-header change. The remb1f/remb4f reports were
read first. Four promotions (1,324 bytes), two merge misses and six skips.
Farm test: lane tip, orchestrator; no farm TEST or permuter submitted here.

## Assigned rows

All pre-edit branchclash runs passed; the promoted functions and their naming
commits also passed branchclash. No game-source conflict or revert was needed.
Only each assigned function's section was changed in the shared C files.
Fresh baselines used `tools/diff.py --nonmatching` after `make expected`;
guarded baseline or scratch MATCH does not imply an admissible promotion.

| ID | Unit / original function | Ruling and exact condition | Result |
|---|---|---|---|
| 113 | st08/text_80102498 / func_801055A4 | WIDESTORE; real +70..77 byte layout H0 required before pair/quad macros | Skipped: current StgRec still has s32 f70 and pad75[3]. Original retained. |
| 115 | st08/text_80102498 / Stg_init_inward_slide | WIDESTORE; H0 plus honest multi-field StgInward348 | Skipped: H0 not landed; original retained. |
| 29 | st03/text_801048E0 / func_8010641C | D7 R2: real member's own StgSub type, initialized once at declaration; one flags RMW after one call; saved s1 addiu at 8010643C precedes jal at 801064B0 | Promoted, 236 B linked MATCH; named Stg_turn_relative_to_player. Direct coordinate arguments replace vector copies. |
| 43 | st04/text_801094D8 / func_8010967C | Computed pair over real aligned adjacent same-base child f44/f46, PS1_A(parent); actual pos.z/w identity start. Carry Q1: allocator result may alias parent, asm f00 read precedes independent child f03 store | Promoted, 216 B linked MATCH. Direct read-first assignments retained; shared fixtures keep st08/st10/st19. |
| 46 | st05/hoppers_and_offset_actors / func_8010B438 | READPAIR Q31 over real sub.f2/cnt, but brief R2 permits one intervening call | Skipped: actual pointer spans turn, move, hit and ground calls (four). Existing guarded MATCH is insufficient. Original FUNCTIONAL retained. |
| 86 | st06/text_80107B94 / func_80108F6C | Same READPAIR/R2 boundary as ID46 | Skipped: four intervening calls; original FUNCTIONAL retained (baseline 3 differing lines, score 15). |
| 50 | st05/talk_npcs / func_80111CEC | Named pair/quad macros: real adjacent aligned same-base fields; child +0C..0F are separately used real bytes; preserve honest St05Rec328 and St05P8 extents | Promoted, 660 B linked MATCH. +15C uses the approved scale/colour macro; actual eight-byte copies retained. Each child quad snapshots its base separately, preserving the link reload between stores and avoiding repeated PC base evaluation. |
| 32 | st03/text_8010B444 / func_8010B6D0 | WIDESTORE; +74 word requires H0 real bytes | Skipped: H0 not landed; original retained. |
| 116 | st08/text_80102498 / func_8010683C | Named real sub.flags/f2/cnt triple and sub.f4/f6, f350/f352, f354.x/y pairs; same base, aligned and adjacent; no MATRIX padding or +364 whole copy | Promoted, 212 B linked MATCH. Other stores/calls and signed ground-height narrowing retained. |
| 118 | st08/text_801077AC / Stg_init_animated_object | WIDESTORE; +70/+74 word uses need H0 | Skipped: H0 not landed; original retained. |
| 90 | st06/text_8011335C / func_80113DE4 | MERGEFRAME: merge contiguous units only without boundary alignment padding, then one whole same-file sibling gap at sp+16..31 | Miss: original text boundary contiguous, but configured merged compilation inserts four rodata alignment bytes. Original FUNCTIONAL retained. |
| 91 | st06/text_80113EA0 / func_801141EC | Same measured MERGEFRAME prerequisite as ID90 | Same merge miss; original source/config/fixture retained. |

## Frame measurement and rejected merge

Expected object text extents are `0x8011335C + 0xB44 = 0x80113EA0`
and `0x80113EA0 + 0x408 = 0x801142A8`. Both 188-byte initializers use
40-byte frames, save s0/ra at sp+32/36 and share the entire sp+16..31 local
gap; they are parallel initialization siblings, not unrelated frame donors.
The proposed unsigned ground-height shift and named real-field pair stores
each matched in separate scratch compiles. That does not satisfy the same-file
condition while the units remain separate.

A combined-source compile with the unchanged configured pipeline has text size
`0xF4C`, exactly the two original text sizes, but rodata `0x2C` instead of
`0x14 + 0x14 = 0x28`. The relocation offsets prove the second jump table starts
at `0x18`, not `0x14`; its alignment inserts four bytes. The original objects
have rodata alignment 8 and link at SUBALIGN(4). No unapproved alignment flag,
inline assembly, section workaround or source/config merge was retained.
There is no legal near-miss seed for the permitted permuter, so none ran.

Note: `/tmp/m7-remb5f-r1/frame-evidence.json`, `merged-trial.c`,
`merged-trial.o`, `merge-trial.log`, `merged-rodata-relocs.log` and
`frame-result.txt`. The second scratch diff contains unresolved cross-unit
absolute-symbol decoration; it is not claimed as a normal linked result.

## Ruling questions and search boundary

1. May the real-member R2 address survive four calls for ID46/86? The brief
   explicitly limits it to one. Q31 supplies the real f2/cnt read, but the
   study's claimed flags use is absent from these actual bodies. Without an
   extension they remain FUNCTIONAL, regardless of the guarded baseline score.
2. Is a specific rodata-alignment change authorized for the st06 merge? The
   measured original text boundary is contiguous, but the normal compiler adds
   four internal jump-table bytes after merging. No additional setting is
   authorized by this task, so both rows remain FUNCTIONAL.

No refused remb1f/remb4f form, synthetic frame family, protected function or
foreign lane section was edited. The eight non-H0 baselines and six scratch
real-field trials are recorded in `baselines.json` and `results.json` under
`/tmp/m7-remb5f-r1/`. Scratch files are outside the repository. Initial sandbox
MASPSX failures were retried with the unchanged authorized compiler path and
were not counted as source results. An overlapping configure check briefly
made a Ninja expected target unavailable; the final sequential checks replace
that infrastructure failure. A measured formlint cleanup removes two unnecessary
u16 casts in the turn step; the signed-halfword zero test remains with its measured
reason. A misplaced comment from that cleanup was moved back into the assigned
function, restoring the unrelated initializer exactly. The naming-only chase-call
extent annotation at sub+0x24..0x33 documents the unchanged sixteen-byte helper
contract.
