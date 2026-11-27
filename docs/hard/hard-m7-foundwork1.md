# Typed record retries (m7-foundwork1 r1)

Both row files cleared the master-relative diff and non-merge history test for decomp, lane3, lane4, lane6 and swfix.

| Overlay function | Result | Evidence |
|---|---|---|
| st04 `0x801067A8` | MATCHING, 368 B | A kind-specific record declares both +0x384 and +0x386 as halfwords. Clearing the two fields gives a linked MATCH with the existing `STG_SET_SCALEZ_COLOUR` call and shared macro. |
| st1a `0x80116C10` | FUNCTIONAL, 248 B | The linked typed trial matched with D7. Its shared-header change conflicted with lane6 in `include/ovl/stgrec.h`, so the preparation was reverted under the lane skip rule. The retained body measures 1 differing line, score 5, in the nonmatching scratch comparison. |

The st04 kind 0x13 table entry at `D_8010A570[0x13]` selects `D_8010A558[2]`. Its handler `func_801065FC` calls the initializer through `D_8010CA34[0]`. Scratchpad +0x58 selects the pool with 0x3C0-byte slots, which covers the 0x388-byte declared prefix.

In st1a, scratchpad +0x5C selects the pool with 0x5A4-byte slots. Entry `D_8012D7C0[0x11]` selects `D_8012D5FC[0]`, the dispatcher `func_80116744`. It dispatches through `D_80132AD4` to `func_80116874`, which calls the ground-contact step. The 0x51C-byte prefix uses the actor tail already read by the adjacent handlers. The tail starts at +0x4E0 and the ground flags are its +0x14 word.

## Measured st1a alternatives

- Direct typed accesses throughout produce 11 differing lines, 240 B versus 248 B, score 449. They lose the saved register for the tail.
- Forming the typed pointer inside the height-query branch puts one call between formation and use. The address instruction moves and the diff has 2 differing lines at 248 B, score 120.
- Keeping the typed tail address across both queries produces the 248 B MATCH. This uses the D7 form refused for ordinary MATCHING under the 2026-11-11 scope ruling.

The existing shared st13/st1a ground-contact fixture checks query order, branch inputs supplied by the hooks, the saved-height comparison and the writes to position, fixed-point position and flags. The typed trial also exposed a removable `(s16)` cast in the plain-form probe.
