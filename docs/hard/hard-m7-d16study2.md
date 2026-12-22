# m7-d16study2: class A2, is the pair real?

Measured on branch `decomp` at `99b504b47` (2026-11-09). No source changed; every trial was reverted. Only counts, offsets and function names of our own C are here (no asm).

## Summary

- 409 A2 sites fall into 28 groups by (record, physical offset, width). `devicelint --classify` names a `pos.z` site `StgPos+4`; here 25 such sites were moved to their physical `StgRec` offset (0x18, 0x54, 0x58, 0x2C, 0x30, 0x354, 0x358, 0x14).
- Verdicts over the whole game: **0 word, 1 pair group (3 sites), 27 mixed (406 sites)**. In the overlays that hold a site: 3 word groups (6 sites), 2 pair groups (4 sites), 23 mixed (399 sites).
- "Mixed" is mostly a **per-object-kind** layout, not one record with two views. Functions use one form or the other: at +0x48, 161 functions use the word, 297 a half, only 9 both; at +0xBC 67, 36 and 2; at +0x4C, 26, 101 and 0.
- Real overlap inside one function is the exception and is 16.16: `func_8012B15C` and family do word arithmetic on +0x48 and read `f4A` as the integer part. 309 of the 409 sites sit in a function that does not touch those bytes again.
- Trials: the macro kept all 19 tried sites byte-identical (word, pair and the three largest mixed groups). Retyping: `f370` is free (0 functions change, 6 casts go away); `f378` breaks 9 functions; `f31C` does not compile without 7 new casts.

Recommendation: rule that the macro is the honest form for A2 (it says "this store sets these two fields together", which stays true for every object kind), sweep all 409, retype `f370` only. Word accesses stay as they are: a real fix needs per-object-kind record types, not a field retype.

## Method

- **Groups.** `tools/devicelint.py --classify` rows, joined by file and line to a typed census so each site has its physical offset.
- **C census (MATCHING).** Every `.c` under `src/main`, `src/ovl`, `src/logo` was preprocessed (`-DM2CTX -DNON_MATCHING`) and parsed with m2c's pycparser. Each memory access was resolved to (root record, byte offset, width) with C types: fields, casts over `(u8 *)p + K`, single-assignment pointer locals, typed sub-record views mapped to their `StgRec` base. 13,174 functions with C: 11,806 MATCHING, 1,368 FUNCTIONAL.
- **Asm census (FUNCTIONAL and ASM).** FUNCTIONAL bodies are PC forms that may split a word store, so they are counted from `asm/`, read-only. Bases are tracked from argument registers typed by the C prototype; ASM functions seed `a0` as `StgRec`. Pointers loaded from +0x24..0x34 and +0x98 are followed. Seed precision, measured on MATCHING functions that reach these offsets: 3,486 of 3,723 have a `StgRec` first argument (93.6%). ASM functions in main are left out.
- **Verdict rule (the brief's).** A half "used alone" is any read that is not a plain copy, a computed store, or a read-modify-write. **word**: no half used alone. **pair**: halves used alone, word accesses only constant set or copies. **mixed**: both. Verdicts are given for all overlays plus main (what a header retype would meet) and for the overlays holding a site (the brief's scope).
- **Limits.** A pointer local assigned more than once, a base reached only through a call result in asm, or a dynamically indexed record is not counted. Asm "use" comes from the first use of the loaded register in a linear scan. The notes in the last column come from sampled lines, not from a count.

## Per group

Counts are MATCHING C plus FUNCTIONAL and ASM asm, whole game. "Functions" (overlays holding a site) use the word only / a half only / both. "Site" says what else the site's own function does at those bytes: nothing / word / halves / both.

| Offset (fields) | Sites / files | Word: use / copy / const set / copied in / computed / rmw | Low half: use / copy / const set / computed / rmw | High half: use / copy / const set / computed / rmw | Other (byte, cover) | Functions W / H / both | Site alone / w / h / both | Verdict: all, site overlays | What the bytes hold |
|---|---|---|---|---|---|---|---|---|---|
| `StgRec+0x18/4` (pos.z/pos.w/z/w) | 103 / 24 | 36 / 110 / 157 / 63 / 41 / 30 | 555 / 213 / 141 / 204 / 44 | 8 / 11 / 12 / 1 / 1 | 1453 | 277 / 617 / 61 | 79 / 0 / 24 / 0 | mixed, mixed | actors: `pos.z` is a real s16 (555 uses), `pos.w` nearly unused. Other kinds: word `+= 0xFFDFDFE0` (packed colour fade), a pointer (`StgSpawnHdr`), matrix word (0x1000). Union: `s16 z,w` / colour / pointer |
| `StgRec+0x48/4` (f48/f4A) | 87 / 29 | 59 / 6 / 115 / 1 / 27 / 4 | 344 / 14 / 285 / 187 / 15 | 10 / 1 / 6 / 0 / 0 | 6 | 162 / 298 / 9 | 76 / 4 / 1 / 6 | mixed, mixed | 16.16 height (word arithmetic, integer half `f4A` read alone), counters, pointers, flag tests `& 0x20000000`; actors: `f48` an s16, `f4A` almost never touched |
| `StgRec+0xbc/4` (fBC/fBE) | 58 / 20 | 34 / 0 / 62 / 0 / 0 / 0 | 57 / 0 / 10 / 31 / 16 | 4 / 0 / 0 / 10 / 0 | 16 | 67 / 36 / 2 | 34 / 22 / 2 / 0 | mixed, mixed | hit-flag word in many kinds (the sampled reads are mask tests such as `& 0x02000000`), a counter or flag halfword `fBC` in others |
| `StgRec+0x44/4` (f44/f46) | 49 / 20 | 118 / 2 / 70 / 0 / 31 / 2 | 950 / 15 / 840 / 464 / 36 | 588 / 10 / 506 / 298 / 47 | 4 | 152 / 631 / 7 | 48 / 0 / 1 / 0 | mixed, mixed | 16.16 angle (`StgMove.ang`), holder pointers, a tile index; actors: two real s16 (950 + 588 uses) |
| `StgRec+0x4c/4` (f4C/f4E) | 27 / 11 | 22 / 0 / 35 / 0 / 10 / 1 | 107 / 0 / 185 / 29 / 1 | 139 / 2 / 259 / 36 / 1 | 2 | 26 / 101 / 0 | 14 / 13 / 0 / 0 | mixed, mixed | 16.16 speed (word arithmetic), `StgMove.ang.z`, a pointer; two real s16 elsewhere (both halves used) |
| `StgRec+0x54/4` (f54/f56/x/y) | 9 / 8 | 3 / 39 / 20 / 0 / 0 / 0 | 89 / 21 / 300 / 66 / 13 | 2930 / 228 / 281 / 1155 / 63 | 374 | 17 / 716 / 13 | 4 / 0 / 5 / 0 | mixed, mixed | two s16 angles (`f56`: 2930 uses); the word is a copy of the rotation block, 3 uses (the sampled one is a pointer argument) |
| `StgRec+0xc/2` (f0C/f0D) | 9 / 5 | 14 / 5 / 12 / 0 / 3 / 7 | 873 / 9 / 273 / 123 / 71 | 1035 / 31 / 490 / 88 / 63 | 120 | 10 / 204 / 0 | 2 / 7 / 0 / 0 | mixed, mixed | two s8 in most kinds; a 16-bit angle in others (`RotMatrixZ`, `+= 0x11`) |
| `StgRec+0x368/4` (f368/f36A) | 8 / 5 | 53 / 0 / 23 / 16 / 7 / 0 | 67 / 0 / 46 / 14 / 2 | 12 / 0 / 3 / 5 / 0 | 158 | 45 / 12 / 0 | 8 / 0 / 0 / 0 | mixed, mixed | word in some kinds (sampled: masks `& 0x38000000`, a pointer `f40`); `f368` an unsigned halfword and `f36A` `rand()` in others |
| `StgRec+0x37c/4` (f37C/f37E) | 7 / 5 | 67 / 0 / 23 / 0 / 7 / 0 | 24 / 0 / 11 / 7 / 5 | 13 / 0 / 13 / 7 / 2 | 10 | 23 / 22 / 0 | 3 / 4 / 0 / 0 | mixed, mixed | pointer or sub-record word (`sub->f54`) in actors with a target; `f37C`/`f37E` real halfwords in others |
| `StgRec+0x358/4` (f354.z/f354.w/z/w) | 6 / 6 | 9 / 0 / 11 / 21 / 11 / 1 | 61 / 0 / 3 / 8 / 0 | 15 / 0 / 11 / 10 / 0 | 145 | 17 / 18 / 0 | 6 / 0 / 0 / 0 | mixed, mixed | script-byte-stream pointer (`sc->cur`), hit word (`func_8003648C`) in some kinds; `f354.z` a real s16 in others |
| `StgRec+0x35c/4` (f35C/f35E) | 6 / 5 | 120 / 0 / 47 / 0 / 21 / 2 | 259 / 0 / 51 / 113 / 5 | 206 / 0 / 40 / 113 / 28 | 40 | 23 / 68 / 0 | 5 / 1 / 0 / 0 | mixed, mixed | flag word, pointer to the linked object in some kinds; two real halfword counters (`f14`/`f16`) in others |
| `StgRec+0x328/4` (f328/f32A) | 5 / 2 | 10 / 0 / 9 / 1 / 1 / 0 | 176 / 0 / 15 / 114 / 195 | 14 / 0 / 9 / 11 / 0 | 5 | 9 / 41 / 0 | 2 / 3 / 0 / 0 | mixed, mixed | flag halfword (195 RMW) in most kinds; in others a word (sampled: mask `& 0x00FFFFFF`, a pointer) |
| `StgRec+0x8/2` (f08/f09) | 4 / 2 | 9 / 0 / 4 / 0 / 3 / 0 | 1295 / 2 / 958 / 453 / 369 | 1309 / 10 / 2356 / 556 / 422 | 44 | 3 / 371 / 1 | 1 / 2 / 0 / 1 | mixed, mixed |  |
| `StgFx+0x3c/4` (f38.z/f38.w) | 3 / 3 | 3 / 3 / 3 / 2 / 4 / 0 | 9 / 0 / 4 / 22 / 5 | 1 / 0 / 1 / 0 / 1 | 183 | 7 / 3 / 0 | 3 / 0 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x34a/2` (sub.f2/sub.cnt) | 3 / 2 | 70 / 0 / 11 / 1 / 50 / 4 | 20 / 90 / 0 / 18 / 0 | 91 / 0 / 91 / 0 / 252 | 71 | 26 / 50 / 0 | 1 / 2 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x58/4` (z/w) | 3 / 2 | 0 / 39 / 24 / 0 / 0 / 0 | 63 / 14 / 321 / 45 / 19 | 0 / 0 / 0 / 0 / 0 | 412 | 15 / 45 / 5 | 3 / 0 / 0 / 0 | pair, pair | `rot.z`; `rot.w` never used alone. The word is only constant init and block copies |
| `StgRec+0xe/2` (f0E/f0F) | 3 / 2 | 11 / 3 / 10 / 0 / 3 / 6 | 576 / 19 / 400 / 69 / 85 | 543 / 10 / 178 / 58 / 55 | 116 | 5 / 26 / 0 | 1 / 2 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x354/4` (x/y) | 3 / 3 | 54 / 0 / 32 / 26 / 26 / 0 | 48 / 6 / 2 / 0 / 0 | 7 / 1 / 2 / 6 / 4 | 104 | 17 / 7 / 1 | 3 / 0 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x378/4` (f378/f37A) | 3 / 3 | 76 / 0 / 14 / 4 / 20 / 0 | 4 / 0 / 7 / 3 / 1 | 0 / 0 / 0 / 0 / 0 | 14 | 32 / 0 / 0 | 3 / 0 / 0 / 0 | mixed, word | word in the overlays with a site (flags, counters); elsewhere `r->f378--` is a halfword counter (st0e, st19) |
| `StgRec+0x14/4` (pos.x/pos.y/x/y) | 2 / 2 | 76 / 108 / 10 / 13 / 10 / 0 | 617 / 231 / 117 / 203 / 53 | 976 / 154 / 133 / 596 / 71 | 1270 | 9 / 124 / 8 | 2 / 0 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x370/4` (f370/f372) | 2 / 1 | 57 / 0 / 14 / 1 / 36 / 1 | 1 / 0 / 1 / 0 / 0 | 4 / 1 / 2 / 2 / 0 | 39 | 4 / 0 / 0 | 2 / 0 / 0 / 0 | mixed, word | word (`W r_use` 57) plus a signed low byte counter (`*(s8 *)&r->f370`, 39 byte uses) |
| `StgRec+0x2c/4` (x/y) | 2 / 2 | 224 / 47 / 104 / 80 / 14 / 1 | 51 / 9 / 5 / 12 / 2 | 274 / 24 / 3 / 11 / 3 | 664 | 34 / 15 / 4 | 2 / 0 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x30/4` (z/w) | 2 / 2 | 199 / 42 / 99 / 68 / 7 / 1 | 21 / 12 / 14 / 6 / 0 | 23 / 0 / 12 / 5 / 0 | 761 | 22 / 12 / 5 | 2 / 0 / 0 / 0 | mixed, mixed |  |
| `StgRec+0xdc/4` (fDC/fDE) | 1 / 1 | 0 / 9 / 1 / 1 / 40 / 0 | 49 / 0 / 10 / 27 / 5 | 113 / 0 / 3 / 65 / 10 | 48 | 5 / 6 / 0 | 1 / 0 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x4/2` (f04/f05) | 1 / 1 | 3 / 1 / 1 / 0 / 0 / 0 | 480 / 1 / 385 / 92 / 168 | 229 / 0 / 116 / 100 / 124 | 3 | 1 / 19 / 0 | 1 / 0 / 0 / 0 | mixed, pair | two real bytes (480 + 229 uses); the halfword store is one constant init |
| `StgRec+0x31c/4` (f31C/f31E) | 1 / 1 | 2 / 0 / 5 / 0 / 6 / 0 | 20 / 0 / 8 / 3 / 2 | 7 / 0 / 8 / 2 / 0 | 5 | 4 / 0 / 0 | 1 / 0 / 0 / 0 | mixed, word | word in st05 and st19; `f31C`/`f31E` are two halves elsewhere (`f31E = rand()`) |
| `StgRec+0x350/4` (f350/f352) | 1 / 1 | 46 / 0 / 32 / 0 / 21 / 0 | 202 / 1 / 276 / 103 / 253 | 95 / 75 / 18 / 22 / 8 | 69 | 3 / 29 / 0 | 1 / 0 / 0 / 0 | mixed, mixed |  |
| `StgRec+0x330/4` (f330/f332) | 1 / 1 | 6 / 0 / 13 / 0 / 0 / 0 | 58 / 2 / 129 / 22 / 2 | 56 / 2 / 15 / 15 / 10 | 251 | 6 / 37 / 0 | 1 / 0 / 0 / 0 | mixed, mixed |  |

Unions were refused for similar cases on 2026-11-03 (f38), 2026-11-04 (f15C) and 2026-11-09 (a 16.16 local), so a `union` is not offered for any mixed group; the last column says what one would have to hold.

## Trials (all reverted, `git status` clean, objects compared per function against a baseline)

The "3 biggest word groups" are the three word groups by the site-overlay verdict; over the whole game they are mixed, which is why two of them break.

| Field retyped to one `u32` | Compile | Functions changed | Casts gone |
|---|---|---|---|
| `f378`/`f37A` | ok | 9 (st0e 6, st19 3: `r->f378--` and friends are halfword counters); the two overlays then do not pack | 28 in T2, same 9 changed |
| `f370`/`f372` | ok | 0 | 6 (T2b; a 7th has a `u8 *` base, left as is), 0 changed |
| `f31C`/`f31E` | 2 functions in st0b name `f31E` | not measurable in that file until fixed; with 7 references rewritten as casts 0 changed | 3 |

Macro (`STG_SET_HALF_PAIR` / `STG_SET_BYTE_PAIR`), one build, per-function compare:

| Group | Sites tried | Result |
|---|---|---|
| `StgRec+0x58` (pair) | 3 of 3 | MATCH |
| `StgRec+0x4/2` (pair in its overlay) | 1 of 1 | MATCH |
| `StgRec+0x18` (largest mixed) | 5 | MATCH |
| `StgRec+0x48` | 5 | MATCH |
| `StgRec+0xBC` | 5 | MATCH |

Only 2 pair groups exist, so the three largest mixed groups were added: they are what the ruling decides.

## Cost (lane-hours; judgements, based on one timed sweep)

m7-d16sweep1 r1 made 33 single-file A1 commits in 17.3 minutes (174 sites). A2 has 73 files, about 2.2 times that.

- **(a) Macro sweep of the pair groups:** 4 sites in 3 files; 0.25, done in passing.
- **(a′) Macro sweep of all 409 A2 sites:** 1.5 to 2 for the sweep and checks across the three groups below, plus review.
- **(b) Retype of the word groups:** `f370` only, 0.5 including checks and the 6 cast removals. `f378` and `f31C` are not recommended: both need new casts or break 9 functions.

File-disjoint groups for (a′), by overlay:

- Group 1: 137 sites: st05 (5 files, 49 sites), st10 (3 files, 26 sites), st09 (4 files, 17 sites), st14 (3 files, 14 sites), st13 (1 files, 11 sites), st0b (1 files, 8 sites), st00 (2 files, 6 sites), st16 (1 files, 5 sites), shl_0c (1 files, 1 sites)
- Group 2: 136 sites: st08 (4 files, 37 sites), st19 (3 files, 27 sites), st06 (4 files, 19 sites), st0d (2 files, 14 sites), st0c (2 files, 12 sites), st11 (3 files, 10 sites), st1d (3 files, 7 sites), st17 (2 files, 6 sites), shl_09 (1 files, 2 sites), st18 (1 files, 2 sites)
- Group 3: 136 sites: st0e (2 files, 28 sites), st1a (5 files, 28 sites), st03 (4 files, 25 sites), st04 (2 files, 16 sites), st12 (5 files, 11 sites), st02 (2 files, 10 sites), st1b (3 files, 8 sites), st07 (1 files, 5 sites), st0a (2 files, 4 sites), shl_0b (1 files, 1 sites)

Files for (a): `st05/stage_objects.c`, `st08/awards_and_trials.c`, `st14/boss_and_lake_group.c`. Files for (b): `include/ovl/stgrec.h` (lane6's branch also changes it), plus the cast sites of `f370`: `st09/stage_entry_and_linked_chaser.c` (1), `st0e/ruins_actors.c` (4, one of them with the `u8 *` base), `st1d/stage_entry_and_path_actor.c` (1), `st1d/linked_obj.c` (1).

Files other branches change (`git diff --name-only master...<branch>`, src only): farmhits 13, swfix 19, lane3 0, lane4 9, lane6 6. Of the A2 files, 28 (180 sites) are on one of them: swfix 13 files / 85 sites, lane4 6 / 57, farmhits 7 / 30, lane6 2 / 8. Sweep those files after those branches merge, or expect routine conflicts:

- `st00/scene_actors.c`: farmhits, 1 sites
- `st03/walkers.c`: farmhits, 9 sites
- `st03/hoverers_tile_cubes.c`: swfix, 13 sites
- `st04/gate_tour_actors.c`: swfix, 4 sites
- `st05/stage_objects.c`: lane4, 35 sites
- `st06/near_actors.c`: farmhits, 1 sites
- `st06/flyers_and_routes.c`: swfix, 11 sites
- `st06/route_and_puff_fx.c`: swfix, 4 sites
- `st08/near_actors.c`: lane4, 2 sites
- `st08/walkers_and_painter.c`: lane4, 7 sites
- `st08/awards_and_trials.c`: swfix, 26 sites
- `st09/ground_objects.c`: lane6, 4 sites
- `st09/slam_and_throwables.c`: swfix, 1 sites
- `st09/leapers.c`: farmhits, 2 sites
- `st0a/shots_and_particles.c`: lane4, 3 sites
- `st0b/effects_and_shots.c`: swfix, 8 sites
- `st10/area_spawns_and_near_actors.c`: farmhits, 1 sites
- `st11/area_spawns_and_near_actors.c`: swfix, 1 sites
- `st12/walker_route_actor.c`: swfix, 2 sites
- `st13/objects_and_actors.c`: farmhits, 11 sites
- `st14/stage_objects.c`: lane4, 9 sites
- `st14/boss_and_lake_group.c`: lane6, 4 sites
- `st17/point_actors_shots.c`: farmhits, 5 sites
- `st19/near_actors_and_gun_foes.c`: lane4, 1 sites
- `st19/proximity_actor_shots.c`: swfix, 6 sites
- `st1a/boss_and_shots.c`: swfix, 4 sites
- `st1a/effects.c`: swfix, 1 sites
- `st1b/route_tiles_refill.c`: swfix, 4 sites

## Questions for the user

1. Allow the A2 macro sweep across all 409 sites (the recommendation), or only where the site's function also uses the halves (40 sites)?
2. Retype `f370` to one `u32` (free, 6 casts go)? The low-byte reads `*(s8 *)&r->f370` stay as they are.
3. Word reads and word stores at these offsets remain cast forms until per-object-kind record types exist. Is that typing work wanted, and when?
