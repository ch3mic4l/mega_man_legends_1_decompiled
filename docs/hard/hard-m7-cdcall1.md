# m7-cdcall1 r1: CD call boundaries (tail-census trial 4)

Task m7-cdcall1 r1 (lane decomp, 2026-12-17, BASE `3d79a245d5`). Census section: `docs/hard/tail-census.md`, "### 4. Separate
the conversion pointer from later CD requests". Read first: `docs/hard/hard-m7-cdshape1.md` (the address-rebuild mechanism and
its `absolute_externs` proof for `Cd_read_buffer_start`).

## Result

No match, no committed body change: `Cd_state_read_range`, `Cd_read_buffer_start` and `Cd_state_read_chunks` stay FUNCTIONAL as
at BASE. Every plain-C separation of the conversion pointer or the result pointer leaves cc1 keeping the address of `Cd_result`
live in `s0` across the requests (the census's stop condition), and every such form is equal or worse. The first differing
decision in `Cd_state_read_range` is the same one cdshape1 found in `Cd_read_buffer_start`: CSE of `&Cd_result` into a saved
register where the target rebuilds it (`lui`/`addiu`) before each `Cd_control_b_retry`. That rebuild is cc1's small-data cost
choice, reachable only through the refused `absolute_externs` route (F032-Q1 (b); cdshape1, "The mechanism"). Since no
distinction succeeded, nothing was carried to `Cd_state_read_chunks` (census: "apply a successful distinction").

## Call-by-call table (address uses of `Cd_result` per function)

| Function | Tier | `Cd_result` uses on one path | Target | Our cc1 |
|---|---|---|---|---|
| `Cd_state_read_buffer` (census control) | MATCHING | none (no CD request in its body) | - | - |
| `Cd_loader_init` (the census's `L2313` link now lands here) | MATCHING | 1 call | `lui`/`addiu` once | same |
| `Cd_ring_read_start` (second control) | MATCHING | 1 call (conversion through the local `read_position`, request names `Cd_read_loc` again) | rebuilt | same |
| `Cd_pause_plain`, `Cd_pause_drive` | MATCHING | 1 call each | rebuilt | same |
| `Cd_state_read_range` | FUNCTIONAL | 3 calls (`0xD` filter, `2` pos, `0x1B`) + 1 byte read | rebuilt before each call, byte read via `lui`/`lbu %lo` | `s0` saved, `move a2,s0` x3, `lbu 0(s0)` |
| `Cd_read_buffer_start` | FUNCTIONAL | 2 calls + `Cd_read_loc` twice | both rebuilt per call | `s0` / `s1` saved |
| `Cd_supervise` | FUNCTIONAL | 2 calls + 2 byte reads | (not measured here) | - |

Every matching control uses the address once on its path, so it never faces the CSE choice; every function that uses it two or
more times is FUNCTIONAL. The pointee reads and clobbers between the calls (the filter and position stack buffers, `CdIntToPos`)
do not matter: the calls clobber `a0`-`a3`, and cc1 keeps the address in a callee-saved register because it costs two
instructions to rebuild under the project's -G view.

## Trials (project compiler and flags, gate D1)

Harness: one BASE-body edit per form, `tools/diff.py FUNC --nonmatching --unit main/game_80017618 --by-name`. Counted run: MJS
`261217-054818-4b0766` (rev `cbe8cbcfd4`, code-portable, prep `261217-052723-385ab9`). An earlier run `261217-053109-c1d0d2`
(rev `69e72b20b2`) printed no results (my harness ran before `ninja` built the expected objects) and is not counted; the codesnap
attempt `261217-045506-f6c61d` failed on a short rev (my error) and was redone as `261217-050004-11878d`. Lines = differing lines
by name, excluding nothing; the `i` lines (static-symbol offsets `.text+N`) are in every count, the base included.

| Form | Change from BASE | Lines | Size (built / target) | Score | First changed decision |
|---|---|---|---|---|---|
| r_base | BASE body | 22 | 680 / 688 | 960 | `lui/addiu s0,&Cd_result` before the first call (target: `a2` per call); `addiu a1,sp,0x18` hoisted |
| r_res_pre | `u8 *res = Cd_result;` before the `D_80098B42` test, used by the first request only | 24 | 680 / 688 | 1,310 | the address is taken into `s0` before the branch (`addiu s0` at `433c`), still live across all three calls |
| r_res_pre_all | the same local for all three requests | 24 | 680 / 688 | 1,310 | same as r_res_pre |
| r_res_c2 | the local taken at state 2 entry, before the tick test | 23 | 676 / 688 | 1,400 | `lui/addiu s0` moved to `4304`, before the tick branch; one fewer delay `nop` |
| r_res_byte | the status byte read through the local, calls name the global | 24 | 680 / 688 | 1,310 | same as r_res_pre: cc1 merges local and global into one `s0` |
| r_pos_pre | `u8 *loc = pos;` before the branch, `CdIntToPos(..., loc)` | 32 | 692 / 688 | 1,674 | an extra saved register (`s1` for `sp+0x10`), frame 4 B larger |
| r_conv_first | `CdIntToPos` first, then the end sector, then the filter | 61 | 684 / 688 | 3,104 | extra saved `s1`; the `0xFFFFFF` mask held in `s0` (`lui s0,0xff`) |
| r_end_after | `CdIntToPos` before the end-sector store | 58 | 696 / 688 | 2,708 | two extra saved registers (`s1`, `s2`) |
| b_base | `Cd_read_buffer_start` BASE body | 22 | 232 / 228 | 1,248 | (= cdshape1's project cell) |
| b_ring | `u8 *loc = Cd_read_loc;` before `lba`, used for `CdIntToPos` (the `Cd_ring_read_start` shape) | 22 | 232 / 228 | 1,248 | none: identical code to b_base |
| b_ring_late | the same local taken after the `lba` load | 22 | 232 / 228 | 1,248 | none: identical code to b_base |
| k_ring | control `Cd_ring_read_start`, unchanged | 5 | exact | 25 | only `i` lines (static offsets): matches |
| k_buf | control `Cd_state_read_buffer`, unchanged | 7 | exact | 35 | only `i` lines: matches |

Refuted forms not repeated (cdshape1, Step 2): labels before calls, `&Cd_read_loc[0]`, re-read `lba`, per-call blocks with own
address locals, `if (1)`, `do/while(0)`, `0` for `NULL`. No new extern, `volatile` or flag override was tried (census rule).
No permuter run: the section asks for none, and cdshape1's two `Cd_read_buffer_start` runs found only a style device.

## Next

- All three functions share one mechanism. The only measured route is cdshape1's `absolute_externs` cell (4 lines at the exact
  size for `Cd_read_buffer_start`); it needs a ruling that lifts F032-Q1 (b) for `src/main/game_80017618.c`. Not measured here
  for `Cd_state_read_range` (it would be the first trial after such a ruling).
