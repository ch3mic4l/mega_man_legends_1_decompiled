# m7-retry24a r1: shell FUNCTIONAL retries, smallest first (farmhits)

Range base `d32f1d818`. Scope: `src/ovl/shl_*` only. Seven of the twelve shell files are changed on another open branch or on this
one (shl_02, 08, 0b, 0c, 0d `text.c` by lane6, also shl_0b by swfix; shl_09 by lane4; shl_06 by this branch); shl_03 and shl_07 have
no FUNCTIONAL function left. That leaves shl_04 `func_800D8AE4`, shl_05 `func_800D8928` and shl_0a `func_800D8A88`. m7-retry23a
tried the shl_04 and shl_0a ones, so this round tried one function, and it did not become MATCHING.

| Function | Figures (lines or score, built/expected B) | Form tried this round | Why it stays |
| --- | --- | --- | --- |
| shl_05 `func_800D8928` | 15 lines, 608/616 (current FUNCTIONAL body, unchanged) | measured only, not committed: the current body plus `shot->f00 = shot->f00;` after the +0xC8 clear gives MATCH (616/616) | The 8 missing bytes are the original's `lbu v1,0(s1)` before the clears and the unchanged `sb v1,0(s1)` before `jal func_80039B80`: the flags byte at +0 is stored back as read. The only C found for it is a self-assignment, the D2 cancelling-op device. The 11-08 named self-store macro is allowed for the `func_800D935C` family only (and does not exist yet). Question in the report: may that macro allowance extend to this byte self-store? The +0xC8 word clear (`*(u32 *)((u8 *)shot + 0xC8) = 0`, over `padC8`, `fCA`, `padCB`) is not flagged by D16 (one typed field; shl_03 has the same store and lints clean), but its honest form needs a `u32` mask-word field at `StgRec` +0xC8 (`StgHitC4.f4.w`), which is `include/ovl/stgrec.h` work (found work) |
| shl_0a `func_800D8A88` | see `docs/hard/hard-m7-retry23a.md` | none (tried by m7-retry23a) | D12 identical arms; no later ruling lifts it |
| shl_04 `func_800D8AE4` | see `docs/hard/hard-m7-retry23a.md` | none (tried by m7-retry23a) | cross-overlay frame sibling (refused 2026-11-04); no later ruling lifts it |
