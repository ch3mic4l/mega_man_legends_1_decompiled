# m7-remh0b r1: reconciled H0 and four dependent promotions

2026-11-11, farmhits. Review fix `06589023b` precedes the clean master merge
`50392a3165c5164ec9ae1e00ecb95e2667c860de`, which is BASE. The fix reads
Scene_work through SceneRec in Stg_step_scene_animation; its 900 bytes remain
MATCH. No merge resolution was needed. Four promotions total 1,428 bytes;
ID213 misses and stays FUNCTIONAL. No rows were skipped.
Farm test: lane tip (orchestrator). No farm test or permuter was submitted.

## H0 retained

`ea989355b` reapplies the approved `a29b459fc` migration: eight real u8 fields
at +0x70..+0x77, offset assertions, and named macros over those fields. f74
stays u8. It changes 32 files, including 29 production units and two fixture
field migrations. Lane4's FUNCTIONAL func_8010EFD4 uses f75 in place of the
former pad75[0]; its 828-byte compiled body is identical with the old and new
source/header pairs (SHA256
`567b4cbee5de43eb785c1c73ca3603f950455667c8b87f0e29577637a81d3fdc`).
Its native fixture passes 21,922 checks.

All 37 affected MATCHING functions have zero score and zero differing lines
against the normal linked image. make check verifies all 251 image files;
pc-check passes 226 files with 69 acknowledged sites. All 208 individual
fixtures selected from touched units pass, totaling 23,111,089 checks. The
census combines build-graph ownership with direct function names and actual
prefixed calls, including named functions and family fixtures. These are
individual --only runs against the H0 build, before promotion fixture removal.
Formlint checks 37 functions clean; devicelint, extentlint, xdeclcheck and
tablecheck pass. Pre-edit and post-commit branch checks have no source conflict.

## Dependent rows

Every retained result below is a normal, address-resolved linked MATCH and
passes the whole-image check. Each promotion has its own subsequent naming
commit, a short behavior comment and a docs/naming.md row. Its obsolete
FUNCTIONAL fixture and registration are removed in the promotion commit.

| ID | Function | Exact ruling condition | Result / promotion / naming |
|---|---|---|---|
| 113 | st08 Stg_init_paired_mover (formerly func_801055A4) | H0 real +70..77 bytes; aligned same-base quad macros; computed pair targets the declared sub.f2/cnt bytes; typed motion state uses multiple real fields. | MATCH 372 B; e85155fbf; 4e2c8ca5e. |
| 115 | st08 Stg_init_inward_slide | H0 quad macros and honest multi-field StgInward348; +34A is the f2/cnt byte pair, +350 the signed f8/unsigned fA half pair; D7 covers the real multi-field view across rand(). | MATCH 468 B; 799359c8b; 629d8ab64. |
| 32 | st03 Stg_init_fixed_position_object (formerly func_8010B6D0) | H0 real +74..77 bytes; named quad and half-pair macros over the declared adjacent rotation/halfword fields. | MATCH 268 B; 8100159fd; ca2396d21. |
| 118 | st08 Stg_init_animated_object | H0 real +70/+74 extents; quad macros; existing honest St08AnimTail uses several fields, satisfying D7. | MATCH 320 B; 114134458; 8ec70baa2. |

ID115's NON_MATCHING scratch comparison can differ by one jump because a
preceding FUNCTIONAL body changes linked placement. That diagnostic is not
promotion proof: the retained form passes the normal linked comparison at
468 bytes and make check. No scratch-only match is counted.

## Optional ID213

An honest per-kind +CC view declares s16 previous_step at +F4 and u8 reverse
at +FA, with offset and size assertions. The asm shows lh/sh and lbu/sb at
those offsets and an early addiu to +CC. Two actual fields satisfy the
existing D7 multi-field allowance; no new ruling was assumed. The scratch
candidate still misses: 276/300 bytes, 34 differing lines, score 1295.
The original func_801081AC FUNCTIONAL body and its fixture are unchanged
against BASE; fixture SHA256 is
`faa00fffcdc95fe1998f46eeb2b3f14e804892414ad17bc2216ec22cfbee5bd5`.
No candidate type or scheduling device was landed.

Final exact-SHA checks, per-function lint evidence, branch check and the
complete commit/range list are recorded in .team/m7-remh0b-r1-report.md.

Final form review records the two ID115 position rereads separately: caching
pos.x changes 33 lines and pos.z changes 24, each 468 -> 460 bytes. The
pos.x figures were added in comment-only commit `5ec88bbcb`; no C behavior
or compiled bytes changed. This documentation addendum is committed last.
