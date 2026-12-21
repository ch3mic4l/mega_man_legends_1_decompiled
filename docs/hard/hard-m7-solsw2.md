# m7-solsw2 r1 retry log

Two promotions (four claimed; two demoted in review, see below), six fresh misses, 41 measured/history-screened functions without a fresh retry (51 total).
Only `src/main/game_80037534.c` changes production code. All other pool bodies remain FUNCTIONAL.
Compiler settings remain fixed: overlays -G0; main `game_8002C794.c`, `game_80031618.c`, `game_8003B5B4.c` -G0;
`game_80037534.c` -G32 with its -G64 tripwire. No permuter, farm suite or local pc-test was run.

## Promoted

**Review r1 (orchestrator, 2026-11-03):** the `Stage_choice_increment` and `Stage_choice_set` matches are devices: the PS1_A/PS1_P
byte-offset form only flips the word address add's operand order, like the refused cancelling negation (lane4h). Both are back
to FUNCTIONAL with the plain `&row[record >> 4]` / `row + (record >> 4)` form; the renames, comments and 3u mask stay.


| Function | Bytes | Conversion | Naming | Form |
| --- | ---: | --- | --- | --- |
| `Stage_choice_increment` | 132 | `3e4e7e0bb0afc2c0f57ac8952175a0cc2d5a8c71` | `abd3f91eacc7682c16eb86c544963bfbbcda5654` | Mapped row address plus word byte offset through PS1_A/PS1_P; defined unsigned masks. Plain C under C1, no cancelling negation or early address. |
| `Stage_choice_set` | 116 | `c6d61c42f83e4bd3fbba2c189f0b7a1725443aba` | `ee02c4ce904e394332094fa955c637b057d60be0` | Same address form; 3u mask avoids signed overflow at shift 30. Plain C under C1. |
| `Light_stage_models` | 524 | `1a801551706eb23fc1eeddbb69f7d7976ad15898` | `52b4f6e2bc56471ff3dc0c4860a4d85b96aa8bf0` | 11-02 dead-value reuse: header pointer becomes the item cursor after reading the header. 9c17d8897 applies all matching cast simplifications. |
| `Light_fixed_models` | 468 | `5ea1d9d59547a7b4b32d1fbee6b1d82987752fb9` | `057322f8cc60159f7231dd2c75e4e6d06141eca5` | Same cursor reuse; 11-01 named non-const loop constant, initialized once and never reassigned. const mask is 6 lines off; non-const is exact. |

The four existing assembly-derived fixtures remain registered and unchanged. Fixture execution is left to the orchestrator,
as the brief requires. Proposed function names remain proposals because their callers and/or PC fixture consumers are outside
the source pool. The naming section is at the end of `docs/naming-log.md`; rows remain in `docs/naming.md`.

## Fresh misses (no source change)

Scores are the best fresh scratch figures or the unchanged baseline when it won. Scratch probes compile only the selected
FUNCTIONAL body as plain C, leaving surrounding FUNCTIONALs as assembly; baseline pool scores use `tools/diff.py --nonmatching`.
This distinction avoids treating section-offset/relocation display differences in other FUNCTIONAL bodies as code gains.
The prior logs listed below were read before selecting new forms; their refused forms were not repeated.

### st11/text: func_801007CC

Typed shadow pointer and u16/u32 y temporaries: 7 lines, score 285, 640/644 B (unchanged). Signed-y temp: 8 / 700, 640/644 B. memcpy and builtin memcpy snapshot: 13 / 1485, 624/644 B. Snapshot still precedes y adjustment; refused duplicate arms/empty wrappers were not retried.

Prior: docs/hard/hard-m7-stagerule1.md (F193, r2/r3); docs/hard/hard-m7-retry2a.md.

### main/game_80031618: func_80031D5C

Defined unsigned subtraction/addition/negation gives 8 lines, score 105, 112/112 B, versus baseline 9 / 110. An unsigned result is the same. Reusing the result local first as the backward limit, in either branch order, gives 18 / 300, 104/112 B. No MATCH; original FUNCTIONAL body retained.

Prior: docs/hard-ptrorder.md (func_80031D5C); docs/hard/hard-m7-mainold1.md; docs/hard/hard-m7-mainsmall1.md.

### main/game_80031618: func_800316BC

Initial in-use-word snapshot with the existing byte cursor: 25 lines, score 740, 128/120 B, versus baseline 26 / 1440, 124/120 B. A complete 0x24-byte typed slot with a word/byte union also remains 128 B; named byte fields: 25 / 1390. The preliminary array-byte union run used a stale linked ELF, so its score is excluded. No MATCH; source retained.

Prior: docs/hard/hard-m7-mainretry1.md; docs/hard/hard-m7-mainold1.md; docs/hard/hard-m7-retry11b.md.

### main/game_80031618: func_80031734

Initial in-use-word snapshot with the existing byte cursor: 25 lines, score 740, 128/120 B, versus baseline 27 / 1445, 124/120 B. Complete 0x50-byte typed slot with a word/byte union: 128 B; named byte fields: 25 / 1390. Preliminary array-byte union score excluded because its linked ELF was stale. No MATCH; source retained.

Prior: docs/hard/hard-m7-mainseventeenth1.md; docs/hard/hard-m7-retry11b.md.

### main/game_80037534: func_8003AD14

Typed key cursor confined to each real four-word inner array: 65 lines, score 1342, 1064/1068 B. Key plus result cursors: 49 / 1152, 1064/1068 B. Both lose to the baseline 51 / 282, 1068/1068 B. Earlier counter/declaration permutations were not repeated.

Prior: docs/hard/hard-m7-lane6.md; docs/hard/hard-m7-mainfifth1.md; docs/hard/hard-m7-mainbig5.md.

### main/game_8003B5B4: Stage_choice_setup

A compatible block-scope extern s32 Stage_downtown_setup_request[1] gives the same 13 lines / score 710 / 764 B. The canonical array type is preserved; refused scalar byte externs are not retried. Source retained.

Prior: docs/hard/hard-m7-retry10a.md.

## Pool entry measurements

Every row was measured with `.venv/bin/python tools/diff.py FUNC --unit UNIT --nonmatching` at the configured settings.
A zero in this entry table can still be a refused device; it is not a promotion. The report identifies the 41 rows without a fresh retry.

| Unit | Function | Entry verdict |
| --- | --- | --- |
| `st09/kind_actors` | `func_80109C94` | func_80109C94 (st09/kind_actors) (nonmatching): MATCH |
| `st05/text` | `func_80101420` | func_80101420 (st05/text) (nonmatching): MATCH |
| `st06/path_movers_and_talkers` | `func_80112C9C` | func_80112C9C (st06/path_movers_and_talkers) (nonmatching): MATCH |
| `st06/path_movers_and_talkers` | `func_80112F34` | func_80112F34 (st06/path_movers_and_talkers) (nonmatching): MATCH |
| `st1d/gunner_and_patrol` | `Stg_actor_reaction_begin` | Stg_actor_reaction_begin (st1d/gunner_and_patrol) (nonmatching): MATCH |
| `main/game_80037534` | `func_80037CD8` | func_80037CD8 (main/game_80037534) (nonmatching): MATCH |
| `main/game_80037534` | `func_80038370` | func_80038370 (main/game_80037534) (nonmatching): 2 differing lines (score 10) |
| `st11/text` | `func_80101218` | func_80101218 (st11/text) (nonmatching): 3 differing lines (score 15) |
| `main/game_80037534` | `func_80039B80` | func_80039B80 (main/game_80037534) (nonmatching): 4 differing lines (score 20) |
| `st1d/gunner_and_patrol` | `func_8010E278` | func_8010E278 (st1d/gunner_and_patrol) (nonmatching): 5 differing lines (score 25) |
| `main/game_80037534` | `Camera_move_start_scene_hold` | Camera_move_start_scene_hold (main/game_80037534) (nonmatching): 6 differing lines (score 30) |
| `main/game_80037534` | `Stage_choice_increment` | Stage_choice_increment (main/game_80037534) (nonmatching): 5 differing lines (score 30) |
| `st1d/gunner_and_patrol` | `func_8010D27C` | func_8010D27C (st1d/gunner_and_patrol) (nonmatching): 9 differing lines (score 45) |
| `main/game_80037534` | `Stage_choice_set` | Stage_choice_set (main/game_80037534) (nonmatching): 10 differing lines (score 60) |
| `main/game_80037534` | `Light_stage_models` | Light_stage_models (main/game_80037534) (nonmatching): 18 differing lines (score 90) |
| `main/game_80031618` | `func_80031F84` | func_80031F84 (main/game_80031618) (nonmatching): 13 differing lines (score 96) |
| `main/game_80031618` | `func_80031D5C` | func_80031D5C (main/game_80031618) (nonmatching): 9 differing lines (score 110) |
| `st09/kind_actors` | `func_801088B0` | func_801088B0 (st09/kind_actors) (nonmatching): 6 differing lines (score 130) |
| `st1d/gunner_and_patrol` | `func_8010CF78` | func_8010CF78 (st1d/gunner_and_patrol) (nonmatching): 9 differing lines, size 260 vs 268 bytes (score 247) |
| `main/game_80037534` | `Light_fixed_models` | Light_fixed_models (main/game_80037534) (nonmatching): 25 differing lines, size 464 vs 468 bytes (score 266) |
| `main/game_80037534` | `func_8003AD14` | func_8003AD14 (main/game_80037534) (nonmatching): 51 differing lines (score 282) |
| `st11/text` | `func_801007CC` | func_801007CC (st11/text) (nonmatching): 7 differing lines, size 640 vs 644 bytes (score 285) |
| `st12/near_actor_modes` | `func_801019EC` | func_801019EC (st12/near_actor_modes) (nonmatching): 23 differing lines (score 313) |
| `main/game_8002C794` | `Shadow_draw_queued_quad` | Shadow_draw_queued_quad (main/game_8002C794) (nonmatching): 7 differing lines, size 984 vs 968 bytes (score 433) |
| `st11/text` | `func_8010011C` | func_8010011C (st11/text) (nonmatching): 6 differing lines (score 460) |
| `main/game_80037534` | `func_80039E50` | func_80039E50 (main/game_80037534) (nonmatching): 25 differing lines (score 505) |
| `st1e/text` | `func_80100D84` | func_80100D84 (st1e/text) (nonmatching): 23 differing lines, size 204 vs 220 bytes (score 512) |
| `st03/text_80111524` | `func_80113DB8` | func_80113DB8 (st03/text_80111524) (nonmatching): 19 differing lines, size 240 vs 236 bytes (score 550) |
| `main/game_80037534` | `func_8003A264` | func_8003A264 (main/game_80037534) (nonmatching): 28 differing lines (score 590) |
| `main/game_80037534` | `func_80039630` | func_80039630 (main/game_80037534) (nonmatching): 38 differing lines (score 650) |
| `st00/text_80106B10` | `func_80107060` | func_80107060 (st00/text_80106B10) (nonmatching): 21 differing lines, size 344 vs 352 bytes (score 693) |
| `st12/near_actor_modes` | `func_80102E44` | func_80102E44 (st12/near_actor_modes) (nonmatching): 38 differing lines, size 540 vs 552 bytes (score 704) |
| `main/game_8003B5B4` | `Stage_choice_setup` | Stage_choice_setup (main/game_8003B5B4) (nonmatching): 13 differing lines (score 710) |
| `st03/text_801048E0` | `func_80108EC0` | func_80108EC0 (st03/text_801048E0) (nonmatching): 42 differing lines, size 540 vs 552 bytes (score 739) |
| `main/game_80031618` | `func_800316BC` | func_800316BC (main/game_80031618) (nonmatching): 26 differing lines, size 124 vs 120 bytes (score 1440) |
| `main/game_80031618` | `func_80031734` | func_80031734 (main/game_80031618) (nonmatching): 27 differing lines, size 124 vs 120 bytes (score 1445) |
| `main/game_80031618` | `func_80031AA4` | func_80031AA4 (main/game_80031618) (nonmatching): 53 differing lines (score 1565) |
| `st0f/text` | `func_80103A74` | func_80103A74 (st0f/text) (nonmatching): 40 differing lines, size 452 vs 436 bytes (score 1623) |
| `st05/trial_opening` | `func_8012B788` | func_8012B788 (st05/trial_opening) (nonmatching): 60 differing lines, size 368 vs 372 bytes (score 1810) |
| `main/game_8002C794` | `func_8002C8CC` | func_8002C8CC (main/game_8002C794) (nonmatching): 47 differing lines, size 320 vs 324 bytes (score 1858) |
| `st1b/route_actor` | `func_8010A380` | func_8010A380 (st1b/route_actor) (nonmatching): 44 differing lines, size 436 vs 424 bytes (score 1952) |
| `main/game_8002C794` | `func_8002C794` | func_8002C794 (main/game_8002C794) (nonmatching): 64 differing lines, size 304 vs 312 bytes (score 2170) |
| `main/game_80037534` | `func_80038894` | func_80038894 (main/game_80037534) (nonmatching): 209 differing lines, size 2628 vs 2616 bytes (score 2185) |
| `st03/text_801048E0` | `func_8010641C` | func_8010641C (st03/text_801048E0) (nonmatching): 39 differing lines, size 276 vs 236 bytes (score 2545) |
| `st1d/gunner_and_patrol` | `func_8010B77C` | func_8010B77C (st1d/gunner_and_patrol) (nonmatching): 44 differing lines, size 288 vs 340 bytes (score 3026) |
| `main/game_80037534` | `func_80038648` | func_80038648 (main/game_80037534) (nonmatching): 86 differing lines, size 628 vs 588 bytes (score 3778) |
| `st03/text_80111524` | `func_801125F8` | func_801125F8 (st03/text_80111524) (nonmatching): 75 differing lines, size 728 vs 772 bytes (score 4176) |
| `main/game_80037534` | `func_80039A60` | func_80039A60 (main/game_80037534) (nonmatching): 68 differing lines, size 256 vs 288 bytes (score 5615) |
| `main/game_80037534` | `func_800394AC` | func_800394AC (main/game_80037534) (nonmatching): 67 differing lines (score 5665) |
| `main/game_80037534` | `func_80037FB4` | func_80037FB4 (main/game_80037534) (nonmatching): 106 differing lines, size 908 vs 880 bytes (score 6176) |
| `main/game_80037534` | `func_8003A918` | func_8003A918 (main/game_80037534) (nonmatching): 122 differing lines, size 808 vs 780 bytes (score 8694) |
