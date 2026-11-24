# m7-solsw124 r1: st17 FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`; branch `solsw124`.
Pool: the 12 functions in `.team/m7-solsw124-pool.txt`, all in `src/ovl/st17/text_80109334.c`.
Outcome: **0 promoted / 12 misses / 0 untried**; every production body and fixture is unchanged.

All 12 baseline distances were measured first. Eleven original bodies scratch-match but retain
refused D7 or D14 forms; `func_8010B7A4` is 2 lines / score 20. Thus the zero-distance tier was
reviewed first (including the dispatcher history screen), then the genuine two-line miss; the
new dispatcher arm-duplication idea was measured after the history screen. No baseline MATCH
of a refused body is a promotion.

## Measurement and scope

- `make expected` completed before scoring. Configured st17 pipeline: gcc 2.7.2-psx, `-O2 -G0`,
  unsigned char, ASPSX 2.56; no compiler setting changed.
- Exact command: `.venv/bin/python tools/diff.py FUNC --unit st17/text_80109334 --nonmatching`.
  Before each variant, `nice -n 10 ninja -j4 build/us/ovl/st17.elf` refreshed the normal linked
  ELF. Every reported distance resolves relocations by address (no `--by-name`). Sizes below
  are built/expected bytes. The small builds all exited 0.
- Sandbox MASPSX `FileNotFoundError: -G0` was a setup failure, not a score. The authorized
  unchanged toolchain ran outside the sandbox. Duplicate function names were disambiguated
  with `--unit`. One temporary index-reuse spelling needed its declaration moved before the
  assignment for C89; that failed compile is not a measurement.
- Probes changed only the assigned function in the pool file; a finally block restored the
  original file and rebuilt st17 after each batch. `git diff --exit-code -- src/ovl/st17/text_80109334.c`
  confirmed exact restoration. No source/config/header/test change survives.
- `tools/families.py --json` found only the dispatcher family listed below among these pool
  functions. All of its other copies are outside the pool and were left alone.
- No new form needs a ruling. No farm, local PC test, shared-header work, claims row, or permuter.

## Per-function attempts

### `func_80109CA4` — unchanged FUNCTIONAL

The original D7 body scratch-matches, but its +0x4E0 address survives the dispatcher and optional
animation call for one final argument. History: `hard-m7-retry13c.md` and `hard-m7-stagerule1.md`;
the previously logged inline-only 108/116-byte form was not repeated. New arm duplication puts
`func_8010A3A8(obj, (StgTabRec *)obj->f4E0)` in both arms of the f0D test, after the optional
`Actor_anim_step_primary_b`. This is allowed arm duplication (2026-11-02), with no early sub-record local:
**3 differing lines, score 405, 116/116 bytes**. No promotion; original restored.
The 2026-11-03 early-load permission covers a loaded value before an opaque call, not this address.
Family copies outside the pool: st06 `func_80115F34`; st0b `func_801028E8`, `func_80102F24`,
`func_8010355C`; st17 `func_8010787C`. No copy was edited.

### `func_80109FD4` — unchanged FUNCTIONAL

The original D7 body scratch-matches. No earlier hard-log entry was found for this function.
Replace the early `St19Ent *cursor` local by `(St19Ent *)obj->f4E0` at both script calls:
**14 differing lines, score 549, 108/120 bytes**. No promotion; original restored.
The asm keeps the address in s1 across the first script call. Repeated passes of this address do
not supply the distinct field accesses required by the typed-sub-record ruling (2026-10-26,
2026-11-02); the early-load ruling (2026-11-03) does not cover address arithmetic.

### `func_80109F28` — unchanged FUNCTIONAL

The original D7 body scratch-matches. No earlier hard-log entry was found for this function.
Inline `(St19Ent *)obj->f4E0` at all script calls, removing the address held before the animation
call: **16 differing lines, score 949, 160/172 bytes**. No promotion; original restored.
The typed-pointer and early-load rulings do not permit the original single-purpose address.
No distinct cursor field is accessed by this function.

### `func_8010C014` — unchanged FUNCTIONAL

The original D14 body scratch-matches (`hard-m7-cast15c.md`). Replace the cast word store by
`obj->f15C = 0x200`, retaining the existing `obj->f15E = 0x4210` and all other statements:
**1 differing line, score 200, 172/172 bytes**. The only difference is sh rather than the target sw
at +0x15C. No promotion; original restored. The 2026-11-04 cast-word and overlapping-union
refusals remain binding; neither a union nor a shared-layout change was attempted.

### `func_8010B458` — unchanged FUNCTIONAL

The original D7 body scratch-matches. No earlier hard-log entry was found for this function.
Remove `StgTabRec *sub`, reading and writing its timer as
`((StgTabRec *)obj->f4E0)->f02` after the opaque calls:
**16 differing lines, score 529, 192/200 bytes**. No promotion; original restored.
The timer read and write touch the same field, so they do not supply two distinct field uses.
The asm's timer load follows the calls; hoisting its value would change that contract and is not
the 2026-11-03 early-load case.

### `func_80109E5C` — unchanged FUNCTIONAL

The original D7 body scratch-matches. No earlier hard-log entry was found for this function.
Remove the early cursor and inline `(St19Ent *)obj->f4E0` at every script call:
**18 differing lines, score 764, 192/204 bytes**. No promotion; original restored.
The asm saves the cursor across the initial call; this function does not access distinct cursor
fields. The 2026-11-03 load-before-call ruling does not permit the original early address.

### `func_80109D18` — unchanged FUNCTIONAL

The original D14 body scratch-matches (`hard-m7-cast15c.md`). Replace its 0x42100200 cast word
store by the honest fields `obj->f15C = 0x200; obj->f15E = 0x4210;`, preserving statement order:
**18 differing lines, score 1034, 328/324 bytes**. No promotion; original restored.
The target word store becomes two halfword stores and changes the prologue allocation/schedule.
This isolates D14 only; the original early cursor also remains in this probe, so the probe is
not claimed to be wholly device-free. Cast-word/overlapping-union refusals (2026-11-04) apply.

### `func_8010A04C` — unchanged FUNCTIONAL

The original D7 body scratch-matches. No earlier hard-log entry was found for this function.
Remove the early cursor and inline `(St19Ent *)obj->f4E0` at the script calls, retaining every
case body: **23 differing lines, score 1179, 272/284 bytes**. No promotion; original restored.
The animation-then-script case no longer carries an address across the opaque animation call.
The original pointer lacks distinct field uses; the early-load ruling does not cover it.

### `func_8010A1B4` — unchanged FUNCTIONAL

The original D7 body scratch-matches. No earlier hard-log entry was found for this function.
Remove the early cursor and inline `(St19Ent *)obj->f4E0` at each script call:
**33 differing lines, score 2009, 420/432 bytes**. Separate duplicate case bodies were preserved,
including their existing measured comment. No promotion; original restored.
The typed-pointer and early-load rulings do not cover the original saved address. No attempt
was made to group the already measured duplicate cases.

### `func_80109A58` — unchanged FUNCTIONAL

The original D14 body scratch-matches (`hard-m7-cast15c.md`). Replace only the cast word store
by `obj->f15C = 0x200`, retaining the following f15E assignment:
**1 differing line, score 200, 588/588 bytes**. The target sw is a sh in the probe.
No promotion; original restored. This isolates D14 and leaves the original scene/cursor locals
in place; it is not claimed to remove every potential device. The 2026-11-04 cast-word and
overlapping-union refusals apply. No fake layout or union was tried.

### `func_80109334` — unchanged FUNCTIONAL

The original D14 body scratch-matches (`hard-m7-cast15c.md`). Replace only the cast word store
by `obj->f15C = 0x200`, retaining the following f15E assignment:
**1 differing line, score 200, 1000/1000 bytes**. The target sw becomes sh.
No promotion; original restored. This is a D14 isolation probe; no claim is made that it resolves
all other local/view questions. No cast-word or overlapping-union form was offered as MATCHING
under the 2026-11-04 refusals.

### `func_8010B7A4` — unchanged FUNCTIONAL

The original honest FUNCTIONAL body is **2 differing lines, score 20, 452/452 bytes**. The
initializations of j and the induced effect-pointer cursor are swapped. History screened:
`hard-m7-devsweep1.md`, `hard-m7-singlerule1.md`, `hard-m7-stageasm38.md`,
`hard-m7-stageasm47.md`, `hard-m7-stagesingle3.md`, `hard-m7-retry9b.md`.
Their index/pointer-cursor, counter-width, loop-shape, initialization-order, destination/source
pointer and cancelling/redundant-store forms were not repeated. No permuter was run.

New hand forms, all 452/452 bytes:

| Form | Differing lines | Score |
|---|---:|---:|
| Reuse the dead selection-index local as the later stride index (one neutral `index`) | 5 | 40 |
| Named const locals `effect_kind`, `effect_flag`, `effect_mode` before the allocation loop | 2 | 20 |
| The two forms together | 5 | 40 |
| Independent header stores kind/f3/f2 | 6 | 60 |
| Independent header stores f2/kind/f3 | 6 | 40 |
| Independent header stores f2/f3/kind | 8 | 70 |
| Independent header stores f3/kind/f2 | 8 | 80 |
| Independent header stores f3/f2/kind | 8 | 70 |

The named constants correspond to the three values held across the allocation loop (2026-11-01).
Index reuse exhausts the first value before reassignment (2026-11-02). The three header stores
have no read/call between them (independent-store ruling, 2026-11-01). None closes the two-line
miss. Every form was restored; the existing assembly-based fixture is untouched.
