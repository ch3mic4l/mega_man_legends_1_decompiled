# m7-f191watch1 r1: st0e `Stg_watch_update` (F191) with the siblings' form

Unit `src/ovl/st0e/switches_and_objects.c`, 0x8010918C, 1,216 B, 2026-12-06, lane swfix, BASE `bdd04ffb0b`. Every figure is from an MJS job on a
committed revision (the trial on a commit made with `git commit-tree`, on no branch).

Result: **MATCHING**, commit `40abdfb303`; naming pass `986b334058`. No permuter run and no second form was needed.

## The form

st14's matched body (`src/ovl/st14/stage_objects.c`, m7-fableswarm1 `50cd123ca6` with `d1f8684e30`), copied with st0e's own symbols
(`docs/hard/hard-m7-fableswarm1.md`, "Next candidate": the same asm under masking of the relocations):

- the typed `StgWatchArea` view of the record's +0x14 area (`/* PS1-layout */`; `addiu s7,fp,0x14`), three of its fields used;
- the two `u32` work locals, each holding two values in turn ([M14]; their comment);
- the plain constant `(1u << 31) >> work_a` in every arm (no `STG_EDGE`);
- block-local `ent`, `key` and `object`;
- loop 2 as four full arms;
- the stored-address cursor `entry_addr` with a block-local typed `ent = PS1_P(StgWatch, entry_addr)` (not `ent++` with `PS1_A`,
  which fails the functest's KSEG1 row on PC).

| revision | what | MJS job | result |
|---|---|---|---|
| trial `8a87477895` (on no branch) | the port, `STG_EDGE` removed | `261206-235852-7e71f9` | `make check: all 251 files byte-identical (EXEs, payloads, archives)` (the job then stopped at a wrong `--unit` name of mine) |
| `40abdfb303` | the same tree, committed | `261207-000034-d0d6a4` | `make check: all 251 files byte-identical (EXEs, payloads, archives)` |
| `986b334058` | naming pass (four mask names, comment) | `261207-000217-df4556` | `make check: all 251 files byte-identical (EXEs, payloads, archives)`, `diff: Stg_watch_update (st0e/switches_and_objects): MATCH`, `pc-check: 228 files compile clean, lint: 71 sites acknowledged` |

`STG_EDGE` (`include/ovl/stgwatch.h`) had st0e's FUNCTIONAL body as its last user and is removed in the promotion commit.

## Functest

`src/pc/functest/st00_Stg_watch_update.c` is unchanged and keeps its st0e unit (the fifth). At `986b334058` (MJS `261207-000941-f1dc31`):
`pc-functest: PASS (322 checks, 1 function(s))`. Negative control in the same job, in the job's clone only (no control code on the
branch): `watch->current = entry_addr;` -> `watch->current = entry_addr + 4;` in st0e's body gives
`pc-functest: FAIL (4 of 322 checks, 1 function(s))`.

## Names

The four saved pad masks take the family stem of st09 and st14: `St0e_watch_prev_class20/40/60/E0_mask` (rows in `docs/naming/st0e.md`,
"m7-f191watch1 r1"). The earlier proposal there ("Deferred watch-mask names", m7-namepass37 r1) was held back by extentlint findings in the
`STG_EDGE` argument, which no longer exists.

## Left

The seven copies of `Stg_watch_update` are now all MATCHING. The comment at the top of `include/ovl/stgwatch.h` and the header comment of
the functest still describe the function as st00's and st13's FUNCTIONAL pair; both are the siblings' text and were not edited here.
