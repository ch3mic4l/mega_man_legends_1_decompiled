# PC port: sanitizer sweep of every stage start (m7-sansweep1)

Task m7-sansweep1 r1 (lane swfix, 2026-11-11). The 145 starts of decomp's lowcur1/stagefix3 list (one save card per stage, area and
spawn position, 27 stages) were each run for 20,000 frames under ASan+UBSan, with the six Continue presses (`cd:9+400` START,
`cd:9+700` DOWN, CROSS at `cd:9+800/1100/1300/1500`).

**Summary.** 138 starts reach the frame bound with no sanitizer report. There is one distinct report, R1: an ASan
stack-buffer-overflow in st06 that hits 2 starts. It is fixed, and both starts now reach the bound clean. The 5 other stops are the
two known card artifacts K1 and K2, where the PS1 stops too. UBSan reported nothing and LeakSanitizer reported no leaks. No
suppressions exist, so none was hit.

## Method

- **Program.** `pc_game` from the sanitizer tree (`make pc-san`, `-fsanitize=address,undefined`) of master at `1a73671ce`.
  - It was built in a scratch worktree on the farm (`tools/pc/pc_farm_build.py`, gcc 13.3, glibc 2.38).
  - That build had one local change: `-fsanitize-recover=undefined` in place of `-fno-sanitize-recover=undefined`. With it, UBSan
    goes on after a report (`UBSAN_OPTIONS=halt_on_error=0`) while ASan still stops at its first report.
  - The binary links only UBSan's recovering handlers (no `__ubsan_handle_*_abort`).
- **Runtime options.**
  - `ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1`.
  - `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=0`.
  - `MML_PC_MISSING=abort`, no audio, a state sample every 250 passes (`--jev-log --jev-step 250`).
- **Where it ran.** One 8-core farm job ran 8 starts at a time: 145 starts in 15 min 41 s.
- **Cards.** The cards are game data. They were never committed and were removed from the farm afterwards.
- **Re-runs after the fix.** The two R1 starts were run again on this branch's own sanitizer build, which halts on UBSan.

## Results

"Frames reached" is the end pass for a run that ended, or the last 250-pass sample before an ASan stop.

| stage | starts (area) | frames reached | sanitizer reports / stops |
|---|---|---|---|
| 0 | 3 (1, 2, 3) | 20,001 | none |
| 1 | 4 (0, 1, 2, 3) | 20,001 | none |
| 2 | 4 (0, 1, 2, 3) | 20,001 | none |
| 3 | 9 (0, 1, 2, 3, 4, 5, 6, 7, 8) | 20,001 | none |
| 4 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |
| 5 | 5 (0, 1, 2, 3, 4) | 20,001 | none |
| 6 | 6 (0, 1, 2, 3, 4, 5) | >5,000 (ASan stop) / 8,706 / 20,001 | area 0: ASan R1 (fixed) after 5,000; area 2: ASan R1 (fixed) after 5,000; area 5: stop K1 at 8,706 |
| 8 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |
| 9 | 9 (0, 1, 2, 3, 4, 5, 6, 7, 8) | 20,001 | none |
| 10 | 1 (0) | 20,001 | none |
| 11 | 8 (0, 1, 2, 3, 4, 5, 6, 7) | 20,001 | none |
| 12 | 4 (0, 1, 2, 3) | 20,001 | none |
| 13 | 3 (0, 1, 4) | 20,001 | none |
| 14 | 3 (0, 1, 2) | 20,001 | none |
| 15 | 4 (0, 1, 2, 3) | 20,001 | none |
| 16 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |
| 17 | 1 (0) | 20,001 | none |
| 18 | 5 (0, 1, 2, 3, 4) | 5,059 / 20,001 | area 1: stop K2 at 5,059; area 2: stop K2 at 5,059; area 3: stop K2 at 5,059; area 4: stop K2 at 5,059 |
| 19 | 14 (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13) | 20,001 | none |
| 20 | 5 (0, 1, 2, 3, 4) | 20,001 | none |
| 22 | 3 (0, 1, 2) | 20,001 | none |
| 23 | 4 (0, 1, 2, 3) | 20,001 | none |
| 24 | 3 (0, 1, 2) | 20,001 | none |
| 25 | 4 (0, 1, 2, 3) | 20,001 | none |
| 26 | 17 (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16) | 20,001 | none |
| 28 | 2 (0, 1) | 20,001 | none |
| 29 | 6 (0, 1, 2, 3, 4, 5) | 20,001 | none |

## Reports and stops

- **R1: ASan stack-buffer-overflow, a WRITE of size 4 in `func_8002DC84` (`src/main/game_8002D004.c:459`).**
  - Call path: ← st06 `func_8011ADD0` (`src/ovl/st06/text_80117290.c:1771`) ← `func_80017478` ← `func_80015DB4` ←
    `Game_play_state`.
  - First seen: stage 6 areas 0 and 2, between passes 5,000 and 5,250.
  - **Cause.** `func_8002DC84` builds a four-word descriptor (`Word4`) at its first argument. `func_8011ADD0` declared that buffer as
    `s32 words[3]`.
  - **What the PS1 does.** The asm puts `words` at `sp+0x18` and `s0` at `sp+0x28`, so the fourth word lands in an unused frame slot
    at `sp+0x24`. It is harmless there. On the PC it writes past the array.
  - **Other callers.** Every other caller (st02, st08, st17, st18, st1b, st1e) already passes `s32[4]`.
  - **Fix.** `words[4]` (commit `3c4e7148c`, one line). `make check` is unchanged (byte-identical). After the fix, stage 6 areas 0
    and 2 run to pass 20,001 with no report.
- **K1: stage 6 area 5 stops at pass 8,706 (known card artifact).**
  - The PC stops on `ps1_to_host: 0x87654321` in `func_8002FA38` ← `func_8002F9C4` ← st06 `func_8011E7E8`. This is not a sanitizer
    report. The plain build stops at the same place.
  - docs/pc-stagecards.md on master already explains it: Redux misses the same entry lookup at pass 8,702 and stops with a store
    address error on the game's own not-found trap.
- **K2: stage 18 areas 1 to 4 stop at pass 5,059 (known card artifact).**
  - The PC stops on `pc_ps1_fn: R4: ... is not a function entry`.
  - The cause is the one-word entry table of `docs/hard-m7-sweep72.md`: these areas do not exist.

## How to reproduce

Build the sanitizer tree with UBSan recovering, then run each start with the options above. The command per start:

```
build/pc-san/pc_game --cue disks/us/MML.cue --exe-sha1 <exe sha1> --card1 <card> --card1-scratch \
  --press cd:9+400 START --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS \
  --press cd:9+1300 CROSS --press cd:9+1500 CROSS --frames 20000 --no-audio --jev-log build/sw/<tag>.jev --jev-step 250
```

- To get UBSan recovering, set `SAN_LINK_FLAGS` in `tools/pc/configure_pc.py` to `-fsanitize-recover=undefined`, in a scratch copy
  only.
- The cards come from decomp's lowcur1 card list (`docs/pc-stagecards.md`).
