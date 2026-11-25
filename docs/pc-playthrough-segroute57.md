# P-S57 — Woods defeat condition and inherited loadout census

Woods `0x604` remains unearned. The input-earned road card reaches the
phase-two boss, but the bounded carrier trials below earn neither a delivery
nor boss damage. Breaking the phase-one gauge is a prerequisite, not the
defeat event. The current chapter-8 chain still inherits its disclosed
`0x604` survey and the older attack loadout. No route IDs are retired and
the raised Clozer boss entrance is outside this investigation.

## Exact Woods condition

The setter is the Woods boss death handler,
`src/ovl/st0a/text_80108794.c::func_8010E254`, state 3. With
`D_80098A58 & 0x08000000` clear, it sets boss `f09 = 9`, calls
`func_8001DA8C(0x604)` and `Contact_clear_carry_links(PS1_A(rec))`, sets
`f440 = 0x200` and calls `func_8005D6E8(rec)`.
The preceding states run the death effects and animations. This is a boss
defeat event in stage 10, after the road approach and phase-one gauge break;
neither a conversation, pickup nor crossing the arena boundary sets it.
Other overlays reuse the flag number, so a Flutter conversation setting
`0x604` does not establish the Woods defeat.

The remaining input condition is a successful carrier interruption while
the Servbot still holds its bomb:

1. `text_80103168.c::func_80104154` calls `func_8010490C` when carrier
   `f328 & 4`. The hit word `f33C` must have nonzero low 24 bits and a class
   in mask `0x38000000`; carrier `f328 & 8` must also be set. Damage is
   accumulated in `f332`, which decays by one per carrier update. Reaching
   the carrier metadata byte at `+0x29`, or a hit with class `0x20000000`,
   switches `f09` to 1, clears the state halfword and turns it opposite
   its partner boss's facing. Target lock alone does not satisfy this.
2. `Stg_step_servbot_hit_reaction`, state 2, waits for signed `f32E < 0`. Only with
   `f328 & 0x20` still set does it release the carried bomb and set mask `0x04`
   in the partner boss's byte `+0x0F` (partner address at carrier `+0x368`).
   Hitting after the normal throw has cleared that bit cannot deliver it.
3. `text_80108794.c::func_8010C0A0` consumes the partner bit when boss
   handler 3 completes and selects handler 5. `func_8010DAA8` sets
   `f440 & 0x400` after its first animation. The normal damage path then
   uses the boss kind metadata byte at `+0x0B`.
4. A lethal subtraction is submitted through `f454` to `func_8010EBE8`.
   It selects death handler 8 only when `func_80042208()` succeeds;
   otherwise life is held at 1. The latter function, in
   `src/main/game_8003BE40.c`, succeeds exactly when signed
   `D_800B521E[0] >= 0` and sets `D_800B55F9[0] = 1`.

A passive one-pass replay of search trial 064 read the actual kind-table
entries: carrier metadata at PS1 `0x8008F2FC`, threshold 30; boss metadata
at `0x8008F4EC`, delivery damage 255. Boss life was 1536. Thus seven
255-damage deliveries would be required if these are the only damage
events; six leave 6 life. The earned shop buster's measured damage 32
(P-S53) exceeds the carrier threshold, provided a hit is admitted.
No delivery was earned in this replay, so the subtraction sequence is a
code-derived condition, not an observed seven-delivery route.

The collision registration in `func_80104154` is a radius-40 sphere centered
40 above the carrier's position, gated by carrier `f328 & 2` and a live
record. The detail trace observes bomb-carrying states and target lock,
but no low-24-bit carrier hit at its sample points. A missing sampled hit
does not prove the absence of a transient hit between observations.

The arena controller, `text_80114268.c::func_80114268`, first needs player
`x < -0x900` and `func_80042208()` success; it clears `0x10` and sets `0x26`.
It then waits for `0x604`, stops text, starts fade `0xE`, counts `0x2E`,
and waits for both `D_80098A72` and `D_80098788` to clear before setting
`0x10`. Crossing the x threshold starts this controller; it does not
replace the boss-record conditions above.

## Input search and its limits

The completed 90-minute search starts from the earned
`card-road-stage10` produced by release run `run-vubd05l4`. Its prefix is
the unchanged `config/pc_play_woods_boss_mines.press`, through pass 7606:
HP34, gauge 0, boss life1536. The driver moves relative to the boss,
settles with R2 alone for 12 passes, aims toward the carrier and requests
shots during the bomb window. A passive GDB reader supplies observations;
the only game actions are ordinary pad inputs. No RAM writes, actor
relocation or hit injection are used.

There are 671 completed trials, zero probe errors, 918 requested firing
acts and 2790 sampled carrier locks. Minimum sampled boss life remains
1536; maximum sampled carrier accumulation is 0; no carrier return
handler, delivery or `0x604` is observed. These are counts of acts and
observations, not verified bullets or independent carrier encounters.
The finite search does not establish impossibility or a PC defect.

Parameters are radii 900..2300 in steps of 200; facing offsets 0,
plus/minus 256, 512, 768, 1024, 1280, 1536, 1792, and 2048; fire delays
0/4/8/12; manual-direction or lock-guided aim. The Cartesian product is
shuffled with Python `random.Random(57)` and bounded at 5400 seconds or
1024 trials, stopping earlier on a carrier return, boss damage or `0x604`.
Both aim modes hold R2 and can acquire automatic lock. They do not prove
coverage of freely aimed trajectories. The observer samples every four
passes, so short-lived hit fields can be missed.

Private evidence: `/tmp/seg57-search-full.py`, `/tmp/seg57-reader.py`,
`/tmp/seg57-gdb`, `/tmp/seg57-full.log`, and
`build/pc/segroute57/manual-full/results.jsonl`. Each trial retains its
ordinary `script.press`, `driver.jsonl` and `probe.log`. The detailed
trial-064 replay is in `build/pc/segroute57/detail-replay` with passive
actor samples in `build/pc/segroute57/detail-actors.jsonl`.
These are local investigation artifacts, not release milestones.

Two follow-up input searches vary firing cadence and CROSS timing from
the pure-buster gauge endpoint (pass10078, HP64). Holding CROSS together
with R2 is only a button attempt, not proof of a jump; the separate
airborne driver releases R2 for its CROSS interval before aiming again.
The R2/CROSS batch completed 202 trials (97 ground, 105 CROSS-with-R2),
with 32698 requested firing acts and 1351 sampled locks. Minimum boss
life remained 1536 and maximum sampled carrier accumulation was 0.
The separate airborne batch completed 92 trials (44 ground, 48 air),
with 13479 requested firing acts and 654 sampled locks. Both batches had
zero driver/probe errors and observed no return handler, delivery or
`0x604`. Neither changes release inputs or supplies an accepted route.

The original airborne counter reported accumulation 16 in trial 059
(radius 2200, facing offset 1536, delay 4, air mode). P-S61 rechecked
the actor identity: this value belongs to a selector-1 actor, not the
vulnerable selector-0 carrier. Actual carrier accumulation stays zero.
That trial ends dead,
with boss life still 1536. The air driver releases R2 and holds CROSS for
8 passes in a 48+delay cycle, then returns to aiming/fire and releases
again at cycle 44+delay. Trial 006 independently observes player handler
7 and y down to -155, supporting actual airborne motion in this batch.

Private follow-up evidence is in `build/pc/segroute57/jump-burst/` and
`air-burst/` (`results.jsonl` and per-trial drivers); drivers and stdout
are `/tmp/seg57-search-jump.py`, `/tmp/seg57-search-air.py`,
`/tmp/seg57-jump.log` and `/tmp/seg57-air.log`. The runs lasted 2710.18
and 1209.77 seconds respectively. Across all three batches, 965 completed
trials supply bounded negative route evidence, not an impossibility claim.

A focused follow-up uses air mode at radii 2000/2100/2200/2300/2400,
facing offsets 1408/1472/1536/1600/1664 and delays 0/2/4/6/8, with the
same seed, prefix and passive reader. Its first five completed trials
stopped after 71.85 seconds on a false candidate: the scratch
`deliveries` counter counted eight sampled kind-0/f09=1 states without
validating the record selector or dispatcher. Those are not deliveries.
A separate full input replay of trial 004 to pass15602, sampled every
pass from13500, identifies the candidate as selector1 at PS1 `0x8009FC48`:
its f328, f332 and hit word remain zero in the candidate states. The
actual selector0 carrier at `0x8009F108` has 217 samples and no f09=1
observation. Its bomb-carrying sample at13601 has f328=0x2E. The replay
ends dead with boss life1536 and zero probe errors. The scratch
`SUCCESS.json` is rejected; no return-handler execution is established.

The continuation skips those first five parameter combinations and stops
only on sampled boss life below1536 or `0x604`. In 1205.61 seconds it
completed 85 trials, with zero driver/probe errors, 11337 requested firing
acts, 271 sampled locks, minimum boss life1536 and maximum sampled
carrier accumulation0 after the P-S61 selector correction. No `SUCCESS.json` was produced and no `0x604`
was observed; 74 endpoints are dead. Its 23 unvalidated candidate-state
samples likewise do not establish any delivery or return-handler event.
The first five trials requested 860 firing acts and sampled 32 locks;
all five end dead, minimum boss life1536, maximum carrier accumulation0 after that correction, zero
probe errors and no `0x604`. Together with the original three batches,
1055 completed trials have earned no Woods defeat. This remains a finite
search with sampled observations, not an impossibility result.

Private evidence: `build/pc/segroute57/air-focused/`,
`air-focused-continued/`, `return-replay/` and `return-actors.jsonl`;
`/tmp/seg57-search-focused.py`, `/tmp/seg57-search-focused-continued.py`,
`/tmp/seg57-reader-return.py` and `/tmp/seg57-return-replay.log`.
The earlier zero candidate counts are unchanged; the focused replay
shows why that counter alone cannot identify a carrier interruption.

To reproduce the aggregate from the retained results:

```python
import json
from pathlib import Path
rows = [json.loads(s) for s in Path(
    'build/pc/segroute57/manual-full/results.jsonl').read_text().splitlines()]
print(len(rows), sum('error' in r for r in rows),
      min(r['life'] for r in rows), max(r['damage'] for r in rows),
      sum(r['deliveries'] for r in rows), sum(r['flag604'] for r in rows),
      sum(r['shots'] for r in rows), sum(r['locks'] for r in rows))
# 671 0 1536 0 0 0 918 2790
```

## Next forge: attack flags and loadout

Tracing `card-ch8-chained-heal` backward leaves three override nodes:
the raised boss entrance, `card-woods-boss-604` (`set_flags: [0x604]`),
and `card-attack-boss` (eleven flags and `equipment: uptown`). The raised
entrance is excluded. The next upstream forge is therefore the attack
survey, reached through `card-road-stage10-604-recipe`. P-S52/P-S53 already
provide an input-earned attack win, raid, heal, shop and road alternative;
they are not yet the parent of the active `0x604` survey chain.

Fresh save-seal-checked cards from `run-vubd05l4` show all eleven attack
survey flags set on `card-attack-unforged-win` by existing inputs:
`0x386, 0x38E, 0x52D, 0x605, 0x607, 0x608, 0x609, 0x60B, 0x60D, 0x610,
0x611`. This card has HP11/max80 and initial equipment; the forged attack
survey has HP96/max96 and its uptown equipment. Later ordinary story
progress clears several of these flags; retaining all eleven forever is
not the replacement condition.

A separate, explicitly forged survey copy adds **only `0x604`** to the
earned road card. The unchanged `pc_play_forest_entrance.press` reaches
stage3/area2 at pass19300, position `(6144,-1,24576)`, yaw2136, chapter2/2,
HP80, with zero probe errors. At the manifest's passes17600 and19290,
all parsed state-line fields agree with the historical release replay
except HP80 versus HP96, including `rand_calls` (29611 and29946).
This isolates an ordinary-input continuation without the old equipment
for this leg. It does not earn `0x604` or validate the later combat legs.

Evidence is under `build/pc/segroute57/ancestry/`: `result.json`,
`forest-existing/probe.log`, and `card-forest-entrance.jev`; the comparison
is `build/pc/release-check/run-vubd05l4/card-forest-entrance.jev`.
The next unchanged file, `pc_play_seg_cardon_chained.press`, was replayed
to its full pass51500 from that saved HP80 Forest survey card. It first
samples HP0 at28488 in stage12/area0, position `(-8222,-64,-1978)`, yaw368,
chapter3/3; the preceding sample at28484 has HP2. Later recorded presses
pass through death/title and start a new game: the pass51500 endpoint
is stage1/chapter0, not the intended stage14/chapter3 pending4 handoff.
The replay has zero probe errors. Thus simply replacing the parent and
loosening HP assertions would admit a failed route. An input-earned
heal or avoided damage is still required before this continuation can
replace the old loadout ancestry. This test does not distinguish how
much of the loss depends on equipment versus the smaller initial HP.
Note: `ancestry/cardon-unchanged/probe.log` and `cardon-result.json`.

The original manifest and all downstream IDs remain unchanged until
this health/combat difference is routed and validated.
No new press file or PS1 acceptance claim is introduced by this study.

The `/tmp/seg57-*` drivers and logs cited above are ephemeral local
artifacts and may disappear after a reboot; the retained build evidence
does not by itself preserve every search driver.

P-S61 rechecked all 1055 saved driver files with kind0 **and selector0**
required. The five batches contain respectively 16107, 10500, 4945, 492
and 6540 actual-carrier samples (38584 total); none has nonzero `f332`
or a nonzero low24 hit. Selector-1 records account for the old maximum16
in the three airborne/focused batches. These are sampled observations,
not proof that no transient hit occurred between samples.
