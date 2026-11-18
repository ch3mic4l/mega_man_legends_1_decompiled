# Per-kind record types (m7-rectype1, lane4, 2026-11-17)

The 2026-11-10 ruling left a group of FUNCTIONAL functions "until the post-1.0 per-kind record types": a record's bytes reached
through a type the generic record does not give them there (the whole `StgPos` copy to +0x364, word views, sub-record views).
This page is the design, the first type, and how far it reaches. The census tool is `tools/recviews.py`.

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
- **A handler keeps its table's `StgRec *`** (the call type; tablecheck stays clean) and takes the kind at entry:
  - every access through the kind: `StgLeashRec *obj = (StgLeashRec *)rec;` (`Stg_leash_obj_init`);
  - the `StgRec *` still passed to calls: a cast per tail access, `((StgLeashRec *)r)->home`. Measured: a second pointer
    local takes its own saved register (st10 `func_80108734`: 15 lines, 236 B against 224 B); the per-access cast matches.
- **A new kind** splits a region where its layout starts to differ (a new `STG_REC_*` macro; `StgRec` stays the regions in
  order, `make check` proves it), then declares its type next to `StgLeashRec`. Name a kind for what its handlers do.
- **Tools:** `tools/fieldmacros.py` expands the field-list macros for the lints that read struct bodies with regexes
  (`extentlint`, `devicelint`); the compilers expand them themselves.

## The first kind: the leash kind (prototype)

A stage object that drifts near the ground (st10 `func_80108834`) and turns back towards the position it took at spawn when
it strays `f0D` units away. 9 overlays carry it (st03, st05, st06, st08, st0a, st0c, st10, st12, st1b).

| family | copies | bytes each | before | after |
|---|---:|---:|---|---|
| `Stg_leash_obj_init` (spawn set-up, state 0) | 9 | 256 | FUNCTIONAL: 5 through `*(StgPos *)((u8 *)rec + 0x364) = rec->pos` (refused 11-10), 4 with field stores that miss | **MATCHING**, `obj->home = obj->pos;` (functests dropped) |
| the leash state handler (st10 `func_80108734`) | 9 | 224 | MATCHING through `PS1-layout` byte casts at 0x350 / 0x364 | MATCHING through `StgLeashRec` (36 byte-offset sites gone: 35 casts and st05's pair-macro store over f350/f352) |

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

## Reach

A kind type fixes a site where one kind lays out bytes otherwise than `StgRec`. It does not fix a word access over two head
fields that the same kind also reads as halves (the pair macros, or a read twin of them, are that lever), `PL_WORK` (not a
kind), `MATRIX` padding (refused), or one function that uses both widths at one offset (the +0x15C word then halfword).

| rows (tiers A-C) | rows | bytes |
|---|---:|---:|
| every blocking site a kind field (A) | 11 | 6,604 |
| kind fields plus head pairs (A) | 6 | 3,824 |
| kind fields, other devices too (B, C) | 8 | 5,040 |
| kind fields plus head pairs, other devices too (B, C) | 18 | 7,608 |
| no kind site (head pairs, `PL_WORK`, `MATRIX`) | 50 | 35,208 |
| no blocking site the census sees (a form it misses, e.g. st00 `func_8010648C`'s one-field word at +0x384) | 6 | 1,728 |

So the design, if it holds for the other bases, reaches **11 rows (6,604 B) outright** (4 of them done here, plus the 4
field-store copies the census does not see and st10's copy, which a stale class put in B: 9 done), **17 (10,428 B) with a
head-pair read macro beside it**, and at most **43 rows (23,076 B)** once the other devices of B and C are lifted. The 7 tier-A
kind-only rows left (5,580 B): st06 `Stg_linked_slot_create` (+0x328 link), st09 `func_80105870` (+0x35C words), st17
`func_80106B70`, `func_80108668`, `func_80109A58` (+0x4E0 table record, the last two also +0x15C as a word), st19
`func_801141F4`, `func_801158C4` (+0x4E0 on `ObjHdr`). Each needs its kind's handlers read before its type is written: a
kind type is only honest when every handler of that kind uses the bytes that way.
