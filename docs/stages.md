# Stage units and in-game areas

Maps the 44 code-overlay units in `config/overlays.us.yaml` (31 stage, 12 SHL arm-weapon, 1 SUPPORT)
to real in-game areas, where a play session lets us tell. Complements `docs/memory-map.md` (overlay
address layout) and `docs/boot-flow.md` §6 (the overlay-entry mechanism).

## Method

`tools/trace/loader.lua` (see `tools/trace/README.md`) logs file loads, archive chunks, overlay
first-exec and, in its phase-B GUI mode, user-placed area marks. This doc's evidence comes from three
phase-B play sessions:
- a 30-minute normal-play session, `build/trace/play-20260926-1724.log` (gitignored, a copy of
  `loader.log`);
- a **warp** session (`tools/trace`'s stage-warp feature, task warp r3/commit 68f90e9),
  `build/trace/play-20260926-2130-warp.log` (gitignored, a separate copy) — see "Warp session" below
  for how it differs from normal play;
- a second **warp** session aimed at the 14 units the first left as `warp-fall`/unknown, using the
  hover controls added in commit 99d70db, `build/trace/play-20260927-warp14.log` (gitignored, a
  separate copy) — see "Warp session 2" below.

Read with:

```
.venv/bin/python tools/trace_report.py build/trace/play-20260926-1724.log
.venv/bin/python tools/trace_report.py build/trace/play-20260926-2130-warp.log
.venv/bin/python tools/trace_report.py build/trace/play-20260927-warp14.log
```

Six evidence labels are used below (five kinds of evidence, plus `none`):
- **mark** — the player typed an area name in the marker window while a unit/sub-archive was
  resident and the stage entry that put them there was NOT substituted by a warp; the strongest
  evidence, and the only kind that names a real area reached exactly the way the game itself gets a
  player there.
- **warp-mark** — the player typed an area name while a unit was resident, but the stage-entry hook had
  just substituted an armed warp's target stage/area (`tools/trace_report.py` tags these "(reached by
  warp)"). It names the stage *code unit* the player saw as reliably as `mark` does — the stage-entry
  hook's own `s1` match is the same hard evidence `mark`/`timing` rows rely on elsewhere — but the spawn
  point came from whichever door the warp intercepted, not the stage's own natural entrance, and the
  area was the armed one (usually `00`; see "Warp session" below), so the specific room shown may not be where a
  normal player would first arrive. Ranks below `mark`, above `static`/`timing`.
- **warp-fall** — the stage-entry hook fired and matched (confirming the unit's own identity exactly as
  reliably as `warp-mark`), but the player spawned above the map with nothing to name — the only text
  available is "stNN fell"/"falling". The unit's *identity* is confirmed; its *area* is not, any more
  than `timing` confirms one. See "Units where the only mark is 'stNN fell/falling'" below.
- **static** — a claim from a community source and/or the archive/file structure, made without a play
  session; it ranks *below* `mark` and must be upgraded (or corrected) by a future play session.
- **timing** — a unit's load/first-exec is bracketed by other observed events but was never itself
  marked, so nothing about *which* area it is can be said, only when it ran.
- **none** — the unit was never loaded in this session, and no static source was found for it either.

Three marks have typos in the raw log: `Kattlelox Island Underground Ruins Area 2` (seq 13,
normal-play session), normalized to `Kattelox` throughout this doc; and, in the warp session, `st1a
fakkubg` (a typo for "falling") and `st1c falling'` (a stray trailing quote), both normalized to
"falling" throughout this doc. Warp session 2 has a case difference, not a typo: five marks name
"cutscene" — lowercase for st15/st16/st17/st18, capitalized `Cutscene` for st1e (and for one
stage=unknown mark, seq 8) — normalized to lowercase throughout this doc; see the st15/st16/st17/st18/
st1e note below.

### Warp session

`build/trace/play-20260926-2130-warp.log` was captured with `tools/trace`'s stage-warp feature
(`tools/trace/README.md`, "Stage warp"; mechanism in `tools/trace/loader.lua`, task warp r3, commit
68f90e9): arm a target stage/area, then walk through *any* door or area-transition trigger in-game, and
the game's own stage-entry commit is substituted with the armed stage/area instead of the door's real
destination. This let one session visit units far outside what normal play could reach in the time
available, at a real cost: the warp substitutes both stage and area, and this session almost always used
area `00` (the UI's default; one attempt armed `st07:01`, frame 21357), and the player's spawn position still comes from whichever
door triggered it, not from the target stage's own entrance. So a warped-to unit's *code identity* is
exactly as certain as a normal stage-entry-hook match (the same `s1`-vs-table-slot comparison
`docs/boot-flow.md` §6 already relies on), but the specific room the player lands in — and whether it is
walkable at all — is not: many of the units this session reached left the player falling above the map
with nothing nameable (see `warp-fall` above). The log also contains reset notifications after the
early Downtown/City Hall/st07 attempts: three at the same frame (14492, which may be one user reset
logged three times) and one more at frame 18622; and many `savestate_loaded` events throughout the rest of the
session (the player repeatedly restored one baseline save between warps rather than walking back to a
door each time); both events cancel any armed-but-unfired warp exactly as they do in normal play, and
`tools/trace_report.py`'s marks section resets "reached by warp" attribution across each one the same
way.

### Warp session 2

`build/trace/play-20260927-warp14.log` targeted the 14 units the first warp session left `warp-fall`
or otherwise unnamed (st07, st0b, st0f, st13, st14, st15–st18, st1a–st1e), using the hover controls
added in commit 99d70db (freeze-fall, nudge) to try to steer a warped-in fall onto ground instead of
past it. This session used **save-state loads exclusively** to reset between warps — 37
`savestate_loaded` events, and no crash or reset — the first GUI-session confirmation of the redux
save-state fix (commit 3b3dfa7; see `docs/emulator.md`). Every warp this session fired into area `00`,
whereas session 1 used area `00` almost exclusively (one exception: `st07:01`, frame 21357 — see "Warp
session" above). Nine of the fourteen targets now have a name (st15–st18, st1a–st1e); st07, st0b
(warped three times this session), st0f (never armed), st13 (never armed) and st14 still have none —
this session did not resolve them. The hover controls' Up/Down sign and freeze-fall steadiness are not
evaluated here; the user did not report on them this session.

## Verified by playthrough (2026-11)

The game's **save-location label** is the 13-glyph row `D_8008CE94[stage]`
(main RAM `0x8008CE94`; declaration in `src/main/memcard_save.c:998`).
`Save_image_build` saves `Game_stage[0]` at save-record offset `0x100`
(`memcard_save.c:622`); `Card_load_slots` copies that row's 13 bytes to the
slot's text buffer `D_8008D168[i]` (`:1162`). The save-choice paths use the same
lookup (`:1411`, `:1478`). **Area does not index this table.** These are save
labels, not a complete dictionary of room names: stage 0 even uses the empty-slot
label, and the museum's stage uses its district's name. A placeholder such as
`STAGE17` supplies no geographic name.

On 2026-11-14, read-only GDB probes on the PC build read the live stage, area
and selected row at the loop-top passes below, while replaying the existing
release inputs with CPU CD timing. The probe breaks on `pc_jev_state_text`
(`src/pc/game/jev_link.c:129`); `--jev-from PASS --jev-step 2000000` selects the
loop top, and the probe reads `ps1ram` at `0xC1B60` (stage), `0xC1B61` (area)
and `0x8CE94 + 13*stage`. Glyph indices are decoded with the game's font order;
no game data or new presses are committed. Local observations and replay logs
are under `build/pc/stagenames/`; the task report records the tested revision.

The census covered lane3 `417ec21ce`, lane6 `58ee4f7cd` and decomp `4c2ec38b7`
release manifests. All 31 units have an observation, so none needs an
**unreached/static** row. `museum-open` is lane6's existing route; all other IDs
are in lane3's manifest. The museum replay uses lane6's existing
`release-run-0wq89w0g-card-forest-entrance.mcd` as a scratch card on this lane's
PC program. No lane was merged and no destination was forged for these probes.

“Verified” means the original name agrees, or the originally unidentified scene
is now identified by the input route. “Corrected” means the game label differs,
an unknown is resolved, or the old cutscene description misses playable content.
A broader or placeholder **save label does not disprove the user's more specific
physical mark**. The abridged marks below are comparisons; the original table
and its notes remain unchanged immediately below this section.

| Stage | Unit | Area (decimal) | Milestone @ pass | Game save-location label | User mark (abridged) | Verdict |
|---:|---|---:|---|---|---|---|
| 0 | st00 | 1 | `first-ruin` @ 5000 | No data. | Ocean Tower (+ boss room) | corrected: label only; opening ruin |
| 1 | st01 | 0 | `boot-title` @ 300 | STAGE1 | unknown (timing) | corrected: intro/title; placeholder |
| 2 | st02 | 0 | `boss-kattelox` @ 18000 | STAGE2 | unknown (timing) | corrected: opening flight; placeholder |
| 3 | st03 | 1 | `boss-kattelox` @ 26500 | Cardon Forest | Kattelox Island (+ Support Car); Cardon Forest | verified: Cardon Forest |
| 4 | st04 | 0 | `story-gate-stage4` @ 34250 | Apple Market | Apple Market (+ shops) | verified |
| 5 | st05 | 0 | `route-uptown` @ 68355 | Downtown | Downtown (+ cutscene) | verified |
| 6 | st06 | 0 | `route-cityhall` @ 72879 | City Hall | City Hall | verified |
| 7 | st07 | 0 | `reset-attract-second-game` @ 12110 | STAGE7 | unknown (fell) | corrected: attract demo; placeholder |
| 8 | st08 | 0 | `card-lake-earned-life-takeoff-survey` @ 36000 | Uptown | Uptown (after fall) | verified |
| 9 | st09 | 0 | `route-subgate` @ 43220 | Ruins | Kattelox Island Underground Ruins (+ Area 2) | corrected: broader save label |
| 10 | st0a | 0 | `route-road_stage10` @ 59070 | Clozer Woods | Clozer Woods Sub-Gate | corrected: save label Clozer Woods |
| 11 | st0b | 2 | `seg_lake_earned_boat1` @ 31400 | Lake Jyun | unknown; maybe Lake Jyun | corrected: tentative name confirmed |
| 12 | st0c | 0 | `cave-stage12` @ 29780 | South Cardon | Cardon Forest Sub-Gate | corrected: South Cardon |
| 13 | st0d | 0 | `card-lake-earned-takeoff-survey` @ 34000 | Boat Shop | Lake Jyun | corrected: Boat Shop |
| 14 | st0e | 0 | `card-earned-cardon-arrival-survey` @ 25116 | Cardon Ruins | Cardon Forest Sub-Gate | corrected: Cardon Ruins |
| 15 | st0f | 2 | `card-attack-boss` @ 77277 | City Hall | unknown (fell) | corrected: City Hall return room |
| 16 | st10 | 0 | `route-car_heal_yass` @ 55000 | Yass Plateau | Yass Plains | corrected: Yass Plateau |
| 17 | st11 | 0 | `route-car_heal_yass` @ 56328 | Clozer Woods | Clozer Woods | verified |
| 18 | st12 | 0 | `card-lake-earned-life-clozer-air-first-survey` @ 6500 | Main Gate | Old City South Gate | corrected: Main Gate |
| 19 | st13 | 5 | `card-lake-earned-life-clozer-area5-survey` @ 26732 | Clozer Ruins | unknown (falling) | corrected: Clozer Ruins |
| 20 | st14 | 0 | `card-lake-earned-ruins-survey` @ 44996 | Lake Ruins | unknown (falling) | corrected: Lake Ruins |
| 21 | st15 | 0 | `seg_heal_stage8_ending` @ 74950 | STAGE15 | unidentified cutscene | verified: epilogue; placeholder |
| 22 | st16 | 1 | `card-lake-earned-life-clozer-air-first-survey` @ 13000 | STAGE16 | unidentified cutscene | verified: Flutter flight before air battle; placeholder |
| 23 | st17 | 3 | `card-lake-earned-life-clozer-air-first-survey` @ 23372 | STAGE17 | unidentified cutscene | corrected: air battle, playable area 3; placeholder |
| 24 | st18 | 1 | `card-lake-earned-life-takeoff-survey` @ 37000 | STAGE18 | unidentified cutscene | verified: Flutter takeoff; placeholder |
| 25 | st19 | 3 | `card-lake-earned-life-clozer-city-heal-survey` @ 20800 | Old City | Old City | verified |
| 26 | st1a | 0 | `seg_ch8_heal_terminal` @ 9760 | Main Gate | Main Gate | verified |
| 27 | st1b | 6 | `card-lake-earned-life-takeoff-survey` @ 40996 | Cardon Forest | Cardon Forest | verified |
| 28 | st1c | 1 | `museum-open` @ 31370 | Uptown | Kattelox Art Museum | corrected: broader save label Uptown |
| 29 | st1d | 0 | `seg_ch9_heal_subcity1` @ 28144 | Sub-City | Sub City (unspecified) | corrected: save spelling Sub-City |
| 30 | st1e | 0 | `seg_heal_stage8_ending` @ 60890 | STAGE1E | unidentified cutscene | verified: ending; placeholder |

**Names in the code** (m7-stageenum1): these labels give each unit a name, `enum StageId` in `include/stage_id.h`
(`STAGE_BOAT_SHOP = 0x0D`, ...); code compares `Game_stage` with those names, `config/overlays.us.yaml` lists each stage unit's
`name:`, and each stage overlay's first source file opens with a line naming it and its save label. The units keep their `stNN` ids. A label
two units share gets a distinct name from the user mark or the identified scene (st03/st1b, st0a/st11, st12/st1a, st06/st0f,
st08/st1c; `docs/naming.md`, "Where names live").

These are input-reached observations, with the existing prerequisites preserved:

- The New Game routes through City Hall/Yass/Clozer Woods have no forged story
  prerequisite. `card-attack-boss` is sampled during its New Game prefix, before
  its later save/loadout edit; stage 15 is the City Hall return room, not a warped
  destination. The attract-demo observation follows the recorded soft reset.
- The `card-earned-*`, `card-lake-earned-*` and `seg_lake_earned_boat1` observations
  inherit the documented Woods flag `0x604` forge in
  `card-earned-road-604-survey`. Their Cardon, Lake, Flutter, Clozer and city
  entries are then reached by inputs. This does not establish an entirely
  unassisted New Game chain beyond Woods.
- `seg_ch8_heal_terminal`, `seg_ch9_heal_subcity1` and
  `seg_heal_stage8_ending` retain the older join-card prerequisites: the Lake
  stage-13/chapter-4/equipment/flags recipe, Clozer's raised stage-19 entrance,
  and, for the ending, the later stage-29 and stage-8 joins. Their downstream
  doors/scenes are input-reached; these observations do not earn those seeds.
- The museum's existing Forest card inherits `uptown_nolife` equipment. Its
  museum opening and entry are earned by the recorded inputs, not by a museum
  stage override.

The formerly unnamed units are **st07: attract demo** (`STAGE7`), **st0b: Lake
Jyun**, **st0f: City Hall** (return room), **st13: Clozer Ruins**, and **st14: Lake
Ruins**. The old cutscene group resolves to **st15: epilogue**, **st16: Flutter
flight before the air battle**, **st17: air battle** (including playable area 3),
**st18: Flutter takeoff**, and **st1e: ending**. The last five still have only
`STAGE15`/`16`/`17`/`18`/`1E` save labels; the story descriptions come from the
replayed routes, not translated placeholder text. The transition handlers also
support this reading: st16 `flight_scene_cues.c:125,141` starts scenes `31`/`32`, st18
`text.c:144` starts `30`, and main `game_envelope.c:688` finishes the takeoff by
transferring to stage 27 / area 6 and raising the chapter. See the
[story-order table](pc-playthrough.md#story-order-m7-segroute19-r1) and the linked
segment records for the ending/air-battle sequence.

## Stage units

All 31 stage units (`config/overlays.us.yaml`, `kind: stage`), one row each. Archive lists are the
full set from that config; only the archives named in "Sub-archives" or the notes below were actually
observed loading in this session.

| Unit | Archive(s) | In-game area | Evidence |
|---|---|---|---|
| st00 | ST00.BIN | Ocean Tower (+ boss room) | mark |
| st01 | ST01.BIN | unknown | timing |
| st02 | ST02.BIN | unknown | timing |
| st03 | ST03.BIN, ST03B.BIN | Kattelox Island (+ Support Car entry); Cardon Forest (this session; see note) | mark |
| st04 | ST04.BIN, ST04B.BIN | Apple Market (+ shop interiors, see sub-archives) | mark |
| st05 | ST05.BIN | Downtown (+ "Downtown Cutscene" mark; see note — reached by a real door, not the warp) | mark |
| st06 | ST06.BIN | City Hall | warp-mark |
| st07 | ST07.BIN | unknown (fell) | warp-fall |
| st08 | ST08.BIN | Uptown (after an initial fall) | warp-mark |
| st09 | ST09.BIN | Kattelox Island Underground Ruins (+ "Area 2", no separate file load) | mark |
| st0a | ST0A.BIN | Clozer Woods Sub-Gate (see note — reached by a real door, not the warp) | mark |
| st0b | ST0B.BIN | unknown; "maybe Lake Jyun" (player's own tentative note, unconfirmed); re-warped 3× in session 2, still unnamed | warp-fall |
| st0c | ST0C.BIN, ST0CB.BIN, ST0CC.BIN | Cardon Forest Sub-Gate (see note) | warp-mark |
| st0d | ST0D.BIN | Lake Jyun | warp-mark |
| st0e | ST0E.BIN | Cardon Forest Sub-Gate (see note) | warp-mark |
| st0f | ST0F.BIN | unknown (fell) | warp-fall |
| st10 | ST10.BIN, ST10B.BIN | Yass Plains | warp-mark |
| st11 | ST11.BIN, ST11B.BIN | Clozer Woods (see note — reached by a real door, not the warp) | mark |
| st12 | ST12.BIN | Old City South Gate (see note — reached by a real door, not the warp) | mark |
| st13 | ST13.BIN | unknown (falling) | warp-fall |
| st14 | ST14.BIN | unknown (falling); re-fired in session 2, still unnamed | warp-fall |
| st15 | ST15.BIN | cutscene (unidentified; area 00 forced on warped entry, see note) | warp-mark |
| st16 | ST16.BIN | cutscene (unidentified; area 00 forced on warped entry, see note) | warp-mark |
| st17 | ST17.BIN | cutscene (unidentified; area 00 forced on warped entry, see note) | warp-mark |
| st18 | ST18.BIN | cutscene (unidentified; area 00 forced on warped entry, see note); see also the note on the stage-entry hook | warp-mark |
| st19 | ST19.BIN | Old City (see note — reached by a real door, not the warp) | mark |
| st1a | ST1A.BIN | Main Gate | warp-mark |
| st1b | ST1B.BIN | Cardon Forest (see note; also claimed by st03 and the st0c/st0e Sub-Gate rows) | warp-mark |
| st1c | ST1C.BIN | Kattelox Art Museum | warp-mark |
| st1d | ST1D.BIN | Sub City (unspecified which; see note) | warp-mark |
| st1e | ST1E.BIN | cutscene (unidentified; area 00 forced on warped entry, see note) | warp-mark |

Notes on individual rows:

- **st00**: marks "Ocean Tower" (x2) and "Ocean Tower Boss Room". See the st00 sub-archive table
  below.
- **st01**: `ST01.BIN` loads and first-execs (frames 422–504) before a second load of `DEMO_DAT.BIN`
  (frame 1948) — the first `DEMO_DAT.BIN` load (frame 188) precedes st01 too. Read together this is
  consistent with "st01 loads at boot before the title demo," but this session placed no mark during
  st01, so which screen/demo it actually draws stays unconfirmed — timing only.
- **st02**: loads (`ST02.BIN` request at frame 30267) and first-execs (stage-entry hook, frame 30477,
  `s1=2`) between the st00 session (last st00 sub-archive request at frame 27643) and st03's own load
  (`ST03.BIN` request at frame 30670) — about 403 frames between the st02 and st03 *load requests*.
  No mark was placed during st02, so, as with st01, only the timing is confirmed.
- **st03**: marks "Kattelox Island" (x4, from the normal-play session, including after both
  underground-ruins and Apple Market visits) and, in the warp session, "Cardon Forest" (seq 1 — placed
  before that session's first warp even armed, so this is normal-play `mark` evidence exactly like the
  "Kattelox Island" marks, not `warp-mark`). Per the user's own confirmation, "Cardon Forest" is the
  proper name of the area actually marked this time, not a mistake — both names are kept as st03
  plausibly spans several overworld areas, and this report does not guess at what distinguishes them.
  `ST03B.BIN` is a data variant of st03, not a separate code unit — see below.
- **st04**: marks "Apple Market" and five shop names; see the st04 sub-archive table below. `ST04B.BIN`
  (in `config/overlays.us.yaml`) was never loaded in this session.
- **st09**: marks "Kattelox Island Underground Ruins" and "Kattelox Island Underground Ruins Area 2".
  Only one file load pair (`ST09.BIN`/`ST09_00.BIN`, frame 63614) covers both marks — "Area 2" is a
  different in-game area reached without a separate archive load, per the task's framing; this report
  does not otherwise explain the mechanism. Warp session 2 placed a third "Underground Ruins" mark (seq
  11, frame 158868) also untagged "(reached by warp)", but this one is **not** treated as fresh
  real-door evidence: it sits right after a `savestate_loaded` event (frame 150730) with no
  `MAP_A1.BIN`/`EXIT_MAP.BIN` load pair in between (unlike the st05/st0a/st11 cases below, which do
  have that pair) before `ST09.BIN` reloads and the stage-entry hook fires (frame 152569). A save
  state restores RAM, and `tools/trace_report.py` unconditionally clears its one-shot "reached by warp"
  bookkeeping on every `savestate_loaded` event (`tools/trace_report.py`'s
  `_process_overlay_and_mark_events`) — so an untagged mark placed shortly after a state load, with
  nothing else distinguishing a real transition, could just as easily be the state resuming exactly
  where an earlier warp left off. st09 was already `mark`-grade from the normal-play session, so this
  doesn't change its row either way; it's recorded here only so a future pass doesn't mistake the
  absence of a warp tag, right after a state load, for proof of a real door.
- **st0d**: marked "Lake Jyun" this session. Spelled as the user gave it, matching the MMKB wiki page
  title (`megaman.fandom.com/wiki/Lake_Jyun`); Almar's Guide (see "Static pass") spells the same place
  "Lake Jynn" — noted as an aside only, not used as the row's own spelling.
- **st0c/st0e ("Cardon Forest Sub-Gate", same name from two different units)**: both warp-marked with
  the identical name. Per the user, these are recalled as **different areas of the same place**, not a
  naming mistake or a duplicate unit — recorded here as the user's own recollection, not independently
  proven by this session's evidence (a single "Cardon Forest Sub-Gate" mark from each unit does not by
  itself distinguish "two areas of one place" from "the player misidentified one of them"). Warp
  session 2 re-warped st0c and placed a fourth Cardon-Forest-family mark, this time just "Cardon Forest"
  (seq 9, frame 104578, still tagged reached-by-warp) — dropping "Sub-Gate" rather than adding a new
  name. Row unchanged (still `warp-mark`, still "Cardon Forest Sub-Gate"); noted here alongside st1b's
  own plain "Cardon Forest" mark (see the st1a/st1b/st1c/st1d note below) since both sessions' naming for
  this family keeps drifting between "Cardon Forest" and "Cardon Forest Sub-Gate" without settling which
  unit is which. (Session 2's very first mark, seq 1 "Cardon Forest" at frame 3339, right after the
  session's opening two `savestate_loaded` events, has `stage=unknown` — the report had not
  re-established the resident unit after the save-state loads, not that RAM held nothing, so it names
  no row and isn't counted among these four.)
- **st0b**: marked "st0b fell, maybe Lake Jyun" — the player's own tentative, unconfirmed guess at the
  area, recorded as-is (see st0d above for the confirmed "Lake Jyun" spelling this note also uses).
  Table row kept as `unknown` (not "Lake Jyun") since the mark itself says "maybe."
- **st12/st19 ("Old City South Gate" / "Old City"), reached by a real door, not the warp itself**: both
  marks lack `tools/trace_report.py`'s "(reached by warp)" tag, unlike every other newly-named unit in
  this session, and the log explains exactly why. The session did warp into st12 (`kind=fired
  stage=0x12`, frame 95691, and again frame 128674) but placed no mark either time. Between the second
  st12 fire (frame 128674) and the "Old City" mark (seq 16, frame 136747), the stage-entry hook records
  a real, un-substituted transition to `s1=25` (st19) at frame 134752 — with no `warp_armed`/`warp_fired`
  pair anywhere in between — so the player walked there through an actual in-game door after the warp
  landed them near it, not via a second warp. The same is true in reverse for "Old City South Gate"
  (seq 17, frame 152797): another un-substituted `s1=18` (st12) stage-entry at frame 137782 precedes it,
  again with no warp event bracketing it. Both marks are therefore `mark`-grade evidence, not
  `warp-mark` — actually stronger than most of this session's rows, since the game's own logic (not a
  substitution) put the player there.
- **st05/st0a/st11 ("Downtown" / "Clozer Woods Sub-Gate" / "Clozer Woods"), upgraded from `warp-mark` to
  `mark` by warp session 2**: same reasoning as st12/st19 above, checked the same way. "Downtown" (seq
  3, frame 12759): the first "City Hall" mark (seq 2, frame 9599) is genuinely `(reached by warp)` —
  `warp_fired stage=0x06` at frame 6147 precedes its stage-entry hook (frame 6486) with no
  `savestate_loaded` between them. But the *next* stage-entry hook (frame 12056, `s1=5`, feeding the
  "Downtown" mark) has no `warp_armed`/`warp_fired` pair anywhere between it and the previous hook, and
  is preceded by a plain `MAP_A1.BIN`/`EXIT_MAP.BIN` load pair (frames 8657/9813, straddling the City
  Hall mark itself — MAP_A1 loads before it, EXIT_MAP after) before `ST05.BIN` reloads at frame 11711 —
  the same area-transition file pair every ordinary door load shows elsewhere in this doc — so the
  player walked from City Hall into Downtown through a real door. "Clozer Woods Sub-Gate" (seq 7, frame
  60981) and "Clozer Woods" (seq 6, frame 60256) are the same pattern in miniature: `warp_fired
  stage=0x0a` (frame 53601) genuinely drives the Sub-Gate's *first* stage-entry hook (frame 53888), but
  the hook feeding each of these two marks (frames 58715 and 60672) has no warp event before it either —
  each is preceded by its own `MAP_A1.BIN`/`EXIT_MAP.BIN` pair (frames 58102/58424 before `ST11B.BIN`
  reloads at frame 58498, feeding the 58715 hook and the "Clozer Woods" mark; frames 59187/59305 before
  `ST0A.BIN` reloads at frame 60385, feeding the 60672 hook and the "Clozer Woods Sub-Gate" mark) —
  consistent with the player walking Sub-Gate → Woods → Sub-Gate through real doors between the two
  connected areas. None of the
  three has a `savestate_loaded` event anywhere between its driving hook and its mark, so (unlike st09
  above) there's no staleness concern here.
- **st18, the stage-entry hook itself**: this session's warp is also the first-ever observation of
  `s1=0x18` (decimal 24) at the stage-entry hook (`0x8001F328`) — twice, from two separate warp/fire
  events (frames 167100 and 169804; a third st18 arm attempt in between was cancelled by a savestate
  load before it could fire). Both successful observations report `slot_addr=0x80089774` (`=
  0x80089714 + 4*0x18`) and
  `slot_word=0x80100004`, matching st18's own first-exec `pc` (`0x80100004`, from the overlay-load
  record) exactly — the same table, indexed the same way, as every other stage unit this doc has ever
  observed. See "$s1 as a stage index" below and `docs/boot-flow.md` §6, which this session's data
  updates. st18 is still the one stage unit whose `entry_table` is classified `unknown` in
  `config/overlays.us.yaml` (every other stage unit is `pointer_table`); this task does not change that
  classification, only records what the new dynamic evidence shows (the same shared table, indexed the
  same way, resolving to st18's own real first-exec `pc` — no different from any other stage unit
  observed).
- **st15/st16/st17/st18/st1e ("cutscene"/"Cutscene"), warp session 2**: all five marks are tagged
  "(reached by warp)" and name only "cutscene", not a specific scene — the user's own instruction was to
  record these as-is, not to guess which cutscene plays. Two case variants appear in the raw log:
  lowercase "cutscene" (st15, st16, st17, st18) and capitalized "Cutscene" (st1e, and also seq 8, placed
  while `stage=unknown` right after a savestate load — recorded here as a note only, since it names no
  resident unit). Both are normalized to lowercase "cutscene" in the table above and treated as the same
  observation: every warped entry here forces area `00` (see "Warp session"/"Warp session 2"), and a
  forced area `00` landing on cutscene-triggering ground is a plausible, simple explanation, but this
  report does not otherwise identify the scene. The area these five units' *real* (non-warped) door
  leads to is therefore still unnamed.
- **st1a/st1b/st1c/st1d, warp session 2**: "Main Gate" (st1a) and "Kattelox Art Museum" (st1c) are new
  area names not seen anywhere else in this doc or the "Static pass" static sources except "Main Gate"
  itself, which the static pass's own almarsguides.com list already named as a real area with no unit
  assigned (see "Play targets") — st1a now fills that gap. "Cardon Forest" (st1b, seq 20) is the same
  name st03 (seq 1, normal play) and the st0c/st0e Sub-Gate rows already use; per the user's instruction
  this session, it's recorded and cross-referenced here without resolving which unit is the "real"
  Cardon Forest — st03, st0c, st0e and now st1b all warp- or normal-marked the identical name, and this
  report does not distinguish between them. "Sub City" (st1d, seq 22) matches the *category* of area the
  static pass's "Play targets" gap already named (the "three Sub-City areas: Downtown, Uptown, Old
  City"), but the mark itself doesn't say which of the three — st1d is recorded as "Sub City" only,
  not tied to a specific one of those three yet.
- **st01/st02 (inference, no area name)**: st01's code payload is only 8,192 bytes — far smaller than
  any other stage unit — which combined with its boot-time timing is consistent with a placeholder
  rather than a walkable area, but no source names it. st02 (43,008 bytes) is unremarkable in size; its
  timing (between the st00 and st03 sessions) is consistent with an opening transition stage, again with
  no source naming it. Neither table row changes; neither was targeted by the warp session (both are
  boot-time units already covered by the normal-play session, not worth warping to).
- **st0c/st10/st11 (`config/overlays.us.yaml` groups each under one unit by shared SHA-1)**: the same
  mechanism already established as fact for `ST03B.BIN` (below) — st0c (3 archives), st10 and st11 (2
  archives each) likely each hold one code payload reused across several data variants, possibly a
  base-area/Sub-Gate-or-Sub-City pairing like the ones Almar's Guide names elsewhere (see "Static
  pass"). All three now have a warp-mark name (Cardon Forest Sub-Gate, Yass Plains, Clozer Woods
  respectively, above); which specific data variant/archive corresponds to which in-game moment is still
  not established, since the warp session's marks don't distinguish between a unit's own archives.

### Units where the only mark is "stNN fell/falling"

st07, st0f, st13 and st14 were all reached by a warp whose stage-entry hook fired and matched (the
unit's own code identity is exactly as confirmed as any `warp-mark` row's), but the player spawned
above the map every time, with nothing to name beyond "stNN fell" or "stNN falling" — evidence
`warp-fall`. Their in-game area stays completely unknown; only their existence and code identity are
confirmed. st0f and st13 were never even armed in session 2 (see "Warp session 2"); st07 and st14 were
re-fired but again left nothing to mark. A future session reaching any of these through a real door, or
a warp landing that happens not to be over open space, would be the way to actually name them.

Session 1 left st13–st18 and st1a–st1e in this same "fell/falling" state; session 2's hover controls
(commit 99d70db) resolved nine of those eleven — st15–st18 and st1a–st1e now have `warp-mark` rows
above. st13 and st14 are the two that stayed unresolved (see the previous paragraph); st18 additionally
keeps its own note below about participation in the shared stage-entry table, established in session 1
before session 2 gave it a name.

## Static pass (2026-09-26)

A ~1-hour static-only pass looking for a source that ties a specific *unit number* to a specific *area
name*, for the 25 units with no play evidence (plus a look at st01/st02). Result: no source cleared
that bar, so every one of the 25 stays `unknown`/`none`; sources tried are logged below so a later pass
doesn't repeat them. (This pass predates the warp session above, which has since given most of these 25
units a `warp-mark` or `warp-fall` row in the table — kept here unchanged as the historical record of
what static sources were actually checked and found wanting.)

Sources tried:
- **tcrf.net** — [`Mega_Man_Legends`](https://tcrf.net/Mega_Man_Legends),
  [`Proto:Mega_Man_Legends`](https://tcrf.net/Proto:Mega_Man_Legends),
  [`Mega_Man_Legends/Source_Code`](https://tcrf.net/Mega_Man_Legends/Source_Code) — serves
  automated/AI fetchers a notice page ("LLM- / AI Agent-Specific Information …") instead of article
  content, so none were usable by this tool; a human reading these pages directly could still check
  them.
- **Fandom wikis** —
  [`dwn009.fandom.com/.../Script/ST00`](https://dwn009.fandom.com/wiki/Mega_Man_Legends_(video_game)/Script/ST00),
  [`megaman.fandom.com/.../Mega_Man_Legends_walkthrough`](https://megaman.fandom.com/wiki/Mega_Man_Legends_walkthrough)
  — every fetch returned HTTP 402 Payment Required, inaccessible to this tool right now.
- **Wikipedia**, [`Mega_Man_Legends`](https://en.wikipedia.org/wiki/Mega_Man_Legends) — too sparse, no
  stage numbering.
- **[`ChrisNonyminus/mml1`](https://github.com/ChrisNonyminus/mml1)** (facts only, no code/config
  copied, per `docs/legal.md`) — has its own splat/archive configs for the same `ST*.BIN` files,
  confirming our archive structure, but no area-name or numbering data anywhere in it.
- **romhacking.net**, [`games/808`](https://www.romhacking.net/games/808/) (the game's own page) plus a
  forum search — the search surfaced only unrelated debug-menu material (a *Mega Man 8* thread,
  [`forum/index.php?topic=17158.0`](https://www.romhacking.net/forum/index.php?topic=17158.0), and
  *Mega Man Legends 2* notes); no MML1 unit-to-area mapping.
- **almarsguides.com**, full playthrough
  [Chapter 1](https://almarsguides.com/retro/walkthroughs/PS1/Games/MegaManLegends/FullPlaythrough/Chapter1/),
  [Chapter 2](https://almarsguides.com/retro/walkthroughs/PS1/Games/MegaManLegends/FullPlaythrough/Chapter2/),
  [Chapter 3](https://almarsguides.com/retro/walkthroughs/PS1/Games/MegaManLegends/FullPlaythrough/Chapter3/)
  — a real, in-order area list (Kattelox Island, Apple Market, Ruins 1–7, Downtown, City Hall, Cardon
  Forest (+ Sub-Gate), Yass Plains, Clozer Woods (+ Sub-Gate), Quarry, Uptown, Lake Jynn Sub-Gate,
  Flutter, Main Gate, Old City (+ Sub-City), Building 88, Downtown/Uptown Sub-City), but it never names
  an `stXX` unit number, so it can't name any specific unit — used only for the inference notes above
  and "Play targets" below.

File-structure findings (`+0x40` path field of every chunk header, read directly per
`docs/formats/archive.md`; no payload bytes involved):
- Every stage's resource paths are generic per-stage codes (e.g. `..\OBJ\ST05\AR00A\...`,
  `..\SCR\ST05\SC400.TIM`) — no path names a real English location, for any of the 25 units.
- st18's sub-archive count (1) and main-archive size (136 KB) are unremarkable next to the other
  units — nothing in the file structure singles it out.
- st0c/st10/st11 each share one code payload across 2–3 archives, the same mechanism as `ST03B.BIN`
  (see notes above).

Calibration (against the 6 known units, as required): only the 4 *marked* units have a confirmed name
to check, and those agree with story order — 0 < 3 < 4 < 9 matches Ocean Tower → Kattelox Island →
Apple Market → Underground Ruins. st01 and st02 are excluded from this check: neither has a confirmed
area name, and st01's own timing (loads at frames 422–504, before st00's first sub-archive load at
frame 2434) means unit numbers are *not* monotonically increasing across all six — st01 loads before
st00, not after it. This pattern was not used to assign an area name to any unit.

### st03B: a data variant of st03

`ST03B.BIN` (file requests at frames 97195 and 103906) loads and first-execs the *same* code payload
as plain `ST03.BIN`: identical VRAM window, path (`..\PROGBIN\R3_ST03.BIN`), first-exec `pc`
(`0x801004bc`) and payload size (118784 bytes) as every other `unit=st03` overlay-load event in this
log, and it shares the same `ST03_00.BIN` sub-archive that plain `ST03.BIN` uses. Both stage-entry-hook
observations for these loads report `s1=3`, same as plain `ST03.BIN`. So `ST03B.BIN` is recorded here
as a data variant of the st03 code unit (matching `config/overlays.us.yaml`, which already lists both
archives under one `st03` entry) — this report does not guess at what distinguishes the two archives
in-game.

### st00 sub-archives

`ST00_00.BIN` through `ST00_04.BIN` load in order as Ocean Tower progresses (file-request frames:
2434, 4535, 10795, 23365, 27643). Only `ST00_03.BIN`'s load (frame 23365) sits close to a mark — it
immediately precedes "Ocean Tower Boss Room" (frame 23685) — so that pairing is noted but not treated
as strong as the st04 pattern below (two other file requests, `SUB_WPN.BIN`/`EXIT_SUB.BIN`, intervene
earlier in the sequence, and `ST00_04.BIN` loads *after* the boss-room mark, so it is not shown to be
the boss room itself). No other st00 sub-archive has a distinguishing mark.

| Sub-archive | First load (frame) | Notes |
|---|---|---|
| ST00_00 | 2434 | unknown; loads with the initial `ST00.BIN` request |
| ST00_01 | 4535 | unknown |
| ST00_02 | 10795 | unknown |
| ST00_03 | 23365 | loads immediately before the "Ocean Tower Boss Room" mark (weak timing evidence only) |
| ST00_04 | 27643 | unknown; loads after the boss-room mark |

### st04 sub-archives

Each shop sub-archive loads immediately before its matching mark, and `ST04_00.BIN` (the market
exterior) reloads between every shop visit — the load-then-mark order, and the `ST04_00.BIN` reload
between shops, are both visible directly in the file-request log:

| Sub-archive | In-game area | Evidence |
|---|---|---|
| ST04_00 | Apple Market (exterior) | mark (loads right before each "Apple Market" mark; reloads between every shop) |
| ST04_01 | Junk Shop | mark |
| ST04_03 | Dress Shop | mark |
| ST04_02 | Electric Goods Store | mark |
| ST04_04 | Tailor Chinos | mark |
| ST04_05 | High Necked Record Shop | mark |

(Table ordered by first visit, not sub-archive number, to match the play session.)

## SUPPORT

The single SUPPORT unit (`config/overlays.us.yaml` `id: support`, archives `SUPPORT.BIN`/
`SUPPORT2.BIN`) was entered from st03 ("Kattelox Island"): `SUPPORT.BIN` was requested at frame
117602, and the "Support Car" mark followed at frame 120788. The trace's overlay-load record shows
SUPPORT's real entry: `pc=0x801D8130`, matching `docs/boot-flow.md` §6's static direct-call-site
finding (`0x800162D0 → 0x801D8130`) exactly. `SUPPORT2.BIN` was never loaded in this session.

## SHL

One SHL unit loaded in this session: `shl_0b` (`ARM12R.BIN`), requested at frame 123186 — after the
"Support Car" mark (frame 120788), near the very end of the 30-minute capture, and followed only by
`EXIT_SUP.BIN`. Its entry was **not** observed — `tools/trace_report.py` flags this load
`load_without_observed_entry`. So this session confirms only that `shl_0b` loads after entering the
Support Car from Kattelox Island; SHL's entry mechanism itself is still unconfirmed (see
`docs/boot-flow.md` §6). No other SHL unit was loaded in this session.

## $s1 as a stage index

`docs/boot-flow.md` §6 previously reported one dynamic observation (from the earlier headless capture,
frame 504, `s1=1`) that `$s1` at the stage-entry hook (`0x8001F328`) equals the stage number, with
`slot_addr = 0x80089714 + 4*s1`. The normal-play phase-B log's own first stage-entry-hook line is that
same event (frame 504, `s1=1`), and it adds nine more beyond it, for 10 observations covering `s1` ∈
{0, 1, 2, 3, 4, 9} (repeats included, since st03/st04 are revisited).

The warp session adds 52 more observations, one for (almost) every stage/area pair it warped into,
covering `s1` ∈ {1, 3, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26,
27, 28, 29, 30} — 27 distinct values, including `s1=0x18` (24, st18) for the first time (see the st18
note above). **Combined total: 62 observations, covering all 31 distinct `s1` values from 0 through 30
— every stage unit this doc tracks.** Every single one matches: `slot_word` (read from `slot_addr =
0x80089714 + 4*s1`) equals `$v0` at the `jalr`, and equals that stage's own first-exec `pc` (cross-
checked against the overlay-load record for every warped-to unit, not just visually spot-checked).
This settles `docs/boot-flow.md` §6's own previously-open question — whether the mechanism is general
across every stage index, not just the ones a normal session happened to visit — for the entry
mechanism itself: it is the same shared table, indexed the same way, for all 31 stage units without
exception, `st18` included. It does **not** by itself resolve `st18`'s `entry_table: unknown`
classification in `config/overlays.us.yaml`, which this task leaves unchanged (see the st18 note
above) — only the boot-flow-level dataflow claim ("this hook reads a fixed table indexed by `$s1`,
and every index resolves correctly") is what's now confirmed for all 31, not the separate config
classification of how st18 in particular gets *entered*.

Warp session 2 adds 35 more observations, covering `s1` ∈ {1, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16,
17, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30} — 25 distinct values, all of them already inside the set
the first two logs together established. **New combined total: 97 observations (10 + 52 + 35), still
covering exactly the same 31 distinct `s1` values, 0 through 30** — this session confirmed the mechanism
again for units it re-warped (e.g. st09, st11, st14) but did not extend the set of indices covered,
since session 1 had already reached all 31. Every one of these 35 still matches `slot_word` = `$v0` =
that stage's own first-exec `pc`, so nothing here changes the settled conclusion above — it's recorded
for completeness of the observation count only, not because it resolves anything further about
`docs/boot-flow.md` §6.

## Play targets

The two warp sessions above have now named all but a handful of what this section used to send a
normal-play session after — trimmed here to what's still genuinely unnamed. Three different kinds of
gap remain:

1. **Units neither warp session could name**: st07 (fired 4 times in session 1, once more in session 2 —
   5 total) and st0b (fired once in session 1, 3 more times in session 2 — 4 total) previously fell above
   the map with nothing to name (st0b's own mark is a tentative "maybe Lake Jyun"); session 2's extra
   fires placed no mark at all either time. st0f and st13 were warped in session 1 (also with nothing to
   mark) but never even armed in session 2 (see "Warp session 2"). st14 was warped in both sessions and
   left nothing to mark both times. A normal-play door into any of
   these (or a future warp landing that happens not to be over open space) is the only way to actually
   name them; nothing in this doc singles out which real-world area any particular one might turn out to
   be.
2. **The five "cutscene" units (st15–st18, st1e)**: each names only "cutscene," not which one — the
   *area* their real (non-warped) door leads to is still unknown, even though their code identity and a
   generic "plays a cutscene" fact are now confirmed. Reaching any of these through a real door (rather
   than a forced-area-`00` warp landing) is the way to find out what area, if any, surrounds that
   cutscene.
3. **st01, st02 (timing only)**: neither has ever had a mark placed during it, in any of the three
   sessions — both are boot-time units (see the st01/st02 note above), and their timing, not an area
   name, is all this doc has. Neither warp session targeted them; both remain timing-only, with their
   roles and area names unresolved. The warp tool accepts stages 00–1e regardless of normal play order.

One real-area gap from `almarsguides.com`'s walkthrough (see "Static pass") is now only partly open:
Ruins #2 through #7 individually (only "Underground Ruins"/"Area 2" are named so far, both from st09 —
neither warp session distinguished any further rooms within it), Quarry (Marlwolf boss fight), Flutter,
and Building 88 still have no unit assigned; Main Gate is now st1a, and one of the three Sub-City areas
(Downtown, Uptown, Old City) is now "Sub City" via st1d, though which of the three it is stays
unresolved (see the st1a/st1b/st1c/st1d note above).

Mark each area distinctly on entry, including Ruins #2 through #7 individually even if they turn out to
share one file load — st09's "Area 2" case shows two named areas can share a single archive load, so
that's worth confirming or ruling out for the Ruins chain too.
