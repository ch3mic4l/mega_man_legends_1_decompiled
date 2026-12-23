# CLAUDE.md: Mega Man Legends decompilation

Matching decompilation of Mega Man Legends (PS1, NTSC-U SLUS-00603), later a native PC port.
Roadmap and architecture: `docs/PLAN.md`. Current state and next steps: `HANDOFF.md`. This file is kept short (every session
and every swarm worker reads it on each turn): details live in the docs it names.

## Golden rules
1. **Never commit game data.** No disc images, extracted files, generated asm, assets, RAM dumps or save
   states. No Sony SDK files, leaked material, or code/configs from `ChrisNonyminus/mml1` (it has no
   license; use it for facts only). See `docs/legal.md`. The hooks enforce this; never use `--no-verify`.
2. **Pushing.** `origin` is GitHub. The integration branch is `mml1-2.0` (since 1.0.1, 2026-12-21); `mml1-1.0` is frozen
   (outside pull requests only; merges go 1.0 -> 2.0); `master` holds only the docs. The orchestrator pushes `mml1-2.0`
   itself, without asking, after each merged gate (reviewed, `make check` green; user 2026-10-02, 2026-12-20); with `config/local/orch.local.yaml`
   `automerge: {push: true}` the automerge service pushes the gates it merges, the orchestrator pushes hand merges (user 2026-12-08). Coders,
   reviewers and swarm workers never push. Nobody force-pushes.
3. From M3 on, **`make check` must be green at each commit's revision before it merges** (byte-identical rebuild); a commit of documents only (none a path `covered()` in `tools/reportaudit.py` accepts; RETRO-Q1, user 2026-12-04) is exempt, the next code commit and the tip are not. Per commit that is the code-only commit gate (`tools/mjs/gate.py --kind commit`: make check's code parts), or the full `make check` for a commit touching a packer input; the full `make check` runs at every tip and final gate (GATECODE-Q1 (b), user 2026-12-09).
4. **Stop and ask the user** at decision gates (`docs/PLAN.md`, "Decision gates") and before any `sudo`
   or other system change. The user runs `sudo` commands themselves.
5. The user's disc image `disks/us/MEGAMAN_LEGENDS.chd` is read-only. Never modify or delete it.

## Commands
Quick forms and report locations: [command card](docs/command-card.md).
Full reference (every command, option, output, exit code, safety rule): **`docs/commands.md`**. Read a command's row there before
you run it for the first time or change it. Most used:
- `make` (build into `build/us/`), `make check` (byte-identical rebuild + disc verify + -G tripwire + shift census; when it must be green: golden rule 3),
  `make pc-check` (64-bit syntax check + PC lint), `make pc` / `make pc-test` (full; long suites run in MJS on a committed revision; farm retired), `make hygiene`, `make progress`.
- Per function: `.venv/bin/python tools/next.py`, `tools/decompile.py FUNC [--write]`, `tools/diff.py FUNC` (`-G N`, `--nonmatching`, `--unit`),
  `tools/permute.sh FUNC`, `tools/tablecheck.py` (table handlers' types), `tools/wrappers.py` (one-call wrappers in bulk).
- Slow or system-touching (`make redux`, `tools/pc/jev_play.py` (paid API), `build/pc/pc_padinput --interactive` (the user's own check)): read
  `docs/commands.md` first.

## Environment
- Run project Python as `.venv/bin/python` (the `tools/*.py` too): their `env python3` shebang would start system Python, which lacks the dependencies.
- MIPS tools: `mipsel-linux-gnu-{as,ld,objdump}` from apt; cpp is `configure.CPP` (`mipsel-linux-gnu-cpp`, else host `cpp-12`:
  Ubuntu 26.04 has no MIPS cpp; proven byte-identical 2026-11-01; `MML_CPP` overrides). Do **not** install `gcc-mipsel-linux-gnu` (conflicts with `gcc-multilib`).
  The PC build is 64-bit host gcc; no i386/multiarch packages (user decision 2026-10-01).
- PS1 compilers: `bin/gcc-<ver>/cc1`. Build parallelism: `nice`, at most 16 jobs.
- Put temporary files in `~/.cache/mml-tmp/<task>`, never in the repo, bare `/tmp` or the session scratchpad (on the `/tmp` tmpfs); delete them when done (`docs/lane-rules.md`).
- `dumpsxiso`'s warning about a 15,900-sector gap at the end of the disc is expected (`ZNULL.DAT` padding + pregap).

## Directory map
`config/` versioned configs and hashes · `docs/` plan, findings, formats · `include/`, `src/` C code · `tools/` scripts and pinned
submodules · `redux/` PCSX-Redux Lua scripts · `tests/` · gitignored: `disks/ extract/ bin/ asm/ assets/ build/ expected/ .venv/`

## Facts and compiler
- Addresses, layouts and globals (`Player_work` 0x800B51B0, `Game_work` 0x800C1B10, `Sce_flag` 0x800BE378, `Moji_work` 0x800BB6B8,
  `Scene_work` 0x800C4C48; the file table at 0x80082CD0, read by LBA): **`docs/key-facts.md`** (fix it when a fact is disproved).
- Compiler (gate D1): `-G` is main 32 (two main files `-G0`), overlays and LOGO 0; settings and pipeline in **`docs/compiler.md`**
  ("Current settings"), values in `config/compilers.yaml` (resolve with `configure.unit_compiler`, never the unit's `g`/`opt`).

## Conventions
- **Names:** Capcom names attested by TCRF's published source excerpts when certain (`Sce_flag_test`, `Sound_call`, `PL_WORK`, ...);
  otherwise Capcom style `Subsys_verb_noun`. Defaults: `func_`, `D_`, `jtbl_`. Types `sint8`…`uint32`, aliases `s8`…`u32`. Cite name
  sources in `docs/naming/<unit>.md` (rules: `docs/naming.md`; per-task notes: `docs/naming-log/<unit>.md`). A file of one understood subsystem gets a descriptive name; mixed files keep `game_XXXXXXXX.c`.
- **Function tiers:** ASM (`INCLUDE_ASM`) → FUNCTIONAL (`#ifdef NON_MATCHING`, PC build only, needs an equivalence test) → FAKEMATCH
  (byte-identical C with a marked style device, keeps its functest; `docs/lane-rules-promotion.md`, user 2026-11-16) → MATCHING (plain C).
  PS1-exact ([P21], TAIL-Q1 (a), rolled out by ZERODIFF-Q1 and TAILPLAN-Q2b): FUNCTIONAL C kept, the refused exact C in its `#else` (PS1 only, `PS1EXACT(rule)` marker); one body if both arms are the same text (TAIL-Q1b).
  Hand-written assembly (TAIL-Q2b): the nine cd_loader block functions and the game_states scratchpad stack pair (TAILPLAN-Q2c) keep INCLUDE_ASM on the PS1 + PC C, a tier of their own (R4).
- **Portability:** GTE only via `include/gte.h`; scratchpad only via `SCRATCHPAD(off)`; fixed addresses only via `include/memmap.h`;
  ordering tables/primitives only via the libgpu macros; `VERSION_PC` code only in `src/pc/` or at `PC_HOOK()` sites.
- **PC rules C1–C8** (the PC build is x86-64 with real pointers; full text `docs/PLAN.md` §2.7): **C1** an address read from disc/EXE is a
  `u32`, followed with `PS1_P(T, v)`; a stored code address is called with `PS1_FN(FnType, v)(...)`. **C2** a struct the game creates may
  hold `T *`. **C3** `PS1_LAYOUT(Type, size)` for ps1ram-backed types, `NATIVE_ONLY(Type)` for native ones. **C4** libc through
  `include/psyq/libc.h`. **C5** no literal `0x80…`/`0x1F8…` in `src/**` outside `include/memmap.h`. **C6** OT/primitive link math only via
  `addPrim`/`setaddr`/`getaddr`/`termPrim`/`nextPrim`. **C7** no byte-offset arithmetic across record boundaries in new C (type it, or tag
  `/* PS1-layout */`). **C8** an `extern` whose type holds a pointer needs a native definition (`config/pc_native_data.yaml`). None may change
  PS1 codegen: `make check` proves the PS1 side, `make pc-check` the PC side.
- **Per-function loop:** `tools/next.py` → `tools/decompile.py` → `ninja && tools/diff.py` → `tools/permute.sh` (near-matches only) →
  `make check` → commit → **naming pass** (a finished function, MATCHING or FUNCTIONAL with its test, gets a comment for humans,
  readable names for its locals and parameters and, when honest, names for itself, its globals and its fields, in its own `[sym]` commit: `docs/naming.md`, "The naming pass"; user 2026-10-12). Time box 45 min + 30 min permuter, then FUNCTIONAL (if the PC build needs it now) or log it in `docs/hard.md` (or a `docs/hard/hard-m7-<task>.md`).
  Boot-rung functions go FUNCTIONAL-first (D-M7, `docs/PLAN.md`). `tools/diff.py` can't see `.rodata` drift: after a function with
  rodata (jump table, string, const data) becomes C, `make check` must pass before the commit.

## Commits
- Small and focused: one function, or up to 5 trivial ones from one unit; renames, struct work and tooling in separate commits.
  A **family** of functions with identical asm may go in one commit across units (MATCHING only, `make check` green; user 2026-10-09).
- Subject prefixes: `[main] [logo] [st05] [shl] [sup] [sym] [tools] [docs]`; a family across several overlays `[stage]`.

## Sessions
- Start: `/pickup` (reads `HANDOFF.md`), then `make verify` and `make check`. The orchestrator, on `mml1-2.0` only, then runs, on a clean tree,
  `make progress-record` and commits the new `docs/progress.csv` row (`[docs] progress: <date>`; user 2026-10-21). Lanes never record.
- Parallel sessions: one git worktree per claimed unit; claims in `docs/claims.md`.
- End: update `HANDOFF.md` (done / state / next 3 actions / questions), first archiving the previous one as
  `handoffs/HANDOFF-<YYYY-MM-DD-HHMM>.md`. `HANDOFF.md` and `handoffs/` are local and gitignored; never commit them, and never put asm
  or game bytes in them.

## Agent team (Herdr)
Detail: **`docs/team.md`** ("Current setup" first). **mml-orchestrator** talks to the user
and delegates. **One shared queue** (user 2026-11-26): a task names the coder type it needs (Opus 5.6, Codex Sol or Astra 6.3, Neon), not a lane, and any free
coder of that type takes it; a "lane" only names a worktree and branch, and a task is bound to one only for a technical reason its brief
states (unmerged commits there, or files only that worktree has). Coders: **mml-coder** (`~/MML1-farmhits`, branch `farmhits`), **mml-coder2** (`~/MML1-decomp`, `decomp`),
**mml-coder3** (`~/MML1-lane3`, `lane3`), **mml-coder4** (`~/MML1-lane4`, `lane4`: Claude Opus 5.6 while Neon's daily allowance is used up, agy Gemini 4 Neon
otherwise; only the orchestrator switches it, between tasks: `.team/orch/lane4-switch.sh opus|neon`), **mml-coder5** (`~/MML1-swfix`, `swfix`, tab "MML Lane 5")
and **mml-coder6** (`~/MML1-lane6`, `lane6`, tab "MML Lane 6" with **mml-reviewer6**). Reviewers **mml-reviewer** to **mml-reviewer6** review every diff,
always from another provider than the code (Neon never reviews), never editing or committing. The farm is retired (user 2026-12-01): committed long suites (`make pc-test`, `make pc-san-test`) run in MJS (`docs/mjs.md`), no local fallback. At the end of a session the orchestrator writes `HANDOFF.md`, then runs
`tools/session_cycle.py --pane "$HERDR_PANE_ID"`.
**If your own pane is named** `mml-coder`, `mml-coder2` to `mml-coder6`, `mml-reviewer`, `mml-reviewer2` to `mml-reviewer6` or
`mml-automater` (or titled `MML Automater`) (the authoritative check; `MML_ROLE` is only a hint), you are not the orchestrator: read `docs/team.md` and don't start the team.
A Haiku swarm worker (a subagent) follows its worker brief instead of the team and session workflow; the golden rules and the C
conventions above still apply to it.
