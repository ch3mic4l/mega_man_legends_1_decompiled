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
`st05:func_8010E0D8`, `st08:func_8010386C`, `st0f:func_80101C4C`, and
`st1c:func_801010C0`. The st0f/st1c direct-field FUNCTIONAL forms received the
same typed two-field view. The remaining fourteen copies are busy and were
not edited (ownership rechecked against all five lane branches):

| Copy | Busy branches |
|---|---|
| `st03:func_8010885C` | decomp, lane4 |
| `st04:func_80102E34` | lane4 |
| `st06:func_8010A020` | lane4 |
| `st0a:func_801056F0` | lane4 |
| `st0b:func_80107F78` | lane4 |
| `st0c:func_80103990` | lane4, lane6 |
| `st0d:func_801060A4` | lane6 |
| `st10:func_80103010` | lane4 |
| `st11:func_801022CC` | lane4 |
| `st12:func_801027E0` | lane4 |
| `st13:func_80109BEC` | lane3, lane6 |
| `st19:func_80101B4C` | lane4 |
| `st1a:func_8010A218` | lane4 |
| `st1b:func_801031BC` | lane4 |

Original asm was read through the entire 364 B body. It makes two random
calls, chooses rows 0/1/2 for selectors 0/1/2 (row 0 for other selectors),
and performs the state/animation/speed/heading effects already modeled by
the st0f/st1c fixtures. Those fixtures retain their 16-case full-record
comparisons (all selector branches, flag mask 0x08, and zero/nonzero f35E).
The st05/st08 copies have byte identity; no new fixture coverage is claimed.
