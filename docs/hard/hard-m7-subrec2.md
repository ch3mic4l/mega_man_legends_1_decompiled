# m7-subrec2 (lane 4, r1, 2026-12-05): PS1-layout sub-record sites whose typed form changes the bytes

Sites in MATCHING bodies of st0b `text_8010A110.c`, `text_80101270.c` and st0e `text_8010148C.c` that went back to their tagged
`/* PS1-layout */` form after the typed form failed `make check` (or a lint). The function stays MATCHING; only the site keeps its cast.

| Function | Unit | Site | Typed form tried | Why it went back | Lever |
|---|---|---|---|---|---|
| `St0b_step_child_spawn_bursts` | st0b `text_80101270.c` | `*(u16 *)(sub + 0xC) == 0` (and with it the `sub` base pointer, so the `+0xE0` word reads stay raw) | `StgSub380 *sub`, `sub->f0C == 0`, `sub->fE0` | `StgSub380.f0C` is `s16`: `lh v0,0xc(a1)` where the original has `lhu`; `st0b.bin` sector 27218 differs (MJS 261205-173705-8d6d96, `tools/diff.py` one line) | a `u16` view of `f0C` once another reader shows the field's signedness (the 0x38C readers in this unit not yet surveyed for signedness) |
| `St0b_apply_multi_part_damage` | st0b `text_80101270.c` | `*(u16 *)((u8 *)base + 0xA)` (the high halfword of `f08`) | `StgSub380 *base`, the half read through the typed base | builds, but devicelint D22 (a byte-offset cast read on a typed object, MJS 261205-164256-9ea1e1) | split `f08` into two halves once its word readers allow it |
| `Stg_interactive_object_run` | st0e `text_8010148C.c` | the `f30C` word and the `f310` position pass | `StgEffect308 *` with `&grp->f30C` / `&grp->f310` | builds, but extentlint: 2 hits, the pointers are read past their fields (MJS 261205-164256-9ea1e1) | a wider `StgEffect308` member covering 0x30C..0x317 (shared header: out of scope) |

## m7-subrec19

Second pass on st0e `text_8010148C.c` (r1, 2026-12-07). The function stays MATCHING; only the site keeps its cast.

| Function | Unit | Site | Typed form tried | Why it went back | Lever |
|---|---|---|---|---|---|
| `Stg_leaper_approach_step` | st0e `text_8010148C.c` | `*(s16 *)((u8 *)rec + 0x10A) = -0x20` | `((St0eLeaperRec *)rec)->rock_step = -0x20` (`rock_step` u16: the read of the same field in this function is lhu) | `li v0,0xffe0` where the original has `li v0,-0x20`; 1 differing line, score 5 (`tools/diff.py --unit st0e/text_8010148C`, MJS 261207-001451-e76167, scratch commit 96792991a6) | an s16 view of the store only, once a second s16 reader of 0x10A shows the field's signedness differs by access |
