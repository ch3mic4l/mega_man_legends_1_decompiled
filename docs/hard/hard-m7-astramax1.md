# F216 · st17 `Stg_spawn_linked_records`

F216 remains FUNCTIONAL. The earlier 17-line result reproduces in the by-name comparison. Linking that same C in the ordinary st17 overlay gives 30 differing lines and a 1,104-byte function against a 1,096-byte target. The owner already occupies the target's saved register in both stock and the 17-line form.

## Register allocation

MJS `261205-171317-7f97c7` retained cc1's local allocation, global allocation, common-subexpression and scheduling dumps under `work/f216`. In `A00_stock.lreg` and `A00_stock.greg` the following live ranges explain which pointers get saved registers.

| Value | cc1 pseudo | References | Live length (instructions) | Calls crossed | Assigned register |
| --- | ---: | ---: | ---: | ---: | --- |
| Owner | 72 | 6 | 147 | 5 | `$s1` |
| First record | 73 | 36 | 63 | 0 | `$a2` |
| Camera record | 75 | 28 | 33 | 0 | `$a2` |
| Pod record | 76 | 42 | 70 | 2 | `$s0` |

The pod lives across two HUD calls. Reusing the first pointer for all three records gives pseudo 73 a 166-instruction range with 106 references across those two calls. It takes `$s0`, and the owner keeps `$s1`. That form rises to 112 differing lines by name. Reversing declarations, scoping the camera and pod separately, or copying the owner before the pool call each leaves the stock result at 23. Copying the owner after the call gives 22 at 1,096 bytes. Reading its kind before the call gives 30, and taking the level address before the call gives 27.

## First record and growth branch

The 17-line artifact from fablepass11 (`v11_second_jump`, MJS `261205-065239-55c1c6`) adds an owner test to the reset condition. Its replay is `A01_published17.patch`. The extra test costs two instructions. The stock compiler shares the literal one between the first record's header and the growth animation. Pseudo 82 spans 98 instructions and gets `$a3`. In A01, the header's shorter range gets `$v1` and growth materializes one in `$v0`.

The first record also differs in instruction order. The copied kind store's only true input is the owner's byte load. cc1 can move the store past the velocity clears and reload x just after clearing it. The target stores the kind between clearing x and initializing y. The fixed-point calculation later reloads x followed by z. Computing the growth animation from the already observed kind shortens the header literal's life, but puts a predicate in the signed clamp's delay slot. Both camera and pod agree with the target from HUD initialization onward in that form.

| Source form | By-name differing lines | Ordinary linked differing lines | Linked score | Built bytes |
| --- | ---: | ---: | ---: | ---: |
| Stock | 23 | 25 | 625 | 1,092 |
| Replayed 17-line form | 17 | 30 | 740 | 1,104 |
| Growth animation from the observed kind | 15 | 15 | 670 | 1,096 |
| Write the growth animation in both signed clamp arms | 17 | 17 | 680 | 1,096 |
| Retest the allocated pointer for the growth animation (diagnostic) | 13 | 13 | 660 | 1,096 |

These links are in `work/f216-link/summary.tsv` of MJS `261205-173859-f11607`, with a C patch per form. Each built `build/us/ovl/st17.elf` with the candidate in the normal translation unit, then ran `tools/diff.py Stg_spawn_linked_records --unit st17/air_battle_timeline`. A single-statement F1 around the y-position store gave nine linked lines with the observed kind and seven with the pointer diagnostic. In the next by-name set, x/y/z source order for the fixed words and the observed kind gave six lines, score 420 (`261205-173518-269373`, `work/f216-e/forms/F1_y_fixed_xyz--anim_kind.patch`).

The December 5 full-unit trials covered 21 individual forms plus 504 combinations (`261205-171317-7f97c7`), 251 of 253 compiled forms (`261205-171940-64cee8`), 399 (`261205-172459-e6d934`), and 388 (`261205-173518-269373`). The last set included C90-scoped repairs for the two rejected declarations. These counts include controls and distinct C forms with identical code. Two portable permuter seeds reproduced their raw scores of 606 and 3,815, but the workers stopped at the text/relocation fingerprint check before searching. Neither seed yielded a measured candidate.

## December 7 ordinary links

MJS `261207-113655-4e87c5` compiled 624 distinct C forms at `4fe6659fea21052f5aa311dbe3851968f672d283`. The trials varied the kind copy, z clear, rotation and velocity clears, three fixed-point stores, and the growth animation. Seven selected forms went through the normal st17 link. In the job's `work/f216-resume/` directory, `forms/` holds the C patches, `scores.tsv` all 624 measurements and `linked.tsv` the seven link results.

| First record and growth animation | Linked differing lines | Linked score | Built bytes |
| --- | ---: | ---: | ---: |
| x/y/z fixed-point stores, literal animation | 25 | 640 | 1,092 |
| x/z/y stores, literal animation in both clamp arms | 17 | 680 | 1,096 |
| x/y/z stores, single-store F1, animation from the observed kind | 6 | 420 | 1,096 |
| x/y/z stores, single-store F1, animation from the successful allocation | 4 | 410 | 1,096 |

In the four-line diagnostic, the compiler clears z before reloading x. The target reloads x first. The only later difference is the growth-clamp delay slot, where the compiler retests the non-null allocation and the target loads the literal 1. The six-line form also keeps the kind live into the clamp. These controls explain the remaining scheduling and literal-lifetime differences. None of the ordinary links matched.
