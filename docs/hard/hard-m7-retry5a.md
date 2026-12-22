# m7-retry5a: free-file retries under the November rulings

Base: `bb1219976` (retry4a tip, intentionally no master merge).

## Ownership and family gate

The five `master...branch` source-file sets for decomp, lane3, lane4, lane6 and swfix were excluded before measurement and rechecked before every commit. st14 `interactive_and_patrol_actors.c` is free; its other FUNCTIONAL-bearing files are busy. st03 `forest_script_dialog.c` and `forest_dialog_lead.c` are free. st00 `text.c`, `interactive_objects.c`, `sprite_palette_anim.c`, st01 `text.c`, st0f `text.c`, and the four assigned main files are free. st1c has no remaining FUNCTIONAL body in this pool. Protected families/functions and every retry4a-log function were excluded. The final source diff excludes every busy file; transient own fixture-registration rename edits were reversed after the ownership recheck.

`tools/families.py --json` reports no identical-assembly copies for either promoted function. The frame siblings below are original-frame evidence, not identical-body-family claims. No new form was ported to an out-of-pool copy. The other measured families retain their existing code.

## Two shared-frame promotions

- st00 `func_80119580`: 460 B, fresh normal-link **MATCH**. Its existing unused eight bytes now have a source: original st03 `func_80110148` has frame 0x20, ra at 0x18 and the complete unused sp+0x10..0x17 interval. Its sole call takes two arguments and it forms no stack address. The 2026-11-02 original-sibling and whole-gap rulings allow this slot. Unsigned channel shifts retain defined C; the signed conversion around the green OR retains the existing code generation. formlint's cached tick read is NEEDED: 43 differing lines, 460 -> 456 B. No fixture exists; current PS1 byte identity is the proof, not a fabricated PC fixture claim. Local naming is separate; `Stg_anim_palette_fade` remains a proposal because a rename would reach busy declaration files.
- st03 `func_8010AFC0`: 780 B, fresh normal-link **MATCH**. Original st03 `func_8010F248` has frame 0x30, all saves at 0x20..0x2C, no stack address formed, and all calls at most four arguments: one sibling alone covers unused sp+0x10..0x1F. Adding that 16 B slot removes the 56 frame/offset differences (score 368). The existing signed low-halfword turn local is NEEDED: after the cast removals, s32 gives 35 differing lines and 772 B instead of 780 B. Six optional u16 casts were removed after formlint confirmed byte identity. Its assembly-derived fixture is retained under its original name. No record/prototype/ABI change.

The evidence uses neither a union of partial gaps nor a C sibling's artificial padding. Source comments name the single original sibling and its interval.

## Complete measured pool

Figures below are the unmodified base's `--nonmatching --context 0` display after a fresh normal build. Relocation annotation and surrounding FUNCTIONAL-body drift can contribute to those figures; promotion claims above use fresh normal links plus `make check`. A displayed MATCH with a refused device is left FUNCTIONAL. Previous hard logs were searched before retrying; logged source forms were not repeated. Apart from the two reopened frame cases and the st14 question below, these rows are measurement plus ruling review, not claims of new source experiments. Earlier sources: `hard-m7-stagerule1.md`, `hard-m7-stagesingle1.md`, `hard-m7-stagesingle2.md`, `hard-m7-mainrule1.md`, and the hard logs those censuses cite.

| Unit | Function | Base display | Final result and ruling |
|---|---|---|---|
| `st14/interactive_and_patrol_actors` | `func_801087E0` | MATCH | Unchanged FUNCTIONAL. D7: raw one-use +0x308 pointer survives a call. |
| `st14/interactive_and_patrol_actors` | `Stg_actor_variant_init` | MATCH | Unchanged FUNCTIONAL. D7/early read: held tail address and carried type flags remain. |
| `st14/interactive_and_patrol_actors` | `func_8010A02C` | MATCH | Unchanged FUNCTIONAL. D7: raw one-use +0x348 pointer survives a call. |
| `st14/interactive_and_patrol_actors` | `Stg_actor_reaction_begin` | MATCH | Unchanged FUNCTIONAL. D7: reaction/tint addresses held across calls; fake address-only views do not qualify. |
| `st14/interactive_and_patrol_actors` | `Stg_actor_init` | 24 differing lines, size 292 vs 300 bytes (score 1700) | Unchanged FUNCTIONAL. Address-only motion view is not two distinct field uses; earlier honest form retained. |
| `st14/interactive_and_patrol_actors` | `func_8010B840` | 5 differing lines (score 25) | Unchanged FUNCTIONAL. D7: raw tail pointer; typed-pass exception requires matching callee parameter type. See question below. |
| `st14/interactive_and_patrol_actors` | `func_8010BCD8` | 1 differing line (score 5) | Unchanged FUNCTIONAL. D7: repeated access to the same +0x35C field counts as one use. |
| `st14/interactive_and_patrol_actors` | `func_8010C39C` | 8 differing lines, size 124 vs 128 bytes (score 185) | Unchanged FUNCTIONAL. An empty do/while block solely to force a reload remains refused. |
| `st03/forest_dialog_lead` | `func_8010D3E4` | 1 differing line, size 32 vs 28 bytes (score 100) | Unchanged FUNCTIONAL. Original shares a delay-slot nop with the next function: function-boundary issue. |
| `st03/forest_dialog_lead` | `func_8010D400` | 16 differing lines, size 176 vs 192 bytes (score 494) | Unchanged FUNCTIONAL. Shared delay-slot entry boundary plus a held tail address; no new ruling. |
| `st03/forest_script_dialog` | `func_8010AA28` | 32 differing lines, size 352 vs 356 bytes (score 1098) | Unchanged FUNCTIONAL. Explicitly refused one-use pointer across calls in the 2026-11-02 ruling. |
| `st03/forest_script_dialog` | `func_8010AB8C` | 18 differing lines, size 364 vs 368 bytes (score 839) | Unchanged FUNCTIONAL. Explicitly refused one-use pointer across calls in the 2026-11-02 ruling. |
| `st03/forest_script_dialog` | `func_8010AFC0` | 56 differing lines (score 368) | MATCHING via one original sibling covering all sp+0x10..0x1F; Stg_player_dialog_step remains proposed. |
| `st00/sprite_palette_anim` | `func_8011917C` | 27 differing lines, size 528 vs 540 bytes (score 1240) | Unchanged FUNCTIONAL. Earlier defined union word/byte buffer retained; address/add scheduling and register allocation remain. |
| `st00/sprite_palette_anim` | `func_80119580` | 5 differing lines (score 25) | MATCHING via one original sibling covering all sp+0x10..0x17. |
| `st00/interactive_objects` | `func_80107060` | 21 differing lines, size 344 vs 352 bytes (score 693) | Unchanged FUNCTIONAL. D7: early single-use +0x308 pointer; no new distinct-field use. |
| `st00/stage_entry_and_intro_cues` | `func_8010038C` | MATCH | Unchanged FUNCTIONAL. Early table-word read carried over scratchpad +0x4C store remains; field-read reorder alone does not permit it. |
| `st01/title_screen` | `Stg_entry_setup` | 9 differing lines (score 480) | Unchanged FUNCTIONAL. Early address/table-read device; 340 B st01/st02 family, not the protected 360 B F354 family. |
| `st0f/area_spawns_and_near_actors` | `func_80103A74` | 40 differing lines, size 452 vs 436 bytes (score 1623) | Unchanged FUNCTIONAL. One-use typed pointer remains D7; inline form already logged as worse. |
| `main/start_menu` | `func_80060618` | 29 differing lines (score 358) | Unchanged FUNCTIONAL. Register swap / do-while device; no newly opened form. |
| `main/start_menu` | `func_80061A2C` | 111 differing lines, size 528 vs 548 bytes (score 7778) | Unchanged FUNCTIONAL. Packet-address folding / register allocation; no newly opened form. |
| `main/start_menu` | `func_80061C50` | 96 differing lines, size 412 vs 444 bytes (score 5235) | Unchanged FUNCTIONAL. Register allocation / address folding; no newly opened form. |
| `main/start_menu` | `func_80061E0C` | 90 differing lines, size 552 vs 540 bytes (score 3661) | Unchanged FUNCTIONAL. Tag/store registers and entry-pointer register; no newly opened form. |
| `main/start_menu` | `func_80062028` | 60 differing lines, size 252 vs 240 bytes (score 3495) | Unchanged FUNCTIONAL. Goto-retry form already tried; invariant hoisting still differs. |
| `main/start_menu` | `func_80062118` | 59 differing lines, size 340 vs 356 bytes (score 1295) | Unchanged FUNCTIONAL. Scheduling differences remain; no newly opened form. |
| `main/start_menu` | `func_8006227C` | 53 differing lines, size 248 vs 236 bytes (score 4005) | Unchanged FUNCTIONAL. Goto-retry already tried; divide constant still differs. |
| `main/pool_bearing` | `func_800316BC` | 26 differing lines, size 124 vs 120 bytes (score 1440) | Unchanged FUNCTIONAL. Scheduling devices / D1 small-data boundary; no per-function exception for this function. |
| `main/pool_bearing` | `func_80031734` | 27 differing lines, size 124 vs 120 bytes (score 1445) | Unchanged FUNCTIONAL. Scheduling / D1 small-data boundary; no per-function exception for this function. |
| `main/pool_bearing` | `func_80031AA4` | 53 differing lines (score 1565) | Unchanged FUNCTIONAL. Scalar extern indexed as an array is explicitly refused UB. |
| `main/pool_bearing` | `func_80031D5C` | 9 differing lines (score 110) | Unchanged FUNCTIONAL. Result register allocation; previously searched forms retained. |
| `main/pool_bearing` | `func_80031F84` | 13 differing lines (score 96) | Unchanged FUNCTIONAL. Prologue save order / zero result scheduling; refused empty-arm or unset-local forms not repeated. |
| `main/effect_scale_radial` | `func_80047354` | 153 differing lines, size 768 vs 848 bytes (score 9548) | Unchanged FUNCTIONAL. Second-switch tail merging; no newly opened form. |
| `main/effect_scale_radial` | `func_800477A0` | 88 differing lines (score 3270) | Unchanged FUNCTIONAL. Typed forms already tried; register/branch differences remain. |
| `main/effect_scale_radial` | `Effect_draw_radial_lines` | 79 differing lines, size 924 vs 928 bytes (score 3785) | Unchanged FUNCTIONAL. Address / trigonometric register allocation remains. |
| `main/request_screen_fx` | `func_80063BC8` | 5 differing lines, size 100 vs 104 bytes (score 125) | Unchanged FUNCTIONAL. Matching negative subscript precedes the array object: refused UB. |
| `main/request_screen_fx` | `func_80063C30` | 31 differing lines (score 823) | Unchanged FUNCTIONAL. No frame gap in the current body; early global read and pointers across calls remain. |

## st14 typed-tail probe and question

The existing `StgChase348` describes the real 16-byte chase record plus its result word. A scratch-only change in `func_8010B840` replaced the raw held pointer with `StgChase348 *tail`, and the result expression with `tail->hit = func_8003648C(tail->chase, (u8 *)rec)`. The by-name scratch comparison is 4 differing lines / score 20, all shown as intra-unit call/jump location drift, versus the base display's 5 / 25. This is **not** a normal-link byte-identity claim. The source was restored exactly and no promotion was committed.

Question: does taking the address of the real `chase` array for the `void *` helper parameter, together with the distinct `hit` field store, count as two honest field accesses? The field-plus-typed-pass exception does not itself cover a `void *` parameter. Until a ruling covers this address use, the existing function remains FUNCTIONAL. Family copies are st09 `func_8010D6EC` (out of this pool) and st1a `func_8010D914` (out of this pool and lane3 territory); no copy was edited.

## Validation scope

The two promotions preserve PS1 bytes with `make check`, use separate naming commits, and change no layout, ABI, callback signature or game data. The st03 symbol rename was deferred because the shared fixture registration files are busy in lane3/lane4. Own rename edits were reversed in a new commit; final fixture registrations and symbol names equal the base. The assembly-derived fixture remains enabled. The st00 function had historical byte-identity evidence rather than a standalone fixture; this retry makes no new independent PC-equivalence claim for it. Full normal and sanitizer suites belong to the final exact-SHA farm job. Check results, tested SHA, and the job verdict are recorded in `.team/m7-retry5a-report.md`.
