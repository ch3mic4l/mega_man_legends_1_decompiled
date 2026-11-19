# m7-functriage4 — FUNCTIONAL census

BASE `1afb92d2f65d5adee0b1dbb2dd68aebef9f04ce9`. 449 FUNCTIONAL entries, 306,692 target bytes, and one row per `unit:function` in the lane-local `.team/functriage4.tsv`. `make progress` and the wrapper scan agree. The PC inventory agrees on all 446 entries with ordinary PS1 sizes (306,464 B). The three entries counted by the PS1 wrapper scan and progress are st13 `func_8010D9F8` (60 B), st14 `func_8010D984` (112 B) and st14 `func_8010D9F8` (56 B). They share entry or tail instructions and are structural. The PC inventory also lists 37 C helpers without originating PS1 sizes.

| Class | Functions | Target bytes | Basis |
|---|---:|---:|---|
| `ready` | 6 | 2,712 | Allowed exact form measured in place or with an address-resolved link. |
| `near` | 108 | 57,548 | Allowed form within 30 differing lines with a qualifying comparison. |
| `codegen` | 164 | 161,156 | Known codegen residue or provisional pending a qualified comparison. |
| `ub-blocked` | 130 | 71,736 | Only known matching route uses an excluded access, extent or ABI form. |
| `device-unruled` | 18 | 6,120 | Style device outside the approved classes or outside their scope. |
| `setting` | 0 | 0 | Only a compiler setting separates an otherwise admissible form from exact. |
| `structural` | 23 | 7,420 | Shared entry, layout, ownership or dependency across files. |
| **Total** | **449** | **306,692** | |

## Evidence and disposition

- `tools/families.py --json` supplied family membership and the matching-sibling field. Each row carries its newest hard-log subject citation as indexed by `tools/functriage.py`. `newest_fig` is the figure on that row, when it contains one. `triage_figure` and `class_evidence` identify the measurement or history used to make the disposition. Historical figures keep their qualification. The tool's `blocker_class` remains a keyword hint. Use `triage4_class` for pool selection.
- `tools/functriage.py --measure --inplace` ran all 449 wrappers. The full-build phase supplied 234 address-resolved comparisons. The unit ELF-only follow-up tried 215 rows and recovered 195 further comparisons, using the normal link before disc packing. 20 rows have an unresolved current comparison and retain their diagnostics in the TSV. There were 116 current linked MATCH verdicts across both passes. A relink and raw ELF function-span comparison against stock BASE verified 116 of them at the original address. The linked_bytes column carries that result. Scratch-object, by-name, stale-build and farm-score results stay labeled as such.
- 27 named-store alternatives were screened, and 23 produced address-resolved comparisons. 8 reproduced stock function bytes. Source review admitted 5 to the ready or near classes. The TSV keeps the edited figures and remaining blockers per row.
- Dispositions apply the 11-16 FAKEMATCH tier and 11-18 rulings. A `ready` row is a measured retry candidate. Reproduce the exact form, check other functions with `make check`, and keep the applicable marker and registered functest on promotion. Edited-body trials use the edited-body marker, with F2 recorded as `D12`. Shared header and layout evidence remains scoped to the actual kind. See [Coder rules](lane-rules.md), [function rulings](lane-rules-functions.md) and [record kinds](record-kinds.md).
- 13 `codegen` rows are provisional. For those rows the retained evidence lacks a qualified distance or the next admissible body has yet to be measured. The TSV gives the reason per row. The `setting` count reflects rows whose sole remaining difference is proven to be a compiler setting.
- Each held row contributes its primary blocker once. For a row with several blockers, the TSV notes relevant additional dependencies. Close defined forms remain useful evidence even when the sole exact route leaves the function held.

## UB or excluded access forms

| Form | Functions | Target bytes | Example | Scoped alternative |
|---|---:|---:|---|---|
| `bound-overrun` | 9 | 3,840 | `main:func_8001B33C` | Use the real table or larger enclosing object once its full physical extent is established. Treat a sentinel or independent symbol explicitly. |
| `cast-read` | 33 | 18,572 | `main:Stage_effect_pickup_test` | Use an existing typed field where available. A declared union needs actual word and subfield use in one proven kind, as for MojiSlot +0xB8. |
| `f15C-cast` | 9 | 4,064 | `st09:Stg_actor_variant_init` | Use `STG_SET_SCALEZ_COLOUR` for the real f15C/f15E pair and remeasure present scheduling. The store-only word pattern does not support a word union. |
| `incompatible-call` | 1 | 112 | `main:func_80057A24` | Keep the supported shared declaration and solve the caller schedule directly. |
| `incompatible-view` | 14 | 7,332 | `main:Cd_enqueue_4_id` | Identify a real subobject with the observed layout and prove its extent across the kind's sites before using a typed view. |
| `matrix-padding` | 5 | 1,984 | `shl_09:func_800D8F50` | Use named matrix members and leave padding alone. No exact compliant route is established. |
| `narrow-param` | 1 | 308 | `main:func_80031F84` | Derive the common prototype from the caller and callee evidence. Keep the full passed word where consumed. |
| `overlap` | 1 | 532 | `st1a:func_80103CB8` | Use a defined snapshot or an overlap-safe transfer whose read and store sequence preserves the observed values. |
| `partial-field-store` | 21 | 11,316 | `st00:func_8010F674` | Prove the kind's field boundaries and the widths across all uses. Use a real subfield or a named store when supported by those accesses. |
| `scalar-extern` | 5 | 2,036 | `main:Cd_supervise` | Keep the real array declaration. Measure a symbol-specific compiler remedy with shared declarations and all callers intact. |
| `unprototyped-args` | 1 | 132 | `st02:func_80103704` | Use a shared declaration based on the actual consumed arguments. An unused register value gives no third argument. |
| `unset-local` | 10 | 10,516 | `main:func_8002196C` | Model the consumed value from defined inputs or persistent state. The unwritten-pad exception concerns a copied slot whose value is never read. |
| `wide-store` | 20 | 10,992 | `logo:func_80011DA8` | Use the named aligned pair or quad only where every operand is a real field of the same object. For a kind with only word traffic, prove its actual word layout first. |

## Style devices outside the approved form

| Form | Functions | Target bytes | Example | Scoped alternative |
|---|---:|---:|---|---|
| `D2-cancelling-ops` | 1 | 304 | `st05:func_80110214` | Retain the independently justified flag store where applicable and look for a real load boundary in place of the cancelling pair. |
| `F354-held-address` | 1 | 576 | `st09:func_80109C94` | Measure the address at the consuming call and preserve the origin rodata. The load-only F354 ruling does not cover this case. |
| `adjacent-array-byte-read` | 1 | 172 | `main:func_80060DB8` | Extend just the named read macro to adjacent constant indices when the base, even alignment and declared or proven extent are established. |
| `byte-offset-word-array` | 2 | 200 | `st17:func_80117AA4` | Use indexing on the real word arrays and try a qualified scheduling form. The allowed carry temporary covers only the local. |
| `field-alias-class` | 1 | 692 | `st17:func_8010702C` | Use the existing named field. Reconsider a codegen-only lvalue spelling only if equivalent type, width and alignment are established. |
| `fixed-game-address` | 2 | 944 | `main:func_80027678` | Keep symbol identity and measure an address-materialization setting with the true declaration, or leave the row held. |
| `frame-pad-no-sibling` | 1 | 352 | `shl_0a:func_800D8A88` | Identify one same-file sibling with the same slot, or recover the real original local. Measure section layout before a file merge. |
| `local-fixed-point-union` | 1 | 244 | `shl_09:Shl09_spawn_forward_effect` | Keep meaningful fixed-point values and use defined masks or shifts unless the actual storage representation warrants a typed view. |
| `loop-invariant-recompute` | 1 | 648 | `main:func_80037CD8` | A genuine per-iteration dependency can support the calculation. No such dependency has been shown for the held match. |
| `narrow-copy` | 2 | 1,360 | `st06:Stg_linked_slot_create` | Keep the passed width and look for a truncation or sign extension that the engine actually uses. |
| `post-increment-copy` | 2 | 44 | `main:func_800177CC` | Prove the source and destination extents and exact transfer order, then test whether a scoped idiom can be accepted. |
| `redundant-branch` | 2 | 72 | `main:func_80045FE4` | Measure a real predicate or a provably identical-arm F2. The recorded forced branch needs its own ruling. |
| `signed-field-view` | 1 | 512 | `st1d:func_80100720` | Establish the actual signed field or range before changing the view. A signed load alone does not establish a record type. |

## Ruling questions

- Can the named halfword-read macro cover two adjacent constant-index bytes of one array when the base, alignment and extent are proven, as in `D_800B5600[0..1]`? 1 function, 172 B.
- Should fixed game addresses stay held while a symbol-preserving D1 or relocation form is measured with the actual extern type? 2 functions, 944 B.
- Can the post-increment copy idiom be admitted for the two measured copy wrappers if the transfer extent, order and outputs agree? 2 functions, 44 B.
- Should the forced branch in the two thin wrappers stay held until a real predicate or existing F2 form gives an exact result? 2 functions, 72 B.
- May retries prioritize established per-kind layouts and existing field names, reserving declared unions for proven mixed access in the same kind and storage extent? 68 functions, 37,220 B.
- May retries reconstruct the true Rec16 and slot-table extents and use the real shared externs before trying another D1 comparison? 14 functions, 5,876 B.
