# CLAUDE.md: Mega Man Legends decompilation

Matching decompilation of Mega Man Legends (PS1, NTSC-U SLUS-00603), later a native PC port.
Roadmap and architecture: `docs/PLAN.md`. Current state and next steps: `HANDOFF.md`.

## Golden rules
1. **Never commit game data.** No disc images, extracted files, generated asm, assets, RAM dumps or save
   states. No Sony SDK files, leaked material, or code/configs from `ChrisNonyminus/mml1` (it has no
   license; use it for facts only). See `docs/legal.md`. The hooks enforce this; never use `--no-verify`.
2. **Push only when the user asks.** `origin` is GitHub (`master` tracks `origin/master`); never push on
   your own initiative, and never force-push.
3. From M3 on, **`make check` must be green before every commit** (byte-identical rebuild).
4. **Stop and ask the user** at decision gates (`docs/PLAN.md`, "Decision gates") and before any `sudo`
   or other system change. The user runs `sudo` commands themselves.
5. The user's disc image `disks/us/MEGAMAN_LEGENDS.chd` is read-only. Never modify or delete it.

## Commands
The full reference (every option, output, exit code and safety rule) is **`docs/commands.md`**: read a command's row there before you run
it for the first time or change it. Index:

| Command | In short |
|---|---|
| `make` | configure + build LOGO, `ROCK_NEO.EXE`, the 44 overlay payloads and 205 archives into `build/us/` |
| `make disc` | `make`, then the rebuilt disc image `build/us/MML.{bin,cue}` (~10 s, ~0.5 GB) |
| `make check` | byte-identical rebuild of everything + disc verify + -G tripwire + shift census; **green before every commit** |
| `make expected` / `make report` / `make progress` | objdiff targets (`expected/`), the objdiff report, tier counts per category |
| `make clean` / `make setup` / `make tools` | clean `build/us` etc.; hooks, submodules, `.venv`; pinned tool downloads into `bin/` |
| `make extract` / `make verify` | CHD → BIN/CUE → `extract/us/disc/`; re-check them against `config/disc.us.yaml` |
| `make redux` / `make smoke` | build PCSX-Redux from source (30–60 min, needs apt packages: ask the user first); boot the rebuilt disc headless to the first stage |
| `make shift[-check]` / `make nonmatching[-check]` | shifted-layout tree / `-DNON_MATCHING` tree and their smoke checks (`docs/shift.md`) |
| `make hygiene` | hygiene check over every tracked file |
| `make pc-check` | 64-bit host syntax check (`-fsyntax-only`) of the 58 main and overlay C files + the PC lint (addr, otmask, extern-ptr) |
| `make pc` / `make pc-test` | the native PC build (`build/pc/`, `nice -j12`) / it plus the 16 PC test programs |
| `make pc-game` | run `pc_game` on the disc image (headless; `--window`, `--press`, `--dump`, `--frames`, card options) |
| `make pc-san` / `make pc-san-test` | ASan+UBSan build / its tests, controls and the sanitized game run |
| `make pc-ramhash` / `make pc-frame` | RAM hashes / display pictures of the PC against Redux at the same game moments |
| `make pc-vram` / `make pc-gte` / `make pc-gtemat` / `make pc-gtelib` | software GPU / GTE / libgte matrix HLEs / rsin-rcos against Redux or the real table |
| `make pc-cd` / `make pc-xa` / `make pc-data` | CD layer, XA decoder, data walks against the disc image and the Python references |
| `make pc-libsnd` / `make pc-libcard` / `make pc-card-image` | sound stubs, memory-card HLE, card images against retained Redux captures |
| `.venv/bin/python tools/diff.py FUNC` | per-function diff built vs expected (`-G N`, `--nonmatching`, `--unit`) |
| `.venv/bin/python tools/decompile.py FUNC [--write]` | m2c for one function with the unit's context |
| `.venv/bin/python tools/next.py` | the best still-asm functions to decompile next (`--segment`, `--rung`) |
| `.venv/bin/python tools/wrappers.py` | one-call wrapper functions in bulk |
| `.venv/bin/python tools/tablecheck.py` | C handlers in dispatch tables vs the type the table is called through (`--unit`, `--funcs`, `--json`) |
| `.venv/bin/python tools/m2ctx.py FILE` / `tools/permute.sh FUNC` | m2c/permuter context / decomp-permuter (`-j12`, nice, `--time`) |
| `.venv/bin/python tools/gprobe.py` / `tools/absrefs.py` / `tools/shift.py` | -G tripwire / shift census / shift steps (run by `make check` and `make shift`) |
| `.venv/bin/python tools/pc/closure.py` | `pc_game`'s closure: stubs, R4 tables, `--report` |
| `.venv/bin/python tools/pc/redux_*.py`, `gte_vectors.py`, `datawalk.py`, `ramhash_*.py`, `libcard_compare.py`, `jev_play.py` | Redux probes and survey tools (`docs/commands.md` has each one; `jev_play.py` spends paid API credit, capped) |
| `build/pc/pc_padinput --interactive` | the user's real keyboard/controller check (never automated) |
| `tools/ci_local.sh [--pc]` | clean-worktree reproducibility check; a milestone closes only after it passes |
| `tools/team.sh` / `tools/await.sh FILE REGEX [agent]` | (re)start the Herdr team / wait for a worker's report file |

## Environment
- Run project Python as `.venv/bin/python`, the `tools/*.py` commands too (`.venv/bin/python tools/next.py`):
  their `env python3` shebang would start system Python, which is not used and lacks the dependencies.
- MIPS tools: `mipsel-linux-gnu-{cpp,as,ld,objdump}` from apt. Do **not** install `gcc-mipsel-linux-gnu`
  (it conflicts with `gcc-multilib`). The PC build is 64-bit (`gcc -m64`, host toolchain); no i386 or multiarch
  package is installed or needed (user decision 2026-10-01: the NVIDIA 64-bit stack stays untouched).
- PS1 compilers: `bin/gcc-<ver>/cc1` (old-gcc 0.17: 2.7.2-psx, 2.7.2-cdk, 2.6.3-psx, 2.8.1-psx).
- Put temporary files in the session scratchpad, never in the repo.
- `dumpsxiso` warns about a 15,900-sector gap at the end of the disc. That is expected: it is the
  `ZNULL.DAT` padding (15,750 zero sectors) plus the 150-sector pregap.

## Directory map
`config/` versioned configs and hashes · `docs/` plan, findings, formats · `include/`, `src/` C code
(from M3) · `tools/` scripts and pinned submodules · `redux/` PCSX-Redux Lua scripts (boot smoke) · `tests/` ·
gitignored: `disks/ extract/ bin/ asm/ assets/ build/ expected/ .venv/`

## Key facts (US)
These come from exploration. M1 scripts must re-derive them; fix this list when one is disproved.
- `SLUS_006.03` is `LOGO.EXE`: plays `CAPCOM20.STR`, then `LoadExec("cdrom:\ROCK_NEO.EXE;1")`. crt0 sets
  gp = 0x80059B14, but LOGO's game code makes no gp-relative accesses (suggests `-G0`).
- `ROCK_NEO.EXE` (main game): loads at 0x80010000; crt0 entry 0x80068000; **gp = 0x80097864 = start
  of `.sdata`** (all gp accesses are positive offsets). Library `.text` envelope 0x80067FF8–0x800806C8,
  but 0x800680bc–0x80069038 inside it is game code the linker placed between two library objects (each
  function classified with its own evidence; `docs/psyq.md`, "Game code inside the envelope"); every
  library whose version resolves is Psy-Q 4.0 (a few stay ambiguous; several LIBSND objects are a
  different build from the 4.0 snapshot; `docs/psyq.md`). LOGO links its own
  library `.text` 0x80012624–0x8001D3B4 (`psyq_detect` matches only to 0x8001D2C8; two SPU functions at
  0x8001D2C8 and 0x8001D2E4 are code it missed), including LIBPRESS for `.STR` playback. LOGO's layout is
  `.rodata` 0x80010000, game `.text` 0x800107E8, library `.text` 0x80012624, `.data` 0x8001D3B4, `.sdata`
  0x80059B14, then a zero tail to 0x8005A000 (`docs/exe-layout.md`). LIBGS is not detected
  in either EXE (identification is incomplete; see `docs/psyq.md`).
- 44 unique overlay code payloads live inside `CDDATA/DAT/*.BIN` archives: 31 stage (0x80100000),
  12 arm-weapon "SHL" (0x800D8800), 1 SUPPORT (0x801D8000).
- Archive chunk header (0x800 bytes): +0x0 type, +0x4 size, **+0x8 sector count including the header
  (step by this)**, +0xC load address, +0x40 original path.
- File table: 248 × `{lba, size, first4}` at 0x80082CD0. The game reads files by LBA, so a rebuilt disc
  must keep every LBA.
- Globals: `Player_work` 0x800B51B0 (0x5F4), `Game_work` 0x800C1B10 (0x210), `Sce_flag` 0x800BE378,
  `Moji_work` 0x800BB6B8, `Scene_work` 0x800C4C48.

## Compiler (gate D1 decided 2026-09-28; evidence in `docs/compiler.md`, values in `config/compilers.yaml`)
Same cc1, unsigned char and aspsx 2.56 in every unit. `-G`: main **32 (provisional; 64 not ruled out)**, except
`src/main/game_80017618.c` and `src/main/game_800155A4.c`, per-file **`-G0`** overrides (`files:` in `config/compilers.yaml`,
D1 amendments 2026-09-30 and 2026-10-02; resolve a file's settings with `configure.unit_compiler(compilers, unit, source)`, never the unit's `g`
or `opt`; a `files:` entry may also set `opt`, cc1 flags replacing the unit's `-O2`, unused today);
overlays and LOGO 0. maspsx must be given the same `-G` explicitly (it defaults to 0 and does not inherit
cc1's); the final `as` is always `-G0`. In the pipeline, `<g>` is that value (main 32, overlays/LOGO 0).
`make setup` also applies our maspsx patch (`tools/maspsx-patches/`; small `.extern` objects go
gp-relative; `make maspsx-patch` alone).
```
mipsel-linux-gnu-cpp -undef -nostdinc -Iinclude -DVERSION_US   # + -DMASPSX_INCLUDE_ASM_HACK when <g> != 0 (main)
 | bin/gcc-2.7.2-psx/cc1 -O2 -G<g> -funsigned-char -quiet -mcpu=3000 -fpeephole
     -ffunction-cse -fpcc-struct-return -fcommon -fverbose-asm -fgnu-linker -mgas -msoft-float -gcoff
 | .venv/bin/python tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G<g>
 | mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -Iinclude
```

## Conventions
- **Names:** Capcom names attested by TCRF's published source excerpts when the match is certain
  (`Sce_flag_test`, `Sound_call`, `MojiTaskExec2`, `Cd_read_comb`; `PL_WORK`, `EM_WORK`, `EVE_WORK`).
  Otherwise use Capcom style `Subsys_verb_noun`. Defaults: `func_`, `D_`, `jtbl_`. Types `sint8`…`uint32`
  with `s8`…`u32` aliases. Cite name sources in `docs/naming.md`.
- **Function tiers:** ASM (`INCLUDE_ASM`) → FUNCTIONAL (`#ifdef NON_MATCHING`, compiled by the PC build
  only, needs an equivalence test) → MATCHING (plain C).
- **Portability (from M4):** GTE only via `include/gte.h`; scratchpad only via `SCRATCHPAD(off)`; fixed
  addresses only via `include/memmap.h`; ordering tables/primitives only via classic libgpu macros;
  `VERSION_PC` code only in `src/pc/` or at `PC_HOOK()` sites.
- **PC portability (from M6; `include/ps1ptr.h`, `include/psyq/libc.h` and `make pc-check` exist, `PS1_LAYOUT`, `NATIVE_ONLY` and
  `BUF_PTR()` are planned, `docs/PLAN.md` §2.7):** the PC build is x86-64 with real pointers, so new C follows C1–C8. **C1** an address read verbatim from
  disc/EXE is a `u32` field, followed with `PS1_P(T, v)` (plain cast on the PS1); a stored *code* address is called with `PS1_FN(FnType, v)(...)`. **C2** a struct the game creates
  may hold `T *`. **C3** layout contract per object: `PS1_LAYOUT(Type, size)` for `ps1ram`-backed types,
  `NATIVE_ONLY(Type)` for natively defined ones. **C4** libc through `include/psyq/libc.h`, not hand declarations.
  **C5** no literal `0x80…`/`0x1F8…` address in `src/**` outside `include/memmap.h` (`MEMMAP_PTR`, `SCRATCHPAD`,
  `BUF_PTR()`). **C6** ordering-table/primitive link math only via the `libgpu.h` macros (`addPrim`, `setaddr`,
  `getaddr`, `termPrim`, `nextPrim`). **C7** no byte-offset arithmetic across record boundaries in new C; type the
  record, or tag it `/* PS1-layout */`. **C8** an `extern` whose type contains a pointer needs a native definition
  (list in `config/pc_native_data.yaml`). None of this may change PS1 codegen: `make check` stays the proof, and
  `make pc-check` proves the PC side (compile, plus a lint for C5/C8 and the OT masks; today's sites are in
  `config/pc_lint_acknowledged.yaml`).
- **Per-function loop (from M4):** (a function that is only a one-call wrapper: `tools/wrappers.py` (`docs/commands.md`) does it in bulk) `.venv/bin/python tools/next.py` → `.venv/bin/python tools/decompile.py` →
  `ninja && .venv/bin/python tools/diff.py` → `tools/permute.sh` (near-matches only) → `make check` → commit.
  Time box: 45 min plus 30 min permuter, then make it FUNCTIONAL (if the PC build needs it now)
  or log it in `docs/hard.md` and move on. Boot-rung functions (the list of `tools/pc/redux_fncov.py`) go FUNCTIONAL-first (a short match attempt, then `NON_MATCHING` C; D-M7 in `docs/PLAN.md`).
  `tools/diff.py` can't see `.rodata` layout drift (per-function, unlinked objects): after any function that
  carries rodata (jump table, string, const data) becomes C, `make check` must pass before the commit.

## Commits
- Small and focused: one function, or up to 5 trivial ones from one unit. Renames, struct work and
  tooling each go in separate commits. Exception (user decision 2026-10-09): one **family** of functions whose asm is identical
  (the same C body, e.g. `tools/dupes.py` copies across overlays) may go in one commit across units, MATCHING only, `make check` green.
- Subject prefixes: `[main] [logo] [st05] [shl] [sup] [sym] [tools] [docs]`; a family across several overlays `[stage]`.

## Sessions
- Start: `/pickup` (reads `HANDOFF.md`), then `make verify` (plus `make check` from M3 on).
- Parallel sessions: one git worktree per claimed unit; record claims in `docs/claims.md`.
- End: update `HANDOFF.md` (done / state / next 3 actions / questions), first archiving the previous
  one as `handoffs/HANDOFF-<YYYY-MM-DD-HHMM>.md`. `HANDOFF.md` and `handoffs/` are local and
  gitignored; never commit them. They must never contain asm or game bytes.

## Agent team (Herdr)
Inside Herdr, these roles share this repo: **mml-orchestrator** (you, talking to the user and
delegating), **mml-coder** (Claude Sonnet 5.5, high effort — implements), **mml-coder2** (same model and
flags, works in the git worktree `~/MML1-decomp` on branch `decomp`, managed by the orchestrator; if that
worktree is missing or not on `decomp` the team is built without it, `MML_CODER2=0` also leaves it out),
**mml-coder3** (same again, works in the git worktree `~/MML1-lane3` on branch `lane3` on the PC port; the same
rules, `MML_CODER3=0`/`MML_CODER3_DIR`), **mml-reviewer** (Codex
`gpt-6.1-sol`, high effort — reviews for all the coders, never edits or commits), **mml-reviewer2** (a second Codex reviewer
started the same way, `/rename MML Reviewer 2`; `MML_REVIEWER2=0`; its failure is not fatal to the team) and **mml-reviewer3**
(a third, `/rename MML Reviewer 3`, made by hand: `tools/team.sh` does not create it yet). The three reviewers share the
reviews (the Haiku swarm's patches make many). **mml-coder4** (lane 4, `~/MML1-lane4`) is retired (user decision 2026-10-09:
the Haiku swarm replaced the conversion lanes; the user's `.claude/settings.local.json` sets `MML_CODER4=0`, and the worktree
is gone); `team.sh` still knows it, so never dispatch to a coder4 pane.
A `SessionStart` hook runs
`tools/team.sh --background` on startup and `/clear`, which (re)creates fresh coder/coder2/coder3/reviewer/reviewer2 panes
automatically; set `MML_TEAM=0` to skip it, or run `tools/team.sh` by hand to restart the team. It
logs to `${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.log`. Launch the orchestrator with
`claude -n "MML Orchestrator"`; `/rc` comes for free from the user-level `remoteControlAtStartup`
setting (project settings only honor `false`, so this is set in `~/.claude/settings.json`, not here).
The user may also run a hand-launched `mml-automater`; the script never closes it (it
refuses to even from the orphan and cleanup paths). The layout (user decision 2026-10-09) is a grid of equal panes, all in
one tab: the orchestrator's column on the left with the automater below it, then one column per lane numbered left to right,
each coder with its reviewer directly below:
```
orchestrator | coder    | coder2    | coder3
automater    | reviewer | reviewer2 | reviewer3
```
`tools/team.sh` does not build this yet: it fills columns of two top to bottom in the order coder, coder2, coder3, reviewer,
reviewer2 (the old layout, `docs/team.md`), leaves reviewer3 alone, and skips an automater that has lost its `mml-automater`
agent name (rename it with `herdr agent rename <pane> mml-automater`). After a restart, check the layout and fix it by hand:
move a pane from another tab with `herdr pane move <pane> --tab <tab> --split down --target-pane <pane above>` (a move within the
same tab is refused; park the pane in a new tab first), then `herdr pane swap --source-pane A --target-pane B` into place.
The hook can't set the session name or `/rc` itself, which is why the orchestrator is launched by
hand. As orchestrator: send all coding tasks to `mml-coder` (or `mml-coder2` for `decomp` work, `mml-coder3` for PC-port work, naming
absolute report paths under this checkout's `.team/`) and every diff to a reviewer (`mml-reviewer`, `mml-reviewer2` or `mml-reviewer3`) before
committing — see `docs/team.md` for the roles and the review loop. If your own pane is named
`mml-coder`, `mml-coder2`, `mml-coder3`, `mml-coder4`, `mml-reviewer`, `mml-reviewer2`, `mml-reviewer3` or `mml-automater` (the authoritative check — a Herdr restart restores pane
names but not per-pane env, so `MML_ROLE` is only ever a hint; see `docs/team.md`), you are not the
orchestrator: read `docs/team.md` and don't start the team.

**Automater role.** `mml-automater` is a Claude session (Haiku 5.5, medium effort: `--model claude-haiku-5-5 --effort medium`) that drives the orchestrator pane via `herdr`
(load the `herdr` skill; target by pane ID, since the `mml-orchestrator` agent name vanishes on `/clear`).
It does no coding, committing or pushing. When the orchestrator reports "done" (a task or batch), it:
1. prompts the orchestrator to do the end-of-session handoff (`HANDOFF.md`, archive the old one) and waits
   for "handoff done";
2. sends `/clear` to the orchestrator's pane (the `SessionStart` hook recreates the coder/coder2/coder3/reviewer/reviewer2 panes);
3. runs `/pickup` there with the instruction to start the next task from `HANDOFF.md`.
