# m7-remb3 r1: Batch 3 ruling retries

Base: `fd940aed871b7c9061178765f8be87b915a8d6dd`, pinned lane4; no master merge.
Two promotions, two unchanged FUNCTIONAL misses, seven unchanged prerequisite
skips among eleven assigned rows. R137 belongs to lane3 and is excluded.
The remb2 review fixes were committed first: R178 and R038 are FUNCTIONAL again,
with restored guards, fixtures and registrations. Names stay; R038's human
comment is merged to four lines. See `docs/hard/hard-m7-remb2.md` for the refused forms.

## Measurement

Trials use each unit's normal compiler and -G setting through `gprobe.compile_c`,
only enabling the target NON_MATCHING body. The expected object, linked ELF and
original symbols resolve addresses. Figures are differing display lines / score,
then candidate/expected bytes; equal sizes are shown once. Scratch evidence in
`/tmp/remb3/` is not promotion proof. Both promotions have normal linked
`tools/diff.py` MATCH results and the whole-game byte-identity check.
Each candidate search stayed below 25 minutes; no permuter or farm job was run.

## Promotions

R132 `func_801131DC`, st1a/ground_actors, 644 B. Exact condition:
**“Replace the +15C/+15E whole-word scale store with the approved half-pair macro.
Model cursor record fields honestly where two distinct fields are used; no
address-only cursor.”** D14 typed pair allowance and 11-10 computed-word pair.
`STG_SET_SCALEZ_COLOUR(obj, 0x200, 0)` replaces the raw word; the following
f15E colour store remains. Complete `StgInit` already covers 0x14 bytes; its
last pad pair is split into the actual f12 byte and pad13 with no layout change.
Actual sb at 8011323C/8011341C proves f12; the function also uses real f02.
The dispatcher `func_8011318C` supplies `StgRec.f4E0[0x14]`. The matching
initializers 80114478/801144A0 and steppers 801144C8/80114610 use fields through
+11, inside this full extent; the local StgScriptCur is also 0x14 bytes.
The ABI stays `void (StgRec *, void *, void *)`, compatible with StgFnArgs.
A typed third parameter would match but disagrees with that ABI and was rejected.
A retained typed cursor local misses 26 / 900, 668/644 B; direct typed accesses
to both distinct fields match without an early address or address-only view.
Formlint: removing the u8 value cast changes one line; the comment records it.
The fixture and registration are removed; naming is a separate commit.

R189 `func_80100D84` (named `Stg_reset_linked_records` in its naming pass),
st1e/ending_scene, 220 B. Exact condition:
**“Asm stores the vector (0,-200,0) to sp+10/+12/+14; use a typed named vector
and comment citing these stores. This is an actual stored value, not an
unused-size gap.”** 11-11 Frame R2, no extra pad word or ABI change.
The six-byte aggregate has only s16 x/y/z: actual sh at 80100E40/44/48 writes
sp+14/+10/+12. The two equal zero components are assigned together, then y=-200.
No invented fourth component, unused gap or frame-size assumption is used.
Real StgScale x/y fields replace the old halfword casts; these and f15C are
individual halfword stores, so no whole-word pair macro is applicable.
Baseline: 23 / 512, 204/220 B. Three-halfword aggregate: 16 / 88, 220 B;
reuse of the address local for the fourth actual conversion: 3 / 18; assigning
the equal zero components together: MATCH. An unsigned aggregate gives 17 / 93;
a compound literal gives 29 / 1117, 236/220 B. Formlint requires x/y/z widths:
widening them changes 3/8/1 lines, recorded at the declaration. The fixture and
registrations are removed, followed by the independent naming pass.

## Unchanged FUNCTIONAL misses

| Row / function / unit | Ruling and exact condition | Evidence and remaining blocker |
| --- | --- | --- |
| R124 `Stg_actor_init`, st1a/ground_actors | 11-10 computed-word pair and three-field macros: “Replace raw zero words +358/+35C with real half-pairs, +368/+36C with real half+byte+byte macros; +378 is a computed whole-word pair. Preserve call and lookup order.” No address-only +348/+358 pointer; fields retain own uses. | Baseline and real-field macros alone: 24 / 1700, 292/300 B. Honest StgScale halfword stores: 18 / 1070, 288/300 B. Q2 one-use table byte consumed by shift before the potentially aliasing byte store: 10 / 250, 300 B; zero-store scheduling still differs. Q1 load/store order: 13 / 470, 304/300 B. No zero-constant computed-word shortcut or operand-order byte offset retained. |
| R065 `func_801115E0`, st14/boss_and_lake_group | 11-11 Frame R2: “Asm loads lh at actor+1E/+22/+26 and stores sh at sp+18/+1A/+1C. A named vector local may retain these live-value stores.” Three actual stores only, no invented frame gap. | Verified lh/sh pairs 80111738/44, 80111748/50, 80111754/5C after f56 update. Three s16 members copied from fixed-coordinate high halves: 58 / 3382, 752/772 B versus baseline 75 / 4176, 728/772 B. Unsigned members and s16 array give the same result. Frame still 0x38 versus expected 0x58; no fake 0x20-byte gap or fourth component added. |

## Unchanged prerequisite skips

Shared condition for these seven rows:
**“Approved +70..77 real-byte migration and named pair/quad macros replace the
old cross-field word accesses. Shared layout change is a predecessor, absent
on pinned master; no overlapping view.”** This lane still has s32 f70, u8 f74
and pad75[0x3]. The brief forbids merging master, and no predecessor is present;
header-dependent trials therefore do not start. f74 must remain u8.

| Row / function / unit | Additional conditions before any future trial |
| --- | --- |
| R131 `func_80111E44`, st1a/ground_actors | Existing scale macro stays; real +70 bytes and +74 quad migrate consistently. |
| R129 `func_8010FDE0`, st1a/ground_actors | Every raw site: real f64/f66 pair, +70/+74 quads, scale +15C/+15E pair. |
| R164 `func_80102E3C`, st1c/museum | Real f64/f66, rot.z/w, rot2.z/w pairs and +74 quad; no position/padding overlay. |
| R175 `func_8010ADCC`, st1d/gunner_and_patrol | Real +73 byte; matrix view needs full actual extent and multiple field uses; no MATRIX pad exemption. |
| R096 `func_801039B8`, st19/near_actors_and_gun_foes | Real saved/sub-record fields at +2C8/+2CC; no overlapping +70 word view; macros preserve actual word stores. |
| R098 `func_8010556C`, st19/near_actors_and_gun_foes | Real f64/f66, f31C/f31E, +70/+74 quads, real SVECTOR vz/pad pair; full shot-work field and callee extent. |
| R166 `func_80100720`, st1d/stage_entry_and_path_actor | Real +73 byte; other sub-area views need multiple actual field uses and full extent. |

A body audit against base confirms both misses and all seven skipped functions
are unchanged. R137 is outside this lane's scope. No refused remb2 form was
reused, and no new ruling question is needed for either committed promotion.

## Final evidence

The machine report `.team/m7-remb3-r1-report.md` records full commit IDs,
branchclash results, exact Tested SHA and all check results. No own farm test:
**farm test: lane tip, orchestrator**.
