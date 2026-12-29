# Ahead of the route: forged story-card survey

These cards are survey devices, not a playable route or evidence that M10's full-playthrough exit is met. Lane6's real route remains in `docs/pc-playthrough.md`. This survey starts at table-derived spawn points in later overlays and selects their chapter controllers. It does not claim that the forged story state is reachable by playing.

## Card facts and reproduction

`tools/pc/story_card.py INPUT OUTPUT` edits one valid BASLUS-00603 save on a memory card. Output must be a new file under `build/`. Corrupt checksums and ambiguous save selection are refused; `--name` selects a save on a card with several. The directory, other saves, and icon data are preserved. Optional `--mark-forged` replaces the selected save-image title with fullwidth `FORGED SURVEY` (Shift JIS, padded to 64 bytes); the default preserves the title. This labels the card in its header without changing its icon. The modified image is sealed with the existing `savesum_check.seal` implementation and can be checked with `tools/pc/savesum_check.py`.

The offsets come from `Save_image_build` and `func_80065AA8` in `src/main/memcard_save.c`:

| option | saved field | game fact |
|---|---|---|
| `--mark-forged` | image +0x04..+0x43 | visible forged-survey title; resealed with the selected save |
| `--chapter N` | image +0x196/+0x197 | current/pending `Game_work +0x52/+0x53`, `D_800C1B62`; Continue copies pending to current (`Game_entry_state`); individual overlay tables determine which chapter values are valid |
| `--set-flag N`, `--clear-flag N` | image +0x380, 256 bytes | `Sce_flag`, numbered with mask `0x80 >> (N & 7)` |
| `--player-byte OFFSET=VALUE` | selected saved bytes only | Player_work +0x16A..0x16C, +0x170..0x173, +0x44C, +0x44E, +0x44F; selector meanings are deliberately left unnamed |

Flag operations model the game functions `func_8001DA8C` and `Sce_flag_clear` (`src/main/cd_loader.c`), including the first-free inventory slot for flags 0x500..0x51F, the dependent flags for the item/equipment ranges, and the mode counter at Player_work +0x16C. Clearing an item removes its first entry from both saved lists; it does not recursively clear dependent flags. Setting a flag twice retains the game's duplicate-slot behavior. This is not an arbitrary inventory-byte editor.

The existing generator supplies stage, entry, and position:

```sh
.venv/bin/python tools/pc/stage_spawns.py args 14 0
.venv/bin/python tools/pc/game_run.py \
  --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
  --save-at pass:8000 0 --save-card ahead-cardon-base.mcd \
  --save-stage 14 --save-entry 0 --save-pos=-3179,-385,2816,0 \
  --timeout 120 --log build/pc/ahead/cardon-gen.log -- --no-audio
.venv/bin/python tools/pc/story_card.py \
  build/pc/cards/ahead-cardon-base.mcd build/pc/ahead/cardon.mcd --chapter 3
.venv/bin/python tools/pc/savesum_check.py build/pc/ahead/cardon.mcd
```

Use new output names; substitute the stage, chapter and position from the table below for other targets. `--set-flag` and `--player-byte` are available for an evidenced item/equipment recipe, but are unused by these four inputs.

The generation preamble is New Game (`cd:9+400 START`, `cd:9+700 CROSS`); Continue uses START at `cd:9+400`, DOWN at +700, then CROSS at +800, +1100, +1300, and +1500, each held six passes. The accepted cards and measurements are under `build/pc/ahead/m7-ahead1-r1/verified/`; the parent directory retains preliminary chapter-zero probes and the local harnesses. None is committed.

`docs/key-facts.md` identifies Game_work, Player_work and Sce_flag. P1's lock analysis in `docs/pc-playthrough.md` also matters: entry setup recomputes the 0x7E0 door-lock flags from the chapter and story flags. Clearing a lock in the save is not a durable way to open a chapter-controlled door. This survey does not blanket-set story flags or set the 0x7B0 controller bypass. No extra equipment or item is granted for the initial room-access probes; reaching deeper gates may require a separate, evidenced recipe.

## Equipment fields (m7-segroute6)

The saved equipment, read from the code that writes and reads it: `Save_image_build` packs the Player_work bytes into the
image, `Actor_stage_reset` (`src/main/actor_actions.c:95`) unpacks them on a load, and `func_8001DA8C` sets the item flags. Names are
proposals (Capcom style, `docs/naming.md`); `include/plwork.h` is not renamed here. A field whose effect is not traced stays unnamed.

| Image | Player_work | Proposed name | Meaning | Evidence |
| --- | --- | --- | --- | --- |
| +0x1CE | +0xB0 | `life_max` | The life gauge maximum. New Game sets 0x50; a load sets both life (+0x6E) and the maximum from this byte pair, so a load starts at full life. Shop item 0x23 adds 0x10 and refills; the HUD draws one cell per 16 | `Actor_stage_reset`; `Moji_cmd_BD_apply_shop_price` (`collide_moji_hud.c:6568`); `Hud_draw_life_gauge` |
| +0x1D4 | +0x16A | (unnamed) | START-screen setting 1 (owned with flag 0x520). In a hit, the action becomes 0xC (knock-down) once the hit counter +0x73 passes `(s8 +0x16A + 1) * 16` | `Start_choice_toggle_setting` (`start_menu.c:372`), `Start_choice_flag_offsets`; `Player_hit_react` (`actor_actions.c:3347`) |
| +0x1D5 | +0x16B | `jump_on` (bit 0 only; bit 1 unnamed) | Bit 0 enables Jump Springs (owned with 0x521): initial jump velocity −0x320 instead of −0x1C0. Bit 1 belongs to setting 2 / flag 0x522; its complete effect remains untraced | `Start_choice_toggle_setting`, `Start_choice_flag_offsets`; `Actor_action_jump`, `func_8003DC5C` |
| +0x1D6 | +0x16C | `damage_cut` | Setting 4, owned with flag 0x53A: 0 is off, on is the number of flags 0x53A..0x53C set (`func_8001DA8C` recounts while it is on). Each hit loses `damage * n >> 2`, at least 1 left | `Start_choice_toggle_setting`; `Player_hit_react` (line 3367) |
| +0x1D8 | +0x170 | `special_on` | The active special-weapon slot (0: none): +0x172 when armed and allowed, else 0, at each stage step | `stage_sounds.c:155` |
| +0x1DA | +0x172 | `special_slot` | The chosen special weapon, slot 2..13 (the START screen's weapon list); the load refreshes that slot's row (`func_80037594`) | `Start_down_menu_step` (`start_menu.c:852`) |
| +0x1DE | +0x44E | `special_allowed` | Signed; above 0 allows the special weapon. Each stage's entry set-up writes it (st1a `Stg_entry_setup`: 1, or -1 in three scene entries) | `src/ovl/st1a/main_gate_scenes.c:51` |
| +0x1DF | +0x44F | `special_armed` | START-screen choice 1 toggles it (armed: +0x170 = +0x172) | `Start_down_menu_step` step 2 |
| +0x1D9, +0x1DB | +0x171, +0x173 | (unnamed) | +0x171 is copied from +0x173 at each stage step; New Game sets +0x173 to 1 | `stage_sounds.c:163`, `Actor_stage_reset` |
| +0x208..0x20B | +0x450..0x453 | `buster_part[3]` | The equipped buster parts, each part flag − 0x4FF (0 empty): two slots, three with flag 0x526. The fourth byte is saved with them but not summed | `Buster_levels_rebuild` (`start_menu.c:1273`) |
| +0x20C | +0x454 | (`f454`, existing) | The owned parts list, part flag − 0x4FF in the first free byte | `func_8001DA8C`, `Sce_flag_clear` |
| +0x22C + 8k | +0x4F4 + 8k | `slot[k]` | 16 eight-byte slots: four levels (bytes 0..3) index halfwords 0..3 of the rows of `Weapon_slot_stat_tables[k]`; the s16 at +6 is the slot's energy, filled to halfword 1 (`func_80037534`); shl_0d counts it down unless it is 0x7FFF | `func_80037534`..`func_80037664` (`camera.c`); shl_0d `text.c:112` |
| +0x234 | +0x4FC | `buster_attack` | Slot 1 level 0: shot damage (halfword 0 of the buster rows), also the shot colour | shl_0a `text.c:230`; `Projectile_init_homing` (`weapon_attacks.c:574`) |
| +0x236 | +0x4FE | `buster_speed` | Slot 1 level 2: the shot speed (`Projectile_homing_speed_table[level]` scales the velocity) | `Projectile_init_homing` |
| +0x235, +0x237 | +0x4FD, +0x4FF | (unnamed) | Slot 1 levels 1 and 3, rebuilt with the other two | `Buster_levels_rebuild` |

The four buster levels are rebuilt by `Buster_levels_rebuild` whenever the parts change: the sum of bytes +4..+7 of each equipped
part's row of the 32-row table at 0x8008FE60 (row = part flag − 0x500), each capped at 7. Flags: 0x500..0x51F a part owned (and
flag + 0x80), 0x523 the life item bought, 0x526 the third parts slot, 0x53A..0x53C the damage cut, 0x4C0 + k special weapon k
owned (`Start_down_menu_step` step 3). On the pad, TRIANGLE fires the armed special weapon (measured: one press took 128, slot 13's
level-3 damage, from the arena-15 boss).

### The `--equipment jump-springs` recipe (forged, m7-segroute10)

`story_card.py --equipment jump-springs` sets ownership flag `0x521` and ORs bit 0 into saved image `+0x1D5`.
m7-pcplay52: 0x521 and bit 0 are also earned by inputs (`jump-springs-earned`: Roll's Item Development from the Spring Set, then the START screen), so routes from `card-cardon-chapter4` need no springs forge.
It preserves the other selector bits and equipment, and needs no executable table. This is a **forged test loadout**;
it does not claim live Spring Set acquisition, Roll development or its inventory consumption.

The jump handlers `Actor_action_jump` and `func_8003DC5C` (`src/main/actor_actions.c`) choose signed vertical velocity
`-0x320` when `+0x16B & 1`, otherwise `-0x1C0`. Holding the jump mask at `+0x138` retains the slow `+0x30`
deceleration. START-screen choice 3 in `Start_choice_toggle_setting` toggles bit 0 only when ownership `0x521` is set;
choice 2 / `0x522` controls bit 1 and is not the Jump Springs ownership flag. `Save_image_build` and
`Actor_stage_reset` pack/load the selector at image `+0x1D5`.

Roll's development grant is present in the user's `CDDATA/DAT/SUPPORT.BIN` (also SUPPORT2), decoded locally with
`tools/mmlarc.py.walk_archive`: chunk `0x4A000`, path `..\MESS\STFF_FD.MSG`, load address `0x801E4000`, size
`0x66D3`. Message entry `0x33` starts at payload `+0x19AA`. It clears flag `0x5EC` at `+0x19B2`, clears
`0x56C` at `+0x19C8`, and sets `0x521` at `+0x19E4` (RAM `0x801E59E4`, archive offset `0x4C1E4`).
`Moji_cmd_9B_sce_flag_clear` and `Moji_cmd_9A_sce_flag_set` call `Sce_flag_clear` and `func_8001DA8C` respectively;
`Moji_read_u16` reads the little-endian flag argument. The main executable's item-name table `D_8008CBA4`
identifies item `0x6C` as Spring Set (string at `0x8008C108`) and item `0x21` as Jump Springs
(`0x8008BCAC`). Thus `0x56C` is the Spring Set inventory flag and `0x5EC` its dependent known flag.
These are derived addresses, names and command meanings; no message or executable bytes are retained. The full
live eligibility path to that development entry remains unverified.

```sh
.venv/bin/python tools/pc/story_card.py build/pc/segroute2/clozer.mcd \
    build/pc/segroute10/jump.mcd --equipment jump-springs
```

The chapter-6 Clozer input recipe and the bounded same-card PC/Redux route are in
[the Jump Springs segment](playthrough/3-clozer.md#clozer-jump-springs-test-m7-segroute10-r1).

### Spring Set source (P-S39)

P-S39 traces an initial Spring Set source to the st0e area-1 upper chest
at (-8304,-1153,-3840): kind 0x35, item mode 2/item 0x6c, chest flag
0x445. `func_8010148C` -> `func_8005C150` -> `Moji_cmd_call_selected` grants
0x56c and its dependent known flag 0x5ec; the chest initializer has no
chapter test. The current chapter-3 survey has not reached that upper
floor. The shop requires prior discovery (0x5ec), so it does not establish
an initial source while both bits are clear. Roll consumes that set;
no input-earned development or active Jump Springs is claimed.

### Cardon way-up census (P-S40)

[P-S40](playthrough/1-forest-cardon.md#p-s40-cardon-way-up-census-ramp-and-first-shoot-switch-m7-segroute40-r1)
covers the initial/watch-list mechanisms, door panels and collision stair
families in areas 0–2. Two input legs retain HP 19 and activate the first
area-1 shoot switch. The area-2 north stairs geometrically span -385 to
-1153, but access from the present eastern floor and continuation to the
Spring Set chest remain unverified. No Spring Set, development or key
acquisition is claimed, and no extra forge is used. This bounded survey
has not established the intended way to the upper floor.

### The `--equipment maingate` recipe (forged)

`story_card.py --equipment maingate` writes this loadout the way the code above sets it. It is **forged**: nothing shows that a
live route reaches the Main Gate with it. It reads the parts table and the slot tables from the user's own
`extract/us/disc/ROCK_NEO.EXE` at run time (`--exe`); no table value is stored in the repository.

| Part | What is written |
| --- | --- |
| Buster | Parts 0x502, 0x505 and 0x514 owned and equipped in three slots (flag 0x526); the levels rebuilt as `Buster_levels_rebuild` does (attack 7, so 90 a shot against New Game's 24) |
| Life | Flag 0x523 and the maximum (and life) 80 + 16 = 96 |
| Damage cut | Flags 0x53A..0x53C, +0x16C = 3: the arena boss's 48-point hit becomes 12 |
| Special weapon | Flag 0x4CD; slot 13 (shl_0d, a beam) at levels 3/3/3/0 with its energy filled (0x7FFF, never counted down); +0x172 = +0x170 = 13, armed, allowed |

The flag side effects are `func_8001DA8C`'s (the inventory list, flag + 0x80, the 0x5BA..0x5BC chain). A second run on the
forged card is idempotent: no second life item and no duplicate part. `tests/test_story_card.py` checks the recipe against
synthetic tables.

### The `lake` and `lake_boat` recipes (forged, m7-segroute11-r1)

`lake` retains the `maingate` recipe and owns/enables the Jump Booster:
flag 0x521 and Player_work +0x16B bit 0. `Start_choice_toggle_setting`'s START-screen choice 3
uses `Start_choice_flag_offsets[3]` (1 in the user's own executable) to toggle that bit;
`Actor_action_jump` uses it for the higher jump. The flag grants ownership; the saved
bit enables it. The other +0x16B bits are preserved. Synthetic fixture 0xA0 becomes
0xA1, with no story/key changes. The return survey uses this forged enabled state.
A separate private key-route trial grants only ownership and enables it through
START / Special Items / Jump Booster / Yes inputs; it is not equivalent to
starting the pickup route with the higher jump enabled.

`lake_boat` retains the life, armour and special-weapon fields above, and equips
parts 0x505/0x512/0x514 instead of 0x502/0x505/0x514. The own executable's parts
table gives buster levels **7/4/2/3**; the recipe does not hard-code those table
bytes. It trades the old loadout's second attack part for more sustained fire,
while preserving attack level 7. Flags and part inventory use the normal flag
side effects (0x585/0x592/0x594 and the three-slot flag); no boat victory, key,
key count, boss or gate flag is forged. It completes both PC boat encounters,
retaining 508 HP at the first dock and 240 after the second battle. The same-card
Redux replay loses the second battle; its comparison is DIFFERENT, reported
under P-S1.3. This equipment result does not establish a continuous Lake story route.

The `lake_boat_jump` preset (m7-segroute16) adds owned/enabled Jump Springs to
`lake_boat`, preserving its other fields. It is the earlier boat-start recipe
for the connected boat-to-keys-to-boss-to-return survey, not an equipment acquisition. The minimal
`jump-springs` preset adds only flag 0x521 and selector +0x16B bit 0; it preserves
life, equipped parts and special-weapon fields and needs no executable tables.
Lane3's Clozer jump milestone uses that minimal recipe.

An earlier real-game route can obtain the Spring Set in Cardon and ask Roll to
develop Jump Springs ([MMHP](https://mmhp.net/GameHints/MML1.html)). A depleted
key-route attempt also needs healing: the Junk Shop sells the Energy Canteen
and refill capacity ([JTL9000's guide](https://gamefaqs.gamespot.com/ps/197896-mega-man-legends/faqs/11072)).
Neither acquisition is performed by these inputs. The forged rapid loadout is
stronger than a demonstrated pre-Lake loadout: in particular, the Sun Light
component for Omni-Unit Omega is gated by opening the Main Gate
([Estil's guide](https://gamefaqs.gamespot.com/ps/197896-mega-man-legends/faqs/22673)).
It cannot be described as equipment earned earlier in this Lake route.

The `lake_boat_jump_nolife` preset (m7-pcplay31) is `lake_boat_jump` without the life item 0x523 (max life 80). Since m7-pcplay50 its Shining Laser is at levels 3/3/2/0, the highest Roll sells (RNG 3 is past the priced steps;
[the measurement](pc-playthrough.md#special-weapon-development-and-enhancement-sources-and-zenny-m7-pcplay50)). Lane1's
connected inputs still reach chapter 6 with it; the other items are needed by those inputs
([the measurement](playthrough/2-lake.md#chapter-4--7-from-one-card-lane1s-connected-file-then-lane3s-takeoff-m7-pcplay31)).

Release-check generated cards accept all six named presets above
only on a generated card. After the successful own-game save, the validated
forge reads the user's own executable's parts and energy tables and reseals the
card before its dependent route starts. All four survey source cards used in
segroute11 are byte-identical to freshly release-generated cards. Tests cover
unknown/non-string equipment, failed forge isolation, normal-card behavior,
Jump Booster bit preservation and the alternate parts/flag side effects.

## Measurement contract

Each target uses the same card on PC and Redux, with scratch/private cards so neither backend changes the input. The walker is `doorroute.Walker` in EXPLORE mode, deterministic seed 20261111, with its normal text handling, jump recovery and combat behavior. It spends no Jev API budget. An adaptive walker on each backend establishes reach; a replay of the same input establishes where the backends differ.

Picture comparison uses `redux_frame`/`frame_run` state checks: chapter selection alone does not establish the same moment. Stage, loaded window, display-buffer state, and counter-minus-pass must agree before a pixel result can establish fidelity. Redux repetitions must agree. Unexplained pixel differences are not acknowledged as R9 ties, and differences in state words are not excused as rasterization. No renderer or hardware behavior is inferred from these survey images alone.

## Targets and results

Targets are ordered Cardon, Lake Jyun, Clozer, then Main Gate. Area names follow the game's save-location labels (`docs/stages.md`, "Verified by playthrough"): they separate st0c (South Cardon) from st0e (Cardon Ruins), and name st0d the Boat Shop; the lake itself is st0b (Lake Jyun) and its ruins st14 (Lake Ruins). No later boss room has a sufficiently established name in that stage table to claim a boss survey here. The Ocean Tower boss is earlier than this task's scope. This survey does not cover a boss kill or the later ending.

All four cards use entry 0 and candidate 0 of `stage_spawns.py`, the stage's own player-0 spawn list. Chapter 3/4/6 are valid table selections used as survey hypotheses, not canonical route recipes. Main Gate's controller explicitly distinguishes chapter 8 (`st1a:MainGate_step_area_00_raise_pending_chapter`). The matching overlay ELF's next symbol bounds each chapter table to 16 rows; its selected area-0 handler is:

| Target | Stage / chapter | Saved position x,y,z,angle | Chapter table → area table → handler |
| --- | --- | --- | --- |
| Cardon family | 14 (st0e) / 3 | -3179,-385,2816,0 | 8010FF04 → 8010FEE0 → 80100370 |
| Lake Jyun (the Boat Shop) | 13 (st0d) / 4 | -1280,-129,1280,0 | 8010C3FC → 8010C33C → 801005B8 |
| Clozer Sub-Gate | 10 (st0a) / 6 | 2783,-1537,6362,0 | 80114B08 → 80114AF4 → 801006F4 |
| Main Gate | 26 (st1a) / 8 | -4352,-1,4864,0 | 8012E8DC → 8012E854 → 801009E0 |

The generator uses New Game through pass 8000 with `--save-stage`, `--save-entry 0` and the corresponding `--save-pos`. `story_card.py --chapter` then changes both current and pending chapter and reseals. All four card checksums pass, and the regenerated cards from the farm-built executable are byte-identical to the survey inputs after forging. `verified/facts.json` records those checks, table reads and full SHA-256 hashes. No additional flags, equipment or items were needed for these initial-room access probes.

Both backends load all four cards with the requested current chapter, verified by a passive Game_work read at pass 5299. Every walk ends by `route done`, with zero probe errors and HP 80 throughout. No crash, hang, `ps1_to_host` abort or missing-function stop occurs in these runs. No stage transition is reached: all observed states remain in the initial overlay/window. This establishes initial-room access and bounded walking, not access through every locked gate.

The walker starts at pass 5300, observes every six passes and configures 600 exploration decisions. Jump/shot recovery and text handling add observations; the internal step counter resets at completion, so its final zero is not a zero-length walk. Cells are distinct `(x >> 9, z >> 9)` pairs.

| Target | PC / Redux end pass | PC / Redux cells | x range | z range | End x,y,z (both) |
| --- | --- | --- | --- | --- | --- |
| Cardon | 10106 / 10106 | 11 / 11 | -4063..-1579 | 2081..3551 | -3826,-385,2209 |
| Lake Jyun | 11138 / 11138 | 10 / 10 | -1759..991 | -383..1503 | -415,-1,159 |
| Clozer | 9194 / 9266 | 51 / 49 | -1210..2783 | 4641..10207 | 2015,-1537,9695 |
| Main Gate | 9458 / 9458 | 31 / 31 | -5087..-1057 | 4129..8159 | -1057,-1,6501 |

Equal final positions do not imply identical execution. Cardon has a first probe-field difference at pass 7556 (text cursor 1389036 vs 1389037); its full press scripts agree. Lake's first observed position difference is pass 8078 (x -1479 vs -1472), also under identical scripts. Clozer first differs at pass 8156 (PC x/z/yaw 813/9868/292; Redux 786/9894/220), before its first script difference at pass 8240. A PC replay of Redux's entire script reproduces that first split. Main Gate's 694 observations agree across the compared actor/text/mode fields and its press script agrees. Random-call counters are reported separately: first observed differences are Cardon 5300 (23434/23643), Lake 5312 (14/15), Clozer 5318 (44/49); Main Gate agrees. They are counters, not evidence of equal RNG state or a proven cause of the later split.

### A1: pending chapter must be forged too (fixed)

The first version edited image +0x196 only. A GDB watch showed Continue correctly unpacking that byte, then `Game_entry_state` replacing it with the unchanged pending byte at +0x197. The corrected tool sets both, and the synthetic regression checks both. Preliminary chapter-zero probes in the parent evidence directory are excluded from the results above. The correction is a one-line assignment plus comments/assertions, in its own tooling commit; game C and PS1 bytes are unchanged.

### A2: early loop/CD phase differs (open)

A full 0x210-byte Game_work read at every loop top for passes 1..5300 finds the same first difference on all four inputs: pass 82, offsets +0x1BA/+0x1BC/+0x1BD, PC `FF 00 00`, Redux `00 10 10`. These are the id and w4 bytes of the first `SndSlot8B` at +0x1B8 (`cd_loader.c`); chunk-record type 5 populates them. PC's entire pass-82 Game_work equals Redux's pass 81. The first CD-counter split is earlier, pass 43: PC cd 1+29, Redux cd 2+1. The 'since' counter already differs at pass 1 (0 vs 1); that convention alone does not establish a scheduling cause.

At pass 5299 all Game_work bytes agree except the +0x0C clock word, which is two greater on Redux: Cardon/Clozer 3917/3919, Lake 3928/3930, Main Gate 3875/3877. Current chapter agrees (3/4/6/8). The observations support a phase difference for the first sound-slot split, not corrupt card data. They do not prove one cause for every later path difference. Follow-up: extend `docs/pc-p9.md`'s CD/loop/vblank/Pad_update causal trace through these saves, then fix general scheduling only if demonstrated (M, about one day, 80–150 lines of runtime/probe/tests). No blanket delay or changed disc timing is justified as a <=40-line production fix.

### A3: sampled renderer differences (open)

Both Redux runs agree in RGB pixels, complete moment metadata and actual press events for every target. PC passes `frame_run.state_problems` and `compare_press_events` for each moment: no stage/window/buffer/display/counter-phase exception is used. All pictures are 320×240. Visual inspection shows the Cardon room, Lake waterfront, Clozer woodland and Main Gate chamber; no missing geometry is established by these samples.

| Target | Moment | PC / Redux pass | Stage/window | Different pixels | Bounding box x0,y0,x1,y1 | Max 8-bit channel difference |
| --- | --- | --- | --- | --- | --- | --- |
| Cardon | cd:10+1200 | 6268 / 6266 | 14/33 | 53 | 0,114,319,207 | 58 |
| Lake Jyun | cd:11+1200 | 6257 / 6255 | 13/32 | 128 | 1,100,303,238 | 223 |
| Clozer | cd:11+1200 | 6268 / 6266 | 10/29 | 339 | 0,7,319,239 | 123 |
| Main Gate | cd:11+1200 | 6310 / 6308 | 26/45 | 471 | 0,44,318,234 | 50 |

Every capture replays exactly through `pc_gpusoft`: full VRAM hash equals the game capture and the replay picture equals PC's picture. Redux's GPU, fed those same words and initial VRAM, reproduces Redux's game picture byte for byte. Thus these sampled differences lie between the renderers, not above the GPU. Most differing pixels lie on textured triangles/quads; that alone does not diagnose R9's gradient/tie rule. No new ACK is added, and no state difference is excused as a renderer effect. The pixel results remain unexplained DIFFs within an isolated renderer comparison. Follow-up: minimize the four captures to synthetic primitive scenes, distinguish UV/interpolation, color and blending rules, and add regressions before changing `gpu_soft` (M, about one day, 100–200 lines). A <=40-line fix with a demonstrated rule is not available from this survey.

### Sound observations

The PC WAV's final three seconds are nonzero for every target; no unexpected stop is observed there. A passive Redux observer logs `SsSeqPlay`, `SsSeqClose`, `SpuSetKey` and sequence ticks using own-ELF addresses, without writes. The two repetitions agree in the statistics below and report zero observer errors. Key calls count nonzero voice masks after pass 5000, including on and off; ticks are total `SsSeqCalledTbyT` entries at capture end.

| Target | PC final-3s peak / RMS (s16) | Redux nonzero key calls | Redux ticks |
| --- | --- | --- | --- |
| Cardon | 16115 / 4209.67 | 166 | 13138 |
| Lake Jyun | 7062 / 1740.26 | 1637 | 13106 |
| Clozer | 9481 / 1238.61 | 1 | 13132 |
| Main Gate | 10482 / 1634.11 | 1228 | 13223 |

Cardon, Lake and Main Gate still issue key operations within three passes of capture end. Clozer has one key-on at pass 5069 and no later nonzero key operation before pass 6266; PC's nonzero ambient output is consistent with a sustained sound, but the Redux key/tick log alone does not prove continuing audible output. Sequence 0 stays stopped there, so that flag alone cannot diagnose a sound failure. These are bounded activity observations, not a wet-audio equality test, a listening acceptance or coverage of the whole walk. No sound-stop blocker is confirmed; a suspected Clozer stop would need paired wet capture before a runtime fix.

### A4: later input/state differences (open)

The exact-input Clozer replay rules out adaptive input choice as the origin of the pass-8156 split. Moving all exploration presses one pass earlier makes the first position difference pass 5300 (58/662 observations agree); moving them one pass later makes it pass 5306 (33/662 agree). Neither control removes the divergence. They deliberately change input and are diagnostic only, not promotion evidence or a proposed blanket-delay fix. Investigate pad-consumption and actor/random-call timing at the first split, retaining Cardon text and Lake movement as separate acceptance cases (M, about one day, 100–200 lines of tracing, regression cases and any demonstrated runtime correction). No production fix is established.

## Evidence and provenance

Accepted evidence is `build/pc/ahead/m7-ahead1-r1/verified/`: `facts.json`, each target's `pc/` and `redux/` walker/probe logs and scripts, `gamework-comparison.json`, `walk-comparison.json`, `pc-gw/watch.txt`, repeated `pictures/`, and GPU replay files/logs. The local harness `../survey.py` calls `doorroute.Walker`, `jev_pcrun.run_pc`, `jev_run.run_probe`, `redux_frame.run_once` and `game_run.run`; its `walk`, `gw` and `pictures` operations use the parameters above. `../gpu_survey.py` invokes `redux_gpucap` with the same card/preamble, a three-pass lead and the named picture. These local harnesses and all game-derived artifacts remain ignored.

The executable was fetched by `pc_farm_build.py` job cdepua3z on white-box (eight cores): normal and sanitizer builds, 43 programs, 304 seconds build wall time. Artifact source SHA is `4d48a517731b257184be6fb6e3b32f96daa06d06`; the later changes are Python chapter correction and documentation, with no C/include changes. Farm GCC 13.3 differs from local GCC 15.2; these measurements use the fetched farm programs. No farm test suite was run by this task; the orchestrator owns the lane-tip suite. Redux ran as a black box with `-interpreter -softgpu`; reported BIOS identity SCPH-7001 (US) (502224b6), image never read. No paid Jev calls, Redux source, or BIOS implementation was used.

## Deeper survey: m7-ahead2-r1 (2026-11-11)

This pass loads all 59 area indices of the four target overlays and the five connected overlays listed below, then probes their 105 entry records. It also loads the first area of st1d and st1e. A forged load, a successful door transfer, an active boss and a completed story route are separate results. The survey establishes the first three for the cases specified below; it does not establish a complete sub-gate/key route or a boss kill. A2–A4 remain assigned to their existing work and are not investigated here.

### Inputs, bounds and interpretation

The source base is `7d8a02cd64a849d4620f24e52b9a285286c62319` (ahead1 review APPROVE; no master merge). The PC executable was rebuilt from that revision on the farm with GCC 13.3; SHA-256 `518fb321155fe122809e5f7dcb37183a54a7b2d5446b4382d8d6c83804c9f262`. Subsequent tracked changes in this task are documentation only. These runs use the headless PC backend with the user's read-only disc input; no paid Jev calls or local function-test suites are used.

Each input starts from ahead1's verified Cardon card. The saved stage/area and both chapter bytes are changed, the position/yaw is taken from the first `stage_spawns.candidates` candidate for that area, and the image is resealed. st0d areas 2, 3 and 5 have no candidate and use the explicitly unsupported origin `(0,-1,0)`; st1e uses the tool's origin fallback. These are load probes, not validated entrance positions. The inherited set flags are `1FE,381,38A,3C7,4C0,527,58A..58F,5A3,5A4,5C0` (hex); `1FF` and the controller bypass `7B0` are clear. No additional equipment is granted for the broad area/entry probes. Later key controls explicitly forge the three prerequisite flags per gate, as recorded below; they do not establish collecting those prerequisites. Extra flags for boss/key controls are recorded individually below and in the case manifests. Entry setup restores player HP to 80 even for the exploratory cards saved with HP 1; none of the recovery claims relies on a one-HP start.

Continue uses the preamble documented above, with six-pass holds. From pass 5300 the survey observes every six passes. The default walker has 450 EXPLORE decisions (seed 20261111) followed by up to 1400 FIGHT decisions with fire, R2 lock-on and jump/dodge inputs. A second combat pattern releases SQUARE between shots and alternates left/right jumps. A run ends at route completion or its explicit pass bound, usually 20000 for area probes, 13000–15000 for entry probes and 24000–40000 for boss controls. `route done` means the input plan ended; it does not prove that a door opened, a fight finished, or the game remained alive throughout. Some default walkers continue sending input after death and can choose New Game; those later states are excluded from Continue evidence.

Passive GDB observations on the farm read Game_work stage/area/chapter, Scene_work, the title-menu selector and the first four C40 actor records at loop top. They never change game RAM. Actor kinds below are hexadecimal. The broad v2 probes have stage/window/HP logs but no passive area reader, so they do not establish every same-overlay door transfer. The later v3–v9 probes add that reader. Enemy HUD HP can select a different actor; damage claims below use a stable actor slot/kind where a passive trace exists.

### Area coverage

`F` means the requested area was loaded from a forged card, not reached by a continuous route. `F/origin` marks an unsupported position. Picture descriptions are the inspected pass-6000 samples; they are not whole-run rendering acceptance. `+` in audio means the final three seconds of the PC WAV contain nonzero samples, not a listening verdict. `0` means zero samples and remains unclassified. All rows have a normal process exit and zero probe errors; no crash, abort, missing-function stop or stalled process was observed. A pass-bound exit is a bounded result, not proof that the route can progress.

| Stage / chapter | Area | Entered | Sampled picture / bounded result | Audio |
| --- | --- | --- | --- | --- |
| 10 / 6 (st0a) | 0 | F | Woodland; entry table links the connected ruins and seafront | + |
| 11 / 6 (st0b) | 0 | F | Player against black after exploration; frozen same-card PC/Redux show cockpit (A5) | + |
| 11 / 6 | 1 | F | Player against black on PC and same-input Redux (A5) | + |
| 11 / 6 | 2 | F | Boat/water sequence; chapter-5 battle tested separately | + |
| 11 / 6 | 3 | F | River/boat scene | + |
| 11 / 6 | 4 | F | Player against black on PC and same-input Redux (A5) | + |
| 11 / 6 | 5 | F | Sky/background on PC and same-input Redux (A5) | + |
| 11 / 6 | 6 | F | Player against black on PC and same-input Redux (A5) | + |
| 11 / 6 | 7 | F | Player against black on PC and same-input Redux (A5) | + |
| 12 / 3 (st0c) | 0 | F | Grassy exterior and Continue/Leave text; walker reaches pass bound | + |
| 12 / 3 | 1 | F | Player against black on PC and same-input Redux (A5) | + |
| 12 / 3 | 2 | F | Player against black on PC and same-input Redux (A5) | + |
| 12 / 3 | 3 | F | Player against black on PC and same-input Redux (A5) | + |
| 13 / 4 (st0d) | 0 | F | Waterfront/wooden building | + |
| 13 / 4 | 1 | F | Wooden machine room | + |
| 13 / 4 | 2 | F/origin | Sky on PC and same-input Redux; no room-access or sound acceptance | 0 |
| 13 / 4 | 3 | F/origin | Blue background on PC and same-input Redux; no room-access or sound acceptance | 0 |
| 13 / 4 | 4 | F | NPC close-up; walker reaches pass bound | + |
| 13 / 4 | 5 | F/origin | Wooden scene/text; entrance recipe unvalidated | + |
| 14 / 3 (st0e) | 0 | F | Mechanical cavern | + |
| 14 / 3 | 1 | F | Pit/cavern; player dies during exploration | + |
| 14 / 3 | 2 | F | Mechanical cavern and stepping surfaces | + |
| 17 / 6 (st11) | 0 | F | Seafront | + |
| 19 / 7 (st13) | 0 | F | Interior corridor | + |
| 19 / 7 | 1 | F | Chamber/message | + |
| 19 / 7 | 2 | F | Blue flames/interior | + |
| 19 / 7 | 3 | F | Wall close-up and ordinary robots; not the identified boss | + |
| 19 / 7 | 4 | F | Green orb/interior | + |
| 19 / 7 | 5 | F | Pit; player dies during exploration | + |
| 19 / 7 | 6 | F | Wall close-up; frozen PC/Redux agree on category, later title follows death | + |
| 19 / 7 | 7 | F | Lower boss chamber; upper entrance activates boss (below) | + |
| 19 / 7 | 8 | F | Hall | + |
| 19 / 7 | 9 | F | Interior/enemy hit; HP reaches zero | + |
| 19 / 7 | 10 | F | Table/interior | + |
| 19 / 7 | 11 | F | Shop; walker reaches pass bound | + |
| 19 / 7 | 12 | F | Console; passive reader confirms area 12 | + |
| 19 / 7 | 13 | F | Hall; walker reaches pass bound | + |
| 20 / 6 (st14) | 0 | F | Blue cavern; player dies during exploration | + |
| 20 / 6 | 1 | F | Blue cavern; player dies during exploration | + |
| 20 / 6 | 2 | F | Blue cavern; HP crosses zero | + |
| 20 / 6 | 3 | F | GAME OVER at sampled moment after fatal damage | + |
| 20 / 6 | 4 | F | Blue cavern; trigger-point card activates boss (below) | + |
| 26 / 8 (st1a) | 0 | F | Green hall | + |
| 26 / 8 | 1 | F | White chamber; player dies during exploration | + |
| 26 / 8 | 2 | F | Intro/chamber; exploration starts Main Gate encounter | + |
| 26 / 8 | 3 | F | Hall; player dies during exploration | + |
| 26 / 8 | 4 | F | Hall; player dies during exploration | + |
| 26 / 8 | 5 | F | Hall and damage | + |
| 26 / 8 | 6 | F | Partial corridor/minimap and black surrounding geometry on PC and same-input Redux (A5) | + |
| 26 / 8 | 7 | F | Hall | + |
| 26 / 8 | 8 | F | Hall; player dies during exploration | + |
| 26 / 8 | 9 | F | Hall and damage | + |
| 26 / 8 | 10 | F | Black after exploration; frozen PC/Redux show island/map view (A5) | + |
| 26 / 8 | 11 | F | Player against black on PC and same-input Redux (A5) | + |
| 26 / 8 | 12 | F | Player against black on PC and same-input Redux (A5) | + |
| 26 / 8 | 13 | F | Platform/grass with black sky on PC and same-input Redux (A5) | + |
| 26 / 8 | 14 | F | Player against black on PC and same-input Redux (A5) | + |
| 26 / 8 | 15 | F | Empty white arena on direct load; encounter requires preceding scene | + |
| 26 / 8 | 16 | F | Player against black on PC and same-input Redux (A5) | + |

The chapter table and entry-list extents are read from the matching overlay ELF/data, bounded by the next symbol, as `stage_spawns` does. The nine surveyed area counts are 1, 8, 4, 6, 3, 1, 14, 5 and 17 respectively. They are not inferred from the number of successful walker moves. st0c and st0e retain the Cardon-family naming uncertainty documented above.

### Door and scene access

Every entry record of these nine stages has a nonzero position. The attempted counts are st0a 2, st0b 2, st0c 2, st0d 7, st0e 13, st11 3, st13 32, st14 16 and st1a 28: 105 distinct `(stage, area, entry)` records. This includes zero-flag and trap records, not just usable doors. Each is tested from `doorroute.approach`, preserving its entry-table height, with the plan's CIRCLE input and a bounded exploration tail. Three records receive repeated controls, for 108 entry runs. The five zero-destination st1a entries (area 0 #3 and area 2 #1..#4) are not credited as doors merely because their plans end.

Passive traces establish, among other transfers, st0b 2→3 and 2→6→7→st14/0; st11/0→st10/0, st0a/0 and st09/8; st13 10↔12, 11↔12, 12↔13 and 12→0; and st1a 3↔4↔5↔6↔7↔8↔9. These are separate forged-entry attempts, not one concatenated traversal. Combat/death can interrupt the exploration tail after a transfer. st0e area 0 #2, st13 area 1 #2 and st13 area 2 #0 explicitly time out waiting for transfer in the broad pass. Other plans can finish without transferring. Door openness and every destination therefore remain bounded coverage gaps (A6), despite complete entry-attempt coverage.

### Boss and recovery coverage

The independent recovery driver waits for actual nonpositive player HP, observes GAME OVER, tracks the title controller's Continue cursor (one DOWN from New Game), then checks a positive chapter, play mode, HP and the original stage after loading the unchanged card. It does not equate selecting New Game with recovery. Pass counts are probe loop counts, not video frames.

| Encounter / card | Starts and acts | Damage during bounded fight | Death → GAME OVER → Continue | Limits |
| --- | --- | --- | --- | --- |
| Boat battle, st0b area 2, chapter 5; flags `1B,1C` | C40 kind `0C`, moves and changes modes; area 2→3 | Boss HP 1856 unchanged; player/vehicle HP reaches zero | PASS: death 10088, title/menu 10394, restored area 2/chapter 5/HP 80 at 10652 | Vehicle failure is observed; direct enemy-hit damage and boss damage not established |
| st13 area 7 boss (sub-gate attribution unconfirmed), chapter 7; upper arrival `(256,-1,3392,0)` | Three C40 kind `11` actors; move and change modes | Player 80→32; a traced actor 1728→1632 | PASS: interior `(0,-1,2500,0)` death 5504, menu 5984, restored area 7/chapter 7/HP 80 at 6320; three further interior controls also recover | Initial lower spawn does not start fight; upper-door controls survive to 35000/40000, but interior positions take fatal damage |
| st14 area 4 boss (sub-gate attribution unconfirmed), chapter 6; flag `27`, position `(-256,-1,-3840,0)` | C40 kind `17`, moving/attacking after intro kind `15` | Player 80→-32 in fight run; traced boss 2048→2000 | PASS: death 7058, menu 7538, restored area 4/chapter 6/HP 80 at 7904 | Ordinary spawn is outside the trigger; no kill/key-route proof |
| Main Gate intro from st1a area 2, chapter 8; ordinary spawn, exploration enabled | Scene transfers through later areas to arena 15; C40 kind `13` acts | Player 80→-64 in recovery run; broad fight HUD 10240→10192 | PASS: death 9728, menu 10220, restored area 2/chapter 8/HP 80 at 10616 | Direct door and direct arena cards can remain inactive; second form/kill not established |
| Main Gate later arena, direct area 15, chapters 8/9/10, with and without `57,58` controls | Empty arena; no active boss established | No player or boss damage established | Not reached in these controls | Requires scene progression; not evidence of a missing boss function |

All these probes exit normally with zero probe errors. The st14 boss and st13 actor HP changes above come from passive per-actor records; the Main Gate broad HUD decrease is weaker evidence and is not credited as second-form damage. No boss kill is claimed. An initial st13 area-3 robot fight and st13 area-11 shop card are not counted as bosses. The failed exploratory title-menu scripts in v2/v3 are excluded from recovery results.

### Late chapter cards

| Stage / area / chapter | Table fact | Observed result | Reach limit |
| --- | --- | --- | --- |
| 26 / 0 / 9,10 | `D_8012E8DC[8..10]` share `D_8012E854`; area 0 handler is `MainGate_step_area_00_raise_pending_chapter`, whose story branch requires chapter 8 | Loaded, green hall and bounded walk; passive read confirms chapters 9/10; no crash or missing-function stop | No later event is established just by changing chapter |
| 26 / 0,15,16 / 11 | Chapter 11 selects `D_8012E898`, the dummy controller table | Loads (hall/empty arena/black-picture categories respectively) | Negative control, not late-story progress |
| 26 / 15,16 / 9,10 | Active chapter table but direct arena/other saved positions | Loads; area 15 empty, area 16 black-picture category | No second-form activation established |
| 29 / 0 / 9,10 (st1d) | `St1d_area_handler_rows[9,10]` select six-area `D_801149F8`, area 0 `func_801004C4` | Interior/enemies; player HP 80→-32; passive chapter-10 load confirmed; nonzero audio tail | First area only, no full six-area traversal |
| 30 / 0 / 11 (st1e) | `D_8010440C[11]` selects seven-area `D_801043D4`, area 0 `func_801002F0`; other chapters dummy | Roll cutscene at pass 6000 and credits at 12000, on frozen same-card PC and Redux; nonzero PC audio tail | Forged ending sequence, not completion of the route to it; origin fallback |

### A5: forged walking can yield black pictures (open coverage finding)

The broad walker samples black backgrounds in st0b, st0c and several st1a areas. Same-card frozen controls at st0b/0 and st1a/10 instead show a cockpit and an island/map view on both PC and Redux at passes 6000/12000. Replaying st0b/0's exact PC input on Redux reproduces the black player/background category at pass 6000. The same-input st1a/10 replay also reproduces a black background at pass 6000. The final 16 same-card/input controls all pass the moment/log checks and reproduce the PC picture category at pass 6000: st0b areas 1,4,5,6,7; st0c areas 1,2,3; st1a areas 6,11,12,13,14,16; and st0d origin areas 2,3. st1a/6 retains visible corridor geometry in both; st1a/13 shows the same platform and black sky. These comparisons classify suspicious pictures only; they do not revisit A3's pixel fidelity or claim state-identical rasterization.

The cheap cause check points to the card/input recipe: a listed player spawn or scene area is not necessarily a walkable room under the selected story state, and exploration can move beyond its intended geometry. st0d's origin fallbacks are weaker still. This does not establish a PC-only missing-geometry bug. The suspicious samples now have Redux category controls, but room-access and walkable-boundary acceptance remain open. Proposed task: validate one load-time pose and walkable boundary for each suspicious area, preserving the paired controls and adding route-aware checks (M, 0.5–1 day; approximately 80–150 lines of survey tooling/tests plus recipe data). No <=40-line runtime correction has been demonstrated.

### A6: door height and scene triggers matter (open route finding)

The st13 boss controller `D_80118C48` spawns three kind-11 actors in `func_80114BC8` unless flag `53` is set. State 1 (`func_80114CF0` / `func_80114D2C`) starts the fight only when the player passes `(u16)y > 0xFFD7` (signed -40..-1) and its other conditions hold; `func_80114E98` activates the actors. Its ordinary lower saved position leaves the spawned actors inactive; the table-derived upper arrival starts the fight and produces damage. st14's `func_80100580` requires the entrance trigger cell near `(-256,-3840)` and flag `27`; merely loading its normal area-4 spawn is insufficient. The sub-gate attribution of these st13/st14 rooms is unconfirmed (`docs/stages.md`); their earlier Clozer/Lake labels were provisional. st1a's intro room likewise needs exploration through its event path. These controls resolve inactive encounters as insufficient entry recipes, not missing-function failures.

Complete entry-attempt coverage still leaves locked/triggered transfers unproved. The entry setup recomputes locks, and st0e's area-0 controller opens slot 3 only after flag `43`. Proposed task: make explicit directed routes for the failed st0e/st13 doors and the remaining unverified same-overlay transitions, checking the passive area before/after each CIRCLE instead of accepting `route done` (M, 0.5–1 day; about 100–200 lines of tooling/tests and small per-door recipes). No lock-bypass patch or blanket-set story flags is proposed.

### A7: key acquisition and later Main Gate fight remain unproved (open)

Code inspection identifies Cardon's item-completion flag `1E`, st14's `27` and st13's `44` (the latter rooms' Lake/Clozer attribution remains provisional). st0e `func_8010B9D0` waits for interaction/answer flags `608/60B`, shrinks the item and then sets `1E`; the copied non-Cardon path sets `27`. A child marker's coordinates are not a valid player spawn recipe: exploratory st14 cards placed at that marker fall outside the floor before pass 5300 and are rejected as key-access evidence. The v9 Cardon control at `(1278,-385,2816,0)` with `43,608,60B` reaches completion `1E` by pass 5520 and starts scene `19` (hex); because `608/60B` were forged, this proves only the completion handler under artificial preconditions. The same location with `43` alone, or `43` plus prerequisite flags `52E,52F,530`, does not acquire `1E` before death. The latter does produce `609,60A,60B`, as the selector predicts. st14 area 4 at `(-256,-1,768,0)` with `531,532,533` produces `608` but not `27` by pass 20000. st13 area 2 at its ordinary spawn with `4C,534,535,536` produces `63E,63F,640` but not `44` before death; the no-prerequisite control also fails to acquire it. These probes use a prompt driver that selects the first answer, but do not establish spawning and physically collecting the scene-owned items. The earlier generic walker selected the second answer when a two-choice prompt was present; its failure to acquire an item is not a runtime bug.

The st1a area-2 controller starts its scene descriptor only while `57` is clear, then advances to scene `44` when that flag changes during the live event. Forging `57` already set skips this state; it does not recreate the scene or its actors. The area-15 handler similarly waits for a live `58` transition before scene `45`, then `6C` before the next transition. Direct area-15 cards with `57/58` therefore do not establish a broken second boss. Proposed task: derive the scene-owned item/actor spawns and the minimal pre-event card recipes, collect the three keys with actual interaction, and continue through the Main Gate forms with a bounded fight/recovery case for each (M, about one day; 150–250 lines of tooling/tests plus recipe data). No completion flag is credited as an acquired key, no second-form kill is claimed, and no <=40-line production fix is justified.

### Audio and evidence limits

The per-area table records nonzero tail samples everywhere except st0d origin areas 2/3. Some inactive/transition controls also end silent: the idle Main Gate door card has an all-zero final tail at 35000, and recovery can stop before a new sound begins (peak 2 immediately after Main Gate Continue). None establishes an unexpected PC-only sound stop. A sound diagnosis needs a time-aligned paired capture through an actual active encounter; a nonzero tail alone is not audible acceptance. No A2–A4 work, audio ACK, renderer ACK or timing adjustment is included.

Evidence is ignored under `build/pc/ahead/m7-ahead2-r1/`: `facts-v2.json`, `cases-v2.json` through `cases-v9.json` (card hashes, positions, flags and bounds), `summary-v*.json`, each case's `states.json`, `acts.json`, `probe.log`, pictures, and passive `watch.jsonl` where enabled. The local-only `prepare*.py`, `survey*.py`, `observe*.py`, `confirm.py` and `replay.py` are the harness. The matching ELF/data are inputs to table decoding, not committed artifacts. `confirm/` contains four frozen Redux confirmations; `replay/` contains exact-input picture controls. Only visual categories are compared here.

The accepted PC batches contain 250 runs: v2 148, v3 26, v4 13, v5 6, v6 31, v7 11, v8 8 and v9 7. Farm runs are `cfmcdznu`, `cg2vqvw1`, `cgg0txnt`, `cgom9y14`, `cgx8grpn`, `ch2pzd7c`, `chco7qak` and `chiwojoy`, registered to this task as j1070, j1071, j1072, j1076, j1078, j1079, j1082 and j1083. Each used one eight-core allocation, sequentially. Earlier setup/driver-development runs are excluded. `farmwake` was unavailable in this environment; own-task servbot records and bounded status checks tracked completion. Redux frozen and exact-input confirmations are separate local jobs, not farm function-test suites. The final local job j1084 exits 0: all 16 additional replay controls pass with no log problems. In total, 22 Redux runs validate 28 captured moments (four frozen comparisons with two moments each, two exact-input replays with two each, and 16 exact-input controls with one each). All reproduce the compared PC visual category. This is bounded picture classification, not pixel-fidelity or state-equivalence acceptance. Redux reports BIOS SCPH-7001 (US) (502224b6); the image is used as a black box and never read. Results are in `confirm/*/result.json`, `replay/*/result.json` and `replay-early-summary.json`.
