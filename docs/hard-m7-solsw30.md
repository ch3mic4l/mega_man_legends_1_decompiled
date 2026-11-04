# m7-solsw30 r1: FUNCTIONAL-to-MATCHING retries

Base: `dd2602acd`. Worktree/branch: `MML1-solsw30` / `solsw30`.
Counts: **1 promoted / 2 misses / 14 untried**. All 17 functions were scored and screened.
Untried means no new source-form experiment after the history/ruling audit; it does not mean unscored.
Only owned pool sources were edited. No compiler settings, claims, foreign copies, PC fixtures, or queues changed.
No permuter, farm test, or local PC test ran.

## Promotion

st05 `func_801090AC`, 236 B: `e88d70f4237744a204d972778fe898fd5df6883f`;
naming: `e140de43be95c2cba991ddda5f405c4b56d7856e`.
The existing `StgTail348` type describes both flags at record +0x348 and f8 at +0x350.
The same pointer now resets f8 during setup and updates flags on a zero turn step, two distinct fields.
This is the 2026-10-26 typed-subrecord ruling; no new type or synthetic field use was introduced.
The initial by-name display's four remaining differences were the player-position alias
`D_800B51B0 + 0x14` versus `D_800B51C4`, not instructions. After linking, normal `tools/diff.py`
says MATCH, and `make check` proves all 251 files byte-identical.
The old NON_MATCHING/INCLUDE_ASM split is removed. No standalone fixture existed; none was removed.
The low-halfword turn test retains its s16 cast: removing it gives four differing lines and 232/236 B.
The naming pass changes only the short human comment and local names (verified by reversing names
and stripping comments). The actor/flag identities remain unknown, so the address symbol stays.
Out-of-pool family copy: st03 `func_8010641C`, unchanged.

## Fresh misses (original source restored)

### main func_8003606C (about 3 minutes)

Baseline: 78 differing lines, score 3795, 452/552 B.
Prior source-form evidence: `hard-m7-mainretry4.md`, `hard-m7-mainuntried1.md`,
`hard-m7-mainrule1.md`, and `.team/prior/hard-m7-solsw10.md`.
The earlier ordinary typed cursor and held-constant attempts were not repeated.
A fresh two-cursor do/while traversal advances `next` before each original flags-OR-one test,
then processes the complete typed `record` and increments the separate loop count. All three
pool strides and the unsigned squared-distance cutoff are preserved; no pad or volatile was added.
Result in explicit by-name scratch mode: **46 lines, score 2375, 520/552 B**.
The player-position addressing, frame size and remaining cursor registers still differ. This
is not a MATCH; restored the complete original file. Typed-array cursor ruling: 2026-11-01.

### st06 func_80105D20 (about 2 minutes)

Baseline: MATCH, 2296/2296 B, with devices.
Prior evidence: `hard-m7-devsweep2.md`, `hard-m7-stageasm39.md`, `hard-m7-retry2a.md`,
and `.team/prior/hard-m7-solsw4.md` (the unrelated frame donor was explicitly rejected).
Fresh combined probe removes both the private `pad[4]` and the held `mode` address in cases 5/13;
the comparisons and post-call increments use the actual global directly. This avoids repeating
only the already-measured pad removal or the rejected frame-donor form.
Result in explicit by-name scratch mode: **60 lines, score 1624, 2312/2296 B**.
The 2026-11-03 early-load ruling covers loads, not an address kept across calls. No actual
scene-handler sibling covering the whole frame gap was established. Original source restored.

## Closest-first history screening

Figures are original configured-pipeline scores; MATCH in a device row is not an eligible promotion.
Main uses -G32 except `game_80063058.c` at its configured -G0; overlays use -G0. No override changed.

| Unit/function | Baseline lines / score; bytes if different | Audit result (unchanged, no fresh form) |
|---|---|---|
| st0e `func_801019DC` | 0 / 0 | Early +0x308 pointer serves only +0x30C store. Loads-only ruling excludes address arithmetic. `stagefam1`, `stagerule1`, prior `solsw11`. |
| st0e `func_80103710` | 0 / 0 | Tail pointer accesses f382 only. Repeated reads of one field are not two distinct fields. `functd7`, `stagefam1`, prior `solsw11`. |
| st0e `func_80106380` | 0 / 0 | +0xCC pointer serves only +0xD4. Prior `solsw16` already withheld a wider view combining the bearing area; no repeated fake-view trial. |
| st0e `func_8010645C` | 0 / 0 | Held +0xCC pointer accesses only fEC. `stagefam2`, `devsweep2`, prior `solsw11`. |
| st0e `func_80106898` | 2 / 210 | +0xD6 is still one distinct field, read twice; no new D7 exemption. `devsweep2`, `stagerule1`, prior `solsw11`. |
| st0a `func_801029CC` | 3 / 15 | Display drift plus one-field tail hold; loads-only clarification does not cover it. `stagefam3`, `retry2a`, prior `solsw17`. |
| main `func_80063334` | 4 / 275 | Named const/nonconst hold-mode scopes already tried in `retry11a`; no repeat of the dead counter/device. Prior `solsw4`/`solsw22`. |
| st05 `func_8010A9EC` | 6 / 280; 640/644 | Argument setup around dependent shadow copy/y adjustment. Real typed shadow already tried. `stagefam3`, prior `solsw5`. |
| st0a `func_80101F80` | 7 / 285; 640/644 | Same 644 B shadow family; no dependent-store reorder or empty reload block. `retry2a`, `stagefam3`, prior `solsw17`. |
| main `func_8001DD88` | 15 / 1275 | Absolute stream addressing versus configured -G32, plus alias-sensitive stores; no D1 setting or private alias change. `mainrule1`, `retry4a`, prior `solsw17`. |
| st0e `func_801081AC` | 34 / 1295; 276/300 | Typed target/direction and complete-arm duplication already tried in prior `solsw11`/`solsw16`; no new allowed form identified. |
| main `func_80037440` | 44 / 2560; 240/244 | Mixed gp byte/word accesses and small-data ownership. Earlier structural cut failed; no D1 change. `mainretry2`, prior `solsw10`/`solsw17`. |
| st0e `func_8010714C` | 75 / 4176; 728/772 | Missing frame area still lacks one genuine original sibling covering the entire interval. `stagebig1`, prior `solsw11`/`solsw16`. |
| main `func_80035C90` | 226 / 18654; 584/988 | Expanded form requires unsupported frame gaps; no pad/reused unrelated donor. `maintwelfth1`, `mainrule1`, prior `solsw10`/`solsw17`. |

The st05 baseline was compiled from the saved original source through `configure.cc_stages` via
`gprobe.compile_c`, with the real source's compiler settings, and scored with `diff.diff_function`
against the current linked addresses. Other baseline commands were `tools/diff.py FUNC --unit UNIT
--nonmatching`. Missing expected objects were generated locally with `make expected`. The sandbox
blocked the legacy compiler with `Bad system call`; successful compiler runs used the authorized
outside-sandbox path. No source failure is inferred from that infrastructure error.

No unresolved form is committed as MATCHING. Questions: none. Full final checks, exact review tip,
remaining family copies and elapsed times are recorded in `.team/m7-solsw30-report.md`.
