# m7-retry34d r1 FUNCTIONAL retries

Baseline `2bf736f2190e25ebbf53b07d9a708582d5a26d27` on `farmhits`.
Scratch comparisons use the configured US compiler and the linked ELF for
symbol addresses. Figures give differing lines and the diff score. The B1
permuter uses a separate object score.

## Measured tries

| Function | Unit and original size | As written | Forms measured and disposition |
|---|---|---|---|
| `func_80045FE4` | main/stage_fx, 36 B | 2 / 260 | Separate result and named table selector both 2 / 260. The target has a dead `v1` result copy. No defined plain form found for the copy and return delay slot. |
| `func_80100A7C` | st16/flight_scene_cues, 168 B | 14 / 110 | Separate child pointers 14 / 115, early flag read or reused clear mask 14 / 110, compound updates 14 / 655. The player byte through its global or the cast only at use gives 27 / 844 and 164 B. Keeping the original player pointer live across the call uses D7 and still misses. |
| `func_80042094` | main/actor_actions, 192 B | 27 / 752, 184 B | Reorder mask reads 27 / 752. Separating the button tests gives 29 / 1152, zeroing the result in the no-turn arm 23 / 1037 at 188 B, guard-return 37 / 1557, and a common animation call 33 / 2081. The held mask placement and saved-register frame still differ. The historical one-line form writes a nonzero held mask on the no-turn arm. |
| `func_801003A0` | st15/epilogue, 256 B | 20 / 1320, 264 B | Shared clear mask 17 / 665, copying the two f38 halfwords into a word with `memcpy` 25 / 1107, and assembling the high half first 20 / 1320, all 264 B. The historical match reads f38 through the refused whole-field view. A matching typed f38 layout remains open. |
| `func_80017B24` | main/cd_loader, 268 B | 23 / 305, 260 B | Guard return 23 / 305, two named primitive pointers 37 / 1665, and reusing the first RGB buffer load 29 / 975 at 244 B. The target's leaf frame has no stack accesses. The same-file 0x18 frames all save registers at 0x10 or 0x14 and make calls. Historical Q4 pad attempts still differ in register allocation. |
| `Stg_entry_setup` | st01/title_screen, 340 B | 9 / 480 | Early word store and scalar carry both 9 / 480. Early table pointer 0 / 0, normal linked MATCH. **FAKEMATCH candidate (ruling pending)**, F354. |
| `Stg_entry_setup` | st02/opening_flight_scene, 340 B | 9 / 480 | Early word store and scalar carry both 9 / 480. Early table pointer 0 / 0, normal linked MATCH. **FAKEMATCH candidate (ruling pending)**, F354. |
| `Stg_entry_setup` | st07/attract_demo, 348 B | 9 / 480 | Early word store and scalar carry both 9 / 480. Early table pointer 0 / 0 in scratch with the inherited area-7 overrun. Explicit area-7 handling yields 35 / 1360 by itself and 28 / 1170 with F354, both 368 B. The byte-identical form is excluded by the bound-overrun ruling. |

The three entry routines share the same rectangle and scratchpad store order.
St07 adds a final call and supports eight areas. Its first lookup,
`D_80105658`, has seven words in `asm/us/ovl/st07/data/data.data.s`.
The PS1 word used at index seven belongs to `D_80105674` and is `0xFF`.
The explicit area-7 form passes that value to `PS1_P_LOW`, preserving the
known route into `func_80022FD4`.

The title path selects area 0 in st01. St02 has four entries, as recorded
in `docs/pc-stagecards.md` and its first lookup table. For these two
copies, form `&TABLE[D_800C1B61[0]]` before the store at scratchpad `0x48`, then read that word for `0x50`. The table is
`D_80100DA4` in st01 and `D_80106968` in st02. This is the F354 early
pointer ruled out of MATCHING on 2026-11-03. Both edited bodies matched with
`tools/diff.py Stg_entry_setup --unit st01/title_screen` and the corresponding
st02 command after linking the overlays normally. The original sources
and linked overlays were restored.

## Review follow-up

The original brief mistakenly skipped whole files changed on open branches.
The section rule permits those files and checks for game-code conflicts
after each function commit. The six retries below use baseline
`09f1c7d401cb9daa4c941b1fe790565616d7b1f0`.

| Function | Unit and original size | As written | Forms measured and disposition |
|---|---|---|---|
| `func_80057A24` | main/collide_moji_hud, 112 B | 11 / 520, 120 B | Reading the scene flag before saving the cursor gives 4 / 170 at 116 B. Naming the selector or table value ties it. Farm job `lrcvwtfg` (8 cores, 1200 s budget) went from 170 to 0 in 14 iterations by changing the declaration of `func_8001DA8C` from `void` to `char`. That conflicts with the shared callee's signature. Stays FUNCTIONAL. |
| `Stg_actor_reaction_begin` (D10) | st13/objects_and_actors, 180 B | 8 / 338, 168 B | Direct signed fields and a byte representation of the tint give 13 / 573 at 168 B. Taking the declared timer's address and forming the tint byte address after the call gives 12 / 373 at 168 B. Forming both addresses early gives 2 / 10 at 180 B. Farm job `lrhhk6fu` (8 cores, 1200 s) held at 10 after 75,165 iterations. The target saves the base at +0x348 and writes at +0x3F from there. The declared +0x348 member ends before the timer, so a view spanning both would fall outside D7 R2. Stays FUNCTIONAL. |
| `func_8005D6E8` | main/collide_moji_hud, 216 B | 48 / 4530, 124 B | Typed row cursor 48 / 4875 at 132 B, indexed search with a shared found path 45 / 4290 at 128 B, byte clear through the row representation 47 / 4750 at 120 B, and member clears 52 / 5935 at 208 B. The target uses a separate +0x20 relocation for the object word, eight word clears across mixed fields, and an unused 8 B frame. The typed row and byte clear avoid a cross-object view, cast word stores and frame forcing. Stays FUNCTIONAL. |
| `func_80037440` | main/fog_chase, 244 B | 38 / 2515, 240 B | Mapped signed indices with `memset` give 46 / 2315 at 276 B, and explicit byte clears give 54 / 4025 at 352 B. Both preserve the negative offsets exercised by the fixture. Neither emits the four distinct GP-relative word stores into the byte counters. A word view of the counter array or an unproved split of its storage would change the declared layout. Stays FUNCTIONAL. |
| `func_8005AB78` | main/collide_moji_hud, 304 B | 46 / 1515, 300 B | Direct slot access and the unsigned-byte switch tie the baseline. Separate state guards give 51 / 2265 at 296 B. The target rereads the state and cursor and interleaves the global flag update with the corner loads and stores. The repeated field reads give no distinct use under D7. Stays FUNCTIONAL. |
| `func_8005B85C` | main/collide_moji_hud, 304 B | 24 / 2130, 296 B | Shared return with defined cursor wrap and the early flags load both tie the baseline with `PS1_ORDER` intact. Removing the barriers also ties on PS1, where they are no-ops. On PC the fixture exercises overlap with the global flag, so its ordering still matters. Separate state guards give 31 / 2995 at 288 B. The PS1 compiler combines state and cursor reads and changes the order of the global write and corner stores. Stays FUNCTIONAL. |

## B1 near-misses

`func_80012A5C` still measures 2 / 10 at the original size. Both lines
come from one literal relocation, `.rodata+0x40` versus `.rodata+0x0`.
The related `func_8001246C` `INCLUDE_RODATA` remains in place. This
is a translation-unit data ordering issue, so it did not get a permuter job.

The searches each used eight farm cores. The final iteration count comes
from the permuter log. A budget expiry is the expected search termination.

| Function | Scratch baseline | Farm job and budget | Farm base → best, iterations | Disposition |
|---|---|---|---|---|
| `func_800137D4` | 8 / 250 | `lp6bgb4a`, 900 s | 120 → 110, 28,194 | The best variant shifts a negated signed value. It is undefined for a nonzero ordering-table selection byte. The original-sized scratch form still differs in the ordering-table expression's load schedule and registers. |
| `func_8003EEC0` | 1 / 200 | `lp3ivu65`, 900 s | 200 → 175, 23,097 | The best variant overwrites the target address with a call result before the target is used by `func_8003129C`. The pointer-local and early-mask variants scored 190 and 195. |
| `func_80046008` | 2 / 260 | `lp3ikqjp`, 900 s | 160 → 160, 37,848 | The twin of `func_80045FE4` also differs at the dead result move and stack restore slot. |
| `func_80110630` | 1 / 200 | `lp3ieyy3`, 900 s | 200 → 5, 30,787 | One score-5 variant reads an uninitialized callback argument and the other inserts identical branches absent from the target. The original differs at the callback argument move in the delay slot. |
| `func_80117B0C` | 1 / 5 | `lp3io085`, 900 s | 5 → 5, 56,771 | The reload of `rec->f08` uses `s0` and the target uses `a0`. |
| `func_80039E50` | 8 / 140 | `lp3incdx`, 1200 s | 605 → 200, 50,215 | Moving the camera's `0x200` store below the position and `0x96` stores still misses. Prior typed camera-field variants tied the scratch baseline. |
