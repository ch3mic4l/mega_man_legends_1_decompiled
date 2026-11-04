# m7-retry7d r1: st0b/st04 retries

Base: `fc9cc38917d72e006f6249f1623fd00a0c42ae69`. The actual pool is 15 functions: 13 in st0b `text_8010A110.c` and two in st04 `text_801061D8.c` (the brief estimated 12 in st0b). No master merge, compiler-setting change or protected-function edit. Five new MATCHING functions; ten remain unchanged FUNCTIONAL. The existing free st0e packet-dispatch match also received the same honest source-field view.

Figures below are differing lines / score / built-to-target bytes from fresh `tools/diff.py --nonmatching` baselines. A zero baseline for a device body does not make it an admissible match. Final matches were verified in the normal linked build by `make check`; scratch relocation spelling differences were not treated as real instruction differences.

## Pool results

| Unit/function | Baseline | Final result and ruling or blocker |
|---|---|---|
| st0b `func_8010AB6C` | 0 / 0 / 164-to-164 | MATCHING, 164 B. Replace the carried fE load with its actual packet-field store; independent stores may follow in the 11-01 order. Unsigned color subtraction preserves wrapping without signed overflow. |
| st0b `func_8010AC10` | 0 / 0 / 208-to-208 | MATCHING, 208 B. Same direct fE store and defined subtraction; lifetime-table indexing retained. |
| st0b `func_8010ACE0` | 0 / 0 / 228-to-228 | MATCHING, 228 B. Same form, within the original phase gate. |
| st0b `func_8010F3B8` | 8 / 50 / 224-to-224 | Unchanged FUNCTIONAL. Earlier family/permuter work already measured the register-allocation problem and a refused cancelling index update; the new rulings do not open that device. |
| st0b `func_801102A4` | 172 / 12825 / 688-to-668 | Unchanged FUNCTIONAL. Previous typed-row/counter and packing trials in stageasm logs did not resolve the extent/register differences. No newly allowed form identified. |
| st0b `func_80110540` | 175 / 12246 / 712-to-764 | Unchanged FUNCTIONAL. Same previously measured row/counter family obstruction; no logged form replayed. |
| st0b `func_80111558` | 0 / 0 / 244-to-244 | Unchanged FUNCTIONAL. Exact device body copies a word back to itself. Redundant stores remain refused (D2); byte identity alone is insufficient. |
| st0b `func_80111E90` | 25 / 563 / 364-to-372 | Unchanged FUNCTIONAL. Earlier stagesingle2 work exposes outgoing-stack argument/ABI differences around `Stg_rowtab_create`; no invented extra arguments or signature change. |
| st0b `func_80113324` | 20 / 555 / 236-to-236 | MATCHING, 236 B. The 11-01/11-02 independent load/store and expression-order rules allow copying xy1 before the UV store and placing the constant size store last. Genuine five-element source array retained; existing fixture retained. |
| st0b `func_80114E5C` | 1 / 5 / 192-to-192 | MATCHING, 192 B. Independent packet stores use the 11-01 order; the 11-03 honest-word-field rule replaces casts over narrow fields with an actual `u32 f38` field. |
| st0b `func_80115068` | 72 / 2982 / 540-to-520 | Unchanged FUNCTIONAL. Prior typed-row form retains a 0x50 versus 0x48 frame difference. No one original sibling covering the whole gap was established, so the 11-03 frame exception was not invoked. |
| st0b `func_80115780` | 145 / 11325 / 408-to-620 | Unchanged FUNCTIONAL. Prior stagefam3 work: original copies an uninitialized vector pad word; defined initialization cannot reproduce arbitrary incoming bits. No UB-based promotion. |
| st0b `func_80115BCC` | 118 / 10669 / 484-to-660 | Unchanged FUNCTIONAL. Same vector-pad problem; no new ruling removes the defined-C requirement. |
| st04 `func_801061D8` | 0 / 0 / 912-to-912 | Unchanged FUNCTIONAL. Existing exact form needs an early carried step and unused 16-byte frame pad. Fresh direct-store probes miss; no one original sibling covering that entire gap was established. |
| st04 `func_80107264` | 71 / 2559 / 740-to-744 | Unchanged FUNCTIONAL. Prior camera/player flag-state-machine scheduling trials remain misses. The 11-03 reused word-mask-local ruling does not describe this byte-flag problem. |

Prior entries consulted include `hard-m7-devsweep2.md` (spark/effect devices and self-store), `hard-m7-stageasm44.md`, `hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle1.md`, `hard-m7-stagesingle2.md`, `hard-m7-stageasm2.md`, `hard-m7-stagefam3.md` and `hard-m7-stagefam6.md`. The old near-miss forms were screened against the new rulings rather than rerun unchanged.

## New measurements and retained forms

- All three spark direct-fE-store forms measured 0 lines / score 0, including with `(u32)color` before subtraction. Their `s32, s32` handler ABI is unchanged. The unnecessary carry temporary and its scheduling justification are gone. Narrow f8 casts have the measured formlint comments (removing each gives one differing line at unchanged size).
- The packet-dispatch source view names every accessed field at its real width: byte f03/f08, words f18/f1C/f20/f34/f38/f3C, halfword f24. `PS1_LAYOUT(StgFxPacket, 0x40)` bounds this partial view of the 0x48-byte effect record. Both original `ObjHdr *` entry signatures and their table-specific call signatures remain. The scratch score 1 / 5 was a relocation spelling difference; the normal rebuilt images match. Removing the packed low-half mask gives two differing lines and 188 rather than 192 B, recorded in the source comment.
- st04 direct next-step store, retaining the old gap: 7 lines / score 235; removing the gap as well: 17 / 373. Both discarded. An unrelated same-unit function with outgoing stack arguments is not evidence of a shared reusable local, so it was not offered as the required sibling.
- Five-quad writer: moving only xy1 before UV measured 14 / 335; moving only the size store measured 15 / 465; both measured 9 / 245. Reassociating the UV OR expressions in that new store order reached relocation-only 4 / 20. A containing-struct array spelling then changed an `addu` operand order and failed `make check`; it was discarded before commit. The retained pointer-to-`StgQuadSources` form declares a real array of five two-word entries, with `PS1_LAYOUT` for both entry and array. It passes normal `make check` and formlint without a carry temporary, cancelling expression or scalar-to-array cast. No scratch source was committed.

The five-quad assembly-derived fixture remains registered and unchanged; no shared fixture registry or configuration file was edited. The formerly byte-identical device bodies need no new FUNCTIONAL fixtures for their byte-identical MATCHING promotions. All promoted functions and the existing free packet copy received short behavior comments and readable locals in subsequent `[sym]` commits; unknown actor, primitive, field and table identities retain their address/offset names. Reversing the scoped local renames gives identical executable tokens for each naming pass.

## Family and ownership handling

Foreign ownership was recomputed from `git diff --name-only master...BRANCH -- src` for decomp, lane3, lane6, farmhits and swfix before each commit. Only st0b `text_8010A110.c` and st0e `text_80109094.c` changed.

The admitted 192-byte packet form was ported to every free family copy: st0b `func_80114E5C` (promotion) and st0e `func_8010D7EC` (existing MATCHING, still 192 B). No other family copy was found for that pair.

Spark family copies are all busy and were left untouched:

| Primary | Busy copies (overlay/function/file) |
|---|---|
| `func_8010AB6C` | st0a `func_801091F0` / `text_80108794.c`; st0d `func_80109324` / `text_80104C9C.c`; st17 `func_801028D0` / `text_80101E74.c`, `func_80106848` / `text_80105A0C.c` |
| `func_8010AC10` | st0a `func_80109294` / `text_80108794.c`; st0d `func_801093C8` / `text_80104C9C.c`; st17 `func_80102974` / `text_80101E74.c`, `func_801068EC` and `func_80106AA0` / `text_80105A0C.c` |
| `func_8010ACE0` | st0a `func_80109364` / `text_80108794.c`; st0d `func_80109498` / `text_80104C9C.c`; st17 `func_80102A44` / `text_80101E74.c` |

No byte-identical family copy was found for `func_80113324`. For unchanged functions no unproven form was ported: F3B8 has free st06/st10 and busy st17/st19 copies; 102A4/10540 have free st0a and busy st17/st19 copies; 11558 has free st00/st05/st06/st09/st0a/st13/st14/shl05 copies; 11E90 has free st0d `text.c`; 15068 has free st0e `func_8010D9F8` in `text_80109094.c` (distinct from the prohibited st13/st14 symbols); 15780/15BCC have busy st0d copies. Family discovery did not authorize changes to those unchanged functions.

No farm permuter was launched: the new admissible forms matched directly; the old near miss was already searched (F3B8, job `y8ikh9nj`, 301,417 iterations, best reported score 40 with a refused cancelling update). Repeating that device search would not answer a new ruling. No new ruling question remains; the unmatched frame gaps require actual single-sibling evidence, and the undefined-pad/self-store cases remain explicitly refused.

Final exact-SHA local check lines, normal/sanitizer farm job and verdict are recorded in `.team/m7-retry7d-report.md`; they are not inferred from a scratch score or a prior lane job.
