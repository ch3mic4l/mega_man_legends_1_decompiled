# Ahead of the route: forged story-card survey

These cards are survey devices, not a playable route or evidence that M10's full-playthrough exit is met. Lane6's real route remains in `docs/pc-playthrough.md`. This survey starts at table-derived spawn points in later overlays and selects their chapter controllers. It does not claim that the forged story state is reachable by playing.

## Card facts and reproduction

`tools/pc/story_card.py INPUT OUTPUT` edits one valid BASLUS-00603 save on a memory card. Output must be a new file under `build/`. Corrupt checksums and ambiguous save selection are refused; `--name` selects a save on a card with several. The directory, other saves, and icon data are preserved. The modified image is sealed with the existing `savesum_check.seal` implementation and can be checked with `tools/pc/savesum_check.py`.

The offsets come from `Save_image_build` and `func_80065AA8` in `src/main/game_80064060.c`:

| option | saved field | game fact |
|---|---|---|
| `--chapter N` | image +0x196/+0x197 | current/pending `Game_work +0x52/+0x53`, `D_800C1B62`; Continue copies pending to current (`func_80015734`); individual overlay tables determine which chapter values are valid |
| `--set-flag N`, `--clear-flag N` | image +0x380, 256 bytes | `Sce_flag`, numbered with mask `0x80 >> (N & 7)` |
| `--player-byte OFFSET=VALUE` | selected saved bytes only | Player_work +0x16A..0x16C, +0x170..0x173, +0x44C, +0x44E, +0x44F; selector meanings are deliberately left unnamed |

Flag operations model the game functions `func_8001DA8C` and `func_8001DCD0` (`src/main/game_80017618.c`), including the first-free inventory slot for flags 0x500..0x51F, the dependent flags for the item/equipment ranges, and the mode counter at Player_work +0x16C. Clearing an item removes its first entry from both saved lists; it does not recursively clear dependent flags. Setting a flag twice retains the game's duplicate-slot behavior. This is not an arbitrary inventory-byte editor.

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
image, `func_8003BE6C` (`src/main/game_8003BE40.c:95`) unpacks them on a load, and `func_8001DA8C` sets the item flags. Names are
proposals (Capcom style, `docs/naming.md`); `include/plwork.h` is not renamed here. A field whose effect is not traced stays unnamed.

| Image | Player_work | Proposed name | Meaning | Evidence |
| --- | --- | --- | --- | --- |
| +0x1CE | +0xB0 | `life_max` | The life gauge maximum. New Game sets 0x50; a load sets both life (+0x6E) and the maximum from this byte pair, so a load starts at full life. Shop item 0x23 adds 0x10 and refills; the HUD draws one cell per 16 | `func_8003BE6C`; `func_800572C8` (`game_800485E4.c:6568`); `func_8005C9BC` |
| +0x1D4 | +0x16A | (unnamed) | START-screen setting 1 (owned with flag 0x520). In a hit, the action becomes 0xC (knock-down) once the hit counter +0x73 passes `(s8 +0x16A + 1) * 16` | `func_8005F608` (`game_8005ECE0.c:372`), `D_8008DAF4`; `Player_hit_react` (`game_8003BE40.c:3347`) |
| +0x1D5 | +0x16B | (unnamed) | Settings 2 and 3 (bits 1 and 0; flags 0x522, 0x521); effect not traced | `func_8005F608` |
| +0x1D6 | +0x16C | `damage_cut` | Setting 4, owned with flag 0x53A: 0 is off, on is the number of flags 0x53A..0x53C set (`func_8001DA8C` recounts while it is on). Each hit loses `damage * n >> 2`, at least 1 left | `func_8005F608`; `Player_hit_react` (line 3367) |
| +0x1D8 | +0x170 | `special_on` | The active special-weapon slot (0: none): +0x172 when armed and allowed, else 0, at each stage step | `game_8001F23C.c:155` |
| +0x1DA | +0x172 | `special_slot` | The chosen special weapon, slot 2..13 (the START screen's weapon list); the load refreshes that slot's row (`func_80037594`) | `func_80060618` (`game_8005ECE0.c:852`) |
| +0x1DE | +0x44E | `special_allowed` | Signed; above 0 allows the special weapon. Each stage's entry set-up writes it (st1a `Stg_entry_setup`: 1, or -1 in three scene entries) | `src/ovl/st1a/text.c:51` |
| +0x1DF | +0x44F | `special_armed` | START-screen choice 1 toggles it (armed: +0x170 = +0x172) | `func_80060618` step 2 |
| +0x1D9, +0x1DB | +0x171, +0x173 | (unnamed) | +0x171 is copied from +0x173 at each stage step; New Game sets +0x173 to 1 | `game_8001F23C.c:163`, `func_8003BE6C` |
| +0x208..0x20B | +0x450..0x453 | `buster_part[3]` | The equipped buster parts, each part flag − 0x4FF (0 empty): two slots, three with flag 0x526. The fourth byte is saved with them but not summed | `func_80061320` (`game_8005ECE0.c:1273`) |
| +0x20C | +0x454 | (`f454`, existing) | The owned parts list, part flag − 0x4FF in the first free byte | `func_8001DA8C`, `func_8001DCD0` |
| +0x22C + 8k | +0x4F4 + 8k | `slot[k]` | 16 eight-byte slots: four levels (bytes 0..3) index halfwords 0..3 of the rows of `D_80089EAC[k]`; the s16 at +6 is the slot's energy, filled to halfword 1 (`func_80037534`); shl_0d counts it down unless it is 0x7FFF | `func_80037534`..`func_80037664` (`game_80037534.c`); shl_0d `text.c:112` |
| +0x234 | +0x4FC | `buster_attack` | Slot 1 level 0: shot damage (halfword 0 of the buster rows), also the shot colour | shl_0a `text.c:230`; `func_800437F8` (`game_800426F8.c:574`) |
| +0x236 | +0x4FE | `buster_speed` | Slot 1 level 2: the shot speed (`D_80097DD4[level]` scales the velocity) | `func_800437F8` |
| +0x235, +0x237 | +0x4FD, +0x4FF | (unnamed) | Slot 1 levels 1 and 3, rebuilt with the other two | `func_80061320` |

The four buster levels are rebuilt by `func_80061320` whenever the parts change: the sum of bytes +4..+7 of each equipped
part's row of the 32-row table at 0x8008FE60 (row = part flag − 0x500), each capped at 7. Flags: 0x500..0x51F a part owned (and
flag + 0x80), 0x523 the life item bought, 0x526 the third parts slot, 0x53A..0x53C the damage cut, 0x4C0 + k special weapon k
owned (`func_80060618` step 3). On the pad, TRIANGLE fires the armed special weapon (measured: one press took 128, slot 13's
level-3 damage, from the arena-15 boss).

### The `--equipment maingate` recipe (forged)

`story_card.py --equipment maingate` writes this loadout the way the code above sets it. It is **forged**: nothing shows that a
live route reaches the Main Gate with it. It reads the parts table and the slot tables from the user's own
`extract/us/disc/ROCK_NEO.EXE` at run time (`--exe`); no table value is stored in the repository.

| Part | What is written |
| --- | --- |
| Buster | Parts 0x502, 0x505 and 0x514 owned and equipped in three slots (flag 0x526); the levels rebuilt as `func_80061320` does (attack 7, so 90 a shot against New Game's 24) |
| Life | Flag 0x523 and the maximum (and life) 80 + 16 = 96 |
| Damage cut | Flags 0x53A..0x53C, +0x16C = 3: the arena boss's 48-point hit becomes 12 |
| Special weapon | Flag 0x4CD; slot 13 (shl_0d, a beam) at levels 3/3/3/0 with its energy filled (0x7FFF, never counted down); +0x172 = +0x170 = 13, armed, allowed |

The flag side effects are `func_8001DA8C`'s (the inventory list, flag + 0x80, the 0x5BA..0x5BC chain). A second run on the
forged card is idempotent: no second life item and no duplicate part. `tests/test_story_card.py` checks the recipe against
synthetic tables.

## Measurement contract

Each target uses the same card on PC and Redux, with scratch/private cards so neither backend changes the input. The walker is `doorroute.Walker` in EXPLORE mode, deterministic seed 20261111, with its normal text handling, jump recovery and combat behavior. It spends no Jev API budget. An adaptive walker on each backend establishes reach; a replay of the same input establishes where the backends differ.

Picture comparison uses `redux_frame`/`frame_run` state checks: chapter selection alone does not establish the same moment. Stage, loaded window, display-buffer state, and counter-minus-pass must agree before a pixel result can establish fidelity. Redux repetitions must agree. Unexplained pixel differences are not acknowledged as R9 ties, and differences in state words are not excused as rasterization. No renderer or hardware behavior is inferred from these survey images alone.

## Targets and results

Targets are ordered Cardon, Lake Jyun, Clozer, then Main Gate. The area names retain the evidence limits of `docs/stages.md`: st0c and st0e both have the Cardon Sub-Gate label, without a proven division between them; st0d is Lake Jyun, without proof that area 0 is its sub-gate interior. No later boss room has a sufficiently established name in that stage table to claim a boss survey here. The Ocean Tower boss is earlier than this task's scope. This survey does not cover a boss kill or the later ending.

All four cards use entry 0 and candidate 0 of `stage_spawns.py`, the stage's own player-0 spawn list. Chapter 3/4/6 are valid table selections used as survey hypotheses, not canonical route recipes. Main Gate's controller explicitly distinguishes chapter 8 (`st1a:func_801009E0`). The matching overlay ELF's next symbol bounds each chapter table to 16 rows; its selected area-0 handler is:

| Target | Stage / chapter | Saved position x,y,z,angle | Chapter table → area table → handler |
| --- | --- | --- | --- |
| Cardon family | 14 (st0e) / 3 | -3179,-385,2816,0 | 8010FF04 → 8010FEE0 → 80100370 |
| Lake Jyun | 13 (st0d) / 4 | -1280,-129,1280,0 | 8010C3FC → 8010C33C → 801005B8 |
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

The first version edited image +0x196 only. A GDB watch showed Continue correctly unpacking that byte, then `func_80015734` replacing it with the unchanged pending byte at +0x197. The corrected tool sets both, and the synthetic regression checks both. Preliminary chapter-zero probes in the parent evidence directory are excluded from the results above. The correction is a one-line assignment plus comments/assertions, in its own tooling commit; game C and PS1 bytes are unchanged.

### A2: early loop/CD phase differs (open)

A full 0x210-byte Game_work read at every loop top for passes 1..5300 finds the same first difference on all four inputs: pass 82, offsets +0x1BA/+0x1BC/+0x1BD, PC `FF 00 00`, Redux `00 10 10`. These are the id and w4 bytes of the first `SndSlot8B` at +0x1B8 (`game_80017618.c`); chunk-record type 5 populates them. PC's entire pass-82 Game_work equals Redux's pass 81. The first CD-counter split is earlier, pass 43: PC cd 1+29, Redux cd 2+1. The since counter already differs at pass 1 (0 vs 1); that convention alone does not establish a scheduling cause.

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
