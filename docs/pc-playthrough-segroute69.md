# P-S69: earned Lake loadout and damage

This continues P-S67's HP80 earned chain. The inherited Woods 0x604 override
remains a survey prerequisite; the new shops, chests and equipment changes use
inputs. No new equipment or position override is applied. Existing route IDs
and endpoints remain registered.

## Second battle: native PC observations

`tools/pc/lake_damage.py` observes the native PC executable with GDB; it does not
read or change Redux memory. Event `p` is `frame_calls` at function entry; the
matching Jev top is `pass=p+1`. The retained complete traces are beneath
`build/pc/lake-damage/earned-sources-valid/` and `recipe-sources-valid/`.

| Measurement | Earned HP80 chain | Historical recipe chain |
|---|---:|---:|
| Observed interval, event p | 44833..50336 | 30871..36000 |
| Initial boat HP | 2048 | 2048 |
| Initial boss part HP | 1856/1024/1024/576/576 | same |
| Buster attack/energy/range/rapid levels | 1/1/0/0 | 7/4/2/3 |
| Buster damage / simultaneous shots / TTL / cooldown | 32/4/18/4 | 90/7/26/1 |
| Accepted Buster hits | 7 × 32 = 224 | 59 × 90 = 5310 nominal |
| Actual boss HP removed | 224 | 5056, clamped at zero |
| Final boss part HP | 1856/864/960/576/576 | 0/0/0/0/0 |
| Boat nominal damage | 2080 | 1808 |
| Actual boat HP removed | 2048 | 1808 |
| Final boat HP | 0 at p50260 | 240 when boss dies p35999 |

The winning script fires the Buster with SQUARE. The equipped special is
Shining Laser, but it is not fired. Damage cut does not reduce boat damage.
The measured deciding difference is the combined Buster loadout: damage,
capacity, range and firing rate. This is not an ablation proving any one part
necessary. The base Buster range is 18 × 100 units; observed cannon separations
often exceed it. Failed targeting-order and L2/manual-pitch trials do not prove
that a cheaper loadout or better tactics cannot win.

| Boat hit | Earned count | Recipe count | Source and first event p (earned / recipe) |
|---|---:|---:|---|
| 4 | 40 | 40 | projectile pool 0x8009CF88 slot1, actor 0x8009D094, kind0, byte3=4; 45085 / 31123 |
| 10 | 122 | 110 | shared explosion scratch 0x800986C0, `StgFx_step_effect`, same impact position as projectile; 45088 / 31126 |
| 14 | 6 | 6 | coincident 4+10, 46803 / 32841 |
| 20 | 2 | 4 | coincident two 10s, 46806 / 32843 |
| 48 | 12 | 8 | boss pool 0x800C3580 slot0, collision link at +464 (0x800C39E4); 47574 / 33612 |

The 48-point attack is a targeted strike: `func_8010552C` calls
`func_800341BC` using the current player position and radius60, with damage word
0x04000030. It is not evidence of a boat ram. The final earned 48-point hit lands
with only16 HP remaining, explaining nominal2080 versus actual2048. Tests cover
this clamping distinction. Source collision write p precedes boat-hit entry by
one pass; the table reports collision-source p.

The level table comes from EXE pointer 0x80089EAC+4 -> 0x80089B6C, eight-byte
records indexed independently by attack, energy, range and rapid. Native shots
are in pool 0x800BFB20 (16 records, stride0x10C), not the enemy projectile pool.

## Shop and ancestry

At the original Lake takeoff the chain holds380z and Refractor0x528. Thus the
Junk Shop already offers 0x505 (Parts entry5, 3400z) and 0x502 (entry2, 9600z),
but the shortfalls are3020z and9220z. Prices are ten times the u16 words in
`D_8008FD3C`; selling pays `floor(word/4)*10` zenny. Part stat bytes are the final
four bytes of each eight-byte `D_8008FE60` record, in attack/energy/range/rapid
order. The decoded shop rules are also documented by lane6's P-S49.

`config/pc_play_seg_lake_earned_range.press` branches from the existing earned
Cardon chapter4 card. It earns Support Car and Jump Springs, sells Turbo Charger
beta0x50F for30z, buys Range Booster alpha0x50B for400z and equips it with
0x50D. The card `card-lake-earned-range-takeoff-survey` is a copy-chain save at
42603, checked42600 and run42604: Lake stage13 area0, (-1664,-129,1376), yaw3072,
HP80, 10z, levels1/0/2/0 and slots14/12/0. Range improves toTTL26, but shot
capacity falls to3. This variant's first-battle trials lose the boat; there is
no second-battle success claim for it.

`card-lake-earned-boat1-won-survey` saves the unchanged original first-battle
winning input file at43811. Its pre-save endpoint43810 is Lake stage13 area0,
(1800,-129,-40), HP80, chapter5, 380z and the original levels1/1/0/0. It preserves
the first win while allowing a return through Wily's house to Downtown.

`config/pc_play_seg_lake_earned_pair.press` starts from that earned first-win
card. It returns to the Old City, obtains Motor0x55E at (3346,3551) by interaction,
and sells it in the Junk Shop for1280z. The resulting1660z still cannot buy
0x505 (1740z short) or0x502 (7940z short). It instead buys Sniper Unit0x509
for860z and Power Raiser alpha0x50A for520z, equips both and returns to Lake.
The copy-chain card `card-lake-earned-pair-takeoff-survey` saves26389, runs26390,
and checks26380: stage13 area0, (-1664,-129,1376), yaw1072, chapter5, HP72,
280z, slots10/11/0 and levels2/1/2/0. These give40-point shots, capacity4,
TTL26 and cooldown4. The remaining shortfalls are3120z and9320z. The Motor sale
and both purchases are inputs; no part, money, health or position override was
added. Special-weapon development remains lane6's work.

## Purchased pair in the second battle

The first complete observation of this branch is retained at
`build/pc/lake-damage/pair-01-valid/`. The boat initializes to2048 at p30415.
The boss initializes to5056 at p32983, by which time boat HP is664. Through
p36002 the boss loses3056 actual HP:78 accepted40-point hits give3120 nominal,
with64 lost to part overkill. Final part HP is1856/144/0/0/0. Boat damage is
40×4 +110×10 +6×14 +2×20 +14×48 =2056 nominal, clamped to2048; the last48 lands
with40 left at p35924. The boss initialization is significant: its core HP is0
before that point in this reloaded overlay, so the boss summary starts32983
rather than treating0 as the initial boss HP.

The final input route wins. `pc_play_seg_lake_earned_intercept.press` reuses the
Motor sale and pair purchase, intercepts the early projectile pool before
switching to the boss, and compensates vertical aim by100 units for the muzzle.
It predicts curved cannon motion (lead0.7) and targets parts3/4/2/1 before the
core. It fires only the Buster. The complete native trace is
`build/pc/lake-damage/pair-intercept-win/`: at p32983 the boss has5056 HP and
the boat1778, versus664 with the same pair in the first losing trial. The
combined targeting/aim changes preserve1114 additional HP before the boss;
this is not an isolated ablation of interception alone. Boss HP reaches zero
at p38190, with494 boat HP. Accepted hits are129×40=5160 nominal,5056 actual.
Total boat damage is20×4 +45×10 +16×48 +4×64 =1554. The four64 hits first occur
at p36784, hit word0x49000040; native source observation is retained separately
in `pair-win-64-source/`. Collision p36783 identifies enemy projectile
pool0x8009CF88 slot5, actor0x8009D4C4, link0x8009D560, kind2/byte3=0.
`func_8010FC18` writes this homing-projectile damage word. At p41838 the replay reaches chapter6, stage11/area2,
(-512,-257,-768), yaw2048, playerHP72, boat494,280z. It then enters the Lake
sub-gate by the actual area2 door at(-512,-256,-368), facing2048. The earlier
(-512,-620) waypoint was too far from that door; moving to z=-464 opens it.
No expensive part or special weapon was needed for this win. The inherited
Woods survey prerequisite remains; this is not a fresh New Game completion.

Private trials are retained beneath `build/pc/segroute69/`:18 linear-lead and
18 manual-aim trials on the original loadout;9 pair target-order/lead/height,
9 approach-policy,6 curved-motion,6 spaced-shot and6 distance-choice trials.
The four input-equipped3/0/0/0 trials and four3/2/0/0 trials all lose. Removing
the Range component gives48-point shots but onlyTTL18. Five of six early
projectile-interception trials win (end boat494/874/636/842/586); extending
interception into the boss phase loses with the core1856 left. The first
winning trial is retained, rather than selecting a later result for boat HP.
No measured PC stop or incorrect game behavior was identified, so there is no
game C or timing repair. The native logger and damage observer expose route
facts without changing the live FIFO protocol.

The new copy-chain cards retain both checkpoints without overrides:
`card-lake-earned-boats-won-survey` / `seg_lake_earned_boats_won` saves41839,
runs41840, checks41838 at the chapter6 shore above;
`card-lake-earned-ruins-survey` / `seg_lake_earned_ruins` saves44999, runs45000,
checks44996 at stage20/area0, (256,-34,-29440), yaw2048, HP72. Both start from
`card-lake-earned-boat1-won-survey` and replay the same full interception file.
The manifest now has262 entries (257 inherited, five added); all old IDs and
endpoints remain.

## Replays and Redux limits

All three new committed press files replay through their full registered end on PC
with errors0 and midpass0. The first-win copy card reuses the unchanged original
winning file. The release check covers all registered entries and card ancestry;
it does not establish Redux equivalence or remove inherited survey prerequisites.

Each new press file received one Redux comparison from its parent card with
`--min-hold 1`. Range compares SAME through7872 (844 states) in the requested
4500..7900 interval, then Redux raises a CPU exception/pause at PC80011CEC,
RA80011EB8 and times out at300s. This is a partial comparison. Pair's first
difference is5072, SAME5068: PC gmode3/mode0 versus Redux gmode2/mode11.
39of851 lines differ through7900: one gmode/mode sample and 38 rand_calls-only samples. Core state is equal again by7900. The interception file also first differs5072,
SAME5068, with the same gmode/mode values and39of851 differing lines. Each was
compared once from the first-win card. All compared windows end before the first new press at8000, so they provide no evidence about the shop, Motor or battle inputs. The interception comparison repeats the pair input prefix and gives the same result. No later equivalence is claimed. The original
takeoff review retry compares SAME7900 (851 states) before the known7928 pause.

Onward key-waypoint trials from the retained entrance died before any key: jumping/shooting at47756, walking with reactive Buster bursts at46802. The first took32-point hits (72→40→8→0); no onward key or Clozer progress is claimed. These private trials are not new committed press files.
