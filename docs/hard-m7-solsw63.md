# m7-solsw63 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`; branch `solsw63`.
Result: **0 promoted / 3 fresh misses / 13 without a fresh source form**.
All 16 pool functions were measured and history-screened; all remain FUNCTIONAL.
No production source, header, fixture, symbol, compiler setting or claims row changed.
No permuter, farm test or local PC test ran. Conversion work ended at approximately
01:37 PST on 2026-11-04, before the 03:35 cutoff. Times are approximate active
attention; the shared setup and survey took about four minutes.

## Measurement method

Generated missing expected objects with `make expected`. The entry survey used
`tools/diff.py FUNC --unit UNIT --nonmatching`, at the configured overlay
**-G0 / -O2** settings. Initial setup attempts used an incorrect unit suffix,
then lacked expected objects; sandboxed compiler calls subsequently failed with
MASPSX `FileNotFoundError: '-G0'`. Only successful measurements outside that
sandbox are reported as scores. No compiler flags were changed. The named
main-only D1 approvals do not apply: neither main function belongs to this pool.

Fresh trials used scratch translation units with only the selected function's
existing NON_MATCHING branch enabled. Other FUNCTIONAL bodies retained their ASM
side. Each object used `gprobe.compile_c` with `m2ctx.unit_compiler`, and
`diff.diff_function` compared it by symbol name with the expected object. Each
trial has its own baseline in that same mode. These scratch figures are separate
from the address-resolved entry survey; relocation-display changes between modes
are not improvements. Repository source files were never edited for these probes.

## Priority screen

The three priority functions were inspected first, including their original asm
and the relevant earlier hard-log entries. None has a newly permitted form:

- st0d `func_80108040`: `hard-m7-retry6a.md`, `hard-m7-famport4.md`,
  `hard-m7-solsw11.md`, and prior `hard-m7-solsw43.md`. The camera argument bridge
  remains far off. Original case 0 writes three camera words; a fourth word is
  unspecified. Reading an unset C local or using PS1_RESIDUE to seek a match is
  not a defined-C promotion. The unrelated st08 function at this address is not
  an exact-family copy. No new source trial.
- st0d `func_8010B29C`: the same retry/famport/solsw11 logs and prior solsw43.
  The packet constructor has extensive previous scheduling searches. The original
  transfers a vector word containing an unset stack halfword; the FUNCTIONAL
  helper defines the upper half of packet word 4 as zero. No unset-local retry.
- st0d `func_8010B6E8`: `hard-m7-families11.md`, `hard-m7-retry6a.md`,
  `hard-m7-famport4.md`, solsw11 and prior solsw43. Original packet word 4 also
  contains the unset vector-pad halfword. The existing zero-upper-half
  implementation stays FUNCTIONAL; no UB or residue workaround was tried.

## Fresh misses, closest eligible forms first

### st05 func_80110214

Prior: `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md`, and prior
`hard-m7-solsw20.md` / `hard-m7-solsw42.md`. The previous plain/typed countdown
and consumed-angle reuse forms were not repeated. Fresh form: remove the
cancelling pointer increment/decrement, remove the shared `count` label, and
spell the entire timer-store/zero-test/state-advance tail in both case 1 and
case 3. This is complete-arm duplication under the 2026-11-02 ruling; it adds
no artificial pointer use or carried timer load across the angle store.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original, still contains D2 | 0 | 0 | 304 / 304 |
| Complete countdown paths, D2 pair removed | 15 | 1295 | 304 / 304 |

Unchanged FUNCTIONAL; about one focused minute. The old zero is not an eligible
promotion. No candidate source or fixture change retained.

### st0e func_80106380

Prior: `hard-m7-stagefam2.md`, `hard-m7-functd7.md`,
`hard-m7-farmhits23.md`, `hard-m7-families6.md` / `7.md`,
`hard-m7-stagerule1.md` F510, and prior `hard-m7-solsw11.md` /
`hard-m7-solsw16.md`. The earlier extended LaunchBlock view, whose sub-record
boundary was unresolved, was not repeated. Fresh form: remove the saved
+0xCC pointer, address the +0xD4 halfword at its use, and duplicate the entire
launch-store/movement/state-update tail into both complete facing-result arms.
The existing calls and per-arm stores keep their order (11-02 arm duplication).

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original, still contains D7 | 0 | 0 | 220 / 220 |
| Complete launch arms, direct +0xD4 store | 37 | 2390 | 252 / 220 |

Unchanged FUNCTIONAL; about one focused minute. No fake sub-record or extra
field access was introduced; the old one-field pointer is not a promotion.

### st1a func_80116874

Prior: `hard-m7-stagefam2.md`, `hard-m7-stagerule1.md` F786,
`hard-m7-stageasm18.md` / `42.md` / `49.md` / `52.md`, and prior
`hard-m7-solsw4.md` / `hard-m7-solsw48.md`. The earlier complete-arm result-store
and pointer-at-call forms alone were not repeated. Fresh form: one `s32 hit`
first holds the loaded f0C condition, then is reassigned to 1 or to
func_8003648C's result, then is stored at +0x4F0. The prior condition value is
fully consumed before reassignment (2026-11-02 consumed-local reuse ruling).
The +0x4E0 address is computed only as the call argument after func_801169B0.
No early address survives that call; no conflicting callee prototype is added.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original | 20 | 1229 | 304 / 316 |
| Reuse fully consumed condition local for result | 19 | 774 | 304 / 316 |

Unchanged FUNCTIONAL; about one focused minute. A smaller scratch score is not
MATCHING; the candidate remains 12 bytes short. No partial improvement retained.

## Complete entry survey and remaining blockers

Zero means the measured guarded body, not approval of its form. Untried means
measured and history-screened with no new source-form trial. The unchanged source
revision for every row is the full base SHA above. Minutes exclude shared setup.

| Unit | Function | Lines / score | C / target B | Outcome; active minutes | Remaining issue / prior evidence |
| --- | --- | ---: | ---: | --- | --- |
| st0d | func_80108040 | 200 / 12790 | 1000 / 1064 | untried; 1 | Camera argument/vector bridges and unset fourth word; priority screen above. |
| st0d | func_8010B29C | 128 / 11020 | 560 / 620 | untried; 1 | Packet/vector construction and unset pad; priority screen above. |
| st0d | func_8010B6E8 | 82 / 5052 | 644 / 660 | untried; 1 | Unset vector pad; priority screen above. |
| st0e | func_801019DC | 0 / 0 | 352 / 352 | untried; <1 | +0x308 address held for the single +0x30C store. D7; stagefam1/stagerule1 F164 and solsw11. Loads-only ruling does not allow address arithmetic. |
| st0e | Stg_actor_variant_init | 0 / 0 | 408 / 408 | untried; <1 | Single-use +0x348 address, descriptor carry; stagefam1 r2 rejects VariantBlock. Prior solsw50 says the earlier solsw16 rerouted-field form was reverted; no replay. |
| st0e | func_80103710 | 0 / 0 | 268 / 268 | untried; <1 | +0x348 pointer serves only f382; repeated access to one field is not two distinct fields. stagefam1/functd7/stagerule1 F298, solsw11. |
| st0e | Stg_actor_reaction_begin | 0 / 0 | 180 / 180 | untried; <1 | Single-use reaction address; stagefam1 r2 rejects ActorBlock. Prior solsw16's heading/hold tail and solsw47 screen already cover that form; no repeat. |
| st0e | func_80106380 | 0 / 0 | 220 / 220 | fresh miss; 1 | D7; new complete-arm trial above. |
| st0e | func_8010645C | 0 / 0 | 268 / 268 | untried; <1 | +0xCC pointer serves only fEC; repeated flag updates are one distinct field. stagefam2/devsweep2/stagerule1 F487, solsw11. |
| st0e | func_80106898 | 2 / 210 | 168 / 168 | untried; <1 | Missing +0xCC setup and load base require the same-field pointer. stagerule1 F534, solsw11/16/48: no new second field use. Earlier inverted complete-arm trial was not replayed. |
| st06 | func_8010DD70 | 0 / 0 | 280 / 280 | untried; <1 | Overlapping word/halfword stores at +0x15C. devsweep2/repromote2/stagerule1 F367 and prior solsw36/48: the independent-store ruling does not cover overlapping bytes. |
| st06 | func_8010E234 | 0 / 0 | 280 / 280 | untried; <1 | Same F367 overlapping-store device; no comment-only promotion. |
| st1a | func_80116874 | 21 / 1234 | 304 / 316 | fresh miss; 1 | New consumed-condition-local probe above. |
| st1a | func_80116C10 | 1 / 5 | 248 / 248 | untried; <1 | +0x4E0 pointer serves only +0x4F4. The displayed jump relocation is not the semantic issue. stagefam1/stagerule1 F822, stageasm42/52, prior solsw48 already tried a direct early-exit form. |
| st05 | func_80110214 | 0 / 0 | 304 / 304 | fresh miss; 1 | D2; new complete-countdown-path trial above. |
| st1d | Stg_actor_reaction_begin_alt | 0 / 0 | 180 / 180 | untried; <1 | Same reaction-family D7; prior solsw16/42 already measured the exact typed heading/hold form. |

## Exact-assembly family boundaries

Fresh `tools/families.py --json` inventory, keyed by unit and function.
No family was promoted or ported. All copies outside the pool were untouched.

| Size B | Pool members | Other copies |
| ---: | --- | --- |
| 352 | st0e:Stg_interactive_object_talk | st00:Stg_interactive_object_talk, st09:Stg_interactive_object_talk, st13:Stg_interactive_object_talk, st14:Stg_interactive_object_talk, st1a:Stg_interactive_object_talk, st1d:Stg_interactive_object_talk |
| 180 | st0e:Stg_actor_reaction_begin, st1d:Stg_actor_reaction_begin_alt | st09:Stg_actor_reaction_begin, st13:Stg_actor_reaction_begin, st14:Stg_actor_reaction_begin, st1d:Stg_actor_reaction_begin |
| 408 | st0e:Stg_actor_variant_init | st09:Stg_actor_variant_init, st13:Stg_actor_variant_init, st14:Stg_actor_variant_init, st1d:Stg_actor_variant_init |
| 268 | st0e:func_80103710 | st09:func_8010BED8, st14:func_8010A02C, st1d:func_8010965C, st1d:func_8010E278 |
| 280 | st06:func_8010DD70, st06:func_8010E234 | st06:func_8010C0F4, st06:func_80112F34 |
| 268 | st0e:func_8010645C | st09:func_801161E0, st13:func_80103C20 |
| 220 | st0e:func_80106380 | st09:func_80116104, st13:func_80103B44 |
| 168 | st0e:func_80106898 | st09:func_8011661C, st13:func_8010405C |
| 660 | st0d:func_8010B6E8 | st0b:func_80115BCC |
| 620 | st0d:func_8010B29C | st0b:func_80115780 |
| 316 | st1a:func_80116874 | st13:func_80100CA0 |
| 248 | st1a:func_80116C10 | st13:func_8010103C |

The other two pool functions have no exact-assembly family in this inventory.
No new ruling question, naming pass, names-table row or functest retirement is
due: no function finished at a new tier. Existing fixtures remain unchanged.
The task report records final required checks, review range and exact tested SHA.
