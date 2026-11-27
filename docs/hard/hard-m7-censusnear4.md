# m7-censusnear4 r1

The pool contains 24 rows from `.team/functriage4.tsv`. The [disposition table](hard-m7-framesib4.md#m7-censusnear4-r1) records the newest row cited by the census, the historical figure and the outcome for each function. The merge baseline is `d59f3bf3d2fdf9610f943e50772b57edba22f1e3`. The branch exclusions each had both a file diff against master and a non-merge commit touching that file on the named branch.

Two functions move tiers, totaling 592 target bytes. Twelve remain FUNCTIONAL (7,672 B) and ten are branch exclusions (4,144 B). `tools/families.py` confirmed the shared 300-byte `Stg_actor_init` body in st09 and st1a, with a third instance in st14 outside the pool. The 56- and 88-byte main rows differ. The 748- and 1,252-byte st0b rows also differ and received separate searches.

## Linked matches

- **st1c `func_80102E3C`** (276 B, MATCHING, `22f94a989`, names in `07b612d00`). Dispatch through `D_80104478[0]` selects the initializer for this record. Its allocation and release use the state-2, 0x3C0-byte actor pool. The kind-specific motion view covers 0x14 through 0x63 in that slot. Its second fixed-position vector starts at 0x34 and its second rotation starts at 0x5C. The body uses named coordinate, byte and scale stores. It takes the address of `D_80104460` and reads no table entries. The normal linked body matches.
- **st1a `func_80116874`** (316 B, FAKEMATCH, `9691554a6`). The kind-0x11 path and its 0x5A4-byte slot establish the motion fields in the same initial range and the pursuit work at 0x4E0 through 0x51B. The 16-byte pursuit member is the argument to `func_8003648C`. That callee reads the actor halfword at 0x56 and the pursuit block. The caller writes the result at 0x4F0. The assembly table at `D_80132AEC` contains seven handler entries ending at 0x80132B04. Its separate following symbol starts at 0x80132B08. The initializer sets mode 0 and the mode transitions stay in 0 through 6. The nearby 7 and 8 are animation arguments. The fixture now uses the same seven-entry extent. The typed form with the pursuit address computed after `func_801169B0` gives 16 differing lines, score 364 (304/316 B). Moving only that address before the call reproduces the saved-register schedule. This is D7 under the edited-body FAKEMATCH ruling. The normal linked body matches.

## FUNCTIONAL measurements

Each figure gives differing lines, score and built/target bytes from the fresh, address-resolved `tools/diff.py --nonmatching` comparison. A tied baseline is printed once. The table records the attempted C forms alongside the retained body. Farm scores below use the permuter's own comparison.

| Function | Baseline (lines, score, B) | Allowed-form trial (lines, score, B) | Remaining issue |
|---|---|---|---|
| `st1a:func_80121ED4` | 22, 1650, 300/300 | 28, 1808, 292/300 | Unsigned subtraction and separate clamps preserve the signed clamp cases. The draw-base register and clamp schedule still differ. |
| `st09:Stg_actor_init`, `st1a:Stg_actor_init` | 24, 1700, 292/300 each | 30, 1742, 292/300 each with named pairs. Moving the f74 clear after fB2 gives 23, 922, 304/300 in the st09 representative. | Named halfword pairs at 0x35C, 0x368 and 0x36C and a split 0x378 store preserve the individual 0x74 byte store. The descriptor extent, real 0x358 word and the four clears between the fB2 store and the second lookup still need resolution. |
| `st0d:func_801042D0` | 22, 548, 364/372 | 26, 1048, 376/372 | Named fBC/fBE and 0xC8 clears leave two duplicate stack arguments and the undefined a3 input in the target call. |
| `main:func_800267AC` | 22, 823, 416/416 | 22, 823, 416/416 | The walk uses the typed model slots at indices 6 through 8. The bitmap cursor and the function-pointer selector still require different scheduling. |
| `st1d:func_8010D27C` | 9, 45, 424/424 | 27, 1209, 408/424 with a direct tail store. Holding the typed halfword address early and using two named halfword stores gives 12, 350, 428/424. | The baseline carries the early tail address and the raw accesses. The typed address trial still changes the store schedule. The descriptor table and cast stores in the raw form also need resolution. |
| `st00:func_8011917C` | 26, 1040, 528/540 | 32, 1365, 532/540 with a flat array. A local palette-bank pointer gives 37, 1460, 520/540. | The flat 112-word palette is backed by 0x80122640 through 0x801227FC. Updating the six copy users preserves element bounds and leaves the copy schedule different. |
| `st17:func_80111AB8` | 24, 215, 664/668 | 24, 215, 664/668 with named pairs. Adding the farm's 16-bit random temporary gives 29, 145, 668/668. | The random masks use bits 0 through 9, so the narrower temporary preserves the result. The address-resolved comparison still shows a different jump-table schedule. The historical local pair copy is refused, and the raw overlay stores and shared byte tables require layout and extent proof. |
| `st0b:func_80105DF4` | 23, 810, 752/748 | 82, 3303, 732/748 | The signed vertical delta local widens the difference. The record domain and index bounds remain unresolved. |
| `st17:func_80115C24` | 25, 625, 1092/1096 | 35, 1325, 1100/1096 with the actual signed level. One F1 around the f04 assignment gives 33, 1120, 1100/1096. | The signed level removes the incompatible pointer view and changes the loads. Isolated F1 trials around f03 or pos.x score 1,330 and 1,320 respectively. |
| `st0b:func_801058E4` | 27, 630, 1252/1252 | 70, 2375, 1224/1252 with saved coordinates and direct yaw. The isolated position pointer ties the baseline. | Signed waypoint indexing and table extent still need proof. |
| `main:func_80060618` | 28, 240, 1252/1256 | 39, 395, 1248/1256 | F1 around one conditional in case 1 widens the difference. The historical 16-line route encloses several statements, outside the F1 ruling. |

## Farm permuter

Jobs used eight cores and a two-minute search cap. The scores below come from the farm's object comparison. Local address-resolved results are in the previous table.

| Function | Job | Seed and result |
|---|---|---|
| `main:func_800267AC` | `nzb4twas` | Typed model slots. Raw score 3,165 substitutes a bitmap read for the function-pointer selector. The first submission, `nz535a5r`, expired in the queue before executing. |
| `st1c:func_80102E3C` | `o09cd6ny` | The typed matching seed started at score 0 and exited normally without producing another candidate. |
| `st1a:func_80116874` | `nze0r0nz` | Typed pursuit view. Raw score 0 exposed the D7 schedule. The landed form retains just that one device and passed the normal linked comparison. |
| `st0d:func_801042D0` | `nzeczsbj` | Baseline. Raw score 335 moves the f01 snapshot before the f0D clear. The target call's stack arguments and unused register input remain unresolved. |
| `st1a:func_80121ED4` | `nzh6zuzt` | Baseline. Raw score 1,200 parks the shift count in a temporary. The clamp and draw-record typing remain unresolved. |
| `st0b:func_80105DF4` | `nzk29whn` | Baseline. Raw score 320 retains raw indexing and introduces a constant condition and an early rotation temporary. |
| `st17:func_80111AB8` | `nzmx7q57` | Named fBC/fBE pair. Raw score 30 narrows the random temporary to 16 bits. The local follow-up scores 145 over 29 lines. |
| `main:func_80060618` | `nzpwizkv` | Baseline. The search returned no better candidate. |
| `st09:Stg_actor_init`, `st1a:Stg_actor_init` | `nzsy0o51` | Baseline, packaged from st09. Raw score 800 moves the f74 clear and changes a void helper to return a volatile byte. The follow-up kept the correct prototype and tested the byte-store move by itself on the typed trial. |
| `st0b:func_801058E4` | `nzvu59vu` | Baseline. Raw score 245 holds a copy of the actor's position pointer and stages a separate z-coordinate temporary. The isolated pointer gives 27 lines, score 630, in the address-resolved comparison. |
| `st17:func_80115C24` | `nzym7u1d` | Signed level. Raw score 890 wraps three assignments as one reload boundary. Splitting the trial into individual F1 candidates leaves at least 33 lines of difference. |
| `st00:func_8011917C` | `o01dta7b` | Typed flat palette. Raw score 920 overwrites the inner-loop index with the bank index, changing the copy and its termination. The local trial keeps both indices and computes a typed bank pointer. |
| `st1d:func_8010D27C` | `o046ltoq` | Named scale and byte fields. Raw score 10 computes the tail halfword address earlier and still casts it to `u32 *` for the store. Testing that address lifetime with two typed halfword stores gives 12 lines and score 350. |
