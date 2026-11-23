# m7-solsw3 r1: FUNCTIONAL to MATCHING retries

Base: `a945233aad0779534440ffa7ab14b4fd7b55d6a1`. No compiler settings, claims, foreign source files, farm jobs or PC test suites changed.
All 51 pool members were measured with their configured compiler using `tools/diff.py FUNC --nonmatching --unit UNIT`.
The main file stays -G32; overlays stay -G0. No permuter was used.

One function is retained MATCHING; five other functions received candidate compilations and remain byte-for-byte unchanged from the base.
The other 45 were scored and screened without a fresh source-form trial. Their scores are census results, not fresh conversion attempts.
Baseline zeroes can still contain refused devices. Local jumps in whole-unit NON_MATCHING measurements can also differ when preceding bodies change size.
Final promotion decisions used the actual PS1 compilation context and a full byte-identity build.

## Retained promotion

`st1a St1a_foe_apply_hit_damage`: `b4feed3cf`, threshold cleanup `8a1061029`, naming `6fafba051` / `cd815070b`.
The pad fill is initialized once at its declaration in the fill block. The original holds 0x7FFF in its own register ahead of the loop.
The 11-01 named-constant ruling permits non-const when const changes the match and its meaning is explained.
Actual PS1 context: non-const MATCH; const 6 lines / score 95, both 868 B. Whole-unit NON_MATCHING baseline was 7 lines / score 35.
Optional threshold casts were removed per formlint. The required fA reload and signed comparison have measured comments.
There is no family copy and no existing func_8011C260 fixture; original-byte identity remains the equivalence evidence.

## Misses and questions

| Function | New forms measured | Best new result | Disposition |
|---|---|---|---|
| st05 `func_8011CC64` | Typed +0x440 tail with separate flags and radius fields; reused cosine/address local has disjoint lifetimes | MATCH in actual PS1 context, 440 B, but still copies an unwritten halfword | Original FUNCTIONAL body restored exactly. See question below. |
| st06 `func_80117BF0` | Typed flags/timer/child/count tail; direct count increment before the state transition, then after it | After state: 7 lines / 235, 516/516 B; before state: 16 / 835, 516/516 B | Original body unchanged. Matching preload still carries a read across unrelated stores, which remains refused. No preload variant was retained. |
| st06 `func_8011C0CC` | Typed byte-array cursor over the UV table, advanced by two | 14 lines / 760, 212/224 B | Original body unchanged. No cancelling index operations or new helper. |
| st19 `func_8010720C` | Typed countdown/phase/start-flag tail; signed countdown plus an eight-byte frame slot; disjoint count/index reuse | Signed/frame: 27 lines / 469, 428/440 B. Typed unsigned: 31 / 759, 424/440 B; reuse: 30 / 754, 424/440 B | Original body unchanged. Frame evidence: original sibling `St19_fire_muzzle` alone writes sp+0x10 and sp+0x14 (both words), covering the entire sp+0x10..0x17 gap. Repeated index scaling and scheduling still differ. |
| st08 `func_80105F1C` | Existing `StgSubHit` pointer used for hits and passed without a cast to its typed callee | 8 lines / 335, 416/420 B | Original body unchanged. New typed-pass eligibility does not close the argument-register and missing-instruction gap. No alias pointer was added. |

Question: does the existing `PS1_RESIDUE(position.w)` policy permit `func_8011CC64` to be MATCHING when the PS1 arm leaves that halfword unwritten and a whole position copy consumes it?
The typed tail removes the old one-field pointer issue, and the 11-02 disjoint-local-reuse ruling covers cosine then address.
The unwritten-halfword form is not clearly covered by the current plain-C rulings, so it is not retained MATCHING.
Provisional commits `7f29c16d2` and `ef7426718` were superseded by `71a5ccdd4`; no history was reset or rewritten.
Its existing assembly-derived fixture and source are unchanged in the final range.

Family boundary: the promoted function and the radial, spawn-state and bouncing-handler probes have no exact copies in the family census.
The UV packet family also has st0b `func_8010F3B8`, st10 `func_8010A584`, st17 `func_801105F8`, st19 `func_80109A38` outside the pool; none was edited.
The idle-effect probe has no exact family copy. No miss was ported.

## Full pool census

These are baseline comparisons, including any historical devices. A scored-only row is not a new form trial.

| Unit/function | Lines | Score | Size, when different | This pass |
|---|---:|---:|---|---|
| st00 `func_80105DEC` | 0 | 0 | same | unchanged; scored only |
| st02 `func_80105AB8` | 0 | 0 | same | unchanged; scored only |
| st05 `func_80122764` | 0 | 0 | same | unchanged; scored only |
| st06 `func_8010DD70` | 0 | 0 | same | unchanged; scored only |
| st06 `func_8010E234` | 0 | 0 | same | unchanged; scored only |
| st06 `func_80117BF0` | 0 | 0 | same | unchanged; new trial |
| st06 `func_8011DEA8` | 0 | 0 | same | unchanged; scored only |
| st14 `func_8010E03C` | 0 | 0 | same | unchanged; scored only |
| st14 `func_8010E0B0` | 0 | 0 | same | unchanged; scored only |
| st14 `func_801107AC` | 0 | 0 | same | unchanged; scored only |
| st1d `Stg_actor_variant_init` | 0 | 0 | same | unchanged; scored only |
| st1d `func_8010965C` | 0 | 0 | same | unchanged; scored only |
| st05 `func_8011CC64` | 1 | 5 | same | unchanged; residue question |
| st05 `func_80121770` | 3 | 110 | 312/308 | unchanged; scored only |
| st14 `func_8010CDB0` | 4 | 20 | same | unchanged; scored only |
| st08 `func_80105F1C` | 4 | 310 | 416/420 | unchanged; typed pass trial |
| st05 `func_8011CE1C` | 5 | 25 | same | unchanged; scored only |
| st06 `func_8011EEBC` | 6 | 320 | 756/760 | unchanged; scored only |
| st1a `func_8011C260` | 7 | 35 | same | MATCHING |
| st10 `Stg_actor_shadow_step` | 7 | 285 | 640/644 | unchanged; scored only |
| st02 `func_8010469C` | 7 | 580 | same | unchanged; scored only |
| st06 `func_8011C0CC` | 8 | 50 | same | unchanged; new trial |
| st19 `func_80106238` | 12 | 450 | same | unchanged; scored only |
| main `func_8001DD88` | 15 | 1275 | same | unchanged; scored only |
| st05 `func_8011B0B4` | 20 | 440 | 788/792 | unchanged; scored only |
| st06 `func_8011CEB4` | 21 | 780 | 304/308 | unchanged; scored only |
| st0d `func_801042D0` | 22 | 548 | 364/372 | unchanged; scored only |
| st05 `func_801188C0` | 24 | 1500 | 788/784 | unchanged; scored only |
| st19 `St19_fire_muzzle` | 25 | 148 | same | unchanged; scored only |
| st05 `func_8012A16C` | 25 | 355 | same | unchanged; scored only |
| st03 `func_8011137C` | 25 | 1213 | 428/424 | unchanged; scored only |
| st05 `func_8011B534` | 27 | 330 | same | unchanged; scored only |
| st06 `func_8011FC94` | 30 | 1493 | 420/424 | unchanged; scored only |
| st19 `func_8010720C` | 31 | 1158 | 412/440 | unchanged; new trial |
| st1a `func_8011C080` | 36 | 445 | same | unchanged; scored only |
| st04 `func_80103498` | 38 | 704 | 540/552 | unchanged; scored only |
| st08 `func_80103ED0` | 38 | 704 | 540/552 | unchanged; scored only |
| st0a `func_80112638` | 38 | 1605 | 220/244 | unchanged; scored only |
| st05 `func_80123878` | 45 | 1957 | 436/424 | unchanged; scored only |
| st03 `Stg_intro_step` | 50 | 1073 | 440/472 | unchanged; scored only |
| st1b `Stg_intro_step` | 50 | 1073 | 440/472 | unchanged; scored only |
| st10 `func_80101F5C` | 55 | 4819 | 408/388 | unchanged; scored only |
| st05 `func_801214A0` | 59 | 2175 | 716/720 | unchanged; scored only |
| st05 `func_80125880` | 72 | 1266 | 960/980 | unchanged; scored only |
| st05 `func_8011D1E0` | 73 | 2210 | 920/928 | unchanged; scored only |
| st14 `func_801115E0` | 75 | 4176 | 728/772 | unchanged; scored only |
| st05 `func_8012478C` | 76 | 4181 | 728/772 | unchanged; scored only |
| st0a `func_80110D60` | 110 | 2340 | same | unchanged; scored only |
| st1a `func_8011BDD8` | 114 | 4665 | 632/680 | unchanged; scored only |
| st19 `func_80104124` | 140 | 4466 | 888/912 | unchanged; scored only |
| st0a `func_80110AC4` | 164 | 11095 | 656/668 | unchanged; scored only |
