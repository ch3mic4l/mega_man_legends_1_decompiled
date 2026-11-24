# m7-solsw132 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`; branch `solsw132`.
Only the nine functions in `.team/m7-solsw132-pool.txt` were probed. Every
production source was restored byte for byte after each probe. The committed
changes record misses; no function is promoted.

## Measurement and history

Ran `make expected`, then scored every pool function with
`.venv/bin/python tools/diff.py FUNC --nonmatching --unit UNIT`. Worked in
ascending baseline score, retaining pool order for ties. All four overlays use
the configured GCC 2.7.2 PSX pipeline, `-O2 -G0`, aspsx 2.56; no compiler or
assembler setting changed. Before every scratch comparison, rebuilt the
corresponding `build/us/ovl/UNIT.elf`. No comparison used `--by-name`.

Baseline zero scores below belong to existing refused bodies, not eligible
promotions. Nonzero st02 baseline scores also include calls to same-unit
functions displaced by the complete NON_MATCHING translation unit.

`tools/families.py --json /tmp/m7-solsw132/families.json` found no exact family
containing any pool member. There are no out-of-pool copies to port or list.
Local probe driver, source snapshots, JSON results and individual diff logs:
`/tmp/m7-solsw132/`. No generated assembly or game data is committed.

History screened: `docs/hard-m7-devsweep2.md`,
`docs/hard-m7-devsweep3.md`, `docs/hard-m7-cast15c.md`,
`docs/hard-m7-astrasw1.md`, `docs/hard-m7-stagesingle1.md` row 51, and
`docs/hard-m7-swfix13.md`. The st02 direct-field, reversed-halfword and
four-field StgScale forms recorded by astrasw1 were not repeated.

The sandbox prevented cc1 output and Python multiprocessing sockets. The
unchanged compiler/build commands succeeded outside the sandbox; those setup
failures were not scored as source results.

## shl_0a: func_800D8A88 — unchanged FUNCTIONAL

Baseline: MATCH, 352 B, with identical termination arms and unused frame locals.
The existing frame comments cite shl_06 and shl_08, which cannot justify the
gap under the 2026-11-04 same-overlay ruling. This overlay's other original
functions have frames 0x18, 0x58, 0x28 and 0x40. The 0x58 initializer uses and
passes addresses into sp+0x10..0x2F; the 0x40 contact helper uses that interval
for outgoing arguments. Neither supplies the same empty interval. The smaller
frames do not supply it either. No qualifying sibling was established.

Two new forms remove all three unused vector locals and the identical arms:

| Form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| Motion-first `if (hit == 0 && f7C == 0)`, termination in `else` | 32 | 1293 | 348/352 |
| Shared termination label, reached by the hit/timer guard | 32 | 1293 | 348/352 |

Both use a 0x18 frame instead of the original 0x38 frame. They preserve call
order within termination and motion paths, but also differ in control flow
and register allocation. The previously logged merged early-return body was
not retried. No frame pad, cross-overlay justification or duplicated-arm form
is proposed for promotion. Rulings: D12 and the 2026-11-04 frame refusal.
Approximately 2 minutes of function-specific inspection and probes, excluding
shared setup, documentation and checks.

## st02: St02_init_scaled_object_anim_0 — unchanged FUNCTIONAL

Baseline: MATCH; original symbol 104 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 27 | 2542 | 156/104 |

Best new measured score: **2542**, A: aggregate with final colour.
The colour is 0x2108. The preceding registration call, f78 clear, animation call and state increment remain in place. Prior astrasw1 typed-field best: 1035 (not remeasured).

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 0.5 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.

## st0f: St0f_init_talk_npc — unchanged FUNCTIONAL

Baseline: MATCH; original symbol 196 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

Additional unlogged forms: P writes the existing f158 word, then the typed
f15C and f15E fields; R moves the independent colour store first; S takes the
existing StgScale pointer at the stores, after registration, and assigns its
four distinct fields; Z initializes the aggregate colour to zero and retains
the later f15E assignment. No new layout or union is introduced.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 29 | 2914 | 244/196 |
| P: f158 word and typed f15C/f15E | 1 | 200 | 196/196 |
| R: typed stores, colour first | 8 | 430 | 196/196 |
| S: four existing StgScale fields | 7 | 825 | 192/196 |
| Z: aggregate with zero colour, then f15E | 29 | 2714 | 252/196 |

Best new measured score: **200**, P: f158 word and typed f15C/f15E. The sole difference is
`sh` at +0x15C where the original has `sw`; total size is unchanged.
The scale is 0x1D7 on all three axes. The height query, position/fixed-point stores, sound call, animation call and f09 clear retain their order.

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 1 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.

## st17: func_80101130 — unchanged FUNCTIONAL

Baseline: MATCH; original symbol 476 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

Additional unlogged forms: P writes the existing f158 word, then the typed
f15C and f15E fields; R moves the independent colour store first; S takes the
existing StgScale pointer at the stores, after registration, and assigns its
four distinct fields; Z initializes the aggregate colour to zero and retains
the later f15E assignment. No new layout or union is introduced.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 50 | 3058 | 520/476 |
| P: f158 word and typed f15C/f15E | 1 | 200 | 476/476 |
| R: typed stores, colour first | 8 | 430 | 476/476 |
| S: four existing StgScale fields | 12 | 790 | 472/476 |
| Z: aggregate with zero colour, then f15E | 50 | 2858 | 528/476 |

Best new measured score: **200**, P: f158 word and typed f15C/f15E. The sole difference is
`sh` at +0x15C where the original has `sw`; total size is unchanged.
The scale initialization remains in state 0 after registration. The position copies, states 1..4, fallthroughs and final func_80051B68 call are untouched.

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 1 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.

## st17: func_8010130C — unchanged FUNCTIONAL

Baseline: MATCH; original symbol 368 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

Additional unlogged forms: P writes the existing f158 word, then the typed
f15C and f15E fields; R moves the independent colour store first; S takes the
existing StgScale pointer at the stores, after registration, and assigns its
four distinct fields; Z initializes the aggregate colour to zero and retains
the later f15E assignment. No new layout or union is introduced.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 41 | 3178 | 412/368 |
| P: f158 word and typed f15C/f15E | 1 | 200 | 368/368 |
| R: typed stores, colour first | 8 | 430 | 368/368 |
| S: four existing StgScale fields | 10 | 985 | 364/368 |
| Z: aggregate with zero colour, then f15E | 39 | 2823 | 420/368 |

Best new measured score: **200**, P: f158 word and typed f15C/f15E. The sole difference is
`sh` at +0x15C where the original has `sw`; total size is unchanged.
The scale initialization remains in state 0 after registration. Position copies, the state-1 movement/scene call and the state-2 update are untouched.

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 1 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.

## st17: func_80101534 — unchanged FUNCTIONAL

Baseline: MATCH; original symbol 252 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

Additional unlogged forms: P writes the existing f158 word, then the typed
f15C and f15E fields; R moves the independent colour store first; S takes the
existing StgScale pointer at the stores, after registration, and assigns its
four distinct fields; Z initializes the aggregate colour to zero and retains
the later f15E assignment. No new layout or union is introduced.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 36 | 2863 | 296/252 |
| P: f158 word and typed f15C/f15E | 1 | 200 | 252/252 |
| R: typed stores, colour first | 8 | 485 | 252/252 |
| S: four existing StgScale fields | 8 | 975 | 248/252 |
| Z: aggregate with zero colour, then f15E | 35 | 2513 | 304/252 |

Best new measured score: **200**, P: f158 word and typed f15C/f15E. The sole difference is
`sh` at +0x15C where the original has `sw`; total size is unchanged.
The stage-dependent mode switch, optional func_80101990 calls, position stores, registration and final animation call are untouched.

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 1 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.

## st02: St02_init_actor_rotation_and_scale — unchanged FUNCTIONAL

Baseline: 1 differing line (score 5); original symbol 76 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 25 | 2593 | 128/76 |

Best new measured score: **2593**, A: aggregate with final colour.
The z/x/y rotation-store order, state increment and func_80102914 call are retained. Prior astrasw1 typed-field best: 935 (not remeasured).

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 0.5 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.

## st02: func_80103704 — unchanged FUNCTIONAL

Baseline: 2 differing lines (score 10); original symbol 132 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 35 | 2784 | 184/132 |

Best new measured score: **2784**, A: aggregate with final colour.
The existing three-argument registration spelling and PC hook, the two byte stores, cursor stores and state increment are retained. Prior astrasw1 typed-field best: 1035 (not remeasured).

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 0.5 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.

## st02: St02_init_object_anim_10_and_trigger_cursors — unchanged FUNCTIONAL

Baseline: 3 differing lines (score 15); original symbol 136 B. The baseline contains the
refused cast word store at +0x15C.

New form A replaces the complete scale/colour initialization with assignment
of an automatic `StgScale initial_scale = {x, y, z, colour}` through the
existing view `*(StgScale *)((u8 *)record + 0x158) = initial_scale`
(`PS1-layout`). It removes the old cast word store and uses the final colour.
The compiler emits a rodata-to-stack copy and an unaligned aggregate copy
rather than the original immediate word stores.

| New form | Differing lines | Score | Built/expected bytes |
|---|---:|---:|---:|
| A: aggregate with final colour | 33 | 2577 | 188/136 |

Best new measured score: **2577**, A: aggregate with final colour.
Both opaque calls precede the aggregate assignment; table-address stores, f56 and the state increment retain their order. Prior astrasw1 typed-field best: 940 (not remeasured).

Ruling: the 2026-11-04 cast-word/overlapping-union refusal (D14). Independent
store order is allowed (2026-11-01), and the existing typed scale view has
four distinct field accesses, but neither establishes a match. No cast or
overlapping union was restored as a promotion. All probes were reverted.
Approximately 0.5 minute(s) of function-specific inspection and probes,
excluding shared setup, documentation and checks.
