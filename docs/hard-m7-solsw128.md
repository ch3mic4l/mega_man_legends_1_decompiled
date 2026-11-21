# m7-solsw128 r1: bounded FUNCTIONAL to MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`. Only the ten functions in `.team/m7-solsw128-pool.txt` were considered. All ten were freshly scored with `tools/diff.py FUNC --nonmatching --unit UNIT` after `make expected`, under their configured overlay `-O2 -G0` pipeline. The linked ELFs were current and address resolution was enabled. These are compiler distances, not promotion proofs.

The sandbox cannot execute the legacy 32-bit compiler (MASPSX then reports a missing `-G0` input). Successful scores and fresh probes use the same configured compiler outside the sandbox, with no source/configuration workaround. Scratch candidates used `gprobe.compile_c` plus `diff.diff_function` and the current linked ELF/original-symbol map, with `NON_MATCHING` enabled for the same whole-file context as the baseline. No compiler settings changed, no permuter ran, and no local or farm PC test ran.

All ten functions remain FUNCTIONAL. One function received three new control-flow probes; the other nine were scored and closed by their existing ruling/history exclusions, with no logged source form repeated. No source, header, symbol, table, fixture or registration was changed. No family copy outside the pool was edited. This is a bounded no-promotion outcome, not a new equivalence-test claim.

## st06: func_801141EC

Result: unchanged FUNCTIONAL. Baseline: MATCH (188 B).

The retained body uses a cast word store at +0x15C followed by a halfword store at +0x15E. D14 and the 2026-11-04 cast/union refusals apply even at score zero. The existing frame comment does not cure that independent refusal; no frame claim was used to promote it. See `hard-m7-cast15c.md` and `hard-m7-devsweep2.md`. No new source form was tried: repeating the refused cast/overlapping union or the logged split-store direction would not open a legal promotion.

Family copies outside this function's pool slot, unchanged: `st06:func_80113DE4` (FUNCTIONAL).

## st14: Stg_interactive_object_talk

Result: unchanged FUNCTIONAL. Baseline: MATCH (352 B).

The raw +0x308 pointer names only the word at +0x30C. Making that pointer typed would still leave one distinct field, and the word itself covers two declared halfwords. Neither the 10-26 two-field rule nor the 11-03 early-load rule licenses this address. The documented inline form is not repeated. See `hard-m7-retry5a.md`, `hard-m7-retry8c.md` and `hard-m7-stageasm52.md`. No fresh candidate was compiled.

Family copies outside this function's pool slot, unchanged: `st00:Stg_interactive_object_talk` (FUNCTIONAL); `st09:Stg_interactive_object_talk` (FUNCTIONAL); `st0e:Stg_interactive_object_talk` (FUNCTIONAL); `st13:Stg_interactive_object_talk` (FUNCTIONAL); `st1a:Stg_interactive_object_talk` (FUNCTIONAL); `st1d:Stg_interactive_object_talk` (FUNCTIONAL).

## st14: func_8010A02C

Result: unchanged FUNCTIONAL. Baseline: MATCH (268 B).

The +0x348 pointer is used only for the halfword at +0x382. A typed tail still has one distinct field use; the 11-02/11-03 D7 limits therefore remain. Its early address calculation is not a memory-value load under retry9a. The already logged inline and junk/chained-assignment forms were not repeated. See `hard-m7-retry5a.md`, `hard-m7-retry8c.md` and `hard-m7-stageasm52.md`. No fresh candidate was compiled.

Family copies outside this function's pool slot, unchanged: `st09:func_8010BED8` (FUNCTIONAL); `st0e:func_80103710` (FUNCTIONAL); `st1d:func_8010965C` (FUNCTIONAL); `st1d:func_8010E278` (FUNCTIONAL).

## st17: func_80102D3C

Result: unchanged FUNCTIONAL. Baseline: MATCH (668 B).

Cases 0 and 3 each use the refused cast word store at +0x15C, then set +0x15E separately. The 2026-11-04 D14 ruling applies to both sites. An overlapping word/halfword union is expressly refused too. See the two-site row in `hard-m7-cast15c.md`. No new form was compiled; the state-machine body and existing tier were retained.

Family copies outside this function's pool slot, unchanged: none reported by `tools/families.py`.

## st17: func_80103014

Result: unchanged FUNCTIONAL. Baseline: MATCH (112 B).

The retained body stores 0x42100200 through a u32 cast over the f15C/f15E pair. Although there is no later halfword overwrite in this function, the 2026-11-04 cast-word refusal and D14 also cover the cast itself. See `hard-m7-cast15c.md`; its rule covers a word store or read over the pair, not only the word-then-halfword sequence. No new form was compiled.

Family copies outside this function's pool slot, unchanged: none reported by `tools/families.py`.

## st1d: Stg_interactive_object_setup

Result: unchanged FUNCTIONAL. Baseline: MATCH (412 B).

The +0x15C word store followed by f15E is D14; the word over the typed +0x30C/+0x30E halfwords is a second cast-word obstacle. `hard-m7-retry15c.md` already screens this family under the same 2026-11-04 ruling. No overlapping view, union, or split-store repeat was compiled. The 11-03 early-load ruling cannot authorize either cast store.

Family copies outside this function's pool slot, unchanged: `st00:Stg_interactive_object_setup` (FUNCTIONAL); `st09:Stg_interactive_object_setup` (FUNCTIONAL); `st0e:Stg_interactive_object_setup` (FUNCTIONAL); `st13:Stg_interactive_object_setup` (FUNCTIONAL); `st14:Stg_interactive_object_setup` (FUNCTIONAL); `st1a:Stg_interactive_object_setup` (FUNCTIONAL).

## st14: func_8010BCD8

Result: unchanged FUNCTIONAL. Baseline: 1 differing line, score 5 (248/248 B).

The saved +0x348 address is used only for the word at +0x35C. Repeated accesses to the same field do not count as two distinct field uses (11-02 clarification); the 11-03 early-load permission covers values, not this address. `hard-m7-retry8d.md` also notes that +0x35C lies outside the 0x14-byte StgChase348 view. No manufactured second use or wider fake view was added. See `hard-m7-retry5a.md`, `hard-m7-retry8c.md` and `hard-m7-retry8d.md`. The logged inline form was not repeated; no fresh candidate was compiled.

Family copies outside this function's pool slot, unchanged: `st09:func_8010DB84` (FUNCTIONAL); `st1a:func_8010DDAC` (FUNCTIONAL).

## st14: func_8010C70C

Result: unchanged FUNCTIONAL. Baseline: 6 differing lines, score 30 (292/292 B).

The retained +0x350 pointer has distinct field accesses, but that does not cure the separate +0x15C cast word store. D14 and the 2026-11-04 cast/union refusals rule out promotion. Other combined stores over declared halfwords also need legal treatment before any future promotion. See `hard-m7-cast15c.md`; the source comment already records the component-store mismatch. No logged split-store or overlapping-union form was repeated; no fresh candidate was compiled.

Family copies outside this function's pool slot, unchanged: none reported by `tools/families.py`.

## st14: func_8010C39C

Result: unchanged FUNCTIONAL. Baseline: 8 differing lines, score 185 (124/128 B).

The existing history (`hard-m7-families3.md`, `hard-m7-families18.md`, `hard-m7-stageasm33.md`, `hard-m7-retry8c.md`) rules out the empty do/while and volatile reload devices and already covers increment/cast/ternary spellings. Three fresh control-flow forms were measured, without modifying the production source:

| Fresh form | Lines | Score | Built/expected bytes |
| --- | ---: | ---: | ---: |
| Duplicate f4E and state increment into both complete f09 arms | 8 | 185 | 124/128 |
| Return through the final helper immediately when f74 is nonzero | 13 | 615 | 128/128 |
| Duplicate the complete impulse and final helper into the f09 == 6 arm, then return | 22 | 1345 | 156/128 |

The arm-duplication form tests the 2026-11-02 plain-C complete-arm ruling. It still hoists the state byte load before the f4E store; the other forms worsen allocation/control flow. All miss. No refused empty-loop boundary, parked constant, volatile, or per-function compiler change was used. The production function and its fixture remain unchanged.

Family copies outside this function's pool slot, unchanged: `st09:func_8010E248` (FUNCTIONAL); `st1a:func_8010E470` (FUNCTIONAL).

## st14: Stg_actor_init

Result: unchanged FUNCTIONAL. Baseline: 24 differing lines, score 1700 (292/300 B).

The target has separate x/y scale halfword stores, an uncached descriptor reload, and the four motion-word clears interleaved with the lookup. `hard-m7-stagefam1.md` r2 expressly rejects the address-only ActorMotionWords view that formerly matched; `hard-m7-retry5a.md` retains the current body. The logged scale/life-local and address-only motion-view sequence was not repeated. No new honest layout evidence makes that view available, and the 2026-11-04 early-read refusal prevents moving a plain descriptor read over independent stores solely for scheduling. No fresh candidate was compiled.

Family copies outside this function's pool slot, unchanged: `st09:Stg_actor_init` (FUNCTIONAL); `st1a:Stg_actor_init` (FUNCTIONAL).
