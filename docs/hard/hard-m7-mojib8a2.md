# F086 — Moji_cmd_B8_answer_list_build

m7-mojib8a2 r1, lane7. Joining at the first byte clear gave an exact 928 B match in the normal linked build. F086 stays FUNCTIONAL under lane rule [C4]. The conflict was with decomp's gname1 in `src/main/collide_moji_hud.c`. Keep the existing functest.

## What matched

Start with the five append sites and the default-then-zero switch from [mojib8a1](hard-m7-mojib8a1.md). Preserve the store before the list-1 count rollback. Keep the plain list equality and the item-3 gauge equality with its early continue. Read the count once after the loop. Put the default arm first. Unsigned counts 1–4 read the script byte at cursor + 7 − count. Case zero reads at cursor + 2. On either 0xFF or an out-of-range count, advance by seven and bypass all the clears.

In each successful count arm, read `slot->w44`, write `sC2` and choose between a base-relative unsigned halfword offset and the fallback table. **Repeat the word assignments** to `w48` and then `w6C` in all four successful paths. Three jump to `clear_text` and the zero-count fallback falls through. Put that label just before the three byte clears at the end of case zero. This keeps two distinct halfword loads and one fallback lookup. The compiler combines the four pairs of word stores with the shared clears into one sequence in the order `w48`, `w6C`, `color`, `colorSet`, `b72`. Earlier joins coalesced the loads and duplicating the whole tail kept extra stores.

## Evidence

Trial jobs used committed `ad3641f956` and code-only MJS workspaces. All comparisons used expected objects. The previous best was 35 differing lines at 916/928 B.

| MJS job | Measurement | Result |
|---|---|---|
| `261215-211503-5ced50` | Full NON_MATCHING unit, linked comparison and jump2/object counts | `success`, `case`, `switch`, `done`, `fallback` and `fallthrough` each gave 30 lines at 928/928 B, score 150, with the ordered stores. `out` split the stores, 35 lines at 940/928 B, score 510. |
| `261215-213354-23f8e9` | Normal link with only F086 promoted | All six ordered forms matched. |
| `261215-215039-9ef416` | Normal link preserving both original gauge read lines | `case`, `case_fall`, `fallthrough` and `switch` all matched. Chose `case_fall`. |
| `261215-212757-a5d54b`, `261215-212812-cef2aa` | Permuter on `success` and `case`, 1,500 s each | Both stayed at 60. |
| `261215-220511-6a4a30` | Normal linked `tools/diff.py` at promotion `fee4282962` | MATCH, gate 11/11. |
| `261215-223148-9f9be7` | First gate after naming and release | 15/16. Linked MATCH, but formlint required two wider locals and nearby evidence. |
| `261215-230620-1cfa31` | Combined type repair in a disposable build | MATCH. Use `s32 h` and `u32 c`. Keep both signed gauge casts (one line each), `u8 entry` (either widening changes 32 lines, 928 → 916 B) and separate case reads of `w44` (caching changes 35 lines, 928 → 932 B). |
| `261215-231629-5ea1d6` | Repaired revision `e33533d09f`, make check | All 251 files byte-identical. |
| `261215-233659-5ead71` and `261215-234135-1f139d` | Import and 300 s search at `e33533d09f` | Full-unit and single-function linked MATCH. The permuter score stayed at 60. |

## Integration boundary

MJS `261215-231929-5da464` failed 1 of 16 checks. The normal linked comparison matched, the fixture passed 3,081 checks, and form and device lints were clean. Only the branch check failed, reporting a conflict with decomp `0f60ea42f7`. The new evidence comment just above the first gauge read met the rename from `D_800B5260` to `Player_life_max`. The original promotion had passed the branch check before that comment. Rule [C4] required skipping the function. Commit `1b30206dbf` reverted the function and the naming row.

For a later authorized recovery after gname1 integrates, the measured source is in `e33533d09fb6429210987513e4b05c71f872a48c`. Compare that revision against `66610087bb` for F086 alone. Retain the integrated names at both gauge reads and keep the signedness evidence within two lines of the first gauge read. Recheck the normal link, the fixture and the range lints on the integrated source. A new search for the tail join should be unnecessary.
