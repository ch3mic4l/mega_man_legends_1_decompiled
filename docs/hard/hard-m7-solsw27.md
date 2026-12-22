# m7-solsw27 r1: fourth-swarm retries

Base: `dd2602acd`. Outcome: **0 promoted, 4 fresh misses, 13 untried after
measurement and history review**. All production sources and fixtures remain
unchanged. No compiler setting, symbol, claim, or foreign family copy changed.
No permuter, farm test, or local PC function test ran.

The priority list was scored first at its configured settings: main `-G32`,
`stage_choice_setup.c` `-G0`, overlays `-G0`. The first sandboxed compiler attempts
failed with SIGSYS, followed by MASPSX's misleading `FileNotFoundError: '-G32'`
or `'-G0'`. Successful measurements below reran outside the sandbox. Missing
expected objects were generated with `make expected`.

## Initial pool measurements

Figures are differing lines / score / compiled bytes : expected bytes from
`tools/diff.py FUNC --nonmatching`, with the current linked ELF. The st0e name
requires `--unit st0e/stage_entry_and_cutscene` because st13 has a different function at that address.
A zero is a measurement, not a promotion: st0e's existing C uses a refused device.

| Function | Unit | Lines / score / bytes | Result |
| --- | --- | --- | --- |
| `func_80045FE4` | main/stage_fx | 2 / 260 / 36:36 | Untried: dead result copy; redundant branches and width/temp forms already logged in hard-m7-swfix9, hard-m7-mainbig4 and prior solsw9. |
| `func_80046008` | main/stage_fx | 2 / 260 / 36:36 | Untried: exact in-pool twin of the preceding wrapper, same blocker. |
| `func_800D8D08` | shl_0d/segmented_beam | 45 / 443 / 768:776 | Fresh miss: natural word widths; see below. |
| `func_800D8988` | shl_0d/segmented_beam | 19 / 684 / 212:228 | Untried: the explicit 11-02 ruling still refuses the +0xBC pointer, which accesses one distinct field. Prior solsw14 and hard-m7-leftover1 already cover saturation/return forms. |
| `Stage_choice_setup` | main/stage_choice_setup | 13 / 710 / 764:764 | Untried: canonical array's byte accesses versus the refused scalar extern. hard-m7-retry10a and prior solsw2 already cover the compatible bounded-array probe. |
| `Stage_effect_pickup_test` | main/stage_fx | 22 / 810 / 296:296 | Fresh miss: existing whole record, word-sized reach and native pointers; see below. |
| `func_8004441C` | main/stage_fx | 115 / 1360 / 1308:1296 | Untried: prior solsw9 already measured the genuine embedded velocity/acceleration member and its two honest field uses; allocation remains. |
| `func_80046B34` | main/stage_fx | 65 / 1875 / 1032:1028 | Untried: count/row decoding, true spray records and consumed-row reuse already tried in hard-m7-maintwentyfirst1, hard-m7-mainbig5 and prior solsw9. |
| `func_8003450C` | main/nearobj_collide | 51 / 2893 / 416:416 | Untried: the defined stale-stack model has a real third argument; omitting it is not the unused-missing-argument exception. Prior solsw10/18 and hard-m7-mainold1. |
| `func_800441CC` | main/stage_fx | 65 / 2925 / 572:592 | Untried: earlier complete call arms, typed player record, distance expressions and const mask are logged in hard-m7-mainsecond2/mainretry4/mainretry5 and prior solsw9. The 11-03 reused-mask-store exception supplies no new matching form here. |
| `func_80034EB8` | main/nearobj_collide | 173 / 7411 / 1420:1444 | Untried: earlier frame/walker and loop forms are logged in prior solsw10/18 and hard-m7-mainold1; no single original sibling covering the proposed gap was established. |
| `StgFx_refill_spray_entries` | main/stage_fx | 131 / 12525 / 208:528 | Untried: earlier explicit stores, sample array and typed replication cursors are logged in hard-m7-mainseventh1, hard-ptrorder and prior solsw9. No new frame-gap evidence or allowed load/store ordering form. |
| `func_800346AC` | main/nearobj_collide | 368 / 23259 / 2368:2060 | Untried: removing the retained endpoint values/third-argument model would restore undefined stale-stack reads. Prior solsw10/18 and hard-m7-mainold1. |
| `StgFx_spray` | main/stage_fx | 25 / 151 / 764:764 | Fresh miss: consumed selection/threshold reused as type; see below. |
| `func_8010641C` | st03/near_actors | 39 / 2545 / 276:236 | Fresh miss: existing tail type with two distinct fields; see below. |
| `func_80108EC0` | st03/near_actors | 42 / 739 / 540:552 | Untried: the 11-03 retry7c ruling explicitly refuses holding the one-use wait-table address across calls. hard-m7-retry7c and prior solsw21. |
| `func_80100BAC` | st0e/stage_entry_and_cutscene | 0 / 0 / 252:252 | Untried: known D7 form holds rec+0x500 across two opaque calls for one typed pass. hard-m7-stagefam7/stagerule1 and prior solsw11/21. |

## Fresh handwritten probes

Candidates were compiled from scratch copies of the owned translation units
using `configure.unit_compiler` and `gprobe.compile_c`, then measured through
`tools/diff.py`'s `diff_function` and relocation resolver against the expected
object and fresh linked ELF. Only the selected FUNCTIONAL guard was removed;
other FUNCTIONAL functions retained assembly. This isolates instruction changes
from the full NON_MATCHING build's relocation/layout differences. Each candidate
was written explicitly; no permuter or generated candidate search was used.

### Stage_effect_pickup_test (about 5 minutes)

The prior solsw9 integer-address round trip and old 2-D table/assigned-in-argument
forms were not repeated. The 11-03/10-26 honest typed-record ruling motivated
using the existing `StgInitRec` owner for f03, f0A, f08 and all three f38 coordinates.
The halfword reach is held in `s32`, its doubled value appears directly in the
bounds, and native byte pointers select the reward row before the halfword read.
No early one-use address or assigned-in-argument local was added.

| Explicit isolated normal-build form | Lines / score / bytes |
| --- | --- |
| Unchanged body control (still contains the historical row16 device) | 10 / 610 / 296:296 |
| Existing owner, direct kind-row native pointer, word reach, native rewards | 9 / 260 / 296:296 |
| Same, with a separate native `table = Pickup_reach` base before the kind row | **4 / 230 / 296:296** |
| Flat kind-plus-entry byte offset before adding the table | 17 / 830 / 292:296 |
| Explicit loaded reward amount local before each call | 9 / 260 / 296:296 |

The four-line miss is the operand order of the reach/reward address additions
and an extra entry-offset copy. A PS1_A/PS1_P round trip solely to change those
operands is expressly refused. The original FUNCTIONAL body and fixture stay.

### func_800D8D08 (about 3 minutes)

Earlier goto, while, cursor, clear-order and typed-segment forms in prior
solsw14 and hard-m7-sweep97 were not repeated. These probes instead remove
narrow local widths, a plain-C simplification measured before any promotion.
The two endpoint vectors, position arithmetic, calls and clear pairs are kept.

| Explicit isolated normal-build form | Lines / score / bytes |
| --- | --- |
| Unchanged body control | **45 / 443 / 768:776** |
| `u32` segment counter, with no added narrow copy | 100 / 3136 / 780:776 |
| `u32` high/low interpolation factors | 89 / 1418 / 760:776 |

Neither widening matches; the FUNCTIONAL byte widths and fixture stay. No
unused local, fake frame, constant shift-count local or early pointer was added.

### StgFx_spray (about 2 minutes)

The 11-02 dead-value reuse ruling supplies two new explicit local lifetimes:
after selection finishes, reuse either its fully consumed cumulative threshold
or its random pick for the later type index. The speed random sample remains
separate and retains every subsequent use. Earlier clamp, readonly-odds,
random-sample reuse and guarded do-loop forms from prior solsw9/15 were not repeated.

| Explicit isolated normal-build form | Lines / score / bytes |
| --- | --- |
| Unchanged body control | **4 / 46 / 764:764** |
| Consumed cumulative threshold becomes the type index | 13 / 126 / 764:764 |
| Consumed random pick becomes the type index | 10 / 266 / 764:764 |

The argument save/copy order still differs, and reuse adds register differences.
Original FUNCTIONAL source and fixture stay.

### st03 Stg_turn_relative_to_player (about 2 minutes)

The 10-26/11-03 typed-sub-record rule motivated the existing `StgTail348` for
both the state-0 f8 reset (+0x350) and the later flags update (+0x348): two real,
distinct fields rather than the historical one-field `StgSub` device. The defined
SVECTOR position copies and wrapping turn addition are retained.

| Explicit isolated normal-build form | Lines / score / bytes |
| --- | --- |
| Unchanged body control | **39 / 2545 / 276:236** |
| Existing tail pointer for both reset and flag fields | 36 / 2256 / 288:236 |

Fewer differing lines still means 52 extra bytes. This is not a match; no pointer
cast replacing the position copies or unknown frame padding was introduced.
Original FUNCTIONAL source and fixture stay.

## Family boundaries

`tools/families.py --json` lists these copies. Only the first pair is entirely
inside this pool; no member was promoted, so no copy was changed.

- `func_80045FE4` / `func_80046008`: both main, both in pool.
- st03 `func_8010641C`: st05 `func_801090AC` is outside the pool.
- st03 `func_80108EC0`: st04 `func_80103498`, st05 `func_8010E73C`,
  st06 `func_8010A684`, st08 `func_80103ED0`, st12 `func_80102E44` are outside.
- st0e `func_80100BAC`: st14 `func_8010E0B0` is outside.

No new ruling question is needed: no measured candidate matches, and the known
zero and remaining forbidden forms already have explicit rulings.
