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
