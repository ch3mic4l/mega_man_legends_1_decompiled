# m7-solsw53 r1: bounded MATCHING retry

Base `6b31b3403`; pool: `.team/m7-solsw53-pool.txt` (16 functions).
Result: **1 promotion / 1 fresh miss / 14 untried with a new source form**.
All 16 were measured with the configured compiler and screened against earlier
hard logs and `.team/prior/` reports. Main `game_80064060` uses -G32;
main `game_8003545C` and all assigned overlays use -G0. No settings changed.
The sandbox cannot run the legacy compiler; successful scratch measurements and
builds used approved execution outside it. No permuter or PC/farm test ran.

## Promotion: main func_80065384

Initial resolved NON_MATCHING control: 19 lines / score 195, 1828 / 1828 B.
By-name control: 22 / 210, 1828 / 1828 B. These modes normalize relocations
differently; their scores are not interchangeable.

The earlier dead `i = 0` experiment (`hard-m7-mainuntried3.md`) was not repeated.
The fresh first-loop form initializes `i` once after the final rand call and
removes the first clear loop's redundant initializer: by-name 20 / 150.
Adding an explicit cursor over the real three-word sum array, initialized beside
that live index and incremented by the first clear loop, gives by-name 18 / 90;
all remaining differences there are relocation identities. A pointer-limit
termination alternative was worse: 123 / 1820. All variants are 1828 B.

The retained cursor form is **MATCH in the normal matching build**, and `make
check` verifies all rebuilt payloads and the disc. The loop index and cursor both
serve the clear loop; no dead assignment, unused frame local, early memory load,
address surviving a call, artificial reload boundary or cancelled operation is
introduced. This is the 11-01 typed-array cursor ruling with live loop setup.
The cursor is formed after the last call, points into `sum[3]`, dereferences
only entries 0..2 and reaches one-past only after the last store.

Conversion: `cf7be3843e526c0412fbd03fbe858845af2e7eed`.
Naming: `88630b8735162ee4342d85aa2dfd59d041309db6`.
The independent existing checksum fixture and its registration remain intact.
`Save_image_seal` stays a proposal because its PC callers and fixture files are
outside the source pool. No exact normalized family was found for the promotion.

## Fresh miss: main func_8006430C

Initial resolved control: 120 lines / score 3188, 1056 / 1040 B.
Fresh by-name control: 112 / 3148, 1056 / 1040 B.
A typed 8-byte texture/size subrecord at the entry's final two words, used for
both distinct fields (including texture reads after the flag calls), ties the
by-name control exactly: 112 / 3148, 1056 / 1040 B. Original FUNCTIONAL source
restored. No claimed improvement from comparing the two relocation modes.
Earlier forms: `hard-m7-mainfifth1.md`, `hard-m7-mainbig5.md`, `hard-m7-retry10c.md`.
The packet/entry cursor allocation and original frame remain unresolved.

## Measured, history-screened, no fresh form

These retain the base's FUNCTIONAL code. A MATCH measurement can still contain a
refused form. Figures below use resolved NON_MATCHING comparisons; bytes are
compiled / expected. No logged device was reintroduced or promoted.

| Function / unit | Lines / score; bytes | Why no fresh form; prior evidence |
| --- | --- | --- |
| `func_80067D10` / main | 10 / 50; 264 / 264 | Unused frame pad lacks a qualifying single original sibling; `hard-m7-mainsecond2.md`, `hard-m7-retry3a.md`, `hard-m7-retry10c.md`. |
| `func_80067E6C` / main | 76 / 3285; 372 / 396 | Source/destination cursors, pair copy and grouped field order already tried; `hard-m7-mainretry4.md`, `hard-m7-mainretry5.md`, `hard-m7-retry10c.md`. No repeat of the grouped reads across stores. |
| `func_80110E1C` / st13 | 50 / 1073; 440 / 472 | Always-zero turn arithmetic remains a device; `hard-m7-stagefam5.md`, `hard-m7-retry10b.md`, prior `hard-m7-solsw17.md`. |
| `func_801D9388` / support | MATCH; 380 / 380 | Parked scale, selection carry across unrelated stores and direction access through another object's array remain; `hard-m7-stageasm54.md`, `hard-m7-solsw12.md`, `hard-m7-solsw22.md`. The opaque-call load ruling does not cover these stores. |
| `func_80035508` / main | MATCH; 232 / 232 | Unused `sxy[1]` frame word has no qualifying sibling; prior `hard-m7-solsw10.md`, `hard-m7-solsw20.md`. |
| `func_8010D3E4` / st03 | 1 / 100; 32 / 28 | Delay-slot nop overlaps the following entry; `hard-m7-solsw4.md`, `hard-m7-retry7c.md`. No function-boundary or ABI workaround. |
| `func_801D8490` / support | 8 / 250; 148 / 148 | OT operand/address allocation; prior index, inline and head/tail forms exhausted; `hard-m7-leftover1.md`, `hard-m7-stageasm54.md`, `hard-m7-solsw22.md`. |
| `func_8010D400` / st03 | 16 / 494; 176 / 192 | Overlapping entry and +4 alias contract; `hard-m7-solsw4.md`, `hard-m7-retry7c.md`. |
| `func_80035724` / main | 17 / 1000; 432 / 452 | Original frame pad plus compiler cross-jumping; typed coordinates already tied; prior `hard-m7-solsw10.md`, `hard-m7-solsw20.md`. |
| `func_80100BF8` / st03 | 37 / 1132; 728 / 724 | Extra argument to a no-argument callee and scalar-array alias workaround explicitly refused; `hard-m7-stagesingle1.md`, `hard-m7-solsw4.md`, `hard-m7-solsw22.md`. |
| `func_80106F28` / st12 | 44 / 1952; 436 / 424 | Typed route/narrow angle, reload and copy/call forms already tried; `hard-m7-stagefam5.md`, `hard-m7-retry7b.md`, `hard-m7-retry10b.md`. |
| `func_80105DA0` / st12 | 50 / 1073; 440 / 472 | Same zero-turn family as st13; `hard-m7-stagefam5.md`, `hard-m7-retry10b.md`. |
| `func_801DA7DC` / support | 196 / 11631; 856 / 892 | Large gauge renderer; inline allocation/link and unrolling already tried; `hard-m7-stageasm54.md`, `hard-m7-solsw12.md`. |
| `func_801D9C74` / support | 574 / 20384; 2864 / 2920 | Large renderer; prior allocation/link/typed record work; `hard-m7-stageasm54.md`, `hard-m7-solsw12.md`. |

## Families and scope

`tools/families.py` found the 472 B intro family: owned st12 `func_80105DA0`
and st13 `func_80110E1C`; foreign st03 `func_8010F060`, st08 `func_80108D18`,
st10 `func_80109074`, st1b `func_80107DCC`. All remain unchanged.

The 424 B route family has owned st12 `func_80106F28`; foreign st03
`func_8011137C`, st05 `func_80123878`, st06 `func_8011FC94`, st08 `func_8010B0A0`,
st0c `func_80109974`, st19 `func_8010B64C`, st1b `func_8010A380`. Unchanged.
Same-named functions in other units were excluded by unit identity.

No source outside the pool, compiler configuration, claim, fixture, foreign
family member, queue or farm job changed. No new FUNCTIONAL body was retained.
No unresolved ruling question is needed for the retained promotion.
