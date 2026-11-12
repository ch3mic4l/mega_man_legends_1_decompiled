# Lane rules (the short sheet every coder and reviewer session reads)

This sheet replaces reading `docs/team.md` and `docs/compiler.md` whole (user 2026-10-24: lower token use). `CLAUDE.md` is always loaded and still
applies. Open the long docs only for the one section you need, and search them (`grep -n`) instead of reading them: `docs/naming.md` (450 KB),
`docs/commands.md` (175 KB) and `docs/claims.md` (137 KB) are far too big to read.

## Coder rules

**Your task.** The prompt names the brief, the report path (absolute, under `/home/chris/MML1/.team/`) and your queue task id. Work only in the
worktree and branch the brief names. Never touch `master`, never push. Commit as `CLAUDE.md` says ("Commits"), with `make check` green before
every commit. Use only the `servbot` verbs on your own task that the prompt lists. Never add, cancel or reprioritise tasks.

**Start.** `git merge --no-ff master` (`make check` green). That merge commit is your range base, unless the brief says otherwise. Fixes a review
asks for come as an addendum at the end of your brief. Do them first. Never reset, amend or rebase commits that are parked, in review or merged.

**Merge conflicts with master.** Resolve the routine ones yourself (user 2026-10-30); don't stop BLOCKED for them:
- `docs/claims.md`, `docs/naming.md` and other row lists: keep **both** sides' rows.
- `docs/naming.md` holds the rules and the `## Names` table only; a per-task naming section (`## m7-<task> r<N>`) goes at the end of
  **`docs/naming-log.md`** (split 2026-11-03: a committed file must stay under 512 KiB).
  - `docs/claims.md` is one table: one line per row, exactly 3 cells (lane | scope | state), no blank or other line among the rows. Write an
    honest current state; the orchestrator writes the final state at merge. `python3 tools/claimslint.py` must pass (`make hygiene` and the
    pre-commit hook run it).
- A file your lane's range did not change: take master's version (`git checkout --theirs PATH`).
- The same lines on both sides in a different order (e.g. `src/pc/functest/wraps.c`): keep master's order and **one** copy of each line.
Then `make check` and `make pc-check` on the merged tree before the merge commit. List each resolution in your report. Stop BLOCKED only
when a function your lane's own range changed conflicts with master, and name the function and the master commit.

**Skip rule: sections, not files (user 2026-11-11; replaces the file-level rule in briefs).** You may edit a file that master or another open
branch also changed. After each function's commit, run `.venv/bin/python tools/branchclash.py` (it test-merges your branch with master
and every other open lane branch, touching no working tree). If it prints `branchclash: CONFLICT <file> with <branch>` for a game-code file
(`src/`, `include/`, not the functest registry), `git revert` your commit(s) for that function (never reset), skip the function and name the
file and branch in your report. Conflicts it lists as "not counted" (docs, registries, config lists) are fine: the orchestrator keeps both
sides at merge time. Put the last `branchclash:` line in your report. A brief that still says "skip a function whose file another branch
changed" means this rule.

**Per function** (the loop in `CLAUDE.md`). Tiers: ASM → FUNCTIONAL (`#ifdef NON_MATCHING`, PC build only, with an equivalence test) → MATCHING
(plain C).
- **Refused forms checklist (read this first; GPT Sol lanes and swarm workers especially).** Reviews keep finding these in
  promotions. Each one makes the function FUNCTIONAL, however well it matches (full rulings below):
  - a one-use pointer (typed or raw) that only survives a call, or a sub-record view whose layout is not honest (D7, 10-26 and 11-02);
  - a frame-gap local, unless one named sibling function's frame covers the gap. Not a union of several siblings, and not a function
    picked only for its frame (11-02, 11-03);
  - a global's address held across a call for one read-modify-write, or an address taken early only for a saved register (11-02, 11-03);
  - an integer round trip through `PS1_A`/`PS1_P` to flip operand order (that is not C1), a negated index, a dummy read with no reason,
    a constant parked in a local, a narrow copy, or a carry temp across a store (11-01, 11-02);
  - `do {} while (0)` or another empty block used as a reload boundary, unused pad locals, `volatile` for the scheduler (11-03);
  - a scalar extern for an array object, an index past an inner array bound, a never-assigned local read (UB; 10-28, 11-01).
  - **Lint evidence before review:** a MATCHING promotion's report pastes the `devicelint --range BASE HEAD` and `formlint --range BASE`
    output lines for each promoted function (or "no findings"). The orchestrator re-runs both before queuing the review, and a finding
    left open sends the task back. Reviews always go to a model from another provider than the coder's (user 2026-11-03).
- **MATCHING means plain C.** The rulings (`docs/compiler.md` section 7; the user rules any new case):
  - Not MATCHING: scheduling devices. That means operations that cancel (`x++; x--;`), an empty `do {} while (0)`, unused pad locals, a constant
    parked in a local, a statement order nothing in the logic explains, an address taken early only to get a saved register, an overlapping or
    fake record view used only for its address, `volatile` only to steer the scheduler, and a local only to shape the stack frame. A read of a
    never-assigned local is UB, so it is FUNCTIONAL.
  - Deleting or rewording a comment that names a device does not remove the device (`devicelint` D10 only sees the comment). A FUNCTIONAL
    function goes back to MATCHING only when its code changed to a device-free form (repromote1/2 reviews, 2026-10-26).
  - Allowed: a defined but unused memory read, with its reason in a comment; unsized `[]` externs, and externs with their real type; a dead
    variable reused as a loop counter (NEEDED comment); a narrow counter when the asm shows the width (sign-extension pairs), with that evidence
    in the comment; an unused frame slot that sibling functions' frames share (a dead local in the original source), with the siblings named in
    the comment (a pad local only one function has is still a device).
  - A named, typed pointer to a sub-record used for two or more field accesses (`StgSub *sub = &obj->sub; ... call(); sub->x = ...`), also
    across a call (user 2026-10-26, D7 study). A raw `(u8 *)obj + K` pointer must first become a typed sub-record; a pointer used once, only
    to survive a call, is still the D7 device.
  - Not allowed: a global table's entry taken into a pointer local before an unrelated store and dereferenced once after it
    (`extra = &D_x[D_y[0]]; *(u32 *)SCRATCHPAD(0x48) = off; ... = *extra;`, the F354 early pointer, refused 2026-11-03; st0a and st17
    `Stg_entry_setup` are FUNCTIONAL). devicelint D13 flags it.
  - Not allowed: a scalar extern for an array object indexed by its address (`extern s32 D_x; ... (&D_x)[i]`) is UB, so the function stays
    FUNCTIONAL if only that form matches (user 2026-10-28, `func_80031AA4`).
  - User 2026-11-01 (stagesingle1/4 r1 questions):
    - Allowed: any order of independent stores to distinct fields with no read or call between them. The order alone is never a device
      (it reverses the m7-farmhits20 ruling on `func_8012AD08`); the "statement order" device above covers orders that move reads or calls.
    - Allowed: a call with fewer arguments than the callee's parameters through an empty-paren (unprototyped) declaration, only when the
      callee provably never reads the missing parameters (name them in the comment; st0e `func_80102104` calling `func_801021D4`).
    - Allowed: a scaled table value `table[i] * K >> S` with a constant amplitude (st1a `func_8011BA74`, `func_80119B18`).
    - Allowed: `PS1_SLLV(x, n)` (`include/ps1ops.h`) for a shift whose count comes from data: `x << n` on the PS1, `x << (n & 31)` on the PC.
    - Not allowed: an index past an inner array bound (`[][7]` overrun, UB); unused frame locals with no known source (`func_80122268`);
      a helper that only exists to shape codegen (`Stg_flags_clear`).
    - Retyping a shared field (for example `PL_WORK.f00` / `StgRec.f00` to `s8`) is struct work: its own commit, kept only if `make check`
      stays green with no other function changed.
  - User 2026-11-01 (stagesingle1 r2 questions):
    - Allowed: an array-walking pointer cursor (`p = arr; ... p++`) over a typed array, when the asm walks it that way (D7 ruling;
      st08 `func_80105D54`, `func_8010BECC`).
    - Per-function `-fno-schedule-insns` for st05 `func_80125F34` is approved measure-first: keep it only if it gains (D1 amendment).
  - User 2026-11-01 (stagesingle4 r3 questions):
    - Allowed: `PS1_SRAV(x, n)` (`include/ps1ops.h`), the right-shift twin of `PS1_SLLV`: `x >> n` on the PS1, `x >> (n & 31)` on the PC
      (st0e `func_8010E8A0`).
    - Allowed: a `goto` retry loop in place of a structured loop when the structured form shapes codegen differently (st1a `func_8011CB80`);
      valid C, no UB. A short comment says why the loop is a `goto`.
  - User 2026-11-01 (stagesingle2 r3 question):
    - Allowed, with limits: a named constant local (`s32 step = 0x40;`) when the asm keeps that constant in its own register ahead of
      the loop. The local has a real name, is set once at its declaration, is never reassigned, and stands where the asm uses that
      register. Declare it `const` (devicelint D4 accepts that); if `const` breaks the match, a short comment says what the
      constant means. Any other parked constant stays a device. Raised for st0b `func_80105118`, `func_801045F8`, st0a `func_8010BECC`,
      `func_80111680`.
  - User 2026-11-01 (stagesingle2 r1/r2 questions; the orchestrator's recommendations, user-approved):
    - Frame gaps: no known per-function compiler setting adds unused frame space, so an unused frame area stays under the rule above. It is
      allowed only as a slot that sibling functions' frames share at the same offsets (siblings named in the comment); a gap only one
      function has stays FUNCTIONAL. Raised for st12 `func_801019EC` (0x10 unused at sp+0x10..0x1F) and st0b `func_80112D10` (0x28 against 0x18).
    - Prototypes follow the callers' asm: when every caller passes an argument the same way (`lbu` with no sign extension) and the callee
      matches either way, the shared prototype takes that type. `func_8005D844`'s third parameter is now `u8` in main and in both
      callers' declarations (st0b `func_80116728`, st17 `func_80115C24`). Overlays keep the shared prototype, never a private one.
  - User 2026-11-02 (stagesingle1 r4 questions; the orchestrator's recommendations, user-approved):
    - Allowed: a named typed pointer (sub-record or whole record) used for one field access plus one pass as an argument to a callee whose
      parameter has that type: two honest uses. A cast at the pass means the types disagree, so it is not covered: retype the callee's
      parameter (prototypes follow the callers) or keep the old form. Raised for st08 `func_80105D54` (`StgSubHit`), st05 `func_80101420`.
    - Allowed: reordering statements that read fields (field order), when no moved statement reads a field another moved statement writes
      and no call or volatile access lies between them, so the order cannot be observed. Raised for st05 `func_8011B0B4` case 5.
    - Unchanged (orchestrator, existing rule): a pointer used once, only to survive a call, stays the D7 device (st03 `func_8010AA28`,
      `func_8010AB8C`).
  - User 2026-11-02 (leftover1 r1 questions): a typed pointer that reads one field twice is one use, not two: the 2+ field-accesses rule
    counts distinct fields (or one field plus one typed pass); shl_0d `func_800D8988` stays FUNCTIONAL. Logo `func_80011940`: a per-function
    compiler setting (no gcse / `-fno-cse-follow-jumps` or similar) may be measured; keep it only on an exact MATCH with `make check` green
    and no other logo function changed (D1 amendment, measure first).
  - User 2026-11-02 (mainrule1 r1 questions; the orchestrator's recommendations, user-approved):
    - Allowed: reusing a local for a second value when the first value is fully used before the reassignment (no read of the old value
      after it). The local gets a neutral honest name. Raised for main `func_8002CB18` (+6, then +8).
    - Allowed, under the named-constant-local limits above: a one-use pointer local set once at the top from a global when the asm holds
      that address in its own register from there, with no call between the set and the use; a real name, never reassigned. A pointer that
      survives a call stays the D7 device. Raised for main `func_800664BC` (`D_800C3558`, used at `[0x15]`).
    - Frame gaps: a sibling counts by its original asm, whatever its tier; the slot must sit at the same offsets in the sibling's asm frame,
      and the comment names the sibling. Raised for main `func_8002786C` (sibling `func_800534E0`, FUNCTIONAL).
    - Refused: copying a record through a pair of locals (two loads into two locals, then two stores) only to steer registers; main
      `func_8002DD1C` stays FUNCTIONAL (devsweep2 local-pair copy).
  - User 2026-11-02 (stagerule1 r1 questions; the orchestrator's recommendations, user-approved):
    - Allowed: the same statements written in each arm of an if/else (each arm complete, constants per arm, for example
      `fAC = 9; anim(9);` / `fAC = 0xB; anim(0xB);`, or the same reset store in both arms) instead of one shared copy after the branch:
      plain C with the same behaviour. Raised for st14 `func_8010AF40` (sibling st09 `func_8010CDEC`).
    - Refused: a temp that carries one read across an unrelated store only to put the load first (`last = tbl[i]; b[8]++; b[0x15] = last;`).
      It is the statement-order device; st03 `func_80113DB8` stays FUNCTIONAL and its sibling st13 `func_8011465C` is demoted.
    - Unchanged (orchestrator, existing rules): independent field-read reorder covers st0b F855 (f20/f34); an if / else-if on `StgSubTail`
      f1A is plain C (F62); the scalar extern for `D_80098844` stays refused, so st09 `func_801088B0` is demoted (10-28 rule); a sibling
      that reads one field twice through a pointer is one use, so st13 `func_8010405C` is demoted (F534).
  - User 2026-11-02 (stagesingle1 r6 and lane3 questions; the orchestrator's recommendations, user-approved):
    - Refused: passing an argument to a function that takes none through an unprototyped declaration (`void func_80103BA0();` called
      as `func_80103BA0(0)`), even when the asm sets a0 before the call. It is undefined behaviour and hides the real prototype;
      stagesingle1 row 43 stays FUNCTIONAL (or keeps its earlier closest form).
    - Refused: recomputing a loop-invariant value inside the loop body (`roff = rec * 12` on every pass) to steer the allocation, even when
      the asm recomputes it. It is a steering device; main `func_80037CD8` stays FUNCTIONAL.
  - User 2026-11-02 (stagebig1 r1 questions; the orchestrator's recommendations, user-approved):
    - Allowed: the named const local of the 11-01 rule without a loop. The asm keeps the value in its own register across a later test,
      set once, never reassigned, declared `const`, real name (st05 `func_80115430` / `func_801157E4` `no_link`; still FUNCTIONAL).
    - Refused: a one-use pointer local into a record (`obj + 0x2C`) set in the prologue and read once after a call, where no honest
      sub-record type exists. A pointer that survives a call stays the D7 device; st0e `func_8010A2A4` (st13 `func_80105F14`, st14
      `func_801023E4`) stays FUNCTIONAL.
    - Unchanged (orchestrator, existing rules): the `old_dir` temp carried across the `route->direction` store stays refused (11-02
      carry-temp rule).
  - User 2026-11-02 (singlerule1 r1 question; the orchestrator's recommendation, user-approved):
    - Refused: justifying a frame gap with the union of several siblings' slots. One sibling must cover the whole gap at the same offsets;
      st1a `func_80122268` (40 B gap, covered only by `func_80122448` sp+0x10..0x27 and `func_801226E4` sp+0x18..0x37 together) stays
      FUNCTIONAL.
  - User 2026-11-03 (lastasm1 r1 questions; the orchestrator's recommendations, user-approved):
    - Refused: a `do { } while (0)` block boundary placed only to force a reload (the f1C/f24 reloads in st05 `func_80121314`). It is a
      device; the 396 B family (st05 `func_80121314`, st06 `func_8011CA58`, st08 `func_80109FBC`) stays FUNCTIONAL.
    - Allowed, measure first: a per-function compiler setting (gate D1) for st05 `func_8012114C` (a0 vs v1 register choice; 456 B family
      with st06 `func_8011C890`, st08 `func_80109DF4`). Keep it only if the function then matches and nothing else changes; report the
      figures.
  - User 2026-11-03 (retry2a r1 and F354 questions; the orchestrator's recommendations, user-approved):
    - Allowed: a named non-const mask local set once (`s32 lock_clear = ~2;`, with a comment) when the asm holds the value in its own
      register and reuses it for several masked stores; the `const` form folds to `andi` and does not match. st08 `func_801082F0` may
      go MATCHING; st1a `func_8010693C` / `func_80105DD8` may follow. st16 `func_80100A7C` still needs D7 and stays FUNCTIONAL.
    - Refused: the F354 early pointer (`u32 *extra = &table[D_800C1B61[0]];` taken before the 0x48 store, read at the 0x50 store). It
      is the early-address device; st17 / st1d `Stg_entry_setup` go FUNCTIONAL like st0a / st11, and devicelint learns the pattern.
  - User 2026-11-03 (retry9a question; the orchestrator's recommendation, user-approved):
    - Allowed: a plain memory load the asm makes before an opaque call stays before it in C (`source_address = record->f24;` before
      `func_80031618()`), even when the value is used once after the call: no compiler moves a load across an opaque call, so the order
      is the asm's own. Loads only: early address arithmetic held across a call stays the D7 / F354 device. st1a `func_80103CB8` goes
      MATCHING.
  - User 2026-11-03 (retry10b question; the orchestrator's recommendation, user-approved):
    - Allowed: two pointer locals into one record when each names a real sub-object the asm addresses through its own register
      (st15 `func_801003A0`: `child` for the f34/f2C/f38/f30 children, `obj` for f24/f28), with the 11-03 non-const mask local. A
      word read through a cast (`*(u32 *)&rec->f38`) is not part of the ruling: type the field honestly (a `u32` field or a union)
      and read it as such. st15 `func_801003A0` may go MATCHING.
  - Orchestrator 2026-11-03 (retry7c question; existing rules): the same table-address assignment in both arms of an if/else
    (`wait = D_80116FFC;`) is allowed as arm duplication, but the address it holds still survives opaque calls to one use, and that
    stays the D7 / F354 device (11-02 one-use pointer, 11-03 "loads only"). st03 `func_80108EC0` stays FUNCTIONAL.
    **Superseded by the user 2026-11-10 (sma1 question; the orchestrator's recommendation, user-approved):** the F552 form is
    allowed, narrowly: a table-address local set **once in each arm** of an if/else, whose two loads cc1 cross-jumps to the join
    before the call, may be held across opaque calls to its one use, with a comment that says so (st0a `func_80105D54`'s comment).
    It does not cover a pointer set once before an if or before a call without the two arms. The 12 MATCHING F552 copies stay, and
    the six FUNCTIONAL copies (st03 `func_80108EC0`, st04 `func_80103498`, st05 `func_8010E73C`, st06 `func_8010A684`, st08
    `func_80103ED0`, st12 `func_80102E44`) may go MATCHING (m7-sma1).
  - User 2026-11-03 (solsw34 question; the orchestrator's recommendation, user-approved):
    - Refused: splitting one masked halfword read (`lhu +2; andi 0x1FF`, a halfword the dispatcher seeds with one `rand()`) into two
      byte-field tests (`s2->f2 == 0 && (s2->cnt & 1) == 0`) to reach "two distinct field uses". It is still one read, so the early
      `StgSub *` pointer stays the D7 device. st05 `func_8010B438` and its 388 B family (st06/st0a/st0c/st10/st11) stay FUNCTIONAL.
  - User 2026-11-03 (solsw33 question; the orchestrator's recommendation, user-approved):
    - Refused: turning a local's initializer into a whole-record write through a pointer to that same in-scope local
      (`*to_origin = zero_origin;`) so that the pointer gets "a use plus a typed pass". The local is right there, so the write is a
      manufactured use and the early pointer stays the D7 device. st00 `func_80105DEC` and its st09 twin `func_80109C94` stay FUNCTIONAL.
  - User 2026-11-04 (earlyload1, retry11c and retry8d-r1fix questions; the orchestrator's recommendations, user-approved):
    - Refused: a plain field or global read moved above independent stores with no call between. The 11-03 retry9a ruling covers
      only loads the asm makes before an opaque call; with no call, the order is a scheduling device. sup `func_801D9388`, st02
      `func_8010469C` and st04 `func_801061D8` stay FUNCTIONAL.
    - Refused: a frame gap covered by a sibling in another overlay (shl_06 `func_800D8854` for shl_04 `func_800D8AE4`). The sibling
      must be in the same overlay (or both in main). shl_04 `func_800D8AE4` stays FUNCTIONAL.
    - The 11-01 named const local needs a loop (the asm holds it in its own register before the loop). Without one it is a device;
      st00 `func_80111718` stays FUNCTIONAL.
  - 2026-11-04, retry10d questions (user on the first; orchestrator calls from earlier rulings on the rest):
    - Refused (user): a game variable reached through a `memmap.h` fixed-address constant instead of its extern. `memmap.h` is for
      hardware and system addresses. main `func_80027678` stays FUNCTIONAL.
    - Refused: a narrower parameter type than the callers pass (`u16 flag` when every caller passes a full word). Prototypes follow
      the callers' asm (11-01). main `func_80031F84` stays FUNCTIONAL.
    - Refused: a cast word store over typed fields (`*(u32 *)&rec->tag = ...`), as with the 11-03 cast word read. main
      `func_80027BE0` and `func_80027D94` stay FUNCTIONAL.
  - User 2026-11-04 (retry13c question; the orchestrator's recommendation, user-approved):
    - Refused: a union at an overlapping offset (StgRec +0x15C as a `u32` word or a `u16` pair) used to write a word and then a
      halfword over its upper half. It builds the same code as the refused cast word store and is the same device. The f15C group
      (st06 `func_8010DD70`, `func_8010E234`, `func_80112C9C`, `func_80112F34`, copies st06 `func_8010C0F4` and st05
      `func_80116A2C`) stays FUNCTIONAL. A MATCHING function that still uses the cast word store at +0x15C is demoted by a later sweep. devicelint D14 flags a cast
      word store or read at +0x15C (`*(u32 *)((u8 *)X + 0x15C)`, `*(u32 *)&X->f15C`).
  - User 2026-11-07 (asm-pair question; the orchestrator's option 1, user-approved):
    - Allowed, for main `func_80017820` (`$sp` below a limit) and `func_80017860` (a `break` trap) only: a named PS1 asm macro in
      `include/ps1ops.h`, inline asm under `!VERSION_PC && !PERMUTER && !M2CTX` like `include/gte.h`, native C on PC. Both are
      architectural (a stack-pointer read, a trap); no C form exists. Inline asm stays forbidden everywhere else.
  - User 2026-11-07 (retry16d questions; the orchestrator's recommendations, user-approved):
    - Allowed (narrow reopening of the 11-04 D14 refusal): the one named macro `STG_SET_SCALEZ_COLOUR(rec, z, colour)` in
      `include/ovl/stgrec.h`, which sets f15C (scale z) and f15E (colour) together. PS1: one word store (the cast lives only in the
      macro); PC: two plain u16 stores. A hand-written cast word store or a union at +0x15C stays refused (devicelint D14), and the
      planned demotion sweep of MATCHING +0x15C casts becomes a conversion to the macro.
    - Unchanged: the 11-03 early-LOAD allowance does not extend to an address kept across a call (a one-use row pointer formed before
      `rand()`). The 6 countdowns (st0a `func_801056F0`, st0f `func_80101C4C`, st1c `func_801010C0`, st04 `func_80102E34`, st12
      `func_801027E0`, st11 `func_801022CC`) stay FUNCTIONAL.
  - User 2026-11-07 (frame-sibling question; the orchestrator's recommendation, user-approved):
    - A frame gap may cite a sibling only when the sibling is in the same source file (11-01/11-02 rulings narrowed). Kept MATCHING:
      `Contact_move_target` (sibling `func_8004BDC8`, same file game_800485E4.c). Demoted to FUNCTIONAL: `func_800433FC`
      (game_800426F8.c) and `func_80030D30` (game_8002D004.c), whose sibling `func_8003EEC0` is in game_8003BE40.c.
  - User 2026-11-08 (retry18/pairstudy1/retry20c questions; the orchestrator's recommendations, user-approved):
    - Allowed: a typed sub-record pointer computed once and passed unchanged to **at least two** calls. The pointer has a real type and
      goes without a cast to a parameter of that type. A single call stays refused (FUNCTIONAL), and so does any field access through it
      that the other rulings do not cover.
    - Allowed: the named macros `STG_SET_HALF_PAIR` and `STG_SET_BYTE_PAIR` (`include/ovl/stgrec.h`), built like
      `STG_SET_SCALEZ_COLOUR`: one store on PS1 with the cast only in the macro, two plain stores on PC. Both fields on the same base,
      adjacent, the pair aligned, no negative low half. Refused: a `STG_CLEAR_WORD` macro, and every hand-written cast store (devicelint D14).
    - Allowed, for the `func_800D935C` family only (9 copies, 244 B): one named macro for the original's three halfword self-stores of
      `pos.x/y/z`. The bare `x = x;` stays refused (devicelint D2).
  - User 2026-11-09 (the orchestrator's recommendations, user-approved):
    - Allowed: a store whose right-hand side is a load, written as the plain store statement, when the asm loads first and stores last
      (the order is the compiler's). Independent stores still may not be reordered to match.
    - Allowed: a typed view of a record tail with honest fields, under the 10-26 rule (2+ field uses), for st19 `func_80107724`. Its word
      read of `D_800C1B88` needs a real type too; without one the function stays FUNCTIONAL.
    - Refused, stay FUNCTIONAL: `func_8002FA38` (`table += 4;` before a call and used after it, with `MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP)`);
      one word store of a pointer over two halfword fields (st0d `func_8010A670`, st04 `func_8010967C`, st10 `func_8010D2AC`, st19
      `func_8010DDB4`; superseded 2026-11-10 for a store written with the named computed-pair macro below, classes E and
      C-wide-computed: such a store is allowed, a raw word store stays refused); a local word/halfword union for a 16.16 value (shl_09 `Shl09_spawn_forward_effect`); a global's address held in
      a saved register for two reads across a call (st19 `func_80113548`, `func_8011327C`).
  - User 2026-11-10 (the orchestrator's recommendations, user-approved):
    - The pair macros (`PS1_SET_HALF_PAIR` / `PS1_SET_BYTE_PAIR`, `STG_` aliases) are the honest form for class A2 too (the offset is
      one word for another object kind): all A2 sites are swept. The low half may now be negative in a signed field (class A-neg); the
      stored bytes must equal the original word.
    - Allowed: a named four-field macro for a constant word over 3 or 4 fields, built like the pair macros (real named fields, same
      base, adjacent, aligned; one store on PS1, plain stores on PC). `STG_CLEAR_WORD` stays refused (it names no fields).
    - Allowed: a named macro that stores a computed 32-bit value over a pair of fields (classes E and C-wide-computed): the two fields
      and the value as arguments; one word store on PS1, two plain stores of the halves on PC. The real fix, record types per object
      kind, is post-1.0 work (`docs/PLAN.md`, M12 note); word reads stay as they are until then.
    - `StgRec` +0x370 is one `u32 f370` (no `f372`).
    - Allowed: a typed view of a record area in a function that uses at least two of its fields (10-26 rule), so `St08Words70` where
      both words are used and `StgEnt18` (st0d `func_80102B14`) on the same condition; with one field used, FUNCTIONAL.
    - "At least two calls" (11-08 rule) counts the C calls: calls the compiler merged into one `jal` are still several calls.
    - Refused, stay FUNCTIONAL: a store into `MATRIX` padding (shl_09 `func_800D8F50`, st17 `func_8010F600`); a table-word copy macro
      (st09 `func_80107334` and its st1d twin `func_80107AF0`); a one-field word view (st00 `func_8010648C`, +0x384); a `u16` view
      at +0x34A over two byte fields (the computed pair macro covers such stores).
    - Process: the sanitizer suite runs at the merge gate only; a lane's farm test is `--arg steps=pc-check,pc-test-farm`. If Codex is
      out of usage, Opus reviewers review. Decomp work may go to any lane.
    - Later the same day (questions 21-28):
      - Allowed: a named computed-word macro over three fields, on the computed-pair terms (every covered field is a real field used
        on its own elsewhere). The named self-store macro also covers the flags byte at +0, for shl_05 `func_800D8928`, st05
        `func_80110214` and st17 `func_8010B7A4` only. A NULL guard `p != NULL ? p : PS1_P_LOW(StgRec, 0)` in MATCHING code, through
        one named macro, when PS1 codegen is unchanged.
      - A byte the game only ever writes as part of a word clear is a real named field when it sits in the game's own record (the
        logo state record of `func_80011DA8`; `StgRec` +0x70..+0x77 as eight byte fields, `f74` stays `u8`). `MATRIX` padding stays
        refused. No st19 byte view that overlaps a sub-record.
      - `StgRec` +0x36E is two byte fields plus the computed-pair macro (no `u16` with byte views).
      - st06 `text_8011335C.c` and `text_80113EA0.c` may be merged for same-file frame siblings only if there is no alignment padding
        at their boundary (measure first).
      - Refused, stay FUNCTIONAL until the post-1.0 per-kind record types: a whole `StgPos` copy to +0x364 through a view.
      - Question 29: `D_80098844` (one word in main RAM holding the per-kind table's address) is a scalar `u32` in every unit
        (main measured first; kept only if no MATCHING function is lost). The 10-28 refusal of a scalar extern for an array object
        still holds for real arrays.
    - Evening (questions 31-35, the orchestrator's recommendations, user-approved):
      - Allowed: one named read macro for a halfword read over two real byte fields, the read twin of `PS1_SET_BYTE_PAIR_HALF`
        (`PS1_GET_BYTE_PAIR_HALF(lo, hi)`: one `u16` load on PS1, `lo | hi << 8` on PC), on the pair-macro terms (adjacent, same
        base, aligned, both real fields). It covers `Game_stage`/`D_800C1B61` (st10 `func_8010619C`, the F356 family, st16
        `func_801010D4`) and the st04/st05 `rand()` seed reads of `StgRec` +0x36A, which becomes two byte fields like +0x36E.
      - `StgRec` gets the majority-layout fields of m7-padstudy1's H1 (`s16 f52`, `u8 fD8`/`fD9`, `s16 fE2`, the `s8` slot flags
        `f103`..`f14F`, `u8 f109`/`f10A`/`f118`/`f128`/`f3B4`, `u16 f56C`, `s16 f56E`); minority kinds keep their views and casts.
        The 0x108/0x10A halfwords, the 0xE0 and 0xFC/0x100 words and the slot area as an array wait for the per-kind types.
      - `SVECTOR.pad` is a real field for the pair macros (an `SVECTOR` member, not padding; `StgRec.f320.pad` holds data).
        `MATRIX` padding stays refused.
      - `D_800C1B74` and `D_800C1B75` are two `u8` objects (splat's separate bss labels), not a word array.
      - D1 (measure first, kept only on a MATCH with every neighbour): per-symbol `absolute_externs` for `game_800203A8.c`
        [`D_800987DC`, `D_8009893C`], `game_8002D004.c` [the symbols of 8002E7A8/8002EE90/8002D50C], `game_8001DD88.c`
        [`D_80098B60`] and `game_800485E4.c` [`D_80098934`].
  - User 2026-11-11 (the orchestrator's recommendations, user-approved; studies `.team/orch/d7study1-report.md`, `ctstudy1-report.md`,
    `frstudy1-report.md`, `smstudy1-report.md`):
    - D7 R1, allowed: the 11-02 one-use pointer (set once at the top, held in its own register, no call between the set and the use)
      may hold a **typed** sub-area or field address of the record parameter, not only a global's address; never a raw `u8 *` + K;
      the comment cites the early `addiu`.
    - D7 R2, allowed narrowly: a pointer of a **real member's own declared type** (`StgSub *sub = &rec->sub;`, `u32 *p = &rec->f2C;`),
      set once at its declaration and used once after a call, when the asm forms that address before the call in a saved register.
      Real members only (no casts, no views); this narrows the 11-08 one-call refusal for real members only.
    - Carry Q1, allowed: the 11-09 load-then-store form covers a store written ahead of independent stores that the asm makes first,
      when the asm loads its value before those stores and that load cannot move above them (a may-alias read by the cc1 rule). The
      order is then the original's.
    - Carry Q2, allowed narrowly: a named one-use temp for a value read through one base before a store through another base that may
      alias it (or a call result, or a byte field against a global), only when no temp-free statement order matches; the comment names
      the two bases. The 11-02 refusal of a carry temp across a store stands for everything else.
    - Frame R1, allowed: a frame built by cc1's 8 B slot for each signed narrow value that is tested and stored back narrow, from plain C
      with the widths the asm's `lh`/`lb` show (no pad, no unused local); such a function, counted by its asm, may be the same-file
      frame sibling of another (11-07 rule).
    - Frame R2, allowed narrowly: a typed, named aggregate local where the asm stores a live value into a stack slot nothing reads
      (st0b `func_801071D0`); only when the asm has the store (a value, not a gap); a comment cites the store. No pad words.
    - Frame R3, refused: an in-loop scheduling temp (main `func_80037CD8`'s `int roff = rec * 12`); it stays FUNCTIONAL.
    - Small Q1 (D1 amendment): `Frame_vsync_count` is `extern volatile s32` (a scalar: the vsync interrupt counter) and joins game.c's
      `absolute_externs` (with `D_80098B1C`); `func_800123FC` MATCHING.
    - Small Q2 (Q35 covers it, measure first, kept on a MATCH with every neighbour): `D_800988FC` as `extern s32` +
      `game_8002D004.c` `absolute_externs: [D_800988FC]` (8002D4B8, 8002D464).
    - Small Q3, allowed narrowly: an if/else whose arms are the same statement when the asm keeps the test (a real branch with each
      arm's own code, main `func_8003D6DC`). D12 (11-02) still refuses arms cc1 could merge or a test it could drop.
    - Small Q4, refused: a cast store at a real field's own offset and type chosen for its alias class (st0b `func_801045F8`), as 11-04.
    - Small Q5, allowed: a typed sub-record pointer used for one pass plus one field store (F303 x5, `StgSubCC *sub`), the 11-02
      read-and-pass pattern.
  - User 2026-11-11 11:25 (the orchestrator's recommendations, user-approved):
    - D7 R2 scope: **exactly one call** between the set and the use, as written above. A site with 2 or more calls between them is
      not covered: it goes FUNCTIONAL, keeping its C (the device-C rule, no new functest). The six from the devr2 triage: st09
      `func_8010E94C`, st03 `func_8010AA28`/`func_8010AB8C`, st1a `func_8010EB74`, st0e `func_8010B6D0`, st14 `func_80103810`.
    - Frame loop `func_80011C90` (m7-frloop1): Q-F1 allowed (D1 amendment: game.c `absolute_externs` + scalar `D_80098934`,
      measured byte-identical); Q-F2 allowed (`PS1_BREAK(1, 0)` for its `break 1,0`). The last delay-slot choice has no honest form
      (a volatile `D_80098A90` is refused, written only here, never read), so it stays FUNCTIONAL.
    - PC timing: `pc_game --cd-timing cpu` becomes the default once m7-inphase3 is approved (with its hidden Seek bit). The vblank
      period stays 150 ticks (Redux 149.978 and psx-spx 150.43 disagree); Clozer's one-pass-late CD finish 11 is an acknowledged
      deviation until a real-console measurement exists.
    - Orchestrator 2026-11-11 12:25, applying that vblank decision (m7-cdflip1 question 1): CD finish 24 of cdlag2's script (PC pass
      6136, Redux 6137) has the same measured cause as Clozer's finish 11 (76 vblanks at 150 instead of 149.978 ticks, m7-inphase3)
      and is the same acknowledged deviation. The RTPT charge stays; no runtime deferral.
    - Orchestrator 2026-11-11 17:00, applying the same decision (m7-inphase5 question): the Redux-measured `VSync(1)` (65 cycles)
      and loop-head library charges land (swfix, m7-inphase6). They close scene 2 (0 of 7,134 passes differ, was 1,114 from 6021).
      A2 pass 82 (`Game_work` +0x1B8/+0x1B9 one pass early on all four cards) is the CD-edge family of the finishes above: the
      drive's time is whole ticks on the PC, and BASE matched that pass only by a 38-cycle margin (Redux's is 2.6 ticks). It is an
      acknowledged deviation until the drive's time is fractional (sized M in m7-inphase5, not scheduled before 1.0). No other row
      may get worse.
    - Orchestrator 2026-11-11 17:05, route stability (m7-pcplay11 P21: lane6's cpu routes after uptown stopped replaying once
      m7-inphase4's CD copy charges merged): once m7-inphase6 is on master, the `--cd-timing cpu` model is **frozen for the 1.0
      routes**. A later change to it needs the orchestrator's go, and the lane making it runs `make release-check` and names every
      route that moved. Every committed route press file (`config/pc_play_*.press`) gets a release-check milestone at its end, so
      that a break shows there instead of being found later. Routes are re-recorded once, after the freeze.
  - 2026-11-08, retry16b questions (orchestrator calls from the user's 11-07 "all to C" and earlier rulings):
    - The st13/st14 `func_8010D9F8` tails (entered only through stale jals in copies of st0e spark-ring code): a FUNCTIONAL
      `#ifdef NON_MATCHING` body per symbol that stops on PC through the existing stop path; the PS1 side keeps `INCLUDE_ASM`.
    - Refused, as earlier: a carry temp across a store (11-02; st17 `func_8010D908` demoted to FUNCTIONAL), a byte-offset cast read
      (11-03; st17 `func_80117AA4`, st19 `func_80111C08` stay FUNCTIONAL), and a two-word copy through `(u32 *)&p` (st0b
      `func_8011602C` stays FUNCTIONAL).
  - A rename resolves the formlint findings it exposes in its callers. If that reaches another lane's files, the name stays a proposal in
    `docs/naming.md`.
- **FUNCTIONAL** needs a functest (`src/pc/functest/`) that models the asm's behaviour, not the C's. Kill at least one hand mutant. The fixture exercises
  every branch check of the asm and verifies the order of its calls; the report claims only what the test proves. Big path stops
  (over 1,000 B) go FUNCTIONAL first.
- `.venv/bin/python tools/pc/untested_functional.py --untested` lists the FUNCTIONAL functions no functest covers yet (largest first).
- **Naming pass** after a function is done: a human comment, readable locals and parameters, and names for the function, its globals and its
  fields when honest. It goes in its own `[sym]` commit with a `docs/naming.md` row. The comment is **short** (about 4 lines: what it reads,
  writes and calls, and when it runs; no step-by-step narration; masks as `mask 0x08`; user 2026-10-27, `docs/naming.md`).
- **Time box:** 45 min plus one permuter run, then FUNCTIONAL or a row in your hard doc. The farm permuter is `tools/permute_farm.py --where nfs`.
  The farm is shared and slow is fine: give it a generous deadline and do other work meanwhile.
- **Before each commit:** `.venv/bin/python tools/extentlint.py --range BASE HEAD` and `tools/xdeclcheck.py --range BASE HEAD`. A function the
  table calls, and a function that calls through a table (a dispatcher), also gets `tools/tablecheck.py --range BASE HEAD` (every function
  of the range; `--unit UNIT` for one unit): no `[call in F]` or handler line may name a function of your range (a handler typed unlike its
  table's call is UB on the PC side).
- **Before the report:** `tools/formlint.py --range BASE`. Apply each `PLAIN MATCHES`; each `NEEDED` site gets a comment with its figures.
  Then run `extentlint`, `xdeclcheck`, `tools/tablecheck.py --range BASE HEAD`, `.venv/bin/python tools/devicelint.py --range BASE HEAD` (scheduling devices: a finding is fixed, or the function goes
  back to FUNCTIONAL / `INCLUDE_ASM`; a flagged site that a ruling allows needs its reason in the comment), `git diff --check BASE HEAD`, `make check`,
  `make pc-check` and `make hygiene`. Each result goes in the report.

**Keep your context small.** Every turn re-reads the whole session, so a big context costs on every step after it.
- Pipe build and tool output through `| tail -n 20` or `| grep`. Never page through logs.
- Read files by line range (`sed -n A,Bp`, `Read` with offset and limit), not whole.
- **Big functions** (user 2026-10-29): never print a whole asm file, a whole function or a whole `tools/decompile.py` or
  `tools/diff.py` output. Find the lines with `grep -n`, then read at most 120 lines at a time, one block after another. Keep notes on
  what each block does in a scratchpad file instead of keeping the listing in context. A raised autocompact limit does not help: a whole
  big function refills any limit (mainbig2 stalled this way on 2026-10-29).
- Read earlier reports only where your brief says, and only their summary and the part it names.
- To wait on a long job, use `run_in_background` and let it wake you. Never `until ! pgrep -f NAME`, since it matches itself.
- **Farm first** (user 2026-11-01: local function-test suites slow the host). Never run `make pc-test-quick`, a full `make pc-test`,
  `make pc-san-test` or `tools/pc/functest_par.py` in the pane, nor `tools/ci_remote.sh`. Iterate with `build/pc/pc_functest --only NAME`,
  one function at a time, only your range's functions. A wider check mid-task is `make pc-test-farm 2>&1 | tail -n 3` with
  `run_in_background` (the suite runs on the farm; slow is fine). The full verdict comes from the orchestrator's lane-tip farm test.
  **Local window** (user 2026-11-01, host local time): every day 23:00–24:00, Mon–Fri 00:00–06:00, Sat–Sun 00:00–07:00. Outside it,
  never run a suite locally, even with the farm down: wait and retry the farm. Inside it, you may run `make pc-test-quick` once, and
  only when the farm can't give a verdict (a `functest_farm:` error and no `pc-functest FARM:` line) or its wait is over 2 hours; say
  so in the report. `tools/local_window.py` checks the window (exit 0 inside, 1 outside); the `-farm` targets apply the rule themselves
  (`functest_farm.py --local-in-window`: a `pc-functest LOCAL:` line naming its reason).

**Finishing a task: one farm test per lane tip (user 2026-11-10).** A task no longer runs its own farm test and no longer parks on one.
Your lane's branch stacks its tasks, so the orchestrator runs one farm test (`pc-check,pc-test-farm`) on the lane's tip, which covers
every task under it, while the reviews run. When every commit is in and the checks above have results:
1. Write the report with every check result and a line `Tested: <full sha of HEAD> (make check, make pc-check; farm test: lane tip, orchestrator)`.
2. The claims row carries no farm figures: write `farm test: lane tip (orchestrator)` where the figures went.
3. End the report with `STATUS: DONE`, run `servbot done ID --report PATH`, reply one line in the pane and stop. The review starts at once.
   If the lane-tip farm test fails, the orchestrator queues a fix task on your lane with the failing lines.
- Exception: a brief that says "this task runs its own farm test" (tooling that changes how farm tests run) keeps the old steps: write
  the report without `STATUS:`, `servbot job launch --kind command --type farmtest --arg rev=$(git rev-parse HEAD) --arg
  steps=pc-check,pc-test-farm --task ID`, `servbot park ID --job jN`, and on RESUMED add the summary lines and `STATUS: DONE`. Codex lanes
  run that `servbot job launch` outside the sandbox (inside it `~/.cache` is read-only and the job dies at once).
- A task RESUMED from a farm test it started before this rule follows the resume note at the end of its brief.

**The report.** Start it with a summary of at most 5 lines: what landed, what did not, any questions for the orchestrator. Then the details:
commits, figures, check results. End with `STATUS: DONE` or `STATUS: BLOCKED` (the reason on the line above), then reply one line in the pane.
Found more work? Say so in the report. The orchestrator queues it.

## Reviewer rules

Read `CLAUDE.md` and `docs/legal.md` first, then the brief. The brief gives the review tree (a scratch tree), the range, and what to check.
- Report only actionable findings, most severe first. Each one has a `file:line`, the problem and a concrete fix.
- The review file the brief names is your only write. End it with `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then `REVIEW: DONE`.
- Never edit other files, commit, or run destructive commands.

**Lean reviews.** A review is a reading of the diff plus the lints.
- No PC test suites, no builds of your own. The brief's verdict line covers `make check`, hygiene and `pc-check`, and the orchestrator's formlint
  result where given: cite them and do not rerun them.
- For a finding that needs evidence, run that one test (`build/pc/pc_functest --only NAME`) and nothing more.
- In the review tree you may run `make expected` and `make pc` for one probe. No source mutants: say what one would show.
- Lints: `.venv/bin/python tools/extentlint.py`, `tools/xdeclcheck.py`, `tools/devicelint.py --range BASE HEAD` and `git diff --check` over the range, plus `tools/tablecheck.py --range BASE HEAD`. A `LINT`, `XDECL` or devicelint `[Dn ...]` line is a finding.
- MATCHING forms are judged by the rulings in "Coder rules" above.
- `nice -n 19`, at most 4 jobs, output through `| tail`. Reply in the pane with the review path and one line.
