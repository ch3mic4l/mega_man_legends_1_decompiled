# m7-retry4a: free-file retries under the November rulings

Base: `34e23d68a112ed4e499c576d8c4c6158f795e60d` (the required fast-forward to master).

## 204 B stage-row value sender: MATCHING

`st05:func_8012B948` has no identical-assembly family in `tools/families.py`.
The old blocker was the unused eight-byte area at `sp+0x10..0x17`: plain C
uses a 0x18 frame and saves `ra` at 0x10, while the original uses 0x20 and 0x18.
The 2026-11-02 frame ruling accepts evidence from a sibling's original asm,
regardless of its current tier. The original st03 actor step `func_80110148`
has the same complete unused interval, a 0x20 frame, and `ra` at 0x18.
Its sole call has two arguments; it never forms a stack address or accesses
that interval. This is shared frame-layout evidence, not an identical-body
family claim. No union of partial gaps or source-level padding from another
function is used as evidence.

Adding `s32 unused[2]` at the start of the function supplies that exact slot.
The function stays 204 B; the four real frame differences disappear (the
historical plain-form score is 26; this checkout's initial raw display was
12 lines / 66 because of relocation and surrounding FUNCTIONAL-body drift).
A fresh normal link gives `tools/diff.py func_8012B948 --unit
st05/text_8012B314`: **MATCH**, and `make check` is byte-identical.
No record, prototype, global declaration, argument, or data layout changes.
The existing assembly-derived `st05_func_8012B948` fixture remains enabled.

## F22: 364 B random action and delay family: MATCHING in all four free copies

The earlier st05/st08 form addressed only `tail->f8`; merely retaining its
pointer across calls was the rejected D7 form. This retry reads `tail->f16`
(the existing `StgSubTail` view of record `f35E`) in case 0 and writes
`tail->f8` (record `f350`) after the second random call. Those are two distinct,
real fields. The existing typed sub-record therefore satisfies the D7
multiple-field ruling; there is no new fake view, helper, cast at a call,
extra read, or moved memory operation. GCC folds the f16 access back to the
record-relative load while retaining the tail address for its final store.
This differs from the logged single-use form in `hard-m7-stagerule1.md`.

All four free copies are 364 B and MATCH after a fresh normal link:
`st05:Stg_near_mode2_pick`, `st08:Stg_near_mode2_pick`, `st0f:Stg_near_mode2_pick`, and
`st1c:Stg_near_mode2_pick`. The st0f/st1c direct-field FUNCTIONAL forms received the
same typed two-field view. The remaining fourteen copies are busy and were
not edited (ownership rechecked against all five lane branches):

| Copy | Busy branches |
|---|---|
| `st03:Stg_near_mode2_pick` | decomp, lane4 |
| `st04:Stg_near_mode2_pick` | lane4 |
| `st06:Stg_near_mode2_pick` | lane4 |
| `st0a:Stg_near_mode2_pick` | lane4 |
| `st0b:Stg_near_mode2_pick` | lane4 |
| `st0c:Stg_near_mode2_pick` | lane4, lane6 |
| `st0d:Stg_near_mode2_pick` | lane6 |
| `st10:Stg_near_mode2_pick` | lane4 |
| `st11:Stg_near_mode2_pick` | lane4 |
| `st12:Stg_near_mode2_pick` | lane4 |
| `st13:Stg_near_mode2_pick` | lane3, lane6 |
| `st19:Stg_near_mode2_pick` | lane4 |
| `st1a:Stg_near_mode2_pick` | lane4 |
| `st1b:Stg_near_mode2_pick` | lane4 |

Original asm was read through the entire 364 B body. It makes two random
calls, chooses rows 0/1/2 for selectors 0/1/2 (row 0 for other selectors),
and performs the state/animation/speed/heading effects already modeled by
the st0f/st1c fixtures. Those fixtures retain their 16-case full-record
comparisons (all selector branches, flag mask 0x08, and zero/nonzero f35E).
The st05/st08 copies have byte identity; no new fixture coverage is claimed.

The final plain-form check found that `choice` can be `s32` in every free
copy without changing bytes, and that the `u8` cast on f0D is redundant.
Both simplifications were applied family-wide; no narrow selector device
or unnecessary cast is retained.

## Remaining pool and exclusion census

All five assigned st05 conversion files and all four assigned main files
already have only FUNCTIONAL `INCLUDE_ASM` sites at the starting master;
there is no untouched ASM body to convert in that pool. The free st05
FUNCTIONAL inventory contains 13 functions. Every st14 FUNCTIONAL file is
busy; `text_80108290.c` and the 456 B family are additionally reserved by
the brief. No protected function or foreign source file was changed.

The following are **unchanged FUNCTIONAL**. Figures are this checkout's
initial `--nonmatching` measurements, not promises of semantic validity;
raw relocation drift can add lines. Logged forms were read, not repeated.

| st05 function | Initial result | Why retained |
|---|---|---|
| `func_8010B438` | byte match | A pointer retained across calls still has only one field use (D7). |
| `func_8010CE38` | byte match | One-field pointer across calls; the alternative cast at the motion-helper pass is outside the typed-pass ruling. |
| `func_80110214` | byte match | The matching form contains cancelling pointer operations; the ruling does not permit them. |
| `func_801090AC` | byte match | One-field pointer across calls; no second honest use. |
| `func_80116A2C` | 6 lines, score 30 | Overlapping record view / halfword access and barrier; relocation-only similarity does not remove the devices. |
| `func_8010A9EC` | 6 lines, 640/644 B, score 280 | Raw callback/record views are not a defined-C promotion; the real typed shadow was already tried in stagefam3. |
| `func_8010E73C` | 38 lines, 540/552 B, score 704 | The wait-table pointer survives rand and has one use; the no-call global-pointer exception does not apply. |
| `func_80115430` | 46 lines, 944/948 B, score 958 | The permitted const `no_link` form already folds identically; non-const parked constant and carried `old_dir` remain refused (stagebig1). |
| `func_801157E4` | 46 lines, 944/948 B, score 958 | Same blocker and logged forms as its sibling above. |
| `func_8012B788` | 60 lines, 368/372 B, score 1810 | Shared-hit, narrow/wide counter and control-flow forms already logged in stagesingle1; no new ruling supplies a fresh device-free form. |
| `func_80113E6C` | 114 lines, 1364/1388 B, score 2430 | Existing large FUNCTIONAL body remains; no new defined-C scheduling form established. |

Main retry disposition (all unchanged FUNCTIONAL):

| Function | Ruling / remaining issue |
|---|---|
| `func_8001DD88` | A -G0 measurement needs its own D1 approval; the current main -G32 declaration/alias shape cannot be replaced with a private scalar alias. |
| `func_8002C794`, `func_8002C8CC` | Typed queue forms already logged; a closer scalar/count alias is not a valid array object. |
| `Shadow_draw_queued_quad` | Defined C initializes the SVECTOR padding that the original reads uninitialized; reverting that is UB. |
| `Title_menu_tabs_draw` | Independent-store reorder forms already logged; remaining table/branch shape was not solved by a new ruling. |
| `Dbg_menu_step_headgear` | Fresh named-constant probes below do not match. |

### Fresh main `Dbg_menu_step_headgear` named-constant probe

The original retains the count 2 in a register after an earlier loop.
A meaningful `const s32 count = 2` was measured at entry, before the loop,
and after the loop. All three are 720/720 B, 4 differing lines, score 275:
GCC folds the const and still schedules the later immediate differently.
Non-const diagnostic placements gave 7 lines / score 475 at entry,
11 / 355 before the loop (724 B), and 4 / 275 after it; none was retained.
The old zero-score `i = 2` reuse was already logged as a parked-constant
device. The later no-loop constant ruling requires `const`, set once at
its declaration. The dead-local reuse ruling does not by itself waive
those explicit constant limits, so no non-const promotion is claimed.
No permuter was repeated over the old scheduling-only search space.

## Questions and validation scope

No new ruling is required for the retained promotions. The shared-slot
case explicitly cites one original sibling covering the complete gap;
the four F22 copies explicitly use two distinct tail fields. Unknown actor
and table meanings keep offset names and the function-name proposal in
`docs/naming.md`. No broader game identity is asserted.

Focused fixture results: `st05_func_8012B948` PASS (624 checks),
`st0f_Stg_near_mode2_pick` PASS (64), `st1c_Stg_near_mode2_pick` PASS (64).
The final report records all range lints and the exact-SHA normal and
sanitizer farm verdict; this file does not treat a local focused pass as
that final verdict.
