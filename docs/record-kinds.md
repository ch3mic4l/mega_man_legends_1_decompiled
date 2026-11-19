# Per-kind record types (m7-rectype1, lane4, 2026-11-17; a proposal since m7-rectype1fix)

The 2026-11-10 ruling left a group of FUNCTIONAL functions "until the post-1.0 per-kind record types": a record's bytes reached
through a type the generic record does not give them there (the whole `StgPos` copy to +0x364, word views, sub-record views).
This page is the design, the first type, and how far it reaches. The census tool is `tools/recviews.py`.

## Status: a proposal, pending the user's ruling

The access form is unruled, so nothing uses it: m7-rectype1fix reverted its uses forward (the 9 leash spawn set-ups back to
FUNCTIONAL with their functests, the 9 leash state handlers back to their `PS1-layout` byte casts). `StgLeashRec` stays declared in
`include/ovl/stgrec.h`, marked as this proposal; the region macros stay (byte-identical).

**For the user to rule (at most 8 lines):**
1. A kind handler keeps its table's `StgRec *rec` and takes the kind type once at entry: `StgLeashRec *obj = (StgLeashRec *)rec;`.
2. Where `rec` is still passed on to calls as `StgRec *`, a cast per tail access: `((StgLeashRec *)rec)->home`.
3. The leash types share the 0x574-byte flat layout built from the same field-list regions (`PS1_LAYOUT` + `STG_OFF` asserts).
4. Measured: 18 functions (the 9 leash spawn set-ups, 256 B each, and the 9 state handlers, 224 B each) build byte-identical with
   it; 2,304 B (the 9 spawn set-ups) would go FUNCTIONAL -> MATCHING, and 36 byte-offset sites in the handlers would go.
5. The review's objection (m7-rectype1 r1, P2-1), quoted below. Choices: allow forms 1-2; or require a real shared representation
   (a union member per kind, reached directly) and remeasure; or keep the kinds FUNCTIONAL until after 1.0.
6. The st14 boss is a second candidate for form 2. Four functions (1,212 B) matched with it, and its 0x578-byte extent
   describes the view through the word at +0x574. The allocation or slot extent for that kind still needs evidence.

> At `src/ovl/st05/text_80113E6C.c:1678` and `:1730`, the init and state handlers cast the incoming `StgRec *` to a distinct flat
> struct. The state handler uses both struct types on the same slot, and the dispatcher at `:1664` passes a `StgRec *`. The new
> declaration at `include/ovl/stgrec.h:617` introduces no owning object or union member. In the PC port the backing RAM is a declared
> byte array (`src/pc/runtime/ps1ram.c:14`). Sharing member declarations and asserting the size establish layout, while the kind
> byte establishes dispatch. None establishes a C object of the new type or a defined conversion from the generic view to that
> object.

## The design

- **A stage object's kind** is its byte `f02`: it indexes the overlay's handler table (`SCRATCHPAD(0x60)`, e.g. st05
  `text.c:3321`) and the per-kind table `D_80098844[f02]`. Each kind's handlers lay out the bytes after the head as they need.
- **`StgRec` is built from region macros** (`include/ovl/stgrec.h`): `STG_REC_HEAD` (0x000..0x34F), `STG_REC_350_GENERIC`,
  `STG_REC_354` (0x354..0x363), `STG_REC_364_GENERIC`, `STG_REC_36C` (0x36C..0x573). `StgRec` is the regions in order: the
  same flat fields, names and offsets as before (byte-identical; the lints read the same 232 fields, checked field by field).
- **A kind type** is the same flat record from the same regions, with the kind's own fields in place of a generic region:
  `StgLeashRec` = `STG_REC_HEAD`, `s32 home_dist` (0x350), `STG_REC_354`, `StgPos home` (0x364), `STG_REC_36C`.
  `PS1_LAYOUT(StgLeashRec, 0x574)` plus `STG_OFF` asserts, so the PC build keeps the PS1 layout (C3). No union, no view at an
  offset, no cast word access: every field is read and written at its own type.
- **A handler keeps its table's `StgRec *`** (the call type; tablecheck stays clean) and takes the kind at entry (the proposed
  forms, unruled):
  - every access through the kind: `StgLeashRec *obj = (StgLeashRec *)rec;` (the spawn set-up, st10 `func_801085DC`);
  - the `StgRec *` still passed to calls: a cast per tail access, `((StgLeashRec *)r)->home`. Measured: a second pointer
    local takes its own saved register (st10 `func_80108734`: 15 lines, 236 B against 224 B); the per-access cast matches.
- **A new kind** splits a region where its layout starts to differ (a new `STG_REC_*` macro; `StgRec` stays the regions in
  order, `make check` proves it), then declares its type next to `StgLeashRec`. Name a kind for what its handlers do.
- **Tools:** `tools/fieldmacros.py` expands the field-list macros for the lints that read struct bodies with regexes
  (`extentlint`, `devicelint`); the compilers expand them themselves.

## The first kind: the leash kind (prototype, measured, reverted)

A stage object of kind `f02 = 0x4E` (`recviews.py --kinds`: st03, st05, st06 and st08 resolve it through the callers of their state
tables) that drifts near the ground (st10 `func_80108834`) and turns back towards the position it took at spawn when it strays
`f0D` units away. 9 overlays carry it (st03, st05, st06, st08, st0a, st0c, st10, st12, st1b).

| family | copies | bytes each | now (BASE form) | measured with the proposal (m7-rectype1, reverted) |
|---|---:|---:|---|---|
| the spawn set-up (st10 `func_801085DC`, state 0) | 9 | 256 | FUNCTIONAL: 5 through `*(StgPos *)((u8 *)rec + 0x364) = rec->pos` (refused 11-10), 4 with field stores that miss; functests kept | byte-identical, `obj->home = obj->pos;` |
| the leash state handler (st10 `func_80108734`) | 9 | 224 | MATCHING through `PS1-layout` byte casts at 0x350 / 0x364 | byte-identical through `StgLeashRec` (36 byte-offset sites gone: 35 casts and st05's pair-macro store over f350/f352) |

## The second kind: the st14 boss (prototype, measured, removed)

`St14BossRec` shared the common prefix through +0x4DF and placed `St14Area4E0 work` at +0x4E0. The four
functions kept their `StgRec *` signatures and took the work address with `&((St14BossRec *)rec)->work`,
the form 2 cast. The measured functions were `St14_boss_apply_hits` (396 B), `St14_boss_update_near_slots`
(352 B), `func_8010F934` (120 B) and `func_8010EA18` (344 B).

The 0x578-byte figure was the extent of the proposed view. It includes the gate word at +0x574, beyond
the 0x574-byte generic layout. The st14 review found no slot-size or allocator evidence for an object
of that size. Any owning representation needs evidence for that extent as well as a defined access form.
The historical linked measurements are in [the typed record trials](hard-m7-typefields2.md).

## The census (BASE `e12468f99`, 526 FUNCTIONAL functions)

`tools/recviews.py` finds 245 FUNCTIONAL bodies with a view or byte-offset site; 240 (144,420 B) on a record base (`StgRec` 221,
`PL_WORK` 6, `ObjHdr` 4, others 1-4). `tools/functriage.py --measure` on them, with each row's newest hard-doc class:

| tier | rows | bytes |
|---|---:|---:|
| A: builds byte-identical, no device but D14/D16, no other refused form in its hard row | 28 | 17,180 |
| B: byte-identical, another device too (D7, D10, D5, D6, ...) | 46 | 24,400 |
| C: not byte-identical, hard row class word-over-halfwords | 25 | 18,432 |
| D: the site is not the blocker (codegen, frame, carry, ... first) | 141 | 84,408 |

StgRec offsets by overlay (tiers A-C, the census output) cluster in three bands: the head pairs read or written as one word
(0x0A/0x0C, 0x44, 0x48, 0x64, 0x90..0x97), 0x15C, and the tail 0x308..0x570 (0x308, 0x328, 0x348..0x37A, 0x384..0x388,
0x4E0..0x4F4, 0x500). 60 more FUNCTIONAL rows of class word-over-halfwords hold no site the lexical census sees (pair macros,
cast pointer locals, the 4 field-store copies of the leash init).

### Per kind (`recviews.py --kinds`, BASE form of the FUNCTIONAL bodies)

The FUNCTIONAL bodies are BASE's again (`src/` equals `e12468f99`'s after the reverts), so `--kinds` on this tree is the BASE census.
One line per base, unit and selected kind `f02=K`, with its offsets, functions, bytes and how each site's kind was found: `store`
/ `guard` (`VAR->f02 = K` / `== K` in the body), `caller` (the function sits in, or is called only from, kind K's dispatch-table
entries: `SCRATCHPAD(0x58)`/`(0x60)` in the unit ELF, `jal`s and table addresses the code forms), `arg` (a C caller passes a
variable it selects), `fixture`, `hard`; `f02=?` is unresolved. StgRec: 221 functions (128,168 B), 117 with at least one resolved
site, 104 (62,740 B) unresolved; 3 mixed-kind functions (2,284 B) are listed under each of their kinds and counted once in the
base total. Site sources: caller 525, store 67, hard 5, guard 3, arg 1, unresolved 421. The review's st06 example resolves:

    st06   f02=0x20         1 fn    276 B  offs 328      by store=1   fns Stg_linked_slot_create  mixed Stg_linked_slot_create
    st06   f02=0x20|0x23    1 fn    276 B  offs 328      by arg=1     fns Stg_linked_slot_create  mixed Stg_linked_slot_create
    st06   f02=0x23         1 fn   1232 B  offs 328,364  by caller=5  fns func_8011146C

(the new slot's +0x328 is kind 0x20 from its own `slot->f02 = 0x20`; the owner's is the slot `func_801197D0` passes, which that body
both tests against 0x23 and, elsewhere, stores 0x20 into: the lexical resolver keeps both). The resolver is lexical and one-way
(no data flow): read a line's functions before acting on it.

## Reach

A kind type fixes a site where one kind lays out bytes otherwise than `StgRec`. It does not fix a word access over two head
fields that the same kind also reads as halves (the pair macros, or a read twin of them, are that lever), `PL_WORK` (not a
kind), `MATRIX` padding (refused), or one function that uses both widths at one offset (the +0x15C word then halfword).

Rechecked in m7-rectype1fix (review P2-3) against each row's BASE body as well as its hard class: +0x15C..+0x15F is the head's
f15C/f15E pair (not a kind field), a byte-offset access through a `u8 *` that is not the record (the scene record's +9 / +0x10 in
st17 and st19) is another record's layout, and a body comment naming another refused form (st06 `Stg_linked_slot_create`: the
narrow copies of its word parameters across `func_80031418`, refused 11-04) is another blocker.

| rows (tiers A-C, 99 rows, 60,012 B) | rows | bytes |
|---|---:|---:|
| every blocking site a kind field, no other blocker (A) | 5 | 1,380 |
| kind fields plus head pairs (A) | 3 | 932 |
| kind fields plus another record's bytes (the scene record), with or without head pairs (A) | 5 | 5,776 |
| kind fields, other devices too (A with a refused form in its body, B, C) | 5 | 2,420 |
| kind fields plus head pairs, other devices too (B, C) | 13 | 5,252 |
| no kind site (head pairs, `PL_WORK`, `MATRIX`, other records) | 64 | 43,216 |
| no blocking site the census sees (a form it misses, e.g. st00 `func_8010648C`'s one-field word at +0x384) | 4 | 1,036 |

So the design, if the user allows it, reaches **5 rows (1,380 B) outright**: 4 leash spawn set-ups (st03, st05, st06, st08; the
other 5 copies sit in other rows through stale classes or the field-store form, and all 9 were measured byte-identical) and st09
`func_80105870` (+0x35C words, the +0x36C sub-record pass). **8 rows (2,312 B)** with a head-pair read macro beside it, **13 (8,088 B)**
with the scene record typed as well, and at most **31 rows (15,760 B)** once the other devices of A*, B and C are lifted. Moved out
of the kind-only bucket by the recheck: st06 `Stg_linked_slot_create` (276 B, narrow copies), st17 `func_80106B70` (scene record),
`func_80108668`, `func_80109A58` (+0x15C as a word, scene record), st19 `func_801141F4`, `func_801158C4` (scene record). A kind type
is only honest when every handler of that kind uses the bytes that way: read the kind's handlers (`recviews.py --kinds`) first.
