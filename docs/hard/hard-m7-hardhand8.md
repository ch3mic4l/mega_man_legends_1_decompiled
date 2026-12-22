# F217 in st19, aim and release

**FUNCTIONAL retained.** The closest of 609 hand trials differed on 50 lines at the target size. Neither single F1 boundary put the work pointer in s3. Neither permuter search found a match.

The single B9 retry covers `St19_step_aim_release_child` in `src/ovl/st19/near_actors_and_gun_foes.c` (912 bytes).
BASE is `66f0c05b19d5fe37b9a469fb48ed78f3c1920187` after merging `mml1-1.0` into lane7.
The earlier 57-line observation is from [astrafar4](hard-m7-astrafar4.md). Only the description of that form survived.

## What the comparisons hold fixed

The function still accepts `u8 *raw` through the stage dispatch table. The starting form binds a `StgRec *rec` and a `St19BodyWork *work` at byte offset 0x2C8. The target keeps the record in s2 and the work pointer in s3. It addresses the early work fields from the record and later fetches the child through the work pointer.

The two X stores write −0x400 and +0x400 in separate arms. The three world-coordinate sums share a block-local `SVECTOR *origin` after `ApplyMatrix`. Fixed-point stores use unsigned left shifts. The active path takes the joint address again for aiming and the release computes it from the side. Both release arms clear the flag. The code reloads the child after each store and call that could redirect it.

All hand trials keep `include/bearing.h` and `include/stgturn.h`. The first bearing returns an s32 and the next call accepts an s16 base. The existing test supplies −130 at this point. Reducing it modulo 4096 would change the argument to 3966. A different call signature would also invalidate the comparison.

## Trial key

Each code below describes one compile with the ordinary st19 compiler settings. Only this function's C replaces its assembly in the normal unit. `nm` enables all the unit's NON_MATCHING bodies and `stock` enables just this one. The comparison uses `tools/diff.py`'s `diff_function`, the expected object and the current linked st19 ELF for relocation resolution. Results are differing lines / score / built bytes. The target is always 912 bytes.

| Position | Meaning |
|---|---|
| 1 | L reloads a child local at each access group. D reads the pointer inline throughout. H reads inline through placement and uses the reloaded local during aiming and release. |
| 2 | V scopes the player to the spawn block and uses `PLAYER_POS_SVECTOR()` later. S declares the player at entry and uses the same macro later. P uses the player record for all calls. |
| 3 | I shares an s32 copy of side for matrix and joint indexing. J also uses that copy for the pitch subscript. A uses side directly throughout. |
| 4 | T keeps the spawn predicate. G branches past allocation on a failed cone test. |
| 5 | 1 gives the pitch step its own s32 local. 0 reuses turn. |
| 6 | N has no boundary. W wraps only the work assignment in a one-statement `do { ... } while (0)`. R wraps only the record assignment. W and R would require an F1 marker and the retained fixture under [P3]. |

## Reconstructing the two live ranges

All hand comparisons and seed preparations use revision `42490e5c3794669e7963c64a8d579fd3bc216bed` with the st19 unit at `-G0`.
MJS 261215-084952-1b6462 prepared the code snapshot. MJS 261215-090005-da2d4d built the ELF and expected object, measured `nm` and `stock` at **140/4466/888** each and ran the 324 comparisons below.

Each cell gives the result of **each** of the six middle pairs IT, IG, JT, JG, AT and AG. For example, the DS1 row and R column include `DSIT1R` and `DSAG1R`. Both the subscript and the spawn variations tied in every cell.

| Child, player, pitch step | N | W | R |
|---|---|---|---|
| DS1 | 88/1601/916 | 62/1474/916 | 54/1509/912 |
| DS0 | 94/1641/916 | 68/1514/916 | 60/1549/912 |
| DP1 | 94/1715/920 | 58/1554/912 | 58/1624/908 |
| DP0 | 100/1755/920 | 64/1594/912 | 64/1664/908 |
| DV1 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| DV0 | 92/1776/916 | 70/2074/916 | 62/1539/912 |
| HS1 | 98/1666/916 | 73/1539/916 | 65/1574/912 |
| HS0 | 104/1706/916 | 79/1579/916 | 71/1614/912 |
| HP1 | 104/1780/920 | 69/1619/912 | 69/1689/908 |
| HP0 | 110/1820/920 | 75/1659/912 | 75/1729/908 |
| HV1 | 96/1801/916 | 75/2099/916 | 67/1564/912 |
| HV0 | 102/1841/916 | 81/2139/916 | 73/1604/912 |
| LS1 | 116/1816/916 | 91/1689/916 | 83/1724/912 |
| LS0 | 122/1856/916 | 97/1729/916 | 89/1764/912 |
| LP1 | 122/1930/920 | 87/1769/912 | 87/1839/908 |
| LP0 | 128/1970/920 | 93/1809/912 | 93/1879/908 |
| LV1 | 114/1951/916 | 93/2249/916 | 85/1714/912 |
| LV0 | 120/1991/916 | 99/2289/916 | 91/1754/912 |

The first and last parent accesses in the unwrapped forms use s0 and s3. Either boundary puts both in s2. The work address and loads of the child still use s1 in all 324 forms. Each has 15 loads at the child offset, like the target, and an extra arithmetic right shift by 16. The prior 57/1121/912 observation is a reference point. The source reconstructed here produced different results.

The lowest line count was `DSIT1R`. Its player pointer is bound at entry for the spawn test. After allocation, every use of the child reads `PS1_P(StgRec, work->child)`. The work-only seed `DPIT1W` instead uses the player pointer through the pitch call. These two forms reached 912 bytes. The lowest score in this batch, 1474 for `DSIT1W`, cost four extra bytes.

### Rebuilding DSIT1R and DPIT1W

Start with the C body at the revision above. Keep the parameter, dispatch type and field accesses. In order, declare `StgRec *rec`, `St19BodyWork *work`, `PL_WORK *pl`, `StgRec *child`, `u8 side`, `s32 turn`, `s32 index`, `SVECTOR *joint`, `s32 step`. Use the following entry for DSIT1R.

```c
do { rec = (StgRec *)raw; } while (0);
work = (St19BodyWork *)((u8 *)rec + 0x2C8 /* PS1-layout */);
pl = (PL_WORK *)D_800B51B0;
```

1. Keep the countdown, side selection and allocation code through the first `work->flags |= 1`. Put placement inside `if (work->flags & 1)` and leave the countdown decrement in the outer `else`.
2. Branch on `side == 2` to store negative X, else positive X. Set `index = side` immediately after the arms, before writing Y and Z. Use `index * 0x20` for the matrix. Open a block after the call with `SVECTOR *origin = &rec->f180[index]`. Substitute `origin->vx`, `vy` and `vz` for the three joint components. Close the block before the first fixed-point store.
3. Nest the positive tests for `work->active`, the current child's `f0C`, and `!work->delay`. Their respective alternatives set active to 1, do nothing, and decrement delay. At the start of the active arm set `joint = &rec->f180[index]`. Use the position macro in both calls that aim at the player. Keep `turn` for bearing and yaw, `step` for pitch and `side / 2` for each pitch access.
4. Pass `&rec->f180[side]` at release. Write the bearing to `f64`, then set `f0C` to its value cast to `u8` minus 0x80. Clear active. When `rec->f0B` is set, store timer, phase, active and f0B in that order. Otherwise set f0B and then delay. End each arm with `work->flags &= 0xFE`. Use the inline child expression at every occurrence from placement onward.

For DPIT1W move the single boundary onto the second assignment and replace both position macros with `(SVECTOR *)&pl->pos`.

## Focused variations

Each row changes one aspect of DSIT1, DPIT1 or DVIT1. For each starting form, N, W and R have the same meanings as above. A dash marks an inapplicable or unchanged source. The variations retain the shared prototypes.

| Row | Change |
|---|---|
| raw, first | Bind work from the raw parameter. In first, bind it before the record. |
| after | Bind work inside the zero-countdown arm before the first flag update. |
| scope | Declare and initialize the aiming joint in the active arm. |
| full, short, call | Feed the bearing to the yaw call via its own s32, its own s16 or the nested call. |
| step, yaw | Store the yaw result in step, or give the entire active arm its own turn local. |
| flipped, early | Bind record/player/work or player/record/work. |
| narrow, unsigned | Use a u8 index, or a u32 index also used for pitch. |
| signed, word | Read pitch after the call into an s16 or s32 for the guard and sum. |
| conditional | Assign the spawn decision in the two f0B arms. |
| beforeX, entry | Set index before the X branch, or initialize the unwrapped entry pointers in their declarations where possible. |
| subtract | Use compound subtraction for the release byte. |
| uSide, sSide | Hold side in a u32 or s32. |
| useIndex, shareJoint | Use index or the retained joint in the release bearing. |
| indexShift, slot | Right-shift side for pitch, or name its half-index before the pitch call. |
| atJoint, atBear, atTurn | Bind the player position before taking the joint, before the bearing or before the yaw call. |
| spawnBase | Express the early work fields directly through the typed subrecord at rec + 0x2C8. |
| alloc, matrix | Scope the child local to allocation, or take a fresh local for the matrix call. |
| sideArms | Assign side in explicit f0B arms. |
| inline | Cast raw at record accesses. Only N and W apply. |


MJS 261215-091710-678bf7 prepared the code snapshot for this batch. MJS 261215-093637-25b5b8 ran all 285 populated cells using the same linked comparison. Read each column as a starting form and a boundary. For example, the first value in the last row is `DSIT1-inlineN`.

| Variation | DSIT1 N | DSIT1 W | DSIT1 R | DPIT1 N | DPIT1 W | DPIT1 R | DVIT1 N | DVIT1 W | DVIT1 R |
|---|---|---|---|---|---|---|---|---|---|
| raw | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| first | 89/1416/916 | 88/1784/916 | 77/1972/924 | 95/1761/920 | 95/1919/920 | 85/2312/928 | 87/1757/916 | 91/2274/920 | 77/2297/924 |
| after | 85/1541/916 | 86/1601/916 | 54/1289/912 | 94/1900/920 | 95/1960/920 | 58/1404/908 | 91/1970/916 | 92/2030/916 | 63/1809/916 |
| scope | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| full | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| short | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| call | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| step | 94/1641/916 | 68/1514/916 | 60/1549/912 | 100/1755/920 | 64/1594/912 | 64/1664/908 | 92/1776/916 | 70/2074/916 | 62/1539/912 |
| flipped | 89/1783/916 | 61/1619/916 | 57/1354/912 | 93/1875/920 | 57/1699/912 | 61/1469/908 | – | – | – |
| early | 90/1598/916 | 64/1874/916 | 65/1759/916 | 96/1939/920 | 60/1954/912 | 61/1839/912 | – | – | – |
| narrow | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| unsigned | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| signed | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| word | 104/1905/916 | 80/1810/916 | 70/1837/912 | 109/2011/920 | 76/1890/912 | 74/1952/908 | 105/2072/916 | 80/2362/916 | 74/1835/912 |
| conditional | 91/1736/920 | 69/1629/920 | 66/1679/916 | 96/1840/924 | 69/1724/916 | 62/1759/912 | 89/1871/920 | 71/2189/920 | 68/1669/916 |
| beforeX | 98/1952/904 | 76/1865/904 | 74/1710/900 | 95/1841/908 | 72/1739/908 | 69/1789/904 | 99/2109/904 | 75/2195/904 | 77/1920/900 |
| entry | 88/1601/916 | 62/1474/916 | – | 94/1715/920 | 58/1554/912 | – | 86/1736/916 | 64/2034/916 | – |
| subtract | 87/1596/916 | 61/1469/916 | 53/1504/912 | 93/1710/920 | 57/1549/912 | 57/1619/908 | 85/1731/916 | 63/2029/916 | 55/1494/912 |
| uSide | 98/2037/900 | 76/1950/900 | 73/1785/896 | 93/1916/904 | 76/2040/896 | 73/1880/892 | 99/2194/900 | 75/2280/900 | 76/1995/896 |
| sSide | 98/2037/900 | 76/1950/900 | 73/1785/896 | 93/1916/904 | 76/2040/896 | 73/1880/892 | 99/2194/900 | 75/2280/900 | 76/1995/896 |
| useIndex | 92/1812/908 | 72/1750/908 | 75/1620/904 | 89/1706/912 | 74/1840/904 | 72/1685/900 | 93/1969/908 | 69/2055/908 | 75/1805/904 |
| shareJoint | 97/2102/904 | 78/2045/904 | 77/1895/900 | 94/2001/908 | 76/2120/900 | 74/1965/896 | 98/2259/904 | 75/2350/904 | 77/2080/900 |
| indexShift | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| atJoint | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| atBear | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| atTurn | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| spawnBase | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| alloc | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| yaw | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| slot | 88/1601/916 | 62/1474/916 | 54/1509/912 | 94/1715/920 | 58/1554/912 | 58/1624/908 | 86/1736/916 | 64/2034/916 | 56/1499/912 |
| sideArms | 91/1811/916 | 65/1684/916 | 57/1719/912 | 97/1925/920 | 61/1764/912 | 61/1834/908 | 89/1946/916 | 67/2244/916 | 59/1709/912 |
| matrix | 95/1641/916 | 70/1514/916 | 62/1549/912 | 101/1755/920 | 66/1594/912 | 66/1664/908 | 93/1776/916 | 72/2074/916 | 64/1539/912 |
| inline | 50/1071/912 | 62/1474/916 | – | 54/1186/908 | 58/1554/912 | – | 56/1499/912 | 64/2034/916 | – |

The fewest differences came from `DSIT1-inlineN` at **50/1071/912**. Starting with the DSIT1R recipe, drop the record local and its assignment. Bind work from `raw + 0x2C8` and use `((StgRec *)raw)->` for record fields. There is no F1 in this form.

For the work boundary, `DPIT1-subtractW` reached 57/1549/912 and `DPIT1-flippedW` reached 57/1699/912. For the record boundary, `DSIT1-subtractR` had the fewest differences at 53/1504/912. Delaying the work assignment in `DSIT1-afterR` gave a lower score at 54/1289/912. The subtraction change in both seeds is `PS1_P(StgRec, work->child)->f0C -= 0x80;`.

Of these 285 forms, 185 used s2 for both parent accesses and 100 used s0 then s3. All used s1 for work and for loading the child. All had 15 child loads and the extra right shift by 16.

## Permuter

At the same revision I used `tools/permute_farm.py St19_step_aim_release_child --unit st19/near_actors_and_gun_foes --time 25m --deadline 1800 --retries 0 --cores 4 --mem 8G --search-mem 2G --detach --seed <seed.c>` to submit, and collected the results with `--collect`. Both preparations rechecked the unchanged body at 140/4466/888 in the full unit and with only F217 enabled. The seed source came from MJS 261215-090005-da2d4d. Type-changing passes for calls and externs were disabled. The permuter has a separate score scale from the linked comparisons.

| Form | MJS preparation | Imported score | MJS search | Best permuter score |
|---|---|---|---|---|
| DSIT1R | 261215-091303-ca1517 | 1467 | 261215-092542-9a3c1e | 830 |
| DPIT1W | 261215-091407-c53d3b | 1733 | 261215-092550-f8449d | 1342 |

Both searches exited 0. Both logged a multiprocessing cleanup warning (directory not empty). Collection succeeded for each seed. The following lists identify the saved forms by `output-<score>-<ordinal>` in each search. Ordinal 1 applies unless a range follows the score.

- DSIT1R (seed SHA-256 `57ae56dc6d43d740b470dbf9297dfa657cde2a5441665f87a2e0ee8af76ced1e`) saved 830, 1030 (1–2), 1050, 1070, 1080, 1090, 1155, 1237, 1285, 1289, 1292, 1297, 1300, 1304, 1309, 1344, 1345, 1348, 1349, 1356, 1360, 1363, 1364, 1365, 1369, 1370, 1375, 1378, 1380, 1386 (1–2), 1388 (1–2), 1390 (1–5), 1395 (1–2), 1405, 1408, 1412, 1415, 1418, 1421, 1425, 1436, 1439, 1445, 1450, 1453, 1455, 1458, 1459, 1460, 1462, 1465 (1–4), 1467 (1–2).
- DPIT1W (seed SHA-256 `fe946cdae9a25317dc4332981c81869b6b8f9fce517640869c6826efb21be674`) saved 1342, 1367, 1372, 1461, 1481, 1575, 1578, 1581, 1583, 1584, 1598, 1603 (1–2), 1621, 1624, 1625, 1626, 1634, 1643, 1645, 1648, 1656, 1663, 1686, 1696, 1701, 1705, 1728, 1732, 1733.

In `output-830-1/source.c` the new work pointer is declared at line 471 and assigned only in the active arm after the pitch call (545). The inactive arm writes through it at 581. This is undefined behavior [P5]. In `output-1342-1/source.c` the work address is taken outside the boundary and only a pointer copy remains inside (477–484). That form also combines the active and f0B stores (561). Neither result warrants a source change.

## Why the retry stops

The original register question has a partial answer. An F1 on either assignment in the first batch keeps the parent in s2, but neither restores the work pointer to s3. Even the 50-line form still sign-extends the yaw base where the target passes the whole result of `Bearing_between_svec` to `func_80031BEC`. A further retry would need a way to address both differences while preserving the signed call and the child reloads. The body, fixture and registration stay unchanged.
