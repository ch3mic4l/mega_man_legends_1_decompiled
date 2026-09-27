# Stage units and in-game areas

Maps the 44 code-overlay units in `config/overlays.us.yaml` (31 stage, 12 SHL arm-weapon, 1 SUPPORT)
to real in-game areas, where a play session lets us tell. Complements `docs/memory-map.md` (overlay
address layout) and `docs/boot-flow.md` §6 (the overlay-entry mechanism).

## Method

`tools/trace/loader.lua` (see `tools/trace/README.md`) logs file loads, archive chunks, overlay
first-exec and, in its phase-B GUI mode, user-placed area marks. This doc's evidence comes from one
30-minute phase-B play session, `build/trace/play-20260926-1724.log` (gitignored, a copy of
`loader.log`), read with:

```
.venv/bin/python tools/trace_report.py build/trace/play-20260926-1724.log
```

Three evidence levels are used below:
- **mark** — the player typed an area name in the marker window while a unit/sub-archive was
  resident; the strongest evidence, and the only kind that names a real area from play.
- **static** — a claim from a community source and/or the archive/file structure, made without a play
  session; it ranks *below* `mark` and must be upgraded (or corrected) by a future play session.
- **timing** — a unit's load/first-exec is bracketed by other observed events but was never itself
  marked, so nothing about *which* area it is can be said, only when it ran.
- **none** — the unit was never loaded in this session, and no static source was found for it either.

One mark has a typo in the raw log, `Kattlelox Island Underground Ruins Area 2` (seq 13); it is
normalized to `Kattelox` throughout this doc.

## Stage units

All 31 stage units (`config/overlays.us.yaml`, `kind: stage`), one row each. Archive lists are the
full set from that config; only the archives named in "Sub-archives" or the notes below were actually
observed loading in this session.

| Unit | Archive(s) | In-game area | Evidence |
|---|---|---|---|
| st00 | ST00.BIN | Ocean Tower (+ boss room) | mark |
| st01 | ST01.BIN | unknown | timing |
| st02 | ST02.BIN | unknown | timing |
| st03 | ST03.BIN, ST03B.BIN | Kattelox Island (+ Support Car entry) | mark |
| st04 | ST04.BIN, ST04B.BIN | Apple Market (+ shop interiors, see sub-archives) | mark |
| st05 | ST05.BIN | unknown | none |
| st06 | ST06.BIN | unknown | none |
| st07 | ST07.BIN | unknown | none |
| st08 | ST08.BIN | unknown | none |
| st09 | ST09.BIN | Kattelox Island Underground Ruins (+ "Area 2", no separate file load) | mark |
| st0a | ST0A.BIN | unknown | none |
| st0b | ST0B.BIN | unknown | none |
| st0c | ST0C.BIN, ST0CB.BIN, ST0CC.BIN | unknown | none |
| st0d | ST0D.BIN | unknown | none |
| st0e | ST0E.BIN | unknown | none |
| st0f | ST0F.BIN | unknown | none |
| st10 | ST10.BIN, ST10B.BIN | unknown | none |
| st11 | ST11.BIN, ST11B.BIN | unknown | none |
| st12 | ST12.BIN | unknown | none |
| st13 | ST13.BIN | unknown | none |
| st14 | ST14.BIN | unknown | none |
| st15 | ST15.BIN | unknown | none |
| st16 | ST16.BIN | unknown | none |
| st17 | ST17.BIN | unknown | none |
| st18 | ST18.BIN | unknown | none |
| st19 | ST19.BIN | unknown | none |
| st1a | ST1A.BIN | unknown | none |
| st1b | ST1B.BIN | unknown | none |
| st1c | ST1C.BIN | unknown | none |
| st1d | ST1D.BIN | unknown | none |
| st1e | ST1E.BIN | unknown | none |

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
- **st03**: marks "Kattelox Island" (x4, including after both underground-ruins and Apple Market
  visits) and "Support Car" (entered from st03; see SUPPORT below). `ST03B.BIN` is a data variant of
  st03, not a separate code unit — see below.
- **st04**: marks "Apple Market" and five shop names; see the st04 sub-archive table below. `ST04B.BIN`
  (in `config/overlays.us.yaml`) was never loaded in this session.
- **st09**: marks "Kattelox Island Underground Ruins" and "Kattelox Island Underground Ruins Area 2".
  Only one file load pair (`ST09.BIN`/`ST09_00.BIN`, frame 63614) covers both marks — "Area 2" is a
  different in-game area reached without a separate archive load, per the task's framing; this report
  does not otherwise explain the mechanism.
- **st18**: never visited in this session (no `s1=0x18` stage-entry-hook observation — see "$s1 as a
  stage index" below). It is also the one stage unit whose `entry_table` is classified `unknown` in
  `config/overlays.us.yaml` (every other stage unit is `pointer_table`); `docs/boot-flow.md` §6
  already flags this as an open item, unchanged by this session.
- All other rows (st05–st08, st0a–st0b, st0c–st17 except st09, st19–st1e): not visited in this
  session; no evidence either way. See "Static pass" for the sources checked and why none of them
  named a specific unit.
- **st01/st02 (inference, no area name)**: st01's code payload is only 8,192 bytes — far smaller than
  any other stage unit — which combined with its boot-time timing is consistent with a placeholder
  rather than a walkable area, but no source names it. st02 (43,008 bytes) is unremarkable in size; its
  timing (between the st00 and st03 sessions) is consistent with an opening transition stage, again with
  no source naming it. Neither table row changes.
- **st0c/st10/st11 (inference, no area name)**: `config/overlays.us.yaml` groups each of these under one
  unit by shared SHA-1, the same mechanism already established as fact for `ST03B.BIN` (below) — so
  st0c (3 archives), st10 and st11 (2 archives each) likely each hold one code payload reused across
  several data variants, possibly a base-area/Sub-Gate-or-Sub-City pairing like the ones Almar's Guide
  names elsewhere (see "Static pass"). No specific area name is attached to any of the three.

## Static pass (2026-09-26)

A ~1-hour static-only pass looking for a source that ties a specific *unit number* to a specific *area
name*, for the 25 units with no play evidence (plus a look at st01/st02). Result: no source cleared
that bar, so every one of the 25 stays `unknown`/`none`; sources tried are logged below so a later pass
doesn't repeat them.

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
`slot_addr = 0x80089714 + 4*s1`. This phase-B log's own first stage-entry-hook line is that same event
(frame 504, `s1=1`), and it adds nine more beyond it, for **10 observations in total**, covering `s1`
∈ {0, 1, 2, 3, 4, 9} (repeats included, since st03/st04 are revisited). Every one matches: `slot_word`
(read from `slot_addr`) equals `$v0` at the `jalr`, and equals that stage's own first-exec `pc`. This
is still only 6 distinct `s1` values out of 31 possible stage units — `st18` (`s1` would be `0x18`) was
not among them, so whether the mechanism is truly general (every stage index, not just the ones
visited) stays open, as does the table's full length.

## Play targets

Areas to visit in a short follow-up phase-B session to turn the most `static`/`none` rows above into
`mark`, in the in-game order given by almarsguides.com's walkthrough (see "Static pass"; this is real
story order, not a numbering guess, so it's a reasonable order to actually play, not a claim about
which `stXX` each one is):

1. Downtown, City Hall (both reachable from Kattelox Island/Apple Market without new equipment).
2. Cardon Forest, then Ruins #2, #3 and #4 (a linear ruins chain per Chapter 1 of the guide).
3. Yass Plains, then Clozer Woods, then Ruins #6 and #7.
4. Quarry (Marlwolf boss fight), then Uptown.
5. Cardon Forest Sub-Gate — obtain the Spring Set inside it, craft it into the Jump Springs on leaving,
   then use them to reach **Ruins #5** for the first time (Chapter 2; the same pass also revisits
   Ruins #2, #3, #4 and #6 for further treasure, now reachable with the Jump Springs). Chapter 3 later
   revisits Ruins #5 again with the Drill Arm specifically — worth a separate mark if it looks like a
   distinct load.
6. Later, once available: Lake Jynn Sub-Gate, Flutter, Clozer Woods Sub-Gate, Main Gate, Old City
   (+ Building 88), Downtown Sub-City, Uptown Sub-City, Old City Sub-City.

Mark each area distinctly on entry (as this session already did), including entering Ruins #2 through
#7 individually even if they turn out to share one file load — st09's "Area 2" case shows two named
areas can share a single archive load, so that's worth confirming or ruling out for the Ruins chain too.
There's no way to specifically target st18 (`entry_table: unknown`, still unexplained — see
`docs/boot-flow.md` §6): nothing above singles it out, so the best plan is to mark every new area
visited in the session and see which `s1`/unit shows up that this doc doesn't already have a mark for.
