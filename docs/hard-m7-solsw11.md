# m7-solsw11 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `b056cb15b`. Worktree/branch: `MML1-solsw11` / `solsw11`. All 16 pool members were scored with the configured overlay `-G0 -O2` pipeline and `tools/diff.py FUNC --unit UNIT --nonmatching`; no compiler setting changed. Missing comparison objects were generated with `make expected`. The sandbox blocked the legacy compiler (MASPSX reported no assembly and `FileNotFoundError: '-G0'`); successful measurements below ran outside that sandbox. No farm, local PC test, or permuter ran.

Counts: **1 promoted / 2 misses / 13 untried**. All 16 were scored and assessed. Here untried means no new source-form trial: those 13 were screened against recorded blockers, and no new clearly allowed, unlogged form was identified. Three functions received source-form work (the promotion plus two misses). A zero below explicitly labelled device is not an eligible match.

## Closest-first screening

| Function (overlay) | Baseline lines / score; bytes if different | Result and prior evidence |
|---|---|---|
| `func_801060A4` (st0d) | 0 / 0 (old one-field D7 form) | MATCHING: port the already accepted `StgChoiceTail` form from st10 `func_80103010` / retry7c. The pointer reads f35E and writes heading and countdown, three distinct fields. The selector is plain `s32`; the redundant f0D cast is removed. Normal-build comparison is MATCH, 364/364 B. Promotion `02072847e`, naming `a9649e09d`. Existing independent fixture retained unchanged. |
| `func_801019DC` (st0e) | 0 / 0, device | Unchanged. stagefam1/stagerule1/functd7: the +0x308 address serves only the +0x30C store. The new loads-only ruling does not allow early address arithmetic across calls. No new trial. |
| `Stg_actor_variant_init` (st0e) | 0 / 0, device | Unchanged. stagefam1 r2 explicitly rejected the matching `VariantBlock` view; it also carries a descriptor byte across unrelated stores. The named-mask and early-load-before-call rulings do not remove those blockers. No repeated four-field fake-view trial. |
| `func_80103710` (st0e) | 0 / 0, device | Unchanged. stagefam1/functd7: held +0x348 pointer accesses only f382. Reading the same field twice still counts as one field (11-02 ruling). No new trial. |
| `Stg_actor_reaction_begin` (st0e) | 0 / 0, device | Unchanged. stagefam1 r2 explicitly rejected the matching `ActorBlock` view. Independent stores are allowed, but that does not establish a real +0x348 subobject. No repeated two-field fake-view trial. |
| `func_80106380` (st0e) | 0 / 0, device | Unchanged. stagefam2/devsweep2/functd7: the saved +0xCC pointer serves only the +0xD4 store. Store order alone is allowed; the single-use address remains refused. No new trial. |
| `func_8010645C` (st0e) | 0 / 0, device | Unchanged. stagefam2/devsweep2: the +0xCC pointer accesses only the flags at +0xEC, even though the flags are accessed repeatedly. No new trial. |
| `func_80100BAC` (st0e) | 0 / 0, device | Unchanged. stagefam7/stagerule1: +0x500 address survives two opaque calls for one argument pass. No distinct field access supplies the second honest use. No new trial. |
| `func_80106898` (st0e) | 2 / 210 | Unchanged. functd7/devsweep2/stagerule1: the missing address setup and later load base require the same-field-only +0xCC pointer. The 11-02 two-distinct-field rule explicitly keeps this family FUNCTIONAL. No new trial. |
| `func_801028DC` (st0c) | 3 / 15 | Unchanged. stagefam3/stagerule1/functd7: the small displayed differences are relocation/jump drift; the C still holds a one-use tail address across calls. No new trial and no byte-identity claim for that display. |
| `func_80101E90` (st0c) | 7 / 285; 640/644 B | New defined shadow-copy probes below; no improvement, source restored. Prior stagefam3/famport2/3 and stageasm56 searches were not repeated. |
| `func_801081AC` (st0e) | 34 / 1295; 276/300 B | New complete-arm duplication probes below; no improvement, source restored. Prior stageasm22/stageasm41/farmhits24 turn-view and narrow-difference searches were not repeated in isolation. |
| `func_8010714C` (st0e) | 75 / 4176; 728/772 B | Unchanged. stagebig1/stagefam5/sweep100: missing frame area remains a pad/dead-vector device. No one original sibling covering the full sp+0x18..0x3F gap is established; no union of siblings or identical-copy padding used. No new trial. |
| `func_8010B6E8` (st0d) | 82 / 5052; 644/660 B | Unchanged. retry6a/stagefam3/families11: closer paths read the unset pad half of a stack vector. Defined initialized storage retained; no UB retry. |
| `func_8010B29C` (st0d) | 128 / 11020; 560/620 B | Unchanged. retry6a/stagefam3/famport4: far-off packet/vector code, with the incoming-vector pad issue in the recorded family path. No newly opened form identified; no new trial. |
| `func_80108040` (st0d) | 200 / 12790; 1000/1064 B | Unchanged. retry6a/devsweep2/famport4: far-off argument/record scheduling; the former matched family path was a device. No newly opened form identified; no new trial. |

## New probes, restored after misses

- st0c `func_80101E90`: replacing the shadow y assignment with `tail->shadow.y -= 0x28` gives the same 7 lines / score 285 / 640 B. Replacing the whole eight-byte shadow assignment with `__builtin_memcpy(&tail->shadow, &actor->pos, sizeof(tail->shadow))` gives 13 / 1485 / 624 B. These preserve the true shadow object and introduce no early address, empty block or unset local. The compiler still schedules call argument setup differently around the shadow adjustment. Best remains the original 7 / 285 / 640 B. No new FUNCTIONAL source retained, so fixture coverage is unchanged.
- st0e `func_801081AC`: duplicate the entire final turn-update sequence in each complete state arm, rather than only the toggle/threshold block, using direct flag access. This is the 11-02 complete-arm duplication form: 45 lines / score 1805 / 296 B. Combining those complete arms with a typed view of the actual prior-step halfword and direction byte gives 42 / 1680 / 300 B. Neither improves the committed 34 / 1295 / 276 B; both were restored. No proposed type was retained or promoted, and no conclusion about that scratch view's eligibility is required.

## Promotion and naming

`StgChoiceTail` is the existing accepted chooser-family representation, ported only to the owned st0d copy. Its `PS1_LAYOUT(..., 0x1E)` covers the actual halfword condition, heading and countdown fields. The normal linked build and `make check` prove the promotion's PS1 byte identity. The independent `src/pc/functest/st0d_Stg_near_mode2_pick.c` fixture remains registered and unchanged; no new PC execution claim is made. The naming commit uses `rec`, `tail`, `action` and `countdowns`, shortens the human comment, and retains the address function/global names because the actor and table identities are unknown. Its table row is in `docs/naming.md`; the task section is at the end of `docs/naming-log.md`.

All out-of-pool family copies are listed in the task report. None was edited. No unresolved form is committed as MATCHING. Questions: none.
