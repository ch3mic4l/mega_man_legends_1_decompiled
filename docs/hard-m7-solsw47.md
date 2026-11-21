# m7-solsw47 r1: bounded MATCHING retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`. Result: **0 promoted, 2 misses, 15 untried**.
Untried means scored and history-screened without a new source-form candidate. All source probes were restored exactly.
The only ASM entry, st08 `func_8010F6C4`, remains ASM; the other sixteen entries remain FUNCTIONAL.
No compiler settings, prototypes, fixtures, claims, or foreign source files changed. No permuter, farm job, or local PC test ran.

## Measurement context

The configured overlay compiler is GCC 2.7.2-psx, `-O2 -G0`; `config/compilers.yaml` has no per-file exception for these units.
`make expected` populated the missing expected objects. The sandboxed legacy compiler initially failed with MASPSX
`FileNotFoundError: '-G0'`; those setup errors are not scores. Successful measurements used the same compiler outside the sandbox.
All existing FUNCTIONAL entries were measured with `tools/diff.py FUNC --unit UNIT --nonmatching` against a fresh linked tree.
New candidates used explicit `--by-name` while the edited source made that unit's ELF stale; only like-for-like scratch results are compared.
Nine baseline FUNCTIONAL MATCHes retain previously refused forms and are not promotions.

## Priority miss: st08 func_8010F6C4

About 10 focused minutes, including history, asm, seed, and final restoration. Original size: 572 B.
Prior evidence: `hard-m7-stageasmfam1.md`, `hard-m7-families12.md`, `hard-m7-families9.md`, `hard-m7-stageasm3.md`, prior solsw17.
The source seed was the current st05 family body, adapted only in the owned st08 file. Its real `StgSubCC` view
serves the distance, speed and flag fields. The other-cell view also serves its actual speed field. No dummy use was added.

| Fresh scratch form | Differing lines | Score | C / expected B |
| --- | ---: | ---: | ---: |
| Current st05 seed, ported to st08 | 22 | 340 | 572 / 572 |
| Explicit raw axis and shared distance narrowing | 34 | 405 | 572 / 572 |
| Shared distance narrowing alone | 40 | 440 | 572 / 572 |
| One signed distance local, also stored to f14 | 41 | 445 | 572 / 572 |
| Positive cell/distance guards | 22 | 340 | 572 / 572 |
| Reuse consumed direction local for halfword separation | 20 | 235 | 568 / 572 |
| Reuse plus speed snapshot in dead delta local | 22 | 245 | 568 / 572 |
| Reuse plus two explicit independent speed loads | 31 | 460 | 560 / 572 |
| Reuse plus full-width own-cell arithmetic and narrow comparison | 29 | 425 | 564 / 572 |
| Reuse plus direction reads through both real cell views | 20 | 235 | 568 / 572 |
| Reuse plus reversed relational spelling of final speed test | 20 | 235 | 568 / 572 |
| Signed-halfword direction/separation reuse | 20 | 235 | 568 / 572 |

The explicit-axis/shared-narrowing combination reproduced the old 34-line shape; it was discarded without further searching it.
The new lifetime-reuse form removes the extra product move but still rotates the cell/base/cell-coordinate registers
and reverses the last independent speed loads, removing a target nop. It is not an exact match.
Rules examined: 10-26 real typed sub-record; 11-02 reuse after a value's final use and independent field-load order.
No scheduling device, padding local, uninitialized read, or compiler-setting change was retained.

## Miss: st10 func_8010A584

About 2 focused minutes. Prior evidence: `hard-m7-stagefam6.md`, `hard-m7-families15.md`, `hard-m7-famport1.md`,
`hard-m7-solsw13.md`, prior solsw3/21/22. The old cursor, packed-row reuse, index-initializer, narrow u/v,
and two-word-cursor forms were not replayed.

A complete record view with a real `u32 xy[4][2]` array at +0xD4 replaced the integer address round trip
for the two coordinate reads. This is a typed array indexed within its real four-pair extent, not a scalar-for-array extern
or a stepped padded record. It gives **10 lines / score 60, 224/224 B by name**, the same as the restored
by-name baseline. The fresh linked baseline is **12 / 70**, with two extra relocation-comparison lines.
The s2/s3 choice for the byte-table index and source record remains. Rules examined: typed array storage and C1,
without adding a parallel address stream. The complete original file was restored.

## Full pool census and unchanged decisions

Figures are the configured whole-unit NON_MATCHING baseline; exact bodies may contain refused devices.
Each screened row took under one focused minute, excluding shared setup/history work.

| Unit / function | Baseline lines / score; C / expected B when unequal | Result | Reason |
| --- | --- | --- | --- |
| `st08/text_8010B248:func_8010F6C4` | ASM; draft seed 22 / 340, 572 / 572 B | miss; remains ASM | Priority trial above; best new score 235, still nonmatching. |
| `st0e/text_8010148C:func_801019DC` | func_801019DC (st0e/text_8010148C) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: early +0x308 address serves one +0x30C store; hard-m7-stagefam1.md. |
| `st0e/text_8010148C:Stg_actor_variant_init` | Stg_actor_variant_init (st0e/text_8010148C) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: early +0x348 address serves the final +0x350 clear; the fake VariantBlock view was refused (hard-m7-stagefam1.md). The flag load carried over unrelated stores is also outside the loads-before-opaque-call ruling. |
| `st0e/text_8010148C:func_80103710` | func_80103710 (st0e/text_8010148C) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: +0x348 address serves only f382; hard-m7-stagefam1.md / hard-m7-functd7.md. |
| `st0e/text_8010148C:Stg_actor_reaction_begin` | Stg_actor_reaction_begin (st0e/text_8010148C) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: +0x348 address serves only f387; fake ActorBlock view refused in hard-m7-stagefam1.md. |
| `st0e/text_8010148C:func_80106380` | func_80106380 (st0e/text_8010148C) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: +0xCC address serves only +0xD4. Earlier expanded bearing view is unresolved, not an approval (hard-m7-solsw32.md). |
| `st0e/text_8010148C:func_8010645C` | func_8010645C (st0e/text_8010148C) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: +0xCC address serves only +0xEC flags; hard-m7-solsw32.md. |
| `st0e/text_8010148C:func_80106898` | func_80106898 (st0e/text_8010148C) (nonmatching): 2 differing lines (score 210) | untried; unchanged FUNCTIONAL | One distinct +0xD6 field, even if read twice; the typed-pointer ruling does not authorize a promotion (11-02, hard-m7-solsw32.md). |
| `st09/text_80115014:func_80116104` | func_80116104 (st09/text_80115014) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: +0xCC address serves only +0xD4; hard-m7-solsw32.md. |
| `st09/text_80115014:func_801161E0` | func_801161E0 (st09/text_80115014) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | D7: +0xCC address serves only +0xEC flags; hard-m7-solsw32.md. |
| `st09/text_80115014:func_8011661C` | func_8011661C (st09/text_80115014) (nonmatching): MATCH | untried; unchanged FUNCTIONAL | Two +0xD6 reads still count as one distinct field (11-02, hard-m7-solsw32.md). |
| `st03/text_801048E0:func_8010641C` | func_8010641C (st03/text_801048E0) (nonmatching): 39 differing lines, size 276 vs 236 bytes (score 2545) | untried; unchanged FUNCTIONAL | The f350-as-second-field overlapping-tail form was explicitly rejected by solsw30 review; defined position copies remain (hard-m7-solsw30.md, hard-m7-retry7c.md). |
| `st03/text_801048E0:func_80108EC0` | func_80108EC0 (st03/text_801048E0) (nonmatching): 42 differing lines, size 540 vs 552 bytes (score 739) | untried; unchanged FUNCTIONAL | Explicit 11-03 retry7c ruling: arm duplication does not permit the one-use wait-table address held across opaque calls. |
| `st10/text_80108C68:Stg_intro_step` | Stg_intro_step (st10/text_80108C68) (nonmatching): 50 differing lines, size 440 vs 472 bytes (score 1073) | untried; unchanged FUNCTIONAL | Always-zero arithmetic turn local remains a refused device; hard-m7-walkstops1.md / hard-m7-devsweep2.md / hard-m7-solsw13.md. |
| `st10/text_80108C68:func_8010A584` | func_8010A584 (st10/text_80108C68) (nonmatching): 12 differing lines (score 70) | miss; unchanged FUNCTIONAL | Real four-pair array view leaves register mismatch; details above. |
| `shl_04/text:func_800D8AE4` | func_800D8AE4 (shl_04/text) (nonmatching): 37 differing lines (score 793) | untried; unchanged FUNCTIONAL | No one original sibling covers the entire sp+0x20..0x37 gap; hard-m7-leftover1.md / hard-m7-stageasm54.md. |
| `st06/text_80106618:func_801067CC` | func_801067CC (st06/text_80106618) (nonmatching): 5 differing lines, size 180 vs 176 bytes (score 230) | untried; unchanged FUNCTIONAL | Prior natural index/pointer/do/while/typed-result and goto forms already miss. Exact prior forms need an empty block or a false return type for void func_8001E6C0; hard-m7-stagesingle1.md / hard-m7-stageasm41.md / prior solsw19. |

## Family boundaries

`tools/families.py --json` was run against this worktree. No miss was ported; all members outside the pool were left untouched.

| Family B | Pool members | Other members |
| --- | --- | --- |
| 552 | `st03:Stg_wander_pick` | `st04:Stg_wander_pick`, `st05:Stg_wander_pick`, `st06:Stg_wander_pick`, `st08:Stg_wander_pick`, `st0a:Stg_wander_pick`, `st0b:Stg_wander_pick`, `st0c:Stg_wander_pick`, `st0d:Stg_wander_pick`, `st0f:Stg_wander_pick`, `st10:Stg_wander_pick`, `st11:Stg_wander_pick`, `st12:Stg_wander_pick`, `st13:Stg_wander_pick`, `st19:Stg_wander_pick`, `st1a:Stg_wander_pick`, `st1b:Stg_wander_pick`, `st1c:Stg_wander_pick` |
| 352 | `st0e:Stg_interactive_object_talk` | `st00:Stg_interactive_object_talk`, `st09:Stg_interactive_object_talk`, `st13:Stg_interactive_object_talk`, `st14:Stg_interactive_object_talk`, `st1a:Stg_interactive_object_talk`, `st1d:Stg_interactive_object_talk` |
| 472 | `st10:Stg_intro_step` | `st03:Stg_intro_step`, `st08:func_80108D18`, `st12:func_80105DA0`, `st13:func_80110E1C`, `st1b:Stg_intro_step` |
| 180 | `st0e:Stg_actor_reaction_begin` | `st09:Stg_actor_reaction_begin`, `st13:Stg_actor_reaction_begin`, `st14:Stg_actor_reaction_begin`, `st1d:Stg_actor_reaction_begin`, `st1d:Stg_actor_reaction_begin_alt` |
| 408 | `st0e:Stg_actor_variant_init` | `st09:Stg_actor_variant_init`, `st13:Stg_actor_variant_init`, `st14:Stg_actor_variant_init`, `st1d:Stg_actor_variant_init` |
| 268 | `st0e:func_80103710` | `st09:func_8010BED8`, `st14:func_8010A02C`, `st1d:func_8010965C`, `st1d:func_8010E278` |
| 224 | `st10:func_8010A584` | `st06:func_8011C0CC`, `st0b:func_8010F3B8`, `st17:func_801105F8`, `st19:func_80109A38` |
| 572 | `st08:func_8010F6C4` | `st05:func_8012A16C`, `st06:func_8011A59C` |
| 268 | `st09:func_801161E0`, `st0e:func_8010645C` | `st13:func_80103C20` |
| 220 | `st09:func_80116104`, `st0e:func_80106380` | `st13:func_80103B44` |
| 168 | `st09:func_8011661C`, `st0e:func_80106898` | `st13:func_8010405C` |
| 236 | `st03:Stg_turn_relative_to_player` | `st05:Stg_turn_relative_to_player` |

No new ruling question. No function received a naming pass because none was promoted.
The task's measure-first approvals for main func_80018534 and func_8001246C are outside this pool and were not exercised.
