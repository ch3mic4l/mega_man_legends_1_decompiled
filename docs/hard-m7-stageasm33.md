# m7-stageasm33: st05 route-step pair and small FUNCTIONAL retries

The st05 pair is one within-unit exact-duplicate family (`tools/dupes.py --list`,
126: st05 `0x80115430`, `0x801157E4`, 948 bytes each; no cross-unit member).
Both now have the same device-free FUNCTIONAL C. The PS1 build retains the original
assembly. No pool promotion was accepted in this attempt.

| Function | Result | Fresh unlinked-object figures | Reason / probe |
|---|---|---|---|
| st05 `func_80115430`, `func_801157E4` | ASM → FUNCTIONAL, both copies | 944 / 948 B, 55 differing lines, score 1748 for each copy | Typed 0x58-byte route sub-record and 0x14-byte row, signed selector returns, low-word distance arithmetic, original state fallthroughs. Target frame 0x30 versus C 0x28; init load/store order, current-row reloads, and register allocation remain different. Initial typed draft: 936 / 948 B, 84 lines, score 4438; halfword selector/state-store form: 948 / 948 B, 66 lines, score 2588. |
| st13 `func_80107D40` | FUNCTIONAL unchanged | 100 / 96 B, 6 lines, score 230 | Six variants: original/direct handler local 6 lines; cached mode 23 lines, 124 B; mode/stage/index or entry locals 14 lines, 100 B; separate offset 15 lines, 100 B. Farm `wwgsl5u8` (30-minute cap, stopped after 66 s at zero) again tests uninitialized `StgRec *new_var` before two identical calls. Undefined C; rejected. |
| st09 `func_8010E248` | FUNCTIONAL unchanged | 124 / 128 B, 8 lines, score 185 | Four variants: baseline, prefix increment, explicit byte cast all 8 lines; factored common speed store/ternary impulse 116 B, 14 lines, score 610. Farm `wwkn1k5v` (30-minute cap, stopped after 6 s at zero) wraps two stores in `do { ... } while (0)` and parks -0xE0 in a local. Scheduling devices; rejected. Both other exact-family members, st14 `func_8010C39C` and st1a `func_8010E470`, are already C and were untouched. |
| st05 `func_80125F34` | FUNCTIONAL unchanged | Retained 128 / 136 B, 23 lines, score 1030 | Four probes: signed-byte coordinates times 256: 120 B, 16 lines, score 1350; explicit absolute-value branches: 124 B, 22 lines, score 1900; separate absolute-value locals: 136 B, 25 lines, score 3315. Table/position load order and retained z register still differ. Earlier 10/30-minute farm searches (`hard-m7-sweep86`, `hard-m7-smallasm1`) found no hit; no new near-match here. |

Figures use `tools/diff.py --nonmatching` against expected object symbols, never a
linked-address comparison. Separate C turns the helper call into a statement before
reloading the angle; unsigned addition preserves the assembly's low-word addition.
Selector halfword width follows the assembly's explicit `sll 16` / `sra 16` pairs.
The pair's farm search `wwfr79dc` ran its 600-second cap on big-box (rc 124
is the search time cap, with results collected). Its best score 1705 candidate only
moves the actor's acceleration initialization before the route-flag update, grouping
the two actor initialization writes before initializing the route record. This
ordinary initialization grouping was retained in both copies; fresh full-unit diffs
are 55 lines, score 1748, 944 / 948 B (the farm's extracted function has a different
relocation context). The independent fixture passes all 4,299 checks on this form.
No unused frame locals, early raw pointers, duplicate aliases, volatile, constant
locals, cancellation, or control-flow-only scheduling constructs were retained.

The new `st05_func_80115430` fixture models assembly labels with byte offsets,
separate signed-low-word arithmetic and helper-call snapshots. It runs both copies
against all 256 switch bytes, active-state distances, direction/sentinel paths,
wrapping timers and speeds, and helper mutations of fields subsequently reloaded.
The distance threshold 0x200000 has below/equal/above cases; 0x1FFFFF cannot equal a
sum of two integer squares (3 mod 4), so adjacent realizable distances cover it. The
focused fixture passes 4,299 checks. A hand mutant changed both production retreat
tests from `> 0x200000` to `>= 0x200000`: exit 1, model comparison and the literal
equality state/call anchor fail. Restoring the exact saved source returns all 4,299
checks to PASS (SHA-256 c031c1b6ddca1b6770aad07f9f7fb8e8e2eba6f4d2aa15f1131f95f2881edd42).

Pool inventory at this attempt: 119 FUNCTIONAL bodies including the two newly
converted copies and lane6's excluded `func_80125880`; three existing bodies were
retried. The remaining 113 inventory entries below were not reached before
the session context limit. They require fresh overlap/ownership checks before work.
Standing exclusions remain st14 `func_8010D984` / `func_8010D9F8`, st13 shared-tail
`func_8010D9F8`, lane4's shl_0d `func_800D8D08`, and lane6's st05 `func_80125880`.

| Bytes | Overlay | Unreached function |
|---:|---|---|
| 152 | st05 | `func_8011EB14` |
| 168 | st09 | `func_8011661C` |
| 176 | st08 | `func_8010F32C` |
| 180 | st09 | `func_8010D248` |
| 180 | st13 | `func_8010EC98` |
| 200 | st13 | `func_8010E244` |
| 204 | st05 | `func_8012B948` |
| 204 | st09 | `Stg_turn_toward_player` |
| 208 | st13 | `func_80107340` |
| 208 | st13 | `func_8010D928` |
| 220 | st09 | `func_80116104` |
| 220 | st13 | `func_80103B44` |
| 220 | st1e | `func_80100D84` |
| 224 | st13 | `func_80106E8C` |
| 232 | st09 | `func_8010E94C` |
| 232 | st13 | `func_8010F4A0` |
| 236 | st05 | `func_801090AC` |
| 236 | st13 | `func_8010E30C` |
| 244 | st05 | `func_80122764` |
| 244 | st09 | `func_80113878` |
| 244 | st13 | `func_80102C7C` |
| 248 | st04 | `func_801076F0` |
| 248 | st09 | `func_8010DB84` |
| 248 | st13 | `func_8010103C` |
| 252 | st05 | `func_8011C09C` |
| 268 | st05 | `func_80106564` |
| 268 | st09 | `func_8010BED8` |
| 268 | st09 | `func_801161E0` |
| 268 | st13 | `func_80103C20` |
| 300 | st09 | `func_8010D5C0` |
| 304 | st05 | `func_80110214` |
| 304 | st09 | `func_801110E8` |
| 308 | st05 | `func_80121770` |
| 308 | st08 | `func_8010A418` |
| 308 | st13 | `Stg_obj_init_child` |
| 316 | st13 | `func_80100CA0` |
| 320 | st08 | `func_80108040` |
| 324 | st05 | `func_80116A2C` |
| 332 | st09 | `func_8010D6EC` |
| 340 | st13 | `func_8010DEF4` |
| 352 | st09 | `func_8010A68C` |
| 352 | st13 | `func_8010C0DC` |
| 356 | st09 | `func_80105870` |
| 364 | st04 | `func_80102E34` |
| 364 | st05 | `func_8010E0D8` |
| 364 | st08 | `func_8010386C` |
| 364 | st13 | `func_80109BEC` |
| 368 | st05 | `func_8011CE1C` |
| 372 | st05 | `func_80101A70` |
| 372 | st05 | `func_8012B788` |
| 372 | st09 | `func_80118704` |
| 384 | st09 | `func_8010F8E8` |
| 384 | st13 | `func_8011043C` |
| 388 | st05 | `func_8010B438` |
| 396 | st05 | `func_8010CE38` |
| 396 | st05 | `func_80121314` |
| 400 | st09 | `func_8010E7BC` |
| 400 | st13 | `func_8010F310` |
| 404 | st08 | `func_80101604` |
| 408 | st09 | `func_8010AEEC` |
| 408 | st13 | `func_8010C93C` |
| 420 | st05 | `func_80128FC8` |
| 420 | st08 | `func_80105F1C` |
| 424 | st05 | `func_80123878` |
| 424 | st08 | `func_8010B0A0` |
| 440 | st05 | `func_8011CC64` |
| 456 | st05 | `func_8012114C` |
| 456 | st08 | `func_80105D54` |
| 464 | st08 | `func_801082F0` |
| 468 | st05 | `func_8010E244` |
| 468 | st08 | `func_80106254` |
| 472 | st08 | `func_80108D18` |
| 472 | st13 | `func_80110E1C` |
| 476 | st09 | `func_801088B0` |
| 500 | st05 | `func_8012D61C` |
| 500 | st08 | `Stg_anim_palette_step` |
| 512 | st09 | `func_80118DC0` |
| 512 | st1e | `func_80102FD8` |
| 536 | st05 | `func_80129ACC` |
| 536 | st08 | `func_8010BECC` |
| 536 | st08 | `func_8010F024` |
| 552 | st04 | `func_80106C5C` |
| 556 | st08 | `func_80108F00` |
| 572 | st05 | `func_8012A16C` |
| 576 | st09 | `func_80109C94` |
| 628 | st13 | `func_80102280` |
| 628 | st13 | `func_80107640` |
| 644 | st05 | `func_8010A9EC` |
| 660 | st13 | `func_80102600` |
| 700 | st13 | `func_80108090` |
| 712 | st05 | `func_80101420` |
| 720 | st05 | `func_801214A0` |
| 744 | st04 | `func_80107264` |
| 772 | st05 | `func_8012478C` |
| 776 | st09 | `func_80104430` |
| 784 | st05 | `func_801188C0` |
| 792 | st05 | `func_8011B0B4` |
| 820 | st13 | `func_80105F14` |
| 836 | st09 | `func_80114A18` |
| 912 | st04 | `func_801061D8` |
| 924 | st09 | `func_801196C0` |
| 928 | st05 | `func_8011D1E0` |
| 928 | st08 | `func_8010C784` |
| 932 | st09 | `func_8011A09C` |
| 932 | st13 | `func_80108B70` |
| 956 | st05 | `func_8011B534` |
| 1080 | st09 | `func_8010A13C` |
| 1152 | st05 | `func_801139EC` |
| 1216 | st09 | `func_801179AC` |
| 1216 | st13 | `func_80105088` |
| 1388 | st05 | `func_80113E6C` |
| 1448 | st05 | `func_8011EFF8` |
| 1720 | st08 | `func_801018CC` |
