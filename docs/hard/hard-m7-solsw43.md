# m7-solsw43 r1: bounded swarm 5 retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`. Worktree/branch:
`/home/chris/MML1-solsw43` / `solsw43`. Counts: **0 promoted / 3 misses / 14 untried**.
All 17 pool entries were scored and screened against earlier logs. Untried means
no fresh C-form experiment, rather than not inspected. Every source probe was
restored exactly. No compiler config, fixture, claim, or out-of-pool source changed.
No permuter, farm suite, or local PC test ran.

`make expected` supplied the initially absent comparison objects. The sandbox
blocked the legacy compiler, causing MASPSX's no-input / `FileNotFoundError: '-G0'`
or `'-G32'` diagnostic. The successful compiler measurements ran outside that
sandbox. Main used configured `-G32 -O2`, overlays `-G0 -O2`; the sole alternative
setting was the brief's approved, unretained `func_8001246C` scratch `-G0` measure.

## Baseline census

Figures are differing lines / score; bytes are C / original. The two ASM rows
are explicitly **not C scores**: `--nonmatching` still includes their original
assembly, and the displayed differences are surrounding relocation/layout drift.
All other rows are the starting FUNCTIONAL bodies. A zero does not remove a device.

| Function | Unit | Starting lines / score; bytes | Disposition and prior evidence |
|---|---|---|---|
| `func_8001246C` | main/game | ASM: 30 / 150; 1228 B original | Miss; fresh typed-record draft below. Earlier d1lane1/maineleventh1 attempts contain scalar/adjacent-field issues, which this draft does not repeat. |
| `func_80012A5C` | main/game | ASM: 9 / 45; 360 B original | Miss; fresh row-union draft below. `hard-m7-mainfourteenth1.md` also records the unresolved rodata-order prerequisite on `func_8001246C`. |
| `func_80108040` | st0d/near_actors_and_awards | 200 / 12790; 1000/1064 | Untried after screen. famport2/3/4 and retry6a: argument/vector bridges remain far off. The camera receives four words while original case 0 writes only three; `PS1_RESIDUE` is not a defined-C MATCHING escape. No new unset-local form. The unrelated st08 function at this same address is not a family copy. |
| `func_8010B29C` | st0d/near_actors_and_awards | 128 / 11020; 560/620 | Untried. famport1/3/4, retry6a and solsw11: far-off packet/vector path, including the recorded pad/residue issue. No newly opened form identified. |
| `func_8010B6E8` | st0d/near_actors_and_awards | 82 / 5052; 644/660 | Untried. families11/retry6a/solsw11: original whole-vector transfer reads an unset stack halfword. The UB prohibition remains decisive. |
| `func_80011C90` | main/game | 59 / 1934; 620/628 | Untried. mainfix1/mainretry3/solsw9/solsw20: volatile frame-count addressing and the unadopted D1 boundary; no compiler change authorized here. |
| `Frame_vsync_cb` | main/game | 7 / 340; 36/40 | Untried. Same D1 counter-addressing blocker; no false scalar/array declaration or scheduler volatility added. |
| `func_80012BC4` | main/game | 29 / 1445; 192/188 | Untried. mainretry3 and solsw9: slot/TCB allocation and reload; cursors, table-base forms and named status-word local already tried. |
| `func_800131FC` | main/game | 7 / 35; 112/112 | Untried. retry3a/solsw9: parked zero-index local is refused; original asm does not hold zero in a register. Complete task-pointer and goto forms already tried. |
| `func_800133D8` | main/game | 9 / 345; 52/64 | Untried. mainfix1/mainretry3/solsw20: D1 absolute-store/file-boundary blocker. |
| `func_800137D4` | main/game | 13 / 275; 188/188 | Untried. mainretry3/solsw9: OT base/index register choice; integer-head, true row-array and whole-table views already measured. No integer pointer round trip for operand order. |
| `func_8010CE38` | st05/near_actors | 0 / 0; 396/396 | Untried. retry4a/solsw4: the saved tail pointer serves one masked halfword. A casted helper pass or split-byte tests do not establish two honest fields. |
| `func_8010E73C` | st05/near_actors | 38 / 704; 540/552 | Untried. retry4a/solsw4 and the explicit retry7c ruling: early wait-table address across rand calls remains D7, even if assigned in both arms. |
| `func_80113048` | st19/script_actors | 1 / 5; 236/236 | Untried. devsweep2/solsw5/solsw18: +0x4E0 address survives calls for one argument pass. Early-load ruling covers loads, not this arithmetic. |
| `func_80113460` | st19/script_actors | 12 / 539; 120/132 | Untried. devsweep2/solsw5/solsw18: direct final-use address already removes D7; the matching early pointer would still have one pass. |
| `func_801188C0` | st05/paprika_and_talkers | 24 / 1500; 788/784 | Miss; fresh typed-speed/count probes below. Earlier stageasm30/53, sweep97 and stagesingle1 forms read first. |
| `func_80113238` | st1d/interactive_object | 3 / 15; 1080/1080 | Untried. retry1a/solsw13: carry-temp device plus cancelling `n * 10 / 10`. The earlier two-field-group exact form still retains cancellation. No repeated candidate or renewed ruling request. |

## Fresh priority ASM probes

### func_8001246C

A scratch-only exception callback draft uses a real 48-word context object,
16-entry exception-name array, two cursor words, eight-byte caption records,
and the actual `GameDB` and `PadState` fields. Context register display reads
stay within `saved.words[2..33]`; the five trailing words are `[34..38]`.
Unlike maineleventh1's old unsafe draft, no cursor crosses the end of a local
array, no pad-button field is reached by indexing a neighbouring scalar, and
caption fields are not modelled as overlapping scalar arrays.

| Draft setting | Lines | Score | C / original B |
|---|---:|---:|---:|
| Configured `-G32` | 167 | 6910 | 1236/1228 |
| Approved scratch `-G0` | 167 | 7000 | 1240/1228 |

Both comparisons are `--nonmatching --by-name`, with the normal matching ELF
unchanged. These are draft distances, not linked-byte-identity claims. The
scratch initializer coexisted with the original rodata include, and the draft's
primitive-buffer literal would require a memmap entry before retention; neither
was committed. The honest record fields and caption walk do not match the
original allocation/addressing. The D1 measurement did not produce a match,
so no setting, cut, or new FUNCTIONAL body was retained. About 4 minutes.

### func_80012A5C

A fresh eight-byte row union (`u32 words[2]`, `u16 halves[4]`, `u8 bytes[8]`)
expresses the three viewer modes, with a typed row cursor and the same sixteen
iterations per mode. Each row's fields remain within its real extent. The
formatter gets `PS1_A(row)` for the displayed address, full words in mode 0,
and correctly promoted halfwords/bytes in modes 1/2; the generated m2c draft's
incorrect byte narrowing of the first word was not used.

Configured `-G32`, `--nonmatching --by-name`: **79 lines / score 5812,
372/360 B**. This does not improve the older two-line body recorded by lane4h.
The original name-table rodata include also still prevents the format string's
required final placement until `func_8001246C` becomes C. Source restored; ASM
retained, with no new FUNCTIONAL. About 3 minutes.

## Fresh func_801188C0 probes

The collision helper `func_8004AC8C(SVECTOR *, s32)` really consumes a velocity
vector. It reads/writes x/y/z and copies the eight-byte vector on its combined
x/z path. Probes used that actual object, without a fake one-field tail or an
unused frame local. All comparisons below are scratch `--by-name`; two lines
in this mode are the equivalent `D_800B5206` / `D_800B51B0 + 0x56` relocation
spelling. The current normal-layout baseline is 24 / 1500, 788/784 B.

| New form | Lines | Score | C / original B |
|---|---:|---:|---:|
| Named velocity pointer for all speed fields and the typed collision pass | 66 | 3112 | 800/784 |
| Whole-record view containing that actual SVECTOR; inline field uses/pass | 26 | 1505 | 788/784 |
| Widen signed count local to s32 | 38 | 1684 | 784/784 |
| Increment the actual count field independently in each complete arm | 25 | 1405 | 792/784 |
| Immediate s32 speed calculation local for each individual shift/store | 26 | 1505 | 788/784 |
| Whole-record velocity view plus per-arm count-field increments | 25 | 1405 | 792/784 |

The wide count changes the frame from the original **0x28** to 0x20; an older
stagesingle1 note reverses which frame belongs to the original. The baseline
itself already has the correct 0x28 frame. The new pointer/view and count forms
do not solve the early table-load/store placement and the signed speed-load
schedule. Each wide speed local is used immediately, without carrying a load
across an unrelated store. No volatile, barrier, pad, cancelled arithmetic,
early table-value carry, or pair of copied speed locals was added. All six
probes were restored. About 5 minutes.

## Family inventory and closure

`tools/families.py --json` reported six pool families; their other members are
listed in the task report. No family has a second selected pool member, and
no form matched, so no copy was ported. Source files are byte-for-byte restored
to the base; existing fixture registration is unchanged. No function finished
in a new tier, so no naming pass or names-table row was warranted. No new form
question remains. The final check results and exact tested SHA are in
`.team/m7-solsw43-report.md`.
