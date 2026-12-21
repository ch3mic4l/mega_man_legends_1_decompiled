# Fable pass 5 (m7-fablepass5): batch 5/10 of the FUNCTIONAL rows 21-100 lines off

BASE `75ee9974d7` (the Step 0 merge of master). Coder: Claude Fable 5.2, 2026-12-01, 07:22 to about 09:50 (rows about 130 min; minutes per row from the commit and trial-file times). "Lines off" is the
`tools/diff.py --nonmatching` count of the body linked in its unit ("by name" during trials, when the unit's linked ELF was out of
date). The baselines measured at BASE differ from the census figures for four rows (62, 44, 61 and 75 lines against 41, 42, 42
and 44): the census holds the best form of an earlier attempt, not the committed FUNCTIONAL body.
Two functions promoted (both FAKEMATCH with their functests kept), six stopped (three of them the one family, which matches in a
form a review refused: question FP5-Q1; one more, F104, matches but cannot carry its marker: question FP5-Q5), none skipped, none
left unreached. No live claim of another task and no sweep hit covered a
row. Partial gains are not committed: the FUNCTIONAL bodies of the stopped rows are unchanged.

| Row | Function | Lines off before -> best | Minutes | What was tried | Result, and why it stops |
|---|---|---|---|---|---|
| F215 | `st17/point_actors_shots:St17_draw_sphere_quads` | 62 -> 26 | 45 | About 110 forms: the colour word in every grouping, `u8`/`u32` counters and colour, the angle pair through a pointer, named texture corners ahead of the loop (the form that matched F233), the two texture words built from a zero `u8` row, a `u32` zero, a union zero-initialised by word or by bytes, the high colour byte in a local set before the loop, filler statements, both switch arm orders. | **Stopped.** Best 26 lines (484 B against 496): `u8` counter and colour, `packet[1] = (c << 16) \| (c << 8 \| 0x2E000000) \| c`, a `u8 texTop = 0` shifted into the two texture words. The target keeps a zero in `$s7` for the whole function and ORs it into `0x3D480040` and `0x004E005F` inside the loop, hoists only `c << 16` (`$s8`) and so has no register left for the angle pointer (spilled to `0x18($sp)`). cc1's combine pass folds a zero it can prove (a register set once from a constant), so the zero must come from something it cannot see through; a union set by its word keeps the register (34 lines, 488 B) but not the rest; that union with the high colour byte in a local set before the loop (`cHi = c << 16`) reaches the target's 496 B at 46 lines, where cc1 reassociates `cHi \| (c << 8 \| 0x2E000000)` and hoists `cHi \| 0x2E000000` instead. Farm permuter: jobs `4urnrx99` and `4wcoi1bd`, both cancelled while queued (the shared farm nodes were draining and chris-box was full); no result. |
| F124, F221, F242 | `st00/text_80106B10`, `st1a/text_8010C530`, `st1d/text_80113238`: `Stg_interactive_object_state` | 41 -> 0 (not committed) | 6 | The census's recorded form, measured again in all three copies. | **Stopped on the rule, not on codegen (question FP5-Q1).** All three link byte-identical with the zenny amount as `s32 zenny = (((v & 0x7F) << 8) \| obj->f0E) * 10; Moji_start_row_message(2, 1, zenny / 10, 0);` (st1d needs the `(u32)` cast on the masked byte) and state 3 as three plain compound stores. The multiply-then-divide is the form review m7-stgfamsw4 r1 P2 refused ([M1], cancelling arithmetic), although the siblings in st0e, st13 and st14 are MATCHING on master with the same statement. No other form came closer than 41 lines. Not committed. **Closed (m7-fp5fam1): MATCHING, ruling FP5-Q1 (a), user 2026-12-01.** The statement is admitted as plain MATCHING for this family only. Promoted in the family commit `48626414bd` together with F168 (st09, the same function, byte-identical with the same form). State 3 is `f00 \|= 1; f06 \|= 1; f08++;` (with `f08 = f08 + 1` there: 11 differing lines); the carry temp `next` is gone. The amount local is named `amount` as in st0e (`b272d2cf02`). |
| F233 | `st1a/text_80127AE4:St1a_draw_packet_row` | 44 -> 0 | 15 | Loop-pass dump (`cc1 -da`): the target keeps four byte constants in registers across the loop. | **FAKEMATCH(ps1-split, parked-const)** (`4571ebc728`, marker `e058375a52`). The four texture corners as named locals ahead of the loop (not `const`, which cc1 folds, so not [M10] but the parked-const class: `u8 texLeft = 0x40`, `u32 texTop = 0`, `u8 texRight = 0x5F`, `u8 texBottom = 0x1F`), the four texture words built from them; the point copied as two words (`PS1_GET_HALF_PAIR_WORD`) with its fourth halfword unset (`PS1_RESIDUE`). |
| F103 | `main/game_8002C794:func_8002C8CC` | 61 -> 0 | 12 | The body of `d56d447d10` (reverted in `433813a9f6` because host gcc 12/13 hoisted a read above the count store) with the count read and written through `PS1_RAM_REF`; the count as an unsized array, a sized array and a struct member (15 to 31 lines: cc1 keeps the address in a register and does not hoist the load). | **FAKEMATCH(F1)** (`8b717f8491`), **with question FP5-Q3**: the census disposition is R (the count as a scalar extern beside the array it indexes, [P5]/[M6]). The count stays a scalar extern for cc1, and `PS1_RAM_REF` hides the object from the host compiler, which removes the cause of the revert (checked: gcc 12 and gcc 13 at the PC flags keep the `+0x16` read before the count store; the functest's count-overlap case passes). Whether that answers the refusal is the reviewer's and the user's call. |
| F062 | `main/game_80043F34:StgFx_step_effect` | 43 -> 16 (experiment only) | 30 | Both switches' shapes, one record variable, about 55 forms of the distance test (operand order, named squares, the sum and the radius square as locals in every order), the flag-word update as array, temp, `x = x \| c` and bit-field. | **Stopped.** Found: the inner switch needs `case 1: default:` sharing the 0x20 arm, the outer switch an empty `case 2: break;`; the distance test needs the sum in a local first and the radius halved and squared in place (`sum = dx * dx + dy * dy + dz * dz; radius = fx->f38.w; radius /= 2; radius *= radius;`): only then does the third square stay in LO until the sum and come out through `$t0` as in the target (23 -> 18), and the first difference as `dx = fx->f38.x; dx = D_800B51C4[0] - dx;` gives the target's registers there (16). All of that with the parameter typed as the record, which is not admissible as is (the functest and the callers declare `u8 *`; with a `u8 *` parameter and a typed copy cc1 keeps two registers: 47 lines). Gaps left: the load order and registers of the three differences, the halving through two registers, and the first `D_800B5338` update, which is two absolute accesses (`lw`/`sw` by symbol) in the target while the second goes through one address register: cc1 gives that only for a scalar object, which at `-G32` needs an `absolute_externs` entry for the file (question FP5-Q4). Farm permuter: job `4x2swnjf`, cancelled while queued (same farm state); no result. |
| F104 | `main/game_8002D004:Effect_draw_queued_sprites` | 75 -> 0 (not kept) | 22 | Loop-pass and allocation dumps: the address of `v` was 14 uses in the loop (one per `gte_lwc2`), which outranked the loop counter and the mask, and the 213-insn loop was over the pass's threshold for hoisting `&sxy`. | **Stopped on the rule, not on codegen (question FP5-Q5).** Byte-identical form (commit `6a3ff55350`, reverted by `a7529be6a0`; `make check` green, functest PASS 9150 checks): the vertex loads as one-operand macros, `gte_ldv0(v)` and the new `gte_ldv3c(v)` (six `lwc2` from one base; `3d65c50273`, removed again in m7-fp5fam1 after FP5-Q5 (c)), 3 uses instead of 14 and 191 insns, and the third vertex of the line path left unset as the original has it (`PS1_RESIDUE`, zero on the PC as the FUNCTIONAL body has it). An unset local needs `FAKEMATCH(ps1-split)` ([P4]), and a ps1-split body may hold no hand cast, no D16 store and no header macro with a cast: `tools/fakematch.py --check` reports 40 findings on this body (the raw record read through `*(u32 *)(rec + K)`, the two word stores into `v[0]`, the scratchpad reads, `addPrimLen` / `addPrimsLen` / `PSX_TAG_WORD`). Typing the record clears the casts but not the libgpu link macros, which rule C6 requires. The FUNCTIONAL body is back as it was. |

## Questions for the user

- **FP5-Q1** (F124/F221/F242, and F168 st09 of the same family): admit `zenny = (...) * 10; ... zenny / 10` for this family? It is
  the statement the MATCHING siblings in st0e, st13 and st14 already hold on master; review m7-stgfamsw4 r1 refused it as cancelling
  arithmetic. Recommendation: admit it for the family (one ruling, four promotions, no new device).
  **Answered (a), user 2026-12-01 12:0x:** admitted as plain MATCHING for the `Stg_interactive_object_state` family only ([M1] narrowed
  for this family; no multiply-then-divide anywhere else). F124, F168, F221 and F242 promoted in m7-fp5fam1.
- **FP5-Q3** (F103, committed): is the scalar count behind `PS1_RAM_REF` an answer to the R disposition? If not, the commit
  `8b717f8491` is to be reverted by a later task (this task may not demote).
- **FP5-Q4** (F062): may `src/main/game_80043F34.c` get `D_800B5338` as a second `absolute_externs` entry
  (`config/compilers.yaml`)? It closes one of the two gaps only; the row stays open either way.
- **FP5-Q5** (F104): the body of `6a3ff55350` is byte-identical and differs from ordinary matching code only in three
  `PS1_RESIDUE` statements. Options: (a) admit `PS1_RESIDUE` for an unset local in a plain MATCHING body here (as [P2] already allows
  for a later edit), (b) let a ps1-split body use the libgpu link macros and a typed record (a rewrite task: about 40 sites), (c) leave
  it FUNCTIONAL. Recommendation: (a) for this function; the functest stays either way.
  **Answered (c), user 2026-12-01:** F104 stays FUNCTIONAL; `gte_ldv3c` (no user left) removed from `include/gte.h` in m7-fp5fam1.

## Notes for later passes

- **Count the uses of an address inside inline asm.** `gte_lwc2(n, ptr, off)` takes the pointer as an `"r"` operand: every use is a
  use of the address pseudo. A run of them outranks loop counters in the allocator and inflates the loop for cc1's loop pass. Where
  the target's register order is "wrong" around GTE loads, try a multi-load macro (`gte_ldv0`; a six-word `gte_ldv3c` existed from `3d65c50273` until m7-fp5fam1 removed it unused, FP5-Q5 (c)): one
  operand each.
- **The loop pass's move test** (`cc1 -da`, `.loop`): a candidate moves when `threshold * savings * lifetime >= insns in the loop`,
  and the threshold falls by 3 for each candidate already moved. "savings 2 not desirable" on an address the target hoists means the
  loop is too long or an earlier candidate should not exist, not that a pointer local is missing.
- **Named byte constants ahead of a loop** ([M10]) reproduce registers the target holds across the loop (F233): try them before any
  device when the target loads small constants once.
- **A zero that survives**: combine folds `x | CONST` when `x` is a register set once from 0, but not `x | reg`. A target that ORs a
  zero register with an in-loop constant (F215) has a zero combine cannot prove.
- **Switch shapes**: a `case N:` label sharing the `default:` arm, or an empty `case N: break;`, changes the compare tree to the
  `beq` / `slti` / `beq` shape without a device (F062).
- **Absolute against register addressing**: only a scalar object gives `lw sym` / `sw sym`; an array element or a struct member read
  and written in one block gives one address register. A target that mixes both for one address used two views of it.
- **`PS1_RESIDUE` instead of an invented value**: a FUNCTIONAL body that "supplies a defined value" for something the original leaves
  unset (F104's third vertex, F233's fourth halfword) often differs only there.
- **Check the marker's body rules before the promotion commit**: `make hygiene` (`tools/fakematch.py --check`) on the tree, not only
  `--check --range`, and `tools/devicelint.py --range` once committed. F104 was committed and had to be reverted; F233 needed a second
  class in its marker (devicelint D4: a constant local read in two statements is `parked-const` unless it can be `const`).
- **Farm state on 2026-12-01 morning**: the shared nodes were draining and chris-box was full, so permuter jobs waited in the queue
  past the client's wait; a client stopped by `timeout` cancels its job. Rows F215 and F062 still want their permuter run.

## Fix round (m7-fablepass5fix1, 2026-12-01)

- **Claim audit (review P2 #1).** The pass released its claim row in `457c9a0ba1`, then went on editing without a claim: `a7529be6a0`
  (F104 reverted), `e058375a52` (F233 marker), `fef8523f7c` (hard log, claim text), `0cd7cfcfdf` (F233 body), `afa6a4498d` (hard log).
  That release was premature. The fix round holds its own LIVE row from `29171639b5`, before its first edit, through every fix and
  check, and releases it in its last commit. No old commit or old row is rewritten.
- **F233 `St1a_draw_packet_row` (review P2 #2).** The unsigned casts on the bottom texture corner (`(u32)texBottom << 8`, for
  extentlint) went in with `0cd7cfcfdf`, after the promotion in `4571ebc728`: a post-promotion body edit that no rule allows. The
  function went back to FUNCTIONAL with that body (`fe97d5df42`) and was promoted anew (`835b62c130`), marker
  `FAKEMATCH(ps1-split, parked-const, edited body)`, functest kept, `tools/diff.py` MATCH. **For a later pass:** a body change a lint
  asks for after a promotion is a demotion and a new promotion in two commits, never an edit in place.
