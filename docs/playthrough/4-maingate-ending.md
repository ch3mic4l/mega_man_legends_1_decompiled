# Playthrough notes: Chapters 8-11: the city, the Main Gate, the sub-cities and the ending

Part of the route notes split out of `docs/pc-playthrough.md` (milestone table, problems list, how to
reproduce, story order) on 2026-11-13. Sections keep their original order and text.

### Main Gate, stage 26 / chapter 8, and the ending, stage 30 / chapter 11 (m7-segroute4-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate.press` (11 presses) | Fresh save, stage 26 (st1a), entry/area 2, chapter 8, `(0,-1,-3072,0)` | Pass 9560, stage 26 / area 15, `(0,-1,0)`, yaw 2048, HP 80; the arena boss's life bar (10240) is up | Same card and presses: `cross-check: SAME to pass 9560` (711 state lines, `rand_calls` included) | P-S4.1, P-S4.3 |
| `config/pc_play_seg_maingate_fight.press` (101 presses) | The same card; the first 11 presses are the segment above | Pass 10100, stage 26 / area 15, `(-1192,-1,-273)`, HP -48, main state 9 (the death, from pass 10036); boss life 10096 | Same card and presses: `cross-check: SAME to pass 10100` (801 state lines, the hits and the death included) | P-S4.1, P-S4.2 |
| `config/pc_play_seg_maingate_ending.press` (6 presses) | Fresh save, stage 30 (st1e), entry/area 0, chapter 11, the origin `(0,-1,0,0)` | Pass 24300, stage 1 (the title), window 0x14 | Same card and presses: `cross-check: SAME to pass 24300` (3,167 state lines) | P-S4.1 (the way here) |

**The Main Gate.** Area 2's controller (st1a `MainGate_step_area_02_intro`) starts its scene descriptor only while flag `57` is clear, which
a fresh card gives; its scene object (st1a `func_80127AE4`) then waits for an event bit (the word `D_800C1C84[0]`, mask 0x20).
The route strafes to x 479, backs up the ramp to the wall at `(479,-193,-817)` and presses CIRCLE there (without the CIRCLE
nothing starts, by pass 9000); the scene walks the player to z 783, sets `57`, and the controller starts scene `44`, which
runs through areas 14 (pass 6554), 10 (7694) and 13 (7844) to the arena, area 15 (8594). No input is needed after pass 5544.
At about pass 9500 the boss's HUD life bar shows 10240 (C40 kind `13`). This is A7's live scene path (`docs/pc-ahead.md`
on lane3), now as a replayable press file.

**The fight.** `doorroute.Walker`'s KITE leg (run away on a circle when nearer than 1200, lock on and fire when farther),
live from pass 9500 on the same card, takes 144 of the boss's 10240 (to 10096) while the boss takes the player's 80 in three
hits: 32 at pass 9704, 0 at 9908, -48 at 10010; main state 9 (the death) from 10036. With no input after the segment above
the boss hits for 64 at 9590 and the player is at -96 by 9776. A forged New Game card has New Game's buster and life; the
fight is not won (P-S4.1). Area 15's controller (st1a `func_80100CD4`) waits for flag `58`, which the boss's own code sets at
the end of its death sequence (st1a `foe_combat.c`, actor f04 0x3F), then starts scene `45`; flag `6C` then leads to scene
`46`. None of that is reached.

**The ending.** A chapter-11 card at st1e (`D_8010440C[11]`) plays with no input after Continue: st1e's areas 3, 1 (5366),
2 (6968), 1, 5 (8438) and 3, with the staff credits on screen at pass 12000; stage 21 (st15, an epilogue scene) at 19034;
the title (stage 1) at 24128. This shows the ending runs on PC to the title; it does not establish the route to it.

| Problem | Size | Evidence and next work |
| --- | --- | --- |
| P-S4.1 — the Main Gate boss can't be won with a forged card's New Game equipment | Won on the forged loadout: phase 1 (m7-segroute6-r1), phase 2 (m7-segroute7-r1, P-S6.1) | **m7-segroute6-r1:** the saved equipment fields are named from the code (`docs/pc-ahead.md`, "Equipment fields"), `story_card.py --equipment maingate` forges a late-game loadout, and `config/pc_play_seg_maingate_win.press` wins the arena boss's first phase from it (below). The loadout is forged: a live route's equipment at the Main Gate is still unproved. Before: 144 of 10240 against the player's 80 in about 500 passes. A live route arrives with the buster parts, life and armour the game hands out on the way; `story_card.py` can't forge those (its `--player-byte` selectors are unnamed on purpose, `pc-ahead.md`). Next: name the saved equipment fields (`Save_image_build`'s Player_work copies, the item and equipment flags 0x500..0x57F of `func_8001DA8C`), add an evidenced equipment recipe to `story_card.py`, then a fight leg that wins, and on to flags `58`/`6C` and scenes `45`/`46`. No PC difference is involved (both backends play the segment and the lost fight alike, state line for line). |
| P-S4.2 — a death in a `jev_play` PC run never reaches GAME OVER | Fixed by m7-gotitle1 (on master, `4182e4c5c`) | `jev_pcrun.program_args` passes neither `--no-audio` nor `--audio-wav`, so the PC run has no sound sink and stays in main state 9 after a death (P2's "neither flag" case): the fight file's replay is still at state 9 at pass 11000 on PC, while `game_run.py ... -- --no-audio` with the same presses reaches state 9 step 6 at 10400 and leaves area 15 at 11432. Redux, with the same card and presses to pass 11000, clears the player record at 10496 (`replay --compare` against the `jev_play` PC log: `DIFFERENT, first at pass 10496`, 86 of 951 lines). A PC run of the same presses with `--no-audio` and `--jev-log` matches Redux's log at all 951 state lines (stage, window, position, yaw, HP, game mode, mode, message, stun, `rand_calls`). Fix: pass `--no-audio` in headless `jev_pcrun` runs (when no WAV is asked), and check that the existing same-backend replays still match. A harness gap, not a game difference. |
| P-S4.3 — the Main Gate's front half and its key doors are not routed | Part of A7's key task (M) | The segment starts in area 2 from a forged card. The real way there passes the doors with flags 0x8001..0x8003 (area 0 to 5, area 3 to 1, area 1 to 2; lock slots 1-3, set up from the chapter and story flags at entry), which the three sub-gates' keys open; key acquisition is unproved (A7). Next: after the keys, a route from area 0 (the entry from Kattelox, st09) through those doors to area 2. m7-segroute9-r1: an area-0 survey card (chapter 10, no keys) walks from st09's door to a shut object at z 4303 in the south passage (not a door-list entry; CIRCLE shows a message); flags 0x7E1..0x7E3 are clear and st1a writes none ("On to the ending, and the front half begun", below). m7-segroute12-r1: the shut object is a shutter (st1a kind 0x36, sub 4; spawn entry +0x3C of area 0) that opens when scene flag 0x56 is set or when area 0's kind-0x19 sequence (`MainGate_step_south_terminal`, started by a type-0x53 map trigger) ends; that sequence needs flag 0x56 after message 1, which no code sets with a constant; that message 1's text sets it is a hypothesis, the writer and its condition are open. 0x7E1..0x7E3 play no part. Next: the 0x53 trigger's tile, then a live walk ("P-S12 low-RAM class sweep, and the front half's shutter", below). m7-segroute14-r1: the 0x53 trigger is a terminal at the far south of area 0, behind the shutter; message 1 is its menu, and its 2nd choice plus the question's 1st choice run a text command that sets flag 0x56 (a live run does it, then walks through the open shutter). The south half is reached first from st12's door 1 (area 9, then 8, 7, 6, 5 and area 5's door 0, 0x8001), which the lock flags (clear) let through: `config/pc_play_seg_maingate_front.press`. From st09's door with 0x56 the route reaches area 3 (`..._front2.press`); area 3 to area 2 is not walked (the player dies in area 3). ("Main Gate, the front half by inputs", below.) m7-segroute15-r1: area 3 to the arena join walked by inputs from a card forged with full life and the three key flags 0x537..0x539 (`..._front3.press`, Redux checked): area 3's two kind-0x43 turrets were the death (beam bursts kill them), area 1's key shutters open with the keys' text questions (flags 0x5A..0x5C), then its scene, guard and door 0x8002, area 2's doors and flyers, the intro to area 15. Still open: how the keys are won (A7; st1d's `func_80112D3C` counts them and raises the pending chapter to 10), and one route with no forged step. ("Main Gate, area 3 to the arena join", below.) m7-segroute18-r1: the keys are won by inputs, one chest in each of st1d's key rooms 3..5 (flags 0x537..0x539), on a chain of live states from `_front2`'s end, and the third raises the pending chapter 9 to 10 live; the streets before the key rooms, the city walks and the return to the Main Gate are still forged positions ("Main Gate underground, the three keys and chapter 10 live", below). m7-segroute20-r1: chapter 8's start to the terminal by inputs in one file (`config/pc_play_seg_ch8_terminal.press`): the city to st04, st05, st19, st12 and area 9, then segroute14's route, 0x56 live, pending chapter 9; one forged card at chapter 8's start point (with the maingate loadout, which the Main Gate part needs as walked). The streets: what opens them is stated (both pools empty), not walked ("Chapter 8, the city to the Main Gate terminal by inputs", below). m7-segroute22-r1: sub-city 1's street: its four 0x57 records killed by inputs with the special weapon (`config/pc_play_seg_subcity_street1.press`, aimed TRIANGLE held); its three roof records 0x0E (and their 0x02 parts) are not hit from the ground, so its pool never empties and the key-room door stays shut; streets 1 and 2 not tried. The special weapon is the deciding item there; what earns it in the real game is not traced ("Sub-city 1's street", below). m7-segroute25-r1: the roof records take damage from any attack word with bit 0x08000000 (the buster's and the beam's both carry it), so reaching them is geometry: a hit sphere 69 above the roof, and the aim pitch of the R2 aim state (manual by the d-pad, or pulled to a lock target); one roof record (A, (2560, 2560)) leaves the pool under a held R2+TRIANGLE from (-275, 2550), the other two were not hit; no street cleared, no route file ("Sub-city 1's roof records", below). m7-segroute28-r1: sub-city 1's street cleared by inputs: all three roofs and their parts down, the key-room door open (0x66) and area 3 reached (`config/pc_play_seg_subcity_roofs1.press`); streets 2 and 3 not tried ("Sub-city 1's roofs cleared", below). m7-segroute32-r1: street 2 cleared by inputs, area 4 (key room 2) reached (`config/pc_play_seg_subcity_street2.press`); chained cards for streets 2 and 3 in the release check; street 3 open: its train and cars take no damage from what was tried ("Sub-city 1's street 2, and street 3 tried", below). m7-segroute35-r1: street 3's armour is the game's (Redux has the same armour bytes and no damage from the same card and presses). The rear car opens when the train stops, and the train stops only while fewer than 7 records of kinds 0x37 and 0x03 are alive. The buster damages the open rear car from about 730 behind it. Street 3 is not cleared ("Street 3: the armour is the game's, and what opens it", below). m7-segroute37-r1: street 3 cleared by inputs (`config/pc_play_seg_subcity_street3.press`, release entry `seg_street3`): the rear car, the front car and the train killed with the buster in their open windows, then the last small records, so both pools empty and flags 0x68/0x618 set at pass 10830; the east door and key room 3 are not walked ("Street 3 cleared by inputs", below). m7-segroute38-r1: the east door (opened by the empty pools, CIRCLE at its inner pair), key room 3, and the three keys in one chain (key rooms 1 and 2's chests before the street cards' saves): 0x2B and the pending chapter 9 -> 10 live, then out by street 3's north door to stage 8 area 0 (release entries `seg_key3room`, `seg_street3_out`; "Key room 3, the three keys live, and out to stage 8", below). m7-segroute41-r1: chapter 10's 10 -> 11 needs the Main Gate win (st1a `MainGate_finish_finale_scene`; the table in "Chapter 10 -> 11", below); from stage 8 by inputs through Downtown into the ruins (st09 areas 2, 0 and 1, `config/pc_play_seg_stage8_ruins.press`); st09 area 1's door 5 to the Main Gate is not reached. m7-segroute43-r1: door 5 is the Main Gate's way out (a corridor reached only from stage 26); stage 8 by inputs into the Main Gate by st12's door 1, areas 9 to 3 (area 3's turrets by the beam, no life lost), area 1's key shutters, to area 2 (`config/pc_play_seg_stage8_maingate.press`, release entry `seg_stage8_maingate`). The arena is not reached: the chain has 17 life at area 2, and the known win spends 88 in phase 1 ("Into the Main Gate by inputs", below). m7-segroute45: with two Life Gauges (max 128) and the Energy Canteen from st04's Junk Shop the chain reaches the arena and wins its first phase live, back to area 15 at HP 0 (`config/pc_play_seg_stage8_arena.press`, release entry `seg_stage8_arena`); the second phase's first hit then kills, so it still needs life left after phase 1 ("Life before the arena", below). m7-segroute47: area 2 by `_front3`'s presses (6 passes later) brings 56 to the arena, the canteen makes 96, both phases won live, chapter 11 (stage 27), Roll, the ending and the title by inputs in one file (`config/pc_play_seg_stage8_ending.press`, release entry `seg_stage8_ending`); the forged `_to_ending` and `_ending` entries are retired ("The arena's two phases won live", below). m7-segroute49-r1: from the terminal by inputs through the Main Gate's door 2, st09 area 3 (chapter 9 current) and st19's door 3 to area 1, whose chapter-9 handler sets 0x34 (scene 0x41), back to area 0 (`config/pc_play_seg_ch9_uptown.press`, release entry `seg_ch9_uptown`); sub-city 1's gate (in front of st19 door 6) opens with flag 0x52, which area 0's fight sets (a record of life 8128), and the chain arrives with 27 life and dies there ("Chapter 9 from the terminal", below). m7-segroute50-r1: the fight won by inputs with no life lost (the beam pitched up), 0x52 live, scene 0x42 skipped by START to st19 area 3 (`config/pc_play_seg_ch9_uptown_win.press`, release entry `seg_ch9_uptown_win`); then by inputs through st12, the Main Gate (its wall turrets' lines dodged), its door 2, st09 area 3 and st19's door 6 to sub-city 1's street at HP 7 (`config/pc_play_seg_ch9_subcity1.press`, release entry `seg_ch9_subcity1`); no card there yet, so `seg_street1_card` stays forged ("St19's fight won by inputs", below). |
| P-S4.4 — `config/pc_play_seg_maingate_front3.press` splits from Redux at pass 21441 | Open (m7-segroute15-r1; re-checked m7-segroute18-r1: still DIFFERENT, now first at 21444) | The same card and presses are the same on both sides to pass 21440; at 21441 the PC's game holds press 2227's LEFT (held 0x0090) and Redux's does not yet (0x0010), although both deliver the press at the top of 21440 (`since=755`); `rand_calls` stays equal. The press lands a pass early on the PC, most likely the pass-phase class of m7-inphase5/6, whose fix (`5785c71dd`) this tree does not have. Redux then ends in area 2, not at the join. Next: the re-record on the frozen tree and the same-card check again ("Main Gate, area 3 to the arena join", below). m7-segroute20-r1: the same class in `_ch8_terminal.press`, with `5785c71dd` on the tree: a press after a 6-pass gap moves the PC's player at pass 7987, Redux's at 7988 (first difference 8010); the cpu model is frozen, so it stays open ("Chapter 8, the city to the Main Gate terminal by inputs", below). m7-segroute35-r1: a possibly related case on street 3, where the presses go down on the same passes on both sides. The PC's buster hits on an 0x03 record land 2 passes before Redux's (first at 6264), and one lands that Redux never gets ("Street 3: the armour is the game's, and what opens it", below). m7-segroute37-r1: the street-3 route file splits at pass 6432 (yaw 1176 vs 1208, after two `R1,4` turn presses at 6420 and 6426); Redux then dies ("Street 3 cleared by inputs", below; dumps `build/pc/segroute37/rx2/` Redux, `pc2/` PC). m7-segroute38-r1: the same splits from the new street cards (6-pass samples from 4900): roofs1 at 5620, street 2 at 5434, street 3 at 6424 (yaw 1136 vs 1128), each before the new key-room legs (dumps `build/pc/segroute38/rx1..3/`, `pk1..3/`; "Key room 3, the three keys live", below). |

Regenerate the inputs locally (each `--save-card` name must be unused). Both backends play the **same** card; no card or RAM
data is tracked. The recipes were repeated under second names with the same SHA-256: Main Gate
`968e9d58687fd2f0a16e3d58823d13da4e0a629559d89fb5da207177f8308169`, ending
`dc6351a3ac12ca08603ebfe566846abeafd32bd7e5f5e41e723b3c1545f92344`.

```sh
S=build/pc/segroute4; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg4-maingate-base.mcd --save-stage 26 --save-entry 2 --save-pos=0,-1,-3072,0 \
    --timeout 120 --log $S/gen.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg4-maingate-base.mcd $S/maingate.mcd --chapter 8
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg4-ending-base.mcd --save-stage 30 --save-entry 0 --save-pos=0,-1,0,0 \
    --timeout 120 --log $S/gen-ending.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg4-ending-base.mcd $S/ending.mcd --chapter 11
# each segment: NAME CARD END = maingate maingate 9560, maingate_fight maingate 10100, maingate_ending ending 24300
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend pc --card1 $S/$CARD.mcd \
    --cd-timing cpu --end-pass $END --from-pass 5300 --step 6 --out $S/cfg-$NAME
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend redux --card1 $S/$CARD.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-$NAME/probe.log --out $S/rx-$NAME --timeout 3000
```

The fight's presses come from a scratch driver (about 25 lines, not committed) that runs `doorroute.Walker` with the route
`[{"x":0,"z":0,"r":100000,"act":"KITE","near":1200,"turn":700,"n":2500}]` through `jev_pcrun.run_pc("live", ..., foe=True,
card1=CARD)` from pass 9500 after the segment's presses; the script was cut at the death. `--card1` in `jev_play.py` is lane3's
m7-segroute2 change (`314552c38`), cherry-picked. Ignored evidence is under `build/pc/segroute4/`: `cfg-*/`, `seg*-rx/`, `fight11k-*` (P-S4.2), `k1/`
(the live fight, with the boss's life on every state line), `pc2/` (no input after the segment), `k1-noaudio.log`, and the
ending's pictures `e*.png`.

### Main Gate, the arena-15 boss won from a forged loadout (m7-segroute6-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_win.press` (154 presses) | The Main Gate card above, forged again with `story_card.py --equipment maingate`; the first 11 presses are `pc_play_seg_maingate.press`'s | Pass 12560, stage 26 / area 15, HP 8, main state 3: the boss's first phase won (its life 0 at pass 10352), the scene after it (areas 2, 11, 2, 11) and back in the arena at 12536 | Same card and presses: `cross-check: SAME to pass 12560` (1,211 state lines) | P-S4.3, P-S6.1 |
| `config/pc_play_seg_maingate_phase2.press` (227 presses; a reproducer) | The same card; the first 154 presses are the file above | Before m7-segroute7, PC was killed by SIGSEGV at pass 12962-12968 (P-S6.2). Now PC and Redux: HP -16 at 13038, main state 9 at 13068 | Against PC with the P-S6.2 fix (109c39516): `cross-check: SAME to pass 13400` (1,351 state lines) | P-S6.1 and P-S6.2, both fixed |
| `config/pc_play_seg_maingate_phase2_win.press` (232 presses; m7-segroute7-r1) | The same card; the first 227 presses are the file above | Pass 22000, stage 27 (st1b) / area 1, main state 3, a black screen (the probe's `mode` reads 13: `D_800B5320`, Player_work +0x170, the armed special weapon's slot, shl_0d's beam, not a player mode): the boss's second phase won (its life 0 at pass 13004), flag `6C` (13082) and scene `46` (13083), the scenes through areas 13, 12, 15, 13, 12, 14, 15, 16, 2, 16, 2, and stage 27 at 21696, with no input after pass 12998 | Same card and presses: `cross-check: SAME to pass 22000` (2,784 state lines), and with no input `SAME to pass 24000` (1,834); Redux's picture at 21900 is black too | P-S7.1 |

**The loadout.** `docs/pc-ahead.md`, "Equipment fields", names the saved equipment from the code, and its recipe
`--equipment maingate` sets buster parts 0x502/0x505/0x514 in three slots (attack level 7: 90 a shot), the life item (96),
the damage cut 3 (the boss's 48-point hit becomes 12) and the special weapon of slot 13 (shl_0d's beam, 128 a hit at
level 3, energy 0x7FFF) armed. It is forged: nothing shows a live route arrives with it.

**Phase 1.** The buster alone loses: 90 a shot took the boss from 10240 to 9250 before the player's 96 ran out (pass about
10460). TRIANGLE fires the special weapon; held, the beam hits several times a pass while it points at the boss, but
`doorroute`'s KITE leg cannot aim it: R2 never locks on to this boss (`lock=0` throughout) and the HUD row's point
(`--jev-foe` `fx`/`fz`) stays still for long stretches, so turning towards it (KITE `aim`, L1/R1 turn in place by 40 a
press) misses. What wins is R2 + L1 + TRIANGLE held from pass 9500: the player turns on the spot and the beam sweeps round
through the boss, 10240 to 0 by pass 10352 while the boss takes the player from 96 to 8. A scene follows (flag `58` and scene `45` by the
code above; the flag was not read here): areas 2 (pass 11048), 11, 2, 11 and back to area 15 at 12536, where the boss's second phase starts with a life of 16384.

**Phase 2.** Standing still is fatal: one attack takes the player to exactly 0 from both 8 and 48 (after the Energy Canteen,
below) about 70 passes in; HP 0 is not yet a death, the next hit is. KITE with `near` 1200 and TRIANGLE held when far keeps the
player clear much longer: the boss's life is 4224 at pass 12968 with the player at HP 0, still in main state 3; then PC crashes
(P-S6.2). With the crash fixed (m7-segroute7) PC and Redux both play these presses to the same death (HP -16 at 13038); the
win is below ("Phase 2 won").


**The Energy Canteen** (not in the recipe). Shop item 0x24 (`Moji_cmd_BD_apply_shop_price`) sets the canteen count and its capacity
(Game_work +0x7C/+0x7D, saved at image +0x200/+0x201) to 3 and flag 0x524; a scratch card with that loaded 3/3, and the
START screen's Special Items, first entry, refilled 48 in the fight (`Start_choice_refill_life`: 16 a unit). It does not help against
phase 2's attack, so the recipe leaves it out.

**Phase 2 won, and on to stage 27 (m7-segroute7-r1).** With P-S6.2 fixed PC plays on past pass 12962, and the same KITE leg
(`near` 1200, `turn` 700, TRIANGLE held when far), run live again from pass 12968, takes the boss's life from 4224 to 1920 (12986),
384 (12998) and 0 (13004); the player stays at HP 0 throughout. With no input after pass 12998 (gdb on the replay, breakpoints on
`func_8001DA8C` and `Scene_start_transition`): flag `6C` at pass 13082 and scene `46` at 13083 (st1a `func_80100CD4`, case 2), then scenes
through areas 13, 12 and 15 (control at 14306; Kattelox at 14000, Data at 17000 on the dumped frames), 13, 12, 14, 15, 16, 2, 16
and 2, and stage 27 (st1b) area 1 at pass 21696 (main state 1, 2, then 3 at 21834). There the screen stays black (the probe's
`mode`, `D_800B5320` = Player_work `f170`, the armed special weapon slot 13, is not a player mode) to pass 40000 at least: no scene starts (no `Scene_start_transition` call), no CD request after 21826 (P-S7.1).
Area 15 has no doors (st1a's door table `D_8012E4CC`, areas 12-16 empty): the way out is the scenes. The player still has
HP 0 in stage 27; setting it to 80 with gdb at pass 21000 changes nothing there.

| Problem | Size | Evidence and next work |
| --- | --- | --- |
| P-S6.1 — the boss's second phase is not won | Fixed (m7-segroute7-r1) | The KITE leg of the phase-2 file, continued live from pass 12968 once P-S6.2 was fixed, takes the boss from 4224 to 0 by pass 13004 with the player still at HP 0 (`config/pc_play_seg_maingate_phase2_win.press`, below). The win is on the forged loadout (P-S4.1's caveat stands). Flag `6C` and scene `46` follow with no input, then the scenes to stage 27 (P-S7.1). |
| P-S6.2 — PC crash in st1a `func_8012A118` (`src/ovl/st1a/effects.c:1338`) | Fixed (m7-segroute7-r1) | `u32 t` made `t * 16 + fx->f0D * 4` unsigned; with `f0D` = -128 (gdb: f03 3, so 48 - 512) the index 0xFFFFFE30 wrapped on the PS1 to 464 bytes before `D_80138E10` and read 4 GB past it on the 64-bit PC. Fix: `(s32)t * 16 + fx->f0D * 4` (PS1 MATCH, `make check` byte-identical; the overlay's data lives in `ps1ram`, so the PC now reads the same bytes). `config/pc_play_seg_maingate_phase2.press` plays to pass 13400 on PC and Redux: `cross-check: SAME to pass 13400` (1,351 state lines). The class is swept below ("P-S6.2 class sweep"): four more sites fixed, `tools/pc/signidx.py` reports the rest in `make pc-check`. |
| P-S7.1 — stage 27 (st1b) stops on a black screen after the Main Gate | Explained, and routed on (m7-segroute9-r1) | The forged card's chapter. The win's `MainGate_finish_finale_scene` raises the pending chapter by one (`Game_advance_pending_chapter`), so the chapter-8 card arrives in chapter 9, whose area-1 controller (`St1b_spawn_list_set_FF_D174_1`) only spawns its 8 records and never fades the screen in; chapter 10's (`St1b_spawn_list_set_FF_D198_1`) only spawns too. Chapter 11's (`Flutter_step_area_1_story`) starts scene `48`, and st1b's next scene (to stage 30) and st1e's ending are chapter 11's, so the win wants pending chapter 10. A chapter-10 card then hit a PC crash (SIGSEGV in `func_80101724`, scene `48`'s first step: actor slot 5, `f38`, is 0, the PS1 writes low RAM; fixed with `PS1_P_LOW`, MATCH). From there `config/pc_play_seg_maingate_to_ending.press` plays to the title (below, "On to the ending"). Where a live run gets chapter 10 is not traced (st1a's `MainGate_step_area_00_raise_pending_chapter` raises chapter 8 once flag `56` is set; one more step is needed). m7-segroute15-r1: the step is st1d's `func_80112D3C`, which raises the pending chapter 9 to 10 when all three key flags 0x537..0x539 are set ("Main Gate, area 3 to the arena join", below); not yet met live (the keys, A7). m7-segroute18-r1: met live: the three keys by inputs raise 9 to 10, and `_to_ending` from that state's Main Gate card reaches the title (only the return point to the Main Gate is forged; "Main Gate underground, the three keys and chapter 10 live", below). |
| P-S9.1 — stage 27's first walk press: PC and Redux differ by about 20 units | S (open; a PC difference, harmless to the route) | `config/pc_play_seg_maingate_to_ending.press` on the same card: SAME to pass 25980 (scene `48` included), then from 26010 (the walker's first press, UP+RIGHT at 26000) PC's x / z run about 20 units ahead of Redux's (-3508 vs -3528, 185 vs 153) until stage 30 at 27120; both talk to slot 0 at the same passes and reach stage 30 at 27120 and the title at 46290. Next: a gdb / Redux probe of the player's speed on the passes 26000-26010 (the first move after the scene's hand-over of control). |

Regenerate the card (the Main Gate card of the recipe above first), then replay. The forged card's SHA-256 is
`4b531bfb56a86b08225802567fbf1bdbb58ca9d4c872593e94be1b432cdef095`; it is never tracked.

```sh
S=build/pc/segroute6; mkdir -p $S
.venv/bin/python tools/pc/story_card.py build/pc/segroute4/maingate.mcd $S/maingate-eq.mcd --equipment maingate
# NAME END = maingate_win 12560, maingate_phase2 13400, maingate_phase2_win 22000
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend pc --card1 $S/maingate-eq.mcd \
    --cd-timing cpu --end-pass $END --from-pass 5300 --step 6 --out $S/cfg-$NAME
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend redux --card1 $S/maingate-eq.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-$NAME/probe.log --out $S/rx-$NAME --timeout 3000
```

Both files' presses after the first 11 come from scratch live drivers (not committed) through `jev_pcrun.run_pc("live", ...,
foe=True, card1=CARD)`: one sending R2 + L1 + TRIANGLE every 6 passes (phase 1), one running `doorroute.Walker` with the route
in the phase-2 file's header. Ignored evidence is under `build/pc/segroute6/`: `f1/`..`f3/` (the lost buster and aimed-beam
fights), `btn-*/` (one button each), `sweep1/` (the win), `ph2/`, `can*/`, `pic-*/` (the START screen), `p2-1200/`, `rep-p2fix/`
(the local fix), `rx-*/`.

The phase-2 win file's presses after the first 227 come from the same scratch driver (the KITE route above, live from pass 12968;
the walker re-pressed 12968, kept once). m7-segroute7's ignored evidence is under `build/pc/segroute7/`: `k2a/` (the live leg),
`w2a/` (a walker WAIT leg after it), `cfg-*/`, `final-*/` (the three files on the final tree), `rx-*/` (`rx-s27shot/`
holds Redux's black display area), `s27/` (the stage-27 button sweep), `gdb/`, `st1a-doors.json`, `st1b-doors*.json`, `p*.png` (dumped
frames).

#### P-S6.2 class sweep (m7-segroute7-r1)

The class: an unsigned (u32) index or offset term combined with a signed narrow value, so that a negative result wraps on 32 bits
(harmless on the PS1: it lands just before the table) and lands 4 GB away on the PC. A `u16` term is not in it (it promotes to
`int`). Found with host gcc `-Wsign-conversion` over every PC-built file (now `tools/pc/signidx.py`, printed by `make pc-check`),
a scan for `u32` locals assigned a signed value and then used as an index, and a grep for explicit `(u32)` casts inside `[]`
(gcc does not warn about a cast; `grep -rn --include=*.c '\[[^]]*(u32)' src`, `src/pc/` left out: 15 sites, each in its own row
below since the segroute7 review, 10 after its fixes).

| Site | Negative in play? | Verdict | Evidence |
| --- | --- | --- | --- |
| st1a `func_8012A118` (`t * 16 + f0D * 4`, `u32 t`) | Yes: f0D -128 at pass 12962 | Fixed: `(s32)t` | P-S6.2 above |
| st11 `func_80107364`, st0c `func_80108EA0` (`(u32)idx << 1`, idx = (0xF0 - (count & 0xFF)) % 6) | Can't be ruled out: a count byte above 0xF0 (a spawner's seed, or 0 stepped once more) makes idx -1..-5 | Fixed: `idx * 2` (the form of the 7 other copies; MATCH) | the copies st05/st0a/st0b/st10/st17/st1a/st1d use `s32 idx` and `idx * 2` |
| st19 `func_80109D78` (`u32 idx = (0xF0 - count) % 6`, then `idx * 2`) | Same as above (computed in `int`, held in a `u32`) | Fixed: `s32 idx` (MATCH) | as above |
| st08 `func_801018CC` (`(u32)D_800C1C30 * 8`) | Unknown: Game_work +0x120 has no named C writer | Fixed: `D_800C1C30 * 8` (MATCH) | its other uses are `== 3`, `+ 9`, `+ 0x2D` |
| st1a `func_8012A374` (`u32 t`, kept for matching) | t is never an index: `t = state += step; if (t <= 0x80) a = 0x80 - t;` | Safe | the same arithmetic on both machines |
| main `camera.c:1155` (`(D_80097D6C + n) & 7`) | Masked to 0..7 | Safe | |
| st19 `near_actors_and_gun_foes.c:3037` (`work->direction * 4 + 2 + ...`) | `direction` is a `u8` | Safe | |
| main `shadow.c:55/92/129`, `nearobj_table.c:14/61` (`u32 n` = a count) | Counts set to 0 and increased; the three `shadow.c` functions test the count `< 0x40` unsigned before the index | Safe | `Shadow_queue_count`, `Nearobj_count` writers |
| main `Map_cell_tile`, `Map_tile_in_stage_rect` (`u32 cell_z`, `dz` from a signed difference) | Yes, but an unsigned bounds test (`< width/height`) rejects it before the index | Safe | `collide_moji_hud.c:308`, `:337` |
| main `collide_moji_hud.c:9781/9782` | The index is `(s32)(w * y + x) >> 3` | Safe | |
| sup `text.c:745` (`D_801DC268 += ...`) | Wrapped to 0..12 by two `(s32)` tests before the index | Safe | |
| main `Weapon_get_slot_hit_value`/`Weapon_get_slot_max_charge`/`func_80037634`/`func_80037664` (`(u32)slot_no << 3`, pointer arithmetic inside the outer `[]`) | Not proven: an asm scan of every `jal` finds a constant 1..0xD at all other call sites, but `Weapon_charge_selected_special` and `Start_choice_list_step` pass the signed byte `D_800B5322`/`f172`, `Start_weapon_charge_draw` its caller's byte, and `func_80042770`/`func_80042F78` a loop row | Fixed (segroute7 review): `(s32)((u32)slot_no << 3)`, a defined shift that stays a signed offset (4 MATCH) | the same bytes as the PS1 for any slot |
| main `Stage_node_pair_read` (`[(u32)pair * 2 + 1]`) | Not traced: constants 2..6 at most C callers, a table byte in st1b, asm callers not scanned | Fixed (segroute7 review): `[pair * 2 + 1]` (MATCH) | as above |
| st05 `title_intro_raid_scenes.c:249/250` (`(u32)(f10 - 1) << 1`) | No: inside `if ((u32)(ctl->f10 - 3) < 3)`, so f10 - 1 is 2..4 | Safe | the guard at `title_intro_raid_scenes.c:245` |
| st19 `near_actors_and_gun_foes.c:3037` (`((u32)hit & 0x10) >> 4`) | No: 0..1 | Safe | mask |
| st05 `leashed_route_actors.c:1474` (`(u32)(... & 0xFFF) >> 0xA`) | No: 0..3 | Safe | mask |
| main `world_draw.c:695` (`(((u32)tile << 1) & 0xF8) >> 2`) | No: 0..62 | Safe | mask |
| st17 `point_actors_shots.c:3977`, st0a `woods_boss.c:606/630`, st0b `effects_and_shots.c:638/663` (`(s32)((u32)x << K) >> S`) | The index itself is `s32` (the cast is only the sign-extension idiom) | Safe: a signed index reads the same bytes on both | not the class |

`tools/pc/signidx.py` prints 12 sites today, all in the safe rows above. Not seen by it (size M, about 300-400 lines: a type pass
over the preprocessed unit with m2c's pycparser, as `pc_check.py`'s extern-ptr rule does, to find a real pointer plus a `u32`
operand that holds a converted signed value): pointer arithmetic outside `[]` and explicit `(u32)` casts. The gcc tree dump
(`-fdump-tree-original`) does not tell a zero-extended `u32` from a sign-extended `int` (`(long unsigned int) i` for both).

### Main Gate, on to the ending, and the front half begun (m7-segroute9-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_to_ending.press` (250 presses) | The Main Gate card forged with `--chapter 10 --equipment maingate` (recipe below); the first 232 presses are `pc_play_seg_maingate_phase2_win.press`'s | Pass 46500, stage 1 (the title), window 0x14: stage 27 (st1b) area 1 at 21696 (chapter 11), scene `48`, the player free at (-3648, -135) by 26000; slot 0's (Roll's) question, first choice (flag `4E`), scene `49`; stage 30 (st1e) at 27120, areas 3, 1, 2, 1, 5, 3; stage 21 (the epilogue) at 41190; the title at 46290 | Same card and presses, end pass 46500: the same end (stage 1, window 0x14), stage 30 at 27120 and the title at 46290 on both; `cross-check: DIFFERENT, first at pass 26010 (same to pass 25980): x PC -3508 vs Redux -3528, z PC 185 vs Redux 153`, 37 of 831 state lines, all of them x / z in stage 27 between passes 26010 and 27090 (the walk's first press moves the player about 20 units farther on PC, P-S9.1; not traced). Every other field agrees | P-S4.3 (the front half), and the forged chapter and loadout |

**Stage 27 in chapter 11.** The win's `MainGate_finish_finale_scene` sends the player to stage 27, area 1, at (0, 0, 0) and raises the pending
chapter (`Game_advance_pending_chapter`). Chapter 11's area-1 controller (`Flutter_step_area_1_story`) starts scene `48` while flag `4D` is clear; its script
(`func_80101CB0`, the handlers at `Flutter_post_maingate_script`) puts the player at (-3648, -1, -135). The script's first step
(`func_80101724`, `f10` 0) clears bit 1 of the byte at actor slot 5 (`Scene_slot_actors[5]`, the Scene_work word `f38`), which no actor
of the scene fills (the seven spawn records of `Flutter_post_maingate_spawn_records` take slots 0-4 and 6): the PS1 writes low RAM, and the PC, which
followed NULL, crashed at pass 21889 until the `PS1_P_LOW` fix. After the scene the controller spawns `Flutter_story_area_1_spawns` (9 records: slot 0,
kind 6, at (-3339, 614), which by the pictures is Roll, three more people, and kinds 0x62, 0x4E and 0x0A) and waits for flag `4E` with bit 0x08000000 of `D_80098A58` clear (scene
`49`). Talking to slot 0 (CIRCLE, facing it about 160 units away) asks a question; its first choice gives `4E`, its second
leaves the game in stage 27 (the walker's default, sel 1, did; three other talks set nothing). Scene `49`'s script
(`near_actor_modes.c`) sends the player to stage 30, area 0, at the origin: the start the ending file's forged card uses. From
there the ending plays with no input, as `config/pc_play_seg_maingate_ending.press` showed, to the title.

**The front half (P-S4.3), begun.** A card forged at stage 26, area 0, at st09's door point (-5120, -1, 2304, 3072),
chapter 10 and `--equipment maingate` (no keys: what the keys are is not known, A7). Area 0's map (the tile table at scratchpad
0x48, 24 x 30 cells of 512 from cell (44, 51), dumped with gdb) has the entry room in rows 13-18 (z 0..3071), open to the south
only through columns 15-17 (x -2560..-1024); row 22 then runs west to door 0 (0x8001, (-3840, 4864)). The flags 0x7E1..0x7E3
are clear on this card, and st1a sets none of them (no `Scene_update_paired_slot_flags` / `Scene_apply_area_lock_rows` call in the overlay). In that south
passage something solid that is not a door-list entry stands at z 4303 across x -2015..-1057; CIRCLE facing it (pass 5558)
shows a message with no question, and it stays shut. Enemies there hit the player (80 to 44 by pass 6320). Next: identify the
object at (-1400, about 4350) in area 0's spawn list (`D_8012E0E0[0]`, `func_8002EA50`) and the flags its code tests: those are
most likely the keys.

The to-ending file's presses after the first 232 come from a scratch driver (not committed) that runs `doorroute.Walker` with
the route in the file's header through `jev_pcrun.run_pc("live", ..., foe=True, card1=CARD, cd_timing="cpu")` from pass 26000.

```sh
S=build/pc/segroute9; mkdir -p $S
.venv/bin/python tools/pc/story_card.py build/pc/segroute4/maingate.mcd $S/maingate-ch10.mcd --chapter 10 --equipment maingate
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_to_ending.press --backend pc \
    --card1 $S/maingate-ch10.mcd --cd-timing cpu --end-pass 46500 --from-pass 21600 --step 30 --out $S/cfg-to_ending
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_to_ending.press --backend redux \
    --card1 $S/maingate-ch10.mcd --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-to_ending/probe.log \
    --end-pass 46500 --from-pass 21600 --step 30 --out $S/rx-to_ending --timeout 3600
# the front-half survey card (P-S4.3)
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg9-front-base.mcd --save-stage 26 --save-entry 0 --save-pos=-5120,-1,2304,3072 \
    --timeout 120 --log $S/gen-front.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg9-front-base.mcd $S/front-ch10.mcd --chapter 10 --equipment maingate
```

Card SHA-256 (never tracked): `maingate-ch10.mcd` `a562bcdb1ccd5f628f2d034d5a6b50ef9bbaee432ae910659b0e23dcb5413165`,
`front-ch10.mcd` `1257a5992677b11653fa73a855496aea9ea786a8177a5234d472413813f603a4`. Ignored evidence under
`build/pc/segroute9/`: `g1/`..`g6/` and `g*.gdb.out` (gdb probes of stage 27), `ch10-a/` (the crash), `ch10-b/`, `live1/` (the
four talks, second choice), `live2/` (Roll, first choice), `end-a/`, `cfg-to_ending/`, `rx-to_ending/`, `rx-ch10/`, `final-*/`,
`map0/` (area 0's tile grid), `front1/`..`front4/` (the front-half walks and pictures).

### P-S12 low-RAM class sweep, and the front half's shutter (m7-segroute12-r1)

The class: an address read from game data (an actor slot of Scene_work `Scene_slot_actors[]`, a table word, a record's link
field) followed with `PS1_P` and no test for 0, where the PS1 code follows a 0 too. On the PS1, 0 is KUSEG low RAM (the
same physical RAM as 0x80000000), so the read or write lands at the bottom of RAM and play goes on; on the PC `PS1_P(T, 0)`
is NULL and the game stops (st1b `func_80101724`, actor slot 5, segroute9; main `Actor_anim_select`, lane3's segroute3).
The fix for a site that can be 0 in play is `PS1_P_LOW` (or `PS1_LOW_IF_NULL` on a pointer already converted): the PS1
bytes do not change (plain casts there). Found with `tools/pc/nullslot.py` (printed by `make pc-check`, report only): of
6,189 `PS1_P` follows with no test for 0 in their function, it lists the 165 whose source (a field keyed by its record type,
a named table or global) some other function does test for 0, the code's own sign that the slot can be empty. Scene slots
were checked by a scratch pass (not committed: it reads the split data) that pairs each overlay's scene scripts (8-byte
records: step, frames, handler) with the slots their starters and handlers spawn (0x14-byte spawn records, byte 0 = the
slot, through `func_8001EAE8` / `Scene_spawn_list` / `Scene_spawn_list_entry` / `Scene_alloc_actor_for_slot`).

| Site | 0 in play? | Verdict | Evidence |
| --- | --- | --- | --- |
| Scene slot follows (`<StgRec*>->f24..f60` in scene handlers: 41 of the 42 `f34` report sites, 985 slot follows in 46 scripts with `--all`) | Has a matching spawn: 927 follows whose slot the scene's own starter or handlers spawn; the other 58 (9 scripts: st06 `D_801238A4`/`D_801239C0`, st07 `D_80106CF4`, st0a `D_80115470`/`D_801158BC`, st0d `D_8010CEEC`, st17 `D_80121F08`/`D_80122628`) read slots an earlier phase of the same overlay spawns; no follow reads a slot its overlay never spawns. `func_8001EAE8` returns 0 when its pool is full and `Scene_slot_actors[a]` is written only after a successful allocation (`scene_script.c:433`, 497). m7-lowram2: on routes R1-R4 (below) no scene spawn's allocation fails: the only failed allocations of the pools `Scene_alloc_actor_for_slot` uses are st05 `St05_init_near_object_with_companion`'s companion (new row) and st09 `func_80117E6C`'s spawn list (new row), neither a scene spawn | **Safe (measured: R1-R4, st02-st06, st09, st0f, st07 in part; every allocation logged at its call, none from a scene spawn fails)**; the overlays the routes do not play stay open (sized below) | the scratch pass (it finds st1b `Flutter_post_maingate_script`'s slot 5, the stop fixed in segroute9, so it sees the class); the allocation logs of R1-R4 |
| st06 `func_80105D20` case 15 (`func_80031824(PS1_P(u8, rec->f34))`) | The follows of `f34`/`f38`/`f30` (`cutscene_stage_step.c:265-267`) come before the respawns from `D_80123F4C` (lines 268-269); slots 4 and 5 are spawned earlier at lines 178 and 294. m7-lowram2: on R2's City Hall and Mayor legs (st06 from pass 72325 to 81558, its first and last allocations) the handler is never entered (a gdb log of its entry in any state), and no st06 allocation fails (peaks: 16-slot pool 12 of 16, child pool 3 of 32, 0x50-byte pool 3 of 32, `func_800316BC` 0 of 16). m7-cardframe4: the handler is Scene_work's mode 19 (`D_80089024[19]` = 0x80105D20, run by `Scene_step_transition` while that mode is set; its flag 0x393 is cleared when the transition ends); no C caller starts mode 19 by a constant, so its scene comes from data. On lane6's 1.0 routes re-recorded after the cpu freeze (pcplay14, lane6 `b26544bfb`: `config/pc_play_flutter2.press`, which holds the cityhall and mayor routes as its prefix, New Game to pass 87950, `--cd-timing cpu`, on swfix `4391e9103`; it reaches the documented end, stage 3 at (6274, -1, 20746) hp 30), st06 runs from about pass 69100 to 79150 (50-pass state samples; its allocations 69250-78655: City Hall, the Mayor, out through stage 15 and back) and the handler is never entered (the same gdb entry log); the st06 peaks are the same as R2's (12 of 16, 3 of 32, 3 of 32, 0 of 16; no pool full) | **Not reached on the 1.0 route (measured: R2, and lane6's pcplay14 cityhall/mayor/flutter2 routes)**; mode 19's scene is not identified, so it stays open off the route (sized below) | the handler's control flow; R2's and the pcplay14 route's entry and allocation logs |
| st05 scene scripts `D_8012E740`/`D_8012E790` (slots 0/1) | Starter `func_80101330` copies `D_80138088`/`D_8013808C`, written by the actors' inits (`stage_objects.c:2622`, `paprika_and_talkers.c:832`) after their own allocations. m7-lowram2: on R2 the starter runs once (pass 84259) with both words nonzero (`D_80138088` = `0x800C3580`, a record of the 4-record pool; `D_8013808C` = a record of the 16-slot pool); no st05 allocation fails on R2 | **Safe (measured: R2, the starter's one run)** | a watch of both words at the starter's entry |
| st03/st05 `StgTail348.u38.link` (44 sites: st03 `Stg_roamer_step`, `Stg_roamer_launch_child`, `Stg_roamer_hop_forward`, `Stg_roamer_hop_back`, `Stg_roamer_jump_off_ledge`; st05 `Stg_roamer_step`, `Stg_roamer_launch_child`, `Stg_roamer_hop_forward`, `Stg_roamer_hop_back`, `Stg_roamer_jump_off_ledge`) | Only when the 32-slot child pool of `func_80031518` (`Pool_class60_records`, mask `Pool_class60_in_use`) is full at the record's init: the link is then 0, and the later follows test `f0C`, not the link (`st03 near_actors.c:536-537`). m7-lowram2, the in-use count read at **every** `func_80031518` call (not sampled): st03 peaks at 4 of 32 (R2, 23 calls) and 1 (R1, 16 calls); st05 at 7 (R2, 8 calls) and 14 (R3 on Redux 529 calls, on the PC 458; R4 on Redux 635; the uptown attack's fight); never full. (segroute12's Main Gate watch: 6 of 32 in stage 26) | **Safe (measured: R1-R4, the pool never above 14 of 32)**; no fix | the allocation logs |
| st05 `D_80138094`, the companion from `func_80031518` (`func_80113100` case 3, `companion_attackers.c:911`) | 0 only when the child pool was full at `Stg_init_actor_companion` (`companion_attackers.c:1269`). m7-lowram2: that pool is never full on R1-R4 (row above), and a watch at `func_80113100`'s entry in state 3 reads `D_80138094` = `0x8009CF88` (slot 0 of the pool) at every hit: 174 on Redux (R3), 325 (R4) and 39 on the PC (R3) | **Safe (measured: R3, R4)**; no fix | the allocation logs; the state-3 watch |
| st05 `Stg_step_companion_throw`, `func_801145D0` (the same companion) | Only if `f0F & 0x40` is set without the companion (`companion_attackers.c:599`, `leashed_route_actors.c:604`): the allocation it depends on never fails on R1-R4 | **Safe (measured: as above)**; no fix | as above |
| st05 companion link of the 0x3C0-byte objects, sub-record +0x44 (the word at +0x36C; `Stg_step_companion_throw` 10 lines, `Stg_step_tracking_fire` 6, `func_801132AC` 7, `companion_attackers.c`) | **Yes, seen 0**: `St05_init_near_object_with_companion` takes the companion from the 16-slot pool (`func_80031418`, mask `Pool_class20_in_use`) and stores the result untested; on R3 the pool is full at pass 7345 (Redux: the call at ra `0x80111EB8`; the PC: the same pass and caller), and on R4 Redux shows the third object of that group (`0x800A21C8`) stepping with link 0 from pass 7346 to past 8344, a second group of three made with link 0 at 8731. Its per-frame step (`func_80111898`) and mode 2 (`func_80112230`) already read the link with `PS1_P_LOW`; sub-state 6 (`Stg_step_tracking_fire`, entered through the hit hand-over) and sub-states 2 and 8 follow it untested | **Fixed (m7-lowram2):** `PS1_P_LOW` at the 23 lines, PS1 bytes unchanged; test `st05_companion_low_link` (sub-state 8 state 2, sub-state 6 phases 2 and 3, low RAM byte 0xD 0 and 1; a hand mutant segfaults) | the allocation logs of R3 (Redux and PC); a Redux watch of the link at the four handlers' entries (R4: only `func_80111898` met it at 0) |
| st09 `func_80117E6C` (the spawn-list walker) and the 64-record effect pool (`func_80031618`: st00 `func_80118648`, `Stg_particle_emitter_step`, st02 `func_80105724`, st03 `Stg_follow_waypoint_route`, `func_8010FB74`) | The 16-slot pool is full at one st09 call (R1 pass 41916, R2 41670); the 64-record pool fills often in st00, st02 and st03 | **Safe**: every one of these callers tests the result (the object or effect is not made) and nothing stores the 0 for a later follow | the allocation logs; the callers' tests |
| st05 and st03 `Stg_roamer_throw_companion` (`obj = PS1_P(StgRec, D_80138094)`) | No: the companion's own state handlers, run only on the allocated record | Safe | kind 0xD, set at the allocation |
| st00 `func_80114504` (`D_8011CC9C[D_800C1B61[0]]`, areas 0 and 3 hold 0) | No: its kind (+0x6C table `D_8011A6CC`, kind 6) is spawned only in areas 1 and 2 | Safe | st00 spawn lists `D_8011AB3C[1]` +0x78, `[2]` +0x3C |
| st05 `St05Rec328.f50` (9 sites, `Stg_step_tracking_fire`) | No | Safe (tool limit) | tested through a copy (`shot != 0`) |
| st0a `func_8010CB1C` (`links->child[i] + 0xA`) | No | Safe | tested on the line above; the tool now sees a tested base plus an offset |
| `StgRec` fF0 (18: st00, st09, st1a), f44 (7), f48 (4), f38.x (4), f378 (1), pos.z word (2: `Stg_anim_palette_step`), f1C/f20 (5: `Stg_anim_start`), fD0/fD4 (10: cell tables) | Not shown: the tests that make them report are in other kinds (StgRec's f-fields mean different things per kind); each is a link, script or table set by its own kind's init | Not traced (sized below) | one test per site in its kind's init |
| main `MojiSlot.w44` (5: `Moji_cmd_9C_sce_flag_branch`, `Moji_cmd_A6_stage_jump`, ...) | No: the text commands run only while a text is read, from its base `w44` | Safe | `collide_moji_hud.c:5253` tests it before a text starts |
| main `Stage_idx_damage` (`camera.c:127`, an index record's node) | Not traced | Not traced | `Stage_idx_hed_init` tests it at `:1576` |
| main `func_8003A918` (`PS1_KUSEG_P(Prim, w & 0xFFFFFF)`) | Already the low-RAM form | Safe | |
| main `func_800323FC` (`ActAnimStep.entry`, `actor_anim.c`) | Lane3's file (m7-segroute3) | Not edited here | |

*Measurement (m7-lowram2).* Every call of the seven pool allocators (`func_80031418` 16 slots, `Pool_take_class40_actor` 4,
`func_80031518` 32, `Pool_take_child_effect_slot` 16, `func_80031618` 64, `func_800316BC` 16, `func_80031734` 32) logs its pool's in-use
count at entry (a full pool returns 0), with the caller and the overlay; scratch probes only (a copy of `redux/jev_probe.lua`
with Exec breakpoints; gdb on `pc_game`). Routes: **R1** `config/pc_play_attack.press` on the PC (`cpu`), passes 1-43200,
where it still follows the recorded route (it leaves it in the husband leg, P21): st02, st03, st04, st09. **R2** the
same route as `config/pc_play_flutter2.press` stood before its `cpu` re-record (`dadcab9e0^`, recorded under `off`), on the PC
with `--cd-timing off`: it reaches its recorded end (stage 3 area 2 at (6274, -1, 20746), pass 90900) through st03, st04, st09,
st05 (uptown), st06 (City Hall, the Mayor), st0f, st06, st05, st04 and st03. **R3** `config/pc_play_attack_robot1.press` on
lane6's `p9att.mcd` to pass 11400, on Redux (end (3841, 8268), hp 27, lane6's) and the PC (it leaves the route: hp 53).
**R4** lane6's `config/pc_play_attack_robots.press` (the version of lane6 `26629c6c7`, before its re-record `5c73daaee`) on the same card, Redux, to 27600 (st05 to pass 14903,
then st07 to 17517; it ends on the title, stage 0). Redux rejects R1's press file (holds under 4 passes), so R1 and R2 are PC-only. Not
measured: the overlays these routes do not play, and the routes after uptown on the current `cpu` build (P21: none replays).

Still open after m7-lowram2 (and m7-cardframe4, which adds lane6's pcplay14 st06 legs: case 15 not reached there either): the scene-slot class and st06 `func_80105D20` case 15 in the overlays and legs R1-R4 do not
play (everything after uptown's attack on the 1.0 route, and the side areas). What closes them is the same allocation log on a
route that reaches them: about 30 min per leg once its route replays (P21 blocks the `cpu` routes after uptown; an `off`
recording replays, as R2 does), plus about 1 h to make the scratch probes a repo tool (one gdb script, one Lua probe, the
analyser). A pool that fills on such a leg sends its untested callers to the `PS1_P_LOW` form, about 30 min each with a test.

Sizing of the rest: the 51 "not traced" field sites and `Stage_idx_damage` are a few minutes each (find the kind's init, see whether it can leave the
field 0): about 3-4 h for one lane. The class outside the report (6,024 follows whose source no function tests) is not
triaged; the low-RAM stops met so far were all in the reported shape (a slot or link some code knows can be empty).

**The front half's shutter (P-S4.3).** The solid object at z 4303 in area 0's south passage is spawn entry +0x3C of area 0's
list (`D_8012E0E0[0]` = `D_8012DB40`): type 0xE0 (the +0x6C table `D_8012DA0C`, the 32-slot 0x50-byte objects), kind 0x36,
sub 4, at (-1792, 0, 4352). Kind 0x36 is `func_801264AC` (step table `D_801335D0`); sub 4's init `Stg_init_tile_pair_flag_56` opens it at
once when scene flag 0x56 is set (the two map cells of `D_8013363C`, (-1664, 4352) and (-1408, 4352), retiled with
`Stage_idx_swap_node`); otherwise its step `MainGate_step_south_shutter` waits. CIRCLE at it is a map trigger of type 0x54 with parameter 4
(main `Stage_trigger_test` sets bit 0x10 of `D_800C1C84[0]`), which shows message 0x13 (`func_80053A08(0, 0x13)`): the message
with no question. It opens when the halfword `D_800C1C8C[0]` is 1 (a countdown on f0E: sound 0x105 at 0x20, sound 0x185 and the
retile at 0). Only `MainGate_step_south_terminal` writes that 1: area 0's entry +0x64 (type 0xC0, the +0x68 table `D_8012D984`, kind 0x19 =
`func_8012B8E4`, sub 0). It waits for bit 0x40 of `D_800C1C8A[0]`, which a map trigger of type 0x53 with parameter 0 sets
while flag 0x56 is clear (`Stage_trigger_test` case 0x53; with 0x56 set the same trigger posts request 1 with
`Player_post_request` instead); it then shows message 1 (`func_80053A08(0, 1)`), and when flag 0x56 is set after that message, plays sound
0x208, waits 90 frames of a screen effect (`func_8012C228`: `func_800398F8(4, 0x200, 0x400, ...)`), sound 0x209, message 0x1D
and writes `D_800C1C8C[0] = 1`. No code sets flag 0x56 with a constant (an asm search of every `func_8001DA8C` call). The handler only shows message 1 and
tests the flag after it; it does not show who sets it. **Hypothesis** (not proved here): a text command of message 1 sets it, perhaps on
a condition. The writer and its condition stay open until a decoded command path or a live write trace names them. (m7-segroute14-r1
decodes the path and a live run takes it: "Main Gate, the front half by inputs", below.) The flags 0x7E1..0x7E3 do not take part: nothing in st1a or
main reads them (only st00 and st09 test 0x7E1). Next: the 0x53 trigger's tile in area 0 (the trigger data that
`Map_trigger_lookup` reads; a gdb probe of its hits on a walk), then walk there on the front-ch10 card and press CIRCLE.
The route on from area 0 to area 2 is not walked: area 2's list (`D_8012DCA8`) has kind 0x37 objects (`func_801277C4`), and
the doors with flags 0x8001..0x8003 are the keys' (A7).

### Main Gate, the front half by inputs (m7-segroute14-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_front.press` (522 presses, all `cd:N+K`) | `a9-ch8.mcd`: stage 26, entry/area 9 at st12 door 1's arrival (-768, -1345, 20992, 0), chapter 8, `--equipment maingate` (recipe below) | Pass 11066, stage 26 / area 0, (-1739, -1, 3789), HP 8: area 9 to 8 (6056), 7 (6398), 6 (6596), 5 (7148); area 5 door 0 to area 0 (7664); the terminal's CIRCLE (8156), message 1 (8306), choices 2 then 1, the sequence; through the shutter to z 3821 (10820) | Same card and presses to pass 11066: the same end (area 0, (-1739, 3789), HP 8); `cross-check: SAME to pass 11066 (193 state lines compared)` | Life: HP 96 to 8 on the way (the forged loadout) |
| `config/pc_play_seg_maingate_front2.press` (407 presses, all `cd:N+K`) | `front-ch8-56.mcd`: segroute9's front base (st09's door point), chapter 8, `--equipment maingate`, flag 0x56 forged (the flag the file above sets live) | Pass 7900, stage 26 / area 3, (-2341, -193, -21039), HP 22: through the open shutter (5570), area 0 door 0 to area 5 (7286), area 4 (7526), area 3 (7862) | Same card and presses to pass 7900: the same end (area 3, (-2341, -21039), HP 22); `cross-check: SAME to pass 7900 (87 state lines compared)` | Area 3 on: the player dies in area 3 (HP 22 left after area 4's row-8 ramp) |

**The terminal and flag 0x56.** Area 0's only type-0x53 trigger (the box x -3201..-2943, z 7807..7937, parameter 0x8000 so the probe
is the point 0x40 ahead; trigger data walked at run time from scratchpad 0x48/0x4C as `Map_trigger_lookup` does, in a RAM dump that is
not kept) stands at the far south of area 0, in the half the shutter closes off: the tile grid's walkable cells reach it only through
the shutter's cells (16, 21)/(17, 21) or from door 0 (0x8001, to area 5). CIRCLE there facing +z sets bit 0x40 of `D_800C1C8A[0]`
(flag 0x56 clear), and `MainGate_step_south_terminal` shows message 1. In st1a's text table (the 6,144-byte chunk shared by every `ST1A_*.BIN`, 233
entries) message 1 is a menu ("Please enter command.": Operate Central Gate / Unlock Sub-Cities / Cancel); its choice command
(0x97) sends choice 2 to entry 3, which branches on flag 0x56 (0x9C) and asks a yes/no question; its first answer goes to entry 4,
whose text starts with command 0x9A 0x56 0x00 (`Moji_cmd_9A_sce_flag_set`, flag 0x56). This replaces segroute12's hypothesis: the
writer is entry 4's text command, reached by the second menu choice and the question's first answer. No other text chunk of the
disc holds 0x9A 0x56 0x00 (a byte search of `extract/`; the hits in two XA audio files are not text); st1d's text clears it (0x9B). The live run takes that path
(walker sel 1, then sel 0), and `MainGate_step_south_terminal` goes on to the sound, the 90-frame effect and message 0x1D and writes
`D_800C1C8C[0] = 1`; the player then walks north through the shutter cells (z 4303) to z 3821, which no earlier walk passed.

**Why the route starts in area 9.** Both st09 doors into stage 26 (st09 `D_8011D5B4`, `D_8011D6D4`) land in area 0's entry room
north of the shutter, and the terminal that opens it is south of it, so a first visit can't come that way. st12's door 1 (lock slot
2) leads to area 9 at (-768, -1345, 20992); areas 9, 8, 7, 6 and 5 are square ramps joined by walk-in doors (no load: area 9 at
z 16896 becomes area 8 at z 11490 in one step), and area 5's door 0 (0x8001, CIRCLE; lock flag 0x7E1 clear) leads to area 0's
south half. So the live order is st12, area 9 down to area 0, the terminal, the shutter; st09's door is then the way back in.
Whether a live chapter-8 run gets through st12's door 1 (lock slot 2 by chapter) is not checked here.

**On to area 2 (not done).** From area 3 the route goes on by area 3's door 0 (0x8003, CIRCLE) to area 1 at (896, -1, -3840), area
1's door 0 (0x8002) to area 2 at (5888, -1, -4480), and area 2's intro object at (479, -193, -817), where
`config/pc_play_seg_maingate.press` starts its scene. The walks died in area 3 (fight on: in area 4 from HP 64; fight off: in area 3
from HP 22). Next: a fighting leg for area 4's row-8 ramp and area 3 (doorroute's FIGHT / KITE), or a pickup on the way. Pending
chapter 10 (segroute9's open step, task item 2) was not met: these files run in chapter 8.

**Release-check end states (lane1; `tools/pc/release_check.py` and its yaml are unchanged).** Every Main Gate route file replayed on
this tree on the PC (`jev_play.py replay --backend pc --cd-timing cpu`, the cards of each file's header):

| File | Card | End pass | End state (PC replay, m7-segroute14-r1) |
| --- | --- | --- | --- |
| `pc_play_seg_maingate.press` | segroute4 `maingate.mcd` | 9560 | stage 26 window 0x2d, area 15, (0, 0), HP 80 |
| `pc_play_seg_maingate_fight.press` | segroute4 `maingate.mcd` | 10100 | stage 26, (-1192, -273), HP -48 |
| `pc_play_seg_maingate_win.press` | segroute6 `maingate-eq.mcd` | 12560 | stage 26, area 15, (0, 0), HP 8 |
| `pc_play_seg_maingate_phase2.press` | segroute6 `maingate-eq.mcd` | 13400 | stage 26, (-567, -464), HP -16 |
| `pc_play_seg_maingate_phase2_win.press` | segroute6 `maingate-eq.mcd` | 22000 | stage 27 window 0x2e |
| `pc_play_seg_maingate_to_ending.press` | segroute9 `maingate-ch10.mcd` | 46500 | stage 1 window 0x14 (the title) |
| `pc_play_seg_maingate_ending.press` | segroute4 `ending.mcd` | 24300 | stage 1 window 0x14 (the title) |
| `pc_play_seg_maingate_front.press` | segroute14 `a9-ch8.mcd` | 11066 | stage 26 window 0x2d, area 0, (-1739, -1, 3789), HP 8 |
| `pc_play_seg_maingate_front2.press` | segroute14 `front-ch8-56.mcd` | 7900 | stage 26 window 0x2d, area 3, (-2341, -193, -21039), HP 22 |

The routes were made with pass moments (the walker) and rewritten as `cd:N+K` from each press's own `cd=` / `since=` in a replay of
the pass file; the rewritten files replay to the same end. Regenerate the inputs locally (no card or RAM data is tracked):

```sh
S=build/pc/segroute14; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg14-a9-base.mcd --save-stage 26 --save-entry 9 --save-pos=-768,-1345,20992,0 \
    --timeout 180 --log $S/gen-a9.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg14-a9-base.mcd $S/a9-ch8.mcd --chapter 8 --equipment maingate
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg9-front-base.mcd $S/front-ch8-56.mcd --chapter 8 --equipment maingate \
    --set-flag 0x56
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front.press --backend pc --card1 $S/a9-ch8.mcd \
    --cd-timing cpu --end-pass 11066 --from-pass 5300 --step 30 --out $S/cfg-front
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front.press --backend redux --card1 $S/a9-ch8.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-front/probe.log --end-pass 11066 --from-pass 5300 --step 30 \
    --out $S/rx-front --timeout 3600
# the same two lines for pc_play_seg_maingate_front2.press with front-ch8-56.mcd, --end-pass 7900, cfg-front2 / rx-front2
```

The recipes were repeated under second names with the same SHA-256. Card SHA-256 (never tracked): `a9-ch8.mcd` `2141ae576a67095c602d2c3d359ea7e785082d4f5c6ed3175cc3c2232499095b`, `front-ch8-56.mcd`
`a0a589af81ab180bc2935905eed2325aba213f6f1242211920773c7181eb18a5`. Ignored evidence under `build/pc/segroute14/`: `w1`..`w4`, `sA`,
`sB`, `sB2` (the live walks: walker.log, probe.log, script.txt), `cfg-front*`, `rx-front*`, `rp/` (the replays above), `*.conv.log`
(the pass-to-CD rewrites).

### Main Gate, area 3 to the arena join (m7-segroute15-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_front3.press` (2,442 presses, all `cd:N+K`) | `a3-keys.mcd`: stage 26, entry/area 3 at its arrival point (-2304, -193, -21248, 2048), chapter 8, `--equipment maingate`, flag 0x56 and **forged**: full life (`_front2` arrives here with HP 22) and the three key flags 0x537..0x539 (how the keys are won is open, A7) (recipe below) | Pass 26984, stage 26 / area 15, (0, -1, 0), yaw 2048, HP 74, the arena boss's life bar up (10240): the join state, the end of `config/pc_play_seg_maingate.press`. Area 3 from 4938; area 1 (7842, HP 86); area 2 (20598, HP 74); the intro event's areas 14 (24066), 10, 13 and 15 (26106) | Same card and presses to pass 26990: the same run through area 3, area 1 and area 2's first 840 passes, `cross-check: SAME` to pass 21440 (step 1 from 21380); **different from pass 21441** (`DIFFERENT, first at pass 21441`: x PC 3952 vs Redux 3955, z -3266 vs -3246), and Redux ends at pass 26990 still in area 2's coordinates, (335, -1297), HP 59, not the join: P-S4.4 | The keys and full life are forged; the route's chapter is not the live one (below); Redux splits at 21441 (P-S4.4) |

**What kills the player in area 3, and how it is passed.** Row 2 of area 3, the only way to door 0 (0x8003), is held by two kind-0x43
turrets (life 640) at (-455, -22405) and (-445, -22149). They fire projectiles (10 a hit after the damage cut) and lunge at a player
in reach; `_front2`'s HP 22, after area 4's ramp, does not last the row. The route stops at (-1400, -22272), out of their lunge, and
kills both with beam bursts (the `maingate` loadout's special weapon, TRIANGLE held, 128 a hit, aimed by L1/R1 to within 22), then
walks to door 0. On the forged card's full life it reaches area 1 with HP 86.

**Area 1.** The three key shutters (kind 0x36, subs 0..2) open on flags 0x5A, 0x5B and 0x5C, which st1a's text entries 14, 16 and 18
set ("Use the ... key?", Yes: `9A 5A`/`5B`/`5C`); each question needs its key flag (0x537..0x539, forged here). The route opens all
three with CIRCLE + Yes. Sub 3 (rows 11-13) waits on `D_800C1C84` mask 8: the kind-0x19 controller's box (`func_8012BB54`, flag
0x604) south of the shutters starts a scene that holds the player at (0, 0) for about 8,300 passes and then moves them to (0, 2048).
The kind-0x57 guard there (`func_8010FFD8`, life 2560, no HUD bar) dies to the beam at point blank (about 20 passes); one kind-0x3D
foe (life 512) dies to the buster (90 a hit) on a KITE leg. Door 0 (0x8002) leads to area 2 at (5888, -4480).

**Area 2.** Local doors (no flags) 4 (4864, -3328) and 3 (3840, -3328), the west loop, then doors 1 (-1792, -2816) and 2 (-768,
-2816) entered from their far side, past the 20 kind-0x1A flyers of the child pool `Pool_class60_records` (32 records of 0x10C, step
`Stg_hoverer_run`): in these runs they hit only a player who stood still, so the route turns with L1/R1 while walking and never waits. CIRCLE at
the wall (479, -850) starts the intro (`func_80127AE4` waits on `D_800C1C84` mask 0x20; flag 0x57, scene 0x44 through areas 14, 10,
13 and 15), as `config/pc_play_seg_maingate.press` does from its forged card.

**Live chapter 10.** `Game_advance_pending_chapter` adds 1 to the pending chapter (`Game_work` + 0x53). On the Main Gate path three callers raise it:
1. st1a `MainGate_step_area_00_raise_pending_chapter` (the first handler of `D_8012E854`, one of the tables `func_8010098C` picks by chapter and area): in chapter 8 it waits for flag 0x56 (the terminal's text, segroute14)
   and raises 8 to 9 once. `_front.press` shows it live: pending 9 by pass 9000, with the chapter byte (+0x52) still 8.
2. st1d `func_80112D3C` (`Subcity_street_controller_kinds[1]`, dispatched by `fx->f3`; st1d is stage 29): per entry point (0..2) it waits for that
   entry's flag 0x66/0x67/0x68 (set by `func_801118E0`, a stage object of that entry), for bit 0x08000000 of `D_80098A58` to clear, then
   counts the key flags 0x537..0x539 (`Subcity_key_count_flags`), calls `func_80053A08(4, count + 3)`, and when all three are set sets
   flag 0x2B and raises the pending chapter: **9 to 10**. This is the step segroute9's P-S7.1 left open.
3. st1a `MainGate_finish_finale_scene` (`D_80130514[2]`), the arena win: 10 to 11, the chapter st1b's scene `48` and st1e's ending want.
No text command and no literal call sets 0x537..0x539 (a byte search of every `extract/us/arc` chunk for `9A 37 05`..`9A 39 05`, and
a grep of `src/`), so the key pickup sets them by a computed flag; that writer is open (A7). The connected route does not reach the win
with chapter 10 live: `_front3`'s card is chapter 8 with pending 8 (a gdb read at passes 5300 and 26985), since the keys are forged
and st1d is not visited. Played on, it wins into pending 9, segroute9's black screen; `_to_ending` starts from a chapter-10 card.

**The Redux split (P-S4.4).** Both sides deliver press 2227 (`cd:32+755 UP+LEFT`, after press 2226's `UP` up) at the top of pass
21440 (`since=755` on both). In a RAM watch of the player record, the pool `D_8009F108` and the child pool `Pool_class60_records` (Redux
`--watch`, the PC by gdb at `hooks.c` after the pass count, passes 21434..21441), the player record is the same through 21440; at
21441 the PC's held word (+0x11C) is 0x0090 with LEFT (0x80) new, Redux's still 0x0010, and Redux turns a pass later (both stop at
x 3889 by 21443, Redux 20 units further along z: -3275 against -3295). `rand_calls` stays equal on both to pass 21600. So the game logic
is the same and the pad read of pass 21440 falls on the other side of the press on Redux: a press seen a pass early on the PC, most
likely the pass-phase class of m7-inphase5/6 (on master at `5785c71dd`, not in this tree). The frozen model was not tried here (no master merge,
by the brief). Next: re-record `_front3` on a tree with `5785c71dd` and run the same-card Redux check again; if a split stays, it is
a cpu-model question for the orchestrator (the model is frozen).

**PC fixes.** None: no PC stop or wrong game behaviour was met; the area-3 death is gameplay (the turrets), and the one Redux difference is the press phase above, a timing-model question, not a game fix. No code is landed. The live walk
needed KITE to see area 1's 0x57 and 0x3D foes (no HUD life bar): a `pc_game --jev-foe-kind` written for it was reverted
(`cf166a028`), since master's `--jev-foe-sel` (m7-pcplay11, `doorroute.py walk --foe-sel`: the nearest live record of the pool
`D_8009F108` by selector) does the same and `tools/branchclash.py` flagged `jev_link.c`, `jev_link.h` and `pc_main.c` against master
and four lanes. The walker acts used (BEAM, TURN, UNTILZ, SEQ and a `within` filter on KITE) stay in the session scratchpad; the press
file alone replays, and the re-record can use `walk --foe-sel 0x57,0x3D` on the merged tree.

**Pre-freeze recording.** This tree has no `5785c71dd` (m7-inphase6), so `_front3` (like every route of this task) was recorded
before the cpu timing freeze and needs its one re-record on a tree with it.

**Release-check end states (lane1; `tools/pc/release_check.py` and its yaml are unchanged).** Every Main Gate route file replayed on
this tree on the PC (`jev_play.py replay --backend pc --cd-timing cpu`, the cards of each file's header):

| File | Card | End pass | End state (PC replay, m7-segroute15-r1) | Recorded |
| --- | --- | --- | --- | --- |
| `pc_play_seg_maingate.press` | segroute4 `maingate.mcd` | 9560 | stage 26 window 0x2d, area 15, (0, 0), HP 80 | earlier task |
| `pc_play_seg_maingate_fight.press` | segroute4 `maingate.mcd` | 10100 | stage 26 window 0x2d, (-1192, -273), HP -48 | earlier task |
| `pc_play_seg_maingate_win.press` | segroute6 `maingate-eq.mcd` | 12560 | stage 26 window 0x2d, area 15, (0, 0), HP 8 | earlier task |
| `pc_play_seg_maingate_phase2.press` | segroute6 `maingate-eq.mcd` | 13400 | stage 26 window 0x2d, (-567, -464), HP -16 | earlier task |
| `pc_play_seg_maingate_phase2_win.press` | segroute6 `maingate-eq.mcd` | 22000 | stage 27 window 0x2e | earlier task |
| `pc_play_seg_maingate_to_ending.press` | segroute9 `maingate-ch10.mcd` | 46500 | stage 1 window 0x14 (the title) | earlier task |
| `pc_play_seg_maingate_ending.press` | segroute4 `ending.mcd` | 24300 | stage 1 window 0x14 (the title) | earlier task |
| `pc_play_seg_maingate_front.press` | segroute14 `a9-ch8.mcd` | 11066 | stage 26 window 0x2d, area 0, (-1739, -1, 3789), HP 8 | segroute14 |
| `pc_play_seg_maingate_front2.press` | segroute14 `front-ch8-56.mcd` | 7900 | stage 26 window 0x2d, area 3, (-2341, -193, -21039), HP 22 | segroute14 |
| `pc_play_seg_maingate_front3.press` (new) | segroute15 `a3-keys.mcd` | 26990 | stage 26 window 0x2d, area 15, (0, -1, 0), yaw 2048, HP 74 | segroute15, pre-freeze: re-record once |

`_front3` needs a milestone at its end (the join state, as `pc_play_seg_maingate.press`'s); none was added here, since the yaml is
lane1's. Which of the older files were recorded before `5785c71dd` is the orchestrator's list; this task re-recorded none.

Regenerate the inputs locally (no card or RAM data is tracked):

```sh
S=build/pc/segroute15; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg15-a3-base.mcd --save-stage 26 --save-entry 3 --save-pos=-2304,-193,-21248,2048 \
    --timeout 240 --log $S/gen-a3.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg15-a3-base.mcd $S/a3-keys.mcd --chapter 8 --equipment maingate \
    --set-flag 0x56 --set-flag 0x537 --set-flag 0x538 --set-flag 0x539
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front3.press --backend pc --card1 $S/a3-keys.mcd \
    --cd-timing cpu --end-pass 26990 --out $S/rp3
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front3.press --backend redux --card1 $S/a3-keys.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/rp3/probe.log --end-pass 26990 --out $S/rx3 --timeout 5400
```

Both recipes were repeated under second names with the same SHA-256. Card SHA-256 (never tracked): `seg15-a3-base.mcd`
`a296e5d4d9ec20d2aa7bd5017b6e5b0d22a769fcf2cdd979c570da155f7c7b74`, `a3-keys.mcd`
`68c335b0efbe0b5350ddc578ca96c0526c9bef84a3129527d05e1cac198a801c`. Ignored evidence under `build/pc/segroute15/`: `t1`..`t20` (the
live walks; `t20` made the file), `rp3/`, `rx3/`, `allrp/` (the replays above), `fp1/`, `fx1/` (step-1 replays from 21380),
`fw1/watch.txt` and `pw/` (the Redux and PC RAM watches of P-S4.4).

### Main Gate underground, the three keys and chapter 10 live (m7-segroute18-r1)

Chapter steps 9 -> 10 and 10 -> 11 (the decomp lane's 8 -> 11 share of the story order, lane3's "Story order"). The three keys of
the Main Gate (A7: items 0x37..0x39, flags 0x537..0x539) are won by inputs in st1d (stage 29, "Sub-City", the save label), and st1d's
`func_80112D3C` raises the pending chapter 9 to 10 on the third, live. The win and the ending then play from that state.

**Where the keys are.** St1d's entries 0/1/2 are the three sub-cities' streets (their exits lead to st19 area 3, st05 area 0 and
st08 area 0), and 3/4/5 are their key rooms (empty door lists). A street's key-room door (`func_801118E0`) opens only when both
enemy pools are empty. It then sets 0x66/0x67/0x68 and 0x616..0x618. While enemies remain, CIRCLE at the door shows a message
(flag 0x65). Each key room holds one chest (st1d `Stg_interactive_object_state`, kind 2; older captures call it `func_80113238`):

| Area | Chest (pos, f0C, item) | Flags set | Route |
| --- | --- | --- | --- |
| 3 (sub-city 1) | (0,-97,256), 99, 0x37 | 0x537, 0x463 | `config/pc_play_seg_subcity_key1.press` |
| 4 (sub-city 2) | (0,-97,-256), 100, 0x38 | 0x538, 0x464 | `config/pc_play_seg_subcity_key2.press` |
| 5 (sub-city 3) | (256,-97,0), 101, 0x39 | 0x539, 0x465 | `config/pc_play_seg_subcity_key3.press` |

**How a chest gives its key.** CIRCLE facing the chest from the foot of its steps. The chest calls `func_8005C150(2, 0, item, 0)`,
which keeps the item in `Moji_call_index`. Its text's command `func_80057A24` then sets flag `0x500 | item`, and the chest sets its own
flag, 0x400 + f0C. In a key room, `func_80112D3C` (fx table `Subcity_street_controller_kinds[1]`) waits for `Subcity_street_message_flags[entry]`. For entries 3..5 that
read runs past the table's three words into `Subcity_key_count_flags`, so each room waits on its own key flag. The function then counts
0x537..0x539 and starts message count + 3. With all three set, it sets 0x2B and calls `Game_advance_pending_chapter`.

gdb (break `func_8001DA8C` / `Game_advance_pending_chapter`) on the key-3 route shows the sequence:
- `FLAGSET 0x539 chapter=9 pending=9 stage/entry=1d05`
- `FLAGSET 0x2b ...`
- `CHAPTER_RAISE before chapter=9 pending=9`

From the Main Gate card saved after it, `_to_ending` shows `FLAGSET 0x6c chapter=10 pending=10` and the win's raise to 11. The next
flags (`FLAGSET 0x4e chapter=11`, stage 27) follow, and the run reaches the title at pass 46500 (stage 1 window 0x14).

**The live chain.** Each card is the previous route's live state, saved by `pc_game --save-at` (Continue from card 2). Only the
stage, entry and point are forged:

| Card | From | Saved at | Forged point |
| --- | --- | --- | --- |
| `seg18-lv-a3.mcd` | `_front2.press` on segroute14 `front-ch8-56.mcd` (chapter 9 live: st1a `MainGate_step_area_00_raise_pending_chapter`, 8 -> 9 on 0x56) | pass 7900 | stage 29 / area 3, (0,-1,-384), yaw 0 |
| `seg18-lv-a4.mcd` | `_subcity_key1.press` | pass 6500 | stage 29 / area 4, (0,-1,384), yaw 0 |
| `seg18-lv-a5.mcd` | `_subcity_key2.press` | pass 6600 | stage 29 / area 5, (-384,-1,0), yaw 3072 |
| `seg18-lv-mg2.mcd` | `_subcity_key3.press` (pending chapter 10) | pass 7900 | stage 26 / area 2, (0,-1,-3072), yaw 0 |

The routes on those cards:

| File | Card | End (PC = Redux, same card) |
| --- | --- | --- |
| `_subcity_key1.press` (90 presses, `cd:N+K`) | `seg18-lv-a3.mcd` | pass 7300, stage 29 / area 3, (0,-97,118), HP 96; Redux SAME to 7300 (1,216 lines) |
| `_subcity_key2.press` (87) | `seg18-lv-a4.mcd` | pass 7200, stage 29 / area 4, (57,-97,-56), HP 96; Redux SAME to 7200 (1,200 lines, on the earlier chain's card) |
| `_subcity_key3.press` (94) | `seg18-lv-a5.mcd` | pass 7600, stage 29 / area 5, (56,-97,57), HP 96, pending chapter 10; Redux SAME to 7600 (1,266 lines, earlier chain) |
| `_maingate_to_ending.press` (unchanged) | `seg18-lv-mg2.mcd` | pass 46500, stage 1 window 0x14 (the title); PC only |

The key routes were first recorded on a card forged by `story_card.py --chapter 9 --equipment maingate --set-flag 0x56`. They replay
the same on the live chain, since the Continue load is the same. The Redux runs of keys 2 and 3 used that earlier chain, whose cards
differ only in what was forged before the key rooms.

**Forged steps left in the Main Gate -> ending chain.**
- The loadout (`--equipment maingate`) and flag 0x56 of `front-ch8-56.mcd`. `_front.press` sets 0x56 live, but it is not chained to
  `_front2`.
- The walk from the Main Gate to sub-city 1, between the sub-cities, and back.
- The three streets' enemy clearing, which leads into the key rooms (the position jumps above).
- The Main Gate return point (area 2).
- `_front3` (area 3 to the arena join) still starts from its own card with the keys forged, so the arena win and the ending are
  played from the Main Gate's area 2 by `_to_ending`'s presses, not after `_front3`.

**The streets.** Sub-city 3's street was tried by the walker with `--foe-sel 0x48,0x37,0x3,0x59`: the player died at about pass
6300 (HP 96 -> 0). The beam (R2+TRIANGLE) did no damage there, the buster did. KITE was held by walls, and the kind-0x59 spawner
(life 0, so the HUD picker skips it) keeps the pool non-empty. The streets stay open.

**P-S4.4.** Not closed. After the merge of `5785c71dd`, `_front3` still reaches its end on the PC unchanged, so it was not
re-recorded. The same-card Redux run is DIFFERENT, first at pass 21444 (same to 21438): z PC -3309 vs Redux -3290, and 926 of 4,498
lines differ. The split moved from 21441 by three passes and did not go away.

Regenerate locally (no card is tracked):

```sh
S=build/pc/segroute18; K=build/pc/cards; mkdir -p $S
printf '%s\n' 'cd:9+400 START,6' 'cd:9+700 DOWN,6' 'cd:9+800 CROSS,6' 'cd:9+1100 DOWN,6' 'cd:9+1200 CROSS,6' \
    'cd:9+1400 CROSS,6' 'cd:9+1600 CROSS,6' > $S/cont2.press   # Continue, loading card 2
chain() {   # SRC_CARD ROUTE MOMENT NEW_CARD STAGE ENTRY X,Y,Z,YAW FRAMES
  P=$S/chain-$4.press
  { cat $S/cont2.press; grep -v '^#' $2 | tail -n +7; } > $P   # the route without its own 6 Continue presses
  nice -n 19 .venv/bin/python tools/pc/game_run.py --press-file $P --frames $8 --save-at $3 0 --save-card $4 \
      --save-stage $5 --save-entry $6 --save-pos=$7 --timeout 900 --log $S/chain-$4.log \
      -- --no-audio --cd-timing cpu --card2 $1 --card2-scratch > /dev/null || true
  grep 'saved' $S/chain-$4.log
}
chain build/pc/segroute14/front-ch8-56.mcd config/pc_play_seg_maingate_front2.press pass:7900 seg18-lv-a3.mcd 29 3 0,-1,-384,0 8000
chain $K/seg18-lv-a3.mcd config/pc_play_seg_subcity_key1.press pass:6500 seg18-lv-a4.mcd 29 4 0,-1,384,0 6600
chain $K/seg18-lv-a4.mcd config/pc_play_seg_subcity_key2.press pass:6600 seg18-lv-a5.mcd 29 5 -384,-1,0,3072 6700
chain $K/seg18-lv-a5.mcd config/pc_play_seg_subcity_key3.press pass:7900 seg18-lv-mg2.mcd 26 2 0,-1,-3072,0 8000
sha256sum $K/seg18-lv-a3.mcd $K/seg18-lv-a4.mcd $K/seg18-lv-a5.mcd $K/seg18-lv-mg2.mcd
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_subcity_key1.press --backend pc \
    --card1 $K/seg18-lv-a3.mcd --cd-timing cpu --end-pass 7300 --out $S/cf2k1
# the same for key2 (lv-a4, 7200), key3 (lv-a5, 7600), _maingate_to_ending (lv-mg2, 46500); Redux: --backend redux --compare <pc probe.log>
```

The chain was repeated under second names (`seg18-lv2-*`, and with these exact commands as `seg18-s20v-*` in the segroute18 review
fix) with the same SHA-256. Each `pc_game` log line reads `saved BASLUS-00603-DASH00 on card 1 at pass=...: result 0`. Card SHA-256 (never tracked):
- `seg18-lv-a3.mcd` `b0bdbf3266650ee71517f2d078706967ab614c68f19415c4daee48f97e3e8032`
- `seg18-lv-a4.mcd` `38852e657303ad28c1b63337f47d3f6aa418346bbc1f96d065c7293dd0d07167`
- `seg18-lv-a5.mcd` `f42921203e8222da3b48b90ecf4b68c1bf28e1dee1bdd5f6b11ba0daeb55d5eb`
- `seg18-lv-mg2.mcd` `5facae44de751c5b670e2be45b4d6117ba2d27cc040065a7479318a82546dc71`

**Release-check end states (lane1; the yaml is unchanged).** The ten older Main Gate files replay on this tree to the ends listed in
the segroute15 table above, all unchanged. The three new files end as in the table above. Proposed milestones:
- `_subcity_key3` at 7600 (pending chapter 10)
- `_to_ending` from `seg18-lv-mg2.mcd` at 46500

Ignored evidence under `build/pc/segroute18/`: `rp0/` (the ten replays), `rx3.log` (P-S4.4), `w/` (the live walks), `k*rx/`,
`lvk1rx/` (Redux), `k5flags.log`, `te10flags.log`, `lvk*f.log` (gdb flag traces), and `w/sc2c/` (the street try).

### Chapter 8, the city to the Main Gate terminal by inputs (m7-segroute20-r1)

Chapter 8 from its start (lane3's chapter step 7 -> 8: st17 `func_8011A574` sets 0x2A and transfers to stage 27 / area 8 at
(112, -1, 216), yaw 3072) to the Main Gate's terminal, in one press file, with flag 0x56 set live. Lane3's air-battle route does not
exist yet, so the chain starts from a card forged at that exact state.

| File | Card | End (PC replay) | Redux, same card |
| --- | --- | --- | --- |
| `config/pc_play_seg_ch8_terminal.press` (1,690 presses, all `cd:N+K`) | `ch8-a8.mcd` (recipe below) | pass 22160, stage 26 window 0x2d, area 0, (-1739, -1, 3789), yaw 1944, HP 27; flag 0x56 set, pending chapter 9 | DIFFERENT, first at pass 8010 (below) |

**The chain** (passes of the PC replay; the walker's door acts, then `cd:N+K` moments):

| Pass | Where | How |
| --- | --- | --- |
| 5400 | stage 27 area 8 (112, 216), HP 96 | Continue from the card |
| 5580 | area 7 | area 8's door 0 (CIRCLE, facing +z) |
| 7620 | area 1 (-4224, 0) | area 7's door 0 (CIRCLE, facing -z) |
| 8280..9750 | area 2 | area 1's walk-in door 1, entered walking toward -z from (900, 8150) (toward +z it does not transfer) |
| 10380 | st04 area 0 (-3584, 8704) | area 2's door 1 at (6144, 0, 24768), lock 1 |
| 11370 | st05 area 0 (5632, -1536) | st04's door 1 at (-3584, 0, 2880), lock 1 |
| 12480 | st19 area 3 (-6144, 8192) | st05's door 2 at (7872, 0, 3072), angle 3072, lock 3 (shot open first) |
| 15540 | st12 area 0 (5632, -3584), HP 95 | st19 area 3's door 2 at (-2048, 0, -5824), angle 0, lock 3: UP held 40 passes into the door, then CIRCLE (CIRCLE from the walker's approach point did not transfer: the probe is 64 units ahead) |
| 16350 | Main Gate area 9 (-768, -1345, 20992) | st12's door 1 at (0, 0, -320), lock 2 (segroute14 asked whether a live chapter-8 run gets through it: it does) |
| 17130..18090 | areas 8, 7, 6, 5 (HP 67, 57) | segroute14's walk (its `rA.json` legs) |
| 18780 | area 0's south half (-3808, 4864), HP 27 | area 5's door 0 (0x8001) |
| 19250..20530 | the terminal (-3090, 7754) | CIRCLE facing +z: message 1, second choice, the question's first choice; its text sets 0x56 |
| 22160 | area 0, (-1739, 3789) | north through the open shutter |

A gdb trace of the replay (`func_8001DA8C`) shows `FLAGSET 0x56` in area 0 and, at the end, chapter 8 with pending chapter 9 (st1a
`MainGate_step_area_00_raise_pending_chapter`). The city walks reached st09 area 1 too (its local doors 10 and 11 open by inputs), but the chain does not need st09:
st09's doors into stage 26 land north of the shutter, and the terminal is south of it.

**Forged steps.** Before: the Main Gate area-9 point and chapter 8 (`a9-ch8.mcd`), flag 0x56 (`front-ch8-56.mcd`) and the city
(segroute18's chain starts at `_front2`). After, up to the terminal: one forged card at chapter 8's real start point, which holds
chapter 8, flags 0x2A (st17's step), 0x55 and 0x2EB (the chapter-8 story flags lane3's route will set) and the maingate loadout.
`front-ch8-56.mcd`'s 0x56 is no longer needed as a forge: this file sets it. Still forged after the terminal, in the chain to the
ending: the walk from the terminal to `_front2`'s start with full life, the sub-city walks, the streets (below), the return point.

**The loadout.** The card's `--equipment maingate` forges the parts 0x502, 0x505, 0x514 (three slots, flag 0x526), the life item
(flag 0x523, shop item 0x23: maximum 80 -> 96), the damage cut (0x53A..0x53C) and special weapon slot 13 at 3/3/3/0. The same
inputs on `ch8-a8-bare.mcd` (the same recipe without `--equipment`: New Game's loadout, maximum 80) reach the Main Gate area 9 at
HP 79 and die in area 8 at pass ~17700 (HP 80 -> 0 in one fight; the forged loadout loses 28 there). The `cd:N+K` file cannot run on
that card at all: without the special weapon one CD read fewer happens (cd 11 against 12 at pass 5400), so the moments do not land;
the comparison used the walk's pass moments. So the city part needs no loadout, the Main Gate part does, as walked. What replaces the
forge is a live loadout: which of these items the real game has at chapter 8 (chests, shops, Roll's development) is not traced here.

**What opens the three streets (st1d entries 0..2, the position jumps before segroute18's key rooms).** St1d `func_801118E0` (the
key-room door object): its countdown f0E (10 at set-up, 0 once 0x66..0x68 is set) runs out, then the door opens (state 3, effect
0x105, flag 0x66 / 0x67 / 0x68 by entry) when both in-use words are 0: `Pool_class20_in_use` (the 16-record pool `D_8009F108`) and
`Pool_class40_in_use` (the 4-record pool `Pool_class40_records`), i.e. every record of both pools freed, **or** when that street's saved flag
(0x66 / 0x67 / 0x68) is already set. So the empty pools are needed only the first time, with the flag clear; a street opened
before reopens at once (`func_80111830` also starts the countdown at 0 then). Only if both alternatives fail does CIRCLE at the
door show a message once (`func_80053A08(0, 2)`, flag 0x65). Separately, every pass with the countdown at 0 and both pools empty
sets 0x616 / 0x617 / 0x618 (no saved-flag alternative there). No counter beyond those two words. The pools at
entry (gdb, chapter-9 survey cards forged at each street's arrival, 600 passes in; selector, life):

| Street (st1d entry, arrival) | Pool `D_8009F108` | Pool `Pool_class40_records` |
| --- | --- | --- |
| 0, from st19 door 6, (512, -1, 8960) | 3 x 0x0E (448), 4 x 0x57 (2560), 3 x 0x02 (480) | empty |
| 1, from st05 door 7, (512, -1, 8960) | 4 x 0x57 (2560), 3 x 0x67 (2048) | empty |
| 2, from st08 door 6, (512, -1, 5376) | 0x59 (0), 2 x 0x48 (768), 2 x 0x37 (672), 2 x 0x03 (448) | one record, selector 0x14 (2560) |

A KITE walk (`--foe-sel 0x02,0x0E,0x57`) in street 0 with the maingate loadout killed two 0x57 records and died (HP 96 -> 0 by pass
7400). The streets are not cleared by inputs here.

**Redux.** The same card and file on Redux: DIFFERENT, first at pass 8010 (same to 7980): z PC 6616, Redux 6584, in stage 27 area 1.
A step-1 replay of 7970..8015 shows the class: press 295 (LEFT, `cd:16+243`) goes down at pass 7986 on both after a 6-pass gap, and
the PC's player moves at 7987, Redux's at 7988 (32 units a pass); the same one-pass lead shows at 7970..7975 after the press before.
The presses' moments are equal on both sides. This is P-S4.4's class (a press after a gap acts a pass early on the PC), still there with
`5785c71dd` on this tree. The cpu timing model is frozen for the 1.0 routes, so no fix is attempted here. Redux then ends in st04.

**Release check.** `config/release_milestones.yaml` gets `seg_ch8_card` (the forge: `release_check.py` now forges a card's
`equipment` preset from `--exe`, default the extracted `ROCK_NEO.EXE`; the farm job uploads it when an entry needs it) and
`seg_ch8_terminal` (checkpoints 12480, 16350, 22160). Both PASS locally (`--no-build`, a config of the two entries). The older Main
Gate files replay on this tree to the ends in the segroute15 and segroute18 tables, unchanged.

Regenerate the inputs locally (no card or RAM data is tracked):

```sh
S=build/pc/segroute20; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg20-a8-base.mcd --save-stage 27 --save-entry 8 --save-pos=112,-1,216,3072 \
    --timeout 240 --log $S/gen-a8.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg20-a8-base.mcd $S/ch8-a8.mcd --chapter 8 --equipment maingate \
    --set-flag 0x55 --set-flag 0x2EB --set-flag 0x2A
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_ch8_terminal.press --backend pc --card1 $S/ch8-a8.mcd \
    --cd-timing cpu --end-pass 22160 --from-pass 5400 --step 30 --out $S/cfg-term
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_ch8_terminal.press --backend redux --card1 $S/ch8-a8.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-term/probe.log --end-pass 22160 --from-pass 5400 --step 30 \
    --out $S/rx-term --timeout 7200
```

The card recipe was repeated under second names (`seg20-a8-base-v.mcd`, `ch8-a8-v.mcd`) with the same SHA-256 (never tracked):
`seg20-a8-base.mcd` `84a31903fed220c0693199b210d21b6e5f943951d35fa793af9445ed534cf303`, `ch8-a8.mcd`
`be73d94d6e8cc3eae5a8dd3534f3b2934ae12773a696626e891b81bb4b72eb06`; `ch8-a8-bare.mcd` (no `--equipment`)
`6b267346c1f0ce21360a2d63f1e21bd6d4b67fdee17c238c69832fd914ea0612`. Ignored evidence under `build/pc/segroute20/`: `w/` (the live
walks c1..c6b, s1k), `*-doors.json` (decoded door lists), `hmap-*.log` / `map*.log` (height and tile maps), `pool29*.log` (the street
pools), `cfg-term*/`, `rx-term*/`, `pass-c6b-bare/` (the unforged run), `rp/` (the 14 route replays), `lk-term.log` (the flag trace).

### Sub-city 1's street: the 0x57 records by inputs, the roof records, the loadout (m7-segroute22-r1)

Continues "Chapter 8, the city to the Main Gate terminal by inputs" (above): the first of the three streets before segroute18's key
rooms, and what a real player needs there.

**The chain from the terminal.** The terminal route's live end is saved as a card (Continue from card 2, `cont2b`: the
segroute18 `chain()` with START at 9+400, DOWN at 700, CROSS at 800, DOWN at 1000, CROSS at 1100, 1300 and 1500, each held 6; segroute18's 9+1600 variant stops in st19 at pass 15614 on
this file), with only the place forged: stage 29, entry 0, (512, -1, 8960), yaw 0 (st19 door 6's arrival). The saved card holds
chapter 8 with pending 9, flag 0x56 and the maingate loadout (`seg22-t-s0.mcd`). The release check cannot chain a card from a route's
end, so it forges the same start from New Game (`seg_street1_card`: chapter 9, flags 0x2A, 0x55, 0x2EB, 0x56, `--equipment
maingate`). The street file ends the same on both cards (pass 7600, same picture SHA-1).

**The four 0x57 records.** `config/pc_play_seg_subcity_street1.press` (270 presses, `cd:N+K`) kills them with the special weapon of
slot 13: KITE with the foe picker on 0x57 (away inside 700, walked to within 1600), turned with L1 / R1 to within 60 yaw units of the
foe, then TRIANGLE held. Under the held TRIANGLE each 0x57 (life 2560) dies 12, 48, 48 and 18 passes after its first sampled loss
(six-pass samples of `w/r1/probe.log`, e.g. 2560 -> 1664 -> 128 -> removed at 5924..5936); single hits were not isolated, so no
per-hit damage or hit count is claimed. Kills at passes 5936, 6422, 6608, 7010; end at 7600 in
area 0, (125, -1, -3703), HP 69 of 96. Segroute18's note that the beam "did no damage" was the aim: it only hits along the facing,
within about 60 yaw units; R2's lock-on does not turn the player (lock stays 0). The buster alone (maingate, R2+SQUARE strafe) killed one 0x57 in
about 700 passes and lost 43 HP for it, and died at pass 7820 after a second fight.

**The roof records (0x0E) are not cleared.** St1d area 0's spawn list (`D_80113E10`, kind 0x20) puts the three 0x0E records on
roofs: (-4610, -897, -2903), (2560, -401, 2560) and (4096, -577, -813), each inside a building's tile block. Their handler is
`Stg_actor_with_children_frame` (pool table `D_801140A4[0x0E]` -> `Subcity_pool_20_kind_0E_subhandlers`), with the state rows `St1d_actor_with_children_handlers`. The set-up `func_80107AF0` gives
each one child records, among them the 0x02 record at +0x374 (life 480; segroute20's census counted three; `--jev-foe-sel 0x02`
never sees them run). In state 1 / sub 0 (`Stg_actor_with_children_turn_in_place`) a roof record only turns in place at its ground height. Damage reaches it
only through its hit word f33C, read by `func_801083E4` while bit 2 of f328 is set. Tried from the ground at the nearest open tile:
the buster locked on (R2+SQUARE from (-3765, -2913), and from (2003, 2559) with the buster levels forged to 7/7/7/7 as a probe),
jump shots (CROSS then SQUARE), and the beam. None of them changed the life of 448, and the record stayed at fm 0x100. So the pool `Pool_class20_in_use` is never
empty and the key-room door stays shut on its first-clearance rule. What hurts a roof record (a weapon that reaches the roof, a way
up, or a trigger that changes its sub-state or f328) is open. The streets 1 and 2 were not tried.

**The loadout.** Measured on the street-0 fight with the same KITE (live, same moments):

| Card loadout | Result |
| --- | --- |
| maingate (parts 0x502/0x505/0x514, life item, cut 3, special 13 at 3/3/3/0) | four 0x57 down, HP 96 -> 69 |
| part 0x502 and special 13 only (life 80, no cut, two slots) | four 0x57 down, HP 80 -> 12 |
| maingate buster only (R2+SQUARE strafe, special unused) | one 0x57 down, dead at 7820 |
| New Game (segroute20's `ch8-a8-bare.mcd`) | dead in the Main Gate's area 8 before the streets (segroute20) |

So the special weapon decides the streets' 0x57 fights. The parts, the life item and the damage cut only widen the margin.
The smallest forge stated for this file is part 0x502 plus special weapon 13 (flag 0x4CD, levels 3/3/3/0, full energy). The Main
Gate front, as segroute20 walked it, still needs more than that (it died at HP 80 with nothing). What earns special weapon 13 and
the three parts in the real game (Roll's development in the support overlay, which lists the owned weapons by flag 0x4C0 + k;
chests, shops; zenny) is not traced here. Lane6's m7-pcplay16 maps the same item sources for the uptown boss (P22): the live uptown
card holds no parts and 30 zenny. The forge stays as stated, and the earning route waits for that map.

**Redux.** The street file on `s0-ch9.mcd`: DIFFERENT, first at pass 5630 (same to 5600): x PC 524 vs Redux 679, z 8853 vs 9014;
67 of 77 lines differ, and Redux ends at (-3276, -6031), HP 88. Not investigated (timing frozen). The first difference falls in the
fight's opening walk, which is P-S4.4's place (a press after a gap); the class is not confirmed here.

Regenerate locally (no card is tracked):

```sh
S=build/pc/segroute22; mkdir -p $S
# the release check's card (seg_street1_card)
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg22-s0-base.mcd --save-stage 29 --save-entry 0 --save-pos=512,-1,8960,0 \
    --timeout 240 --log $S/gen-s0.log -- --no-audio --cd-timing cpu --no-card2
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg22-s0-base.mcd $S/s0-ch9.mcd --chapter 9 --equipment maingate \
    --set-flag 0x2A --set-flag 0x55 --set-flag 0x2EB --set-flag 0x56
# the chained card: segroute18's chain() (defined above) reads $S/cont2.press; with S=build/pc/segroute22 it must hold the
# corrected Continue presses (segroute18's 9+1600 variant stops in st19 at pass 15614 on the terminal file)
printf '%s\n' 'cd:9+400 START,6' 'cd:9+700 DOWN,6' 'cd:9+800 CROSS,6' 'cd:9+1000 DOWN,6' 'cd:9+1100 CROSS,6' \
    'cd:9+1300 CROSS,6' 'cd:9+1500 CROSS,6' > $S/cont2.press   # Continue, loading card 2 (cont2b)
chain build/pc/segroute20/ch8-a8.mcd config/pc_play_seg_ch8_terminal.press pass:22150 seg22-t-s0.mcd 29 0 512,-1,8960,0 22250
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_subcity_street1.press --backend pc --card1 $S/s0-ch9.mcd \
    --cd-timing cpu --end-pass 7600 --from-pass 5300 --step 30 --out $S/rp-s1-s0-ch9
```

Card SHA-256 (repeated under `-v` names, the same; never tracked): `seg22-s0-base.mcd`
`ed7524a29b0af0292e48225e383ab2f8b630aac77ebdd8df96c6e40b51e9c3ea`, `s0-ch9.mcd`
`4c41787130ac9892d1c2aace67a49315ea60d9fa2d7f31ad619bf1d3f7a16b6a`, `seg22-t-s0.mcd`
`ae09c71029f538f92a538ccbff9ff3d070e8046b904046c4b08600ee83bead5b`. Ignored evidence under `build/pc/segroute22/`: `w/` (the live
trials t1..t11, d-sp1, d-nosp, r1), `rp-s1-*/`, `rx-s1/`, `t1-0x02.jev` / `t1-0x0E.jev` (the roof and child records over a run),
`diag-*.mcd` (probe cards).

### Sub-city 1's roof records: what damages them, the aim pitch, one of three gone (m7-segroute25-r1)

Continues "Sub-city 1's street" (above). Live trials from the street file's end (pass 7600 on `s0-ch9.mcd`, the four 0x57 records
down), with a local probe that printed the picked record's hit sphere, the camera pitch and the lock target (not committed).

**What damages a roof record.** `func_801083E4` takes damage only from a hit word f33C with a bit of 0x38000000. The buster shot
registers `Weapon_get_slot_hit_value(Player_work, 1) | 0x08000000` (`func_80043E78`), the special weapon of slot 13 (shl_0d's beam) `colour |
0x08000000` per segment (`Shl_append_beam_segments`). Both carry bit 27, so the roof records are not immune to them; segroute22's misses were
geometry. The record's sphere is registered each frame by `Stg_actor_with_children_frame` (`func_800341BC`, radius 0x50, at the copy of f180[1] at
+0x334), measured 69 above the roof point: A (2560, -454, 2560), B (4096, -646, -813), C (-4610, -966, -2903). The tile map
(segroute20's `map29.log`) puts each inside a 1024-wide building block, 512 (A), 300 (B, the south side) and 513 (C) from the nearest
edge, so a shot from the ground must clear the roof edge and still pass within about 80 + the shot's radius of the sphere.
At levels 3/3/3/0 the beam has radius 0x48 (`Shl0d_beam_contact_radii`) and reaches 64 steps of 59 (`Shl0d_beam_step_factors`).

**The aim pitch.** R2 held puts the player in the aim state `Actor_action_aim_target` (camera mode byte `Camera_shot_pitch_enabled` = 3). With a lock target
(`Nearobj_target`), the pitch +0x108 follows the elevation to it (clamped to +-0x1C0) and the player turns to it. Without one,
`func_80041EF4` / `Actor_aim_pitch_step` change the pitch by the d-pad pair: measured, R2+DOWN held 6 passes gives -42 (2 + 4 + ... + 12, up),
held at that value while R2 stays down, up to 0x200; releasing R2 and pressing it again starts at 0. Holding TRIANGLE with DOWN does
not move the pitch. The beam takes the pitch through `D_800A396C` (`Camera_get_shot_pitch`). Near A and B the lock target is a kind-2 record
walking on the ground (the 0x02 parts: segroute22 counted them as the roof records' children), which pulls the pitch to ground
level and turns the player away from the roof.

**Trials** (evidence under `build/pc/segroute25/w/`):

| Record | From | Inputs | Result |
| --- | --- | --- | --- |
| A | (2003, 2526), the wall's foot (a1) | R2+TRIANGLE held | pitch -393 (to the lock target), no damage |
| A | (-275, 2550) (a2, repeated as a3) | R2+TRIANGLE held, aimed by L1 / R1 | A leaves the pool between passes 8356 and 8362 in both runs (selector-0x0E count 3 -> 2); its life read 448 at every 6-pass sample before; a kind-2 record was passing the player then. What hit it (the beam, or a side effect through the part) is not settled |
| B | (4065, -265), (4096, 337 .. 1450) (b2, sb) | R2+TRIANGLE held | at (4065, -265) the aim state was not entered (pitch 48); elsewhere pitch 0 or pulled by the kind-2 target; no damage |
| B | (4021, 1083) (q_b, v_b) | R2+DOWN sweeps | the kind-2 target resets the pitch, no damage |
| C | (-1470, -2305), 3200 away, no lock target (v_c) | R2, then R2+DOWN 4 / R2+TRIANGLE 12 repeated | pitch stepped -20 .. -480, the beam held at each step: no damage |
| C | the same (w_c) | R2+DOWN / R2+SQUARE | the pitch stayed near 40, no damage |

So no street is cleared, and no route file is added; streets 1 and 2 (st1d entries 1, 2) were not tried. Open: why C takes no beam
damage at any pitch (the edge as collision may stand above the roof point, or the beam's origin height makes the window empty),
B's approach with the kind-2 parts away (or killed first: life 480, they are lock targets), and whether A's removal is a kill.
Next: a probe of `func_801083E4`'s f33C per frame at C and of the beam's segment ends (`Shl_probe_beam_path`'s stop), then the same
sweep at B after killing its parts.

### Sub-city 1's roofs cleared, the street done by inputs (m7-segroute28-r1)

`config/pc_play_seg_subcity_roofs1.press` (953 presses, all `cd:N+K`; release entry `seg_street1_roofs`, start
`seg_street1_card`) is the street file (its first 270 presses unchanged) followed by the roofs: all three roof records 0x0E and
their three kind-0x02 parts die, both pools empty, `func_801118E0` opens the key-room door and the player walks into area 3,
segroute18's key room 1. Made live with a `doorroute.Walker` subclass (`build/pc/segroute28/live3.py`: an aim-at-point leg turning
with L1 / R1 to a yaw error, and a hunt leg that aims at one pool record and fires until it is gone; a local probe printed the
pitch, the lock target `Nearobj_target` and the 0x0E/0x02 records), stage by stage, then each pass moment rewritten as `cd:N+K`.

| Step | Pass | How |
| --- | --- | --- |
| Roof A (2560, 2560) | 8362 | segroute25's a2: from (-275, 2550), R2+TRIANGLE held, aimed by L1 / R1 |
| C's part | ~8720 | hunted near (-3200, -2300) (it wakes and walks to the player) |
| Roof C (-4610, -2903) | 9036 | from (-1043, -2323) facing C, R2 then R2+DOWN steps to pitch -168 (6-pass holds; a hold under 6 releases R2 and resets the pitch), R2+TRIANGLE held: the beam (64 segments of 59 from ~70 ahead at y -113) clears the roof slab's east edge. Sensitive: x -1060 and -1020 hit, -1000 missed in yaw |
| B's part | ~10620 | killed on the ground near (2655, -2300), then the climb to the ledge (3065, -337, -2330) by a fixed press sequence |
| Roof B (4096, -813) | 10650 | on the ledge with the part gone, R2 locks B (pitch -85 from the lock) and turns the player to it (yaw 2437); R2+TRIANGLE 12. While the part lived, R2 turned the player to the part instead |
| A's part | 11004 | the last record, hunted from (-300, 2560); the same pass both in-use words are 0 and flags 0x66 and 0x616 are set (probe) |
| The door | 11916 | two door objects open at (4608, 0, 2432) and (4608, 0, 2688) (probe on the door's effect); walking east into the gap does not transfer, CIRCLE facing east does: area 3 at (0, -1, -819) |

End at pass 12250: stage 29 / area 3, (0, -1, -627), HP 69. The release check passes 164/164 on the committed tip 13ec5a2d3 (`build/pc/release-check/run-rt0y5t7v/`, its `results.json` revision `13ec5a2d39313da8288d5b73b44820b29b917e74`; the earlier `run-jtk0xk37` ran on an uncommitted tree whose recorded revision is the merge).

**Redux.** The same file on `s0-ch9.mcd`: DIFFERENT, first at pass 5622 (same to 5616): x PC 606 vs Redux 598, z 8934 vs 8933;
1106 of 2041 lines differ, and Redux ends at (1093, -778), HP 16. This is inside the street file's part (segroute22's first
difference was at its 5630 sample, P-S4.4's place); the roofs part is not compared on Redux.

**PC fixes.** None: no PC stop or wrong behaviour was seen on the way.

Open: streets 2 and 3 (st1d entries 1 and 2) are not tried; the chain from the street to the key room is now live, but the city
walk into the street still starts from the forged `s0-ch9.mcd`.

#### Sub-city 1's street 2, and street 3 tried (m7-segroute32-r1)

The chain goes on from street 1's end. Each street's start card is the previous route's end, saved in its key room and forged
(`--save-stage 29 --save-entry N --save-pos`) to the next street's arrival. The release check generates both cards itself:

| Card | Release entry | Recipe | SHA-256 |
|---|---|---|---|
| street 2 (st1d entry 1) | `seg_street2_card` | `seg_street1_card`'s card as card 2, `config/release_inputs/continue_card2.press` then `config/pc_play_seg_subcity_roofs1.press` without its first 6 presses (its own Continue from card 1), then `config/pc_play_seg_subcity_key1room.press` (m7-segroute38-r1: key 1), saved at pass 12240 in area 3, entry 1, pos 512,-1,8960,0 | `f2a8a311cf47fc695effad8e6e84be68c17b2df504f614df0db275f181dc1467` (segroute32's recipe without key 1: `32e3006b...`) |
| street 3 (st1d entry 2) | `seg_street3_card` | `seg_street2_card`'s card as card 2, the Continue file, then `config/pc_play_seg_subcity_street2.press` without its first 6 presses, then `config/pc_play_seg_subcity_key2room.press` (m7-segroute38-r1: key 2), saved at pass 8000 (was 7700) in area 4, entry 2, pos 512,-1,5376,0 | `d1a32525e71c1998e0aad70d07a3cb4bbe4cb68d468ec606ccd9682cb6d5a698` (segroute32's recipe: `8e25908a...`) |

`pc_game --save-card` refuses card 1, so a chained generator loads its source as card 2. The Continue file chooses card 2 in the
card chooser (`DOWN`). The release check's `{file, skip}` drops the route file's own Continue presses. Hand-made cards from the
same recipe are byte-identical to the release check's.

**Street 2** (`config/pc_play_seg_subcity_street2.press`, 297 presses, from the street-2 card as card 1). It was made live with a
doorroute walker: a kite leg holding R2+TRIANGLE at 700..1600 from the nearest 0x57/0x67 record; a walk to (800, -4800); a short
kite; then the door.

| Step | Pass | How |
|---|---|---|
| Records | 5598, 5706, 5784, 6456, 6534, 6666, 6762 | the kite leg (the beam) |
| Pools empty | 6762 | flags 0x67 and 0x617 set the same pass (probe) |
| The door | 7638 | south, at z -6656: two outer door objects at x 384 and 640, two inner ones at z -6926. The player stops at (512, -6864) and presses CIRCLE facing yaw 0: area 4 at (0, -1, 819). x 384 hits the door post; z -6550 and -6757 are too shallow |

End at pass 7650: stage 29 / area 4, (0, -1, 819), yaw 0, HP 52. The new chain's release entries (`seg_street1_card`,
`seg_street2_card`, `seg_street2`, `seg_street3_card`) pass 4/4 (`build/pc/release-check/run-048gl269/`).

**Redux.** The same file on the street-2 card: DIFFERENT, first at pass 5436 (same to 5430): x PC 632 vs Redux 612. 368 of 1275
lines differ, and Redux ends at (-4319, 5914), HP 68. This is right after the street's start, the same class as street 1's 5622
(P-S4.4); not investigated.

**Street 3 (open).** The pools at arrival: a pool-2 kind 0x14 record (life 2560, the train) that drives a fixed loop round the
street (x 512 north to z 4608, east to x 10752, south to z -5632, west). It pulls two kind-0x48 cars (life 768), a 0x59 child
(life 0) and a pool-1 0x37 (life 672). Kind 0x03 records (448) spawn and multiply. The door is east, at x 5120 (outer objects
z -640 and -384, inner ones x 5390).
- The train takes damage only while f0C bit 1 is clear (st1d `func_80100920`). Its step `func_80100E58` counts the pool's
  0x37 and 0x03 records. While that count stays below 8 or 9, a counter at sub +0x4E rises; at 0x3C the train runs its
  `D_80114A94` steps. One of them, `St1d_path_wait_link_fa7_then_advance`, clears bit 1 on an animation event. That count was never kept low.
- A car takes damage only while f0E bit 1 is clear (`func_8010AF10`), and only through its hit word at +0x328. That word belongs
  to a radius-70 sphere on joint 7, about 290 above the ground (joint 7 y -412, +0x78). The front car (record 1) stays armoured.
  The rear car (record 2) opens for about 90 passes of every 200 (f0E 0x08, then 0x10).
- What was tried, with no damage to the train or the cars:
  - TRIANGLE, R2+SQUARE and R2+TRIANGLE kites on all foes (5,600 passes).
  - Hunts on the rear car with the beam and with the buster.
  - A ride-along that fires R2+TRIANGLE pitched 2..10 R2+DOWN steps only while the rear car is open.
- The 0x03 records die to the beam, but the player loses about 30 HP a minute to the train and cars; ride-alongs die by about
  pass 7100. segroute18 also died here (pass ~6300).

Open: street 3. Next: hit the rear car's raised joint-7 sphere during its open windows, perhaps from a ledge or roof (as roof B
in street 1); or keep the 0x37/0x03 count below 8 for 60 passes, to see the train stop and open.

**PC fixes.** None: no PC stop or wrong behaviour was seen.

#### Street 3: the armour is the game's, and what opens it (m7-segroute35-r1)

**Redux, same card and presses.** The street-3 card (`seg_street3_card`, SHA-256 `8e25908a...`) with a test file that is not
committed: the six Continue presses of `config/release_inputs/continue_card2.press`'s card-1 form (`cd:9+400 START`, `cd:9+700 DOWN`,
`cd:9+800/1100/1300/1500 CROSS`), `cd:12+321 UP,12` (the player stops at (512, 4992), facing south down the track), then
`cd:12+K SQUARE,4` (the buster) for K = 360, 372, ... 2400. Both sides dump the same fields every 2 passes (the PC through a local
`jev_link.c` probe, since reverted; Redux through `jev_run.run_probe(watch=..., wwatch=...)`): the train (pool 2, `Pool_class40_records`
record 0, kind 0x14), the cars (pool 1 records 1 and 2, kind 0x48, not pool 2 as the segroute32 text implies), every pool-1 record's
kind and life.
- Same to pass 6262: positions, lives, and the armour bytes. The train's f0C keeps bit 1 set throughout (0x02/0x03). The front car's
  f0E is 0x02 or 0x06 throughout. The rear car's f0E cycles 0x22, 0x02, 0x0A, 0x08, 0x10, back to 0x22.
- **Result: the armour is the game's.** Redux has the same bytes, and neither side damages the train or the cars with this file.
- **First difference, pass 6264:** the 0x03 record 8 has life 268 on the PC and 358 on Redux, so the PC's buster hit lands 2 passes
  sooner. The same thing happens at 6276/6278. At 6342 the PC lands a hit that Redux never does. The presses go down on the same
  passes on both sides (all 178), and the record's position is the same until the hit, so the difference is in the shot or the hit
  test. The player's first difference (6398, knockback) follows from it. This may be the same class as P-S4.4 and street 2's 5436;
  it was not investigated (see the P-S4.4 row).

**What opens the rear car.** Each pass, st1d `func_80100E58` (the train) counts the pool-1 records of kind 0x37 and 0x03. While
that count is below the threshold at train sub +0x5C, the counter at sub +0x4E goes up by one.
- The threshold is 7 at the start. It becomes 8 once the rear car is dead (the car's death writes -1 into the train's f0E) and 9
  once the front car is dead (f0D).
- At 60 the train stops, runs `D_80114A94`, and opens the rear car: f0E goes 0x0A, 0x08, then 0x10 for about 84 passes (animations
  3 and 4, `func_8010B5D4`). Then the counter starts again from 0.
- With 7 small records alive, the counter stays at 0. The train never stops again, and the rear car stays shut. That is what
  segroute32's runs saw after the first minutes.

**What damages the rear car.** The car has four hit groups (+0x320, +0x328, +0x330, +0x338). Only +0x328 takes damage, and only
while f0E bit 1 is clear. Every other hit, and a hit on +0x328 while the car is armoured, just plays sound 0xA3 (`func_8010AF10`).
- The buster hits +0x328 from about 730 behind the stopped rear car. A live run (pass 6102, the player at (72, 1762), the car at
  (427, 2400)) took the car from 768 to 678, 588 and 498, three hits in one window. Each hit also takes 90 from the train (2560 to
  2290).
- From about 376 to 604, at the side, the same shots hit the armoured body (+0x320).
- So the rear car needs 9 buster hits, about 3 windows. Its death also raises the threshold to 8. What the train does after that
  was not reached.

**Walker runs (not cleared).** Runs `m1`..`m4` in `build/pc/segroute35/` combined three things: killing the 0x37/0x03 records to
keep the count low, following the point 740 behind the rear car, and firing in its windows. All of them died between passes 6400
and 7200, with no more car hits. The damage comes from walking into the train or the cars, and from 0x03 records closing to within
about 200. The level buster shot misses the 0x03 records at close range; in the test file it hit them at about 600 to 700. The
standing test file kept HP 96 until pass 6800: there the 0x03 records walked into the buster fire.

Open: street 3 is not cleared, and there is no route file. Next:
1. A route that keeps the 0x37/0x03 count at 6 or less. For example, stand still and fire, as in the test file, while the train
   loops.
2. Then reach the point about 730 behind the rear car before its window (the counter at sub +0x4E is above about 40) without
   crossing the track.
3. 9 buster hits on the rear car. Then watch the train (f0C bit 1, `St1d_path_wait_link_fa7_then_advance`) and the front car.

**PC fixes.** None. The hit-timing difference above is a candidate, not yet investigated.

#### Street 3 cleared by inputs (m7-segroute37-r1)

**Route.** `config/pc_play_seg_subcity_street3.press` (861 presses, its own card-1 Continue; release entry `seg_street3`, from the
`seg_street3_card` card). Made live with a local walker (`build/pc/segroute37/live3.py`, not committed) over segroute35's pool probe
(local, reverted), then each pass moment rewritten as its `cd:N+K` moment and replayed.
- **Controls.** The d-pad strafes and walks without turning (yaw stays fixed); L1/R1 turn, faster the longer they are held (R1 for
  12 passes: about 300 units). So the walker turns once and then strafes.
- **Getting behind the train.** From the arrival (512, 5376) south to z 4200, west to x -608, south to about 900 below the rear car,
  then a turn to face north. This passes the train about 1,100 to the side, with no damage.
- **The cars and the train.** The walker holds a point 730..900 behind the target (the rear car behind the front car; then the front
  car behind the train; then the train behind its own motion), faces it, and fires the buster (SQUARE) while the target is open
  (car f0E & 0x18; train f0C bit 1 clear). Rear car down at pass 6552, front car 7440, train 8442 (pool 2 empty at 8544). HP 86 to 82
  through all of it: the small records chase the player only while the train stands, and the train keeps moving between windows.
- **Life (the brief's item 1).** The walkers of segroute35 died to contact with the kind-0x37 records (life 672; 4 to 10 HP a touch,
  several touches a second when pinned against the north wall at z 5343) and to 0x03 records within about 300. The cars drop one small
  record at the start of each open window (where the car stands), so a run that takes many windows grows its count. What kept the
  margin: staying with the moving train, the special weapon (TRIANGLE) on a small record ahead or near (it kills 0x03 records in one
  burst), and hunting only when the count stops the train (count at the threshold: 7, 8 after the rear car, 9 after the front car).
- **The last records.** After the train, four kind-0x37 records were left far off (west side and the south corridor). The walker went
  round the street by waypoints ((-7300,-5300), (-7300,3800), (512,4300), (512,-1000), then (512,-5300), (3000,-5300)) and killed each
  with the special weapon within 1,100. Pool 1 empty at 10824; flags 0x68 and 0x618 at 10830 (st1d `func_801118E0`, as street 2). HP 31.
- **End:** pass 10900, (471, -1, -3912), HP 31, area 2.

**Not walked: the door.** The door is east (x 5120). A walk east at z -492 stops at x 4819, and CIRCLE there facing yaw 3072 does
nothing (no message, no area change, 790 passes). Street 2's door took CIRCLE beyond its outer objects; here the stop is about 300
before them. Next: find the opening (z between -640 and -384 was tried only at -492) or what blocks at x ~4820, then key room 3.

**Release check.** The 4 checkpoints are at 6600 (rear car down), 7500 (both cars down), 8544 (pool 2 empty) and 10830 (flags set).
All entries PASS 168/168 on c6f376998 (`build/pc/release-check/run-4jwqw1qu/`).

**Redux, same card and presses.** DIFFERENT, first at pass 6432 (same to 6426 on x, y, z, yaw, HP, stun and `rand_calls`, sampled
every 6 passes): yaw PC 1176 vs Redux 1208, just after two `R1,4` turn presses (6420, 6426). 745 of 917 lines differ. Redux then
leaves the route (HP 46 at 7500 against the north wall) and reaches game over (gmode 9) by 8544. It looks like the P-S4.4 class (a
press acting one pass apart) and was not investigated. Dumps: `build/pc/segroute37/rx2/` (Redux) and `pc2/` (PC).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

#### Key room 3, the three keys live, and out to stage 8 (m7-segroute38-r1)

**The east door (the brief's item 1).** A local probe (`jev_link.c` state line, reverted) listed the pool `Pool_classE0_records`'s door
objects in street 3: an outer pair (f03 0) at (5120, -640) and (5120, -384) and an inner pair (f03 2) at (5390, -640) and
(5390, -384). Their table is st1d `Subcity_key_door_handlers`:
- **Lock.** An outer object starts in state 1 (`func_801118E0`) with f0E 0xA when flag 0x68 is clear. It counts f0E down to 0, then
  waits until both enemy pools are empty (`Pool_class20_in_use`, `Pool_class40_in_use`). No key, switch or timer is involved.
- **Unlock.** Then the outer object goes to state 3 (effect 0x105, flag 0x68; `Stg_tile_restore_tick` puts the door tile back),
  then state 4, which waits on flag 0x5F. In segroute37's end state (pass 10900) both outer objects were already in state 4.
- **The transfer.** CIRCLE at an inner object binds the player to it (PL_WORK f184). The inner object's `func_801118E0` branch
  then sets flag 0x5F and state 6, and `func_80111C1C` moves the player to the entry's key room.
- **The stand point.** Going east at z -350..-540 passes x 4819. At (5343, -536), facing yaw 3012, CIRCLE gives area 5 at
  (-819, -1, 0). Segroute37's stop at x 4819 (z -492) did not happen here. Going west, the door's sill stops the player at x 5169,
  and a jump clears it.

**Key room 3.** Up the steps to (127, -97, 0), facing yaw 3072, CIRCLE at the chest (256, -97, 0): flag 0x539. The room's own door
is the same kind of inner pair at x -864. CIRCLE there, from (-819, 35) facing yaw 1048, returns to street 3 at (5343, -512).

**The three keys in one chain.** Segroute32's street cards had been saved in key rooms 1 and 2 without opening their chests. Two
short files now open them before the saves:
- `config/pc_play_seg_subcity_key1room.press`, after roofs1: CIRCLE from (0, -97, 141) facing yaw 2048, flag 0x537 by pass 12042.
  The save stays at pass 12240; the key-count message closes at 12210.
- `config/pc_play_seg_subcity_key2room.press`, after street 2: CIRCLE from (0, -97, -157) facing yaw 0, flag 0x538 by 7734. The save
  moves from 7700 to 8000; the message closes at 7902.

Street 2 and street 3 replay unchanged from the new cards (all their release checks pass). So the third chest is now the third key.
st1d `func_80112D3C` sets 0x2B and raises the pending chapter 9 -> 10 at pass 11375 (probe: Game_work +0x53 9 -> 10, and +0x52 is 10
once the player leaves the room). The extra CD reads after the raise move the later `cd:` moments, so the walk out was re-recorded
on the new card.

| File | Leg | End |
|---|---|---|
| `config/pc_play_seg_subcity_key3room.press` (112 presses) | street 3's east door, area 5 (11224), the chest (0x539 at 11350, 0x2B at 11375), back to the street (11722) | pass 11730, (5343, -1, -512), HP 31, chapter 10 |
| `config/pc_play_seg_subcity_street3_out.press` (66 presses) | west at z ~-390 (a wall shuts z -512 at x ~3550), north along x ~600, CIRCLE at street 3's north door from (498, 5567) facing yaw 2068 | stage 8 area 0 at (6784, -1, 768) at 12130; pass 12300, HP 31 |

Street 3's door list (scratchpad 0x50 at run time) has one entry: (512, 0, 5648), angle 2048, flags 3, destination (6784, 768,
angle 3072). That is the stage-8 door the sub-city was entered by. Stage 8 area 0 holds 11 pool-1 records at the arrival.

**Release check.** New entries `seg_key3room` and `seg_street3_out`. The `seg_street2_card` and `seg_street3_card` recipes take the
key-room files (cards `f2a8a311...` and `d1a32525...`; table above). All entries PASS 170/170 on 39a4906f8 (`build/pc/release-check/run-dyac0zgn/`), the cards with the SHA-256 above.

**Redux, same cards and presses** (each card as card 1, the route files with their own Continue, 6-pass samples from 4900):
| Card | Files | First difference | Dumps |
|---|---|---|---|
| `seg_street1_card` | roofs1 + key1room | 5620 (same to 5614): x PC 606 vs Redux 598, z 8934 vs 8933; 1105 of 1224 lines differ | `build/pc/segroute38/rx1/`, `pk1/` |
| new `seg_street2_card` | street 2 + key2room | 5434 (same to 5428): x PC 592 vs Redux 572; 426 of 517 differ | `rx2/`, `pk2/` |
| new `seg_street3_card` | street 3 + key3room + street3_out | 6424 (same to 6418): yaw PC 1136 vs Redux 1128; 981 of 1234 differ | `rx3/`, `pk3/` |

Each split lies inside the earlier street file, at the same place as before (street 1's 5622, street 2's 5436, street 3's 6432 at
the older sampling), so Redux never reaches the new legs. These are the P-S4.4 class (see its row); not investigated.

**Forged steps left (8 -> 11).** The chain's start (`seg_street1_card`: chapter 9, the maingate loadout, flags 0x2A, 0x55, 0x2EB,
0x56), the positions between the streets (each card forges the next street's arrival), and the way from stage 8 back to the Main Gate.
segroute18's `seg18-lv-mg2` route still plays the 10 -> 11 win from its own forged card.

**PC fixes.** None: no PC stop or wrong behaviour was seen.

#### Chapter 10 -> 11: what it asks, and stage 8 toward the Main Gate (m7-segroute41-r1)

**What chapter 10 asks (from the code).** Chapter 10 is current once segroute38's chain has raised the pending chapter (st1d
`func_80112D3C`, 0x2B). st1a picks its per-area handlers by chapter (`func_8010098C`: `D_8012E8DC[chapter][area]`); chapters 8, 9
and 10 share the row `D_8012E854`, so the Main Gate behaves in chapter 10 as in 8 and 9, except that area 0's `MainGate_step_area_00_raise_pending_chapter` acts only
in chapter 8. The one 10 -> 11 writer is the arena win:

| Step | Stage / area | Record / writer | Condition |
| --- | --- | --- | --- |
| Way in | st09 area 1 door 5 (lock 0x0D) -> stage 26 area 0 at (-5120, -1, 2304), north of the shutter | door list `D_8011DAAC[1]` | the shutter opens on flag 0x56 (segroute12/14); 0x56 is on the chain's forged start card |
| Front half | stage 26 areas 0 -> 5 -> 4 -> 3 -> 1 -> 2 | doors 0x8001 / 0x8003 / 0x8002; area 1's key shutters | the keys 0x537..0x539 (flags 0x5A..0x5C at the shutters, segroute15) |
| Intro | area 2's wall object at (479, -817) -> areas 14, 10, 13, 15 | `func_80127AE4` | flag 0x57, scene 0x44 |
| Phase 1 | area 15, the boss | the boss's death sets 0x58 (`foe_combat.c`, actor f04 0x3F); area 15's `MainGate_step_area_15_boss_progress` case 1 | 0x58 set: `func_8001DA8C(0x58)` sets it again (it stays set), scene 0x45 |
| Phase 2 | area 15 again (boss life 16384) | `MainGate_step_area_15_boss_progress` case 2 | 0x6C set: `func_8001DA8C(0x6C)` sets it again (it stays set), `Sound_request_mix_fade(0x10)`, scene 0x46 |
| 10 -> 11 | area 15 | `MainGate_finish_finale_scene` (`D_80130514[2]`) | waits for `Fade_timer == 0`, then `Game_advance_pending_chapter`: pending 11; transfer to stage 27 / area 1 |

`func_8001DA8C` sets a flag (`Sce_flag[n >> 3] |= 0x80 >> (n & 7)`; `src/main/cd_loader.c`); neither case clears one. The phase is chosen by `MainGate_step_area_15_boss_progress` case 0 on each entry to area 15: 0x58 clear -> case 1 (phase 1); 0x58 set and 0x6C clear -> case 2 (phase 2); both set -> nothing (0xFF). So 0x58, set by the boss's first death and kept set, is what sends the next entry to phase 2. (segroute41 review fix: an earlier version said these cases clear the flags.)

segroute18's gdb trace on `_to_ending` saw `FLAGSET 0x6c chapter=10 pending=10`, then the raise to 11.

**Stage 8 toward the Main Gate.** Stage 8 area 0's door list (`D_801127DC[0]`) has door 0 to Downtown. Downtown's door 8 leads to the
underground ruins (st09 area 2). From there st09 area 2's door 1, area 0's door 1 (0x8003) and area 1's door 5 lead to stage 26 at the
arrival above. Every door was taken by inputs except area 1's door 5.

| File | Card | End (PC replay) | Redux, same card |
| --- | --- | --- | --- |
| `config/pc_play_seg_stage8_ruins.press` (764 presses, `cd:N+K`) | `seg_stage8_card` (below) | pass 10088, st09 area 1, (-4552, -1153, 6422), HP 76 | DIFFERENT, first at pass 5106 (same to 5100) |

The walk (doorroute legs; arrivals):
- stage 5 at (-6144, 3584), pass 5330
- st09 area 2 at (6016, 5888), pass 7796
- area 0 at (18048, 6400), pass 8156; the robots there take 18
- area 1 at (-768, 7040), pass 9242
- the west room, pass 9986: CIRCLE at area 1's west local doors 6 and 7, from (-2720, 6400) and (-3744, 6400) facing yaw 1024. The
  room spans x -5600..-4130, z 4640..7650.

Area 1's arrival room is shut at x ~430 and z ~5665. A random explore of the west room (two seeds, 1,800 steps each) found no way on.
It did not reach the lower local doors 8 / 9 (y -1536) or the east doors 10 / 11, so door 5 (9984, 0, 6400) is still open. Next: the
west room's floor (the y -1234 / -1260 dips at its south and east edges look like a stair down), or `stage_collision.py` on a private
snapshot of area 1.

**The card.** `seg_stage8_card` runs `seg_street3_out`'s chain from card 2. It saves at pass 12296 at the chain's real arrival:
stage 8, area 0 (`--save-entry` is the area byte), (6784, -1, 768), yaw 3072. SHA-256
`52a336296adc8ff17bdb7507f3f4575f61e771053fc2b91ab1394351c133b4d2`. It is a tool save, not a save point the game offers there. Its
Continue refills life from 31 to 96, since a load sets life from `life_max`. That refill is a survey prerequisite, like the chain's
forged start.

**Redux.** At pass 5100 the PC has finished CD read 12 (cd=12) and Redux has not (cd=11). The player takes control a pass earlier on
the PC, and its first walking steps differ from 5106 on (x PC 6912 vs Redux 6880). 793 of 1,681 lines differ, and Redux ends in
Downtown. This is a load-phase split of the P-S4.4 kind (a pass early on the PC). It was not investigated.

**Forged steps left (8 -> 11).** Those of segroute38 (the chain's start card and the street arrivals), plus the stage-8 card's life
refill. Not walked yet: st09 area 1 to door 5, and stage 26 from the st09 arrival to the win. `_front2`, `_front3` and `_to_ending`
play those parts from their own forged cards.

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### Into the Main Gate by inputs, and the arena's life gap (m7-segroute43-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_stage8_maingate.press` (4,348 presses, all `cd:N+K`; release entry `seg_stage8_maingate`) | `seg_stage8_card` | Pass 35342, stage 26 / area 2 at (5888, -4480), HP 17 |

**Door 5 is the Main Gate's way out, not the way in.** St09 area 1's door 5 (9984, 0, 6400) sits at the bottom of a ramp corridor
(z 6144..6400). The corridor runs east from x ~512..2048 at y -1153 down to y ~0 at x 6656 and above, and its west end is a solid wall
(x ~430..561) beside the arrival room. Walking east into door 5 from inside the corridor moves the player to stage 26 at (-5120, -1,
2304) with no CIRCLE, and lock 13 does not stop it. These places do not reach the corridor:
- the west room
- the upper level (y -1536)
- the ring room and door 11 from the forest
- the corridors past door 10 (they loop over x -2560..2047, z -5632..5119, door 2 to area 4)

Forty buster shots at the west wall do nothing, and its alcove (x 512..1280, z 5632) is a dead end: CIRCLE there does nothing in all
four facings. So the route goes in the way segroute14 and segroute20 found: st12's door 1 to area 9.

**The route.**
- From stage 8 the route repeats seg_stage8_ruins' legs to st09 area 0. Area 0's door 0 (lock 0x7E1 clear; CIRCLE facing yaw 2048
  from (17152, 5088)) leads to the forest. That forest is stage 0x1B, built from the st03 overlay: `D_8011D542` is 0x1B from
  chapter 7 on.
- Next comes segroute20's chapter-8 path: the forest's door 1, st04, st05 and st19. A breadcrumb route was cut from its trace, and
  each door CIRCLE was snapped to the decoded door list.
- St19's door 2 needs UP+LEFT, then CIRCLE (segroute20 waited about 1,000 passes there). St12's door 1 leads to area 9.
- Areas 9, 8, 7, 6 and 5 are crossed by walk-in doors. Area 5's door 1 leads east to area 4, and area 4 leads to area 3.
- Area 3: a KITE leg under `walk --foe-sel 0x43` (TRIANGLE held, aimed to within 22) kills both turrets (life 640 each) from
  (-2203, -22257) with no life lost. Firing from (-1400, -22272), segroute15's spot, cost 20.
- Door 0 (0x8003) needs CIRCLE facing yaw 1024 at (374, -19135). A CIRCLE at yaw 1892 does nothing.
- Area 1 replays `_front3`'s area-1 presses (from `cd:13+88`) with each CD read index raised by 26. This chain's reads 39 onward are
  that file's 13 onward, and within-stage area changes read nothing. The three key shutters open with CIRCLE + Yes; the keys
  0x537..0x539 were won live on this chain (segroute38). Then come the box's scene, the guard and door 0x8002.

**The life gap.**
- The card's Continue gives 96.
- The chain arrives with 82 at the forest, 79 at area 9, 53 at area 5, 29 at area 3 and 17 at area 2.
- Area 7's and area 5's hits (18 and 24) come while walking. Three other area-5 paths were tried: two died, and one kept 33 but
  did not reach area 4.
- `_front3`'s area-2 presses on this chain match its path for about 1,200 passes. Then one 15-point flyer hit (pass 37010, at
  (-1841, -2827)) and the next one kill the player. Shifting area 2's presses by 2, 6 or 12 passes does not help.
- The arena's known win does not fit the chain's life. On its forged card (96), `config/pc_play_seg_maingate_win.press` drops to 8
  in phase 1 (12 or 16 a hit, passes 9564..10272), and `_phase2_win` ends at 0 (the retained probe: HP 96 at pass 9000, 8 at 10272,
  0 at 12768; HP 0 there is not a death). So the known method's observed full-arena budget is 96: phase 1 costs 88 and phase 2 the
  other 8. About 89 is a phase-1 estimate only; the least life that wins both phases was not measured (no lower-budget replay). The
  chain has 17 before area 2.
- So 10 -> 11 does not land live. Ways forward: arrive with life near the observed 96 (a refill on the way, not traced), or a
  method that takes less damage in the arena; no pre-arena loss figure is established as affordable.

**Ending legs.**
- `_front2`: not used. The chain comes in from area 9 and joins its path at area 5's east door (areas 4 and 3).
- `_front3`: area 3 replaced (turrets by the walker), area 1 replayed exactly, area 2 first differs between 1,200 and 1,668 passes after
  the arrival (passes 36542..37010): the player is drawn off its line before the hit.
- `_to_ending`: not reached.
- No forged card is retired.

**Redux.** Same card, same presses: DIFFERENT, first at pass 5102 (the same to 5096). The first difference is `rand_calls` alone (PC 4, Redux
0). The first difference outside it is at 5108 (x PC 6976 vs Redux 6944, z 648 vs 668). 5,017 of 5,071 state lines differ, and
Redux ends in Downtown (stage 5). This is seg_stage8_ruins' load-phase split (P-S4.4 kind), on the same card. It was not
investigated. Logs: `build/pc/segroute43/pk/` (PC), `rx/` (Redux).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### Life before the arena, and the arena's first phase won live (m7-segroute45-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_stage8_arena.press` (5,193 presses, all `cd:N+K`; release entry `seg_stage8_arena`) | `seg_stage8_card` | Pass 48930, stage 26 / area 15 (the arena), HP 0, the boss's second phase (life 16384) |

**Life sources at chapter 10** (the chain's card, read with `story_card.py`'s helpers; prices from the user's `ROCK_NEO.EXE`).
- Max life 96 (the life item 0x523 owned), damage cut 3 owned (0x53A..0x53C). The Energy Canteen (0x524) is not owned
  (Game_work +0x7C/+0x7D = 0/0).
- The support car (Data's Energy Charge, the save point) is not parked anywhere: Game_work +0x78..+0x7A = 0, 255, 255.
- The Junk Shop (st04 area 1, behind area 0's door 2) sits beside the chain's st04 walk. At chapter 10 its Item list is Life
  Gauge, Energy Canteen, Shield Repair and Defense Shield. The gauge's price comes from the maximum (`D_8008FD3C[0x85 - (0xA0 - max) / 16]`):
  1000 zenny at 96 and 3000 at 112 on the shop's screen, then 5000. Each buy adds 16 to the maximum and refills life to it. The canteen costs 650
  and comes full (3/3; "Refill canteen" answers "It's already full!").
- The chain arrives with 4,900 zenny: two gauges (96 -> 112 -> 128) and the canteen fit, with 250 left.
- On the way: one pickup in area 1 (+8). Roll and the Flutter are not on this route.
- So the most life this chain can bring is 128 plus the canteen's charge (19 -> 64 in the arena, so 45 here).

**The route.**
- Presses 1-996 are seg_stage8_maingate's. The detour into the shop, the purchases and the way out by area 1's door 0 are by hand.
  The talk needs CIRCLE facing yaw 0 at (-32, 304). The menus need CROSS once to finish each line before the choice.
- The shop changes the CD read count (its doors read), the timing and `rand`, so segroute43's open-loop presses drift in st19. From
  st05 the route is walked live again:
  - segroute43's breadcrumbs to area 5, with `--no-fight`. With the hit burst on, the player stops to shoot in area 8 and loses 76.
  - Area 5: south, east along z ~-11000 and north on x ~545 to walk-in door 1 (768, -8960).
  - Area 3: segroute43's turret leg.
  - Area 1: front3's area-1 presses (CD read index +30). They match segroute43's chain until a 0x3D foe beside door 0x8002 pushes the
    player off them. A KITE leg with the beam follows (the foe lives), then the door by hand.
  - Area 2: crumbs from front3's own replay (`build/pc/segroute15/rp3-final`).
- `doorroute`'s CIRCLE leg turns at most 30 presses (about 1,200 yaw units), so a door that needs more turning gets a hand-made
  L1/R1 hold first (L1 held turns about 72 a pass after a short ramp).
- Life on the way:

| Place | HP |
| --- | --- |
| st04 arrival | 82 |
| leaving the shop | 128 |
| Main Gate area 9 | 123 |
| area 5 | 113 |
| area 3 | 77 |
| area 1 | 67 |
| area 2 | 55 |
| the arena | 19 |

  segroute43 had 17 at area 2.

**The arena.**
- START / Special Items / Energy Canteen / Yes takes life from 19 to 64.
- Then L1+R2+TRIANGLE held every 6 passes, as in `_win`: the beam sweeps round with the turn.
- The boss's life goes 10240 -> 0 at pass 46746. The player goes 64 -> 0 (hits of 12 or 16 at 46164, 46248, 46356, 46566, 46668).
- The scene follows (areas 2, 11, 2, 11), and the player is back in area 15 at 48900 for the second phase (boss life 16384).

**The gap (second phase).**
- At HP 0 the second phase's first hit kills: HP -72 at 48984, then GAME OVER. A KITE leg (`near` 1200, `turn` 700, TRIANGLE held)
  starting at 48912 does not avoid it.
- `_phase2_win` won from HP 8: its first hit takes the player to exactly 0, and the KITE leg wins at 0.
- So the chain needs life left after the first phase.
- Twenty runs were tried: the sweep's start delayed 0..8 steps, the turn to the other side, or another sweep from pass 46350
  (no turn, R1, or the d-pad added). All kill the boss at 46740..46800 with HP 0 or die. The hits at 46566 and 46668 always land.
- Arrival HP is not post-canteen HP (segroute45 review fix). The canteen counts in 16s (`Start_choice_refill_life`): a charge too small for the
  shortfall sets life to `(life & 0xF0) + count * 16` and empties it. So with count 3 any arrival HP from 16 to 31 becomes 64; arriving
  with one more HP, or without one 12-point hit, adds no fighting life under this schedule (canteen first, then the same hits).
- Holding that schedule and the five phase-1 hits (64 in all) fixed, arrival must reach at least 32 (13 more than 19): 32 -> 80 after
  the canteen, 16 after the hits. That threshold is derived from the code, conditional on the hits staying the same; a changed route
  and the second-phase win are not verified. The requirement that stands: positive life entering the second phase.
- The big losses on the way are area 5 (36), area 2's flyers (36), area 1 (12) and area 3 (10). Changing any of them changes the arena's
  `rand`, so the first phase must then be checked again.

**Ending legs.** Not joined: the second phase is not won. `_to_ending` still plays from its own forged card. No forged card is retired.

**Redux.** Same card, same presses, to pass 48930: DIFFERENT, first at pass 5106 (the same to 5100): x PC 6912 vs Redux 6880,
z 688 vs 708. 7,267 of 8,155 compared state lines differ, and Redux ends in Downtown (stage 5, HP 90). This is the same
stage 8 load-phase split as segroute43 (P-S4.4 kind), in the presses this file shares with it. It was not investigated.
Logs: `build/pc/segroute45/fc/` (PC), `rx/` (Redux).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### The arena's two phases won live, chapter 11 and the ending by inputs (m7-segroute47-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_stage8_ending.press` (5,629 presses, all `cd:N+K`; release entry `seg_stage8_ending`) | `seg_stage8_card` | Pass 82100, stage 1 (the title), after the arena won (both phases), stage 27, the ending (stage 30) and the epilogue (stage 21) |

**The canteen schedule (from the code).** The canteen (`Start_choice_refill_life`) can be used from the START menu at any time in the fight
(the item's flag 0x524 is all it checks). It counts in 16s: a charge smaller than the shortfall sets life to `(life & 0xF0) + count * 16`
and empties it. A larger one fills life and keeps the rest. Each use wastes `life & 0xF`, so all of its life comes from the units. Life
lost is not nominal damage: a hit that starts at positive life and would end at or below zero clamps to 0 (`Player_hit_react`,
`src/main/actor_actions.c`, the `life > 0` arm); only a later hit starting at 0 goes below zero. So no budget follows from the
observed losses alone:
- canteen first (as chosen): the canteen counts in 16s, so arrival must reach 32 for life after phase 1 with segroute45's phase-1 hits;
- canteen held: with the same phase-1 hits, `19 -> 7 -> 0` (clamped), canteen `0 -> 48`, then `48 -> 32 -> 20 -> 8` is possible by the
  code, and `_phase2_win`'s method won from 8. That schedule is untested (no replay of a use at 0 mid-fight, its timing or hit sequence),
  so it is neither shown nor ruled out.
Used: the canteen on arrival, as before.

**More life on the way (area 2).** The chain lost 36 in area 2 because its own crumbs waited at doors 1 and 2, where the kind-0x1A
flyers hit a player who stands still. `_front3`'s own area-2 presses (CD read index +30) cross with 12 lost. Moving every `cd:62` press
6 passes later crosses with no flyer hit and an energy pickup (55 -> 52 -> 68 -> 56). Later shifts (12..36) stall at door 4, and
earlier ones (-6, -12) are hit down to 19 or 1. A live walk from pass 40400 then reaches the intro wall (CIRCLE facing 3176), and the
intro starts at 40736 with 56.

**The arena.**
- The canteen: 56 -> 96 (as the code says).
- Phase 1: `rand` differs from segroute45's run, so the same sweep is hit more often. 16 variants were tried (L1 or R1 turn, start
  delayed 0..7 decisions). Two won: delay 2 (8 left) and delay 5 (32 left: hits 12, 12, 16, 12, 12). The scene follows and the player
  is back in area 15 at 47790 with 32.
- Phase 2: 8 KITE variants were tried from 32 (`near` 800..2000, `turn` 400..700, TRIANGLE held). With `near` 1500 and `turn` 700
  the boss's life reaches 0. The player goes 32 -> 12 -> 0 (HP 0 is not a death, as in `_phase2_win`). The other seven die with the
  boss at 8448 or more.
- An earlier try with front3's presses unshifted (arrival 43, 80 after the canteen) won phase 1 with 12. Its phase 2 died in all 17
  variants (KITE and the sweep; two hits kill, the boss at 4352 at best), which is why the extra life mattered.

**Chapter 11.** Scene 0x46's areas (13, 12, 15, 13, 12, 14, 15, 16, 2, 16, 2), then stage 27 (st1b) area 1 at pass 57514. The only
transfer there is `MainGate_finish_finale_scene`, after `Game_advance_pending_chapter` raises the pending chapter 10 -> 11 (table in "Chapter 10 -> 11", above). The
stage-27 scene and Roll's question then behave as `_to_ending`'s chapter-11 run (below). The chapter byte itself was not read: the
save generator (`--save-at`) refuses `--card1`, which this chain's Continue needs.

**The ending legs.**
- `_to_ending`: joined. segroute9's stage-27 legs (CIRCLE facing 2303 at (-3400, 466), Roll, first choice) run live from pass 61820.
  Then stage 30 (st1e) at 62932, stage 21 (the epilogue) at 76996, the title (stage 1) at 82090. First difference against its own
  replay (`build/pc/segroute9/final-maingate_to_ending`), aligned on the stage-27 arrival: the same to +4284, different at +4314
  (x -3528 vs -3508, z 121 vs 185), the walk's first presses (P-S9.1 kind). The end matches its end (stage 30 at +5418 vs +5424, the
  title at +24576 vs +24594).
- `_front3`: its area-2 presses are on the chain (6 passes later in area 2's second CD read). First difference against its replay
  (`build/pc/segroute15/rp3-final`), aligned on the area-2 arrival: the same position to +78, different at +84 (z -4544 vs -4480),
  the shift. HP differs from the arrival (55 here, 74 on its forged card).
- `_front2`: not joined. The chain enters area 5 from area 6 (st12's way), and `_front2` comes from st09 through area 0. Its retained
  replay (`build/pc/segroute9/front2`) covers area 0 only, so no first difference was computed.
- Retired: `seg_maingate_ch10_card` with `seg_maingate_to_ending`, and `seg_maingate_ending_card` with `seg_maingate_ending` (forged
  chapter-10 and chapter-11 cards). The chain now plays both of their stretches live from `seg_stage8_card`. Their press files stay as
  evidence. `_front`, `_front2` and the forged arena cards are kept: the chain does not pass their ways in.

**Redux.** Same card, same presses, to pass 83000: DIFFERENT, first at pass 5104 (the same to 5098): x PC 6848 vs Redux 6816, z 728
vs 748, `rand_calls` 18 vs 12. 12,945 of 13,017 compared state lines differ, and Redux ends in Downtown (stage 5, HP 90). This is the
stage 8 load-phase split of segroute43/45 (P-S4.4 kind), in the presses this file shares with them. It was not investigated. Logs:
`build/pc/segroute47/fc/` (PC), `rx/` and `rx.out` (Redux).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### Chapter 9 from the terminal: Uptown's story step, and what keeps sub-city 1 shut (m7-segroute49-r1)

From `seg_ch8_terminal`'s end (stage 26 area 0, north of the shutter, HP 27, pending chapter 9) by inputs toward sub-city 1, in one
file: `config/pc_play_seg_ch9_uptown.press` (1,853 presses, all `cd:N+K`; the terminal file's 1,690 unchanged, then 163; release
entry `seg_ch9_uptown`, start `seg_ch8_card`).

| Pass | Where | How |
| --- | --- | --- |
| 22162 | Main Gate area 0 | R1 held 24 (yaw 1944 -> 3060) before walking: standing still near door 2 draws hits from a source with no HUD bar (two walks lost 16 + 4 and died at HP 27 while turning there) |
| 22320 | st09 area 3 (-512, -1792) | area 0 door 2 at (-768, 2304), angle 3072. This stage load copies the pending chapter: chapter 9 current (`Game_entry_state`; a save at 23150 holds 9 / 9) |
| 22700..22900 | st09 area 3 | its local doors 3 (256, -1280) and 2 (256, -256): CIRCLE facing +z |
| 23010 | st19 area 3 (-3840, -3200) | st09 area 3 door 0 at (256, 1600) |
| 23430 | st19 area 1 (-1280, 0) | st19 door 3 at (-3016, -2752), CIRCLE facing yaw 3072 |
| 23430..27500 | areas 1 and 0 | chapter 9's area-1 handler (st19 `func_80100C6C`) sets flag 0x34 and starts scene 0x41 (no message windows); it ends in area 0 |
| 27640 | st19 area 0 (-3105, -1, -2560), yaw 3072, HP 27 | the file's end |

**What keeps sub-city 1 shut (the exact condition).** St19's door 6 (-512, -48, -3200), angle 2048, to st1d entry 0 is unlocked
(lock slot 6: flags 0x7E0..0x7EF all clear in the save at 23150). The player cannot reach its cell: a closed two-leaf gate stands
across the street at z -3617 (x -2633..-445 walked; frame `build/pc/segroute49/door6-wall.png`), and st1d's street-0 exit puts the
player at (-512, -2, -3456), between the gate and the door (st1d's door table `0x80114858`, entry 0). St19 picks each area's handler
by chapter (`D_80116C20[chapter][area]`; chapter 9's row is `0x80116BF0`). Chapter 9's area 3 (`func_80100D34`) spawns the map
objects 0, 1, 6, 7, 8, 9 when flag 0x52 is set, else 0xA, 0xB, 6 (`Scene_release_spawned_actor`): the gate is in the second set. Flag 0x52 has one
writer, st19 `func_8010720C`, a record's end step after its countdown (sound 0xA4). Chapter 9's area-0 handler (`func_80100B2C`) with
0x34 set calls `Scene_release_spawned_actors` and `Scene_update_paired_slot_flags(0, 1, 0)`, waits for 0x52, then scene 0xD and scene 0x42. Live: about 400 passes
after the scene a HUD record of life 8128 (fm 0x102) comes at the player; at HP 27 the player dies by pass 28350 (GAME OVER, the
title). So the chain is blocked at **flag 0x52: area 0's life-8128 record must be beaten**, with 27 life left from the Main Gate.
- A tool save just before the fight (pass 27600, area 0, 0x34 set, 0x52 clear) refills life on Continue (96), but the fight does not
  start again from it (6,700 passes waited): the record comes from the scene's run-time state, which the save does not hold.
- What would help: more life at the terminal's end (the Main Gate front loses 69 of 96 as walked), the life items before chapter 8
  (below), or a route that reaches st19 with the scene still ahead and a refill in between (the Flutter, a shop; not traced).
- Not done, because of this: the card at sub-city 1, the chain from it through the streets to the title, and the retirement of
  `seg_street1_card` (kept: `seg_street1_big`, `seg_street1_roofs` and `seg_street2_card` start from it).
  (Since m7-segroute54: done. `seg_ch9_subcity1_card` saves this chain's arrival, the street legs start from it, and
  `seg_street1_card` is retired: "Chapter 8 on lane6's chain".)

**The chapter-8 card's forges (for lane6's air battle -> chapter 8).** `seg_ch8_card` = New Game saved at pass 8000, forged to stage
27 / entry 8 / (112, -1, 216), yaw 3072, then `story_card.py --chapter 8 --equipment maingate --set-flag 0x55 --set-flag 0x2EB
--set-flag 0x2A`:

| Forge | What | Earnable before chapter 8? (P22, "Item sources before the uptown boss") |
| --- | --- | --- |
| chapter 8 (current and pending) | st17's 7 -> 8 step | yes: lane6's air battle is that step |
| flag 0x2A | st17 `func_8011A574`'s chapter step | yes, by the same step |
| flags 0x55, 0x2EB | chapter-8 story flags | expected from lane6's route; not traced |
| parts 0x502, 0x505 (flags + 0x80) | buster parts, two slots | shop (960, 340 zenny) or a chest; no message grant found |
| part 0x514 and flag 0x526 (third slot) | buster part and the third slot | Roll's development (`SUPPORT.BIN`, message command 0x9A), or 0x514 from a shop (9,840) |
| flag 0x523 | life gauge item: maximum 80 -> 96 | shop only (item 0x23; 50 zenny at maximum 80) |
| flags 0x53A, 0x53B, 0x53C (damage cut 3/4) | three armour items | shop only (950, 3,600, 12,000) |
| special weapon slot 13 (flag 0x4CD, shl_0d's beam) at 3/3/3/0, energy 0x7FFF, armed | the TRIANGLE beam | Roll's development; its parts and cost not traced |
| zenny | not forged (New Game's) | - |

Which of these the Main Gate route as walked needs is not proved: with the whole maingate preset the route lands (segroute20), and
with the New Game loadout (the preset removed as a whole) the same inputs die in the Main Gate's area 8. No single item was
compared on its own, so the minimum sufficient loadout is open. The cheapest shop set, 0x523 + 0x53A + 0x505 + 0x502, is 2,300 zenny (P22); the chests before chapter 8 are not
decoded.

**Redux.** The same card and file (`--from-pass 5400 --end-pass 27640`, step 30): DIFFERENT, first at pass 8010 (same to 7980), z PC
6616 vs Redux 6584, 559 of 742 state lines differ; the terminal file's own split (P-S4.4's class, segroute20), so the new part is not
compared. Redux ends in st04 (-3616, 3071), HP 96 (`build/pc/segroute49/rx/`, PC side `pc-cmp/`).

Regenerate locally (no card is tracked):

```sh
S=build/pc/segroute49; mkdir -p $S
# the walker: build/pc/segroute20/live2.py with a local TURN act (L1 / R1 until within 60), the routes route3/route8/route9.json;
# the preamble: config/pc_play_seg_ch8_terminal.press plus `pass:22162 R1,24`; then each pass moment rewritten as its cd:N+K moment
# from a replay's pc_game.log (`press N ... down at pass= cd= since=`).
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_ch9_uptown.press --backend pc \
    --card1 build/pc/segroute20/ch8-a8.mcd --cd-timing cpu --end-pass 27640 --from-pass 12000 --step 30 --out $S/rp2
.venv/bin/python tools/pc/doorroute.py decode --ovl extract/us/ovl/st1d.bin --table 0x80114858 --areas 6 > $S/st1d-doors.json
```

### St19's fight won by inputs, and on to sub-city 1 (m7-segroute50-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_ch9_uptown_win.press` (1,869 presses, all `cd:N+K`; release entry `seg_ch9_uptown_win`) | `seg_ch8_card` (forged, as `seg_ch9_uptown`) | pass 29700, st19 area 3, (0, -1, 0), HP 27, flag 0x52 set |
| `config/pc_play_seg_ch9_subcity1.press` (3,087 presses, all `cd:N+K`; release entry `seg_ch9_subcity1`) | `seg_ch8_card` | pass 40100, stage 29 / area 0 (sub-city 1's street, st1d entry 0), (512, -1, 8960), HP 7 |

**Life before the fight** (the chain's card and RAM at pass 27000, gdb).
- Max life 96 (the life item 0x523), damage cut 3: both come from the forged maingate loadout, not from inputs.
- Energy Canteen not owned (Game_work +0x7C/+0x7D = 0/0). Zenny 0 (0x800C1B2C), so the Junk Shop (st04) can sell nothing.
- The support car is not parked anywhere. Game_work +0x78..+0x7A = 0, 27, 1. `func_8002EA50` (case 0x60, selector 0x11) spawns the
  car only when byte +0x78 is nonzero and the halfword at +0x79 equals `Game_stage`. Live check: stage 27 area 1 at (-3281, 1742),
  facing its spawn point (-3456, -1, 1664) from `stage_spawns.py`'s table: no car.
- So no refill was demonstrated from the sources checked (canteen, zenny for the Junk Shop, the support car). Not checked: the
  Flutter's bed, Roll, enemy drops and save-point services, so the best arrival life is unproved (segroute50 review). The chain
  arrives with 27, the terminal leg's remainder (the Main Gate front costs 69 of 96 as walked, segroute20). The win below takes no
  life, so 27 is enough.

**The record.** St19 area 0's chapter-9 record has life 8128 (`foe` on the probe's state line). Its top table is `D_80117B38[f08]`.
Alive is `func_80105818`; dying is `func_80107090` (its step table `D_80117B70`).
- `func_80106CF4` subtracts each hit's damage (`f314 & 0xFFFFFF`) from `f6E` and, below 0, sets f08 = 3.
- The end step `func_8010720C` counts `f35E` down. Then, if the player's life is not negative (`Player_disable_hits_if_alive`), it sets 0x52
  (`func_8001DA8C(0x52)`, sound 0xA4); else it waits again.
- The record's ranged hits do 12 and 15 after cut 3: 27 life survives two and dies on the third.

**The win.** When the record shows (cd 54), press R2 + DOWN twice, 6 passes each (cd:54+5, +11). R2 is the aim state, and DOWN raises
its pitch (about -40). Then hold R2 + TRIANGLE, the special weapon's beam, 6 passes every 6 (cd:54+17 .. +89).
- Life 8128 -> 1856 at pass 28104 -> -64 at 28122. No hit taken; HP 27 to the end.
- At pitch 0 the beam passes under the body, so these all fail: segroute49's KITE, the plain beam, and L1 + R2 + TRIANGLE.

**After the win** (gdb on `st19__func_80100B2C`, area 0's chapter-9 handler). Its step f04 goes 1 -> 2 when 0x52 is set. Step 2
requests fade 0xD and `Sound_request_mix_fade(0x10)`. Step 3 waits for the fade and the sound fade, then starts scene 0x42.
- Unskipped, the scene runs until about pass 32000 (Scene_work +8 steps 1..0x11, then 0xFF) and leaves the player in st19 area 3 at
  (0, 0).
- START at cd:56+666 skips it to the same place by pass ~29180.

**Door 6 from there.**
- Door 6 (-512, -48, -3200) stands in the lot that is area 0's arena: x about -4641..545, z about -4129..-991.
- From area 3's (0, 0), eleven walker runs (`build/pc/segroute50/rA`..`rK`) touched its fence on all four sides; frames at the north
  and south fences show a mesh fence with the arena behind.
- The lot's doors 3, 4 and 5 are inside it, and area 1 (doors 3/4) has no door table of its own. So the only way in from outside is
  st09 area 3's door 0 (256, 1600), which puts the player inside at (-3840, -3200), as in segroute49.
- St09 area 3 is reached from stage 26 area 0 (the Main Gate's door 2) or from st09 area 1's door 5 (unrouted, segroute41, P17).
- The way taken (`config/pc_play_seg_ch9_subcity1.press`, walked live with fighting off, `build/pc/segroute50/rAAL1`):

  | Pass | Place | How | Life |
  | --- | --- | --- | --- |
  | 30254..30668 | st12 area 0 (5632, -3584) | st19 area 3's door 2 (segroute20's legs) | 27 |
  | 34510 | Main Gate area 9 (-768, 20992) | st12's door 1 (0, -320): plain CIRCLE presses facing it do not transfer; UP + CIRCLE held 20 passes does (segroute20's chapter-8 form) | 27 |
  | 34510..37600 | areas 9, 8, 7, 6, 5 to area 0 | segroute20's legs, moved off the wall turrets' lines: z 15350 in area 9, 12800 in area 8, -2050 in area 6 | 27 |
  | 37976 | st09 area 3 (-512, -1792) | area 0's door 2 (-768, 2304): stop at (-946, 2339), L1 held 44 passes, CIRCLE | 7 |
  | 38666 | st19 area 3 (-3840, -3200), inside the lot | st09 area 3's local doors 3 and 2, then door 0 (segroute49's legs) | 7 |
  | 39896 | stage 29 area 0 (512, 8960) | east to (-512, -3296), CIRCLE facing 2048: door 6 | 7 |

- On segroute20's lines the turrets hit at area 9 (-750, 14921), area 8 (-745, 12637) and area 6 (-1147, -2258), 10, 10 and 7.
  With 27 life the chain then dies at door 2. Moving each corridor's line by about 250 units avoids all three.
- At door 2 the walker arrives facing 1024 (Player_work +0x56, gdb). Segroute49 transferred from (-946, 2339) facing 3060. The
  walker's CIRCLE leg turns by R1/L1 in small steps and draws hits while standing; one L1 hold of 44 passes turns far enough.
  The 20 life lost there is the leg's only damage.
- The other way out of area 3 was walked by inputs too: door 0 to st05, st05 -> st04 -> stage 27 area 2 -> area 1 (HP 25,
  `rL`, `rN`, `rR`). It is open, but nothing on it refills this chain (above).

**Redux.** The same card and file (`--from-pass 5400 --end-pass 29700`, step 30) gives DIFFERENT, first at pass 8010 (same to 7980).
- z is PC 6616 vs Redux 6584; 628 of 811 state lines differ.
- This is segroute49's split inside the terminal file's own presses (P-S4.4's class), so the fight is not compared on Redux.
- Redux ends in st04 at (-3616, 3071) with HP 96 (`build/pc/segroute50/rx/`; PC side `pc-cmp/`).
- `config/pc_play_seg_ch9_subcity1.press` to pass 40100: the same first difference (pass 8010; 974 of 1,157 state lines differ),
  Redux again ending in st04 (`rx2/`, PC side `pc-cmp2/`).

**Not reached:** a card at sub-city 1 and the street-1 -> ending legs. `game_run.py --save-at` refuses `--card1`, so this chain
(which starts from a card) cannot save a card at the arrival with the current tools. `seg_street1_card` stays forged and is not
retired: `seg_street1_big`, `seg_street1_roofs` and `seg_street2_card` still start from it. The new file's end is the same arrival
(stage 29 area 0, (512, 8960)) that card forges, with HP 7 against the card's 80.
(m7-segroute54 reached it: the chained generator, `continue_card2.press` plus this file with `skip: 6`, saves the card
`seg_ch9_subcity1_card`, and `seg_street1_card` is retired.)

## P-S54 — sub-city 1 from the card-started chain; chapter 8 on lane6's chain (m7-segroute54-r1)

**Sub-city 1's card (item 1).** `seg_ch9_subcity1_card` uses the chained generator (segroute32's form). It starts from `seg_ch8_card`,
loads that card as card 2 with `config/release_inputs/continue_card2.press`, runs `config/pc_play_seg_ch9_subcity1.press` with
`skip: 6`, and saves at pass 40150 at stage 29 area 0 (512, 8960), HP 7. It has no chapter, flags or loadout of its own.
- `seg_street1_big`, `seg_street1_roofs` and `seg_street2_card` now start from it. The forged `seg_street1_card` is retired.
- All 13 legs to the title pass on it (`seg_street1_big` .. `seg_stage8_ending`).
- Their jev traces equal the forged-card run's at the same game code (run-4twt80pz) on every field both captures sample, `rand_calls`
  included, with equal sample counts (all 13 pairs). They are not byte-identical: the newer observer also samples chapter, pending
  chapter and more flags, which the old capture lacks. The reason: Continue sets life from life_max (96 on this chain), so the HP-7
  arrival is refilled on load.
- No new press file, so no Redux comparison.

**Chapter 8 on lane6's chain (item 2).** `config/pc_play_seg_ch9_heal_subcity1.press` (2,406 presses, cd:N+K moments) is one
file from `seg_ch8_heal_card`'s end: st19 area 3 (-6144, 8192), yaw 3072, HP 80; max life 80, damage cut 3 (card byte 0x1D6 = 3,
restored to player +0x16C; `lake_boat_jump_nolife` keeps the maingate damage cut; the segroute54 brief said "no damage cut": that
was wrong). This file adds no forge, but its start inherits lane6's survey joins: the Lake chapter/loadout/prerequisite recipe and
the forged boss, console and landed-Flutter positions (`seg_clozer_air_join_card` and its ancestors). Release entries are
prefixes of it.

| Entry | Presses | End | HP | Life lost |
|---|---|---|---|---|
| `seg_ch8_heal_terminal` | 956 | pass 14200: st26 area 0 (-1578, 3789), the terminal (0x56) done, through the shutter | 69 | st19 door 2: 1; Main Gate area 5: 10 |
| `seg_ch9_heal_uptown` | 1144 | pass 19690: st19 area 0 (-3105, -2560), scene 0x41 done, chapter 9 | 69 | none |
| `seg_ch9_heal_uptown_win` | 1160 | pass 21430: st19 area 3 (0, 0), the life-8128 record dead (0x52) | 69 | none |
| `seg_ch9_heal_subcity1` | 2406 | pass 30490: stage 29 area 0 (512, 8960) | 7 | Main Gate area 5: 10; area 0 door 2: 52 |

How each leg was made:
- **Terminal.** Walked live with `doorroute.Walker --no-fight`.
  - st12's door 1 needs CIRCLE pressed while UP is held, from (128, -1089). The door cell starts at x 0; the first tries from
    x -19 missed it.
  - The Main Gate's areas 9..5 use segroute50's turret-free lines, with area 6's turn at (768, -2050) tightened to r 60.
  - Area 5's door 0 is approached walking west: chapter 8's area-5 message, one hit.
  - The arrival in area 0 is the same state segroute20 had: (-3712, 4864), yaw 1024, at pass 10788 (old pass 18756). So
    segroute20's area-0 presses are kept unchanged: the terminal, the shutter, then north.
  - segroute20 arrived with 27 life; this chain arrives with 69.
- **Uptown.** segroute49's route plus a TURN to yaw 3072, walked live: area 0 at pass 19652 (old 27490). `rand_calls` differ from
  the old run.
- **The fight.** segroute50's 16 fight presses are unchanged from that same state. It is won with no life lost.
- **Sub-city 1.** segroute50's st19 presses to st12 are kept. From st12 on, grafting the old presses diverged: at old 31200,
  x is 3 here vs 91 there at z -1089, the enemies' `rand` differing, and the player misses door 1. So the rest was walked live:
  st12's door 1, the Main Gate, area 0's door 2, st09, door 6.
  - Area 0's door 2 costs 52 life while turning (L1) under fire at (-1000, 2350).
  - With fighting on (the walker's default), the same route dies there.

First differences of the old files on this chain:
- `config/pc_play_seg_ch8_terminal.press` stops after 31 presses (it was made from the forged card's position).
- Rebased, the old presses follow the old path to pass 13200 (old), then split after a hit.

**`seg_ch8_card`'s maingate forge: not retired (the exact gap).** A card from this chain at sub-city 1 runs the street legs with
max life 80 where the forged chain has 96.
- First difference of `config/pc_play_seg_subcity_street1.press`, sampled every pass: pass 4938, hp 96 vs 80. All else is the same.
- Release `seg_street1_big` then fails at pass 6020 (x -3018, expected -2746). `seg_street1_roofs` and `seg_street2_card` lose
  2/3 of their presses.
- Retiring the forge needs the 13 street-to-title legs re-recorded on max life 80, or a max-life item before chapter 9 on lane6's
  chain (not traced).
- The forged chain stays as is. The new entries stand beside it and end at sub-city 1.
- segroute54's review (finding 3): this early stop was not a completed gap. m7-segroute55 routes the street legs on this chain.

**Redux.** One comparison of the new file: the same card (`seg_ch8_heal_card`'s), `--from-pass 4800 --end-pass 30500`, step 30.
- Result: DIFFERENT, first at pass 7770 (same to 7740).
- At the first difference the player is in st12, approaching door 1 at z -1044: x PC 97 vs Redux 77. 759 of 857 state lines differ.
- Redux misses the door and ends in st12 at (-207, -481), HP 79 (`build/pc/segroute54/rx/`; PC side `pc-cmp/`).
- This is the same class as segroute49/50's split inside walked presses (P-S4.4). It is not fixed here: the PC is not changed.

## P-S55 — the street to the title on lane6's heal chain; seg_ch8_card's forge retired (m7-segroute55-r1)

The heal chain (P-S54) now reaches the title. The forged chapter-8 chain (the maingate recipe) is retired. The chain is not
input-connected end to end: two street joins were forged positions ("Two street joins", below; walked by inputs since
m7-segroute58, P-S58), and it still inherits lane6's
survey joins (P-S54).

**The heal card.** `seg_ch9_heal_subcity1_card` is a `chain: copy` save of `config/pc_play_seg_ch9_heal_subcity1.press` at the
street (stage 29 area 0, (512, 8960)), now with 69 (item 3, below). Max life is 80 and the damage cut is 3, both from lane6's chain. Continue refills life to 80.
(Since m7-pcplay40's Life Gauge on `seg_ch8_heal_card`: 85, max life 96, Continue refills to 96; every HP figure of this
chain's entries up to `seg_heal_stage8_card` is 16 higher, P-S58.)
The forged chain had max life 96. The Jump Booster makes the old routes' stuck-rule jumps land elsewhere, which caused most of the
splits below.

| Entry | Start | Files | End | HP |
|---|---|---|---|---|
| `seg_heal_street1_big`, `seg_heal_street1_roofs` | `seg_ch9_heal_subcity1_card` | `_heal_street1`, `_heal_roofs1` | the four 0x57 records down (7034); the roofs cleared, area 3 at 12420 | 52 |
| `seg_heal_street2_card` (card) | the same | `_heal_roofs1`, `_heal_key1room` | key room 1's chest (0x537 by 12990), card at 13000 | 52 |
| `seg_heal_street3_card` (card) | `seg_heal_street2_card` | segroute32's `_subcity_street2`, `_subcity_key2room` (unchanged) | key room 2's chest (0x538 by 7990), card at 8000 | 36 |
| `seg_heal_stage8_card` (card) | `seg_heal_street3_card` | `_heal_street3`, `_heal_key3room_out` | street 3 cleared (0x68/0x618 at 8664), key room 3 (0x539, 0x2B, pending chapter 10), stage 8 area 0 at 10092 | 50 |
| `seg_heal_stage8_ending` | `seg_heal_stage8_card` | `_heal_stage8_ending` | the title (stage 1) at 80034 | 52 at stage 27 |

**Each leg.** Here, "first difference" means where segroute22..47's own presses split on this chain.
- Street 1 and its roofs: they split at 5660 (the Jump Booster's higher jump) and at 5770 (the old route's knock-back hit).
  Walked again with segroute22/28's walkers.
- Key room 1: segroute38's chest presses, re-timed. The chest message runs from 12788 to 12824.
- Street 2 and key room 2: segroute32's files replay unchanged from the street-2 card (HP 36).
- Street 3: walked again with segroute37's walker from 5400. Both pools are empty at 8664.
- Key room 3 and the way out: walked again with segroute38's waypoint walker.
- Stage 8 to the title (`config/pc_play_seg_heal_stage8_ending.press`, 5,083 presses): segroute47's presses are kept where the
  run is the same and walked again where it differs.
  - Downtown, st09 area 0, st04: two jumps adapted (st04's `cd:26+149` UP+CROSS made UP, `cd:26+293` dropped). With the shop's
    two Life Gauges max life is 112 (the forged chain had 128).
  - St19's door: walking and CIRCLE together failed (hits every ~90 passes knock the player off during the slow turn). It works
    when the player turns first.
  - St12's door 1, then Main Gate areas 9..3: area 5's corridor is walked straight along z -10850, and its two kind-0x43 turrets
    are killed by the beam (KITE under `--foe-sel 0x43`). Area 3's turrets are beamed from (-2203, -22257) with no life lost.
  - Area 1: the old presses (shifted -490) run to `cd:50`. The key shutter is walked to (-38, -2425) and opened with CIRCLE, then
    the old presses `cd:51..60` run. The 0x3D foe is beamed, then door 0x8002 at (-1297, 9935). Area 2 at 36266 with 98 (the old
    run had 55).
  - Area 2: old jumps split here (5 hold variants, all off by 2+ units at 38592 old). So it is walked from crumbs of the old
    trace with its five door CIRCLEs, each door leg doubled. The intro starts at 39644 with 81. Then come segroute47's presses
    from `cd:64`: the canteen, 81 -> 112.
  - Phase 1: segroute47's sweep (WAIT d, then L1 or R1 + R2 + TRIANGLE every 6 passes). 16 variants were tried and 11 won. WAIT 3
    with L1 kept the most life: 112 -> 52.
  - Phase 2: 10 KITE variants (`near` 800..2000, `turn` 400/700, TRIANGLE held). Only `near` 1000, `turn` 700 wins: the boss's
    life is 0 at 46770 with no life lost. The other nine die.
  - Then segroute47's presses from `cd:74`: scene 0x46, stage 27 at 55458 (chapter 11), Roll, stage 30 at 60876, stage 21 at
    74936, the title at 80034.
  - The file keeps `cd:47+506`'s 6-pass hold (the old file's). A 1-pass hold from a sweep gave the same run from 24166 on; Redux
    needs four passes.

**The forge retired.** `seg_ch8_card` (chapter 8, the maingate loadout, flags 42/85/747 forged) and its 18 descendant entries are
removed from the release manifest. They ran from `seg_ch8_terminal` to `seg_stage8_ending`, through `seg_ch9_subcity1_card`.
- The heal chain covers each of those legs without the chapter-8 recipe (no forged chapter, flags or loadout). It keeps two
  street-position forges of its own (below) and inherits lane6's survey joins (P-S54).
- The old press files stay, as history; `seg_heal_street3_card` still uses two of them.
- The older Main Gate survey cards (`seg_maingate_*_card`, also chapter 8) are not on that chain and stay.

**Two street joins (forged positions; retired by m7-segroute58, P-S58).** Two of the heal chain's cards save in a key room and override the saved position to the
next street's arrival (manifest `stage`/`entry`/`pos`, passed to `--save-stage/--save-entry/--save-pos` by
`tools/pc/release_check.py`). `chain: copy` keeps the source card's other bytes; it does not make the transition input-earned.
- `seg_heal_street2_card` saves in key room 1 (area 3) and is forged to street 2's arrival: st1d entry 1, (512, -1, 8960), yaw 0.
- `seg_heal_street3_card` saves in key room 2 (area 4) and is forged to street 3's arrival: st1d entry 2, (512, -1, 5376), yaw 0.
The walks from key room 1 back to street 2 and from key room 2 to street 3 are not routed (the forged chain used the same two
joins as `seg_street2_card` and `seg_street3_card`). Every other leg from `seg_ch9_heal_subcity1_card` to the title is by inputs.

**Life before sub-city 1 (item 3): 7 -> 69.** segroute54's walk lost 73 of 80: 1 at st19 door 2, 10 on the first visit to
Main Gate area 5 (pass 8590 HP 79, 14200 HP 69, in the unchanged prefix), then on the return leg 10 at area 5's door 0 and 52 at
area 0's door 2. Item 3 removes the last two. Both times the player turned slowly toward the door under fire: one turret hit while R1 turned yaw 0 -> 1024 at
(-2767, -10977), and the walker circled near (-1000, 2369) while turning (27670..28210). `config/pc_play_seg_ch9_heal_subcity1.press`
now walks both doors with segroute38's waypoint walker, turning first each time:
- area 5 from pass 25300: yaw 1024, then to (-2767, -10990), CIRCLE: area 0 at 25436 with 69 (old 25614);
- area 0: segroute54's presses moved 176 passes earlier (the Main Gate's areas make no CD request), with door 2 walked again
  (to (-950, 2360), yaw 3464, CIRCLE): st09 area 3 at 27250 with 69;
- from `cd:52` segroute54's presses unchanged: stage 29 area 0 at 29176 with 69.
The loss left before sub-city 1 is 11 (69 of max 80): st19 door 2's 1 and the first visit to Main Gate area 5's 10, both in
the unchanged prefix. The return leg loses nothing. The card (`seg_ch9_heal_subcity1_card`) saves at 29210,
not 30500. The first 1693 presses are unchanged, so lane6's prefix entries (956, 1144, 1160 presses) keep theirs. Continue refills
life to max (80), so every leg after the card replays the same jev traces, byte for byte (release runs `run-2u_s0ojc`,
`run-fgqzw5ef`). No Redux comparison of the changed tail: this file already splits from Redux at 7770 (P-S54), before it.

**Redux.** One comparison per new press file, from the release entry's card, replayed to the entry's end (the ending to pass
25000). PC side is `--step 6`. Dumps are in `build/pc/segroute55/rx/` (`pc-rN`, `rx-rN`).
- r1 `_heal_street1` (`seg_ch9_heal_subcity1_card`, to 7100): DIFFERENT, first at 5622 (same to 5616): x PC 606 vs Redux 598,
  z 8934 vs 8933. 248 of 1183 state lines differ.
- r2 `_heal_roofs1` + `_heal_key1room` (the same card, to 13050): the same first difference, 5622. 1240 of 2175 differ.
- r3 `_heal_street3` + `_heal_key3room_out` (`seg_heal_street3_card`, to 10300): the same to 10236. At 10242 only `rand_calls`
  differs (16948 vs 16944), 1 of 1716 lines, and nothing else differs.
- r4 `_heal_stage8_ending` (`seg_heal_stage8_card`, to 25000): DIFFERENT, first at 5106 (same to 5100), the first step after the
  card's load in stage 8 area 0: x PC 6912 vs Redux 6880, z 688 vs 708. 3278 of 4166 lines differ, and Redux dies in st19 (stage 25)
  by 25000. Sampled every pass (`pc-r4f`, `rx-r4f`), the CD read after the load completes a pass earlier on the PC (CD request 11
  at 5086 vs Redux's 5087; first difference 5087, gmode 2 vs 1). Compared PC pass p with Redux p+1, the two runs are the same from
  5090 to 5702: cd, stage, position, yaw, HP, gmode, msg and `rand_calls`. At PC 5703 (stage 5) x is -3137 vs -3105, one step
  apart. That is a second, press-phase split after the shifted presses.
- r1 and r2 split inside walked presses, before any CD difference (the CD counter first differs at 6834): the class of P-S4.4.
  r4's first split is the CD timing model's one-pass lead after a load (`--cd-timing cpu`, the frozen model; P-S4.4 notes the same
  model). Neither is fixed here: no PC code changed.

## P-S58 — the two street joins by inputs; the heal chain on the Life Gauge card (m7-segroute58-r1)

The two forged street joins of P-S55 are walked. From `seg_clozer_air_join_card` (lane6's survey joins, P-S54) to the title, the
heal chain now has no forged step of its own.

**Key room 1 to street 2** (`config/pc_play_seg_heal_key1room_out.press`, after `_heal_key1room` in `seg_heal_street2_card`).
St1d's street-1 exit lands inside st19's fenced lot, whose only other door (5) leads to st09 area 3, and st09 area 3 leads only
to the Main Gate's area-0 entry room. So the way back to street 2 is the Main Gate's front walked backwards:
- key room 1, street 1, the lot's door 5, st09 area 3's doors 2, 3 and 1;
- Main Gate area 0 through the open shutter cells (flag 0x56) and its south loop to door 0, areas 5 to 9 on segroute50's lines in
  reverse, area 9's door 1 (UP + CIRCLE held);
- st12's door 0 to st19 outside the lot, round the lot to st19's door 0, then st05 north along x 6177 and west to door 7.
Street 2's arrival (st1d area 1, (512, -1, 8960), yaw 0) is reached at pass 19066 with no life lost, and the card saves there at
19260 (no `stage`/`entry`/`pos` override). The pass-12990 chest check is unchanged; 9 new checks follow the route.

**Key room 2 to street 3** (`config/pc_play_seg_heal_key2room_out.press`, after segroute32/38's two files in
`seg_heal_street3_card`): key room 2's door, street 2 north to its exit, st05 west round x -3105 (segroute47's trace reversed)
to door 1, then stage 8's door 6 (6528, 768), facing yaw 1024. Street 3's arrival (st1d area 2, (512, -1, 5376), yaw 0) is reached
at 9618 with no life lost; the card saves at 9870. `seg_heal_stage8_card` and the ending replay with the same facts from both
new cards.

**The Life Gauge card (m7-pcplay40).** `seg_ch8_heal_card` now has max life 96. Every HP fact from `seg_ch8_heal_terminal` to
`seg_heal_stage8_card` is 16 higher (79 -> 95, 69 -> 85, 52 -> 68, 36 -> 52, 50 -> 66); the routes are unchanged. In the ending, the
Junk Shop's second Life Gauge is refused (one is already bought). The route then left the item list shut and was 29 rand calls
short, so st19's recorded walk took another knock-back and missed door 2. `cd:28+571 CROSS` became `cd:28+573 TRIANGLE` (back to the
item list for the old run's window). Max life stays 112. Compared field by field over the 7,331 sampled passes (8800 to 82100,
every 10) of the retained captures `build/pc/release-check/run-nc68wkie/` (before, at 1fa0e6ae7) and `run-ifj6ajkw/` (after, at
b59fddc6b), `seg_heal_stage8_ending.jev`: stage, area, x, y, z, yaw and rand_calls agree at every sampled pass. Three fields differ:
hp at 8800..9220 (the card's +16 until the Junk Shop), msg/txt at 9210..9350 (the refusal dialogue), and flag49, 0 before and 1
after, from 8800 to 80030 (set on lane6's card). flag607 and flag2a exist only in the new capture. So the walk and rand are the
old run's again; the whole state line is not. The release check's acceptance (its facts) is a separate claim: it passes to the
title.

**Life before sub-city 1: still 11 lost** (85 of 96): st19 door 2's 1 and the first Main Gate area-5 visit's 10. Not changed. The
st19 hit (pass 6284) knocks the player from (-2335, 2593), where the walk waits, to (-1739, 2711); every later leg of
`_ch9_heal_subcity1` was grafted from that exact state (segroute20's area-0 presses, segroute50's Uptown fight presses). Avoiding
either hit means walking that file again from st19 on.

**Redux.** One comparison per new press file, from the release entry's card, `--step 6` (dumps in `build/pc/segroute58/rx/`):
- r5 (`seg_heal_street2_card`'s three files, from `seg_ch9_heal_subcity1_card`, to 19300): DIFFERENT, first at 5622, the same
  first difference as P-S55's r1/r2 inside the street-1 presses, before the new file; 2281 of 3216 lines differ, and Redux is at
  stage 0 by 19300.
- r6 (`seg_heal_street3_card`'s three files, from `seg_heal_street2_card`, to 9900): DIFFERENT, first at 5436 (same to 5430),
  x PC 632 vs Redux 612, inside segroute32's street-2 file, before the new file; 743 of 1650 lines differ.
Both split inside walked presses before any new press, the class of P-S4.4. No PC code changed.

## P-S59 — no life lost before sub-city 1 on the heal chain (m7-segroute59-r1)

The 11 life P-S58 left (st19 door 2's 1, the first Main Gate area-5 visit's 10) are both avoided. `seg_ch9_heal_subcity1` now
reaches sub-city 1's street (stage 29 area 0, (512, 8960)) at pass 28130 with HP 96 of 96, and the card saves there at 28164.
Only `config/pc_play_seg_ch9_heal_subcity1.press` changed; ids and end places are kept.

**St19 to door 2** (the kind-0x63 contact). Segroute20's walk stalled at (-2496, 3617) and at (-2335, 2593), jumped, and touched
the actor at 6284 (1 life, knocked back to (-1739, 2711)); every later st19 press was recorded from there. The leg is walked again
from cd:12+513 by segroute38's waypoint walker on segroute58's st19 line reversed: (-5184, 7336), (-3904, 6269), (-3072, 4789),
then segroute58's points to (-938, -5112), and (-2010, -5580) facing 0, UP, CIRCLE. No contact; st19's door 2 opens at pass 6322,
about 700 passes earlier. The first try, straight from (-6144, 8192) to (-4224, 5660), stuck on a wall at (-4608, 6689).

**St12 needs the old phase.** With the CIRCLE at cd:12+1233, st12's recorded walk (segroute54's, cd:13 on) stopped 300 units short
of door 1: the player's steps there land on other points when the area starts on another pass. The CIRCLE was tried 1 to 8
passes later: +2, +3, +4, +7 and +8 reach the Main Gate, +4 (cd:12+1237) ends on the old point (79, -480). The second st12 visit
(st19's door 2 after the fight, cd:45+984) had the same problem and the same fix (+1, +4 and +5 pass; +4 taken, cd:45+988).

**Area 5's door 0** (the kind-0x43 turret shot, 10 life). Segroute54 kept the player between the turrets for about 340 passes
(cd 24's UP/DOWN presses and a slow R1 turn), and a shot landed at 10575 (HP 95 to 85 between 10574 and 10575). Waiting at the door instead takes three shots (-30 by
9905). The door is now taken at once: R1 to yaw 1024, UP+LEFT to (-2767, -10990), CIRCLE at cd:24+44, 50 and 56. Area 0 starts 340 passes earlier inside cd 24, in the old arrival state (-3712, 4864, yaw
1024), so segroute20's area-0 presses (cd:24+474 on) move 340 earlier (a multiple of 4, for the phase above). No CD request
lies between them and the next file request, so later legs need no change.

**State lines.** Compared per CD window with the old run (both from `m7-pcplay40`'s `seg_ch8_heal_card`): every release check
point lands on the old stage, area, x, z and yaw at its mapped pass (old check pass minus about 710, 1050 after area 0), with
HP 96 where it was 85 (95 at the first). rand_calls differ: st19 makes about 70 fewer calls, and the gap grows to about 750 by
the end. Segroute50's 16 Uptown fight presses still win the life-8128 fight (0x52, area 3 (0, 0) at 20284) on that rand.
Positions inside st12 differ by a few units at the end (old (79, -416), new (72, -385) on the second visit); the doors and
every later check are the same.

**Release entries** (ids kept, facts and passes moved): `seg_ch8_heal_terminal` frames 13150, checks 7880 / 9760 / 13150,
press_count 791; `seg_ch9_heal_uptown` 18650, check 18640, press_count 979; `seg_ch9_heal_uptown_win` 20390, check 20380,
press_count 995; `seg_ch9_heal_subcity1` 28164, checks 21404 / 22904 / 24394 / 26214 / 28144; `seg_ch9_heal_subcity1_card`
saves at 28164, frames 28214. HP facts 85 -> 96 (95 -> 96 at 7880).

**Redux.** The same card (`seg_ch8_heal_card` of m7-pcplay40) and file, to pass 28214, step 6: DIFFERENT, first at pass 7050 (the
same to 7044), x PC 97 vs Redux 85, z -980 vs -1012, inside st12's recorded walk (cd 15). 3,529 of 4,702 compared lines differ.
That is the usual PC/Redux split of this chain (segroute54's file first differed at 8010 from 5400), not a new one.

**Release check.** All 251 milestones PASS (run-rgupm372, cd-timing cpu). Its results.json records revision 2df0d90e3: the run tested the new inputs in the working tree before their commit e54a8f884 (the run's retained `seg_ch9_heal_subcity1.press` and `_card.press` bodies, comments left out, equal the committed 2,031-press file). The chain after sub-city 1 (`seg_heal_street1_big` to
`seg_heal_stage8_ending`) passes unchanged on the new card: loading the card refills life, so street 1 starts at 96 on both the
old and the new card, and life at the title is the old run's (80 at 80040).

### Item 2, the life lost after sub-city 1 (tried, not done)

Life lost from sub-city 1 to the title, on the same cards: street 1's big fight 28 (20 at 6082-6090 walking past the dying first
0x57, 8 at 6734), then the ending leg (from `seg_heal_stage8_card`): st19 5 (12328-13466, contacts near door 2), the Main Gate
15 (19846, 20946), the second Main Gate visit 31 (35000-38310), the arena 60 (43900-44250). Two of these were tried.

- **Street 1.** A KITE walker (doorroute, near 700 / far 1600, TRIANGLE, aim 60, backing off 8 steps from a dying record) wins
  the fight with no loss (last kill at 7004). DOWN 3 (cd:15+1133), LEFT 3 (+1145) and a 1-pass R1 (+1155) bring the player to
  (-362, -3813) yaw 3712 at 7040, against the old (-365, -3811) yaw 3712, and roof A then lands on the old point (-292, 2532),
  yaw 3268, and roof A dies at 7670 on both runs. The roofs still fail: rand is about 180 calls off at 7000, and the parts walk
  elsewhere. The old run's rand rate falls by one call a pass near 7800-8000 (a part dying); the new one's does not, and stays
  at 6 calls a pass to 10400 (old: 5 from 8000, 4 from 9400). At roof C (9022), with lock 0, R2 then turns the player to yaw 531 instead of
  holding 920 (P-S28: while a part lives, R2 turns the player to it), and roof C survives. The parts would need hunting live:
  the probe's foe selectors show the three 0x0E roofs and no part record, and segroute28/55's roof walkers (aim-at-point and
  hunt legs) are not in the tree any more.
- **Ending st19.** The new st19 line walks the ending's st19 leg with no contact (HP 112 to door 2, 995 passes earlier). Every
  door delay +0..+8 reaches the Main Gate, but the recorded Main Gate leg (cd 42, about 8,000 passes of turret fights) then
  dies in area 5, 6 or 8 on every delay (rand about 100 calls off). A wait on st19's quiet stretch to restore the old rand
  takes contacts too ((785, -2058) on, 1 life every 120 passes). The Main Gate leg would need walking again.

Neither is in the files; the chain after sub-city 1 is unchanged.

## P-S60 — street 1 and the ending's st19 with no life lost; a live record walker (m7-segroute60-r1)

**The live walker.** `pc_game --jev-recs` ends the Jev state line with ` lk=` (the R2 lock target: `-`, `f<i>` in `D_8009F108`,
`b<i>` in the big-actor pool `Pool_class40_records`) and ` recs=` (every in-use record of both pools, asleep ones too:
pool/index/kind/life/x/y/z/mode/sub/run). `tools/pc/livewalk.py walk` drives the game live from that list (doorroute's walking
legs, plus HUNT, AIMAT, SEQ, TURN and UNTIL) and writes an ordinary press file; `livewalk.py cdfy` rewrites its pass moments as
the cd moments they fired at. The old `--jev-foe-sel` picker skipped asleep parts, which is why segroute59 saw "no part record".

**Street 1** (`seg_heal_street1_big`, `seg_heal_street1_roofs`, ids and end places kept). The fight is segroute59's no-loss KITE
fight (its four 0x57 records leave the pool at 6102, 6432, 6602, 7042; HP 96). The roofs were walked again live from 7044:

- Roof A dies only while a part is the R2 lock target on segroute55's run (the lock raises the beam): there, lk was f8/f7 from
  7590 to A's death at 7668. Here the held beam kills both parts first (7442, 7652) and A then takes nothing at any yaw until
  the pitch is raised by hand: yaw 3080 from (-272, 2545), two R2+DOWN steps, TRIANGLE held: dead at 7738.
- Roof C as segroute28's pitch (four R2+DOWN steps) from (-1039, -2330) yaw 904: dead at 8370.
- Part f9 sleeps at (4862, -1823) and wakes when the player walks east. The beam passes over it within about 1,000 units
  (pitch swept down with R2+UP too), and from segroute55's ledge spot it stands 700 below. It dies to R2+SQUARE at close range
  under the lock (9534).
- Roof B: from the ground (north and south of its block, 2 to 8 pitch steps) nothing hits it. The ledge climb lands on the
  ledge by the start point's z: (2655, -2308) lands at (3033, -354, -2375) (camera to a wall, no hit), (2655, -2243) falls
  back; (2655, -2278) yaw 2976 with segroute55's five UPs (not six) lands on its ledge (2841, -326, -2305). R2 locks B, and B
  takes damage only with TRIANGLE held: R2 / R2+TRIANGLE 6-pass taps (segroute28's sequence) never hurt it. Dead at 10382,
  both pools empty at 10392.
- East to the open door, CIRCLE facing east: area 3 at 10982 (cd:18+379, segroute55: +891). Segroute55's presses after its
  arrival, 512 passes earlier, bring the player to (0, -1, -435) yaw 2048 (the old end place) by 11690.

`config/pc_play_seg_heal_key1room.press` moves its 14 cd:18 moments 512 passes earlier, and the chain (roofs1, key1room,
key1room_out) then replays segroute55/58's walk unchanged, 1,430 passes earlier, with HP 96 instead of 68 at every check. Street 2
is reached at 17636 (was 19066), and `seg_heal_street2_card` saves at 17830 (was 19260; frames 17870).

**The ending's st19 and the Main Gate** (`seg_heal_stage8_ending`). Segroute59's no-contact st19 line arrives at Main Gate
area 9 with 139 fewer rand() calls (14634 against 14773), and the recorded Main Gate leg then dies. rand() is an LCG counted
from the program's start, and Main Gate area 9 calls it 0 times a pass while the player waits, so equal counts at the load give
the old leg back. St12 calls it 3 times a pass while the player stands before its door: the door press (cd:39+762 L1, +768
CIRCLE) 47 or 48 passes later gives 14771 or 14774, and the L1 / CIRCLE gap does not change that. The last walk press
(cd:38+60 LEFT) held 7 passes instead of 6 moves the count by 41 (+3 per pass of delay as before), and with the door press 34
passes later the count is 14773. From cd:42 on, the run is segroute55's 962 passes earlier (new pass P = old pass P+962; passes below are the new run's,
the old run's in brackets): of the 6,742 sampled pairs (every 10, new 13728-81138), the first 4,314 agree in stage, area, x,
y, z, yaw and rand_calls, to new 56858 (old 57820). HP is 112 instead of 107 to area 5's hit, then 102 instead of 97 to
area 5's refill (19320). rand_calls first differ at new 56868 (old 57830; 245412 against 245409) in stage 27, yaw over new
58828-59908 (old 59790-60870), and y once at new 74048 (old 75010; 0 against -1). Stage, area, x and z agree at all 6,742.
The title is at 79078 (was 80040). Its checks move by -962 (st12's at 13510, HP 112); no fact other than HP changed.

**Redux** (subcity-1 card for street 1, segroute59's stage-8 card for the ending; step 6). Street 1 (to 7100): DIFFERENT, first at
5622 (the same to 5616), x PC 606 vs Redux 598, z 8934 vs 8933, inside segroute59's unchanged fight; 248 of 1,183 lines differ. The
roofs file and the chain share those first 7,044 passes, and the Redux pad refuses three short holds of the walked part (cd:15+1133 DOWN 3, +1145 LEFT 3, +1155 R1 1; it needs
four frames), so they were not run again. Raised to 4 passes they move the player from 7020 on and the chain ends at
(2926, -2856) in area 0 instead of street 2, so the walked holds stay. The ending (to 15000): DIFFERENT, first at 5106 (the same to 5100), x 6912 vs 6880, z
688 vs 708, before this task's changed presses (cd 38/39); 1,612 of 2,500 differ. Both are the chain's usual PC/Redux split.

**Life lost now** (heal chain, sub-city 1 to the title): street 1 none (HP 96 at every check to street 2's card), ending st19 none.
Left: Main Gate area 5 10 (18890, refilled at 19320) and area 4 10 (19990), the second Main Gate visit 21 (102 to 81,
34040-37350, the canteen refills it to 112 before the arena), the arena's first phase 60 (112 to 52, 42940-43290). Stage 27
refills to 112 at 56810. The title is reached with the game's own title value (80).

**Item 4, tried (not done).** Area 5's turrets (kind 0x43, at y -454 above (-486, -10875) and (-491, -11149)) were hunted
live from the recorded spot (-1607, -11031) with the beam held: both died (19418, 19802), with HP 22; walked first to the spot
the recorded hit knocks the player to, (-1823, -11174), and beamed under the lock: HP 32 (aim 20) or dead (aim 0, and from
(-1669, -11231)). The recorded KITE leg takes one hit (18884), and its turret damage starts only after that knock-back (18940).
A jump (CROSS 6) put in at cd:42+5140 to +5164, every 2 passes, never avoids it: 5140-5144 and 5158 take the same 10 and reach area
3 with 102 as before; the others lose 30 or more besides, and three die. Area 5 calls rand 0 times a pass once its turrets are dead, and area 4 calls it once a pass. So a no-hit
area 5 and area 4 could take the old rand back by a wait in area 4 before area 3's load (one-call steps), as in st12. That
needs a no-hit fight in both areas first, which was not found in this task.

The arena's first phase (boss b0, kind 0x13, life 10240) is a held L1+R2+TRIANGLE strafe under the lock (cd:69+54 to +486); its
five hits land at 42942, 43026, 43122, 43206, 43290 (12 each, the boss charging or jumping about every 84 passes). That stretch
with R1 instead of L1 kills the boss but loses 76; L1 and R1 in turns, no strafe, or DOWN (back) leaves the boss alive at 43700 (40
to 88 lost). A jump (CROSS 6) put in at cd:69+40 to +100, every 4 passes, never avoids the first hit: from +56 it changes nothing,
and the earlier ones lose more. The phase is kept as recorded.

Area 4's hit (19990): a jump or a 6-pass LEFT / RIGHT / UP / DOWN put in at cd:42+6234 to +6270 is either ignored (the same 10 lost,
rand and the area 3 arrival unchanged) or costs more. The second visit's 8 (37350; the stun starts at 37330): presses from
cd:62+1931 on change nothing (inside the stun). Earlier ones (a jump at +1895, +1905 or +1916, or the +1919 / +1925 walk press turned
another way) avoid it, but rand and the place drift (rand_calls at 38000 from 203686 to 205763 against 205176). The closest, DOWN at
+1919 ((-890, -2748) against (-857, -2729), 97 calls fewer), loses the same 60 in the arena, then leaves the route: it reaches the
stage 7 / stage 1 loop at 47500 and never stage 27. A no-hit second visit needs the rest of stage 26 walked again.

## P-S62 — the heal chain's last losses walked live: Main Gate, the second visit, the arena (m7-segroute62-r1)

**Tools.** `pc_game --jev-recs` now also lists the shot pools after ` shots=` (`Pool_class60_records`, 32 x 0x10C, pool `s`;
`Pool_child_effect_records`, 16 x 0x10C, pool `t`; the same items as `recs=`). `tools/pc/livewalk.py` gained a DODGE leg (a boss's attack
sub-modes: fire, run across its line while it jumps or charges, jump as a hop comes down, per-sub-mode windows), a `dodge` on
HUNT and on walking legs (step across an incoming shot's line, away from it, the other way when a wall stops the step), and
HUNT `spot` (fire only from near a point) and `back` (keep a contact foe beyond a distance).

**What hits, and the walk** (`seg_heal_stage8_ending`, id and end place kept; from cd:42+5143 the leg is new, the presses before
are segroute60's):

| Where | What hits (old run) | The walk now | HP before / after |
|---|---|---|---|
| Main Gate area 5 (18884) | kind-9 shots (pool s) of the two kind-0x43 turrets | LEFT 12, then HUNT [0x43] with the shot dodge: turrets dead at 19264 / 19500 | 112 / 112 |
| area 4 (19984) | a kind-9 shot of its turret | old crumbs, HUNT from (-436, -13345): dead at 20268 | 112 / 112 |
| area 3 (none on the old run) | its turrets' kind-9 shots (the walk's crumbs, without a hunt) | HUNT from the spot (-2245, -22255), dodge to +z; door 0 | 112 / 112 (area 1 at 21554) |
| second visit, area 1 (34040) | contact of the second kind-0x3D foe | old presses to cd:60+640, old crumbs, HUNT [0x3D] back 600: dead at 34088 | 112 / 112 (area 2 at 34252) |
| area 2 (35400-37350) | the kind-26 flyers, from ~350 units (no pool record near) | segroute55's door route (ar2b) live | 112 / 106 (35372, 35414) |
| arena phase 1 (42940-43290, 60) | sub 1 charge (contact), sub 3 an instant hit at +32..+34 passes at any range, sub 5 the hop's landing, sub 6 kind-48 shots | DODGE: R2+TRIANGLE, run across the charge's line from 1500, CROSS as a hop comes down past y -200 | 112 / 88 (40352 sub 3, 40832 sub 5); dead at 40938 |
| arena phase 2 (none on the old run; 88 to 0 on the old presses) | the boss's leap onto the player's spot (sub 3) | DODGE on sub 3 (run across its line, CROSS past y -300), R2+TRIANGLE | 88 / 88; dead at 43458 |

The canteen refills 106 to 112 (39922) and stage 27 88 to 112 (54462). The old presses are kept for area 1 (cd:43..60), the intro
and canteen (cd:64..69), the scenes after phase 1 (cd:70..73) and from cd:74 on (Roll, the ending, the epilogue). Each live
piece was cdfy'd; the joined file replays to its end with the state the walks saw. Phase 1's DODGE parameters came from sweeps
of variants on this run's state (sweep3-7): in sub 3 a jump is always hit, standing still mostly missed.

**Life lost now** from cd:42 to the title: 30 (area 2 6, arena phase 1 24), was 101 (areas 5 and 4 20, the second visit 21,
phase 1 60). The title at 76728 (was 79078), life 80; frames 79750 (the old 3,022 title passes). The Main Gate leg is no longer
on the old rand: everything after cd:42+5143 was walked again or replayed from the new state.

**The Redux hold floor (item 4).** The 4-pass minimum is our probe's own constant (`redux/jev_probe.lua` `MIN_HOLD`,
`redux/frame_probe.lua`, `pressscript.MIN_REDUX_HOLD`; 8c20e3928: "the smoke's pad use is never shorter than four frames"), not a
Redux pad limit. The game reads the pad through the BIOS (`InitPAD`/`StartPAD`, game.c), whose vblank interrupt polls the pads
into the buffer every frame (psx-spx, "Controllers and Memory Cards", the BIOS pad functions); the game reads that buffer once a
pass, so a hold of one pass (two or more vblanks) is seen on hardware, and the PC side is right. With
`jev_play.py replay --min-hold 1` (`MML_JEV_MIN_HOLD`) the probe holds the roofs leg's three short presses for their exact
length on Redux (cd:15+1133 DOWN 3, +1145 LEFT 3, +1155 R1 1: down to up 3, 3 and 1 passes, as on the PC). No press is raised and the walker keeps its holds; PC-made files replay on Redux with `--min-hold 1`.

**Redux comparisons** (`--min-hold 1`). The roofs leg (`seg_heal_street1_roofs`, to 11700): the same to 5616, first different
at 5622 (x PC 606 / Redux 598); the presses fire at the same passes, and 5618-5622 took 10 Redux frames against 9 PC vblanks,
so frame pacing, not the pad. The new ending file, cut to 3,052 presses (cd:0..44; the whole 6,673 is too long for the probe's
one environment string) and run to 25000: the same to 5100, first different at 5106 (x PC 6912 / Redux 6880, z 688 / 708), in
segroute60's unchanged street 1. Redux then goes its own way (the title at 25000, life 80; the PC is in Main Gate with 112), so
Redux never reaches this leg on these presses.

## P-S64 — the heal chain's last two losses walked live; the forge census; a way off the forged Lake start (m7-segroute64-r1)

**Review fix (segroute62 P2).** `livewalk.py`'s `next_leg` now clears each fight's state (`fpos`, the DODGE sub-mode timers, and
the shot history after a fight), so a second DODGE leg entered far from the first one fights its own boss instead of ending at
once (`tests/test_livewalk.py`, two DODGE legs apart). DODGE gained `jumps` {sub: T} (CROSS once, T passes after the boss enters
that sub-mode), `still` {sub: [[from, to]]} (fire with no dodge in that window) and `flee` {sub: [[from, to, R]]} (walk straight
away while nearer than R).

**Area 2 and phase 1 with no life lost** (`seg_heal_stage8_ending`, id and end place kept):

| Where | What hit (segroute62) | The walk now | HP |
|---|---|---|---|
| Main Gate area 2 (35372, 35414) | the kind-26 flyers' shots (pool `s`) | segroute55's door route (`ar2b`) live, with a shot dodge on every leg (kind 26, r 250, hold 6, side 1), picked from 18 variants; cdfy'd from cd:61+90 | 112 / 112; route done at 36164 |
| arena phase 1 (40352 sub 3, 40832 sub 5) | sub 5's landing shock (+34 passes); sub 4's aimed hit (+138..146; a jump does not avoid it) | 12 empty `- 2` steps, then DODGE (boss 19, L1+R2+TRIANGLE 4, `jumps` {5: 28}, a fire window 128..150 in sub 4, r 900, jy -100, evade {1: 1200}), picked from 48 random variants (`r1/v018`); cdfy'd from cd:69+18 | 112 / 112; dead at 40878 |
| arena phase 2 | — | segroute62's presses, 64 passes earlier | 112 / 112 |

The canteen now opens at full life and offers no refill, so its old presses (cd:68+42 .. +332) are replaced by one
`cd:68+42 TRIANGLE,4` that leaves the menu. Replayed to its end (6,788 presses, frames 79686): no life change from the Junk Shop's
Life Gauge (96 -> 112 at 9176) to pass 76662. The title is at 76664, where life reads the title's own 80.

**Forge census** ([README](README.md)): 5 live rows on the chain that reaches the title, plus 1 retired. Rows 1–3, the forged Lake
start (`seg_lake_takeoff_join_card`: chapter 4, three flags, the `lake_boat_jump_nolife` loadout, position and car), belong to no
lane. Rows 4 (lane6's Clozer position join) and 5 (the decomp heal chain's join cards: Continue refills street 3's 52 and
stage 8's 66 to 96) are owned. The stage 29 and stage 8 cards' stage / entry / position overrides are retired: generated without
them, both cards are byte-identical to the release run's.

**The forged Lake start, toward retirement.** Lane3's chain reaches chapter 8 by inputs from New Game (`card-ch8-chained-heal`,
stage 25 area 3 (-6144, 8192), HP 96, as the heal chain's `seg_ch8_heal_card`), with that chain's own upstream forges. Its card
differs from the heal chain's in 501 bytes, among them the special slot (+0x1DA): the Splash Mine (11) in place of the forged
Shining Laser (13). From it:
- `config/pc_play_seg_ch9_heal_subcity1.press` follows the heal run area by area to Uptown's area 0 (pass 18600), then loses
  st19's life-8128 record (kind 65): TRIANGLE fires the mine there, 140 damage, HP 0 at 21120.
- The buster does 90 a hit. A livewalk HUNT (R2+SQUARE 8, fire 1900, aim 60, back 700, a shot dodge on kinds 0/1/2/129, r 700,
  hold 8, side 1), picked from 160 variants, kills it at 22022 with HP 36 left. The old presses from cd:43+666 then reach
  sub-city 1 (stage 29, (512, 8960)) at 30920: `config/pc_play_seg_ch9_chained_subcity1.press`, release entry
  `seg_ch9_chained_subcity1_card` (saved live at 30954).
- From that card the heal chain's street-2 leg loses 32 life in street 1 by 6180 and ends there. Its fights (street 1's four 0x57
  records, the roofs, the key rooms, street 3's train, the Main Gate, the arena) all use the laser, so each one needs walking
  again with the buster before the heal chain can start from lane3's chain.

**Street 1 from the chained card, and its exact stop.** Pool `t` kind 129 is the player's own buster shots, so a shot dodge on
kind 129 dodges nothing hostile. From `seg_ch9_chained_subcity1_card` (chain A's sub-city 1, the Splash Mine, buster levels
7/2/2/1, the springs), scratch livewalk legs with the buster only:
- street 1's four 0x57 records: a HUNT (R2+SQUARE 10, fire 2300, aim 80, back 1100, r 700) kills all four by 8526, HP 88;
- the three parts (kind 2, a wake HUNT, fire 200, r 300) die at 8652, 8946 and 9272 with no loss;
- roof A (near (2560, 2560), the DOWN+R2 / R2+SQUARE pitch pattern of segroute60) dies at 9476, HP 88;
- **roof C (record f0, life 448, at (-4610, -897, -2903)) is never damaged.** The R2 lock takes it only from the raised strip
  at about (-4750..-4470, y -330..-385, z -2330..-1880) and once from the ground near (-4728, -4624). Its nearest point is 830
  to 1,060 away in 3D. Locked shots there leave toward C and are gone at about (-4669, -786, -2637), roughly 290 short of
  it (a shot lives about 10 passes). That holds for continuous fire, single shots 14 or 18 steps apart, and fire at the top
  of a plain, forward or R2 jump (peak y -518..-634). A ring of 24 spots 500 and 800 from C, a 54-point grid
  (x -4800..-1600, z -4600..-1100), segroute60's pitch pattern from three spots, and the mine (TRIANGLE, R2+TRIANGLE) gave
  no damage either. Whether the shot ends on range or on the building's edge is not measured.
- Roof B was not tried: it needs segroute60's ledge climb (CROSS jumps, the springs are on the card).

So the exact condition for retiring rows 1–3 of the census is that roof C be hit from within about 600 of it. No such spot
was found on the street or the raised strip with the buster or the mine. The heal chain kills it with the forged laser.
Without a higher vantage point (roof B's ledge or another roof, untried) or a longer-reach weapon got by inputs, chain A
stops at street 1 with HP 88. No release entry was added for these scratch legs.

**Redux** (black box, `jev_play.py replay --compare`, the new file's first 3,000 presses from the chained card): the same to
pass 7044, first different at 7050 (x PC 97 vs Redux 77, z -1012 vs -948), in chapter 8's opening walk that the file shares
with the heal chain's sub-city 1 file. 3,660 of 4,833 lines differ. Redux acceptance of the Uptown fight is not established.
The ending file's comparison is unchanged: first different at 5106.

## P-S66 — lane3's chain through sub-city 1, stage 8 and the Main Gate to the arena (m7-segroute66-r1)

Every leg starts from the previous leg's live card (`chain: copy`, no stage, entry, position, flag or item written) and goes by
inputs with the chain's own loadout: the Splash Mine (slot 11, no laser), buster levels 7/2/2/1, life max 96, the springs. Each was
made live with `tools/pc/livewalk.py` on `--jev-recs` (local route files in `build/pc/segroute66/`), then `livewalk.py cdfy`
and a replay to its end.

**Roof C** (P-S64's stop; pool f0, kind 14, life 448, at (-4610, -897, -2903)). The building's east face (x about -4190) stops
buster shots up to y -834, and the north face (z about -2637) ends shots fired from the ground. From the raised strip north of
it, at (-4500, -1950) (player y -374), an AIMAT leg (aim 12) with a jump-and-fire cycle (6 still passes, CROSS, SQUARE at the
top of the jump) clears the north face. Five hits of 90; roof C is gone by pass 10046 with no life lost (HP 88). Roof B, from
(2496, -813) with R2 held: gone by 10414, HP 88.

| Entry (start card) | Path | End | HP at the end |
|---|---|---|---|
| `seg_ch9_chained_street2_card` (`seg_ch9_chained_subcity1_card`) | street 1's 0x57 records, the parts and roofs A, C, B; key room 1 (lane6's key1room presses 189 passes earlier in cd 18, then key1room_out unchanged) | street 2 (stage 29 area 1, (512, 8960)) at 17478; saved at 17512 | 88 |
| `seg_ch9_chained_street3_card` (street 2's card) | the north 0x67 killed first from (900, 7600), three 0x57 by HUNT, a DODGE leg on kind 103 (evade sub 2, r 300, no lock) for the rest: all seven dead by 11152; key room 2's chest; out by segroute58's line | street 3 (stage 29 area 2, (512, 5376)) at 13892; saved at 13926 | 39 |
| `seg_ch9_chained_stage8_card` (street 3's card) | segroute37's street-3 walker on the recs line: rear car 6578, front car 10184, the train 11924, the last records by 15714; key room 3 (chapter 9 -> 10 at 16530) | stage 8 (6784, 768) at 17728; saved at 17760 | 11 |
| `seg_ch9_chained_maingate` (stage 8's card; no card of its own) | the heal ending's presses with the Junk Shop menu skipped (CIRCLE and TRIANGLE every 40: nothing bought); Main Gate areas 6..3 by the heal trace's waypoints; area 1's questions on their first answer; the kind-0x57; area 2's three switches | stage 26 area 15, phase 1's start at 37982 (checked at 37140) | 65 |

Each card's Continue sets life from life_max (96), as the census's row 5 records for the heal chain's cards.

**The Main Gate.** Area 5's two kind-0x43 turrets (life 640) land one hit, 96 -> 72. Hunting them first cost more in all 12
variants tried (HP 34..74 at area 3, or death). Area 1 asks two questions (cd 46 and cd 49) whose first answer opens the way.
The walker answered them itself: its message handler pressed RIGHT (the default `sel` 1), and with `sel` 0 its CROSS 4 on every
other 2-pass step was never released. `doorroute.Walker` now gives a question already on the leg's named `sel` a CROSS on every
other tap (`tests/test_doorroute.py`). A leg without `sel` keeps the old taps; the Junk Shop's exit relies on them. Area 2's
approach needs the three switches the heal run pressed: CIRCLE at (-1852, -2832) and (-831, -2689) facing 3056, and at
(453, -817) facing 2048.

**The stop: phase 1** (boss pool b kind 19, life 10240). The heal chain wins it with the laser and the springs at HP 112. On this
chain, 52 DODGE variants (segroute64's leg with the buster, the mine or both; r 900..2100; evade 600..4500; jumps 16..40; hold
2..8; with and without the fire window) all run out of life first. The best (buster, evade 2400, jumps 28, r 1300) leaves the
boss at 2320. The game-over Continue goes back to stage 0, not to the arena. Arriving with area 5's 24 HP would about cover the
gap (7,920 damage for 60 HP in the best run), but no variant of area 5 saved it. The phases after phase 1 (to 76664 on the heal
chain) are not tried. So the chain reaches the arena, not the title, and no heal-chain join card is made redundant.

**Redux** (black box, `jev_play.py replay --backend redux --compare` against each file's cdfy replay, to pass 6000):
all four the same to pass 5040 and first different at 5100, the first sample after each card's Continue. street2: rand_calls
alone (PC 250 vs Redux 240), first other field at 5880 (yaw 3372 vs 3420), 16 of 100 lines differ; street3: rand_calls alone (126 vs
119), then x/z at 5160 (832, 7776 vs 792, 7808), 16 of 100; stage8: z 4768 vs 4832 with rand_calls 54 vs 51, 16 of 100; maingate
(its first 4,000 presses: the 7,003 overflow Redux's environment string): gmode 3 vs 2 and mode 0 vs 11, 12 of 100. Redux
acceptance of these legs' fights is not established.

## P-S68 — life on lane3's chain: the Junk Shop's gauge and canteen; phase 1 won (m7-segroute68-r1)

Lane3's chain from `seg_ch9_chained_stage8_card` (stage 8, 4,600 zenny: card image +0x184 = 460, the zenny counted in tens) now
buys life before the Main Gate and wins the arena's first phase with the buster. Both files are by inputs, with no card,
override or forged flag of their own: `config/pc_play_seg_ch9_chained_maingate.press` (re-recorded, same id and end place:
phase 1's start) and the new `config/pc_play_seg_ch9_chained_phase1.press` (its first 6,957 presses are the maingate file's).

**Life earned.** P-S66's file never bought anything: `doorroute.Walker` answered the shop's first question with its own taps
(RIGHT and DOWN at cd:28+354..502), and the menu closed. The shop is now played by the heal file's menu presses
(cd:28+351..1181), with two CROSS taps dropped so that the second Life Gauge (3000 at max 112; the chain holds 4600 before the
purchases, 3600 after the first gauge, 2950 after the canteen) is refused and the Energy Canteen bought instead:

| Item | Cost | Effect |
|---|---|---|
| Life Gauge | 1000 | life max 96 -> 112, life refilled (9174) |
| Energy Canteen | 650 | full (3/3): +48 when used at life 64 or less |

Two gauges (max 128, no canteen) also fit. The canteen gives 48 life for 650 zenny, the second gauge 16 for 3000, and the
canteen can be used in the fight. The way out of the shop is
408 passes later than in the heal file. At that delay `rand()` has been called as often as on P-S66's run at the shop's door, so
st05 to Main Gate area 6 replays the heal file's presses unchanged, with no life lost.

| Leg | Start | End | HP |
|---|---|---|---|
| Shop to Main Gate area 6 (heal presses, shifted 408) | stage 8 card's Continue (96) | area 6, 18390 | 112 |
| Areas 6 to 3, live on P-S66's waypoint route | 18300 | area 1, 19544 (area 5's turrets: two hits) | 88 |
| Area 1's hunt, live (HUNT fire 1800, back 1500, aim 80, R2+SQUARE 6, shot dodge r 700 hold 8 side -1; 16 passes later); two pick-ups | 31630 | area 2, 32648 | 108 |
| Area 2, live on P-S66's route (the three switches), the arena's scenes | 33646 | area 15, 37274; phase 1's start, 38146 | 108 |
| Phase 1 (`seg_ch9_chained_phase1` only) | 38146 | boss dead; area 15 again at 44950, phase 2's start | 72 |

**Phase 1** (pool b, kind 19, life 10240). A livewalk DODGE leg with the buster: R2+SQUARE 4, evade the charge (sub-mode 1)
from 1200, a jump 32 passes into sub-mode 5, kind-48 shots within 2000 stepped out of. Its new `heal` option
(`{"below": H, "seq": [...]}`, `tests/test_livewalk.py`) plays START, Special Items, the Energy Canteen and Yes once life is below
60 (41658: 48 -> 96). The walker's message taps are held off while those presses play: the START screen's menus are questions
they would otherwise answer. This leg was the best of 126 random variants (98 with the canteen). Seven hits of 12 land: three in
sub-mode 6 (56 to 62 passes in), two in sub-mode 4 (about 140 in) and two in sub-mode 3. Five land before the canteen and two
after. The boss dies with HP 72 left.

**The stop: phase 2** (kind 22, life 16384). Seventy DODGE variants with the buster from HP 72 were tried, with evade, jumps,
flee, hold, home and sequence varied. All die there with the boss's life at 10354 or more (84 variants in all, 14 of them from P-S68's first
phase-1 win at HP 16). Phase 2's sub-mode 2 hits for 16 or 24
while the player is pinned at the arena's edge (z -479). The heal chain wins it with the laser (R2+TRIANGLE; P-S62's sw7 legs).
So the chain reaches phase 2, not the title, and the census still finds no heal-chain join card made redundant.

**Redux** (black box; `jev_play.py replay --backend redux --compare` of the phase-1 file's first 4,000 presses against the PC
replay, to pass 6000): the same to 5040, first different at 5100 (gmode 3 vs 2, mode 0 vs 11), 13 of 100 lines. That is the
first sample after the card's Continue, where P-S66's four files also first differ.

## P-S70 — what wins phase 2: the Shining Laser at 3/3, out of the chain's reach (m7-segroute70-r1)

The heal chain wins phase 2 and lane3's chain does not. This section measures why, and what the chain can do instead.
No press file or milestone is added, so the census does not change.

**Damage per hit** (boss life per hit, from `--jev-recs` state lines, pool b; the slot table `story_card.SLOT_TABLES` gives the levels):

| Route | Weapon | Levels (attack/energy/range/rapid) | Damage | Phase 2 (kind 22, 16384) |
|---|---|---|---|---|
| Heal chain | Shining Laser (slot 13) | 3/3/3 (attack 128, energy unlimited) | 128 a pass while held | won by the laser alone: 16384 at pass 43024, 16128 at 43026, zero at 43396 (370 passes from the first sampled damage to the sampled death, 372 from the full-life sample before it), no buster hits |
| Heal chain | Buster | 7/4/2/3 (parts 0x505, 0x512, 0x514) | 90 a shot | not needed |
| Lane3's chain | Buster | 7/2/2/1 (parts 0x502, 0x505, 0x514) | 90 a shot, 5 a burst | best 10174 left (this task), 10354 (P-S68) |
| Lane3's chain | Splash Mine (slot 11, level 0) | attack 64 | one burst of about 1300 (ticks of 12..302), then empty | 13470 left |
| Lane3's chain + Blast Unit (0x508 for 0x505) | Buster | 7/4/2/1 | 90 a shot, 7 a burst | best 12064 of 24, mean 13905 (same legs without it: 11974, mean 13504) |

**The deciding item: the Shining Laser at attack 3 and energy 3** (flag 0x4CD, special weapon 13). The chain owns none of it:
- Roll develops it free from three finds (development record 10: flags 0x569 from ST10 stage 16, 0x56A from ST09's wall hole, 0x56B
  from an NPC in ST1C, a stage no route visits). The chain has none of the three.
- Developed, it is level 0/0/0/0: attack 12, energy 600, about the buster's rate.
- Upgrades cost 5,000 + 10,000 + 25,000 zenny for attack 3, 5,000 + 10,000 + 20,000 for energy 3 and 2,500 + 6,000 for range 2
  (83,500 for 3/3/2, the highest Roll sells; 75,000 for 3/3; the price table D_8008D8EC in tens. Corrected in m7-segroute74 from
  lane6's m7-pcplay50, which decoded it: this section first read it in hundreds, 750,000). The chain holds 4,600 at stage 8 and 2,950
  after P-S68's gauge and canteen; selling the Omni-Unit Ω (0x514) brings 29,200, about a third of 83,500.
- Owning a special weapon also adds a CD read to each stage load, so every later `cd:` moment would shift.

So steps 2 (buy or dig it) cannot be done on this chain. The Blast Unit (960 zenny, affordable after the canteen) is the cheapest
buster gain; equipped from the START menu at phase 2's start (Buster Parts, slot 2, then RIGHT to it), it does no better on the
same 24 legs.

**Best with the buster.** Phase 2's damage to the player comes from the boss's contact in sub-modes 2 and 4 (8..40) and shots
of kinds 51 and 129 (16..20); the boss takes most damage in sub-mode 5, when it barely hurts. 112 further DODGE legs (this
task's 32 wider ones evade sub-modes 2 and 4 and step out of kind 129 too, then 32 mutations of the two best) all die. Best:
**10174** (DODGE jr 3000, shot [51] r 400, hold 6, R2+SQUARE 4, jy -200, evade {2: 3000, 4: 2500}, home 0,0), from HP 72.
The canteen is spent in phase 1 (P-S68), and the shop's second gauge is not affordable with it.

The chain therefore still stops at phase 2: the best buster trial leaves 10,174 of 16,384, and the demonstrated laser loadout
(three finds plus 75,000 zenny for 3/3, 83,500 for 3/3/2; corrected from 750,000 in m7-segroute74) is not affordable from the measured balance. Only if the survival time and firing chances
stayed those of that best trial would the buster need about 2.6 times its damage (16384 / 6210); the trials do not show that
the laser is the only way to win, nor what other tactics, survival times or healing give. The route to a win stays open.

## P-S72 — the buster's parts and the chain's money for phase 2 (m7-segroute72-r1)

**The buster's levels** (read at run time from the user's own executable; nothing stored). `Buster_levels_rebuild` adds bytes +4..+7 of each
equipped part's row of the parts table (0x8008FE60, row = part flag - 0x500) and caps each level at 7. The buster's slot table
(slot 1 of `Weapon_slot_stat_tables`, row = level) turns each level into a value:

| Level | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Attack (damage a shot) | 24 | 32 | 40 | 48 | 56 | 64 | 72 | **90** |
| Energy (shots a burst) | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 18 |
| Range | 18 | 22 | 26 | 32 | 38 | 44 | 40 | 48 |
| Rapid (column 3) | 4 | 3 | 2 | 1 | 0 | 0 | 0 | 0 |

The chain equips Laser 0x502 (attack +4), Power Raiser Ω 0x505 (+3) and Omni-Unit Ω 0x514 (+2/+2/+2/+1): 9/2/2/1, capped
**7/2/2/1**. Attack 7 is the cap and 90 a shot is the highest, so **no part raises the buster's damage a shot**. Parts change
only energy (shots before the gauge empties), range and rapid.

**Parts, prices and where sold** (rows of the parts table that matter here; prices from `D_8008FD3C`, zenny). The Junk Shop's
Parts list at this point is the seven P-S70 read off its screen; it sells no rapid part.

| Part | Levels added (atk/en/rng/rapid) | Price | Where |
|---|---|---|---|
| 0x500 Blaster Unit Ω | 2/3/0/0 | 22,400 | Junk Shop |
| 0x501 Sniper Unit Ω | 0/2/3/0 | 14,800 | Junk Shop |
| 0x503 Sniper Range | 0/0/4/0 | 7,800 | Junk Shop |
| 0x504 Turbo Battery | 0/4/0/0 | 7,200 | Junk Shop |
| 0x506 Range Booster Ω | 0/0/3/0 | 2,400 | Junk Shop |
| 0x507 Turbo Charger Ω | 0/3/0/0 | 2,200 | Junk Shop |
| 0x508 Blast Unit | 1/2/0/0 | 960 | Junk Shop |
| 0x512 | 2/2/0/2 | 76,000 | not sold here (the heal chain's forged part) |
| 0x517 | 0/0/0/2 | 21,200 | not sold here |
| 0x51F | 0/0/0/1 | 960 | not sold here |
| 0x514 Omni-Unit Ω (owned) | 2/2/2/1 | 98,400 (sells for 24,600) | Roll's development (owned) |

**Measured in phase 2 (PC, from a card).** Each part is owned by a survey card (`story_card.py --set-flag 0x5XX` on the stage-8
chained card; the card is a measurement, not a route), replayed through the committed phase-1 file and equipped from the START menu
at phase 2's start (Buster Parts; the forged part is the list's fourth entry: DOWN, RIGHT). Slot 3 (Omni-Unit Ω) is replaced, which
keeps attack 7; `s2` replaces slot 2 (Power Raiser Ω). The fight is P-S70's DODGE legs from pass 45400. Every hit is 90.

| Loadout | Levels | Legs | Damage while alive, mean (best) | Passes alive, mean (max) | Damage a 1000 passes alive, mean | Sub-mode 5 rate (one leg, v004) |
|---|---|---|---|---|---|---|
| Chain (control, the menu played) | 7/2/2/1 | 8 (c3's best 8) | 1,766 (3,060) | 1,308 (1,836) | 1,335 | 4.3 a pass |
| Turbo Charger Ω 0x507 in slot 3 (2,200z, sold) | 7/3/0/0 | 8 | 2,149 (4,590) | 1,317 (2,604) | 1,681 | 6.2 |
| 0x512 in slot 2 (the heal chain's buster) | 7/4/2/3 | 8 | 3,139 (4,950) | 1,701 (2,838) | 1,991 | 6.3 |
| Turbo Battery 0x504 / Blaster Unit Ω 0x500 / 0x512 / 0x517 in slot 3 | 7/4/0/0, 7/3/0/0, 7/2/0/2, 7/0/0/2 | 1 each (v004) | 1,260 .. 1,440 | 936 | 1,346 .. 1,538 | 5.7 (0x517) |
| 0x51F in slot 3 | 7/0/0/1 | 1 (v004) | 1,350 | 1,614 | 836 | – |
| Blast Unit 0x508 in slot 2 (P-S70) | 7/4/2/1 | 24 | mean boss 13,905 (best 12,064) | – | – |

All 32 new legs die. **The live interval** (m7-segroute72 review): from the leg's first pass to the first state line with HP below 0 (the
killing hit; HP 0 is still alive, `Player_hit_react` clamps the first hit that reaches it), and the damage the boss took up to the last
line before it (hits that land after the death are left out: 22 on the 0x512 legs, 11 on the Charger's). On v004, 0x504, 0x500, 0x512 and
0x517 reach HP 0 at 45976 and die at 46336 (936 passes); 0x51F reaches HP 0 at 46396 and dies at 47014 (1,614): survival differs with the
loadout too, so no single cause is shown. P-S72 first counted to the run's last line (46822, after the death); the rates above replace
those. More energy or rapid raises the rate by about a quarter (sold Turbo Charger, 1,681 against 1,335) to a half (unsold 7/4/2/3, 1,991). The heal
chain's buster alone, on these legs, leaves the boss at 11,434 or more.

**Zenny on the chained route** (PC; image +0x184 of each leg's card, regenerated from `card-ch8-chained-heal` with the committed
files; the Main Gate rows from m7-segroute74's state-line field `zenny=` on a replay of `seg_ch9_chained_phase1`'s file from the
stage-8 card, every 10 passes, which reaches phase 2's start at HP 72. P-S72's five cards saved inside a replay were not evidence:
that replay left the route at pass 20384, m7-segroute72 review):

| Leg | Zenny at its end | Earned |
|---|---|---|
| `card-ch8-chained-heal` (start) | 2,850 | – |
| `seg_ch9_chained_subcity1_card` | 2,850 | 0 |
| `seg_ch9_chained_street2_card` | 2,950 | +100 |
| `seg_ch9_chained_street3_card` | 2,950 | 0 |
| `seg_ch9_chained_stage8_card` | 4,600 | +1,650 |
| `seg_ch9_chained_maingate`: the shop (gauge 1,000 at 9180, canteen 650 at 9510) | 2,950 | -1,650 |
| `seg_ch9_chained_maingate`: area 1's pick-ups (32040, 32060, 32080: +250, +500, +500) to phase 1's start | 4,200 | +1,250 |
| `seg_ch9_chained_phase1` to phase 2's start (45000) | 4,200 | 0 |

The life gauge's price follows the maximum (`Moji_cmd_B8_answer_list_build`: the halfwords before `D_8008FE40`): 500 at 80,
1,000 at 96, 3,000 at 112, 5,000 at 128, 10,000 at 144 and above. The cheapest way to more firepower is the Turbo Charger Ω
(2,200z), affordable at stage 8 together with the gauge and canteen that win phase 1 (P-S68): 4,600 - 1,000 - 650 = 2,950, and 750
are left after it (m7-segroute72 review; P-S74 buys it). The largest sum the chain
can raise is 29,200 at stage 8 by selling the Omni-Unit Ω: enough for the Turbo Battery (7,200) in its slot (7/4/0/0), the four
gauges (1,000 + 3,000 + 5,000 + 10,000; maximum 160) and the canteen (26,850 in all). No leg was re-recorded here; P-S74 does. On the measured legs the best
buyable part gives about 1.26 times the damage rate (1,681 / 1,335), and that plan also drops the rapid and range the Omni-Unit gives.

**The gap.** Phase 2 needs 16,384 at 90 a shot: 183 hits. The best leg landed 69 (6,210, P-S70) before death: from 44960, HP 0 at
47360 and the killing hit at 47648 (2,688 passes alive, 2.31 a pass), losing 72 HP. At those rates a kill needs about 7,100 passes alive: at that leg's 72 HP in 2,688 passes, about 190 HP at phase 2's start (the chain has 72;
with all the gauges above and the canteen kept for phase 2, about 124 if phase 1 costs what it does now), or about 2.6 times the
damage with the same survival (16384 / 6210). Both figures hold only for that leg's tactic and survival. The buyable parts give about
1.26 times the rate (mean, live interval), the unsold 7/4/2/3 buster about 1.5 times. The game offers the
rest only outside this chain's money: rapid parts are not sold at the Junk Shop now (0x512 76,000, 0x517 21,200), and the Shining
Laser at 3/3 needs three finds and 75,000z (83,500z at 3/3/2; P-S70, corrected in P-S74). The chain earns 1,750z from chapter 8's card to the shop, and 1,250z more in the Main Gate's area 1, after the shop. So the chain
still stops at phase 2; no file, milestone or census row changes.

## P-S74 — survival in phase 2: the shockwave jump, life, the Charger bought by inputs (m7-segroute74-r1)

The chain's phase 2 (kind 22, life 16,384) measured option by option, 8+ DODGE legs each (`livewalk.py`, P-S70's eight leg
settings unless said), from the chained phase-1 file's end (pass 44960, HP 72 of 112) or, after a START-menu change, from 45400.
"Damage" is the boss's lost life from the first state line to the last one with HP 0 or more, and "best boss life" is the boss's
life on that same line; "alive" is that live interval (P-S72's review fix). Shots already in flight can land after the death
(90..180 more); they are not counted (m7-segroute74 review F2, every row recomputed by m7-segroute76).
Survey cards are forged (scratch only, never a route): `m112` / `m128` are the stage-8 card with life max 112 / 128 and 2,000 /
4,000 more zenny, so the shop's own presses buy one gauge more (phase 2 at max 128 / 144).

**Damage cut (0x53A).** The chain already owns 0x53A..0x53C with setting 4 on (image +0x1D6 = 3: each hit loses `damage * 3 >> 2`,
so a quarter lands; P-S4.1's recipe, carried by lane3's card). With it off (`cut0`) the route dies before the arena, in areas
4 and 5 (112, 80, 40, 8, dead). In the arena it can be taken off (START, Special Items, the fifth cell, CROSS, "Remove Flak
Jacket?" Yes; m7-segroute76, from 45520): 16 legs without it do a mean 349 (alive 457 passes), and a phase-2 hit costs 64..160
(mostly 72) against 4..64 (mostly 16..24) with it.

**Where the life goes.** Without a jump, 170 phase-2 hits in 24 legs (ctl, m112, m128) cost 3,648 life: sub-mode 4 (the boss's
landing: a ring of kind-50 shots at y -2 spreads from it and hits 42..60 passes after the sub-mode starts, at 600..1,800 from the
boss) 89 hits, 2,084 life; sub-mode 2 (the charge, hitting 42..48 passes in) 38 hits, 728; sub-mode 3 37, 676; the rest 160.
A jump N passes into sub-mode 4 (livewalk's existing `jumps` option) clears the ring:

| Legs (8 each, HP 72, from 44960) | Mean damage | Best | Alive (mean) | Best boss life |
| --- | --- | --- | --- | --- |
| P-S70's legs, no jump (ctl) | 3,735 | 6,210 | 1,820 | 10,174 |
| jump at 28 | 3,836 | 9,090 | 2,897 | 7,294 |
| jump at 32 (j32) | 6,244 | 9,630 | 3,338 | 6,754 |
| jump at 36 | 6,244 | 9,630 | 3,338 | 6,754 |
| jump at 40 | 4,635 | 6,300 | 2,735 | 10,084 |
| j32 plus a jump 30 / 36 / 42 into the charge | 4,241 / 4,522 / 4,635 | 6,570 / 9,180 / 7,470 | – | 9,814 / 7,204 / 8,914 |

With j32, sub-mode 4 lands 3 hits (52 life) in 8 legs; the charge (sub-mode 2) is then the main cost and a jump does not clear it.

**Life gained per gauge.** A gauge adds 16 to the maximum and refills (item 0x23). With j32: the chain (HP 72, via a no-op START
menu, from 45400) mean 5,670, best boss 7,024; `m112` (HP 88) mean 6,592, best 6,304; `m128` (HP 104) mean 7,099, best 6,034.
Without the jump: ctl 3,735 / m112 3,814 / m128 4,061 (best 10,174 / 10,174 / 8,734). About 35 to 45 damage per extra HP in the
mean; no leg won.

**Canteen.** 650z, 3 units of 16 (48), full when bought; the shop's "Refill canteen" is its only refill (with a full canteen it
answers "It's already full!"; its price on an empty canteen is not measured). The +1 capacity item 0x525 (Extra Pack, 400z) is
listed only once the canteen is owned (m7-segroute76: after the canteen it is the list's second row, then 4 of 4). The chain spends the canteen in phase 1 (P-S68), so phase 2 starts at 0 of 3.

**Special Items 0x540..0x543** (1,000 / 3,000 / 5,000 / 10,000). From the code (`start_menu.c` case 4), each is used once from
the START screen: 0x543 makes `D_800BBD94` 900, and while it is above 0 `Player_hit_react` takes no life (900 passes without
damage); 0x541 re-reads the special weapon's slot (`func_80037594`); 0x542 sets `D_800BBD96` (1,800), read only by an enemy
tracking check that st1a does not call; 0x540 clears `Hud_life_gauge_close_inhibit`. Not measured in phase 2: a card owning one shortens the shop's
list, so the shop's presses drift and the route dies in the Main Gate. After the gauge and canteen (2,950) only 0x540 (1,000) is
affordable; the other three are not (correction: this file said none).

**Mines.** The Splash Mine (the chain's special weapon, TRIANGLE) alternated with the buster: mean 1,718, best 3,342 (no jump),
against 3,735 / 6,210 for the buster alone. A mine hit takes about 12 of the boss's life, a buster hit 90 (m7-segroute76); the
weapon energy is not on this branch's state line, so its use per mine is not measured. Mines alone are lower still (P-S70).

**The parts.** Rows +4..+7 of the part table (0x8008FE60) are attack / energy / range / rapid. The Omni-Unit Ω (0x514) is 2/2/2/1,
the Turbo Charger Ω (0x507) 0/3/0/0, and attack is capped at 7, which 0x502 (4) and 0x505 (3) already make. Swapping the Omni-Unit
for the Charger by the START menu (segroute72's `pre_s3`) with j32: mean 4,039, best boss 9,364 (8 legs); with life max 144,
4,612 / 8,194 (live endpoint; unchanged). The swap is no better, so selling the Omni-Unit (24,600) costs no attack. Its range and rapid fire are lost,
though, and every Main Gate leg was walked with them.

**The best affordable loadout, bought by inputs.** Without a sale the chain holds 4,600 at the shop. It buys the Life Gauge
(1,000), the Energy Canteen (650) and now the Turbo Charger Ω (2,200, Buy / Parts, the sixth row, Yes), keeping 750
(review F1 of m7-segroute72). `seg_ch9_chained_maingate` and `seg_ch9_chained_phase1` are re-recorded with the same ids and end
places. The shop's dialogs stop `rand()`, and the parts list adds 110 stopped passes. So the presses from `cd:28+573` move 108
passes earlier (a dialog ends at the next press). The door is then passed at 10502 with `rand()` called 12,561 times, as before.
From pass 10470 to 45000, all 3,454 state lines (step 10) match segroute68's file except the zenny (this file said 4,500: that
is the whole capture). The 750 zenny, life max 112 and canteen 3/3 at 10600 were measured with state-line fields that were then
reverted (m7-segroute74 review F4: a branchclash CONFLICT in `src/pc/game/jev_link.c` with lane6); the 10600 check keeps only
its place facts. The Charger stays unequipped. Equipped for phase 2 in place of the Omni-Unit, its 15 legs are worse (best boss
life 7,114); the same file without the swap gives 5,494 on the best leg (below).

A sale loadout (29,200: gauges to 160 for 19,000, or to 144 plus 0x543 for 10,000, with the canteen and the Charger) would need the
whole Main Gate walked again without the Omni-Unit's range and rapid fire. On the forged survey, life max 144 gives a best of
6,034, and swapping the Charger in loses. That was not done here (m7-segroute76 measured it: P-S76).

**Phase 2 on the chain.** 64 random DODGE variants (the eight settings' value sets, a jump 31..34 into sub-mode 4; seed 7474)
from the chain's HP 72: mean damage 3,433, median 2,745. The best leg, w62, does 10,890: the boss's life is 5,494, alive 5,256
passes (DODGE jr 1500, shot [51, 129, 50] r 400, hold 6, R2+SQUARE 6, jy -200, evade {2: 3000, 4: 2500}, jumps {4: 33}, home 0,
1200). The re-recorded file reproduces it exactly. No leg won.

**The gap.** The best leg on the chain leaves 5,494 of 16,384: it needs 1.50 times its damage. The j32 jump took the best from
10,174 (P-S70/72) to 5,494, so the remaining cost is the charge (sub-mode 2) and sub-mode 3's contact. The Shining Laser that wins
(P-S70) costs 75,000z at 3/3 (83,500 at 3/3/2, lane6's m7-pcplay50; this file said 750,000 before) plus three finds. Its
places: 0x569 at the kids' base (stage 10, after Jim takes the Comic Book 0x555), 0x56A in stage 9 area 8's hole on the raised
walkway, 0x56B from the museum visitor (flag 0x2F). This chain's files from the stage-8 card visit stage 8 area 0, stage 9
areas 2 and 0, then stages 27, 4, 25, 18 and 26. They do not reach the kids' base or stage 9 area 8. They pass stage 8 area 0
(the museum's door) without entering, so the museum is not reached either. The chain still stops at phase 2: no milestone or
census row is added.

## P-S76 — phase 2 by tactics: per sub-mode costs, a still sub-mode 5, a hill climb; the sale loadout measured (m7-segroute76-r1)

Phase 2 (kind 22, life 16,384) on the chain, from the chained phase-1 file's end (pass 44960, HP 72 of 112), with P-S74's live
endpoint (damage and boss life on the last state line with HP 0 or more). Legs are `livewalk.py` DODGE walks; one variant per
tweak is noise (the fight is chaotic), so each tactic is a population of legs over P-S74's random variants (`w00`..`w63`, seed
7474), compared leg for leg with the same variant without it ("paired").

**Where the life goes, per sub-mode** (the boss record's sub-mode; 64 legs each; entries / passes / hits taken / life lost /
boss damage per 1,000 passes):

| Sub-mode | P-S74's 64 legs (jump into 4) | `s5win23` (below), 64 legs | after the hill climb (`h2`, 48 legs) |
| --- | --- | --- | --- |
| 0 (start) | 64 / 1,536 / 0 / 0 / 7,500 | 64 / 1,536 / 0 / 0 / 7,500 | 48 / 1,152 / 0 / 0 / 7,500 |
| 1 | 180 / 1,080 / 1 / 32 / 1,917 | 245 / 1,464 / 1 / 16 / 1,844 | 303 / 1,818 / 2 / 32 / 1,832 |
| 2 (the charge) | 299 / 29,406 / 78 / 1,748 / 667 | 380 / 35,598 / 102 / 2,108 / 796 | 477 / 45,402 / 40 / 868 / 613 |
| 3 | 366 / 49,716 / 76 / 1,672 / 425 | 441 / 61,770 / 78 / 1,460 / 427 | 529 / 76,734 / 46 / 1,000 / 353 |
| 4 (the landing ring) | 294 / 29,298 / 39 / 764 / 722 | 348 / 34,908 / 38 / 832 / 614 | 398 / 40,578 / 27 / 512 / 1,309 |
| 5 | 283 / 23,604 / 18 / 360 / 6,028 | 348 / 29,112 / 3 / 28 / 6,548 | 441 / 37,110 / 0 / 0 / 6,684 |
| 6 (below half life) | 4 / 486 / 3 / 32 / – | 7 / 1,152 / 11 / 164 / 3,984 | 31 / 5,940 / 65 / 1,044 / 3,591 |

Hits land in sub-mode 2 at 36..48 passes after it starts (600..800 from the boss: the charge), in 3 at 24..48 (200..400: contact),
in 4 at 48..60 (the ring, which the jump mostly clears), in 5 only within 400 of the boss. Sub-mode 5 follows 2 or 3, never 4; it
lasts 84..90 passes and is where the buster connects: about 6,000 boss damage per 1,000 passes against 350..800 elsewhere (a
buster hit is 90). One window yields 180..810, mean about 505. Sub-mode 6 starts once the boss is below about 8,100 (6,574..8,104
over 26 legs that reached it: half of 16,384) and is the costliest mode per pass that the best legs reach.

**Tactics** (16 legs each on `w00`..`w15`, mean damage; the variants' own mean 4,196):

| Tactic (DODGE option) | Mean |
| --- | --- |
| stand still through sub-mode 5's first 60 passes (`still {5: [[0, 60]]}`, `s5`) | 4,427 |
| fire only in sub-mode 2's passes 30..50 and 3's 22..48 (`windows`, `win23`) | 4,404 |
| both (`s5win23`) | 4,764 |
| a jump 28 / 34 passes into sub-mode 3 | 2,925 / 2,413 |
| evade in sub-mode 3 (`evade {3: 3000}`) | 4,196 |
| flee in sub-mode 2 | 2,475 |
| sub-mode 6: still / evade / jumps / windows / flee (8 top legs each, paired) | +22 / -731 / +11 / +67 / -270 |

`s5win23` on all 64 variants: mean 4,462 against 3,433, median 3,465 against 2,745, paired +1,029 ± 281 (40 better, 19 worse).
Standing still in sub-mode 5 removes its hits (18 → 3) and keeps the buster on the boss; the windows cut the charge's misses.

**Search.** A hill climb on boss life from the best `s5win23` legs (a scratch script: one or two settings mutated per child, six children
per parent, eight parents per round; rounds `h1`..`h4`):

| Round | Legs | Mean damage | Median | Best damage | Best boss life |
| --- | --- | --- | --- | --- | --- |
| `h1` (from `s5win23`'s top 8) | 48 | 7,011 | 8,055 | 11,340 | 5,044 |
| `h2` | 48 | 8,111 | 9,540 | 11,340 | 5,044 |
| `h3` (h2's top 8 with each sub-mode-6 option) | 40 | 9,911 | 10,125 | 11,880 | 4,504 |
| `h4` | 48 | 7,789 | 7,020 | 11,880 | 4,504 |

The means rise with selection, the best stops at 11,880: the children of the best legs repeat their parents (the mutated settings
are not reached before the death) or lose. Round h2 used seed 7602, h4 7604.

**Phase 2 is not won.** The best leg, `s5win23_w35_m2_m3_w6` (DODGE jr 1500, shot [129, 50] r 500, hold 6, R2+SQUARE 4, jy -300, evade {2: 3000},
jumps {4: 31}, home 0, 0, windows {2: [[34, 54]], 3: [[22, 48]], 6: [[20, 44]]}, still {5: [[0, 60]]}), does 11,880 in 4,248 live
passes and leaves the boss at 4,504 of 16,384 (P-S74: 5,494): it needs 1.38 times its damage. Its walk
replays exactly on the clean build (790 shared state lines, 44960..49694: position, HP, `rand()` count). In the two best legs (11,880 and 11,340)
the 144 life goes 112 in sub-mode 6 (7 of 9 hits, in 780 passes) and 32 in sub-mode 3: sub-mode 6, below half life, is what costs
the rest, and no tested dodge helps there.
No milestone or census row is added; no new press file (the legs are scratch walks from the phase-1 file's end).

**The sale loadout (review F1 of m7-segroute74).** The Junk Shop sells the Omni-Unit Ω for 24,600 (Sell / Parts; the list:
Laser 2,400, Power Raiser Ω 850, Turbo Charger Ω 550, Omni-Unit Ω 24,600). With the sale the chain holds 29,200 and buys, all by
inputs, the gauges to life max 160 (3,000 + 5,000 + 10,000; each gauge's "Thanks!" waits for the life fill, about 150 passes) and
the canteen with the Extra Pack (650 + 400: canteen 4 of 4), keeping 9,150; the Defense Shield (0x543, 10,000) with max 160 is 450
short even with the canteen alone; with max 144 and the canteen it fits. The shop's menus call `rand()` about once a pass (top menu, Item/Parts, the Sell
list) and the Buy lists and dialogs do not, so the way out is timed to leave the door at `rand()` 12,561, as the route: matched
through stages 5, 25 and 18. Then:

- Sold (no Omni-Unit): the Main Gate leaves the route in area 9 (`rand()` 15,260 against 15,133 when area 9 starts; life 122
  in area 7; it walks 7 → 8 → 7).
- Kept (forged zenny on the stage-8 card, the same purchases: life max 160, canteen 4/4): the route holds through areas 9..5,
  but the route's area-5 hit (24, at 18740) does not happen at 160, and without its knockback area 4 is never left (stopped at
  x -2527, z -14120 from about 20200).
- The Defense Shield on a forged card (P-S74's `i543`): the shorter Buy list moves the shop's presses (first difference at 9150)
  and the route stops in area 7.

So every larger-life loadout needs the Main Gate walked again from area 5 (areas 4, 3, 1, 2, 14, 10, 13 and 15, and phase 1).
This task did not do that walk. The forged phase-2 survey's figures for max 144 stand (P-S74: best 6,034 with the jump).

## P-S78 — the sale loadout through the Main Gate: phase 1 won at life max 160, phase 2 lost at HP 32 (m7-segroute78-r1)

**The re-walk (review P2 #1 of m7-segroute76).** Start: release entry `seg_ch9_chained_stage8_card`; segroute76's sale shop
(Omni-Unit Ω sold, life max 160, canteen with the Extra Pack, 9,150 zenny), the door at `rand()` 12,561 as the route; st04,
st05, stage 25 and stage 18 by the maingate file's presses. The Main Gate from area 9 is walked live (livewalk), not from
area 5: the sold loadout leaves the route in area 9 (P-S76).

| leg | how | end | HP |
|---|---|---|---|
| areas 9 → 3 | waypoints from the maingate file's own replay (9, 8, 7) and segroute66's mg4/v003 (6..3), a 9-step wait before area 5's turrets, its back step dropped (312-run search) | area 1 at 16764 | 160 → 144 (area 5) → 126 (area 3) |
| area 1 | the maingate file's scene presses (cd 43..60), then segroute68's HUNT on the kind-0x57 (fire 2400, back 1200, shot dodge r 500, side -1, hold 4, **jump within 400**) | area 2 at 30342 | 122 |
| area 2 | the maingate file's presses to cd:62+910, then segroute66's ar5/v001 route with a dodge of the kind-26 objects at the first switch (r 300, **jump within 150**; 24 variants) | area 14 at 35610 | 130 (a pick-up) |
| areas 14, 10, 13 → 15 | the maingate file's scene presses from cd:64+739 | phase 1 at 38520 | 130 |
| phase 1 | segroute68's p1h2/v053 DODGE: evade 1600 (sub 1), jump 28 (sub 5), shot r 1500, hold 6, canteen below 80; ~260 runs in four rounds, 9 of them won | boss dead 46162, phase 2 at 48264 | 130 → 70, canteen → 128, → 32 |

Area 2's hits without the jump dodge came from kind-26 objects in `shots=` near the first switch (-1852, -2832); the replayed
old presses lost 15 there, the live walk without a dodge 50..94. New release entries `seg_ch9_chained_sale_maingate` and
`seg_ch9_chained_sale_phase1` sit beside the old chained ones (kept). A heal from the START screen empties the canteen
(one use, +58); phase 2 starts at 32 with nothing left to heal. Higher heal thresholds (90..130, 48 runs) win no phase 1.

**Phase 2 from HP 32.** segroute76's s5win23 legs (49, rh3 best + rh4) from 48274, then three hill-climb rounds (56 each;
the third varied only sub-modes 2 and 4's evade and flee, with no change at all).
Best: boss life 8,914 of 16,384 (7,470 damage; segroute76's s5win23_w29_m3_m2_f6 with jr 1200, r 600, sub-mode 3 window
18..40, still 0..80 in sub-mode 5). Its sub-mode costs: 0 — 18 passes, life 0, boss -90; 1 — 30, 0, -90; 2 — 960, -12,
-180; 3 — 1,398, 0, -1,800; 4 — 942, -20, -270; 5 — 870, 0, -5,040 (the still windows); 7,470 in all. Sub-mode 6 (below half
the boss's life) is never reached, so it is not measured again here. The measured gap is the boss's 8,914 life left (the leg
would need about 2.19 times its damage). A constant-rate hypothesis (233 boss life per point of the player's life, as on this
leg) would put a win at about 70 life at phase 2's start (38 more than the 32 there is); it is not validated, since sub-mode 6,
the main loss in P-S76, is never reached here (m7-segroute78 review F2).

**The 1,000z item (review P2 #2).** 0x540 is the **Shield Repair** ("Repairs damaged Life Shield"; the Buy / Item list:
Extra Pack, Shield Repair 1,000, Hyper Cartridge 3,000, Chameleon Net 5,000, Defense Shield 10,000). Its use clears
`Hud_life_gauge_close_inhibit`, the flag `Player_hit_react` sets when the shield's halfword runs out; without the Defense Shield there is no
shield to repair. Bought by inputs after the Extra Pack (8,150 left: the Item/Parts prompt's text takes one CROSS first),
it costs 200 shop passes and 205 `rand()` calls: the door is passed at 12,766 instead of 12,561 and the pressed stages after
the shop stall in stage 4. With the Buy-list gaps (cd:28+1001..1557) scaled by 0.6 (at least 14 passes) the same purchases
and the Shield Repair still go through (8,150 left at 10330), the door is at 10704 with `rand()` 12,673, and st04, st05,
stage 25 and stage 18 hold (stage 26 at 14166, rand 15,256 against 15,260); the Main Gate's live legs then run to area 4
(15900, HP 150) and stall there. Walked live again from area 9 on this shop (the same route, 8 + 16 runs: start pass, area
5's wait 0..30, its back step), area 5's turrets cost more: the best run that reaches area 1 has HP 78 (126 on the sale walk
above), the rest stop in areas 4 or 3. So it is not yet measured in phase 2: that needs this shop's own Main Gate walk
(areas 5 to 15) and phase 1 won from it, then 8+ phase-2 legs that use it after a hit. Still open from segroute74 F3: the empty canteen's refill price and the mine's energy use.

## P-S80 — phase 1 at life 128 by a hill climb; the Shield Repair measured; phase 2 still lost (m7-segroute80-r1)

**Phase 1, cheaper.** Start: P-S78's sale route (`seg_ch9_chained_sale_phase1`'s presses to phase 1 at 38520, HP 130, one
canteen use +58, each hit 12). Each round branches the best leg a little before one of its hits (the preamble cut there,
one DODGE key changed: hold, jy, r, jr, evade, jumps, the canteen threshold) and keeps the best life at the boss's death.

| round | runs | won | best life | the step |
|---|---|---|---|---|
| A | 8 | 2 | 20 | shot-kind variants from 38530 |
| B | 29 | 21 | 68 | 42950 hold 4, no canteen change |
| C | 30 | 23 | 80 | 44380 hold 5 |
| D, E, F | 60 | 45 | 80 | 41150 jy -200 (won at 44404), 41580 hold 4, 43050 evade 1,500 |
| G | 128 | 89 | 104 | 41150 jy -200, then 41066 hold 4 (won at 45018) |
| H | 40 | 30 | **128** | then 43278 jy -200: one hit after 43278, the canteen at 43496, the boss dead at 44378 |
| I, J | 40 | 34 | 116 | branches before the lineage's hits at 39484, 40312, 42088, 43072 |

In all, 335 runs and 244 wins. Life left at the win across them: 104 (33 runs), 80 (49), 116 (12), 128 (1), the rest 4..92.
The best is the new release entry `seg_ch9_chained_sale_phase1b` (beside `seg_ch9_chained_sale_phase1`, kept): phase 1 won at
44378 at life 128, the scenes (area 2 from 45084, area 11), area 15 again at 46566, phase 2's start at HP 128 (against 32).
No canteen refill was tried: the canteen is used in phase 1 (from 106), so phase 2 starts with it empty.

**The damage cut.** The stage-8 card already owns 0x53A..0x53C, the damage cut's setting 3 (the highest). There is nothing
to buy, and phase-1 hits still cost 12. The brief's "9,500z" price was not seen.

**The Shield Repair (0x540), measured (segroute78 review F1).** Bought by inputs in f0.6's shop (P-S78), with a 124-pass
wait in a `rand()`-free shop dialog, the door is passed at the old pass (10716) and `rand()` (12,561). The whole route to 48400
then rejoins `seg_ch9_chained_sale_phase1`: comparing the captures `build/pc/segroute78/scr80/yF/probe.log` and
`build/pc/segroute78/fin_sale_phase1/probe.log` on x, z, hp, rand, stage and area gives 0 differences in the 6,265 common
samples from pass 10716 (the shop door) through 48300, the shorter capture's end. Before the door the two differ, as expected for the shop prefix: 141 of
8,050 common samples over the whole capture, from pass 9810 (rand 11970 against 11974) through 10650 (segroute80 review F1). It is used from the START screen (Normal Items) after a hit, below a threshold:
- **Phase 1:** 9 legs from 42950 (thresholds 86..124, control 68). 7 won, at 44/44/20/20/8/8 plus the control; 2 lost.
- **Phase 2:** 9 legs on the HP-128 start: thresholds 60..124, used at 48000 (HP 104), 48660 (84), 49068 (64) or 49390 (40),
  plus a control. Boss life left: 9,814 (110..124), 7,384 (90, 100), 8,194 (70, 80), 8,644 (60). The control has 8,824, the
  same as the leg without the swapped shop, so the shop is neutral.

Each use shows "Shield is not damaged!", the item stays in the list, and life never rises. With no Defense Shield there is
no Life Shield to repair, so the item does nothing on this loadout. Leg results differ only because the menu pause moves the
boss's pattern. Still open: the canteen's refill price and the mine's energy use (segroute74 F3).

**Phase 2 from HP 128.** The legs start at 46576 with P-S78's s5win23 configs (12 legs, best 8,824, from v052: windows
2 30..50, 3 18..40, still 5 0..80). Hill-climb rounds q2b (60 runs), q2c (12), q2d (18) and q2e (12) branch the best leg before
its hits. In parallel, q2a (80 runs) climbed from a 104-life start.

The best result is boss life **6,934** of 16,384 (9,450 damage). Life by phase:
- From 128, four hits in sub-mode 2 (48530, 48712, 50768, 51058): 128 → 32.
- The boss reaches sub-mode 6 (below half life) at about 52,400; there, 32 → 16 (52428), then death.
- Most of the boss's damage comes in sub-mode 5's still windows, as in P-S76/P-S78.

From 104 the best is 7,294; from 32 (P-S78) it was 8,914. A start life four times higher cuts the boss's life by only about
2,000. The 70-life hypothesis of P-S78 is therefore refuted: at 128 the gap is still 6,934. Phase 2 is not won, and the
title is not reached.

What would close the gap: the Machine Buster. lane6's pcplay54 earned it by inputs on this chain (Downtown chest 2 0x55B,
Roll's Item Development 0x4C2, Change Weapon slot 2). Its phase-2 bench is a RAM poke, not an earned run: it left the boss
at 1,466, against 4,414 for the buster on the same bench.

## P-S82 — the Machine Buster by inputs on the chain; phase 1 won with it at life 80; phase 2 still lost (m7-segroute82-r1)

**The Machine Buster on the chain.** Start: release entry `seg_ch9_chained_stage8_card` (the card lane6's pcplay54 used,
sha1 c09c0644). New entry `seg_ch9_chained_mb_maingate_card` (press file `config/pc_play_seg_ch9_chained_mb_maingate_card.press`):
- stage 8 to the Junk Shop: lane6's pcplay54 presses (lane6 d8e450c14, `.team/m54/mbdev_maingate_entry.press`), unchanged.
  Downtown chest 2 (0x55B, the garbage pail at (-3910, 6739)), the support car in stage 27 area 1, Roll's Item Development
  (0x4C2), Change Weapon to slot 2 at 13710. The state line equals lane6's capture through pass 19190.
- The Junk Shop: the sale presses of `seg_ch9_chained_sale_maingate` (cd 24..28, moved +5 for the detour's five CD requests):
  the Omni-Unit sold, three Life Gauges (life max 160), the canteen and the Extra Pack. The door at 20360, life 160.
- The Market to Downtown walked live (livewalk, lane6's `rmk.json` route; this lane's old Market presses stalled in stage 4),
  stage 5 at 20516; then lane6's presses for stages 5, 25 and 18. The Main Gate (stage 26 area 9) at 22990, life 160 of 160.
- The card is saved live at 23240 (`card: generate, chain: copy`), from the stage-8 card's copy.

Loadout: with the sale, the chain keeps both the Machine Buster and life max 160 (lane6's route without the sale: 112 at the
Main Gate). So the sale loadout keeps the most life, and the Machine Buster costs it nothing.

**Provenance.** These entries add no forge or override of their own (the Machine Buster's chest part, 0x4C2 and slot 2 are
earned by inputs). They inherit, through the start card's chain (`docs/pc-forge-census.md` on master), `card-attack-boss`'s forged
loadout, `card-woods-boss-604`'s forged flag 0x604 and `card-clozer-chained-gen-boss-join`'s raised boss-entrance position
override.

**The Main Gate to phase 1.** New entry `seg_ch9_chained_mb_phase1` (its first 1,547 presses are the card entry's):
- areas 9 to 4: the sale file's presses (cd +5). Life 160 → 144 (two hits in area 5 at 24600) → 120 (three in area 4 at
  24888..24936). Walked live instead (segroute78's `mgA.json`, 9 variants with area 5 and area 4 moved ±250 in z), these
  areas cost 74..82, so the presses stay.
- Area 3 walked live (`mgA.json` from waypoint 36, waypoints 2 and 3 at z +350, past the kind-67 foes): no loss, area 1 at
  25488.
- Area 1: the sale file's scene presses, then segroute78's HUNT `h4/d15` on the kind-0x57 from 37590, with a waypoint at
  (-3760, 6950) for the gap in the z 7135 wall: 120 → 108, area 2 at 38718.
- Area 2: the old presses to cd:67+908, then segroute78's `x_o0_r500_j250` dodge route from 39710. Areas 14, 10 and 13, an
  energy pick-up (+16), area 15 at 45306. Phase 1 starts at 46176 with life 124 of 160.

**Phase 1 with the Machine Buster equipped** (kind 19; the legs fire the buster, R2+SQUARE, so the equipped special weapon
changes nothing there). The legs start from 46182 on segroute80's best DODGE leg. Each round branches a leg a little before
one of its hits, with one DODGE key changed (a scratch hill climb, `build/pc/segroute82/auto82.py`, not committed). After the
canteen is used, branches set `heal 0`: a second use opens the START screen on an empty canteen and the leg sticks there.

| round | runs | won | best life | the step |
|---|---|---|---|---|
| base | 8 | 3 | 32 | segroute80's leg (`p1_b`), the canteen at 47908 |
| A, B, C | 70 | 47 | 68 | 49814 hold 6, no second canteen (won at 51796) |
| D, E | 36 | 9 | 68 | 46942 hold 6 before the canteen (47852, 72 → 128); E: no canteen at all, all 6 lost |
| F, G, H, I | 156 | 95 | **80** | then 50436 hold 5 (won at 52292) |
| two chained rounds | 72 | 60 | 80 | ties only |

In all 342 runs and 214 wins. The best, life **80** at phase 2's start (area 15 at 54450), is the release entry
`seg_ch9_chained_mb_phase1`. segroute80's sale route won at 128 from 130. This route starts phase 1 at 124, and its `rand()`
state differs after the Machine Buster detour, so segroute80's lineage does not carry over.

**Phase 2 with the Machine Buster** (kind 22, life 16,384). 452 legs from the 68 and 80 starts, all lost:
- Started 30 passes after area 15 loads, the player is dead in 80 passes (the opening jump). The legs now start at the load
  (53982, 54454).
- From 68: lane6's base leg and its Machine Buster leg (`r6_58.json`, `sseq` sub-mode 6: R2+TRIANGLE 38) leave 13,234. Eight
  one-key variants leave 12,154 at best (r 700). Three rounds of the hill climb reach **9,004** (jy -500 at 54974, jy -700
  at 55774).
- The Machine Buster in other sub-modes, from 68 (8 legs with `sseq` for 5, 2+3, 2+3+5 or all): 15,002..16,176, worse than
  the buster in every one. Held in sub-mode 5's still window, it takes 16 per tick, while the buster's cycle there takes
  about 540.
- From 80: r 700 with jy -500 leaves 8,374. Two chained rounds reach 7,744 (r 900 at 57102): life 80 → 56 (sub-mode 2,
  55860) → 36 (sub-mode 4, 56592) → 0 (sub-mode 2, 57486, 57514), the boss in sub-mode 6 only at 57590, after the death.
- The evade and jump keys then help: evade sub-mode 4 at 2,000 from 56532 (7,654); five more chained rounds (evade sub-mode 1
  at 1,600 from 59098, jy -700 from 58994, evade sub-mode 1 from 59658, evade sub-mode 3 at 2,000 from 60110) reach **5,636**
  (10,748 damage), better than segroute80's 6,934 from 128. Its life: 40 → 24 at 59098, 24 at 60110,
  then 8 (60366) and 0 (60446). The boss enters sub-mode 6 at life 5,764 with the player at 24, and the player dies in it.

So the Machine Buster gets almost no window. Lane6's bench (1,466) held it in sub-mode 6, which its 128-life start reached
alive after the buster's damage. Here the boss reaches sub-mode 6 at the death. Phase 2 is not won, and the title is not
reached. No census row.

The next lever is life at phase 2's start:
- Areas 5 and 4 lose 40 on the sale file's presses (five hits at 24600..24936). A walk there that dodges (DODGE or HUNT on
  the area's foes, not plain waypoints) would start phase 1 at 160. The energy pick-up in area 2 then caps.
- With that, a phase-1 climb toward segroute80's 128.
- The 5,636 leg reaches sub-mode 6 with 24 life left. About 40 more at phase 2's start would keep it alive there, where the
  `sseq` sub-mode 6 hold pays (lane6's 1,466 from 128).

**Tools.** `tools/pc/livewalk.py` DODGE `sseq` {sub: [...]}: those fire presses in that boss sub-mode (still windows too),
else `seq` (lane6's bench used it as a scratch patch; `tests/test_livewalk.py::test_dodge_sseq_per_sub_mode`).

**Redux** (black box; `jev_play.py replay --backend redux --compare` against the PC capture `build/pc/segroute82/c3/probe.log`,
to pass 10800, from the stage-8 card): the card file's 1,547 presses and the phase-1 file's first 4,000 presses (the whole
file is too long for Redux's environment string): `DIFFERENT, first at pass 5100 (same to pass 5090): gmode PC 3 vs Redux 2,
mode PC 0 vs Redux 11`, 544 of 1,080 lines differ. This is the known difference after the card's Continue (P-S66..P-S80).

## P-S84 — the Main Gate's areas 5, 4, 3 and 1 with no life lost; phase 1 won at life 104; phase 2 still lost (m7-segroute84-r1)

**Areas 5 and 4** (segroute82's lever: five hits, 40 life, at 24600..24936). Start: the presses of `seg_ch9_chained_mb_phase1`
to area 5's entry (24400, life 160), then walked live. The hits were not shots: each area has stationary kind-67 records (life
640), two at area 5's ramp top (x -490, z -10875 and -11149) and one on area 4's path (-1097, -13572). The sale file's presses
walk the north edge past them while they are in sub-mode 3, and the body contact there costs 8 a touch. Measured:
- killing them costs more than it saves. With the buster (HUNT `kinds [67]`, fire 800) both of area 5's die by 25194, but life
  is 116. The Machine Buster (R2+TRIANGLE, tapped or held) killed none in 1,200 passes;
- a south path round them loses 72..132 (they leave their posts in sub-modes 5 and 6 and follow);
- a wait at the ramp's foot (-1781, -10945), then the north edge (z -10790), needs the right timing. Waits of 0, 10, 20, 30,
  45 and 60 steps (4 passes each) give 136, **160**, 128, 128, 142 and 152 at area 4. The 10-step wait (40 passes) passes
  them in sub-mode 2, before their sub-mode 3;
- area 4: the north edge (z -13372..-13400) with no wait gives 160 at area 3 (24826). Waits of 10..60 steps also give 160.
  The south path gives 150..160 and is slower.

Area 3: segroute78's waypoints, unchanged, give 160 at area 1 (25246). With waypoints 2 and 3 moved +350 or +500 in z, the
result is 136.

**Area 1.** The committed file's cd-relative scene presses (its presses 1984..3749) carry over: the walk to area 3's door ends
240 passes earlier, and every scene press is timed from a CD request. Then segroute78's kind-0x57 HUNT (`a1m15` / `a1m19`)
goes live. Over 24 start passes (37300..37444), the results run from 10 to **144**; the best is `a1m19` from 37412. Area 2
is at 38682 with 144 (was 108).

**Area 2.** The same file's cd-relative presses (4251..4614), then segroute82's dodge route. This step was the noisiest:
- the route alone reaches the panels about 1,100 passes earlier than in segroute82's run, and the passage east does not
  open yet;
- a wait in place at the panels lets the kind-26 drones (they home on the player) land four hits;
- the best is nine dodging back-and-forth walks between (-3421, -3257) and (-2904, -3026) before the panels: 144 → **132**
  (two drone hits at 40241). 40 more variants (wait place, dodge radius 300/500/800, side, jump, hold, start pass, a seeded
  jitter of the points) give 68..129, or stay stuck;
- with dodge radius 800 no hit lands, but the walker never gets past legs 4..8.

Areas 14, 10 and 13 ride on a fixed clock: cd 69 + 730, + 1,870 and + 2,020, then area 15 at + 2,770 (46500). The file's
cd:69 presses carry over. Phase 1 starts at 47377 with life **132** (was 124).

**Phase 1** (kind 19). The base is segroute80's DODGE leg (`p1_b`), and it wins at 44. Branch rounds follow, each child
branched 30..200 passes before a hit with one key changed (`build/pc/segroute84/auto84.py`, scratch; a branch after the
leg's canteen use gets `heal 0` itself):

| round | runs | won | best life | the step |
|---|---|---|---|---|
| A | 144 | 99 | **104** | 48021: jy -400 (the canteen at 50903, 72 → 128) |
| B, C | 165 | 154 | 104 | ties only (hold, jy, r, evade 1, jump 5) |
| D | 30 | 25 | **112** | 50743: canteen below 60 instead of 80, jy -400 (the canteen at 51969, 48 → 104) |
| E | 63 | 63 | 112 | ties only |

The release entry `seg_ch9_chained_mb_dodge_phase1` holds round A's 104 leg (the boss dead at 52641, phase 2 loads at
54832 with 104). On the committed route (5,850 samples), phase 1's life goes:
- sub-mode 4 (the charge-and-land): 60 in 5 hits;
- sub-mode 3: 24 in 2;
- sub-modes 1, 2, 5 and 6: none.

The buster's damage per sub-mode is 2,070 in sub-mode 1, 1,510 in 3, 1,260 in 4, 720 in 5 and 4,680 in 6.

**Phase 2** (kind 22, life 16,384), from 104 at 54832:
- the base legs are segroute82's best rules (the 5,636 leg's: evade 1/2/3/4, the windows, still 5 and lane6's sub-mode-6
  `sseq`) and lane6's `r6_58`. They leave 11,974 and 13,594;
- six chained rounds (`climb2.sh`, 456 legs) bring it to **6,202** (`r2A5`), after branches at 55350 (jr 1200), 60076 (r 500),
  60296 (jy -300), 60870 (r 900) and 60916 (hold 8);
- the player dies in sub-mode 6. It is entered at 61052 with life 28. The kind-50 missiles hover round the player and are
  launched about 60 and 150 passes in, and stepping across their line does not shake them;
- six branches at 61020 with sub-mode-6 jumps at 50, 58, 100, 120 or 140 passes, or evade 2,500, change nothing (6,664, all
  dead). With 28 life the second launch kills;
- three more rounds with the evade radii as keys (`e1`..`e6`) reach **5,228**, after branches at 60846 (evade 4 at 1,600),
  61326 (evade 2 at 2,500) and 61576 (jy -500). Then 5,170 after 62380 (evade 3 at 1,600). On that leg, sub-mode 6 starts
  at 62492 with the boss at 5,404 and the player at 28;
- sub-mode-6 variants branched at 62400 and 62460: flee 2,500 (5,314), flee in two spans (5,186), shot kinds 51 and 130 or
  standing still (5,170, no change). Dropping lane6's `sseq` (the buster fires in sub-mode 6 too) gives **4,954**. The
  Machine Buster hold deals less there than the buster's cycle (192 against 450 in comparable spans);
- one more round on that leg: **4,684** after 62526 (evade 1 at 2,000). The player still dies in sub-mode 6: a hit at 62558
  (28 → 12), then the lethal hit at **62642** (life 0, boss life 4,684). Pass 63202 is only where the capture ends, after the
  death and its menu (segroute84 review F2). In all, 1,220 phase-2 legs were run, and all of them were lost.

From 112 (54688; the round-D leg), the bases leave 13,864 and 15,124. Four chained rounds (408 legs) stall at 7,744: there,
sub-mode 6 starts with the player at 4, because sub-modes 2 and 4 cost 52 on that line. The 104 line stays the one to build
on.

Phase 2 is not won. The title is not reached, so there is no census row. The best boss life is **4,684** from 104, against
segroute82's 5,636 from 80.

The next lever:
- life entering sub-mode 6. Sub-mode 6 costs 28..32 in two launches, so a leg needs about 40 there. The 104 line enters
  it at 28 (boss 5,404); 12 more life would carry the 4,684 leg past the second launch;
- the remaining phase-2 hits before it (sub-modes 2, 3 and 4);
- area 2's 12 and the energy pick-up it can drop (+16, seen in a waiting run).

**Redux** (black box; `jev_play.py replay --backend redux --compare`, the new file's first 4,000 presses to pass 10800, from
the stage-8 card, against a PC capture of the same): `DIFFERENT, first at pass 5100 (same to pass 5090): gmode PC 3 vs Redux 2,
mode PC 0 vs Redux 11`, 545 of 1,080 lines differ. This is the known difference after the card's Continue (P-S66..P-S82). The
new route's own part (from pass 24400) is past it.

**Technique per boss sub-mode** (m7-segroute84 item 4; what the best legs press, in livewalk DODGE terms; rewritten from
`dodge_leg` in `tools/pc/livewalk.py` after the segroute84 review, F1). The walker's rules, in the order it applies them each step:
- `jumps {sub: T}`: one jump (CROSS) T passes after the boss entered that sub-mode (a timed jump);
- `still {sub: [[from, to]]}`: in those passes, stand and fire, no side-step;
- `jump [subs]` (the boss's hop at the player): while the boss is in one of these sub-modes and comes down (y rising) below
  `jy`, one jump per hop; and while it is within `jr` (default 1,500), the player side-steps across its line;
- a threat makes the player side-step across a line (on the side nearer `home`, default (0, 0)): a shot of the kinds `shot`
  within `r` that came nearer since the last step (its own line of motion), else the boss's line when the boss is in an
  `evade {sub: R}` sub-mode and within R, or when the pass falls in a `windows {sub: [[from, to]]}` interval (passes after
  the boss entered that sub-mode). `windows` are threat intervals: the player side-steps during them;
- with no threat, the player fires the presses `seq` in turn (`R2+SQUARE 4`, the buster) or, in a sub-mode listed in `sseq`,
  those. There is no range or facing test on firing: `r` only selects which shots count as threats. `hold` is the walking
  press's length.

The parameters below are the final branch's. Each best leg is a hill-climbed chain: its earlier passes were played by
the parent legs' parameters (the base legs, then one changed key per branch, `build/pc/segroute84`), so the table describes
the end of the chain, not every pass of it.

Phase 1 (kind 19), the 104 leg (`rA/qp1_b_P48021_jy-400`: `jump [5]`, `jy -400`, `jumps {5: 28}`, `evade {1: 1600}`,
`shot [48]`, `r 1500`, `hold 4`, the canteen below 80):

| sub-mode | press | measured (committed route) |
|---|---|---|
| 1 | side-step across the boss's line while it is within 1,600 (`evade`), fire when it is farther | no hits; the boss takes 2,070 |
| 2 | fire, side-stepping only kind-48 shots within 1,500 | no hits, no damage (the boss is out of reach) |
| 3 | the same: fire; side-step the kind-48 shots | 2 hits, 24 lost; 1,510 dealt |
| 4 (charge and land) | the same; the worst sub-mode | 5 hits, 60 lost; 1,260 dealt |
| 5 (the hop) | side-step while the boss is within 1,500 (`jump [5]`, default `jr`); one jump as it comes down below y -400; one timed jump 28 passes in (`jumps {5: 28}`); fire otherwise | no hits; 720 dealt |
| 6 | fire (no rule of its own) | no hits; 4,680 dealt, the most |
| any | the canteen (START, the item menu) once, below 80 (round D: below 60, life 112) | +56 |

Phase 2 (kind 22), the 4,684 leg (`r2E1/n_P62400_nosseq_P62526_e12000`: `jump [3]`, `jr 1200`, `jy -500`, `shot [129, 50]`,
`r 900`, `hold 8`, `home (0, 0)`):

| sub-mode | press |
|---|---|
| 1 | side-step while the boss is within 2,000 (`evade`); fire when it is farther |
| 2 | side-step while within 2,500, and in passes 34..54 of the sub-mode (`windows`); fire otherwise |
| 3 (the hop) | side-step while within 1,600 (`evade`) or 1,200 (`jump [3]`, `jr`), and in passes 22..48; one jump as the boss comes down below y -500 |
| 4 | side-step while within 1,600; one timed jump 31 passes in (`jumps {4: 31}`) |
| 5 | stand and fire for passes 0..60 (`still`), then fire with the common side-steps; no hits, 450..1,620 dealt in the measured branches |
| 6 | the buster, not the Machine Buster (no `sseq`); side-step in passes 24..56 (`windows`); 450 dealt, 28 lost to the kind-50 launches |
| any | side-step kind-129 and kind-50 shots within 900 (`shot`, `r`), toward (0, 0) |

The rule both phases share: dodge, do not trade. Every life lost is a hit taken while firing (phase 1 sub-modes 3 and 4,
phase 2 sub-mode 6). Phase 2's sub-mode 6 is what kills; no tested press survives its two kind-50 launches with less than
about 40 life.

The Machine Buster does not pay in this fight. In phase 1 the legs fire the buster. In phase 2, lane6's sub-mode-6 hold lost
to the buster on the 104 line (5,170 → 4,954), and segroute82 measured it worse in sub-modes 2, 3 and 5.

## P-S86 — the Main Gate's phase 2 won; chapter 11, the ending and the title by inputs on lane3's chain (m7-segroute86-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_ch9_chained_mb_ending.press` (16,174 presses; release entry `seg_ch9_chained_mb_ending`, beside `seg_ch9_chained_mb_dodge_phase1`) | `seg_ch9_chained_stage8_card` | Pass 99400, stage 1 (the title), after phase 2 won (the boss at 0 at 65758, life 4), chapter 11, stage 27, the ending (stage 30) and the epilogue (stage 21) |

The file's first 10,708 presses are `seg_ch9_chained_mb_dodge_phase1`'s, to phase 2's start at 54832 with life 104 (P-S84).
No new forge or override; the inherited ones are in the press header and the [census](README.md).

**Phase 2's hits on segroute84's best leg** (the 4,684 leg, replayed with `--jev-recs` state lines every 2 passes; the boss
sub-mode and the passes since it began):

| pass | life | sub-mode | cause |
|---|---|---|---|
| 55862 | 104 → 88 | 3, +6 | a kind-51 shot (homing) that closed in from 617 during sub-mode 5's `still` window (0..60: stand and fire), when kind 51 was not in the leg's `shot` list |
| 59026 | 88 → 72 | 3, +4 | the same |
| 60084 | 72 → 48 | 2, +166 | the boss's charge (body contact at 314; the side-step walked into its path) |
| 61616 | 48 → 28 | 4, +46 | the landing, kind-50s near |
| 62558 | 28 → 12 | 6, +66 | no shot near: a ground wave, at +64..66 into sub-mode 6 wherever the player stands (1,400..1,600 from the boss) |
| 62642 | 12 → 0 | 6, +150 | a kind-50 missile |

Kind 129 is the player's own buster shot (it starts at the player and flies at the boss), not a threat.

**Sub-mode 6.** It is not a boss-life threshold: legs entered it at boss life 7,924, 5,944, 5,404 and 2,524. The kind-50
missiles gather at the boss, then each one reappears above the player's spot (y -925, the player's x and z) and falls there in
about 16 passes. A missile that sits still never "comes nearer", so the walker's `shot` rule ignored it, and the player was
hit standing on its spot. A new DODGE rule, `mark` (`tools/pc/livewalk.py`): a listed shot within R that is still in the air
(y above `air`, default 0) makes the player run away from it, from the sum of their pushes (1/distance each; from the boss for
one on the player's own spot), before every other rule. A first version ran from the nearest one and zig-zagged between a
landed missile and a falling one. Measured from segroute84's 4,684 leg at 62400 (life 28):
- `mark` 450 or 600 survives the missiles: boss life 3,694 (was 4,684); the wave still costs 16, and the player dies after
  sub-mode 6, in sub-mode 3 (the early hit, +4);
- the wave: a timed jump 52..56 passes in (`jumps {6: 52..56}`) clears it. Without `mark` the jump lands on a missile's spot;
  a timed jump that falls due while `mark` runs is now pressed with the run (direction + CROSS);
- a walker bug cost the first rounds: a DODGE leg has no walk point, and its `r` (the shot radius) was used as the walk
  radius to 0, 0. Every branch that started farther than 900 from the middle walked there for up to 40 passes and ignored
  the boss (the timed jumps were off by those passes). Fixed: a point-less DODGE leg acts where the player is.

**Phase 2 won.** Chained branch rounds (`build/pc/segroute86`, scratch: each round branches the best leg 30 and 80 passes
before each of its hits, one key changed, scored by the boss's lowest life while the player lives):

| round | branch | the change | boss life | player |
|---|---|---|---|---|
| m2 | 62400 | `mark` 450 | 3,694 | dies at 63216 (sub-mode 3, +4) |
| c1 | 63186 | kind 51 added to `shot` | 2,344 | dies at 64004 (the wave) |
| e1 | 63924 | `jumps {6: 52}` (fixed walker) | 2,164 | dies at 64146 |
| e2 | 64066 | `hold` 6 | 1,624 | dies at 65036 |
| e3 | 64074 | `mark` 600 | 274 | dies at 65668 |
| e4 | 65638 | `evade {6: 1000}` | 4 | dies at 65750 |
| e5 | 65670 | `evade {3: 2200}` | **0** at 65758 | lives, at 4 |

366 phase-2 legs to the win (70 of them scored by the life entering sub-mode 6, before the scoring moved to the boss's life). On the winning line the boss enters sub-mode 6 four times (62492, 63938, 64622, 65250). The
player loses 76 to the four early hits (the 4,684 leg's presses to 62400), 16 to the wave at 62556, 8 to a missile at 64170,
and none after. The rule P-S84 drew ("no tested press survives sub-mode 6's two launches with less than about 40 life") no
longer holds: with `mark` the launches cost nothing, and the line wins from 28.

The final leg's DODGE parameters (`shot [129, 50, 51]`, `r 900`, `hold 6`, `jump [3]`, `jr 1200`, `jy -500`,
`evade {1: 2000, 2: 2500, 3: 2200, 4: 1600, 6: 1000}`, `jumps {4: 31, 6: 52}`, `windows {2: [[34, 54]], 3: [[22, 48]],
6: [[24, 56]]}`, `still {5: [[0, 60]]}`, `mark {shot [50], r 600}`, the buster `R2+SQUARE 4`). As in P-S84 these are the
last branch's; the earlier passes were played by the parents' parameters.

**Chapter 11 and the ending.** No presses from 65760 to 78800. The scenes (areas 13, 12, 15, 13, 12, 14, 15, 16, 2, 16, 2, as
P-S47) and stage 27 (st1b) area 1 at 74500, chapter 11. Then segroute47's stage-27 walk (`end.json`: CIRCLE facing 2303 at
(-3400, 466), Roll's question, first choice), doorroute live from 78800: stage 30 (st1e, the ending) at 79922, stage 21 (the
epilogue) by 94000 and the title (stage 1) by 99200. Life is measured, not assumed: stage 27 keeps the boss fight's 4 after its
load (4 at 74600 and still at 76720), becomes 160 between the samples at 76720 and 76760 (before the ending walk; the cause is not
measured), and the title resets it to 80 (99400).

**Census.** Lane3's chain (`card-attack` … `seg_ch9_chained_stage8_card` → `seg_ch9_chained_mb_dodge_phase1` →
`seg_ch9_chained_mb_ending`) now reaches the title, so the heal chain is no longer the only chain that does
([README](README.md)). As a way to the title it makes these heal-chain entries redundant (none retired): `seg_lake_takeoff_join_card`
(census rows 1-3, the forged chapter 4, flags 0x1E/0x528/0x53D, `lake_boat_jump_nolife` and the Lake position), the join cards
`seg_ch8_heal_card`, `seg_ch9_heal_subcity1_card`, `seg_heal_street2_card`, `seg_heal_street3_card`, `seg_heal_stage8_card`
(row 5) and `seg_heal_stage8_ending`. It does not lower the forge count by itself: in rows 1-3's place it carries its own,
`card-attack-boss`'s flags and `uptown` loadout and `card-woods-boss-604`'s 0x604. Row 4 (`card-clozer-chained-gen-boss-join`,
the raised boss walk) is on both chains.

**Technique per boss sub-mode, updated** (phase 2, kind 22; P-S84's table with what this round found, in the walker's terms of
P-S84; the final leg's parameters):

| sub-mode | what hurts | the press that answers it |
|---|---|---|
| 1 | nothing measured | side-step within 2,000 (`evade`), fire otherwise |
| 2 | the charge late in the sub-mode (+166) | side-step within 2,500 and in 34..54; not answered on the winning line (24 lost once) |
| 3 | kind-51 homing shots met at the sub-mode's start (+4..+6) | kind 51 in `shot` (side-step it); the 76 early loss of the winning line is mostly this and was not removed (below) |
| 4 | the landing (+46..+58) | timed jump 31 passes in; side-step within 1,600 |
| 5 | nothing, but its `still` window (0..60) lets kind-51 shots close in | `still` stays (it deals the damage); kind 51 in `shot` does not act inside `still` |
| 6 | the ground wave at +64..66; the kind-50 missiles falling on the player's spot | `jumps {6: 52}` over the wave; `mark {shot [50], r 600}` runs from the falling missiles; side-step within 1,000 |

**Item 1, the early hits on a new line.** Branching phase 2 before 55862..61616 with the winning leg's rules (kind 51
dodged, `mark`, the sub-mode-6 jump) lifts the life entering the first sub-mode 6 from 28 to 72 (56 legs; for example a
branch at 60014). Those lines reach sub-mode 6 earlier, with the boss at 7,834..7,924, and every early branch lost: one
change early makes a different fight, and the walker's live play from there is worse than the climbed presses it replaces.
A chained climb from that 72 line (four rounds, 208 legs, the winning leg's keys) stalls at boss life 3,784
(the player dies in sub-mode 6 after branches at 60452, 62630 and 64688). The four early hits stay on the winning line.

**Item 3, area 2 and phase 1.** Not changed. Any change before phase 2 changes the rand sequence the won phase 2 depends on
(P-S84: a branch from phase 1's 112 leg left phase 2 at 7,744), so area 2's 12 and phase 1's 104 → 112 would cost the win.
Measured: segroute84's 112 leg (phase 1 won at 52499) with the winning leg's DODGE rules from phase 2's start, eight variants:
the best (`mark` 450) dies at 61914 with the boss at 7,834, the others by 56386..59890 (10,084..14,854). They stay the levers
for a margin, with a new phase-2 climb behind them. A chained climb of that line (`mark` 450 from 54690; 10 rounds, the winning leg's keys plus `evade {2: 3000}`)
went 7,834 → 5,674 → … → 2,074 and stalled there: the player dies at 68496 with the boss at 2,074.

**Next lever (for a margin; the route is won).** The won line ends at life 4. A climb from the 112 line ran out of keys at
2,074; the next keys to add are a sub-mode-2 charge answer (the 24 lost on the winning line, a jump timed late in sub-mode 2
or a wider `evade` for it alone) and a sub-mode-3 opening answer (the kind-51 shots met at +4..+6: run before sub-mode 3
starts, the way `mark` runs before the missiles land).

**Redux** (black box; `jev_play.py replay --backend redux --compare`, the new file's first 4,000 presses to pass 10800, from
the stage-8 card, against a PC capture of the same): `DIFFERENT, first at pass 5100 (same to pass 5090): gmode PC 3 vs Redux 2,
mode PC 0 vs Redux 11`, 545 of 1,080 lines differ. These presses are `seg_ch9_chained_mb_dodge_phase1`'s, and the result is
P-S84's: the known difference after the card's Continue. The new part (from 54832) is past it.

**PC fixes.** None in the game or `src/pc`: no PC stop or wrong behaviour was seen. The walker fix above is in
`tools/pc/livewalk.py`.

## P-S88 — the chain re-rooted on master's earned card-forest-entrance; the Machine Buster line to the title again (m7-segroute88-r1)

**What changed.** The master merge (2dbe5e0d2) replaced `card-attack-boss` → … → `card-woods-boss-604` above
`card-forest-entrance` with master's earned road: `new_game` → `card-attack` → `card-attack-unforged-win` →
`card-cityhall-unforged-heal` → `card-road-stage10` → `card-forest-entrance` (which still forges `equipment: uptown_nolife`).
Everything below it is lane3's chain as before, so the re-rooting came with the merge; no entry's `start` changed. Measured
on the cards of the local release run (raw zenny is in ten-zenny units):

| Card | zenny_raw (zenny) |
| --- | --- |
| `card-forest-entrance` | 91 (910) |
| `card-cardon-chapter4` | 136 (1,360) |
| `card-lake-chained-chapter7` | 146 (1,460) |
| `card-ch8-chained-heal` | 346 (3,460) |
| `seg_ch9_chained_stage8_card` | 521 (5,210) |

Against the old chain's stage-8 card (run at stage 8 after the Continue, pass 4940), the new one differs in three facts only:
zenny_raw 521 against 460 (5,210 against 4,600 zenny) and the part flags 0x50D and 0x50F, set on the new chain only (master's road
owns those parts; 0x50F is the Turbo Charger β, which sells for 30). Life after the Continue is 96 on both; HP, chapter and every
other flag the legs test are the same.

**The failure.** The farm release check of the merge (293/300) failed only the seven entries that start from
`seg_ch9_chained_stage8_card`'s shop: the two parts sit above the Omni-Unit Ω in the sell list, so the old presses sold the
first of them for 50 (raw 356 → 361) in place of the Omni-Unit's 24,600 (one DOWN more sells the next, 30: raw 356 → 359), and of the three Life Gauges only the first was
bought (raw 361 → 61); the second and third were refused, so life max stayed 128 against the old 160, and the rest of each leg ran on the wrong state.

**The fix, by inputs.**
- The shop: two more DOWNs (cd:33+877, +893) before the sale's CROSS, the rest of cd 33 and the presses after the shop 32 passes
  later. The sale brings 24,600 again: three Life Gauges to max 160, the canteen and the Extra Pack; 9,760 zenny left (the old chain
  had 9,150: 610 more, the new card's extra).
- Downtown (stage 5, cd 38): walked again live (livewalk: the old capture's waypoints to (7775, 3052), TURN 2928, CIRCLE). The
  cars move differently on the new rand (16,252 calls at stage 5, old 16,311), and the old presses stopped at x 7661.
- Stage 18's door: retimed by a sweep (all of cd 44 2 passes later, the door's two presses 32 later), so the Main Gate's load
  (cd 45) comes at 22987 with 18,814 `rand()` calls (old 22981 / 18,815; a 2-D sweep found no exact pair).
- From cd 45 on, every Main Gate press is the old one; the pass-absolute ones are 6 passes later.

**Results** (cpu timing, one replay each):
- `seg_ch9_chained_mb_maingate_card`: the Main Gate's entry at 22987, life 160 of 160, card at 23240.
- `seg_ch9_chained_mb_dodge_phase1`: phase 2's start at life 104, as before (one position check moved: 47380, x 52, z -52).
- `seg_ch9_chained_mb_ending`: phase 2 won with life 4 again, chapter 11 at 74500, the ending and the title at 99400 (life 80):
  all of the entry's checks hold except two mid-phase-2 positions, which have been moved (62560: x 42, z -358, life 28, was 12;
  65760: x -993, z -400).
  The replay capture of this re-rooted run (from the release run's stage-8 card, to 99501): `build/pc/segroute88/kept/mb_ending_rerooted.jev`
  (local, kept; the title at 99400, life 80).
- `seg_ch9_chained_mb_phase1` (the older non-dodge phase 1): only a shift of 6 of 0..16 wins it; area 15 at 54456 (was 54450),
  life 80.

**The sale line.** `seg_ch9_chained_sale_maingate` (P-S78's sale loadout without the Machine Buster) fails the same way at the shop
(cd 28 there), and the same two DOWNs fix it. Its Main Gate part was walked live and does not survive the new state:
- Stage 18's door retimed to the old `rand()` count (15,260 at the load, found by a sweep), but the old presses still lost area 4.
- So its three live walks were searched again with segroute78's own routes: areas 9 to 3 (mgA, 400 variants; 160 → 134 → 126,
  area 1 at 16946); area 1's kind-0x57 hunt (h4, 264 variants in two rounds; no hit, 126 → 126, area 2 at 30194); area 2 (a2,
  135 variants in two rounds; no energy pick-up this time, 126 → 112, area 15 at 36561).
- Phase 1's start comes at 37432 with life 112 of 160 (the old leg: 130 at 38520). The entry's checks were moved to the new values.

`seg_ch9_chained_sale_phase1` and `seg_ch9_chained_sale_phase1b` **still fail**. They win phase 1 from life 130 (nine hits, 130 →
32, with the canteen). Variants of P-S78's phase-1 DODGE leg (start wait, sub-mode 5's jump timing, sub-mode 1's evade, the shot
radius, the canteen's threshold, the hold, the jump's y) were walked from phase 1's start: 72 from life 90 (the first round's
leg) and 272 from life 112 (two rounds), and all lose. Winning it again needs a new search (P-S78
took 260 runs) or more life from area 2. The Machine Buster line makes these two legs redundant as a way on: it reaches the title.

**Forges left in `seg_ch9_chained_mb_ending`'s ancestry** (20 entries from `new_game`; every card's forge keys listed):
- `card-forest-entrance`: `equipment: uptown_nolife` (master's).
- `card-clozer-chained-gen-boss-join`: `stage: 19, entry: 8, pos: -1280,-769,-1344,2048` (the raised boss entrance).

**Item 2b, not done.** Lane6's `pcplay_chained_clozer_raised_walk` / `pcplay_chained_clozer_boss_card` already earn the walk onto
the raised floor from `card-clozer-chained-keys535-534` (the same position as the forge, then the boss and the right chest). Walked
live here as a check, it reaches the forged position by inputs. Re-pointing `card-clozer-chained-boss` on it changes the cards
below (lane6's card has weapon 8, the Active Buster, where ours has 11, the Splash Mine, and sets flags 0x44B
and 0x4C8), and lane6's own notes
(3-clozer.md) say `console_return_chained.press` from that card loses in area 5 at 8300. So every leg from the console return to
`card-ch8-chained-heal` would need recording again. That did not fit this task beside the Main Gate legs, and the forge stays.

**Redux.** No new press file, so no Redux comparison: the five changed files are re-recordings of existing entries, and the PC
first difference after a card's Continue is P-S84's known one.

**PC fixes.** None: no PC stop or wrong behaviour was seen.

## P-S90 — lane3's chain re-rooted on lane6's earned Clozer boss card, to the Main Gate's entry with one forge (m7-segroute90-r1)

**Retired.** `seg_ch9_chained_sale_phase1` and `seg_ch9_chained_sale_phase1b` (P-S88: they lose phase 1 from life 112, and the
Machine Buster line reaches the title in their place): 298 milestones, then 305 with the entries below. segroute88's farm run failed
only these two (298/300, `build/pc/release-check/farm-1bbnsx5r/results.json`, revision 921ea021f); with them retired the farm
run passes 298/298 (`build/pc/release-check/farm-0bm9xlqb/results.json`, revision e9787bbeb). Nothing else fed on them.

**The re-root.** Seven new entries, each a live `chain: copy` save with no override and no forge, start from lane6's earned
`pcplay_chained_clozer_boss_card` (the walk onto the raised floor by inputs) instead of
`card-clozer-chained-gen-boss-join`'s forged boss-entrance join. Lane3's entries are not changed; the new ones carry their own ids.
Lane6's card differs from lane3's in the loadout: weapon slot 8, the Active Buster (`Player_work`+0x172; lane3's: 11, the Splash
Mine), flags 0x44B and 0x4C8 set (lane3's: clear), and zenny_raw 146 at the console where lane3's has 346 (196 against 356 later).
The live buster levels are the same as lane3's, 7/2/2/1 (attack/energy/range/rapid, `jev` capture of
`seg_clozer_boss_console_card`, passes 8950 and 10890; corrected in m7-segroute92-r1 from a wrong 7/4/2/3). The Change Weapon menu never moved slot 8 in probes, so the chain keeps the Active
Buster until the Machine Buster leg. The rand after each Continue differs because the cards differ (a sweep of the save pass
changes nothing), so most legs are walked live (`tools/pc/livewalk.py`) and every pass moment is rewritten as a cd moment
(`livewalk.py cdfy`; each cd-form file saves the same card byte for byte as its pass-form capture).

| Entry (press file) | Start | Leg | Result (lane3's leg) |
| --- | --- | --- | --- |
| `seg_clozer_boss_console_card` (`seg_clozer_boss_console`) | `pcplay_chained_clozer_boss_card` | area 5's two kind-19 crawlers hunted by their shots (the new HUNT `"shots": true`), area 4 by the old presses, areas 3/1/2 live | the console spot at 10852, HP 36 (18665, HP 33) |
| `seg_ch8_clozer_heal_card` (`seg_ch8_clozer_heal`) | console card | the air win and the car heal; Roll's question one page sooner, so option 2 at 12462/12474 and every later moment 12 passes later | chapter 8 at 53000, HP 96 |
| `seg_ch9_clozer_subcity1_card` (`seg_ch9_clozer_subcity1`) | heal card | Uptown area 0's kind-65 record by a live HUNT from 20400, then the old presses | stage 29 at 30948, HP 36 (30920) |
| `seg_ch9_clozer_street2_card` (`seg_ch9_clozer_street2`) | sub-city card | street 1 live (four 0x57 records, three parts, roofs A/C/B; roof C by a jump shot at the jump's top), key room 1 by the old presses | street 2 at 20288, HP 64 (17478, HP 88) |
| `seg_ch9_clozer_street3_card` (lane3's `seg_ch9_chained_street3`, unchanged) | street-2 card | the old presses hold | street 3, HP 39 |
| `seg_ch9_clozer_stage8_card` (`seg_ch9_clozer_stage8`) | street-3 card | segroute66's street-3 walker and door route live | stage 8 at 14395, HP 68, chapter 10 (17728, HP 11) |
| `seg_ch9_clozer_mb_maingate_card` (`seg_ch9_clozer_mb_maingate_card`) | stage-8 card | stage 9 area 0 and Downtown live, the rest `seg_ch9_chained_mb_maingate_card`'s cd presses: Change Weapon to slot 2 (the Machine Buster) at 13411, the sale (life max 160) | the Main Gate's entry at 22760, HP 160, zenny_raw 651 (22987; 976) |

**The ending, not re-verified on the new chain (phase 1 won, phase 2 not).** Lane3's `seg_ch9_chained_mb_ending` still reaches the title on its own chain
(unchanged, in the release check). Spliced onto the new Main Gate card (the old file's cd ≥ 45 moments), it dies in the Main
Gate's area 3 (the rand at the Main Gate: 14,152 calls against 18,817). Walked live from there, one area at a time:
- Area 3: segroute78's waypoints with a lower middle line ((-1245, -22480), (-300, -22495), (200, -22495), r 120), then (339,
  -19294), TURN 1000 and CIRCLE: area 1 at 25260, HP 144 (lane3's: 160).
- Area 1: the old cd presses hold to cd 65 (37341, as on lane3's chain); then the kind-0x57 from (-443, 1513) by AIMAT, the old
  path north with a shot dodge, the kind-61 record by the door shot first (AIMAT from (-1900, 8700)), and CIRCLE facing 2048 at
  (-1280, 9920): area 2 at 38920-39180, HP 98-110 (lane3's: 38704, HP 144).
- Area 1, again: the kind-0x57 by AIMAT from (-443, 1513) with a jump every fourth step (`R2+SQUARE 6` three times, `CROSS 4`)
  dies at 37812 with no loss (11 other rhythms and spots lose 16..128); then the path north, the kind-61 record and the door as
  above: area 2 at 39186, life 124.
- Area 2: the old file's dodge walks there are pass moments, and on the new timing they do not open the passage east (the run
  stands at (-2015, -6216)). Live with segroute84's routes (`a2p6` / `a2p9`: the nine back-and-forth dodging walks between
  (-3421, -3257) and (-2904, -3026) before the panels) from cd 67 + 882, 940 or 1,020: best 124 → 108 (`a2p6` from cd 67 +
  1,020); areas 14, 10, 13 and 15 on the old cd presses.
- Phase 1 (kind 19, life 10,240), from cd 69 + 3,644 (47453): segroute82's DODGE leg `p1_b` loses in every variant, and most
  hits are kind-52 shots, which it does not dodge. With `shot [48, 52]` (`r 900`, `hold 4`, `jy -200`, the canteen below 60),
  then P-S84-style branch rounds (each branch 70 or 160 passes before a hit, one key changed: 130, 140 and 90 runs), the
  boss dies at 54249 (branches at 48337 `hold 6` and 50007 `evade {1: 900}`) with life 8; two more rounds (40 and 25 runs) raise
  it to 48 (branches at 53585 `jy -400` and 52559 `hold 8`: the boss dead at 54167).
- Phase 2 then starts with life 48 (lane3's: 104), and the old phase-2 presses lose it (the game over at 59140; from life 8: 58060).
- **The lever:** life at the phase-1 win. More branch rounds aimed at the life at the win, not only the boss's life, and the
  last losses before phase 1 (area 2 costs 16, area 3 costs 16). Then phase 2 live, because its old presses expect 104. None
  of these walks is committed (local captures in `build/pc/segroute90/mg/`, the phase-1 win in
  `mg/rA/p0_P48337_hold6_P50007_e1900_P53585_jy-400heal0_P52559_hold8heal0`).

**Forges left.** In `seg_ch9_clozer_mb_maingate_card`'s ancestry (18 entries from `new_game`): one, `card-forest-entrance`'s
`equipment: uptown_nolife`. In `seg_ch9_chained_mb_ending`'s (19 entries): two, the same and `card-clozer-chained-gen-boss-join`'s
`stage: 19, entry: 8, pos: -1280,-769,-1344,2048`. The second goes once the new chain reaches the title.

**Redux** (black box; `jev_play.py replay --backend redux --compare`, each new file's first 4,000 presses to pass 10800 from its
start card, against a PC capture of the same; local captures in `build/pc/segroute90/redux/<leg>/`):

| File | Result |
| --- | --- |
| `seg_clozer_boss_console` | SAME to pass 10800 (1,080 state lines) |
| `seg_ch8_clozer_heal` | SAME to pass 10800 |
| `seg_ch9_clozer_subcity1` | DIFFERENT from 7050 (stage 18, the map, cd 15): x PC 97 vs Redux 85, z -980 vs -1012, rand equal (1,748); a diagonal press at 7044; Redux then misses stage 26 (377 of 1,080 differ) |
| `seg_ch9_clozer_street2` | DIFFERENT from 5830 (stage 29, cd 12): yaw PC 4092 vs Redux 0, rand equal (7,540); 490 differ |
| `seg_ch9_clozer_stage8` | DIFFERENT from 5390 (stage 29, cd 12): lock and fire PC 1 vs Redux 0, rand equal (1,238); 543 differ |
| `seg_ch9_clozer_mb_maingate_card` | DIFFERENT from 5110 (stage 8, cd 12): x PC 7040 vs Redux 7008, z 608 vs 628, rand equal (20); 510 differ |

The four differences come after the card's Continue, from the first live-walked part, with the same `rand()` count on both
sides. They show up in position, facing or lock, not in gmode as P-S84's known difference after a card's Continue does,
so whether they are the same difference is not settled. Not chased here.

**PC fixes.** None in the game or `src/pc`. The walker change (HUNT `"shots": true`) is in `tools/pc/livewalk.py`.

## P-S92 — the re-rooted chain's phase 1 won at life 64; phase 2 climbed to 5,854, not won (m7-segroute92-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_ch9_clozer_mb_dodge_phase1.press` (8,181 presses; release entry `seg_ch9_clozer_mb_dodge_phase1`) | `seg_ch9_clozer_stage8_card` | Pass 55640, area 15 at life 64: phase 1 won (the boss, kind 19, gone at 53422), phase 2's start (its boss, kind 22, has life from 55606) |

The file is one continuous run from the stage-8 card: `seg_ch9_clozer_mb_maingate_card`'s presses to the Main Gate's
entry (no save and no Continue there), then P-S90's live area legs (area 3, area 1 with the kind-0x57 jump rhythm, area 2's
`a2p6` dodges) and phase 1. No new forge or override; the inherited one is `card-forest-entrance`'s `equipment: uptown_nolife`
(in the press header). Every press fires (8,181 of 8,181 in a replay); the start card is byte-identical to the release run's
`seg_ch9_clozer_stage8_card`.

**Life, area by area** (a replay of the committed file, life read every 2 passes): the Main Gate's entry 160 (22746); area 3
160 → 144 (a hit at 24738, two steps of 8); area 1 144 → 124 (37830..37834); area 2 124 → 108 (three hits 40270..40426, a
pick-up +8 at 41874, one more at 42026); areas 14, 10 and 13 no loss; phase 1 108 → 64: five hits of 12 (48528..51152, the fifth
60 → 48), the canteen at 51302 (48 → 112), four more of 12 (51662..52884), the boss gone at 53422 (108 - 9 × 12 + 64 = 64).

**Each area leg carded? Not done, and why.** A Continue sets life from life_max (measured here: a card saved by `--save-at` at
pass 39000 in area 1 with life 124 Continues at 160 in area 1, (-1266, 9905)). Carding each area would therefore put 160 into
phase 1, but each such card is an HP join of the census kind (README rows 4a and 5: a save below full life, Continued). That is a
forge the forge-free goal does not want, so the area legs stay in one continuous run and are checked by facts (22900, 25270,
39190, 46600, 55640) instead of cards. A card at full life is honest (the Main Gate card is one); none of the areas ends at 160.

**Phase 1, climbed for life** (`build/pc/segroute92/p1`, scratch: branch rounds as P-S84/86, each branch 40 or 100 passes before
a hit with one DODGE key changed, scored by life at the boss's death plus 52 when the canteen is left for phase 2):
- base: P-S90's line, the boss dead at 54167 with life 48;
- round 1 (306 legs): `hold 4` branched at 50996 (before the canteen) wins at **64**, the boss dead at 53422; the runners-up 52
  (`r 1100` at 48612), 48;
- round 2 (170 legs, from the 64 leg, branches after 50996): nothing above 64;
- round 3 (other keys and branch distances 20/60/150, stopped after 61 of 289 legs for phase 2's CPU): best 40.
No winning leg kept the canteen. Each phase-1 hit costs 12; the 64 line takes nine.

**Phase 2 on the 64 line, not won.** The boss (kind 22, life 16,384) has life from 55606; with nothing pressed its opening charge
costs 24 at once. Legs with segroute86's final DODGE parameters (`shot [129, 50, 51]`, `mark {shot [50], r 600}`, `jumps {4: 31,
6: 52}`, the evade radii, `still {5: [[0, 60]]}`), then chained climbs (`build/pc/segroute92/p2`, scored by the boss's lowest life
while the player lives):

| line | rounds | best boss life | player |
| --- | --- | --- | --- |
| base (segroute86's parameters from 55606) | — | 14,944 | 64 → 24 at 56010, → 4 at 57262, dead at 57620 |
| c (from the base) | 6, then wider searches (branches 10..400 passes back, 14..22 keys) | **5,314** (`still {5: [[0, 60]]}` at 65234, on `hold 8` at 64886, `r 600` at 63708, c5's `jumps {6: 56}` at 63462) | hits at 57822, 59636, 60682 and later; dead at 66330 |
| d (from c1's runner-up, `r 700` at 57182) | 4 + a 110-leg wider search | 7,564 | life 4 from 57262 to 63706 |
| c, branched before its early hits (57822..60682) | 1 (60 legs) | 9,094 | every early change made a worse fight |

About 980 phase-2 legs. Gains came only from branches after the line's last hit; on line c the boss went 14,944 → 10,984 →
8,644 → … → 6,844 in six rounds, then 5,854, 5,764 and 5,314 by wider searches and two last rounds; the last round (from 65234) stopped at 5,314. The
player enters phase 2 at 64, and its hits cost 20..40 (the opening charge 40), so a line lives two or three hits.

**Forges left.** In `seg_ch9_clozer_mb_dodge_phase1`'s ancestry (19 entries from `new_game`): one, `card-forest-entrance`'s
`equipment: uptown_nolife`. The new chain still has no ending entry; lane3's `seg_ch9_chained_mb_ending` (two forges) stays the
road to the title.

**The lever.** Life into phase 2: 64 here against lane3's 104, and phase 2's hits cost 20..40 each (phase 1's cost 12). In order:
(1) the areas' 52 (area 3's 16 and area 1's 20 are single contacts the live legs could miss: segroute84's lane3 legs lost
nothing there); (2) phase 1's nine hits (branches before its first four hits won at most 52 here: an early change makes a
different fight); (3) phase 2 with a canteen kept from phase 1 (+52..64 when used at
life below 30). The HP join above would give phase 1 160, at the cost of a census row.

**Redux** (black box; `jev_play.py replay --backend redux --compare`, the file's first 4,000 presses to pass 10800 from the
stage-8 card, against a PC capture of the same; local capture `build/pc/segroute92/redux/dodge_phase1/`): `DIFFERENT, first
at pass 5110 (same to pass 5100): x PC 7040 vs Redux 7008, z PC 608 vs Redux 628`, 510 of 1,080 lines differ. These presses
are `seg_ch9_clozer_mb_maingate_card`'s, and the result is P-S90's for that file (the first live-walked part after the
card's Continue). The Main Gate part (from 22746) is past it.

**PC fixes.** None: no PC stop or wrong behaviour was seen. No tool changed.

## P-S94 — the re-rooted chain to the title: the Main Gate with no life lost, phase 2 won at life 4 (m7-segroute94-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_ch9_clozer_mb_ending.press` (18,920 presses; release entry `seg_ch9_clozer_mb_ending`, beside `seg_ch9_clozer_mb_dodge_phase1`) | `seg_ch9_clozer_stage8_card` | Pass 104400, stage 1 (the title), after phase 2 won (the boss at 0 at 70962, life 4), chapter 11, stage 27, the ending (stage 30) and the epilogue (stage 21) |

One continuous run from the stage-8 card: `seg_ch9_clozer_mb_maingate_card`'s presses to the Main Gate's entry (the file's
first 1,894 presses, as `seg_ch9_clozer_mb_dodge_phase1`'s), then every area, both phases and the ending by inputs. No card,
no save, no Continue, no override and no new forge. Every press fires (18,920 of 18,920 in a replay).

**The lever was the areas, not the fight.** P-S92 entered phase 1 at 108 (52 lost in areas 3, 1 and 2). Walked live again:

| leg | change | life | end |
| --- | --- | --- | --- |
| area 3 | P-S90's waypoints with the middle line at z -22400 / -22460 (was -22480 / -22495; lower lines meet a wall), past the two kind-67 records at (-455, -22405) and (-445, -22149) that cost 16 at 24738 (37 variants: heights, start waits) | 160 → 160 | area 1 at 25006 (was 25252) |
| area 1 | the old cd presses to cd 58 + 852; then P-S90's kind-0x57 leg (AIMAT, `R2+SQUARE 6` three times and `CROSS 4`) from (-300, 1513) at 37103 (cd 65 now comes 247 passes earlier), the path north (P-S90's `n0`), and the door's kind-61 record aimed at (-1445, 9223), where it stands on this rand (the old aim point (-1257, 9556) never hit it) | 160 → 160 | area 2 at 38464 (was 39178) |
| area 2 | the old cd presses to cd 67 + 881 (the later ones walked into kind-26 contacts on this rand), segroute84's `a2p6` live from cd 67 + 882, branched at 42401 with `dodge` r 800 / hold 8 (one kind-26 contact at 42473 cost 15 on the unbranched walk); then the old cd 68 / 69 presses for areas 14, 10 and 13 | 160 → 160 | phase 1's arena at 46164 |

**Phase 1** (kind 19) from 47041 (cd 69 + 3,643 comes 418 passes earlier than in P-S92): segroute92's base DODGE leg (`shot [48,
52]`, `r 900`, `hold 8`, the canteen below 60) and 11 variants all lose (the boss at 1,600 at best); chained branch rounds
(each branch 40 or 100 passes before a hit, one key changed: 288, 248, 20 legs, then a 168-leg wider round that found nothing
better) win it: round 1 `hold 4` at 47751 (life 12), round 2 `r 1300` at 51179 (40), round 3 `evade {1: 1600}` at 52785 (**64**).
Twelve hits of 12..16 and the canteen at 49952 (56 → 112); the boss dead by 53552. More life in did not give more life out:
the 160 line takes more hits (the fight is a new one on the new rand).

**Phase 2 won** (kind 22, life from 55746), from life 64. Base legs: segroute86's final parameters and segroute92's 5,314 leg's
(`j86`, `j92`, each with `r 600`, `hold 4`, `mark` 600): the boss at 12,334 at best. Chained rounds, scored by the boss's lowest
life while the player lives (about 830 legs):

| round | branch | the change | boss life | player |
| --- | --- | --- | --- | --- |
| c1 | 58198 | `hold` 4 | 8,194 | |
| c2 | 60696 | `r` 1300 | 6,574 | |
| w1 | 63552 | `hold` 6 | 4,684 | dies at 65756 |
| x1 | 65506 | `hold` 8 | 4,234 | |
| x2 | 66148 | `evade {6: 1400}` | 3,064 | |
| x3 | 67732 | `hold` 4 | 1,894 | dies at 68840 |
| y1 | 68800 | `jy` -700 | **0** at 70962 | lives, at 4 |

The wider rounds (w, x, y) branch 10..250 passes before each hit with 19..20 keys (`r`, `hold`, `mark` radius, the sub-mode 6
jump time, `still` on sub-mode 5, the evade radii, `jy`, kind 52 in `shot`). The winning line's hits: 64 → 40 at 57614, → 24 at
63242, → 4 at 63416; then 7,500 passes at life 4.

**Chapter 11 to the title.** No presses from 70964 to 84010. Then `seg_ch9_chained_mb_ending`'s last 18 presses (segroute47's
stage-27 walk, Roll's question, first choice), moved by +5,204 passes (its boss died at 65758, this one at 70962): stage 27 area 1
at 79654 (chapter 11), the ending (stage 30) at 85132, the epilogue (stage 21) at 99194, the title (stage 1) at 104292.

**Forges left.** In `seg_ch9_clozer_mb_ending`'s ancestry: one, `card-forest-entrance`'s `equipment: uptown_nolife`. Lane3's
`seg_ch9_chained_mb_ending` (two forges) is no longer the only road to the title.

**Redux** (black box; `jev_play.py replay --backend redux --compare`, the file's presses to pass 25100 from the stage-8 card,
against a PC capture of the same; local capture `build/pc/segroute94/redux/ending/`): `DIFFERENT, first at pass 5110 (same to pass 5100): x PC 7040 vs Redux 7008, z PC 608 vs Redux 628`, 1,940 of 2,510 lines
differ; Redux is in stage 0 at 25100 (its run left the route after the first difference). The first difference is P-S90's (the first live-walked part after the card's
Continue, the same presses as `seg_ch9_clozer_mb_dodge_phase1`'s); the Main Gate part (from 22746) is past it, so Redux does not
validate this file's new legs.

**Release check.** 307/307 with the new entry (`build/pc/release-check/farm-1v2raojz/results.json`, revision
24a7eb6eec218cc333c56eb5e312993322880222, job ir03bbto); `seg_ch9_clozer_mb_ending` PASS, all facts.

**PC fixes.** None: no PC stop or wrong behaviour was seen. No tool changed (the climb scripts are scratch,
`build/pc/segroute94/`).

## P-S96 — the last forge: an earned chain to chapter 9 with no forge; Uptown's life-8128 fight is the wall (m7-segroute96-r1)

*Historical (m7-segroute96merge, 2026-11-17): `seg_forest_earned80_card` was dropped at the merge with master; master's `card-earned-forest-604-survey` (P-S75, from `card-earned-woods-license`) is the chain's root.*

**The choice (measured first).** `card-forest-entrance`'s `equipment: uptown_nolife` forges parts 0x502, 0x505, 0x514, the third
slot 0x526 and the damage cut 0x53A..0x53C. (a) Earning them at the Uptown attack is ruled out by the game's own rules
(docs/pc-playthrough.md, the loadout-source table): 0x505 / 0x502 (3,400z / 9,600z) are offered only once the Refractor 0x528 is
owned (Cardon's reward, after the Forest card); 0x514 and 0x526 come from Roll's development of 0x570..0x573 (the Lake sub-gate,
stages 16, 9 and 8); the cut costs 9,500z + 36,000z + 120,000z. (b) Re-rooting below the Forest card:
- The forged chain on the unforged Forest card (scratch manifest, `card-forest-entrance` without `equipment`): `card-cardon-chapter4`
  dies (stage 0 at 34876, as m7-pcplay47's subsets), so all 13 legs from Cardon to `seg_ch9_clozer_mb_ending` would need walking
  again (`build/pc/release-check/run-4m0p04_8/results.json`, 5/18).
- Lane3's `card-earned-forest-604-survey` is not forge-free (its parent `card-earned-road-604-survey` sets 0x604).
- **Taken:** lane3's whole earned chain (`card-earned-cardon-arrival-survey` and its 34 dependants, Cardon to chapter 8, recorded
  with the earned loadout) on an earned Forest card with no forge. Leg count: one new card, 35 legs unchanged, then the chapter-9
  legs (sub-city 1, streets 2 and 3, stage 8, the Main Gate, both phases, the ending: 7) to walk again on the earned loadout.

**The new root.** `seg_forest_earned80_card` (start `card-road-stage10`): `config/pc_play_forest_entrance_earned80.press`, m7-pcplay47's
earned walk (the 0e07ad730 version of `pc_play_forest_entrance.press`, before m7-pcplay49 added the Downtown chest, the sale and the
Life Gauge): the Woods boss won by inputs, City Hall, Downtown, the Market, the Forest entrance at (6144, -1, 24576), yaw 2136, HP 33
of 80; saved at 47276 (`chain: copy`, no override). Flag 0x604 is clear there (the game clears it by the Forest; lane3's survey card
had it forged set). `card-earned-cardon-arrival-survey` now starts from it. Every entry of lane3's chain passes all its facts unchanged
(35/35, `build/pc/release-check/run-iks_9b5k/results.json`, scratch manifest of that ancestry), so **the chain from New Game to
chapter 8 (`card-lake-earned-life-clozer-city-heal-survey`, stage 25 area 3, HP 96) has no forge**. `card-earned-road-604-survey`
and `card-earned-forest-604-survey` stay as leaves (ids and checks unchanged).

**Into chapter 9.** `seg_ch9_earned_uptown` (start the city-heal card, no card): the first 981 presses of
`config/pc_play_seg_ch9_clozer_subcity1.press` (the forged chain's chapter-8 heal, the Main Gate visit, stage 9, Uptown, to the
R2 + DOWN pitch presses at cd 41) replay on the earned card: chapter 9 at stage 9 (13441), Uptown area 0 and its life-8128 record
(kind 65) at 19141, HP 96 of 96. The forged chain's later presses fail there (1,944 of 2,913 presses fire: dead at 19761).

**The wall: the life-8128 record on the earned loadout.** Loadout at chapter 8: buster 2/1/2/0 (parts 0x509, 0x50A), the Active
Buster armed (slot 8), life max 96, no damage cut, 850z.
- Its hits are 48 (12 after cut 3 on the forged chain): HP 96 survives one.
- Searched with `tools/pc/routesearch.py` (livewalk HUNT on kind 65 from 19160, after the file's pitch presses): 12 fixed variants
  (fire distance 500 / 900 / 1400, buster, R2 + buster, the special, R2 + the special), 64 random ones (fire 250..2200, aim, back,
  dodge radius and side, five fire sequences), then a climb (branches 40 / 120 / 300 passes before each of the first 3 hits, 6 draws
  each): the best (`fire 2118, aim 80, back 314, dodge r 452, side 0`, buster and special alternated) takes the record to **7,516**
  (612 of 8,128) and dies at 20720; the climb found no better child. Buster shots do 40, the Active Buster's 16 (in bursts).
- Bench (scratch card only, never committed): parts 0x502 + 0x505 forged onto a copy of the city-heal card (attack 7, range 0
  without 0x514) land nothing at 900..1900 (the shots expire short of the record); the forged chain's card (attack 7, range 2) lands
  90 a shot with the same leg. Range matters as much as attack here.
- For scale: the forged chain killed it in about 1,650 passes at 90 a shot with the cut; the earned rate is about 1 a pass.

**The levers measured on the way.**
- *The Machine Buster* (48 a shot every 4 passes at 2/2/0/2, Roll's development free): its part 0x55B (Downtown chest 2) is gone on
  this chain: lane3's P-S71 sold it at the Junk Shop for 320z (chest flag 0x402 set, 0x55B clear on the city-heal card; read
  from a scratch save). Keeping it means walking lane3's `life_ruins` shop leg again (then 1,660z cannot buy both 0x509 and 0x50A after
  the gauge) and the legs below it.
- *The detour itself works by inputs* (livewalk, scratch routes `build/pc/segroute96/mb/`): from the card's spot, Uptown area 3
  door 0 ((-6336, 8192), facing 1024) to Downtown (7680, 3072); Downtown by (6500, 3072), (4500, 6000), (800, 7900), (-1473, 7195),
  (-3073, 7135), (-3105, 6739) to chest 2 at (-3910, 6739) (pass 6556); back by (6500, 3072), (6000, 0) to the Market door
  ((5632, -1632), facing 0); the Market's north door ((-3584, 8800), facing 2048) to stage 27 area 2 (6144, 24576); the area 2/1
  seam walking west at z 14881 (arrival (1000, 7713)); area 1 by z 8225 ((319, 8225), (-961, 8225), (-1953, 7912), (-1569, 7368),
  (-2144, 6920), (-2144, 5800), (-2336, 4624), (-2336, 2224), (-2624, 1544)) to the support car at (-3104, 1664), CIRCLE facing 1024:
  SUPPORT opens at 14354. These are lane3's city-heal leg's own points reversed (its walk car → Market → Downtown → Uptown).
- *Money:* 850z. The Life Gauge at 96 costs 1,000z, the canteen 650z, 0x505 3,400z, 0x502 9,600z, the first cut 9,500z.
- *Other weapons:* the Powered Buster (256 a shot, 35 passes; part 0x559 in stage 9 area 7, not reached by any route yet), the
  Splash Mine (owned, 64 a shot, 62 passes).

**The Machine Buster branch is lever (1), and it is on master already.** Master's m7-pcplay56..60 (lane6) walked lane3's chain again
from `card-lake-earned-boat1-won-survey` with the Blumebear Parts kept (`card-lake-earned-machine-buster`, then `card-lake-earned-mb-ruins`
.. `card-lake-earned-mb-street3`: 35 entries): Uptown won (`mb-uptown-win`), sub-city 1, streets 1 and 2 and key rooms 1 and 2 by
inputs, to street 3's arrival at life 96. Their headers name one inherited forge, `card-earned-road-604-survey`'s 0x604, which reaches
them only through `card-earned-cardon-arrival-survey`'s old start. On this branch's re-root those 35 entries (master's manifest text and
press files, unchanged, in a scratch manifest beside this branch's ancestry: 45 entries) **pass every fact**:
`release-check: PASS (45/45 milestones)`, `build/pc/release-check/run-lhxhnd8o/results.json` (revision 28a2f24fa plus that scratch
manifest; the copies are not committed, they are master's). So once this branch is merged, master's chain **from New Game to street 3
of sub-city 1 (chapter 9) has no forge**: nothing to re-record, the re-root does it.

**Street 3 on that loadout (the next wall).** The card at street 3's arrival (stage 29 area 2, (512, 5376), life 96 of 96, the Active
Buster, buster 2/1/2/0, no damage cut) meets two cars (kind 0x48, life 768 each), the train (pool b, kind 20, life 2,560) and seven
records (four kind 0x37 at 672, three kind 3 at 448): about 7,500 life in all. The forged chain's street-3-to-stage-8 file
(`config/pc_play_seg_ch9_clozer_stage8.press`) dies on it (96 → 24 by 6381, a game over later; every hit 40 here). Searched:
- segroute66's street-3 walker (`build/pc/segroute66/live3b.py`, the forged chain's own decider) live on that card, 8 fixed and 48
  random parameter sets (danger 500..1,000, close 350..800, waypoint radius 600..1,500, back 500..1,800, the 0x37 fight on or off,
  buster or special): every run dies or survives without a kill; the best (`r23`: danger 800, close 600, haim 60, wr 1,100,
  hfar 900, back 1,400, z1 3,000) lives to 10,500 at life 16 with all seven records up (about 2,300 of their life taken).
- `tools/pc/routesearch.py beam` (lane6's street-2 method; this task adds `foe_dmg(kind, ...)`, the damage summed over every record of
  those kinds, to its score names): a HUNT leg redrawn every 300 passes (targets 0x37 + 3, the cars, the train or all; fire distance
  400..2,200; aim; buster, special or both; a back step; three shot dodges), 24 draws a slice, the best 4 kept, scored
  `foe_dmg(55, 3, 72, 20) + 30 * hp` (run b1, 792 candidates, passes 5,100..15,000), then a second run on the cars and the train
  (b2, 672 candidates, `3 * foe_dmg(72) + 2 * foe_dmg(20) + foe_dmg(55, 3) + 12 * hp`, to 13,500). b1 stays alive at life 96 and
  takes 300..1,000 from the records every slice, but **kills nothing**: at 15,000 the lists hold nine records (four kind 3), all
  near full life, so they come back faster than 40 a shot takes them. b2 lands nothing on the cars or the train (score 1,152 = life
  96 every slice). A third run focused one record (b3, from b1's best at 15,000, 600-pass slices, scored on the lowest kind-3
  life plus a kill bonus): it kills one kind-3 record at 15,598 but at life 16 (80 lost), and by 18,000 two lines of 24 live at life 4
  with no second kill. The wall is the weapon, not the route: street 3 needs the Machine Buster (or attack parts) selected.

**Forges left.** On the title-reaching entry `seg_ch9_clozer_mb_ending`: one, `card-forest-entrance`'s `equipment: uptown_nolife`
(unchanged). On the new earned chain to chapter 9 (`seg_ch9_earned_uptown`), and, after the merge, on master's Machine Buster branch
to street 3 (`card-lake-earned-mb-street3`): none.

**Next approach.** Street 3 to stage 8 on the earned Machine Buster card, then stage 8 to the Main Gate (the Life Gauge and the
sale, as `seg_ch9_clozer_mb_maingate_card`), the Main Gate's areas and both phases, all without the damage cut (the forged chain's
phase 2 was won at life 4 *with* cut 3). Levers: the Machine Buster selected at the support car before sub-city 1
(`card-lake-earned-mb-heal-terminal-machine` exists on master; the Uptown win and streets 1-2 would need walking again with it), or
refractor money for the cut (9,500z for the first) and attack parts.

**Redux** (black box; `jev_play.py replay --backend redux --compare`, the new file's presses to pass 10000 from the
`card-road-stage10` card, step 50; local capture `build/pc/segroute96/redux/`): `DIFFERENT, first at pass 5150 (same to pass 5100):
x PC -2089 vs Redux -2088`, 63 of 200 lines differ; the same prefix as `card-forest-entrance`'s (row 37's presses, m7-pcplay47).

**PC fixes.** None: no PC stop or wrong behaviour was seen. `tools/pc/routesearch.py` and its test are master's, unchanged.

## P-S96 r2 — the Machine Buster selected by inputs in chapter 9; street 3 is still the wall on the earned loadout (m7-segroute96-r2)

**Review P2 (the re-rooted chain's descendants).** Since r1, `card-earned-cardon-arrival-survey` roots on `seg_forest_earned80_card`.
The descendants' check evidence in `config/release_milestones.yaml` now reads "no inherited forge since m7-segroute96 (re-rooted on
seg_forest_earned80_card; historical, the Woods 0x604 forge via card-earned-road-604-survey)" (or "... the 0x604-only survey forge").
Their press headers keep the old lines, marked "Historical, before m7-segroute96". `routelint --fix` wrote `# Inherited forges: none`
on 46 files. The three shared files (`key2room_out`, `subcity_street2`, `subcity_key2room`) name `seg_lake_takeoff_join_card`'s forge,
because a forged chain also uses them. The 0x604 survey leaves keep their disclosures. `routelint --range`: 0 findings.

**The Machine Buster before street 3 (new leg).** `seg_ch9_mb_detour` (`config/pc_play_seg_ch9_mb_detour.press`, after lane6's
street-2 and key-room-2 files, from `card-lake-earned-mb-street2`):
- It leaves the street-3 walk in st05 and goes on to the Downtown support car (stage 27 area 1, (-3168, 1655), yaw 1024).
- Change Weapon puts the Machine Buster in the special slot (wsel 8 -> 2 at 22621).
- It comes back by the decoded door lists (`build/pc/segroute20/st1b-doors.json`, `st09-doors.json`; local) to street 3's arrival
  at 27001, at life 88 (8 lost in stage 9 area 0), with 303z and Machine Buster energy 128.
- No card: the leg ends at no game save. No forge.

**Street 3 on that state (not cleared).**
- Plain hunts (`routesearch.py sweep`, HUNT on kinds 0x37/3 with R2+TRIANGLE or TRIANGLE, fire 250..700, with and without a dodge)
  all die by about 28,600. The best does 432 damage and uses about 30 of the 128 energy.
- A beam (`routesearch.py beam`, 400-pass slices, 16 draws, best 4, buster / Machine Buster / both, the cars, the train or the
  records, scored on `foe_dmg(55, 3, 72, 20) + 30 * hp + 3 * sp_energy`) holds life 88 but lands nothing after 28,100. Its energy
  falls from 128 to 48 by 28,900.
- Segroute66's street-3 decider (`build/pc/segroute66/live3b.py`) with r1's best parameters (`r23`) and the Machine Buster on the
  small records ran 8 sets (R2+TRIANGLE or TRIANGLE, back 730 / 1,400, danger 600 / 800). All die (life 88 -> 0 at passes
  28,932..29,982; o4 also ends at 30,708 on a decider ZeroDivisionError). Corrected in segroute97 (review P2) from the record-life
  transitions in the retained `build/pc/segroute96/r2/l3/o*/probe.log`: per attempt the damage dealt is 1,480 / 400 / 256 / 616 /
  1,448 / 400 / 760 / 1,016. Six of the eight hit the train (`b0`, 2,560 -> 2,520 four times, -> 2,360 in o0 and o4) and the second
  car (`f2`, 768 -> 728, -> 568 in o0 and o4); the rest goes to the 0x37 and kind-3 records. The best (o0) still leaves about 6,600
  of the listed life below.
- **The wall is the earned damage.** The listed set holds 8,128 life: two cars of 768, a train of 2,560, four 0x37 records of 672
  and three kind-3 records of 448, and the cars add small records at every window. The earned buster is attack 2; the forged chain
  had attack 7 (90 a shot). The Machine Buster does about 15 damage per energy point, and its 128 points (about 1,900 damage) refill
  only at the support car. Street 3's north door is shut during the fight, so the car cannot be reached mid-fight.
- Zenny for attack parts is far off. Six kind-3 kills in stage 9 area 0 on the car route pay 15z (303 -> 318), against the 3,400z
  for 0x505.

**Forges left.** None on the earned chain to street 3 (`seg_ch9_mb_detour`, `card-lake-earned-mb-street3`). On the
title-reaching entry `seg_ch9_clozer_mb_ending`: one, `card-forest-entrance`'s `equipment: uptown_nolife`, unchanged.

**Levers (next).**
1. Attack parts or a damage cut earned before chapter 9: money from sales (the census in `docs/pc-playthrough.md` stops at the
   Forest) or a part found in a stage.
2. Machine Buster energy: if its development level raises the energy, develop it further at the car.
3. Street 3 split around the car: not possible while the north door is shut.

**Redux** (black box; `jev_play.py replay --backend redux --compare`, the leg's three files to pass 27400 from
`card-lake-earned-mb-street2`, step 50; local capture `build/pc/segroute96/r2/redux/`): `DIFFERENT, first at pass 5200 (same to pass 5150): z PC 6304
vs Redux 6272, yaw PC 3890 vs Redux 3886, rand_calls PC 820 vs Redux 819`, 446 of 548 lines differ. Redux is in stage 0 at 27400:
its run leaves the route after the first difference. The first difference is in lane6's street-2 file (the inherited prefix), long
before the new file's presses (from about 18,100), so the new file is not compared on its own.

**PC fixes.** None.

**Release check.** All entries PASS 343/343 on e917a626c (farm; `build/pc/release-check/farm-69dh3es8/results.json`, local
`run-uk9bgx37/results.json`).

## P-S97 — lane6's street-3 to Main Gate legs on the forge-free chain; the fight on lane6's earned door card, not won (m7-segroute97-r1)

**Review P2 (segroute96 r2).** The live3b bullet above now gives per-attempt damage from the retained record-life transitions
(1,480 / 400 / 256 / 616 / 1,448 / 400 / 760 / 1,016; six of eight hit the train or the second car), and the census sum (8,128).

**Lane6's legs replayed on the forge-free chain.** A scratch configuration of my ancestry plus lane6's street-3, key-room-3 and
Junk Shop legs (lane6 tip bc4803473) passed 42/42 before the merge: street 3 cleared (flags 0x68 and 0x618 at pass 28820, life 36,
3,180z), key room 3 at (3615, -512) at 30140. Two merges of master brought lane6's pcplay61-65 legs in (bc4803473, then 302968408 with
`card-lake-earned-mb-maingate-door` and `seg_lake_earned_mb_maingate_arena`). `routelint --entry ID --fix` wrote
`# Inherited forges: none` on their 12 press files; their evidence names the old Woods 0x604 forge as historical. Before the second
merge, the same scratch method generated the door card on this chain: PASS 40/40 (run-huceol59).

**The loadout by inputs.** On the door card (life 112 of 112, canteen 3/3, 2,980z, buster attack 2 from 0x509 + 0x50A), the START menu
re-equips the owned Power Raiser (0x50D) in place of the Sniper Unit: Buster Parts, Equip, the first slot, RIGHT, CROSS. The buster
attack becomes 3 (parts bytes 14 and 11) at pass 5540; the menu is closed at 5640. Lane6's turn + CIRCLE presses, 540 passes later,
enter the arena (area 15) at 8790; the boss wakes at 9664 at life 112.

**Phase 1 (kind 19, life 10,240).** On a scratch search card (the forged ending's area-2 save with a transplanted loadout: life
112 of 112, buster attack 3, but also the **Machine Buster selected (wsel 2) at special energy 128** and an empty canteen of max 4;
`zenny_raw` 701) the DODGE walker climbed (`routesearch climb`, evade.1 900, hold 4, r 1300) to a phase-1 win at about pass 20,800 at
life 32. On the real door card (the **Active Buster, wsel 8, special energy 31**, canteen max 3) the canteen heals (+48 at life 16),
but the boss's 48-life hits (no damage cut on the earned loadout; the forged chain's cut 3 made them 12) leave the best climb
(clr1 r5/P14182_v04: hold 4, r 900, evade.1 1600, heal.below 20) with the boss at 4,240 and the player alive at life 16 when the
32,000-pass search cap ends the run (a cap, not a death).

**Phase 2 (kind 22, life 16,384).** Searched only from the scratch card's phase-1 win (life 32); the hits are 96 to 192, so any hit
kills. A sweep then a 10-round climb (hold 4, r 600, evade.6 1000, jy -700) brought the boss to 3,280 at the 45,000 cap; a further
climb to 62,000 (cl_p2b) won it: the boss at 0 at pass 51,902, life 24 (correction, m7-segroute98: this section first said 3,280).

**The scratch wins are search evidence only, not a controlled comparison.** The scratch card differs from the earned door card in
more than attack and life: weapon selection, special energy, canteen capacity, zenny and the rand all differ. In none of the three
captures does the special energy change (128, 128 and 31 from start to end), so no run fired the special weapon. The weapon slot is
therefore not shown to matter to the damage race, but neither is it shown not to: a claim about the earned fight must use the earned
card's own runs.

**The levers.** The fight is a damage race the earned loadout loses by a margin: the damage cut (0x53A, 9,500z) would quarter every hit
and the Machine Buster's dodging already holds for thousands of passes. The Blaster Unit (0x505, 3,400z) gives attack 4 with 0x50D; the
door card has 2,980z, so 420z more by inputs (refractor sales or enemy drops before the Main Gate) buys it. More life (a second Life
Gauge) or a spare canteen widens each phase. The next approach: earn 420z on the way, buy 0x505, and climb both phases again from the
door card.

## P-S98 — phase 1 won on lane6's earned door card; phase 2 climbed to 1,648, not won (m7-segroute98-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_lake_earned_mb_maingate_phase1.press` (4,399 presses; release entry `seg_lake_earned_mb_maingate_phase1`) | `card-lake-earned-mb-maingate-door` | Pass 18762: phase 1 won, the boss (kind 19) at 0 at 18760, life 16 of 112 |

**The canteen is one heal, not three.** `canteen 3/3` is three units of 16 life used together: one use takes it from 3 to 0 and life
from 16 to 64 (segroute97 swr/v005 at 11152; the winning line at 12554). The life budget for the whole fight is 112 + 48 = 160, against phase 1's 48-life hits (contact 64) and
phase 2's 96..192.

**Why segroute97's best "lived" to its cap.** clr1 r5/P14182_v04 (boss 4,240, life 16 at the 32,000 cap) did not survive: its
DODGE leg's heal (`heal.below 20`) fired at 14830 on an empty canteen, the START menu's message stayed open (gmode 4, msg 14/15) and
the walker tapped CROSS on it until the cap, with the game paused. Raising the cap to 60,000 (climb `c1`) changed nothing: every child
froze the same way. Not a PC fault: the spec's heal had no canteen left to use.

**Phase 1 won.** Climb `c2` from P14182_v04 with the heal removed (`heal: null`), `--backs 40,100,200,400`, grid hold 3/4/6, r
600/900/1300, evade.1 900/1600: seven rounds (boss 4,240 → 0), each branching before the next hit. The winner, r7/P18094_v08 (hold 4,
r 900, evade.1 900, no heal), brings the boss to 0 at 18760 at life 16, attack 3, the Active Buster (wsel 8, energy unchanged: the
special weapon is never fired). Hits taken (a PC replay of the file, `rp1`): 112 → 64 at 10088, → 16 at 12404, the canteen at
12554 (→ 64), → 16 at 14742; none after. The replay ends at 18800 at (680, -278), life 16, as the live run.

**Phase 2 (kind 22, life 16,384) not won.** It is present from 20932 (the scratch fight's offset, 2,172 passes after the phase-1
death). Phase 2 starts at life 16, the phase-1 endpoint; a 48-point hit kills from there, an 8-point one does not. A sweep from 20932 (16 variants) dies at once (best 14,656). Climb `cp2` (branch-before-each-hit,
192 children a round, grid hold/r/jy/evade.6) from the best (hold 6, r 600, jy -700, evade.6 1400), eleven rounds: the boss
14,656 → 12,256 → 10,624 → 7,744 → 7,168 → 5,680 → 5,200 → 4,480 → 3,472 → 2,272 (r10/P38886_v12: hold 4, r 600, jy -500, evade.6
1000; life 8 at its branch 38886, fatal hit at 41310 (8 → 0), the run ends at 42146). The chain lost 8 life in
round 4 (r4/P29208_v24: 16 → 8 at 29828); every later round branches at life 8. Round 11's "best" was a hold-3 run cut short (below). Climb `cp3` (holds 4..8 only) from r10: 2,224, life 8
at its branch, dead 34 passes later, so no branch point of 40 or more fitted and the climb stopped. Climb `cp4` from r10 with
branch points 40..2000 passes before the hit (384 children): **1,648** (r1/P40310_v14: hold 5, r 600, jy -700, evade.6 1000; life 8
at its branch 40310 and still 8 at boss life 1,648 at 41284, fatal hit at 41286 (8 → 0), the run ends at 42422). Stopped there at the end of the time box (about 3,500 search runs in phase 2).

**Next.** (Done in P-S103, m7-segroute103: phase 2 won at life 56 from P-S101's life-64 phase-1 line, by a climb over `evade.1/2/3/4` and `jumps.4/6`.) Phase 2 needed about 1,650 more damage from the best branch, which carries life 8 (phase 2 itself starts at 16); the
next hit of 8 or more kills. Levers, cheapest first: more `cp4` rounds (each
round gains 500..1,000; branch points far before the hit help when the player is already low); a phase-1 line that ends with more
life (the canteen used later, or one hit fewer: phase 1 took three); attack 4 (lane3's Blaster Unit door card,
`card-lake-earned-mb-maingate-door-blaster`, m7-segroute99), which shortens both phases by a quarter; a Life Gauge (3,000z at max
112, 20z more than the door card's 2,980z): max life 112 → 128, +16, so the phase-1 budget with the one-use canteen (+48) is
176 instead of 160. Three 48-point hits then leave 32 instead of 16 (a fourth still kills): the gauge buys margin in phase 2,
not one more phase-1 hit.

**Tool fix.** A `hold` of 3 in a grid made the walker reply `A RIGHT 3`, which the game refuses (`JEV_MIN_HOLD` 4: "bad reply"); the
run stopped at once without its next hit and was ranked alive and best (cp2 round 11). `routesearch.py` now refuses a hold below 4
before anything runs.

**Forges.** None: the entry's ancestry is lane6's forge-free chain to the door card (`# Inherited forges: none`). The title's ancestry
is unchanged (`seg_ch9_chained_mb_ending`: `card-clozer-chained-gen-boss-join`'s stage/entry/pos, `card-forest-entrance`'s
equipment; `seg_ch9_clozer_mb_ending`: `card-forest-entrance`'s equipment).

## P-S101 — phase 1 won at life 64; phase 2 from 64 climbed to 4,288, not won (m7-segroute101-r1)

**The new leg.** `seg_lake_earned_mb_maingate_phase1_life64` (`config/pc_play_seg_lake_earned_mb_maingate_phase1_life64.press`,
frames 18020; `seg_lake_earned_mb_maingate_phase1` is kept): segroute98's file with one hit fewer. Its presses are P-S98's to 14542;
then routesearch climbs `c1`..`c5` (build/pc/segroute101) with a score that counts the boss damage done before life first drops
below 40 (`first_below('hp', 40)`), and a kill with no such drop as 100,000 + 1,000 × the life at the kill (`at('hp', foe_dead(19))`).
The climbs stalled at a hit near 16258 (boss 2,032 left): the boss's act 4 fires homing shots (kind 129) and the leg had no evade for
act 4. With `evade.4` and `jumps.4` in a random draw (`c5`, seed 5, 48 draws, backs 40..800), three rounds won it: r3/P17470_v21
(hold 4, r 1115, jy -454, evade.1 1431, evade.4 865, jumps.4 35, no heal) brings the boss to 0 at 17980 with life 64. A PC replay of
the file (`rp64`, to 18020): 112 → 64 at 10088, → 16 at 12404, the canteen at 12554 (→ 64), no hit after; it ends at (653, 298),
life 64, canteen 0/3, as the live run. Redux (black box) against a PC capture of the same file, 9600..15000 step 10:
`cross-check: SAME to pass 15000 (541 state lines compared)`, past the first changed press (14542).

**Phase 2 from life 64, not won.** Kind 22 (life 16,384) is the live record from 20158 (a stale life-0 record of kind 22 stands
before it; a run from 20152 scored that as a kill). A sweep from 20160 (24 variants): best v002 (hold 4, r 600, jy -700, evade.6
1000), boss 12,880, life 64 → 0 at 23358 in one hit. **A phase-2 hit takes 8 or kills**: in the kept phase-2 logs (90 of
`cq1`, 10 of the sweep) the hits are 64 → 0 (70), 56 → 0 (24), 48 → 0 (6), 64 → 56 (10) and 56 → 48 (6). So life 64 buys a few
8-point hits over life 16, not a 48-point margin. Climb `cq1` from v002 (192 children a round: hold 4/5/6, r 600/900, jy -500/-700, evade.6 1000/1400, backs
40..2000): 12,880 → 11,152 → 8,800 → 7,264 → 6,304 → 6,112 → 5,968 → 5,392 → **4,288** (r8/P35630_v05: hold 4, r 900, jy -500,
evade.6 1400; life 56 at its branch 35630, fatal hit at 37384 (56 → 0), the run ends at 38192); round 9 found nothing better.

**Next.** Phase 2's walls are one-hit kills at any life seen here, so the lever is not life but dodging: the phase-1 lesson (an act
the leg had no evade for) says to search `evade.2/3/4/1` and `jumps.4/6` (the phase-2 leg sets them, never searched) in a random
climb from r8/P35630_v05, and to continue P-S98's cp4 chain (boss 1,648) the same way. Attack 4 (lane3's blaster door card) still
shortens the fight by a quarter.

**Tool.** `routesearch.py` names: `at(field, pass)`, `first_below(field, value)`, `hit_list`, `foe_min(kind, before)`, and `next`,
`any`, `all` in an expression (tests in `tests/test_routesearch.py`).

**Forges.** None (`# Inherited forges: none`; the same start as P-S98). The title's ancestry is unchanged (P-S98's list).

## P-S103 — phase 2 won at life 56 on lane6's earned door card; the chain on to chapter 11 (m7-segroute103-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_lake_earned_mb_maingate_mb_won.press` (16,759 presses; release entry `seg_lake_earned_mb_maingate_mb_won`; an unmodified generated card at 54590, added in m7-segroute108) | `card-lake-earned-mb-maingate-door` | Pass 54580: stage 27 area 1 (from 54180), chapter 11, life 56 of 112, attack 3 |

**The leg.** P-S101's file (`seg_lake_earned_mb_maingate_phase1_life64`, phase 1 won at 17980 with life 64, the canteen used) to its
last press, then phase 2 (kind 22, life 16,384, the live record from 20158). One hit in phase 2: 64 → 56 at 34800. The boss reaches 0 at
**45486 with life 56**; R2+SQUARE every 2 passes from 45488 to 45700 (lane3's finding in m7-segroute102: the record at 0 fights on until it
is hit again), then the scenes with no input to stage 27 area 1 at 54180, chapter 11. Attack 3 throughout (the owned Power Raiser,
re-equipped in the START menu at the arena).

**The search.** Climb `cr1` (`routesearch.py climb`, branch before each hit, backs 40/100/200/400/800/1400, 32 random draws a round,
seed 103; score `2 × (16,384 − boss life) − 400 × hits`, a kill 100,000 + 100 × life) from P-S101's best (cq1 r8/P35630_v05, boss
4,288). It drew the keys the phase-2 leg set but never searched (`evade.1/2/3/4`, `jumps.4/6`) beside `hold`, `r`, `jy` and `evade.6`.
Boss life by round: 4,000 → 3,088 → 2,704 → 2,320 → 1,360 → 928 → 352 → **0** (r8/P44388_v07; 1,344 runs, 162 min). Winning
parameters: hold 4, r 1076, jy -408, evade.1 2780, evade.2 1795, evade.3 2851, evade.4 1585, evade.6 1098, jumps.4 21, jumps.6 47.
P-S98's cp4 chain (boss 1,648 at life 8) was not continued: not needed.

**Replays.** A PC replay of the file (`rw1`, step 10, to 55000) gives the run's figures above and ends at (-3648, -135), the place
lane3's attack-5 win ends (`seg_lake_earned_mb_maingate_omega_mb_won`, m7-segroute102, from its own door-omega card). The search ran
from segroute97's door card; the release check plays the entry from master's re-cut door card (m7-pcplay66), on which the life-64
phase-1 entry passes with every fact (release check at the merge, 364/364).

**Attack 4/5.** Master holds lane3's `card-lake-earned-mb-maingate-door-blaster` (m7-segroute99; attack 5, life 96 of 96, no canteen).
At attack 5 phase 2 is 256 shots instead of 512 at attack 3, so a leg from it is about half as long in both phases. Lane3 won both
phases at attack 5 in m7-segroute102 (not yet on master, from its door-omega card), so it was not repeated here.

**Forges.** None: lane6's forge-free chain to the door card (`# Inherited forges: none`). From m7-segroute108 until m7-segroute110 the
release entry saved an unmodified generated card at 54590, whose one child was P-S108's ending (`seg_lake_earned_mb_maingate_ending`).
P-S110 retired both: the leg now saves no card, the ending entry and its press file are deleted, and the current route from the door
card to the title is P-S110's `seg_lake_earned_mb_maingate_through`. The title entries are unchanged.

## P-S108 — chapter 11 to the title by inputs from decomp's Machine Buster win (m7-segroute108-r1)

**Historical** (retired by m7-segroute110): the win card and `seg_lake_earned_mb_maingate_ending` are gone from the manifest, and the
commands below no longer run. The current route and census: [P-S110](#p-s110--the-machine-buster-win-and-chapter-11-to-the-title-in-one-run-the-win-cards-join-retired-m7-segroute110-r1).

| Segment | Start | Verified end |
| --- | --- | --- |
| `seg_lake_earned_mb_maingate_mb_won` (P-S103's leg, unchanged presses) now saves a card (`card: generate, at 54590, chain: copy`) | `card-lake-earned-mb-maingate-door` | Pass 54590: the card, stage 27 area 1, life 56 of 112 |
| `config/pc_play_seg_lake_earned_mb_maingate_ending.press` (24 presses; release entry `seg_lake_earned_mb_maingate_ending`, no card) | `seg_lake_earned_mb_maingate_mb_won` | Pass 25750: the title (stage 1), chapter 0, life 80 (the title's own) |

**The card.** P-S103's leg saves at its own end, in scene `48`'s hand-over in stage 27 area 1, as lane3's m7-segroute104 did from its
attack-5 win (no save point is reachable in chapter 11: Roll's first choice starts the ending at once). It is the live state of that pass,
saved by `pc_game --save-at` (no stage, entry or position override). State line at 54589 (`build/pc/segroute108/gen/probe.log`, the run's
last line before the save; `build/pc/segroute108/gen/gen.log`: `saved BASLUS-00603-DASH00 on card 1 at pass=54590 ... stage=27 ...
result 0`): stage 27 area 1, (-3648, -1, -135), yaw 2048, life 56 of 112, chapter 11 (pending 11), 2980z (`zenny_raw` 298), attack 3
(part0 14, part1 11, part2 0), canteen 0 of 3, special-weapon energy 0. Place and life are those of the Ω branch's card (49390); Zenny,
weapon and parts are this branch's own.

**The leg.** lane3's `config/pc_play_seg_lake_earned_mb_maingate_omega_ending.press` (P-S104) replayed unchanged, **shift 0**: the
Continue from this card gives the same timings (stage 27 at 4940, in play at 5100), so every press lands where it did (same
`input_sha256`). The card's Continue (six title presses), then decomp's m7-segroute47 stage-27 presses from pass 5400 (UP+RIGHT, UP,
UP+RIGHT, R1, CIRCLE, eleven CROSS, two CIRCLE; the last at 5562). No new presses were needed.

| Pass | State (`build/pc/segroute108/try1/probe.log`, step 10, unless named) |
| --- | --- |
| 4940 | stage 27 area 1 (the Continue), life 112 of 112 (the card holds 56), chapter 11, 2980z, attack 3 |
| 5100 | in play (`gmode` 3) at (-3648, -135) |
| 5420 | in front of Roll at (-3408, 441) |
| 5428 / 5538 | her message / her question (`build/pc/segroute108/roll/probe.log`, step 2); `sel` 0, the first choice |
| 6540 | stage 30 (the ending), areas 3, 1, 2, 1, 5, 3 (6670 .. 10190) |
| 20600 | stage 21 (the epilogue) |
| 25610 | chapter 0 |
| 25700 | the title (stage 1), life 80 (the title's own) |

All 24 presses went down (`build/pc/segroute108/try1/pc_game.log`). Life is 112 from 4940 to 25610: no hit is taken in chapter 11.

**State identity.** The new leg starts from a card saved on this branch (not a re-rooted card). Saved gameplay state against the win
leg's end (54580/54589): place (stage 27 area 1, (-3648, -135)), Zenny, weapon, parts, canteen and chapter agree across the
Continue; of the saved fields only life changes (56 -> 112 at 4940). Scene-load fields, not saved state, differ while the Continue
loads: `win` 46 -> 20, `gmode` 3 -> 1, `step` 2 -> 0 at 4940; at 5100 `win` and `gmode` agree with 54589 again and `step` stays 0.

**Forges.** None. The census at the time (`--chain` on the deleted ending entry): 39 entries, 0 forge, no override; the joins
are the chain's saves (`chain: copy`), the new one `seg_lake_earned_mb_maingate_mb_won` at 54590 (56 -> 112 at the Continue).

## P-S109 — the earned chain is the release chain (m7-segroute109-r1)

**Historical** (superseded by m7-segroute110): the chain below ended in the ending entry P-S110 deleted; the release chain is now 38
links with 8 joins, census command and figures in [P-S110](#p-s110--the-machine-buster-win-and-chapter-11-to-the-title-in-one-run-the-win-cards-join-retired-m7-segroute110-r1).

With P-S108's ending leg, the chain `new_game` → … → `card-lake-earned-mb-maingate-door` → `seg_lake_earned_mb_maingate_mb_won` →
`seg_lake_earned_mb_maingate_ending` reached the title by inputs with no forge: the census on that chain (`--chain` on the ending entry, `--life-max 80`)
printed "39 entries; 0 forge", and no link had an override.
`docs/playthrough/README.md` ("The chain that reaches the title") now names it as the release chain, with the full census table
(9 joins below life_max and their owners) and the heal chain kept below it as historical, its 29 now-redundant entries listed
(they stay in the manifest). The one join on this chapter's legs is the win's card (54590, life 56 of 112, the Continue gives
+56); its lever is one run from the door through the win to the title, as lane3's m7-segroute105 did on the Omega branch.
`tests/test_release_check.py` (`test_segroute109_release_chain_new_game_to_the_title_has_no_forge`) walks the links and asserts
0 forge keys on each and the title at the end.

## P-S110 — the Machine Buster win and chapter 11 to the title in one run; the win card's join retired (m7-segroute110-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_lake_earned_mb_maingate_through.press` (16,777 presses; release entry `seg_lake_earned_mb_maingate_through`, frames 77400, no card) | `card-lake-earned-mb-maingate-door` | Pass 77300: the title (stage 1 from 77220, chapter 0, life 80 as the title sets it) |

**Before:** `seg_lake_earned_mb_maingate_mb_won` saved a card at 54590 (stage 27 area 1, chapter 11, life 56 of 112, P-S108);
`seg_lake_earned_mb_maingate_ending` Continued from it, and the Continue set life 56 -> 112 (a join of +56, row 38 of the release
chain's census, `README.md`).

**After:** one leg from the door card to the title with no card between, as lane3's m7-segroute105 did on the Omega branch
([5](5-omega-route.md), "The join retired here"). Its first 16,759 presses and first three checks are P-S103's win leg, unchanged
(that leg stays in the manifest, now without its card). The live run then idles in stage 27 area 1 (from 54180) until the game loads
stage 27 again at 56490 (a CD read: the CD counter is 36 from pass 54330, 36 at 56480 and 37 at 56490), which sets life 56 -> 112 with no input. P-S108's 18 stage-27 presses follow, moved by
+51550 so that they start 460 passes after that load, as they started 460 passes after the Continue (5400). Figures
(`build/pc/segroute110/t1/probe.log`, one sample every 10 passes): Roll's message at 56980, her question at 57090, stage 30 at
58060, stage 21 at 72130, the title (stage 1, life 80) at 77220. Life 112 from 56490 to the title, with no hit.
Evidence: /home/chris/MML1-decomp/build/pc/segroute110/t1/probe.log passes 56490-77210: hp=112 hits=0 buster_attack=3 hp_max=112
Evidence: /home/chris/MML1-decomp/build/pc/segroute110/t1/probe.log: hp@56480=56 hp@56490=112 stage@77220=1

**State identity** (no card is re-rooted; for the record). The state line at pass 56500 against the old Continue's at pass 5100
(`build/pc/segroute108/try1/probe.log`, P-S108's ending leg from the win card): every field equal except the CD counter (37 / 12),
`rand_calls` (75480 / 0) and `step` (2 / 0: the old Continue is still loading at 5100, as on the Omega branch). Place (-3648, -135),
yaw 2048, chapter 11 / pending 11, 2980z, attack 3, part0 14, part1 11, wsel 8, canteen 0 of 3, life 112 of 112 and all the flag
columns are equal. Later lines, aligned by the shift (through pass = old pass + 51550): the loads run 10 to 30 passes ahead. Paired
samples, through / old (old pass + 51550): stage 30 at 58060 / 58090, in play (`gmode` 3) 58160 / 58190; stage 21 area 1 settled
(`gmode` 3) at 72200 / 72230; the epilogue text appears at 75570 / 75600 and clears (the last text event) at 77130 / 77160; the title
(stage 1) at 77220 / 77250, settled (`gmode` 3) at 77270 / 77300. The epilogue's area switches are 30 passes ahead likewise. **One difference in play:** the facing after
the R1 turn in front of Roll, yaw 2260 here against 2332 in the old Continue (56980-58050 / 5430-6500). The old run's R1 (4 passes)
spanned 9 vblanks against 8 here, a slow pass; holds of 5 and 6 passes give 2404 and 2476 (`build/pc/segroute110/t3`, `t2`), so
none of the measured holds (4, 5 and 6 passes) gives 2332, and the reused presses were kept unchanged. The talk, the first choice and every later scene are the same.
Yaw is not saved anywhere on this leg (no card follows; the title resets the state).

**Retired:** the win card (`card:` of `seg_lake_earned_mb_maingate_mb_won`), the entry `seg_lake_earned_mb_maingate_ending` and its
press file. The release chain is 38 links with 8 joins below life_max when m7-segroute110 wrote this (5 since m7-uptown2 and
m7-segroute111: [README](README.md) "Totals"; `tools/pc/forge_census.py --chain
seg_lake_earned_mb_maingate_through --life-max 80`: "38 entries; 0 forge"). Tests: `tests/test_release_check.py`
(`test_segroute110_machine_buster_to_the_title_in_one_run`; `test_segroute109_...` walks the 38 links).
