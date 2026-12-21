# Lane rules: promotion (decompile, match, promote, FUNCTIONAL, FAKEMATCH, functests, game C)

Read whole, once, before your first edit to game C (`src/` outside `src/pc/`, or `include/`), or at the start when the brief says the
task decompiles, matches or promotes functions (index: `docs/lane-rules-functions.md`; names: `docs/lane-rules-naming.md`). Reviewers
judge a range that promotes or changes game functions by these rulings. `CLAUDE.md` and "Coder rules" still apply. Each rule is tagged
`[ID]`; its reason, date, the functions it was raised for and its full wording are under `### ID` in `docs/lane-rules-history.md` (not
read by tasks; where a line here is unclear, that wording decides). **Before retrying a function, `grep -n FUNC
docs/lane-rules-history.md`**: a ruling may already have decided it (stays FUNCTIONAL, may go MATCHING, demoted).

## The loop

- [P12] Tiers: ASM → FUNCTIONAL (`#ifdef NON_MATCHING`, PC build only, with an equivalence test) → FAKEMATCH (byte-identical C through
  a marked style device, below) → MATCHING (plain C).
- [P15] FUNCTIONAL needs a functest (`src/pc/functest/`) that models the asm's behaviour, not the C's; kill at least one hand mutant;
  the fixture exercises every branch check of the asm and verifies its call order; the report claims only what the test proves. Big
  path stops (over 1,000 B) go FUNCTIONAL first.
- [P16] `.venv/bin/python tools/pc/untested_functional.py --untested` lists FUNCTIONAL functions with no functest (largest first).
- [P17] Time box: 45 min plus the permuter, then FUNCTIONAL or a row in your hard doc (`docs/hard/hard-m7-<task>.md`). Permuter runs go through MJS
  (`tools/permute_farm.py` / `tools/permute_sweep.py`, `docs/mjs.md` "Phase 4 adapters"; MJS places them, no `--where`, no local fallback);
  start several jobs at once (seeds, start forms), each at most 1800 s; give a generous deadline.
- [P11] Big functions: never print a whole asm file, function, `tools/decompile.py` or `tools/diff.py` output; `grep -n`, then at most
  120 lines at a time; keep block notes in `~/.cache/mml-tmp/<task>`.
- [P18] Before each commit: `.venv/bin/python tools/extentlint.py --range BASE HEAD` and `tools/xdeclcheck.py --base BASE --head HEAD`; a
  table-called function or a dispatcher also `tools/tablecheck.py --range BASE HEAD` (`--unit UNIT` for one unit): no `[call in F]` or
  handler line may name a function of your range.
- [P19] Before the report: `tools/formlint.py --range BASE` (apply each `PLAIN MATCHES`; each `NEEDED` site gets a comment with its
  figures), then `extentlint`, `tools/xdeclcheck.py --base BASE --head HEAD`, `tools/tablecheck.py --range BASE HEAD`, `.venv/bin/python tools/devicelint.py --range
  BASE HEAD` (fix a finding your edit introduced or, in a function the brief names, return it to FUNCTIONAL / `INCLUDE_ASM`; a
  `BASELINE` or other inherited finding is reported "inherited, not demoted", [C31]; an allowed flagged site has its reason in a comment),
  `git diff --check BASE HEAD`, `make check`, `make pc-check`, `make hygiene`; each result in the report.
- [P14] A MATCHING promotion's report pastes the `devicelint --range BASE HEAD` and `formlint --range BASE` lines for each promoted
  function (or "no findings"); a finding left open sends the task back.
- [P20] Inherited findings: the baseline (user 2026-11-26 "Baseline them"). The findings the gating lints (formlint, devicelint,
  `fakematch --check` history, extentlint) report on master at one revision are accepted, `config/lint_baseline/`
  (`tools/lint_accepted.py --baseline`). In a range the lints print one as `BASELINE (<id>): ...` and do not count it when every commit
  since that revision that changed the function's body tokens is proved rename-only by `fakematch.body_change` (fakematch history: its
  causal commits are the baseline's plus only those) and `make check` is byte-identical. A finding your edit introduces (a new function,
  a changed body, an unproven rename, an edit later restored) still fails. A later sweep clears the baseline class by class.
- [P20b] Rename-only edits (RENAMEFM-Q1 (a), user 2026-12-19: "Changing variable and function names shouldn't change anything"):
  a commit that only renames identifiers (functions, globals, locals, parameters, fields, types; no type, width, include or expression
  change), with `make check` byte-identical and `make pc-check` green at its revision, may re-key the FAKEMATCH and lint baseline rows
  of the bodies it touches (new baseline revision and body hash) without the per-body rename proof of [P7]/[P20]. The report lists
  those bodies and names the rename commits; the reviewer checks the per-body diff is identifiers only. A retype, an include swap, a
  width change or any expression change keeps the full [P7]/[P20] check (old-type view or edited-body promotion).
- [P20c] Strict renaming only (user 2026-12-19: "I want a strict renaming only policy from here on out. We have already settled the
  code."): naming work changes identifiers and comments only. No retype, struct split or merge, field width or layout change, include
  swap or expression change, even where a plan row asks for one; such items are listed as "Deferred (not naming)" and need the user's go.

## Refused forms checklist [P13]

Each makes the function FUNCTIONAL however well it matches:
- a one-use pointer (typed or raw) that only survives a call, or a sub-record view whose layout is not honest (D7);
- a frame-gap local, unless one named same-file sibling's frame covers the whole gap;
- a global's address held across a call for one read-modify-write, or an address taken early only for a saved register;
- an integer round trip through `PS1_A`/`PS1_P` to flip operand order, a negated index, a dummy read with no reason, a constant parked in
  a local, a narrow copy, a carry temp across a store;
- `do {} while (0)` or another empty block as a reload boundary, unused pad locals, `volatile` for the scheduler;
- a scalar extern for an array object, an index past an inner array bound, a never-assigned local read (UB).

## MATCHING rulings (MATCHING means plain C; the user rules any new case; `docs/compiler.md` section 7)

General:
- [M1] Scheduling devices are not MATCHING: cancelling operations (`x++; x--;`), an empty `do {} while (0)`, unused pad locals, a parked
  constant, a statement order nothing in the logic explains, an early address for a saved register, an overlapping or fake record view
  used only for its address, `volatile` to steer the scheduler, a local only to shape the frame. A never-assigned local read is UB.
  FP5-Q1 (user 2026-12-01), for the `Stg_interactive_object_state` family only (st00, st09, st0e, st13, st14, st1a, st1d): its
  `amount = (...) * 10; ... amount / 10` statement (state 7's message amount) is plain MATCHING; multiply-then-divide stays refused everywhere else.
- [M2] Deleting or rewording a device's comment does not remove the device; FUNCTIONAL goes back to MATCHING only after a device-free code change.
- [M3] Allowed: a defined unused memory read with its reason in a comment; unsized `[]` externs and externs with their real type; a dead
  variable reused as a loop counter (NEEDED comment); a narrow counter when the asm shows the width (evidence in the comment).
- [M39] Refused as earlier: a carry temp across a store, a byte-offset cast read, a two-word copy through `(u32 *)&p`. A stale-jal tail
  entered only from copies gets a FUNCTIONAL body per symbol that stops on PC; PS1 keeps `INCLUDE_ASM` (superseded by [M42] for the
  rows `tools/dualentry.py` lists, as each one's promotion lands).
- [M41] Refused for now: a build-defined symbol inside a function ("func + N") so one C body covers a second entry (dual entry, e.g.
  st13 `func_8010D9F8` = `Stg_chase_player_timed` + 208). Decided: the listed dual-entry rows use [M42]'s `PS1_ENTRY_ALIAS` line; any
  other build-defined symbol inside a function stays refused.
- [M42] Dual entries (user DE-Q1 (a), 2026-12-01; `docs/dualentry-survey.md`). Code entered at a second address that another C
  function's bytes hold gets one line after the C functions it names: `PS1_ENTRY_ALIAS(alias, owner, offset, size, pc)`
  (`include/entryalias.h`). **PS1 address:** `alias` is defined at `owner + offset` (a `FUNC` symbol of its own size, so every `jal`
  and table word resolves to the original address); `owner` is the C function whose bytes hold the alias's first word,
  `0 <= offset < sizeof(owner)`, `offset % 4 == 0`. **Extent:** either (i) **inside**, `offset + size <= sizeof(owner)`; or (ii)
  **shared prefix**, `pc` is `FORWARD(target)`, `target` is the C function that starts at the owner's end in the same file,
  `offset + size == sizeof(owner) + sizeof(target)`, and every owner word from `offset` to its end is a `nop`. **PC body:** `STOP`
  (form (i) only: a stale tail entered on another function's frame; the alias stops through `pc_hook_stale_tail`) or
  `FORWARD(target)` (form (ii) only: the prefix does nothing, so the alias calls `target` with its own arguments; `target` is a
  normal C function, and a table word holding `target`'s address names `target`). The alias has no tier of its own: it counts with
  its owner (form (i)) or its target (form (ii)), whose tiers follow the usual rules. Only addresses `tools/dualentry.py` lists
  (`config/dualentry.us.yaml`) may use it; `make check` fails on an unlisted alias, on an owner, offset, size, target or `nop`
  prefix that breaks the bounds above, or on an alias whose address or size differs from the split's symbol. **Spelling:** the
  line stands in a C file of the matching build, with `alias`, `owner` and `target` plain names and `offset` and `size` plain
  number literals; any other use of the word (an expression such as `(0)`, a line continuation, a wrapper macro, a header) fails
  the lint as `unparsed-alias`, because the lint cannot check what it cannot read (m7-dualentry2fix1). No other `.set`,
  linker-script expression or hand-written `func + N` symbol. Supersedes [M39]'s "FUNCTIONAL body per symbol" and [M41] Q2's
  refusal for the rows it lists.

Pointers (D7 family):
- [M4] Allowed: a named typed pointer to a sub-record used for two or more distinct field accesses, also across a call. A raw `(u8 *)obj
  + K` must first become a typed sub-record. [M13] One field read twice is one use.
- [M12] Allowed: one field access plus one uncast pass to a parameter of that type (two honest uses); a cast at the pass is not covered
  (retype the callee). [M37 Q5] One pass plus one field store counts too.
- [M32] Allowed: a typed sub-record pointer computed once and passed unchanged to at least two calls; [M34] counted as C calls, even
  when cc1 merged them into one `jal`. A single call stays refused.
- [M14] Allowed, on the [M10] limits: a one-use pointer local set once at the top from a global when the asm holds that address in its
  own register, with no call between set and use. [M37 R1] It may hold a typed sub-area or field address of the record parameter (never
  raw `u8 *` + K); the comment cites the early `addiu`.
- [M37 R2] [M38] Allowed narrowly: a pointer of a real member's own declared type (`StgSub *sub = &rec->sub;`), set once at its
  declaration and used once after **exactly one** call, when the asm forms it before the call in a saved register. Two or more calls
  between: FUNCTIONAL, keeping its C (no new functest).
- [M8] Allowed: an array-walking cursor over a typed array when the asm walks it that way.
- [M22] Allowed: two pointer locals into one record when each names a real sub-object the asm addresses through its own register.
- [M23] Allowed narrowly (F552): a table-address local set once in each arm of an if/else (cc1 cross-jumps the loads) held across opaque
  calls to its one use, with a comment; not a pointer set once before an if or a call.
- [M17] Refused: a one-use pointer into a record (`obj + 0x2C`) set in the prologue and read once after a call with no honest sub-record
  type. [M12] A pointer used once, only to survive a call, stays D7.
- [M5] [M20] Refused: the F354 early pointer (a table entry's address taken before an unrelated store, read once after it; devicelint D13).
- [M24] Refused: splitting one masked halfword read into two byte-field tests to reach "two uses". [M25] Refused: a manufactured
  whole-record write through a pointer to an in-scope local to get "a use plus a typed pass".
- [M30] The 11-03 early-load allowance never covers an address kept across a call (a one-use row pointer formed before `rand()`).
- [M33] Refused: `table += 4;` before a call and used after it; a global's address in a saved register for two reads across a call.

Order, temps and constants:
- [M7] Allowed: any order of independent stores to distinct fields with no read or call between; the order is never a device alone.
- [M12] Allowed: reordering field reads when no moved statement reads a field another writes and no call or volatile access lies between.
- [M21] Allowed: a plain load the asm makes before an opaque call stays before it in C (loads only; early address arithmetic stays D7/F354).
- [M26] Refused: a plain read moved above independent stores with no call between.
- [M33] Allowed: a store whose right-hand side is a load, written plainly, when the asm loads first and stores last. [M37 Q1] Also when
  the store is written ahead of independent stores the asm makes first and its load cannot move above them (may-alias).
- [M37 Q2] Allowed narrowly: a named one-use temp for a value read through one base before a store through another base that may alias
  it (or a call result, or a byte field against a global), only when no temp-free order matches; the comment names both bases.
- [M15] Refused: a temp carrying one read across an unrelated store only to put the load first (the carry temp).
- [M10] Allowed: a named constant local (`const`, real name, set once at its declaration, never reassigned) when the asm keeps the
  constant in its own register ahead of a loop; [M26] a loop is required (the [M17] no-loop case was narrowed by it); if `const` breaks
  the match, a comment says what the constant means.
- [M20] Allowed: a named non-const mask local set once (`s32 lock_clear = ~2;`, comment) when the asm reuses its register for several
  masked stores and `const` folds to `andi`.
- [M14] Allowed: reusing a local for a second value once the first is fully used; a neutral honest name.
- [M14] Refused: copying a record through a pair of locals only to steer registers. [M16] Refused: recomputing a loop-invariant value
  inside the loop; [M37 R3] an in-loop scheduling temp.
- [M9] Allowed: a `goto` retry loop when the structured form shapes codegen differently (a comment says why).
- [M41] Allowed: forward `goto`s to shared tails (tests in the original's order and sense, each jumping to one of the moves) when the
  structured condition makes cc1 merge branches the original keeps apart (a comment says why; main `Map_edge_move_nearer`).
- [M15] Allowed: the same statements written in each arm of an if/else instead of one shared copy after it. [M37 Q3] An if/else whose
  arms are the same statement when the asm keeps the test; D12 still refuses arms cc1 could merge or a test it could drop.

Frames:
- [M3] [M11] [M14] Allowed: an unused frame slot only as a slot one sibling's asm frame has at the same offsets (any tier), named in the
  comment; [M31] the sibling is in the same source file; [M26] never another overlay. [M18] Never the union of several siblings.
- [M7] Refused: unused frame locals with no known source; a helper that only shapes codegen.
- [M37 R1] Allowed: a frame built by cc1's 8 B slot for each signed narrow value tested and stored back narrow, from plain C with the
  `lh`/`lb` widths; such a function may be a same-file frame sibling. [M37 R2] Allowed narrowly: a typed named aggregate local where the
  asm stores a live value into a slot nothing reads (a comment cites the store); no pad words.
- [M35] Two files may be merged for same-file frame siblings only without alignment padding at their boundary (measure first).

Calls, prototypes, externs:
- [M7] Allowed: fewer arguments through an empty-paren declaration only when the callee provably never reads the missing ones (named in
  the comment). [M16] Refused: arguments to a function that takes none through an unprototyped declaration.
- [M43] Allowed (user OF3-Q1 (a), 2026-12-02; m7-opusform3): an unused trailing parameter, when (1) the callee's asm never reads
  that argument register, (2) every caller passes a named value of its own C (its parameter or local) that its asm really holds in
  that register at the call, (3) there is one shared prototype, and (4) a short comment at the callee names the asm evidence. The
  reverse of [M7]'s fewer arguments.
- [M11] Prototypes follow the callers' asm (shared prototype, never a private one in an overlay). [M27] Refused: a parameter narrower
  than the callers pass.
- [M6] Refused: a scalar extern for an array object indexed by its address (UB). [M35] `D_80098844` is a scalar `u32` in every unit.
- [M27] Refused: a game variable reached through a `memmap.h` constant instead of its extern (`memmap.h` is for hardware/system).
  FM8-R R3: a named fault address holding no game variable is outside M27; the PC arm traps or logs (user 2026-11-30 FM8-R).
  TG1-Q1 (b) (user 2026-12-03): exception for `src/main/model_jointed_unflagged.c` only, three addresses: `JOINTREC_A_END` and
  `JOINTREC_B_END` (Model_draw_jointed_pools_unflagged), `FOG_FACTOR_TABLE` (Model_draw_jointed_unflagged).
  [M27] exception (FP6S-Q1, user 2026-12-03): the draw timer's last reading `Draw_timer_last` may be reached through the registered
  ps1-split macro `PS1_DRAW_TIMER_LAST()` alone: PS1 arm the word at its fixed address through a `memmap.h` constant, as the original
  addresses it; PC arm the extern `Draw_timer_last[0]`. Any other game variable through a fixed address stays refused.
- [M45] Allowed (user SBSS-Q1 (a), 2026-12-06; m7-sbsscut1): unread file statics that hold an original `.sbss` layout (plain `D_<addr>`
  file statics in address order, each with the comment "no reader in this build; holds the original .sbss layout"); first use main
  `Math_steer_direction` (`docs/hard/hard-m7-sbss857c.md`).
- [M7] Retyping a shared field is struct work: its own commit, kept only if `make check` stays green with no other function changed.

Word stores, pairs and views (no hand cast; the named macro holds the cast on PS1, plain stores on PC):
- [M27] [M37 Q4] Refused: a cast word store over typed fields, or at a real field's own offset chosen for its alias class. [M28]
  Refused: a union at an overlapping offset (StgRec +0x15C) for a word then a halfword (devicelint D14).
- [M30] Allowed: `STG_SET_SCALEZ_COLOUR(rec, z, colour)` (`include/ovl/stgrec.h`) for f15C/f15E; MATCHING +0x15C casts convert to it.
- [M32] [M34] Allowed: `PS1_SET_HALF_PAIR` / `PS1_SET_BYTE_PAIR` (`STG_` aliases): both fields real, same base, adjacent, aligned; a
  negative low half in a signed field is fine if the stored bytes equal the original word; also for class A2. [C5] Also
  `PS1_SET_BYTE_PAIR` over two documented `u8` globals at adjacent addresses with an even first address.
- [M34] Allowed: a named four-field macro for a constant word over 3 or 4 real fields; a named computed-pair macro (classes E,
  C-wide-computed); [M35] a computed-word macro over three real fields. [M32] [M34] Refused: `STG_CLEAR_WORD`, a table-word copy macro.
- [M36] Allowed: `PS1_GET_BYTE_PAIR_HALF(lo, hi)` (one `u16` load on PS1, `lo | hi << 8` on PC) on the pair-macro terms; a compound
  store `STG_SET_BYTE_PAIR_HALF(lo, hi, STG_GET_BYTE_PAIR_HALF(lo, hi) +- K)` (`PS1_` outside the stages) with a functest covering both
  bytes and the carry/borrow; other compound stores stay by hand (devicelint `--classify`).
- [M32] Allowed for the `func_800D935C` family only: one named macro for the three halfword self-stores of `pos.x/y/z` ([M35] also the
  flags byte at +0 for its three named functions); a bare `x = x;` stays refused (D2).
- [M33] Refused: one raw word store of a pointer over two halfword fields (the computed-pair macro is allowed); a local word/halfword
  union for a 16.16 value.
- [M33] [M34] Allowed: a typed view of a record area or tail with honest fields when the function uses at least two of its fields;
  [M34] refused: a one-field word view, a `u16` view over two byte fields, a store into `MATRIX` padding.
  A sub-record typing range runs `tools/subreclint.py --range BASE..TIP` in its MJS job on the TIP build: it checks each new field access's
  signedness/width against the object's opcodes and each new field's two distinct reading functions (`docs/commands/lints.md`).
- [M35] Allowed: a `p != NULL ? p : PS1_P_LOW(StgRec, 0)` guard through one named macro when PS1 codegen is unchanged. Refused until
  per-kind record types: a whole `StgPos` copy to +0x364 through a view; a st19 byte view over a sub-record.
- Field layout facts: [M34] `StgRec` +0x370 is one `u32 f370`. [M35] A byte only ever written by a word clear is a real named field in
  the game's own record (`StgRec` +0x70..+0x77 bytes, `f74` `u8`); `StgRec` +0x36E and [M36] +0x36A are two byte fields; [M36] the
  m7-padstudy1 H1 majority-layout fields; `SVECTOR.pad` is a real field; `Stage_downtown_setup_request` and `Stage_city_hall_setup_request` are two `u8` objects.

Shifts, asm and compiler settings:
- [M7] Allowed: a scaled table value `table[i] * K >> S`; `PS1_SLLV(x, n)`; [M9] `PS1_SRAV(x, n)` (`include/ps1ops.h`).
- [M44] Allowed (user F090-Q1 (b), 2026-12-03; m7-mojicmd1fix1): a byte value tested for zero through a left shift to the top byte
  (`(u32)x << 24`) when the target shows `lbu` + `sll 24` with no `sra`; the comment cites the asm.
- [M29] Allowed only for main `func_80017820` and `func_80017860`: a named PS1 asm macro in `include/ps1ops.h` (inline asm under
  `!VERSION_PC && !PERMUTER && !M2CTX`, native C on PC); inline asm stays forbidden elsewhere (TAIL-Q2's extension to
  `Stack_switch_high`/`Stack_restore_high` is withdrawn: TAIL-Q2b, user 2026-12-15). [M38] `PS1_BREAK(1, 0)` for
  `func_80011C90`'s `break 1,0`.
- FM8-R R4, "hand-written assembly" tier (TAIL-Q2 (a) and TAIL-Q2b, user 2026-12-15; R4 of FM8-R, user 2026-11-30, restored):
  the game_80017618 block (0x80017618-0x8001785C) is hand-written assembly. Its nine functions, Stack_switch_high,
  Stack_restore_high, Memory_copy_blocks16, func_800176DC, Cd_flush_marked_image_pages, Memory_range_zero, Memory_range_clear,
  Memory_range_is_clear (its m7-hasm1 MATCH was refused by devicelint D4 and went back, so no MATCHING exception) and
  Memory_clear_mask_bits, form their own tier: the PS1 build keeps the original instructions (`INCLUDE_ASM` in the `#else`, as
  now), the PC C under `#ifdef NON_MATCHING` and the functests stay. Outside every promotion pool and trial (functriage,
  fnlcensus); `make progress` counts them on their own `handasm` line, not as FUNCTIONAL. The list is `tools/handasm.py`.
  TAILPLAN-Q2c (user 2026-12-17; m7-hasmtier2) adds main `Stack_switch_scratchpad` and `Stack_restore_scratchpad`
  (game_800155A4, census F004/F005, class SP): they save and load `$sp` to and from a fixed address with no compiler frame, which no
  C compiler writes from a constant. Same tier and form, no attempt, no inline-asm macro: eleven functions in all.
- [M8] [M13] [M19] [M36] [M37] [M38] Per-function or per-symbol compiler settings (gate D1: `-fno-schedule-insns`, no gcse,
  `absolute_externs`, `extern volatile`) only for the functions named there, measure first, kept only on an exact MATCH with `make
  check` green and no neighbour changed; report the figures.
- BOOTG-Q1 (a) (user 2026-12-15) reverses F-Q1 (2026-11-28) only for `Boot_start_title_task` in `src/main/game.c`.
  Allow `absolute_externs` for `Title_task_rec` with `PS1_SET_BYTE_QUAD` and the two TaskRec field stores at +4 and +8.
  No first-word cast, word array or alias externs. Require a linked MATCH and green `make check` at promotion,
  a 12-byte PC TaskRec, the `main_task_controls.c` functest and `make pc-san-test`.

## FAKEMATCH and pads

- [P1] A FUNCTIONAL body that already builds byte-identical through a refused style-only device may leave its wrapper, body unchanged,
  with `/* FAKEMATCH(<class>): <device, and the date of the ruling that refused it> */` directly above the definition. It keeps its
  registered functest; no naming pass needed; `make check` green (a near-match stays FUNCTIONAL). An edited body (only allowed classes)
  uses `/* FAKEMATCH(<class>, edited body): ... */` and the report records a linked `tools/diff.py` MATCH and a green `make check`.
- [P2] A post-promotion edit may swap PC-side macros when `tools/fakematch.py --check --range` proves identical PS1-preprocessed tokens.
  It may insert standalone `PS1_RESIDUE(lvalue);` statements in a FAKEMATCH or MATCHING body when a normal PS1 link proves
  the function bytes identical to the editing commit's actual parent and all other body tokens are preserved (user 2026-11-28 H-Q1).
  Macro expansion swaps (DE2ACC-Q1 (a), user 2026-12-07): after the promotion an expression may be replaced by a macro call when
  `tools/fakematch.py --check --range` proves identical PS1 and PC preprocessed function tokens (one outer parenthesis pair allowed
  at an argument or right-hand-side position); the body's lint baseline entries stand.
- [P3] Allowed classes (`tools/fakematch.py`): `D7`, `countdown-row`, `frame-pad`, `reload-block`, `carry-temp`, `parked-const`, `F354`,
  `addr-across-call`, `volatile`, `F1` (one-statement `do { S; } while (0);`), `D12` (F2 duplicate arms), `ps1-varargs`, `ps1-split`, `narrow-latch`, `symbol-view` (FP7-Q1, below).
  The 2026-11-29 RB1 ruling admits an s8/u8 register-only latch holding only 0 or 1, with no byte loads or stores in the asm.
  Its retained functest must exercise transitions that set, inherit and clear it. P-Q1 (user 2026-11-29 09:4x) also admits a
  register-only narrow local copy whose source value provably fits its type. The asm must never load or store the local itself at
  its narrow width. The retained functest covers the source extremes and both signs for signed copies. F1
  and F2 need their marker and stay out of plain MATCHING. `ps1-varargs`: `(char *)&format + 4` for main `Debug_text_append` on PS1,
  `va_start`/`va_arg` on PC.
  `param-copy` (user 2026-12-03 OF5-Q1 (b)): full-width local copies of parameters, declared first, each taking its parameter's value
  unchanged at the parameter's own width and used only in place of the parameter, whose sole codegen effect is the prologue's
  parameter save order; narrow or changed-value copies stay refused under [M14].
  `column-view` (user 2026-12-08 F091-Q1 (b)): row views (`u8 [][4]` externs) that start inside one table at the original's own
  relocation targets, read for that table's columns: main `Moji_build_window_prims` alone (gradient columns 1 and 2 through
  `Moji_window_gradients_col1` / `Moji_window_gradients_col2` inside `Moji_window_gradients`; `tools/fakematch.py` `SCOPED`), functest kept; it accepts no devicelint
  rule. Everywhere else [M1]'s overlapping view stays a device.
  `self-assign` (user 2026-12-13 RULES-Q1 (a), a SCOPED class): the rotation copied onto itself after the last call
  (`((StgMove *)rec)->rot = ((StgMove *)rec)->rot;`), which keeps the record in s0: the `Stg_launch_from_third_point` family
  alone (st0a, st0c, st10, st11; `tools/fakematch.py` `SCOPED`; it accepts devicelint D2), functest kept. Everywhere else a
  self-assignment stays refused ([M1], [M32], D2).
  `split-sign-extend` (user 2026-12-14 HARDHAND1-Q1 (a)) allows two shift statements per 16-bit sign extension on s32 locals and the in-loop s16 copy of `player->pos2.x` only in `St05_test_gate_crossed` in `src/ovl/st05/trial_opening.c`, with its functest kept.
- [P4] `ps1-split`: the access-width UB forms (`cast-read`, `wide-store`, `f15C-union`, `incompatible-view`, `matrix-padding`,
  `partial-field-store`) and `unset-local` go FAKEMATCH only through a **named split macro** registered in a `ps1-split macros: NAME,
  ...` comment in the record's header or `include/ps1ops.h`, defined twice: PS1 arm (also PERMUTER, M2CTX) the exact access (or the
  left-out store), PC arm defined field accesses (or the functest's value); its comment names the ruling; one macro per access shape,
  reused; function-like, no aliases, no call of another registered macro, arms that differ. Marker `/* FAKEMATCH(ps1-split[, ...],
  edited body): ... */`, functest kept. The body holds no hand cast, no D14/D16/`cast-read` site and no local, member or element read
  before it is set, and uses at least one such macro (devicelint D17, `tools/fakematch.py --check`). Reuse the macros in
  `include/ps1ops.h` (and `PS1_RESIDUE` for an unset local) before adding one. Typed sub-record views are left to the view rulings.
- [P5] Never FAKEMATCH, stay FUNCTIONAL: any of those UB forms written by hand; `scalar-extern`, `bound-overrun`, `overlap`,
  `unprototyped-args`, `narrow-param`, `incompatible-call` (one exception: MC-Q2, below), and device-unruled codegen-only tricks.
- FM8-R R1: asm-label alias extern views remain refused under P5/M27; the refusal as FAKEMATCH and MATCHING stands (user 2026-11-30 FM8-R). Pool_flush_pending_frees, Camera_build_orbit_matrix and Actor_test_pool_room are PS1-exact since m7-ps1exact6: ZERODIFF-Q1 (b) (user 2026-12-17) admits the alias in a `PS1EXACT` arm only ([P21]); their PC arm keeps the FUNCTIONAL C.
- FP8-Q1 (user FP8-Q1, 2026-12-02): `PS1_COPY_OVERLAP(dst, src)` (`include/ps1ops.h`, in its `ps1-split macros:` list) is the one
  registered overlap-safe copy: PS1 arm the plain struct assignment `*(dst) = *(src)` the original compiles, PC arm `memmove`
  (through `include/psyq/libc.h`, C4), objects of at most eight bytes. Admitted for the two 8-byte point copies of main
  `func_80049C54` (`game_800485E4.c`), whose functest passes overlapping scratchpad addresses; that function stays FUNCTIONAL
  unless it is byte-identical with no other device. [P5]'s `overlap` stays refused by hand and everywhere else.
- MC-Q1 (user 2026-12-04): `PS1_COPY_OVERLAP` is admitted also for the 8-byte point copy to scratchpad 0xC0 of main `func_80048EA4`,
  `Map_probe_ceiling`, `Map_wall_probe` and `Map_probe_trigger_part` (`game_800485E4.c`), whose functests pass the overlapping 0xBC.
  A byte-identical body is FAKEMATCH(ps1-split, edited body), functest kept; otherwise it stays FUNCTIONAL. `tools/fakematch.py`
  (`SCOPED_SPLIT`) holds the macro to these four and `func_80049C54`.
  F069-Q1 (a) (user 2026-12-07 11:5x): the same copy of `Map_ground_height` too, landed as FAKEMATCH(ps1-split, F1, edited body)
  (F1: the fourth box store in a one-statement `do { } while (0)`; m7-f069fm1); `SCOPED_SPLIT` lists it with the five above.
- F066-Q1 (a) (user 2026-12-05 20:4x): `PS1_COPY_OVERLAP` is admitted also for the two child-position copies of main
  `Effect_scale_start` (`game_80047318.c`); `SCOPED_SPLIT` names it. Its matrix reset goes through `PS1_SET_BYTES_MATRIX(p, w0,
  ..., w7)` (`include/ps1ops.h`, the same ruling: PS1 arm eight word stores at the byte pointer, PC arm the MATRIX members). The
  function stays FUNCTIONAL (m7-f066fm1): its other byte-offset casts are outside [P4] (F066FM-Q1).
- MC-Q2 (user 2026-12-04): class `incompatible-call`, opened for ONE call: main `Map_trigger_lookup`'s box test, which the
  original calls with the box alone while a1 still holds the probe copy's scratchpad address. It is written
  `PS1_CALL_STALE_ARG(Fn1, Fn2, v, a0, a1)` (`include/ps1ops.h`, in its `ps1-split macros:` list): PS1 arm the call through the
  one-parameter type `Fn1` with `a0`, PC arm the call through the table's real type `Fn2` with `a0` and `a1`. Marker
  `/* FAKEMATCH(incompatible-call, edited body): ... */`; the functest proves the PC arm's address (its spy row). `tools/fakematch.py`
  holds the class to that function (`SCOPED`), the macro to it (`SCOPED_SPLIT`) and the body to one use (`ONE_CALL`); everywhere else
  [P5]'s `incompatible-call` stays refused.
- PROMO-F138-Q1 (a) (user 2026-12-12): the mirror of MC-Q2, opened for ONE call too: st02 `Stg_init_sequence_actor_cd`'s call of
  `func_8002F9C4`, which the original makes with a2 = 0 the callee never reads, is written `PS1_CALL_EXTRA_ARG(FnWide, v, a0, a1,
  extra, pc_call)` (`include/ps1ops.h`): PS1 arm the call through `FnWide` with the extra argument last, PC arm `extra` discarded and
  the caller's compatible call `pc_call`; marker `FAKEMATCH(incompatible-call, edited body)`, functest kept; `tools/fakematch.py`
  scopes it as MC-Q2's (`SCOPED`, `SCOPED_SPLIT`, `ONE_CALL` per function).
- FP7FIX-Q1 (user 2026-12-03, option (a)): `PS1_CALL_MATRIX_WORDS(fn, arg, w0, ..., w7)` (`include/ps1ops.h`, in its `ps1-split
  macros:` list) is the one registered form for a call that hands a library routine a MATRIX the record declares as eight adjacent
  words (the "incompatible-view" form at a call): PS1 arm the call with the first word's address as the MATRIX pointer, PC arm a
  MATRIX object filled from the eight words, the call on it and the eight words stored back (typed helpers beside the MATRIX
  layout, `include/psyq/libgte.h`). The caller proves the eight offsets (STATIC_ASSERTs). Admitted for main `Stage_fade_step`
  (`game_80043F34.c`), with its three diagonal halfword stores through `PS1_SET_WORD_HALF`; `StgInitRec` keeps
  its eight words (the retype was option (b), not chosen) and `StgFx_init_effect` is not changed. A hand `(MATRIX *)` cast of a
  word field or of a byte offset stays refused. The ruling covers these two access forms, not the handler's interface: the
  function is FUNCTIONAL (m7-fp7fixa1fix1, 2026-12-04; FAKEMATCH(ps1-split) in m7-fp7fixa1's range only). Its dispatcher calls it
  through `ObjFn`, `void(u8 *)`, so it takes `u8 *rec`; a ps1-split body may not hold the conversion of that parameter to the
  record (a hand cast, D17), and a `StgInitRec *` parameter is [P5]'s `incompatible-call`. Its guarded body keeps both macros.
- FP7-Q1 (user 2026-12-02, option (b)): `symbol-view`. One word that the unit also names by its own symbol is reached through the
  typed view of the neighbouring real symbol whose object holds it (`D_800C1C24[0].round` for the round counter `D_800C1C30`),
  where cc1 gives the original's code only from the neighbour's address. Conditions: (i) both are real symbols of the unit's
  link, each at its own address (a symbol row or a default `D_` address name; a second declaration of one symbol bound by an asm
  label is FM8-R R1's case and stays refused); (ii) the view is the neighbouring object's real layout: its declared record or
  array type, no cast, an access that lands on the word's address with the word's own declared type, and a comment at the
  view's declaration that says where the layout is attested (the functions that use its other members). The tool reads the
  type from the two declarations and their typedef chains, down to the C keywords: the same size and the same sign, however
  each is spelled (`unsigned int` against `s32` is refused, also through a typedef), and a type it cannot resolve that way
  is refused (a name with no one typedef in reach, a macro name, plain `char`, whose sign is the compiler's flag). A macro
  name is any name that the C file or a file under `include/` defines with `#define`, wherever it stands and however the
  directive is written (the tool's one directive reader takes the lines and the white space the preprocessor takes: a form
  feed, a vertical tab or a NUL before `#`, after it or after `define`, CR line ends, a splice, a comment): a chain is refused
  when the declared type, a typedef on its way down or a keyword at its end is one, and every chain when a word of a
  declaration (`extern`, `const`, `typedef`, `struct`, an integer keyword) is one. A marker is refused as well when one of
  its own names is a macro name: the word's symbol, the view's symbol or a member of the access (the compiler would read
  the macro's replacement, a cast or another object, behind the plain spelling). It reads
  the citation in the marked function's file: a comment directly above the view's declaration, or above the definition of
  its record type, that names at least one function of the unit other than the marked one (defined in the file, a
  `type:func` symbol row of the unit's scope, or a default `func_` name). It refuses a missing citation; whether the cited
  functions do attest the layout is the reviewer's to judge; (iii) inside the
  function the word is reached only through that view; (iv) the marker names both symbols: `/* FAKEMATCH(symbol-view):
  D_800C1C30 reached as D_800C1C24[0].round (ruling FP7-Q1 2026-12-02) */` (`read as` when the function only reads it). The
  functest is kept. The class accepts no devicelint rule (D8 passes the admitted form, so a D8 finding in a marked function is
  another device) and never stands with an excluded form ([P5]). `tools/fakematch.py --check` holds each marker to (i)-(iv).
  One exception to (iii), for the ruling's other function alone: main `Map_draw_tiles` (`game_800203A8.c`) reads the yaw
  `Camera_view_yaw` three times by its own symbol and once as `Camera_view_angles[1]`, because the original forms that address twice in one
  block and only two expressions for the one halfword give it (all four reads through the view grow the frame by 8 bytes). Its
  marker says so, `Camera_view_yaw read as Camera_view_angles[1] beside its own symbol`; on any other function the mix, or those words, is
  a finding (`SYMBOL_VIEW_BESIDE` in the tool), and a second function needs its own ruling.
- [P6] Lints: devicelint accepts in a marked function only its classes' rules (D17 flags an excluded or unknown class); formlint still
  runs; `tools/fakematch.py --check` checks markers and functests (`--check --range BASE`, and `make hygiene`); the body comparison runs
  in range mode only, and there only on the marked functions the range adds or changes (m7-fmrange1: a docs or tools range has
  no body findings; `--all-bodies` judges every marked function).
  Range mode also reports each commit that changes an already-promoted function's marker and body together. A reviewed event can
  have one exact `config/lint_accepted.yaml` entry with `tool: "fakematch"`, `rule: "fakematch marker-body"`, `file`, `function`,
  `text` (the entire finding after `file: `), and the full 40-digit event `commit`, plus `id`, the exact `review` verdict path and
  orchestrator `ruling`. This event key uses neither `body_sha256` nor `commits`; print it with
  `.venv/bin/python tools/lint_accepted.py --marker-body-key FILE FUNC [REV]` (REV is the event commit, default HEAD; exit 2 if no
  such event). The finding prints as `ACCEPTED (<id>): ...` and is not counted only when every key matches. A different commit,
  file, function or text counts again. An event entry never accepts a separate body-history finding. A malformed entry is a load
  error (exit 2). Historical events need their own review and ruling before any entry is added.
- [P7] A post-promotion edit may follow a member rename in a shared header or of a struct, union or typedef declared at file scope in
  the unit's own source file (user 2026-11-29 09:4x), in the same range (also `[0]` → scalar at the same offset and
  width), every use updated, PS1 bytes unchanged. For a unit-local rename, the old and new names must be unique to that record
  in the whole preprocessed unit, headers included. `tools/fakematch.py` proves it (rename-only proof: struct/union member renames only,
  identifier pairs, every use a member declarator, a `.x`/`->x` access or an offset assert's member and label, under both preprocessors;
  one map per struct or union when the access's record can be told; header-only commits before the rename are steps of their own when
  the renamed records stay the same but for split declaration lists); a refused rename goes in its own commits.
  A later `[sym]` commit may also rename a FAKEMATCH body's own non-default locals and parameters (FMLOC-Q1 (a), user 2026-12-07): consistent
  and one-to-one over the whole function, declared at the same token positions before and after, the new name no keyword, base type,
  default name or file-scope symbol/macro/type of the unit's scope; globals, fields, types and callees keep ruling 18 and [P7];
  `tools/fakematch.py --check` proves it (the PS1 and PC preprocessed definitions follow the map at every token, macro-expanded
  references included; a unit that does not preprocess refuses it, m7-fmloc1fix1) and `make check` is green at that commit.
- [P8] `make progress` counts the tier apart and credits it in the %.

## PS1-exact

- [P21] PS1-exact (user TAIL-Q1 (a), 2026-12-15; reverses FC-Q1 for this tier only; FAKEMATCH and MATCHING rules unchanged): a
  FUNCTIONAL function whose byte-identical C was refused ([P5] UB forms, an M-rule) keeps its clean FUNCTIONAL C unchanged under
  `#ifdef NON_MATCHING` and gets the exact C in the `#else` arm instead of `INCLUDE_ASM`. Directly above the exact definition one
  line names the refused rule: `/* PS1EXACT(<rule>): <what the exact form does> */` (e.g. `PS1EXACT(P5 bound-overrun)`). The
  functest stays. The exact arm is compiled only for the PS1 (the PC build defines `NON_MATCHING`), so in the two-arm form the
  exact form never reaches the PC build. Single-body form (user TAIL-Q1b (a), 2026-12-15 23:39): where the two arms are the same
  C text, i.e. the PC build already compiles that exact text as the FUNCTIONAL C, the function is one unconditional body with the
  marker directly above it, not a duplicated arm; the PC build then compiles the marked text, exactly as it did before, and the
  functest covers it. Keep two arms wherever the exact form is unsafe natively (e.g. a table overrun: Player_step_request).
  `tools/progress.py` counts the tier apart (done for the PS1 bytes); `tools/fakematch.py --check` refuses the marker anywhere
  but these two places; devicelint treats the marked arm or body as PS1-exact. The tier began as a pilot of 5 functions (m7-ps1exact1) and
  was rolled out by three user rulings: ZERODIFF-Q1 (a) (2026-12-16: the zero-difference rows, m7-ps1exact2 and m7-ps1exact3;
  TAILCENSUS-Q1 (B), the same day: m7-ps1exact4), TAILPLAN-Q2b (2026-12-17: m7-ps1exact5) and ZERODIFF-Q1 (b) answered (a)
  (2026-12-17: the 29 rows with a refused exact form, m7-ps1exact6, m7-ps1exact7 and m7-ps1exact8). It holds 54 functions at
  the close of the FUNCTIONAL tail (m7-tailclose1, `docs/hard/tail-final.md`). A function joins it only under a user ruling
  that names its row or its class; an exact form that needs more than C in the PS1 arm (a `config/compilers.yaml` change such
  as `absolute_externs`, a linker script change, `INCLUDE_ASM`) is outside the tier.
- [P9] A declared pad byte or halfword in a game record becomes a named field where a word clear or store proves its lane; untouched
  lanes stay padding.
- [P10] Allowed in MATCHING: a local aggregate passed by address to a callee that copies it as a block, with one member never written,
  only when nothing ever reads that member's value (C or asm); a comment at the site names the callee, the copy and why.
