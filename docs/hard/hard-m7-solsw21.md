# m7-solsw21 r1: FUNCTIONAL to MATCHING retries

Base `89ed4096a3799e4428f0490726b41e1be27de4b2`, branch `solsw21`, 2026-11-03.
Result: **0 promoted, 4 fresh misses, 30 without a fresh retry (34 measured and history-screened)**.
Every production file and existing fixture remains byte-for-byte unchanged from the base.
No compiler configuration, claims row, symbol name or test registration changed. No permuter,
farm suite or local pc-test was run. Conversion work stopped before the 22:25 cutoff.

Pool entry measurements use `tools/diff.py FUNC --unit UNIT --nonmatching` at configured settings.
Main `game_800155A4.c` and `game_8005ECE0.c` are -G0 cuts; `game_80063BA8.c` is -G32;
all overlays are -G0. Initial measurements required `make expected`; the sandbox rejects the
32-bit cc1 with Bad system call, so successful compilations ran outside that restriction.

Fresh probes compile only the selected FUNCTIONAL block as plain C in a scratch copy of its
translation unit, leaving other FUNCTIONAL blocks as assembly. This removes same-unit relocation
drift from unrelated FUNCTIONAL bodies. Normal scratch baseline figures below therefore differ
from the NON_MATCHING pool survey; both are reported, with no relocation-only gain claimed.

## Fresh misses (no source retained)

### st10 func_8010A584 (about 4 minutes)

Prior forms: `hard-m7-stagefam6.md`, `hard-m7-families15.md`, `hard-m7-famport1.md`,
`hard-m7-stageasm2.md` and `hard-m7-stageasm6.md`. The prior argument/table-index/store-order
and permuter forms were not replayed. New forms use the 11-01 typed-array cursor rule and
11-02 reuse of a fully consumed value: walk the actual texture-byte array by two bytes, or
reuse v after packing the first texture row and then advance that packed row by 0x1F00.

| Normal scratch form | Lines | Score | Built / expected bytes |
| --- | ---: | ---: | ---: |
| Unchanged baseline | 8 | 50 | 224 / 224 |
| Texture-array cursor | 14 | 760 | 212 / 224 |
| Reuse v for the packed texture row | 31 | 1240 | 220 / 224 |
| Cursor plus packed-row reuse | 33 | 1930 | 208 / 224 |

No match; preserve the original FUNCTIONAL body. `tools/families.py` identifies foreign copies
st06 `func_8011C0CC`, st0b `func_8010F3B8`, st17 `func_801105F8`, st19 `func_80109A38`.
None is in this pool, and none was touched.

### main func_80015DB4 (about 2 minutes)

Prior: `hard-m7-mainninth1.md`, `hard-m7-mainretry3.md`, `hard-m7-mainrule1.md`.
New form: name a pointer to the selected true 4096-word row, then pass its first and last
words to addPrims. The pointer has two real uses, is set after the final opaque call, and
uses the 10-26 typed-pointer rule without extending an address across a call.
Normal scratch baseline: 8 lines, score 250, 308 / 308 B. Row pointer: 35 lines,
score 530, 304 / 308 B. The baseline remains best; no source change.
No duplicate family was reported for this main function.

### main func_80016E90 (about 2 minutes)

Prior: `hard-m7-mainleast1.md`, `hard-m7-mainsecond1.md`, `hard-m7-mainold1.md`.
New forms: reuse the PS1 integer primitive cursor after the first bar, advancing it by 0x28;
and name const packet_words (5), quad_code (0x28), screen_width (0x140), set once where
the asm retains them across the calls. These use the 11-02 dead-value-reuse and named-constant
without-a-loop rulings. No pointer is advanced outside its object, no scalar declaration is
substituted for the shared array extern, and no compiler setting changes.
Normal baseline: 74 lines, score 3919, 328 / 324 B. Named constants tie it. Integer-cursor
reuse, alone or combined: 70 lines, score 3621, 332 / 324 B. The lower score enlarges the size
gap, so the existing FUNCTIONAL body remains. No duplicate family reported.

### st11 func_80106E04 (about 2 minutes)

Prior: `hard-m7-families3.md`, `hard-m7-famport3.md`, `hard-m7-famport4.md`.
New form: a layout-checked group view from +0x308, covering distinct current-angle (+0x328),
watched-word (+0x348), speed (+0x366), and target-angle (+0x368) fields. Both declaration-time
initialization and a separate assignment before the first watched-word load were measured.
Unlike famport4's same-field read/write pointer, this probes the 10-26 distinct-field D7 rule.
Normal baseline: 101 lines, score 4669, 492 / 456 B. Both group forms: 103 lines, score 4498,
508 / 456 B. Larger and still nonmatching; no type or source change retained.
Foreign family copies: st0a `func_8010B548`, st0c `func_801084C8`, st10 `func_801081EC`;
none is in the pool, and none was touched.

## Complete pool survey

Every row remains FUNCTIONAL. A zero score is a byte observation, not approval of its C form.
The four fresh misses are above; other rows were screened without replaying a logged form.

| File | Function | NON_MATCHING entry verdict | Prior / disposition |
| --- | --- | --- | --- |
| `src/main/game_8005ECE0.c` | `func_80060618` | 29 differing lines (score 358) | `hard-m7-mainbig5.md`: Nested START cases and shared tails already tried; the refused do/while boundary and register allocation remain. |
| `src/main/game_8005ECE0.c` | `func_80061A2C` | 111 differing lines, size 528 vs 548 bytes (score 7778) | `hard-m7-mainretry4.md`: Typed packet/vertex/advance variants already tried; folded packet addresses and frame differ. |
| `src/main/game_8005ECE0.c` | `func_80061C50` | 96 differing lines, size 412 vs 444 bytes (score 5235) | `hard-m7-mainsecond2.md`: Packet address folding and allocation remain; no fresh allowed form identified. |
| `src/main/game_8005ECE0.c` | `func_80061E0C` | 90 differing lines, size 552 vs 540 bytes (score 3661) | `hard-m7-mainrule1.md`: Packet/tag scheduling and the entry-pointer register remain; prior typed forms exhausted. |
| `src/main/game_8005ECE0.c` | `func_80062028` | 60 differing lines, size 252 vs 240 bytes (score 3495) | `hard-m7-mainold1.md`: Structured and goto loops plus constant-hoisting variants already logged. |
| `src/main/game_8005ECE0.c` | `func_80062118` | 59 differing lines, size 340 vs 356 bytes (score 1295) | `hard-m7-mainretry3.md`: Typed sprite, split number calls and initial-cursor variants already logged; cursor folding remains. |
| `src/main/game_8005ECE0.c` | `func_8006227C` | 53 differing lines, size 248 vs 236 bytes (score 4005) | `hard-m7-mainrule1.md`: Goto retry was tried; quotient and packet scheduling still differ. |
| `src/main/game_800155A4.c` | `func_80015DB4` | 18 differing lines (score 300) | `hard-m7-mainretry3.md`: Fresh typed row-pointer miss; details below. |
| `src/main/game_800155A4.c` | `func_80016E90` | 74 differing lines, size 328 vs 324 bytes (score 3919) | `hard-m7-mainleast1.md`: Fresh integer-cursor reuse and named-constant misses; details below. |
| `src/main/game_800155A4.c` | `func_800175D8` | 6 differing lines, size 8 vs 32 bytes (score 600) | `hard-m7-mainretry3.md`: Machine-state stack switch; native no-op. Matching needs register-pinning devices. |
| `src/main/game_800155A4.c` | `func_800175FC` | 4 differing lines, size 8 vs 24 bytes (score 400) | `hard-m7-mainretry3.md`: Machine-state stack restore; native no-op. Matching needs register-pinning devices. |
| `src/ovl/st11/npcs_and_shooters.c` | `func_80106558` | 27 differing lines, size 352 vs 316 bytes (score 2745) | `hard-m7-famport4.md`: Real flag-word copy retained; broad/named clears already tried, call scheduling remains. |
| `src/ovl/st11/npcs_and_shooters.c` | `func_80106964` | 142 differing lines, size 832 vs 716 bytes (score 9750) | `hard-m7-famport4.md`: Semantic scopes and vector-copy bridges already tried; no new call-setup form identified. |
| `src/ovl/st11/npcs_and_shooters.c` | `func_80106D00` | 16 differing lines, size 276 vs 260 bytes (score 1045) | `hard-m7-famport4.md`: Byte-reset loop versus two word clears; named-byte, memset and zero-image variants already tried. |
| `src/ovl/st11/npcs_and_shooters.c` | `func_80106E04` | 101 differing lines, size 492 vs 456 bytes (score 4669) | `hard-m7-famport4.md`: Fresh distinct-field pitch-group view miss; details below. |
| `src/ovl/st0a/shots_and_particles.c` | `func_80110AC4` | 164 differing lines, size 656 vs 668 bytes (score 11095) | `hard-m7-retry7b.md`: Shot-family movement/copy scheduling; no new permitted frame or early-load form identified. |
| `src/ovl/st0a/shots_and_particles.c` | `func_80110D60` | 110 differing lines (score 2340) | `hard-m7-retry7b.md`: Defined ring-vector packet path retained; stack/register and call scheduling remain. |
| `src/ovl/st0a/shots_and_particles.c` | `func_80112638` | 38 differing lines, size 220 vs 244 bytes (score 1605) | `hard-m7-devsweep1.md`: Former exact form requires position self-stores, refused D2. |
| `src/main/game_80063BA8.c` | `func_80063BC8` | 5 differing lines, size 100 vs 104 bytes (score 125) | `hard-m7-mainseventh1.md`: Only logged exact store indexes before the start of D_800987B1; UB remains refused. |
| `src/main/game_80063BA8.c` | `func_80063C30` | 31 differing lines (score 823) | `hard-m7-mainseventh1.md`: Only logged exact active-byte read indexes before D_800987B1; defined record views already tried. |
| `src/ovl/st03/text_801048E0.c` | `func_8010641C` | 39 differing lines, size 276 vs 236 bytes (score 2545) | `hard-m7-retry7c.md`: Exact form holds a one-field tail pointer across a call; no second honest use identified. |
| `src/ovl/st03/text_801048E0.c` | `func_80108EC0` | 42 differing lines, size 540 vs 552 bytes (score 739) | `hard-m7-retry7c.md`: One-use countdown-table address survives calls; explicit 11-03 ruling still refuses it. |
| `src/ovl/st05/near_actors.c` | `func_8010CE38` | MATCH | `hard-m7-retry4a.md`: Zero still contains the one-field saved tail pointer; casted helper pass does not satisfy the typed-pass ruling. |
| `src/ovl/st05/near_actors.c` | `func_8010E73C` | 38 differing lines, size 540 vs 552 bytes (score 704) | `hard-m7-retry4a.md`: One-use wait-table pointer survives rand; no-call address exception does not apply. |
| `src/ovl/st09/kind_actors.c` | `func_801088B0` | 6 differing lines (score 130) | `hard-m7-stagerule1.md`: Scalar D_80098844 form remains explicitly refused; moving the table load across clears is not reopened. |
| `src/ovl/st09/kind_actors.c` | `func_80109C94` | MATCH | `hard-m7-devsweep2.md`: Zero still holds the address of local origin early for one later call; D7 remains refused. |
| `src/ovl/st10/walker_and_shots.c` | `Stg_intro_step` | 50 differing lines, size 440 vs 472 bytes (score 1073) | `hard-m7-stagefam5.md`: Exact form needs an always-zero turn local; named-constant ruling does not authorize zero arithmetic. |
| `src/ovl/st10/walker_and_shots.c` | `func_8010A584` | 12 differing lines (score 70) | `hard-m7-stagefam6.md`: Fresh texture cursor and dead UV-value reuse miss; details below. |
| `src/ovl/st1d/interactive_object.c` | `func_80113238` | 3 differing lines (score 15) | `hard-m7-retry1a.md`: Near-zero includes relocation noise; exact body still carries next-state across unrelated flag stores, refused 11-02. |
| `src/ovl/st1d/interactive_object.c` | `func_80113788` | 21 differing lines, size 344 vs 352 bytes (score 693) | `hard-m7-stageasm52.md`: Exact form holds a single-use +0x308 address across calls; no second field use in this body. |
| `src/ovl/st00/text_80118B1C.c` | `func_8011917C` | 27 differing lines, size 528 vs 540 bytes (score 1240) | `hard-m7-stagesingle1.md`: Defined union word/byte packet retained; outer-loop/address scheduling already searched. |
| `src/ovl/st05/paprika_and_talkers.c` | `func_801188C0` | 24 differing lines, size 788 vs 784 bytes (score 1500) | `hard-m7-stagesingle1.md`: Count arms and case-0 ordering already tried; table-load, shifts and scheduling remain. |
| `src/ovl/st0e/text.c` | `func_80100BAC` | MATCH | `hard-m7-stagefam7.md`: Zero still holds rec+0x500 across two calls for one typed pass; D7 remains refused. |
| `src/ovl/st1b/walker_talk_actor.c` | `Stg_intro_step` | 50 differing lines, size 440 vs 472 bytes (score 1073) | `hard-m7-retry10b.md`: Always-zero s16 turn local is arithmetic noise, explicitly outside named-constant ruling. |

## Questions

None. No uncertain form was promoted. Existing explicit refusals remain in force.
