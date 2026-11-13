# P-S51 — chained chapter 7 through the Flutter to Clozer

`m7-segroute51-r1`, lane3. This replaces P-S48's bounded missed-NPC survey
and the registered `seg_flutter_clozer` recipe route. It does not yet join
lane6's console or area-3 legs: the task requires the orchestrator's notice
that segroute46–48 are merged before merging master once. No such notice
had arrived during this recording.

## The moving NPC and Roll

The chapter-7 area-7 NPC is kind 0x25, selector 1, message entry 0x30,
initially `(1160,-1,236)` (`st1b` spawn row `D_8010D928`). It walks;
its initial coordinates are not a reliable talk waypoint. In
`src/ovl/st1b/text_801079C0.c`, `func_801079C0` draws a random countdown
and changes its walking speed near the player. `func_801084A0` starts
conversation only when the selected record address `D_800B5334` equals
this NPC; it holds the player and camera, clears that selection, and
the walking handler switches to state 4. Merely standing at the spawn
does not establish that selection.

The successful input driver followed the current record at 0x8009F108,
approached within 170 XZ units, turned toward it to within 100 yaw units,
and tapped CIRCLE. Those are the driver's measured tolerances. The engine's
`Actor_seek_target` requires normal player mode, an enabled held button,
no blocking player flags, and a live candidate (flags &3 ==3) with an owner
box. `func_800414F0` tests that box against facing probes at distances
0x50, 0x80 and 0xB0, with expanding XZ margins and the box's vertical
bounds. The nearest nonzero result must be below0xD0. A passive write
watch confirms that this function selects 0x8009F108 at10057. The NPC's
handler consumes this selection; coordinates and facing alone do not
bypass the box and player-state checks.
Both questions take choice 1: ST03_07 entry 0x30 → 0x32 → 0x34, whose
command at offset 0x1476 sets scene flag 0x1F0. At pass 10944, passive
PC observation confirms 0x1F0 set; the player is `(844,-1,191)`, yaw2804,
and the NPC is `(965,-1,236)`.

Return through area-7 door 2 at `(192,-232)` to area 6, then approach Roll
at `(-64,253)`. Her entry 0x14 opens menu 0x15; choice 2 reaches 0x17
with 0x1F0 set, otherwise it takes the refusal entry 0x28. Confirmation
choice 0 sets scene flag 0x604 (ST03_06 command offset 0x860). Passive
observation confirms it at 12354, player `(-127,-1,191)`, yaw2048, HP96.
There is no flag write by a driver, card recipe or debugger.

## Replayed route and copied card

The committed 626-press file is
`config/pc_play_seg_flutter_clozer_chained.press`. It Continues
`card-lake-chained-chapter7`, using CPU CD timing. Continue restores the
saved HP29 to HP96 through the game, as in P-S48. No new forge is added.

| Pass | Input-earned observation |
|---|---|
| 7900 | Flutter, stage27/area6, chapter7/7, HP96 |
| 10944 | Both NPC questions answered1; 0x1F0 set |
| 12354 | Roll menu2, confirmation0; 0x604 set |
| 12400 | Stage22/area0 flight |
| 13600 | Stage19/area11, landed Flutter |
| 15198–15200 | Stage19/area0, `(-256,-34,-876)`, yaw2048, HP96, chapter7/7, message0 |

The original landed-Flutter tail is shifted by -82326 passes after the
adapted dialogue. The normal PC replay reaches the end with errors0 and
midpass0; end picture SHA1 `33dc96d514f919558e413d681d41afadfb153998`.
Evidence is under ignored `build/pc/segroute51/flutter-pc/`.

The normalized input SHA-256 (`pressscript.format_script`, min_hold=1) is
`00ad27b98c9db5ca9d1a99a476cbc4172d5f81c7ad6c5dbc3e19a5124bf43ad6`.
Reproduce with an existing generated chapter-7 card:

```sh
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_flutter_clozer_chained.press --backend pc --cd-timing cpu --card1 build/pc/cards/segroute48-lake-chained-chapter7.mcd --from-pass 7900 --step 1 --end-pass 15200 --out build/pc/segroute51/flutter-pc --timeout 1000
```

`card-clozer-chained-area0` copies this endpoint (`chain: copy`, save15199,
end15200), with no stage, entry, position, chapter, flag or equipment override.
A focused generation passes all facts. A separate six-press Continue replay
reaches 7900 at the same area0 pose, HP96 and chapter7/7. This is the card
for joining lane6's next legs. It has not earned the console's 0x4C or the
area-3 → area-5 endpoint.

`seg_flutter_clozer_chained` now asserts the successful endpoint, and the
copied card is registered. `seg_flutter_clozer` and its sole recipe producer
`seg_lake_takeoff_join_card` are removed: no remaining registered entry needs
that producer. The three legacy connected/takeoff/Flutter input files remain
historical controls, with no active release entry. The separate
`seg_lake_takeoff_card` still serves `seg_lake_takeoff`; isolated Lake and
Clozer recipes retain their own consumers. There are 209 release entries.

## One same-card Redux comparison

The single comparison replays all 626 presses to 15200. It completes in
543 seconds with errors0/midpass0, ending at the same stage19/area0 pose,
HP96 and chapter7/7. Strict first difference is 7904 (same through7903):
rand_calls PC59 versus Redux58. First difference outside rand_calls is
11821: gmode PC3 versus Redux2. In total 41 of 7301 state lines differ.
This establishes the endpoint on both backends, not complete state or pixel
identity. Redux end picture SHA1 is
`83654de1e0e15e86abd04cac1c911ab771e84d69`. The black-box startup log reports
System ROM Version 4.1, 12/16/97 A; no BIOS bytes or Redux implementation
were inspected. Evidence: `build/pc/segroute51/flutter-redux/`.

## Woods phase 2 remains open

The input trials start from `card-road-stage10` and the existing
`pc_play_woods_boss_mines.press` endpoint at 7700. Passive reads identify
the boss at 0x800C3B24 and the carrier at 0x8009F108. Six recorded driver
trials (woods3–woods8 under `build/pc/segroute51/`) try opposite-side and
hatch-side rings, firing on the actual target pointer, and an earlier
approach during the drive. The boss's minimum observed life remains1536;
the bomb-carrying carrier's maximum observed f332 remains0 and scene0x604
stays clear. One trial dies and returns to the title. These are private
failed input searches, not additional release routes or emulator comparisons.
The first two drivers mistakenly used the jev lock bit as their firing
gate and never fired; later trials use the actual target at0x80097D08.

The exact missing transition is unchanged from P22: while carrier f328 has
8 and still has bomb bit0x20, its hit word f33C must carry a class bit in
0x38000000 and enough low-24-bit damage to reach its row threshold30
(or class0x20000000). `func_8010490C` then selects delivery handler1;
`func_80104740` sets the boss's f0F bit4 only while the bomb is carried.
`func_8010DAA8` / `func_8010C0A0` consume the delivery for255 life damage.
Seven deliveries are needed from1536. No first delivery was earned here.

In trial6 the actual carrier target 0x8009F108 is observed at10140–10160
and10540–10556, at XZ distances521 and371 respectively. That is too close
for the 0x1C0 pitch clamp to give a straight ground shot a clear approach
to the carrier's sphere at about y-779; no successful homing path is
demonstrated. A clear hatch-side firing stance reached before the short
carry window remains the routing gap. This is not a proof that such a
stance is unreachable.

From the C, `st0a` `func_8010E254` death state3 sets0x604 once the global
busy mask permits it. Controller `func_80114268` then observes0x604,
starts fade0xE, waits0x2E counts and sets0x10 after its busy words clear.
The existing disclosed `card-woods-boss-604` forge remains registered;
this task has no input-earned replacement for it. No game C or PC runtime
fix is claimed.
