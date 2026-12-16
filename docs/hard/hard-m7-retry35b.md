# m7-retry35b r1

The table records normal linked PS1 measurements after making the existing types, declarations and helpers visible and temporarily selecting each C body. The size is compiled / original symbol bytes. The score is from the address-resolved `tools/diff.py` comparison. Each row remains FUNCTIONAL. The source bodies and existing fixture registrations were preserved.

| Unit and function | Bytes | Diff lines / score | Probe and remaining difference |
| --- | ---: | ---: | --- |
| main `func_80018534` | 812 / 796 B | 143 / 6418 | One shared `Pt16` typedef. The stack frame and save sequence still differ. |
| main `func_8001AEF0` | 1028 / 1024 B | 19 / 235 | Expose the existing `D_80098788` byte. The sequence-loop registers and reverb update still differ. |
| main `func_8001B89C` | 676 / 688 B | 69 / 4409 | Expose the existing `D_800AD14E` halfword declaration. The frame and CD stop path differ. |
| main `func_8002235C` | 1532 / 1848 B | 455 / 44254 | Expose the existing inline `Tile_faces`. The linked body has different scratchpad/GTE scheduling and a different stack frame. The triage object had unresolved calls. |
| main `func_800272D0` | 908 / 936 B | 137 / 6085 | Expose the PS1 display-buffer address word `D_80098934`. Register allocation and primitive setup still differ. |
| main `func_80027D94` | 464 / 484 B | 31 / 1360 | Expose the existing bias word `Draw_ot_bias` and `MESH_RTPT3`. The target has a frame and an early mesh-pointer copy missing from the C output. The existing packed word store remains refused (D14). |
| main `func_8002C0C4` | 1656 / 1744 B | 279 / 7960 | Expose the existing `stg_shade` macro. The linked body has a different frame, live registers and colour calculation. The triage object still contained unresolved calls. |
| main `func_8002C8CC` | 320 / 324 B | 47 / 1858 | Re-measured the unchanged FUNCTIONAL body with `Shadow_queue_count_view` in m7-calleetype1 (`tools/diff.py func_8002C8CC --nonmatching`). The separate scratch PS1 probe using the real `Shadow_queue_count` scalar measured 24 / 1003 at the same size. The length/bounds registers and queue stores differ. The PC fixture tests queue overlap through the existing alias. |
| main `func_8002EE90` | 1304 / 1304 B | 110 / 1153 | Expose the existing actor-pool storage and in-use words. The occupancy loops and pool-base registers differ. |
| main `func_80038894` | 2628 / 2616 B | 170 / 1985 | Expose the camera tuning scalars and `func_80039A38` prototype. The frame and camera-update path still differ. |
| main `func_8003A264` | 336 / 336 B | 5 / 75 | Expose the camera-target words and tuning scalars. The follow-distance load still moves ahead of the 0x200 stores. The existing `Vec16` cast over a word array needs a supported copy form before promotion. |
| main `func_8005B5D8` | 648 / 644 B | 3 / 305 | Expose the existing `MojiDB` ordering-table layout. cc1 reloads the display-buffer pointer in the final link sequence. |
| st0a `func_80110D60` | 764 / 764 B | 103 / 2300 | Measure the st0a representative first with the existing four-halfword ring table exposed. The frame, saved registers and ring calculations differ. |
| st0b `func_80110540` | 764 / 764 B | 103 / 2300 | Expose the existing four-halfword ring table. The st0b result repeats the st0a frame and register differences. |
| st17 `func_80111780` | 764 / 764 B | 83 / 2138 | Expose the existing 8-byte ring-row type and table. The frame size agrees, but the saved registers and packet loop differ. |
| st19 `func_8010ABC0` | 764 / 764 B | 103 / 2300 | Expose the existing 8-byte ring-row type and table. The frame and registers still differ. |
| st1a `func_80122FA0` | 436 / 436 B | 8 / 40 | Expose the existing `StgFade` declaration and four-argument callee prototype. A multiply result uses `t2` in the target and `v0` in the compiled body in each of the four channels. |
| support `func_801DA7DC` | 856 / 892 B | 195 / 11631 | Expose the existing support draw helpers and packet field macros. The frame, saved registers and packet access sequence still differ. |

## Farm searches

One job per near miss. Each job used 8 cores, a 1,200-second worker cap and a 1,800-second client deadline from worker start. The score columns here come from the permuter. The linked measurements above use `tools/diff.py`.

| Function | Job / node | Result | Permuter seed → best | Candidate |
| --- | --- | --- | ---: | --- |
| `func_8001AEF0` | `lu7j4x2h` / big-box | cap, 1,200 s | 215 → 110 | Preserve the reverb address for the final store. |
| `func_8002C8CC` | `lu7jbf7j` / aramis-farm | cap, 1,201 s | 960 → 205 | Wraps the queue height store in a `do…while (0)` scheduling block. It also uses the scalar probe seed. |
| `func_8003A264` | `lu7jbo28` / big-box | cap, 1,200 s | 235 → 160 | Moves the distance store after the follow-distance and height stores. The cast over the word array remains. |
| `func_8005B5D8` | `lu7j7rdy` / aramis-farm | cap, 1,200 s | 305 → 300 | Adds an inline buffer lookup to part of the ordering-table link. Three linked lines still differ in the original body. |
| `func_80122FA0` | `lu7j7i53` / aramis-farm | rc 0, 3 s | 40 → 0 | Changes the real `void func_800318D8(u8 *)` prototype to return `volatile short`. With the real prototype the linked result is 8 lines, score 40. |

Two scratch variants were checked with the normal linked comparison. The single reverb-address read for `func_8001AEF0` reproduced the earlier 1,024 / 1,024 B result with 13 differing lines and score 110. The sequence loop still differs. An explicit display-buffer read after the final `SetDrawMode` in `func_8005B5D8` gave 652 / 644 B, 21 lines and score 729. The report table uses the original body figures, with the scalar substitution noted for the queue routine.
