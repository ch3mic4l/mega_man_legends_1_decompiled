# MML jobs with MJS

MJS runs one Linux container per job on the house hosts. Phase 2 supplies the
image and offline inputs. Phase 4 wires Servbot tip tests, suite targets,
function-test batches and permuter sweeps to the scheduler. Host addresses belong in local MJS/SSH
configuration, never this repository.

**What runs where** (user 2026-12-02 16:5x, every job through MJS): every build, test, lint, check or script that computes
something is an MJS job, with a named exception list of two entries that run in the pane (SESSLOG-Q1, user 2026-12-07 22:0x;
CLAIMEDIT-Q1, 12-08 00:0x): **1.** the report lint `tools/reportlint.py`; **2.** the claim-row edit `tools/claimslint.py --add` /
`--release` (it only edits `docs/claims.md`). Every other claimslint mode stays a job. git, file edits and the servbot, herdr and mjs
clients are no jobs. Sizes (`docs/lane-rules.md` [C1a]): a check or gate `-c 4`, a lint `-c 1`/`-c 2`, `-c 8` only for the long
suites; the standard gates go through `tools/mjs/gate.py` ("Gate jobs" below).

## MML run retention

From the submitting checkout run `.venv/bin/python tools/mjs/runprune.py --dry-run`
and read `mjs logs ID`. This is the default. The caller submits the committed script
to MJS with a snapshot of Git heads and active job references. The worker needs
both shared run roots in place, so it cannot use a portable copy. It needs no disc.
The listing gives logical bytes per candidate and an allocated file total that
counts a hard link only when all copies are selected. Directory overhead is excluded.

After review the orchestrator can run the same command with `--apply` instead.
A successful apply enables daily cleanup via `mml-codeprep/.runprune-enabled`.
The first detached portable code submission after 24 hours submits a separate
housekeeping job from integration. This also covers cache hits and leaves the
preparation worker confined to its own folder. A checkout with a different
script skips scheduling. Remove the enable marker to disable automatic runs.
Manual `--days N` takes a positive integer. Automatic runs always use two days.

* Only full content names, tool indexes, keyed prep folders and receipted
  `mml-permute/pf-*` folders qualify. Unknown names and symlinks stay.
  The entry and every descendant must predate the cutoff. The newest keyed
  and legacy bundles of each local branch tip stay with their closures.
* The submitter reads `mjs ls --json` and, when it omits inputs, reads the
  same job's inputs from the local MJS database in read-only mode. Failure
  stops submission. Only identifiers travel to the worker. A reference to
  a nested input protects the containing folder. Apply rejects snapshots
  older than 30 minutes. Use updated submitters before enabling deletion.
* The submitter refreshes a reservation before preparation and at collection.
  Under the same lock the worker checks the inventory again and renames the
  entry before removal. Empty `.expired-KEY` files keep a later request from
  reattaching to a finished MJS job whose output was removed.
* A completed preparation or search alone cannot release a permuter folder.
  The collector writes `harvest.json` after saving verified results. Runs
  with `--workdir` also need `sweep.done`, issued for completed rows after
  the sweep settles. Legacy runs without receipts stay for manual review.

## Image

`tools/mjs/Containerfile` uses Ubuntu 24.04, the runner apt package set, pinned
CMake 3.28.3 and mipsel binutils 2.42, CPython 3.14.3, and requirements.txt in
`/opt/venv`, plus the tools the test suite needs: `time` (`/usr/bin/time`), `jq`
(`tools/team.sh`) and git 2.53.0 built from source (`merge-file
--diff-algorithm` needs 2.44; Ubuntu 24.04 has 2.43). Downloads have the runner's SHA-256 pins (Python also pinned).
The image contains no PS1 compiler, game data, bin tree, or extract. Build it
with a minimal context, never the repository root (the latter contains private
inputs). Run runtime, SSH, MJS and share-writing commands outside the sandbox.
No sudo is needed. On the submitting host:

```sh
scratch="$HOME/.cache/mml-tmp/mjsimage1"
mkdir -p "$scratch/image"
cp tools/mjs/Containerfile tools/mjs/entry.sh requirements.txt "$scratch/image/"
tag=$(.venv/bin/python tools/mjs/run.py --image-tag)
timeout 7200 nice docker build -f "$scratch/image/Containerfile" -t "$tag" "$scratch/image"
mkdir -p /mjs/images
docker save "$tag" -o "/mjs/images/${tag##*:}.tar"
# HOST is the configured SSH target of the second Linux MJS host.
ssh "$HOST" podman load -i "/mjs/images/${tag##*:}.tar"
```

The tag hashes the Containerfile, requirements and baked job entry, so any
change to those inputs requires a rebuild and transfer. Tags use `localhost/`
to prevent Podman short-name registry lookup. Images never go to a registry.
The entry is baked, rather than read from the tested revision: this allows
proof of older master revisions predating these tools. The submit helper
refuses a revision with different Python dependency pins. Use the helper from
the same source tree used to build the image.

## Inputs and mirrors

Run `tools/mjs/sync_data.sh` once, then `tools/mjs/sync_data.sh --check`.
It checksum-verifies the CHD and its derived BIN/CUE, all four PS1 compiler
directories, the two disc tools, SDL3 source and its checksum marker.
`extract` and `expected` are unused by jobs and are omitted by default (about
618 MB saved); `--with-caches` explicitly includes them for cache measurements,
including when combined with `--check`. Existing differing data fails closed;
refreshing a dataset needs a separate deliberate operation while jobs are idle.
The source disc is only read. The copies lose all write bits. Jobs must never
write under `/mjs/data`. The mode bits only block accidental writes: the
Docker job uid (1000) owns `/mjs/data/mml` and could change them. What makes
the data read-only is MJS (since eeef124), which mounts `/mjs/data` read-only
(`:ro`) in every Linux job container. Native Windows jobs do not enforce it.
Unrelated downloads (including BIOS, signature data, Windows tools and external
symlinks) are excluded from bin. Private game inputs stay on the share and are
never tracked or put in an image. `--check` does not create anything.

`tools/mjs/run.py` creates a fresh `refs/mjs/<uuid>` in `/mjs/repos/mml.git` for each submission and retains each
recursive submodule pin under one permanent `refs/tags/pin-<full sha>` in its mirror under `/mjs/repos/mml-submodules/`.
Initialize the submitter's submodules first. The helper checks the local pins before entering the queue.
The entry fetches the submitted SHA over Git file transport. Mirrors accept shallow boundaries for nested
submodules, and MJS manages the private refs that retain the inputs for queued jobs.

Helpers register tickets in arrival order under `/mjs/repos/.mml-submit-queue/`. Each helper waits for
every ticket present when it registers and prints `mjs-submit: waiting for the submit lock: N ahead` once
if it has to wait. The process holds an exclusive file lock on its ticket until publication ends. If it
exits or is killed, the kernel releases that lock and the next waiter can remove the stale ticket.
The queue head takes the original `.mml-submit.lock` while it creates, configures and updates the mirrors.
Older helpers and the standalone report-lint publisher also take that lock directly. The lock is released
before the call to MJS.

When a mirror already contains the commit, the helper creates the private ref with `git update-ref`,
skipping the push and its ref advertisement. A project commit that arrived as an ancestor still has to
pass the pre-push guard's tip-layout rules before it can become a job's tip. A commit missing from the
mirror goes through a normal push, including the project's full pre-push hygiene check for new history.
The portable code half's preparation submit (`run.py --code-portable`, `prep_submit`) is the one exception
to the host-side tip-layout check: it publishes with `audit=False`, and its keyed preparation job runs the
same rule for REV and every independent tip (`portable_code.stage` -> `check_layout`) before anything is staged, so the
submitting host only publishes and submits (m7-gatefarm2fix2). A missing commit is still a real push with
its pre-push hook.

## Reviewer verdict files

`config/lint_accepted.yaml` names each accepted finding's verdict file by its
local path under `.team/` (gitignored, never committed), and `make hygiene`
refuses an entry whose file does not exist. `run.py` therefore publishes, at
each submission, exactly the files the submitted revision's list names:
`/mjs/data/mml-verdicts/objects/<sha256>` (the bytes, unchanged) and
`/mjs/data/mml-verdicts/manifests/<sha256>.json` (path to object hash), both
written once, read-only, and re-hashed when they already exist. The job gets
`MML_VERDICTS=<manifest>`; `tools/lint_accepted.py` resolves a missing local
path only through it, after checking the manifest's hash against its name and
the object's hash against its address. The rule is unchanged: a file missing
on the submitting host is left out and the job fails as a local run would.
No other `.team/` file (but the task briefs gate jobs stage: "Gate jobs"), game data or asm is published. Entries are never
deleted; a changed verdict file gets a new object.

For `--code-portable`, the host writes a separate `verdicts-<manifest hash>/` input under the completed
prep key. Only regular, non-symlink `*-review.md` files named by REV under `/home/chris/MML1/.team/` travel.
`MML_VERDICTS` points from the command's working directory (`code-work/repo`) to that copied manifest
under `../../verdicts-<hash>/manifests/`; the job's entry makes it absolute against that folder before the command starts
(and `verdicts.resolve` does too), so a tool that loads `lint_accepted` in a subprocess with another cwd still finds it
(m7-lintverdict1). The same reader checks both hashes without access to the shared store.

## Servbot snapshot

A job has no Servbot. `run.py REV --servbot-snapshot ...` (opt-in,
m7-evidsnap1) runs the read-only `servbot ls --all --json` and
`servbot tip ls --all --json` on the submitting host, publishes each output
unchanged and write-once at `/mjs/data/mml-verdicts/servbot/<sha256>.json`
(the verdict store above) and gives the job `MML_SERVBOT_TASKS`,
`MML_SERVBOT_TIPS` (those paths) and `MML_SERVBOT_CAPTURED` (UTC capture
time). `tools/namepreflight.py` takes them as the defaults of
`--servbot-state` / `--servbot-tips`, checks each file's hash against its
name, and names the snapshot and its capture time in its heading. A failed
capture or publication is a submit error (exit 2, nothing submitted). Use it
for a naming report's `namepreflight --evidence` or `--manifest` run in MJS;
the nonportable route only (a portable kind refuses it).

## Job environment

The entry gives jobs a generic git identity (`MML MJS job <mjs@localhost>`,
global config in the container's HOME) for tests that commit or merge, and
puts `TMPDIR` in `$scratch/t`, beside the clone in `$scratch/repo`, so the
checkout never lies under the temp directory. `tests/conftest.py` removes the
job's CPU allocation (`MJS_CPUS`, `JOBS`/`PC_JOBS` in `MAKEFLAGS`, ...) from
each test, which then sees a workstation's defaults. A whole-suite run builds
`make expected` first (`tests/test_next.py` reads expected objects):

```sh
.venv/bin/python tools/mjs/run.py REV -d -c 8 -m 16G -t 4h -n NAME --key KEY -- \
    bash -c 'make check && make pc-check && make hygiene && make expected && .venv/bin/python -m pytest tests -q -n 8'
```

Memory cap of `make mergetests-range` in a job (m7-mjsgap1): a job has no systemd
user scope, but its container's cgroup v2 has the job's `-m` as `memory.max`
(job 261202-063117-1712cd: `0::/`, `memory.max` 4294967296 at `-m 4G`).
`tools/orch/mergetests.py` relies on that limit when the scope is missing (the cap
line says `this cgroup's memory.max`; the peak is read against it) and falls
back to `prlimit --as` only with no cgroup limit, since an address-space cap
stops AddressSanitizer from mapping its shadow memory (pubaudit1's
`tests/test_entryalias.py` sanitizer test, job 261202-053409-3d8825). Size `-m`
for the whole run: it is the cap. Fixed gap (m7-sigintflake1): `tests/test_orch_mergetests.py::
test_mml_temp_same_group_does_not_forward_a_second_sigint` timed out under load
(job 261202-053842-3caaf1; 167 of 400 runs beside CPU hogs, 261218-011509-af6f4e):
its fixture child slept in one `time.sleep(60)`, and a SIGINT landing after
CPython's last handler check but before `clock_nanosleep` began went unseen
until that sleep ended. The SIGINT fixtures now wait on an event (m7-sigintflake1fix1):
`signal.set_wakeup_fd` on a non-blocking pipe, set before the child reports `up`,
and a `select()` on that pipe with the 30 s ceiling as its timeout, so a SIGINT
that lands before the wait leaves its byte in the pipe and ends it at once; a test
child that must react to a signal never blocks in a call a signal cannot end.

BASE compare in the gates (m7-mergebase1, user ruling 2026-12-14): `make mergetests-range` (in a `tip` gate) and the
merge gate's mergetests step (`tools/orch/mjs_checks.sh`) pass when the tip adds no failure over BASE. When the tip
has a failure, `tools/orch/mergetests.py --base-compare` reruns the same selection at BASE in the same job, so on the
same host with the same workers and memory cap, in a temporary `git worktree` of BASE that links the job's builds
(farm-host causes such as a scratch-cleanup `Errno 39` or a missing build then fail both sides and are shared, not
new). The verdict line names the new, shared and BASE-only failures with their counts; exit 3 is NO VERDICT (the BASE
run could not start or stopped short): report it as an MJS GAP, never as a pass. Shared failures are logged as
`mergetests: KNOWN ...` lines; after a merge `tools/orch/mergetip.sh` appends the job's lines to the tracked list
`docs/mergetests-known-failures.md` (information only, never a skip list). Size `-t` for up to two runs of the
selection (each capped at `MERGETESTS_CAP`). Detail: `docs/commands/pc.md`, `make mergetests-range`.

## Data paths

(m7-dualpath1; user 2026-12-13: "There is a copy of the disc on the farm so it shouldn't matter, just update the jobs to
check both paths for the disc and tools.") A job's entry (`tools/mjs/game/entry.sh`, the plain route's) resolves each input
from its candidates in order, home first, then the farm's, with `game_data.py --resolve` (`game_data.resolve`):

| input | 1. home (house hosts: the NFS share; private farm host: MJS's mirror, same path) | 2. farm cache copy (staged into the job folder) |
|---|---|---|
| disc (CHD, BIN, CUE) | `/mjs/data/mml/disks` | `disc-<sha256>` (`/mjs/runs/mml-gamedata`, kept in the farm cache) |
| extract | `/mjs/data/mml/extract` | `extract-<sha256>` |
| expected | `/mjs/data/mml/expected` | `expected-<sha256>` |
| tools (`bin`: PS1 compilers, disc tools, SDL3 source) | `/mjs/data/mml/bin` | `tools-bin-<sha256>` (only when a caller stages it as `MML_TOOLS_BIN`) |

On the farm the home column exists because MJS mirrors `/mjs/data/mml/bin` to every farm job (`farm_data`) and
`mml/disks`, `mml/extract`, `mml/expected` to `--game-data` jobs on the private farm host (`farm_game_data`, whose share is
`/farm/home/chris/mjs`, the owner's private home), bind-mounted read-only at the same `/mjs/data/...` path; the staged copies
come from MJS's farm cache (`farm_cache_keep`: `disc-*`, `extract-*`, `expected-*`, `tools-*`; `mjs hosts` lists them).
A candidate counts only when it exists AND its tree digest equals the published name's (`run.py` passes the names: `MML_DISC`,
`MML_EXTRACT`, `MML_EXPECTED` and `MML_TOOLS_BIN_SUM`, the tools' name, verified but not staged): a staged copy is checked
against its `SHA256SUMS` and name, a share folder by hashing it, links inside it followed as `stage_tools` flattens them (the
share's `bin` holds MinGW aliases). The entry prints `game-entry: verified NAME at PATH (home|farm copy)` per input; none
verified prints `MJS GAP: no verified <item> at <path (why)>, ...` and exits 2 (never a PASS). Tests:
`tests/test_mjs_datapath.py`.

Every other entry goes through the same resolver (m7-dualpath1fix1):

- **The home route** (an explicit `--home-only` job, a missing game index, and the publisher `game_data.py --produce`, the
  bootstrap case) runs the same `./game/entry.sh`, staged with its `game_data.py` from the submitting helper's HEAD (so older
  revisions run under the current entry, as they did under the baked one), with `--portable --home-only` and the names of the
  committed pin `tools/mjs/game_pins.json` (`game_data.pinned`) in `MML_DISC`, `MML_EXTRACT`, `MML_TOOLS_BIN_SUM` and
  `MML_EXPECTED`: a share folder is linked only when its digest equals its pinned name. The publisher then publishes from the
  same verified share folders. The baked image entry `/opt/mml/entry.sh` (it linked `/mjs/data/mml/{bin,disks}` unverified)
  is no route's command any more; its bytes stay unchanged because they pin the image tag (a change needs a rebuild and
  transfer, "Image"), so no rebuild was needed.
- **The code-only entry** (`tools/mjs/code_entry.py`, `--code-only` and the code-portable preparation) links the bin from
  `code_entry.tools_dir`: `MML_TOOLS_BIN` (a staged copy) or the pinned `MML_TOOLS_BIN_SUM` that `run.py` passes, resolved
  and verified by `game_data.resolve`; no name or no verified candidate prints `MJS GAP: no verified tools-bin ...` and exits
  2 (there is no unverified `/mjs/data/mml/bin` default). The entry is loaded from the gated revision, so this holds from
  this change on. For `tools/mjs/portable_code.py prepare`, the entry packages the pinned Git trees and verified tools
  without installing the snapshot, patching maspsx or configuring a build. The portable child verifies and installs
  the pinned snapshot before running the command. Direct code-only jobs still do all three steps in this entry.
  The `code-entry:` phase line breaks bootstrap into checkout, submodules, tools and graph (skipped during preparation).
- **Refreshing the share** (a new disc file, tools or expected) is a deliberate step: on the submitting host,
  `.venv/bin/python tools/mjs/game_data.py --names` prints the share folders' names (it hashes them, as
  `sync_data.sh --check` reads them), then a reviewed commit updates `tools/mjs/game_pins.json`, then `--prepare` publishes.
  Until then home and code-only jobs end in the MJS GAP above (fail closed), never on the changed tree.

Tests: `tests/test_mjs_homeonly.py` (home route, publisher bootstrap, pin file), `tests/test_mjs_datapath.py` (code entry
tools: home, staged, bad hash, missing, no name).

## Submit

```sh
.venv/bin/python tools/mjs/run.py REV --game-data -d -c 4 -m 8G -t 1h --key mml-check-REV -- make check
.venv/bin/python tools/mjs/run.py REV --game-data -d -c 8 -m 12G -t 4h --key mml-quick-REV -- bash -ec 'make check; make pc-test-quick'
```

For a lane's own checks use `tools/mjs/gate.py` ("Gate jobs") instead of these lines.
`run.py` enables pipefail for Bash command strings (POSIX-mode Bash for `sh -c`), including leading `--posix`, `--norc` and `--noprofile`, and prefixes `nice [-n N]`, `timeout [opts] N` and `env VAR=value ...`. Other launchers, env options and unrecognized long options are left alone. Use `set +o pipefail` to opt out. Direct argv and caller keys stay unchanged. Changed scripts get new preparation hashes and can conflict with old keys, so use the recorded job ID to reattach and a fresh key for a new run.

**Priorities** (m7-mjsdefprio1): every MML submit path (`run.py` on every route, the code-portable preparation, the direct
`mjs run/map` callers: function-test maps, Windows steps, the pytest shard, the permuter, name preflight, FUNCTIONAL census)
adds `--priority 40` (`DEFAULT` in `tools/mjs/mjs_priority.py`) when its caller gave none, report-lint jobs 60
(`REPORT_LINT`), tip tests 50 (m7-tipprio1) and merges 50 (`tools/orch/mjs_job.py`); an explicit `--priority`, 0 included,
wins, and a keyed resubmit still reattaches (MJS leaves the priority out of its key comparison).

### GPU jobs

Use `.venv/bin/python tools/mjs/run.py REV --gpu -d -c 4 -m 8G -t TIME --key K -- CMD` for a long drawing test, with CMD run through `tools/pc/gpu_run.py -- CMD` after the build.
Every drawing check runs there, the short exact ones too: without a reserved card the targets stop with exit 2 before they build ([command card](command-card.md#vulkan-drawing-checks)). `VK_SWDRIVER=cpu`, outside a card job, is a diagnosis and no proof. What each long command took on either driver: the table below.
One job for all cases of a revision: one GPU job runs at a time, at home only, and starts when the card has been quiet for two minutes.
The user may switch the card off at any time: a cancelled job is no result, not a failure. Look, then resubmit by hand, never in a loop.
A pass needs the last line `gpu-run: PASS`: every run was drawn and shown on the card, none on a CPU driver or the standard renderer, and no run was started that nobody judged.
A window there is limited by the hidden screen, not by the card: Xvfb takes every finished picture through its socket (29 ms at 1280x960, 7.5 ms at 640x480, both drawn at scale 4; MJS 261224-024440-bcac9c). Its speed says nothing about a player's desktop.
Full screen there is 3840x2160: a run that is still showing pictures at its time limit is reported as slow, not as a hang (`gpu_run.no_end`).
How long the renderer itself works for a picture: `make pc-vk-passtime` (`tools/pc/pass_time.py`; [where the time goes](design-2.0/renderer-plan.md#where-the-time-of-a-picture-goes)).
What a player's desktop would give: `gpu_run.py --desktop` (sway on the card, no monitor) with `pass_time.py --desktop`.
The window tests (`tests/test_pc_vkpresent.py`, `tests/test_pc_scaleplay.py`, with `MML_VK_TEST=1`) run there too, with `gpu_run.py --window-manager`: resize, full screen, lost device and lost surface on the card (62 s and 628 s, RTX 5080). The `memory` case is skipped there: it needs the CPU driver's one memory type.
The rows of the options together that hold the High resolution renderer (`make pc-options-test`, `docs/commands/pc.md`, "The 2.0 options together") are a GPU job too, from 2026-12-26 on (the user: no frames without a graphics card): after `make` and `make pc-vk-sdk`, `tools/pc/gpu_run.py --screen 1024x768 --window-manager -- make pc-options-test VK=1 "OPTIONS_ARGS=--jobs 4 --only ROW"` (the target starts that wrapper by itself where none is around it), one such step for each row, each with its own `timeout`, as many rows as fit into the job. `--screen WxH` is the hidden screen's size (3840x2160 without it): that test's screens are 1024x768 everywhere else. A pass of the game takes 33 to 45 ms there at every Resolution, 2x as 8x, against 7 ms without the renderer (RTX 2080, MJS 261226-072731-18e5f1): the screen's socket again, not the drawing. A step whose output goes to a file shows nothing when the job is cut: let each step print its lines as they come.

Seconds of each long command, once on each driver, builds not counted (m7-gpujobs20a). The CPU driver ran on chris-compiler with 8 CPUs except where noted.
They were measured before the user's decision that nothing is drawn without a graphics card: the column "Then" is the choice of that time. A drawing check runs on the card today, whatever it says.

| Command | CPU driver | Card | Then |
| --- | --- | --- | --- |
| `scale_play.py --part chains` | 1,568 | 403 (RTX 2080) | card |
| `scale_play.py --part twins` | 1,089 | 426 (RTX 2080) | card |
| `scale_play.py --part shown` | 2,258 | 1,704 with its three groups side by side (1,243, 1,357 and 1,704; RTX 5080) | CPU driver: a window at scale 4 waits for Xvfb |
| `fsr_play.py shop` | 322 | 510 (RTX 5080) | CPU driver: a window waits for Xvfb |
| `steady_check.py --part path` (branch `steady-models`, not merged; it failed alike on both: its town camera did not turn) | 1,026 | 320 (RTX 2080) | CPU driver until it passes on both, then the card |
| `skip_compare.py --renderer vulkan`, 4 scenes | 523 (farm) | 273 (RTX 5080) | card |
| `vk_shadow.py` | 293 | 317 (RTX 2080) | CPU driver |
| `vk_speed.sh time` | 534 | 503 (RTX 5080) | CPU driver; the card only for figures of the card itself, on a machine that is otherwise idle (it refuses its figures when more than its limit is busy) |

`--part shown` and the pictures of `chains` differ between the drivers in a few pixels: compare runs of one driver only.

The image is `tools/mjs/Containerfile.gpu` on top of the job image (`run.py --gpu-image-tag`), built like it:
`docker build --build-arg BASE=$(tools/mjs/run.py --image-tag) -t $(tools/mjs/run.py --gpu-image-tag) -f tools/mjs/Containerfile.gpu tools/mjs`.

### Farm-first check

(m7-mjsfarmfirst1; user FARMFIRST-1211, 2026-12-11 20:5x: "Before submitting any job to MJS we need to see what it would be
possible to get it on the farm with any tweaks at all.") Under FARMDATA-1211 the default is a private game-data job.
Before publication or submission, including dry runs, `tools/mjs/run.py` checks the command against
`tools/mjs/farmfirst.py`. The disc and tools are available on the farm ("Data paths"). A job needs a separate
reason to run at home.

When neither the revision nor its split snapshot exists, `--code-portable` and `--code-only` print the reason and submit
one plain job with the caller's resource limits under the caller's key plus `-plain` (`KEY-plain`, m7-snapchain2): the plain
job runs another command than a snapshot hit, and MJS refuses one key with two commands, so a failed fallback followed by a
published snapshot and a `--rerun-failed` resubmit (or the other order) never meets a key conflict. Gate plans keep the
snapshot route's key; `gateplan.key_matches` accepts the `-plain` form as the same half. With `--dry-run` both routes resolve
the snapshot as the submit would and print `route=plain fallback (no code-only snapshot) key=KEY-plain` when none exists; a
lookup that fails prints an `MJS GAP:` line and exits 2 (never a clean route). MJS has no dependency flag for a snapshot producer.
The verified game entry uses `--game-data` where published inputs exist and falls back to `--home-only` when the index
is missing. The job fetches any extra comparison commits and runs `configure.py --version us` before the original command.
Then it builds the whole `expected` target (`ninja expected`, m7-snapchain3; log line `mjs-fallback: expected/ built in Ns`)
before the original command, whatever that command is: a snapshot carries `asm/` and the full-disassembly split
(`expected/split`), the plain entry carries the verified extract, from which `configure.py` regenerates `asm/`, but nothing built
the `expected/us/...` objects that `tools/progress.py`, objdiff and diff-based lints read (dashboard job 261217-120007-ee028e
failed on `expected/us/logo/src/logo/main.c.o`). Whether a command reads `expected/` cannot be told from its text, so the build
is unconditional and fails closed (`bash -e`: a failed build ends the job before the command). The dry-run line names it
(`game entry + configure wrapper + expected/ build`). A fallback key used at the same revision before m7-snapchain3 names the
old command: MJS refuses it (KeyConflict); resubmit under a new caller key. The plain graph includes LOGO; the snapshot
route's `configure.py --code-only` graph leaves LOGO out of `objdiff.json`, so `tools/progress.py` totals on that route have no
LOGO unit.
Allow time for a fresh split. A detached submit returns the job ID without waiting for a producer. It publishes no snapshot.
Invalid snapshot metadata still fails submission and a failed payload verification still fails the job.

| Command | Routing |
|---|---|
| `tools/mjs/codesnap.py produce` or `produce-split` | Use `--home-only` without an override. Both publish under `/mjs/runs`, which is read-only on farm hosts. The default route and explicit `--game-data` refuse these commands with exit 2 before submission. Verification does not publish. |
| Caller-routed workers (`permute_farm.py --mjs-worker`, `functest_mjs.py --build`, `pc_farm_build.py --mjs-worker`) | The caller may request a home fallback. Its farm-capable submissions remain eligible for `--game-data`. |

An explicit `--home-only` match prints `mjs-submit: home:` with the reason. A mixed command also gets a split hint.
Submit the movable part separately on the plain route. Without a match, a run with published game inputs is refused
(exit 2) and prints the command to use with `--home-only` removed. Missing inputs or a failed lookup keep the job home.
For a home requirement the table misses, give `--home-reason TEXT`. The reason is visible in MJS listings as
`MML_HOME_REASON`. Use `--code-portable` for code checks with a usable snapshot and `--game-data` for disc checks.


## No shared build for trial jobs (measured 2026-12-23)

Each trial job builds the game itself. A store that gives the trial jobs of one revision one build was written and measured
(m7-buildonce20a; code at 30c6d07f36, taken out again): over 24 h (593 h of job time, 1,234 building trials) it would save 5.6 to 9.3 %
of the wall time, under the 10 % asked for. Put more cases of a revision into one job instead: one build, then the cases.

## Gate jobs

**Default route since m7-dualpath1 (user 2026-12-13): `--route plain`, one `--game-data` job per gate (commit, tip, final),
which MJS may place on the farm ("Data paths"); a commit gate runs the full `make check` (the form `home_commit_gate()`
accepts).** The code-prep route below (`--code-portable` code halves, `mml-codeprep-*` preparation, `--code-only` suite
half) is **optional, not default**: `--route split` (alias `auto`) asks for it; `--route home` is the plain single job under
its old name. `tools/evidenceonly.py` and `tools/pc/functest_mjs.py`'s builds take the plain route too (the build's
code-prep order only with `MML_CODE_PREP=1`). `--no-wait` and `--finish` work as before (a plain gate has no preparation:
its `--finish` is a no-op). What follows describes the split route where it differs.

For a tip or final gate use `--no-wait`: the home half and code preparation submit immediately, without waiting for preparation.
Park the task on the printed `servbot job launch ... timeout 7200 LANE/.venv/bin/python LANE/tools/mjs/gate.py --finish PLAN` waiter.
Keep the absolute lane paths since Servbot may start in another checkout.
It waits for preparation and submits the portable child; exit 0 means submitted, exit 2 reports an `MJS GAP:` and leaves the
plan incomplete. On resumption, park on the printed `mjswake.py` waiter for the gate's jobs and collect `--verdict PLAN`.
The plan saves preparation identity, submit arguments and each returned job ID. A file lock serializes finishers; a completed
plan's `--finish` is a no-op. MJS keys also prevent duplicate children after an interrupted submit. Without `--no-wait` the
existing blocking submission remains available. `--verdict PLAN` retains the same checks and never passes an incomplete plan.

Code-portable preparation submits use `mjs run --key KEY --rerun-failed`: retrying a gate requeues failed, cancelled or lost
preparation, while DONE and active preparation jobs are reused. A failed `--finish` may be retried by resubmitting the gate
with the same arguments, then parking on its new printed finisher. Actual check jobs retain their failed result under their
key; repairing code produces a new revision/key. Preparation retry does not replace red check evidence.

`.venv/bin/python tools/mjs/gate.py --task ID --kind commit|tip|final [--base BASE] [--rev REV] [--also CMD]... [--dry-run]`
(m7-slmjs1; session review 2026-12-07 item 1d: 1,845 hand-built `run.py` lines, 109 jobs dead within 60 s) submits the committed
REV (default HEAD) through `run.py REV --game-data -d` (a tip or final gate with a code-only snapshot: two jobs, "Gate routing") with the key `mml-<task>-gate-<kind>-<sha12>-<plan12>` (`<plan12>`: a digest of the job script, so a changed BASE,
`--also` or other-tip list at one revision is a new job, not an MJS `KeyConflict`; deleted test files never reach pytest) and one script that runs every
check, keeps going after a failure and prints one `gate: <check>: PASS`, `WARN` or `FAIL (exit N)` per check.
The last line counts successful steps including warnings, e.g. `gate: 4/5 passed, 1 WARN` means three clean steps, one
warning and one failure. Zero warnings omit the suffix. An open-lane conflict or a surplus merge reason alone warns.
Integration conflicts, unexplained losses, other findings and check errors fail even when there are warnings too.
The same policy applies to a merge commit and a range. Standalone lint exits are unchanged.

| kind | checks | size |
|---|---|---|
| `commit` | `make check` (configure, ninja, byte-compare) and the tab-split guard, and `mergeloss --commit REV` when REV is a merge (m7-mergeguard20a): the code-only commit gate unless the commit touches a packer input ("Gate routing"). Submit it and keep working; never park on it ([C1]). | `-c 4 -m 8G -t 15m` |
| `tip` | `make check`, `make pc-check`, `make hygiene`, `git diff --check BASE REV`, `claimslint --range BASE..REV --task ID`, `mergeloss --range BASE..REV` (lines a merge dropped; `docs/commands/lints.md`), `branchclash` (the integration branch's and the other open lanes' SHAs are published to the mirror and fetched in the job first: a clone holds only REV), the range's changed `tests/test_*.py`, `functest objects` (the function tests compiled, not linked or run, when the range touches `src/pc/runtime/hooks.*`, `include/pc_hooks.h`, `pc_main.c` or `configure_pc.py`), `vk compile` (`make pc-vk-compile`, when the range touches what only the Vulkan build compiles: "The step `vk compile`" below; `final` too), `windows build` (`make pc-win-compile`, when the range touches a Windows build input; left out with a note otherwise: "The step `windows build`" below; `final` too), `make mergetests-range BASE=` when the range touches `config/` or `tests/`, then each `--also` | `-c 4 -m 12G -t 90m` (farm hosts are slower than home; code half `-t 45m`); `-c 8 -m 16G -t 150m` when `make mergetests-range` selects 100 test files or more, or they cannot be counted (`tip_size`: decided from BASE and REV before the submit and printed as `gate: size: ...`; not part of the key, so `--rerun-failed` keeps the size its plan was saved with; m7-gatecarry20a) |
| `final` | `tip`, then `make pc-test` and `make pc-san-test` (on the split route as their parts, "Gate routing"; m7-homeshrink1) | `-c 8 -m 16G -t 4h` as one home job; split: home `-c 4 -m 12G -t 2h`, suite `-c 8 -m 16G -t 3h` |

`make expected` runs once per job, as its own check right before the first check that reads `expected/` (pytest, `make mergetests-range`,
formlint, demotecheck, diff.py and the other tools `NEEDS_EXPECTED` in `tools/mjs/gate.py` names, an `--also` line too); a job with
none of them does not build it (m7-gatexp1; before, only the pytest check built it and an `--also` formlint failed, MJS 261208-194505-8f9ac8).
An existing `make expected` (an `--also 'make expected'`, with make options or a `| tail` pipe) is folded in: all of them become one step, the
first, kept where it is when it already precedes every reader, else moved to right before the first reader; with no reader it stays (one copy).
Only a command that builds counts: its make options must be on the allow-list `BUILDING_SHORT`/`BUILDING_LONG` (`-k`, `-s`, `-j[N]`,
`--jobs[=N]`, `--keep-going`, ...); any other option (`-n`/`--dry-run`/`--just-print`/`--recon`, `-q`/`--question`, `-t`/`--touch`, a short
group such as `-kn`, or one the list does not know) fails closed: that line stays an ordinary check in its place and the real step is
inserted before the first reader (m7-gatexp1fix2).
A compound line (`make expected && X`) is an ordinary check. `lint_accepted.py` reads `expected/` only in its `--baseline REV ... --tool formlint`
census (`--check`, `--body-hash`, `--history-key`, `--marker-body-key`, `--stale` and the other baseline tools do not; m7-gatexp1fix1).

It writes the gate's plan first (`gate: plan PATH`, below), prints `gate: job ID` per half, the waiter line (tip, final), the
verdict line `gate.py --verdict PATH` and one `tools/checksummary.py record ... --mjs-job ID` line per check to run once the job
is finished. Collection writes those records itself (m7-gaterecords1): `gate.py --verdict PATH` and `tools/commitgate.py
--collect-only --task ID` record every section of each finished half (`gate: recorded ...` lines) whose log carries the
half's exact plan line (an empty, unreadable or foreign log records nothing: `gate: not recorded ...`; m7-gaterecords1fix1);
a section with no result line of its own is recorded failed closed (a green job's exit is no section result), and newer evidence (a later revision, or a later
job at the same one) is never replaced. `--verdict PATH --no-record` gives the verdict alone. `-t` is honest per kind (jobs are killed at `-t`; MJS starts a `-c <= 4` job with `-t` of 15 minutes or less ahead
of same-priority jobs): commit gates ran 147-155 s, a tip gate's home half 923-1,044 s and its code half 346 s (m7-gatecode1). An unpublished comparison ref stops submission with a GAP.
`--dry-run` prints the command and the check list and submits and publishes nothing.

Name preflight (m7-scratchwork1fix2): an `--also` that runs `tools/namepreflight.py` is refused at submit (exit 2, nothing
published or submitted): the gate job's clone has no integration branch, no lane refs and no Servbot, so it could only fail
(`mml1-1.0: not a commit`, then the integration branch, MJS 261213-072523-a76b87). Run `tools/mjs/namepreflight_job.py BASE..TIP` from the pane instead
("Name preflight in MJS").

Briefs (m7-retrotool29, retro 2026-12-09 #3): a job clone cannot read a host path, so an `--also` check's `--brief PATH` (e.g.
`--also "tools/protectlint.py --range BASE..REV --brief /home/chris/MML1/.team/<task>-task.md"`) with an absolute or `~/` PATH is
staged write-once and content-addressed in the verdict store (`/mjs/data/mml-verdicts/briefs/<sha256>.md`, "Reviewer verdict
files") and the argument is rewritten to that copy (`gate: brief: PATH -> COPY` at submit); the job re-hashes the copy before
the check runs. The check keeps the command as typed as its name (checksummary records). A brief that cannot be staged (missing,
unreadable, the store not writable), or a copy missing or changed in the job, fails that check with a `gate: brief not staged:`
line; never a silent skip. A relative `--brief` (a file inside the clone) is left as it is. `--dry-run` shows the copy's path and
writes nothing.

`--priority N` passes MJS's priority to the job(s); `--route home` keeps a tip or final gate in one home job. A tip or final
gate whose revision has a code-only snapshot runs as two jobs ("Gate routing").

`--rerun-failed` (m7-rerunfail1; MJS F75, live 2026-12-11 17:46): the same gate again with every half's submit carrying `mjs run
--rerun-failed` under its unchanged key. A half whose newest job ended failed, cancelled or lost (a false timeout, e.g. MJS
261211-155914-dd654a) is queued again and the plan file names the new job; a done, queued or running half returns its job and the
plan stays byte-identical. A code half passes it to its preparation job too (a failed preparation reruns; a done one is reused
by its key). Without the flag a keyed resubmit returns the old failed job. `tools/mjs/run.py` takes it on every route, only with
`--key`. Never re-key a gate by hand.

### The step `vk compile` and the kept Vulkan kit (m7-gatevk20a, m7-gatevk20afix1)

Without `MML_VK=1` the files of `src/pc/gpu/vk/` are empty translation units and every test that needs a Vulkan driver is
skipped, so no other check compiles the 2.0 renderer or its tests' C programs (mml1-2.0 at `e1ccf0837a` held a test program
that did not compile, and every gate was green). The step is `make pc-vk-compile` (`tools/pc/vk_compile.py`;
`docs/commands/pc.md`): the two kits, the `MML_VK=1` build with its shaders, the test programs through each test's own build
function, then the `MML_VK=1 MML_FSR=1` build (`ffx_loader.c` against AMD's kit, `tools/pc/fsr_link_test.cpp`); nothing is run, and `build/pc` is the ordinary build again afterwards.

**When.** A `tip` or `final` gate has the step when a changed path of `BASE..REV` is one of: `src/pc/**`,
`tools/pc/configure_pc.py`, `tools/pc/vk_*`, `tools/pc/fsr_*`, `tools/pc/fsr/**`, `tests/vk_*`, `pytest.ini`, `Makefile`,
`tools/tools.lock`, `.gitmodules`, the submodules `tools/imgui` and `tools/libchdr`, `docs/images/banner.jpg`, the files the
job image is made from (`tools/mjs/Containerfile`, `tools/mjs/entry.sh`, `requirements.txt`: its compilers and Python packages), the six tables of
`config/` that the configure step and the link read, or an input of the step's census at BASE or at REV (so a deleted or renamed one counts; the census of a
revision is read from `git archive`): its programs and test files, every header those or the renderer's sources include and every
module the tests import, however deep, and every file a test, such a module, the configure step or the step names in a string (a
table, a script). Before a build there is no compiler list, so the headers are read from the text
(`tools/pc/vk_inputs.py`: every `#include` line, whatever `#if` surrounds it; every file the name could mean; text that cannot be
followed selects every source). The step then compares that with what gcc, ninja and Python say they really read, and FAILS on a
file the selection would have missed (the game's own C under `src/` counts as the ordinary build's: the switches change no flag of it).
One thing in game C can break this link alone: a function or variable that takes an external name of the renderer
(`defined by both libgame.a and libpcrt.a`). So a file of `src/`, `include/` or `config/symbols.*` that holds such a name brings the step too
(`renderer_names`, `NAME_FAMILY`), and the step FAILS when `nm` finds a name in the renderer's objects or AMD's archive that this rule would miss.
Any other range of documents and game C has no such step. A revision that cannot be read: the step runs, and the gate says
so. The merge check (`tools/orch/mjs_checks.sh merge`: `tools/orch/mergetip.sh` and the automerge) asks
`vk_compile.py --needed BASE TIP...` in the job: per merged tip, what either side changed since the merge base; exit 0 runs
the step, 10 leaves it out, anything else fails the check. A commit gate never has it. It is a step of the gate's one job
(home half on the split route: unclassified checks stay home), never a job of its own.

**The kept kit.** Downloading the pinned kit and building its shader compiler took 35 s on the farm (fetch 3 s, build 32 s,
8 CPUs; MJS 261224-063409-5af0dc) and needs a network, which a job is not promised; so a finished kit is kept
where jobs already read their inputs: `/mjs/runs/mml-gamedata/tools-vkkit-<key>` (`<key>`: the 16 hex digits
`tools/pc/vk_sdk.py` makes of the two `vk` pins of `tools/tools.lock`; a `tools-*` name, which MJS keeps in the farm's
cache: "Data paths"). It holds the headers, the licences, the built compiler, `sdk.json`, the headers' pinned archive and
`SHA256SUMS`; no game data. `gate.py` reads REV's own `tools/tools.lock`, and when the store holds that kit it writes
`MML_VK_KIT_NAME=<name>` before the step and gives `run.py` `--vk-kit <name>` (image route only: one more `--input`, staged
into the job's folder `$GAME_WORK`); `tools/orch/mjs_job.py` does the same for a merge job, read once per key. The job
checks the kit before it takes it (its key against the lock, every file against `SHA256SUMS`, the archive against the
lock's sha256, every header against the archive, the compiler starts) and copies it into the job's own kit folder. A
refused kit is said and the kit is downloaded and built; without a kept kit and without a network the step is RED with one
sentence (`vk-compile: FAIL: kit: no Vulkan kit: ...`), never skipped.

**The kept FSR kit** (m7-gatevk20afix1): the same for AMD's kit, `tools/pc/fsr_kept.py`, `tools-fsrkit-<key>`, `MML_FSR_KIT_NAME`,
`--fsr-kit`. `<key>` is `fsr_sdk.py`'s identity: both pin groups, the bytes of `fsr_sdk.py` and of `tools/pc/fsr/*`, and the settings;
so REV's own script is run to name it. It holds the Linux build's records and files, the kit's unpacked MIT-listed source and the
licences. A job checks it against `SHA256SUMS`, every record's identity and checksums, and the licence rule.

After a change of a `vk` pin in `tools/tools.lock`, publish the new kit once, from a checkout at that revision (the name
exists only as a whole checked kit: written beside it, then renamed; a second publisher takes the first's):

    make pc-vk-sdk && .venv/bin/python tools/pc/vk_sdk.py keep /mjs/runs/mml-gamedata

After a change of any part of the FSR kit's key, the same with `make pc-vk-sdk pc-fsr-sdk` and `tools/pc/fsr_kept.py keep`, built in
the job image (its g++ makes the library): a job on the image route that keeps it in its own output folder, then a copy to the store.

Until then the jobs of that pin download and build it (`vk-compile: kit: downloaded and built in N s`; `fsr kit: ...`).

**Cost** (8 CPUs, kept kit; the ordinary build is moved aside and back, so the step costs the same whatever was built
before it, and nothing is built twice). Farm, MJS 261224-072010-696537 at `f3a1ce0292`: 241 s in a job that had built
nothing (kit 1 s, build 224 s, programs 15 s, restore 0 s), 291 s and 307 s after `make pc` on the same shared node
(build 271 s and 289 s; the same build, slower beside other jobs). Home, MJS 261224-052541-84d466 at `f726aabe61` (before
the build was moved aside): build 133 s, programs 11 s. A red step ends sooner (a broken program: 96 s to 133 s on the farm).
The FSR build adds most of a second build: 145 s before it, 273 s with it, in one job (MJS 261224-114346-47eb99: kits 4 s, build 133 s,
programs 11 s, fsr 120 s); 248 s in MJS 261224-124553-d71057; 509 s on a slower shared farm node (MJS 261224-133408-eac7cb: build 255 s, fsr 217 s).

**Not compiled by the step** (it can break and every gate stays green): `src/pc/win/vk_loader_win.c`, which only the Windows build
compiles (the job image has no Windows compiler). The step prints it on every run and names it in its result line
(`NOT_COMPILED`); any other `*.c` of `src/` that names Vulkan or `MML_FSR` and that neither build compiles is a FAIL.

### The step `windows build` (m7-wingate20a)

Cross-compiles and links the Windows PC port with `MML_VK=1` (`make pc-win-compile`, `tools/pc/win/win_compile.py`;
`docs/commands/pc.md`) in `tip` and `final` gates and in the merge check (`tools/orch/mjs_checks.sh`) whenever the range
or merge touches a Windows build input (`src/**` outside `src/logo/`, `include/**`, `Makefile`, `configure.py`,
`tools/tools.lock`, `tools/pc/win/**`, the `tools/pc/` and `tools/` modules `configure_win.py` and the build read,
`config/` tables and non-LOGO symbol files, `tests/pc_vkpresent.c`, `docs/images/banner.jpg`, `tools/imgui`,
`tools/libchdr`, `.gitmodules`, or the job-image files). Left out with a note (`gate: note: windows build left out ...` /
`orch-mjs ... note: windows build left out ...`) otherwise; an unreadable revision or Makefile fails closed.

It verifies all 25 built Windows programs (including `build/win/release/pc_game.exe`, `build/win/pc_game.exe` and
`build/win/pc_vkpresenttest.exe`): PE x86-64 format, clean import table with `kernel32.dll` and only Windows system DLLs
(never `vulkan-1.dll` or MinGW runtime DLLs), no `.dll` beside any program, whole PE binaries (`dist.py --check-whole`),
and complete input coverage (`judge_inputs` against `configure_win.py`, `ninja -t inputs` and `ninja -t deps`). It runs
nothing on Windows and removes `build/win` afterwards (unless `--keep` is set). The Vulkan kit uses the same kept-kit
lookup (`--vk-kit` / `MML_VK_KIT_NAME`) as `vk compile`; MinGW-w64 comes from verified `tools-bin` (`bin/mingw-w64`),
`${XDG_CACHE_HOME:-~/.cache}/mml1/mingw-w64`, or `tools/pc/win/mingw_install.sh` (explicit `MML_MINGW` is validated
strictly; a missing or broken kit is FAIL, never a skip).

### Gate routing

(The split route: optional since m7-dualpath1, `--route split`; the default is one plain job, "Gate jobs".)
(m7-gatecode1, user 2026-12-02 16:5x and 2026-12-09 08:4x.) `make check` reads the disc (the archive byte-compare, the disc
verify), so it runs in a home job; a gate's checks that read only code may run on the code-only route. A **commit** gate
whose revision has a code-only snapshot is one code-only job of `make check`'s code parts (plus a home half for the brief's
`--also` commands), unless the commit touches a packer input ("Commit gates" below). A **tip** or **final** gate whose
revision has a code-only snapshot (its own revision snapshot, else the split snapshot of its split digest) is two jobs (a
final gate three), each printed with its ID:

| half | route | checks |
|---|---|---|
| home | `--home-only`, the kind's size (`final`: `-c 4 -m 12G -t 2h`) | `make check` (whole), `make hygiene` in a `tip` gate (below), the pytest files `config/gate_pytest.tsv` does not class `farm`, `make mergetests-range`, every `--also` command, and for `final` only pc-san-test's disc part: `make pc-san`, `tools/mjs/sanparts.py disc` |
| code | `--code-portable` (m7-gatefarm2: a real `--portable` job, below), `gate.py` `CODE_SIZES`: `-c 4 -m 8G -t 45m` (a commit gate's code job `-t 30m`: the limit covers unpacking and hashing the ~623 MB of staged inputs, 273 s on big-box, plus a build from scratch); MJS may place it on the farm | `code build` (`ninja` on the code-only graph), `make pc-check`, `git diff --check`, claimslint `--range`, branchclash, the `farm`-class pytest files (`pytest (code)`) |
| suite (`final` only; m7-homeshrink1) | `--code-only` (an image job on the code-only snapshot, as `tip_test.py`'s code half; MJS may place it off the home hosts), `gate.py` `SUITE_SIZE`: `-c 8 -m 16G -t 3h` | `code build`, `make hygiene` (below), then the rest of `make pc-test` and `make pc-san-test` as `tip_test.py` `routed()` splits them: `make pc`, the 16 runtime programs, `pc_cardtest`, `make pc-san`, `sanparts.py code`, then both suites' function batches inside the job (`pc-functest`: `functest_farm.py --local`, the backend `make pc-test` uses in a job; `pc-functest (san)`: the same with `--san`): a job never submits children, so `gate.py` still only submits and returns |

The final gate's plan has three halves and one verdict (`gate.py --verdict`: PASS only when all three passed); `--route home` and
a revision without a snapshot keep the one home job with the whole suites, as before.
**`make hygiene` off home (m7-homeshrink1).** In a code-only checkout its one LOGO read failed: `untested_functional.py --check`
took LOGO's cpp flags through `configure.unit_compiler`, which checks LOGO's `files:` override against the C files of the
generated `build/us/logo.ld` (MJS 261209-094201-466a6d; every earlier step of `make hygiene` passed there). With
`MML_CODE_ONLY` set (both code entries set it) and a unit's link script absent, `untested_functional.unit_cpp_flags` checks the
override against the C files the tracked `config/splat.us.logo.yaml` names (`configure.splat_c_sources`) and merges the flags as
`unit_compiler` does: tracked configs only, no LOGO data moves (no snapshot change). The full override check still runs in
every home `make check`. `tests/test_untested_functional.py` shows the flags equal the home path's for every override.
It still never runs in the `--code-portable` code half: `make hygiene` also loads `config/lint_accepted.yaml`, whose entries
name their reviewer verdict files under `~/MML1/.team/`; `run.py` publishes those (`MML_VERDICTS`, `tools/mjs/verdicts.py`) only to
image jobs, never into a portable job's inputs (MJS 261211-175301-209541 on big-box: `no reviewer verdict file`). So a final
gate runs it in the suite half (an image job), right after the code build; a tip gate keeps it home; `tip_test.py`'s code half
(an image job) runs it.
A check that is not on the code list (an `--also` command included) stays home: nothing unclassified leaves home. Without a
snapshot, or when the check list names LOGO, the gate is one home job as before, with a `gate: route: home (...)` line saying why.
The code half runs the gated revision's own `tools/mjs/code_entry.py`, so `gate.py` and `tip_test.py` also route home when
that file is missing or does not accept the chosen snapshot's folder form (a revision from before m7-gatecode1 knows no split
snapshot: `gate: route: home (<rev>'s code_entry.py predates split snapshots; merge <integration branch>)`; m7-gateroute1).

**Commit gates (GATECODE-Q1 (b), user 2026-12-09; m7-gatecode1fix1).** A commit gate is one code-only job of `make check`'s
code parts: `code build` (ninja), `code payloads` (the 45 entries of `config/check.us.sha1` for `ROCK_NEO.EXE` and the 44
overlay BINs, `sha1sum -c`, at least 45 lines), `gprobe` (the -G tripwire), `absrefs` (the shift census), `functest_names`,
`dataclash` and `dualentry`, then the tab-split guard (below); the brief's `--also` commands go in a home half. The rest of `make check` (LOGO's SLUS_006.03,
the 205 rebuilt archives, the disc verify) can change only when a **packer input** changes, so a commit that touches one runs
the full home `make check` as before, and so does a revision without a matching snapshot. The packer inputs are ONE list,
`gate.py` `PACKER_INPUTS`: `tools/build_arc.py`, `tools/mmlarc.py`, `tools/disc/`, `tools/extract_ovl.py`,
`config/overlays.us.yaml`, `config/disc.us.yaml`, `config/check.us.sha1`, `src/logo/`, `config/splat.us.logo.yaml`,
`config/symbols.us.logo*`, `config/units.us.yaml`, `config/compilers.yaml`, `tools/maspsx/`, `tools/maspsx-patches/`,
`configure.py` and `Makefile` (the archive and disc edges' implicit inputs in `configure.py`, LOGO's sources and build
settings, the recipe), plus LOGO's per-revision inputs (`gate.py` `logo_inputs()`, m7-gatecode1fix2): the headers and
assembler includes LOGO's sources pull in, transitively (`logo_headers()`: `#include "x"` and `.include "x"`), every
`include/*.inc` (`macro_includes()`: `configure.py` makes each a dependency of every assembled object, LOGO's too), and the
tool scripts `configure.py`'s build graph uses, read from its own text, never a hand list (`configure_tools()`: each
module-level `tools/...py` constant such as `PSXEXE`, which packages LOGO's SLUS_006.03, `MASPSX`, `MERGEDEPS`,
`EXTERN_ABSOLUTE`, `SPLAT`; each module it imports at module level from `tools/`; and the `tools/` modules those import). A
`configure.py` that does not parse sends every commit home. `tests/test_gatecode.py` fails when `configure.py` names a tool
or `.inc` the classifier misses (its function-local, non-LOGO imports and mentions are listed there with their reasons).
The commit's paths are its diff against its first parent. The full `make check` stays required in the home half of every
tip and final gate, so a residual difference is caught at the tip at the latest. `tools/commitorder.py` (the pre-commit
hook) and `tools/commitgate.py` (reportlint [H6]) accept a code-only commit gate at a SHA only when its job argv is exactly
`gate.py`'s (`code_commit_gate()`) and the commit touches no packer input; commitgate counts it by its `gate: N/N passed`
line. Both commit-gate forms count (m7-homegate1): the home commit gate gate.py submits for a packer-input commit,
without a snapshot or with `--route home` (`home_commit_gate()`: exactly `make check` first, then `--also` commands, none moving
the tree; with the plan line of that plan at the SHA, or without one, the form before m7-gatecode1) counts at any commit by the same
summary line, red when `gate: k/N passed` has k < N. Every commit gate, on any route, also runs `tab-split guard`
(m7-toolfix20afix1) when the revision has `tests/test_gitrec_guard.py`: that file's scan of all of `tools/` and `tests/`, about a second, no BASE and no
pytest. A new tab split of git output fails the gate. A code-only gate without this step (submitted before it) still counts.

**Plans and the combined verdict (m7-gatecode1fix1; review of m7-gatecode1 r1, finding 1).** Before it submits anything,
`gate.py` writes the gate's plan to `.team/gate-plans/<task>-<kind>-<sha12>-<plan>.json` (`tools/mjs/gateplan.py`): task,
kind, revision, plan id (12 hex digits over task, kind, revision and each half's script) and each half (`single` for a
one-job home gate, else `home` and `code`) with its MJS key and check list; it fills in each job ID as its submit returns and
marks the plan `complete` after the last. Every job prints `gate: plan PLAN task TASK kind KIND rev SHA half HALF` first.
`.venv/bin/python tools/mjs/gate.py --verdict PLAN_FILE` reads each half's MJS record and log and prints one line per half and
`gate: combined: PASS|FAIL|NO VERDICT (plan ..., N half(s); M checks)`: PASS (exit 0) only when the plan is complete, its
halves are distinct, no job ID is named twice, and every half's job has the half's key, is `done` with exit 0, prints the
half's exact plan line and exactly its checks, each PASS or permitted WARN, and `gate: N/N passed` with the matching warning count; a failed half is FAIL (exit 1); an
incomplete plan (a submit that did not return), a missing or repeated job, a job of another revision or plan, or a half
still running is NO VERDICT (exit 2). A free list of job IDs is refused. The waiter line names every job of the plan.

**Tip tests on the code-only route (measured 2026-12-09, m7-gatecode1fix1).** Code-only probe MJS 261209-102502-17d548 at
20e6bb38ae on chris-lap-win11 (`-c 4 -m 12G`; no `disks/`, no `extract/`), every part exit 0:

| Part of pc-check / pc-test / pc-test-quick / pc-san-test | Code-only? | Run time |
|---|---|---|
| code build (ninja) | yes | 23 s |
| `make pc` | yes | 315 s |
| the 16 programs of `PC_RUNTIME_TESTS` (pc_selftest ... pc_launcher_demo, pc_xaplay `--dummy`) | yes, each | 0-8 s each |
| `pc_cardtest` | yes | 1 s |
| `pc_functest --list` (the batches themselves: host-run `functest_farm.py`, portable/image) | yes | 0 s |
| `make pc-san` | yes | 525 s |
| pc-san-test's controls, its 17 programs and the gte replay (`sanparts.py code`) | yes | 43 s |
| pc-san-test's wrappers and game runs (`sanparts.py disc`) | no: read `extract/` and the CHD | home |
| `make check` whole | no: archives, disc verify | home |
| `make hygiene` (since m7-homeshrink1) | yes | code half |

Farm measurements for the split tip test's home half include setup. MJS chooses placement.

| Home half | Farm job IDs | Elapsed time |
|---|---|---|
| Ordinary | `261214-185512-90ec41` | 15m21s, passed |
| Ordinary | `261214-201145-7fa783`, `261214-211053-ef0223`, `261214-211410-bf0e31` | All three timed out at 20m. The last was still in `make check` after submodule setup. |
| With pc-san-test | `261213-061152-073057`, `261213-143645-ee8101`, `261214-121758-cbdd6d` | 27m20s, 23m10s, 31m31s, all passed |

The ordinary limit allows more than twice the observed 20-minute cutoff for setup and the build.
`tools/mjs/tip_test.py` keeps no runtime program home (`HOME_RUNTIME` is empty). It requests home half `-c 4 -m 8G -t 45m`
(`-c 8 -m 16G -t 2h` with pc-san-test), code half `-c 4 -m 12G -t 45m` (`-c 8 -m 16G -t 90m` with pc-san-test).

**What each check reads (measured 2026-12-09, m7-gatecode1).** Code-only probe MJS 261209-094201-466a6d at 34f10413f6 on the
split snapshot (installed at a revision other than its producer; bootstrap 80 s, all checks 203 s, 4 cpus):

| gate check (source) | code-only? | evidence |
|---|---|---|
| `make check`: `sha1sum -c config/check.us.sha1`, ROCK_NEO.EXE + 44 overlay BINs (`Makefile` `check:`) | yes | PASS, 45 lines |
| `make check`: the same, LOGO's SLUS_006.03 + 205 rebuilt archives | no | not in the code-only graph (`configure.py`: `archives = []` and LOGO dropped when `--code-only`); the archives pack disc data |
| `make check`: `tools/disc/verify.py --bin build/us/MML.bin` | no | FAIL: `build/us/MML.bin not found` (the image needs `disks/`) |
| `make check`: `ninja gprobe` + `tools/gprobe.py` (-G tripwire) | yes | PASS (868 functions) |
| `make check`: `tools/absrefs.py --check` (shift census) | yes | PASS (3,813 sites) |
| `make check`: `functest_names.py`, `dataclash.py`, `dualentry.py` | yes | PASS each |
| `make pc-check` (`Makefile` `pc-check:`) | yes | PASS |
| `make hygiene` (`Makefile` `hygiene:`) | yes since m7-homeshrink1, in an image job | was FAIL: `tools/pc/untested_functional.py` read `build/us/logo.ld` (LOGO); now its `--check` reads LOGO's C list from the tracked splat yaml in a code-only checkout (above); a portable job lacks the published verdict files `lint_accepted.py` checks (MJS 261211-175301-209541) |
| `git diff --check`, claimslint `--range`, branchclash | yes | git and tracked files only (`gate.py` `steps`) |
| pytest files `config/gate_pytest.tsv` classes `farm` / others | yes / no | the table's own audit (game-free copy, no skips) |
| `make mergetests-range` | no | runs any selected test, `local` ones included |
| `make pc-test`, `pc-test-quick`, `pc-san-test` (`Makefile` `pc-test:`; `tip_test.py`, `suite.py`) | yes but pc-san-test's disc part | measured part by part in the tip-test table above (MJS 261209-102502-17d548); a final gate runs them as their parts (suite half), `sanparts.py disc` home |

So `make check` cannot run whole without disc data: its archive compare and disc verify need the home build. Since
GATECODE-Q1 (b) (user 2026-12-09) a commit gate runs its code parts on the code-only route unless the commit touches a packer
input (above), and tip/final keep `make check` whole in the home half.
Measured cost at one revision: home `make check` 155 s run time (MJS 261209-094132-e8ff3f, chris-ubuntu); the code-only route
is no cheaper per job (80 s bootstrap); its gain is placement off the two home hosts.

**Split snapshots.** A revision snapshot costs a full home build per revision. Its split part (the text assembly under
`asm/us/`, the full-disassembly `expected/split/` and splat's link metadata `build/us/*.ld` and `*_auto.txt`) changes only
when splat's inputs change, so it is published once per **split digest**: the SHA-256 of the `git ls-tree` entries at REV of
`config/splat.us.*`, `config/symbols.us.*`, `config/units.us.yaml`, `config/overlays.us.yaml`, `config/disc.us.yaml`,
`tools/split_asm.py`, `tools/expected.py`, `tools/extract_ovl.py`, `tools/mmlarc.py`, `tools/disc/` and `requirements.txt`
(`codesnap.SPLIT_INPUTS`; the payload bytes splat reads are fixed by the disc and checked by the extract recipe), **plus what
splat's C scan reads from each segment C file** (`src/main/`, `src/logo/`, `src/ovl/`; `codesnap.c_scan`): its `INCLUDE_ASM` and
`INCLUDE_RODATA` targets and the functions it defines, comment-stripped with splat's own patterns (m7-codesnapkey1, `SPLIT_FORMAT`
2). splat writes a `nonmatchings/*.s` only for a function the C still `INCLUDE_ASM`s, and the defined set feeds its
`undefined_*_auto.txt`, so a snapshot made where a function was already C lacks the `.s` a revision that still includes it needs
(MJS 261217-001645-0f5563: `Sound_stop_used_slots.s`, lane snapshot reused at mml1-1.0); format 1 keyed on the split inputs only and
is retired. Other C edits (bodies, comments, types, `src/pc/`) keep the digest. It holds no
compiled object, ELF, expected object or generated link script (`*.aliases.ld`, `*.symbols.ld`, `*.undefined.ld`): the job's
`ninja` rebuilds those from REV's own source (a fresh checkout has no `.ninja_log`, so ninja rebuilds every output it has an edge
for). The job recomputes the digest from its own checkout and refuses a snapshot whose name does not match it, then the usual
manifest and hash checks run. `run.py --code-only` uses REV's own snapshot first, then the split snapshot. Produce one, once
per digest, in a home job (about the cost of `make expected`):

```sh
.venv/bin/python tools/mjs/run.py REV --home-only -d -c 4 -m 12G -t 1h --key mml-codesnap-split-REV -- \
  .venv/bin/python tools/mjs/codesnap.py produce-split --rev REV
```

It publishes `/mjs/runs/mml-codesnap/split-<digest>/` (atomic, never replaced); `codesnap.py verify-split --rev REV` checks
the one REV resolves to. Before the C scan joined the key, 3 of 1,372 integration commits (2026-12-06 to 12-09) changed a split
input. Every promotion or demotion that adds or removes an `INCLUDE_ASM` changes it too. Until someone produces that
snapshot, code jobs use the plain route described under "Farm-first check".

The PC build needs the matching build's main ELF, so build/check PS1 first in
the same job, as above. MJS chooses the host. For asynchronous
use add `-d`, retain the printed id and use `mjs wait ID --timeout 3600` once. Logs and exit files live
under `/mjs/jobs/ID/`; `mjs ls --last 5 --json` supplies host and elapsed timestamps; use
`--since DUR` to bound a longer history.
MJS T5 (3e4a9d1 or later) is required. Each job clones into scheduler-provided
container-local `$TMPDIR`, checks out pinned
submodules from the share, applies tracked maspsx patches and links read-only
disc/tools plus `/opt/venv` as `.venv`. It runs `make extract` into local
scratch: configure can refresh extracted overlay/archive caches based on
checkout timestamps, so those caches cannot be linked to immutable share data.
The optional expected output is generated locally only when requested. It
exports `MAKEFLAGS` with `JOBS` and
`PC_JOBS` clamped to 1..16 from `MJS_CPUS`, covering the Makefile's explicit
Ninja limits. Commands that directly invoke Ninja must pass `-j$MJS_CPUS`
(with the project's 16-job ceiling). Splat and archive unpack workers also
follow the CPU limit. MJS removes scratch with the container on completion or
timeout/cancellation; `--keep` retains it for debugging. All generated outputs
stay local; share extract/expected snapshots are
available for cache measurements, never writable job outputs.

**Farm nodes: the scratch is NFS; the work tree goes to local `/var/tmp` (m7-farmtail1).** On the farm nodes the
container's `/tmp`, so `$MJS_SCRATCH`, is NFS (`stat -f`: nfs, 300 GB share), as is the job folder; `/var/tmp` is
the container's own overlay layer on local disk (~520 GB free). Probe 261214-230208-7ec180 (newfarm, make check
through the entry, before the fix) timed each phase with the entry's `mjs-entry-phase:` stamps: MJS start to the
entry's first line 352 s, inputs 6 s, clone 263 s, submodules 129 s, set-up (mostly the extract copy) 336 s, the
command 233 s, the EXIT trap's `rm -rf` 150 s, then 150 s more until MJS ended the job: 27 min in all for a
4-minute check, 5 min of it after the `mjs-entry: exit=` line. So the entry (`workbase`, `entry.sh --workbase
SCRATCH CAND...`) puts the checkout, extract copy, temp and cache in `mktemp -d /var/tmp/mml-entry.XXXXXX` when
the scratch's filesystem is a network one and `/var/tmp` is local, not tmpfs and has 30 GiB free, and removes
that folder on exit; on the home hosts (local scratch) nothing changes. The input checks (DUALPATH) are unchanged.
The four portable entries (`portable_code_entry.sh`, `portable_entry.sh` (pc-gte-unit), `portable_permuter_entry.py`,
`portable_pytest.py`) apply the same rule since m7-farmtail1fix1: each ships or reads `tools/mjs/game/entry.sh` and asks
its `--workbase` for the scratch (or, with no usable scratch, the job folder); on a network one the tree goes to a private
`/var/tmp` folder removed on exit, outputs still go to the job folder, and local scratch is unchanged. Farm figures
(438a277506): code half 261217-223852-921ac9 (big-box, NFS scratch -> `/var/tmp/code-work.*`) bootstrap 24.8 s, command
14.7 s, MJS run 47 s; the permuter search 261217-222203-221600 (newfarm, NFS -> `/var/tmp/permuter-work.*`) a 300 s
search, MJS run 309 s; pc-gte-unit 261217-215929-a39ff5 (big-box) MJS run 8 s; the pytest shard 261217-215930-f14221
(newfarm) found no usable scratch and a job folder the rule did not call network, so it ran there (MJS run 12 s). No
before figure on a farm node for the code half (the base probe 261217-223455-a9b380 was placed on a home host: bootstrap
51.2 s, command 26.9 s). After the fix (a763a7310b, newfarm): probe 261214-233540-3625b8 inputs 6 s,
clone 31 s, submodules 13 s, set-up 10 s, the command 134 s, cleanup 1 s (entry 195 s against ~1,250 s before), and
the gate 261214-233338-db121a make check PASS in an entry of 153 s; the job folder stays untouched by the entry. What
remains is MJS's side, outside the entry: 7-8 min from MJS start to the entry's first line (probe 491 s, gate 465 s;
before 352 s) and 81 s (probe) to 231 s (gate) from the trap's end to MJS ending the job (before 150 s). The job folder
then holds the staged `extract-*` (6,250 files) and `expected-*` (1,122) inputs although the entry verified and used
the home share's copies; their staging and copy-back on the NFS job folder is the lead for that rest (carried to MJS).

**After its exit line the entry returns (m7-entryhang1).** The t1051 merge gate (MJS 261215-012533-bef532, farm:newfarm,
rev 1c761f0404, before m7-farmtail1) printed `orch-mjs ... PASS` and `mjs-entry: exit=0` and then MJS had no exit status
for 13+ min until it was cancelled; mergetests had cut pytest off at its cap just before. So `tools/mjs/game/entry.sh` now
runs the command with `setsid --wait` and `MML_ENTRY_TOKEN=<random>` in its environment, and its EXIT trap (`on_exit`),
before any removal: prints one `mjs-entry: left behind: pid= ppid= pgid= sid= state= cmd= fds:` line per process that
sits in the command's session or carries the token (a child that called `setsid` keeps the token; one that cleared its
environment stays in the session; `(job-stdout)` marks the pipe MJS reads), SIGKILLs them (five rounds, then `MJS GAP:
cleanup: N process(es) the command left survived SIGKILL`), then removes the work tree in the background with its output
in a file, waiting at most `MML_ENTRY_CLEANUP_SECS` (default 300 s); past that it prints `MJS GAP: cleanup: removing the
work tree did not finish within Ns; exiting with the command's rc` and exits. The exit status stays the command's (128+N
for a signal), stdin and the outputs are unchanged. `entry.sh --selftest-run WORK CMD...` runs the same session, reap and
cleanup without the set-up (`tests/test_mjs_entryhang.py`).
Repro (a `setsid` child running `sleep 900` on the job's stdout): before, MJS 261215-023249-19c39f printed its exit
line at 02:38:25 and MJS ended the job at 02:53:24 (the child's 15 min); after, MJS 261215-030620-0cb7de printed one
`left behind` line for it (`fds: 1=pipe:[...](job-stdout)`), killed it and ended 15 s after the trap's `cleaned`
stamp.
m7-entryhang1fix1 (review of r1): the scan now also takes every process of the job's uid that holds a write end
(fdinfo access mode 1 or 2) of the entry's own stdout/stderr pipe or socket on any descriptor, the direct test of what
keeps MJS waiting, so `env -i setsid CMD &` (no token, new session) is caught; and the cleanup does no file step outside
/proc after the exit line (the rm's output comes back on a private pipe read with a 0.2 s timeout under the one deadline;
no log on scratch, no pidfile read in the trap). Still escapes: a holder of another uid (its /proc fds are unreadable), one
in a nested PID namespace, one SIGKILL cannot end (D state: `MJS GAP: cleanup: ... survived SIGKILL`), and a descendant
that kept no write end, left the session and cleared the token (it does not hold the pipe, so it does not hold MJS). An
entry stopped before it reads the command's pid (a signal during the command) scans the token and the job pipe only.
Repro (`env -i setsid /bin/sleep 300 &`, then `exit 3`): MJS 261215-043535-005033 printed `exit=3` at 04:43:32, one
`left behind` line for the sleep (`fds: 1=pipe:[...](job-stdout)`), `cleaned` at 04:44:14 (the work-tree rm) and MJS ended
the job at 04:44:19 with exit 3; the 300 s sleep held nothing.

## Code-only jobs

(Optional, not default since m7-dualpath1: no tool chooses `--code-only`/`--code-portable` by default except
`tools/mjs/tip_test.py`'s split suites; an explicit option for now.)

`run.py REV --code-only -d -c 2 -m 4G -t 30m --key KEY -- CMD ...` uses
a verified snapshot of that exact committed revision. It publishes the same
offline Git mirrors as a normal submission, then loads `tools/mjs/code_entry.py`
from REV. No image rebuild is needed. The entry clones the pinned source and
submodules, links only `.venv` and `bin`, verifies the submitted SHA256SUMS digest
and every manifest hash before installing outputs, and configures the default
matching US graph with `--code-only`. It creates neither `disks/` nor `extract/`
and never runs extraction. This applies when a snapshot resolves. For a missing
snapshot see "Farm-first check". A damaged snapshot fails closed. This is a plain container job
with the MML image, with `--game-data`.

Produce a snapshot once at REV in a **home-only** job:

```sh
.venv/bin/python tools/mjs/run.py REV --home-only -d -c 4 -m 12G -t 30m \
  --key mml-codesnap-REV -- .venv/bin/python tools/mjs/codesnap.py produce --rev REV
```

The producer runs the matching build and `expected`, then atomically publishes
`/mjs/runs/mml-codesnap/REV/` (temporary sibling + rename, never replaces a
completed snapshot). `manifest.json` records REV and every file's SHA-256;
`SHA256SUMS` also covers the manifest. The path/type allow-list contains:

* `asm/us/{main,ovl/UNIT}/`: generated text assembly and split stamps;
* `expected/split/UNIT/asm/` and its stamp: full code disassembly for target preparation;
* `expected/us/**/*.o`: expected ELF32 MIPS objects;
* `build/us/**/*.o`, `**/*.elf`, unit linker scripts and generated undefined-symbol lists:
  compiled/linked MIPS code and its link metadata.

The verifier rejects links, unlisted files, hash changes, non-MIPS objects,
binary text files and assembly `.incbin` references. Individual files are capped
at 64 MiB and the snapshot at 3 GiB. Raw EXEs/overlay BINs, rebuilt archives/discs,
`disks/`, `extract/`, `assets/`, RAM dumps and captures are excluded. Expected objects can include data sections.
Jobs that use a revision or split snapshot (preparation and execution) run with `--game-data`; the producers run `--home-only` (above).

LOGO is excluded from all four prefixes, including `build/us/logo*`: its data
assembly and ELF objects embed pictures. The code-only graph omits LOGO, and
explicit LOGO requests are refused with the normal `--private game-data` preparation
instruction. The permuter caller selects that home route for LOGO functions.
Binary validation rejects structurally valid TIM blocks and VAG/VAB/SEQ magic.
`tools/mjs/codesnap_audit.py --output FILE` runs in a private game-data job after
`make all expected`. It scans the `.data`, `.rodata` and `.sdata` sections of every
allowed main/overlay object and every PROGBITS section of a linked ELF (the linker
merges data into sections named after the unit), and records only sizes, offsets,
symbol names and window counts. Besides the headers above it looks for headerless
data in 4096-byte windows: pictures by the byte-position test (in code and word
tables a byte's value depends on its place in the word, in pixels it does not) and
sound by valid 16-byte ADPCM frames. The script's docstring has the thresholds. It
also measures itself on known data (MJS 261204-171136-6c1ee3):

| Control | Windows | Flagged |
|---|---|---|
| LOGO pictures, TIM headers skipped | 40 (14 of one repeated byte, which are skipped) | 25 |
| Disc textures (archive type 1) | 10,347 (292 of one repeated byte) | 9,547 |
| Disc VAB sound (archive type 5) | 5,769 | 5,562 (5,441 as ADPCM) |
| Code (`.text`) | 506 | 0 |

Windows are aligned to the section start; then gap windows (m7-toolcarry8) test one window
at each half step (offset 4096k + 2048) and one ending at the section's end, where they
overlap no flagged window and neither half is one repeated byte (a hit names its `window`:
`half-step` or `end`). The floor, exactly: a headerless run of 6,143 bytes or more
holds a whole window that is tested (or overlaps a flagged one), and so does a run of
4,096 bytes or more that ends its section, both subject to the exclusions above (a window
of one repeated byte, a gap window with a half of one repeated byte, are skipped). A run
of 4,096 to 6,142 bytes has no alignment-independent guarantee: it is tested only where
its offset puts a whole window inside it. A run under 4,096 bytes, and every section under
4,096 bytes, cannot hold a whole tested window and gets no headerless test (headers are
still found). The controls above count
aligned windows only. It also cannot see compressed data that looks like
neither, or a flat picture. Byte tables and scripts are flagged too: inspect each
candidate's symbols before publishing (a picture is one long unbroken symbol). The
audit also inventories old snapshot directories without changing them; pre-fix
snapshots must not be used for jobs that may leave home.

The 2026-12-04 embargo (code-only snapshots of main and the overlays stay home until
m7-codeentry1fix2 is approved and merged and the audit's candidates are decided) is lifted
(m7-gatecode1, 2026-12-09): m7-codeentry1fix2 was approved (review verdict APPROVE) and merged
into the integration branch at 873daa148d, and TILE-Q1 (b) (user, 2026-12-04) rules that map tile layouts
are code data that may go to the farm. MJS places code-only jobs.

Portable inventory: `pc-gte-unit` stages only its fifteen tracked source files;
plain function batches stage one verified native `pc_functest` and an embedded
stdlib runner; permuter/search sweeps stage one named function's code/objects
and the pinned tool closure, with no bulk-data sections. None stages
`asm/us/logo/**` or `expected/split/logo/**`. Sanitizer batches use one verified
native binary and their image, without `--portable`; reportlint uses small
staged `.team` text plus repository mirrors, also without `--portable`.

Plain and sanitized `pc_functest` builds use `--code-portable` whenever a
revision or split snapshot resolves. The staged tool layers carry libasan and
libubsan (the `tools-binutils-<sha>` layer, as `lib/<SONAME>`; m7-trynow3fix1). If the
snapshot is missing, lookup fails or the portable build
cannot deliver verified outputs, both modes use `--game-data`. When a snapshot
resolved and `--game-data` also cannot deliver, the build tries `--code-only`
(the disc-free image job on that snapshot) before `--home-only`. Only missing
private inputs (handled by `run.py`) or a failed private/code-only build
permit `--home-only`. Each fallback prints an `MJS GAP:` line with its reason.
Each route has a distinct key and retries an uncertain submit with that same
key. The host checks the binary, revision sidecar and inventory before reuse.
Both portable routes return these three files under `functest-build/` in the
job folder. The private entry gives its build user a writable output directory
there, separate from the verified inputs and temporary checkout.
Missing-input permuter preparation prefers code-only, then private game data.

The code-only graph skips extraction, splat regeneration, archive rebuilding
and disc edges. The ordinary graph is unchanged. `ninja`, `ninja expected` and
`tools/diff.py FUNC` work on the snapshot's code, including a linked comparison.
Run `ninja && ninja expected` first, then `tools/diff.py FUNC`: a fresh snapshot
has no `.ninja_log`, so the refresh must precede the comparison.
The code build/byte-compare portion of `make check` can use
`ninja && sha1sum --check --ignore-missing config/check.us.sha1`: it compares the
rebuilt code payloads present in this graph, **not** archive/disc files omitted
from it. Full `make check` (especially disc verification) still requires the
normal home route. A revision snapshot is pinned to REV; a split snapshot ("Gate routing")
serves every revision with the same split inputs.

Code-only submissions mention the exact snapshot/run subfolder, mirrors, bin
and accepted verdict inputs. They never reference a whole runs folder, parent
traversal or the baked disc entry. MJS chooses placement; do not add host pins
or `--home-only`. The existing source-only and binary-batch
portable commands use only their staged own-folder inputs. Portable permuter
compiler/tool wrappers use the worker's explicit `MML_PORTABLE_ROOT`, with no
parent-directory traversal; completed digest-marked work is reusable on rerun.
### Submit timeout

If the 300 s portable submit times out after MJS issued an ID, `run.py` prints it last on stdout and returns 0 for a detached submit or 124 for an unfinished attached wait.

`tools/mjs/run.py` publishes the revision and every pinned submodule to `/mjs/repos` before it submits. On a busy share that
alone can take several minutes. Tip tests in `tools/mjs/tip_test.py`, automerge and gate checks in `tools/orch/mjs_job.py`,
function-test and other maps through `submit_map` in `tools/mjs/suite.py`, and permuter jobs in `tools/permute_farm.py`
all call `run.py` through `tools/mjs/submit.py` (m7-submitwait1). Each try may take `MML_MJS_SUBMIT_TIMEOUT` seconds (default 1200).
A try that times out is reissued ONCE with the identical arguments and `--key`: MJS de-duplicates by key (an identical
`mjs run` or `mjs map` with a recent key returns the existing job or group, `mjs/db.py` `submit`/`submit_group`), so the
retry either reads back the job the first try queued or submits it. A second timeout is an error naming the key (retain
it; a later identical submit reattaches). Never raise the timeout to paper over a hung share: report it.

## Source-only portable kinds

FARMDATA-1211 keeps the existing package limits. Disc files and expected objects require the private image route.
The permuter packages one named function. Unknown closures remain nonportable.
Eligible jobs use plain `--portable`; MJS chooses house or farm placement. The explicit package allow-lists below still apply.

The allow-list has the source-only kind, binary-only function batches, and the
one-function permuter exception below:

| Kind | Command / caller | Inputs and tools | Scope |
|---|---|---|---|
| `pc-gte-unit` | `sh tools/mjs/portable_gte.sh`; `.venv/bin/python tools/mjs/suite.py pc-gte-unit` submits clean committed HEAD with `--portable` | Fifteen explicit tracked source/header/script files in `portable.KINDS`, archived from REV; standard `/usr/bin` shell, tar, sha256sum, cc and libc headers/libraries. No bundled compiler. | The GTE's 830 hand-derived checks. A zero-initialized test buffer supplies `ps1ram`; the test writes its own eight invented bytes. No game loader, replay arguments, RAM snapshot or normal PC configuration. |
| Plain function-test batches | `tools/pc/functest_farm.py`; user ruling 2026-12-02 10:3x | Exactly one `pc_functest-plain-<sha256>` executable from the committed repo C; clean hash/revision sidecar checked before staging, hash checked again in the worker. Python runner and its stdlib-only source closure are embedded in the command. No times file or runtime library is staged. | Synthetic PS1-layout inputs; no build, checkout, disc files, image tools or network shares in the portable worker. Plain `--portable` without `--image` or `--home-only`; Python >=3.10 and the binary's libc/libm ABI are required from the worker environment. Farm job `261202-122421-faef40` passed 15,152 checks on 2026-12-02 with Python 3.12.3 and glibc 2.39. |
| Sanitizer function-test batches | `tools/pc/functest_farm.py --san` | One verified `pc_functest-san-<sha256>` executable, opened from `$MJS_INPUTS`; embedded stdlib runner. | Plain `--image TAG` + `--input`, without `--portable` or `--home-only`. The build's content-tagged image supplies Python and sanitizer runtimes; no disc entry runs. MJS chooses placement. |
| `permuter` and sweep | `tools/permute.sh FUNC` / `tools/permute_farm.py FUNC`; fixed worker `python3 tools/mjs/portable_permuter_entry.py` | One imported or seeded `base.c` and compiled `base.o`, generated `compile.sh`/`settings.toml`, the named function's `target.s`/`target.o`, its pinned PS1 `cc1`, maspsx/permuter source and pure Python closure, native CPP/as/objdump plus their ELF loader/libraries. SHA-256 lists cover every file and are checked before extraction. | Both objects must define exactly the named function covering `.text` except GAS's zero alignment tail; no other executable section or bulk data. No whole-unit expected object is staged. The host caller always submits a preparation job, preferring a verified code-only snapshot, otherwise the private entry. Search uses `--portable --game-data --image TAG`. |

```sh
.venv/bin/python tools/mjs/run.py REV --kind pc-gte-unit --portable \
    -d -c 1 -m 2G -t 10m -n mml-gte --key mml-gte-REV -- sh tools/mjs/portable_gte.sh
.venv/bin/python tools/mjs/run.py REV --kind pc-gte-unit --portable --dry-run \
    -c 1 -m 2G -t 10m --key mml-gte-plan-REV -- sh tools/mjs/portable_gte.sh
.venv/bin/python tools/mjs/inventory.py REV
```

`run.py` selects a separate entry from the committed source bundle, without
the MML image or `/opt/mml/entry.sh`, and leaves placement to MJS. Jobs that
need the MML image or repository mirrors use the plain container route.
`git archive` selects only the audited kind's files;
`manifest.json` lists REV and every source SHA-256 (`compilers: []` for GTE),
and `SHA256SUMS` covers the archive, manifest and entry. The manifest-list hash
is passed in the scheduler command and checked before extraction. Staging is
hash-named under `${MML_TMPDIR:-~/.cache/mml-tmp}/mjs-portable`, with a private
folder per submission. MJS copies inputs when the job starts, so an accepted
submit retains its bundle and a sibling job receipt. The next source submit
prunes only bundles whose recorded jobs have a confirmed terminal result;
queued, running and unavailable results retain their inputs. Unconfirmed
submissions have no receipt: the submitting task owns their cleanup after it
resolves the retained key and confirms a terminal result. All runtime
source, compiler temporaries, HOME and outputs live in the job's own folder.
The job resets PATH to `/usr/bin:/bin` and uses no image venv, `/opt` tools,
shared mirrors/data/verdicts or network. Both house and farm runs use MJS's
native standard environment.
A source-only farm placement is unproved: `cc`, `tar` and `sha256sum` have not been measured there. A job may end in `MJS GAP: pc-gte-unit needs standard cc` (or the other missing tool) until MJS happens to place a successful plain `--portable` run on the farm. A house PASS proves the house path. The entry checks required tools and reports `MJS GAP: ... needs standard X` if absent. No image build or tool download is performed.

The source-only bundle builder rejects any member under `disks/`, `extract/`, `asm/`,
`assets/`, `expected/` or `build/` (also nested/case variants), the suffixes
`.bin/.cue/.chd/.iso/.img`, links, special files, duplicate/unlisted members
and escaping paths. The complete staged bundle must fit 2 GiB. Raw `--input`
is refused. `--portable` requires a known `--kind` and
its exact fixed command; arbitrary commands, arguments, maps, environment,
cwd, image overrides and post-commands are refused. Explicit `-c`, `-m`, `-t`
and `--key` are required, with at most 16 CPUs and 6 GiB. `--when` is refused
for every value, on portable and nonportable submits alike: MJS removed it (it
ignores it with a note) and MML never passes it. A new kind needs an
input/tool audit and boundary tests before it enters this allow-list.

### One-function permuter

Run `tools/permute.sh` on the submitting host. It submits a preparation job at
committed HEAD even when the host already has a complete build. That job imports
one C function, compiles its base object, checks its target against the expected
function and reports its score and both linked comparisons. It also computes
fingerprints and bundles the audited tool closure under
`/mjs/runs/mml-permute/pf-TOKEN/prepared`. A revision snapshot or the matching
split snapshot selects the code-only image route via `codesnap.resolve`;
otherwise preparation uses the private game-data entry. LOGO needs game data.
The split route rebuilds the expected objects and linked unit from REV's source.
Invalid inputs and failed linked checks remain errors. Preparation does no
search. The host then copies those built outputs into retained `--input` staging
and submits the portable search, its tools as the content-addressed layer
`tools-permuter-<sha>` (a second `--input`, [Tool layers](#tool-layers); m7-toollayers1). `--non-portable` keeps one combined MJS
preparation/search job.

The MJS Orchestrator's 2026-12-03 ruling keeps scheduler clients on the submitting
host: lightweight package/submit/wait/collect is submitting, while preparation,
builds and large-tree bundling are jobs. The host never compiles, runs the game
or reads disc, extraction, assets or expected trees. Jobs have no scheduler client
and must not hold resources while waiting for children. Both callers detect
`MJS_NODE` or `MJS_JOB_ID` and refuse exit 2 with the host-caller recipe before
preparation or submission. Do not install an MJS client into a job image.

`--seed FILE` replaces the imported `base.c` and compiles it to a fresh `base.o`
before scoring and fingerprinting. The bundle includes those exact source/object
bytes, seed SHA-256, base score and `.text` plus relocation fingerprint. The
portable worker checks the packaged object and seed, then recompiles and compares
its score/fingerprint before searching. Seeded sweep rows use this same client.

The portable entry checks the outer list digest, all outer hashes, the complete
archive manifest and the one-function boundary before extracting anything.
Its 96 MiB cap is far below MJS's 2 GiB limit and accommodates the native CPP,
binutils, shared libraries and Python source without permitting bulk game trees.
Second-function asm/objects, whole-unit asm/expected objects, disc paths/suffixes,
EXE/RAM images, links, unlisted members and oversized inputs are refused even
when listed in a supplied manifest. Only `package/target.s`, `package/target.o`
and `package/base.o` are allowed assembly/object paths; the assembly names one
function and both ELF32 MIPS objects contain exactly its text. Related switch tables are bounded.

Native CPP/as/objdump and their transitive libraries are copied during
preparation, including the ELF loader; generated wrappers use those own-folder
paths. The pinned static PS1 compiler, maspsx, permuter, its nested pycparser and
toml 0.10.2 are bundled and hashed. The fixed scorer uses difflib, so it needs
no native Levenshtein package. The native environment must supply x86_64 Linux
with IA32 execution, Python >=3.10, shell/bash, realpath and the Python standard
library. Nothing is downloaded at runtime. Missing/unbundleable requirements
fail as `MJS GAP: portable permuter needs X`. No `/opt`, `/mjs` share, checkout,
disc file or network service is read by the portable worker.
The search carries target.o, so it uses `--portable --game-data --image TAG` and its own staged inputs.

Before searching, the portable worker checks the base score and compiled `.text`
plus relocation disassembly fingerprint against preparation. It samples the
search process group's summed RSS (shared pages counted per process, conservative)
and records the peak in `job.txt`/`result.json`. Preparation defaults to 8 CPUs /
12G for its build; the CPU-bound search reserves the requested `--cores` (default
8) and `--search-mem` (default 2G, at most 6G), independently of build memory.
The 2G estimate for eight workers is not a measured eight-worker peak; the
initial two-worker measurement was 216 MiB. Size later runs from their recorded
peak, allowing headroom for the selected function and worker count.

```sh
tools/permute.sh FUNC --unit UNIT --time 2m --cores 2 --search-mem 1G --detach
# This prints the MJS preparation ID.
# Optional seeded start: add --seed /path/to/prepared-base.c.
# Wait/park on the preparation ID, then resume once on the submitting host:
.venv/bin/python tools/permute_farm.py --collect PREPARATION_ID --detach
# Wait on the printed portable search ID; collect its returned results:
.venv/bin/python tools/permute_farm.py --collect SEARCH_ID --out build/permute-result
tools/permute.sh FUNC --unit UNIT --time 2m --cores 2 --non-portable --detach
```

Without `--detach` the client waits once per submitted phase. A timed-out wait or Ctrl-C
retains the active job and its identity; it never cancels or resubmits it.
`--collect PREPARATION_ID` resumes the single requested search using an exclusive
submit marker and receipt; repeated collection reattaches that same search.
An uncertain submit leaves its key/input intact for reconciliation, rather than
issuing another submit. Keep staged `--input` files until the job has started;
this client retains them until confirmed terminal completion.
Staged inputs live in the submitting host's managed `mjs-portable` folder.
Search results
return under `/mjs/jobs/SEARCH_ID/work/permuter-work/result`, with the existing
package, `output-<score>-<n>`, score and hit-message format. No farm result uses
`/mjs/runs`. `--collect` validates scheduler state/exit, key, revision, function,
seed and the returned manifest; repeat collection is supported.

### The wait script of the test jobs (m7-smalltools20a)

`tests/test_servbot_config.py` runs the reviewers' wait commands with MJS's own `mjswake.py`, which no job image holds. `tools/mjs/run.py`
therefore adds `--input` with that file (the path is `WAKE` in `tools/mjs/gate.py`; read only, the file is MJS's) to every plain or
`--code-portable` job whose command names `pytest`, `mergetests` or `mjs_checks` (gates, `make mergetests-range`, merge jobs), when
`tests/conftest.py` at the submitted revision knows `MJSWAKE_SCRIPT`; an older revision submits exactly as before, so its keys stay valid.
The conftest names the job's `$MJS_INPUTS/mjswake.py` as `MJSWAKE_SCRIPT` (it hides every `MJS_*` variable from tests); the test looks at
the configured path, then there. Without a copy, or as root, it **fails**; it never skips. On a host without the file the submit prints
`mjs-submit: no PATH on this host` and the job's test fails.

### Private game inputs (F79)

| Submit through run.py | MJS declaration | Inputs |
| --- | --- | --- |
| Normal run or map, including `--game-data` | `--game-data --portable --image TAG` | Verified disc, extract and expected folders, entry, mirrors and verdicts |
| `--code-only` and code-portable preparation | `--game-data --image TAG` | Verified code snapshot including expected, no disc |
| `--code-portable` | Flagged preparation and flagged portable image job | Bundle, tool layers (`tools-*-<sha>`), base and submodule folders, and snapshot |
| Source-only GTE and binary function batches | Plain portable | Existing audited inputs only |
| Publisher or missing game index | `--home-only --image TAG` | Baked entry reads the home masters and runs make extract |

Image jobs use the compiler tree at `/mjs/data/mml/bin` (or its farm mirror), verified since m7-dualpath1 against the
published `tools-bin-<sha>` name (`MML_TOOLS_BIN_SUM`; "Data paths"). Reserve the published
`tools-bin-<sha>` input for portable jobs without an image. No job currently
stages it. Publishing it keeps the four-entry index readable by existing
clients, which validate all four manifests. Identical trees reuse the same
content-addressed directory across keys. Even a portable
image job would copy that entire tree at home. The code-portable child
uses its separate compact tool layers (`tools-*-<sha>`, [Tool layers](#tool-layers); a revision before
m7-toollayers1 still sends its one `code-tools` archive).

Run `.venv/bin/python tools/mjs/game_data.py --prepare REV` on the submitting host before first use. Wait for the printed
job ID via mjswake. For bootstrap, add `--check-first` to check the revision before publishing. Repeat to read names without submitting.
Re-run preparation after replacing a US disc file or dumpsxiso, changing the
mkpsxiso submodule pin, disc config or verifier, or seeing
`MJS GAP: game inputs missing (key K); fell back to --home-only (staged game entry, pinned names)`.
That job proceeds home on the verified entry with the pinned names ("Data paths"). Subsequent jobs use the private route
once the index exists. Makefile and directory metadata changes leave the key alone.
Refreshing `/mjs/data/mml/expected` or files in `/mjs/data/mml/bin` other than
`dumpsxiso` also leaves the key unchanged. The publisher operator must manually
re-prepare those inputs. A plain `--prepare REV` reuses the existing index.
Run the publisher's `--produce KEY` step in a fresh home-master MJS job with
the current recipe key and a new job key, then confirm the names with `--prepare REV`.
The producer serializes publication and removes abandoned payload staging directories.
The home worker runs make extract and compares the disc
files to the shared extract. It publishes plain directories under `/mjs/runs/mml-gamedata` by atomic rename. Each name ends
in the SHA-256 of its sorted SHA256SUMS. Existing names are verified and never replaced. MJS stages missing names only and
pins the newest three per prefix. Check `mjs hosts` for cache entries. Game data stays at home or in the private farm area.

The submitter stages the committed entry and verifier under `entry-<digest>` in the same store. Merge retries submit
from the integration checkout so the working directory and input names survive removal of the candidate worktree.
The private entry resolves each input from the home share or the farm's copy, verified ("Data paths"), links the disc
and bin, and gives configure a writable extract copy in scratch.
It skips make extract. The shared expected input is available at `MML_EXPECTED_MASTER`. Revision-specific expected objects
are still generated locally. The historical gate label “home” denotes the disc half. MJS chooses placement. Never combine
`--home-only` and `--game-data`. Neither git nor public artifacts may contain game data.

Native Windows `mjs_win.step(..., home_only=True)` marks CHD staging and
later gameplay using that staged disc. `run_remote.py` parity/zip stage the CHD;
`release_replay.py` stages it in setup and uses it in replay; `win_window.py`
stages it with game/first-look inputs and uses it in every launcher probe, and
`card_run.py` stages it for save and reuses it for Continue. Binary-only runtime
and card tests need no flag. Launcher probes always declare `home_only=True`,
including when they reuse the already-staged CHD with no new disc input.
The built executable's embedded launcher banner is committed project art.

### Portable jobs

Farm job listings expose command lines and `-e` values; pass any secret as a file through `--input`, never on the command line or in `-e`.

**Work tree in `$MJS_SCRATCH`, results in the job folder (m7-scratchwork1).** MJS copies back everything a job leaves in its
own job folder before the job counts as ended, but never its local scratch folder `$MJS_SCRATCH` (`TMPDIR=$MJS_SCRATCH/tmp`):
copying back a code half's ~14k work files took over 25 min after a 31 s command (261211-155914-dd654a timed out). So every
portable entry builds there: the code half (`portable_code_entry.sh`: `$MJS_SCRATCH/code-work` with the tool closure,
checkout, build, home, tmp, cache), `pc-gte-unit` (`portable_entry.sh`: `$MJS_SCRATCH/portable-run.*`), the permuter
search (`portable_permuter_entry.py`: `$MJS_SCRATCH/permuter-work`), plain function-test batches (`functest_mjs.portable_command`:
`MML_TMPDIR` and the times file) and the source pytest shard (`portable_pytest.py`: `$MJS_SCRATCH/source`). The scratch must
be an absolute, existing directory outside the job folder; else (an older MJS, a local run) the entry works in the job folder
as before and prints one stderr note. A rerun starts clean in both places. The job folder keeps only the staged inputs,
MJS's own log and what a reader fetches: the permuter's `permuter-work/.bundle` and `permuter-work/result/` (read by
`permute_farm.py` collect at `/mjs/jobs/ID/work/permuter-work/result`) and the function-test build's `functest-build/` (the code
entry names the job folder in `MML_PORTABLE_JOB`, and `functest_mjs.py --build-portable` writes there, not beside its checkout in the
scratch; m7-lane6land1, where m7-sanbuildfarm1fix1's portable build met this rule); gate, tip-test, commit-gate, checksummary and
function-batch verdicts come from `mjs logs`/`mjs status`, never from job-folder files.

Use plain `--portable` (user ruling relayed by the orchestrator, 2026-12-02
14:0x). MJS chooses placement: house capacity first, then possible farm overflow.
Retain the ID, actual placement, status/exit/reason and log. A successful
house run proves the staged path there; it is not a measured farm run.

The inventory helper performs read-only adapter-plan dry runs using the
current caller commands and invented payloads; it never invokes a worker,
legacy farm CLI, Windows process or replay. Its table covers these exclusions:

| Kind | Why it remains nonportable |
|---|---|
| Generic `run.py`, `suite.submit_map`, tip tests and `pc-test[-quick/-san]-mjs` make targets | The normal entry links disc inputs and always runs `make extract`. Tip and full PC suites also use the PS1 main/overlay ELF and generated symbols. |
| Function binary build / memory retry | Only the build reads disc-derived ELF/symbols. Timeout/lost/137 retries use the old 24G house path and the same verified binary. |
| Gate pytest shards / general tool pytest | A `class-farm` label does not prove source-only inputs. The normal entry extracts the disc. The audited `test_functest_portable.py` shard uses the separate image/input caller below; all other files still need individual input/import/subprocess audits. |
| Whole `make pc-check` / other PC unit programs | The current checker reads generated `build/pc/syms.ld` when present, the normal entry extracts the disc, and the normal PC build reads main/overlay ELF. Individual syntax or unit shards need their own closure audit. |
| PC build adapter | PS1 main/overlay ELF and generated linker symbols, plus shared result paths. |
| Linux and Windows release replay | Disc CHD, cards, game captures and endpoint hashes. Linux needs an outer MJS job; Windows uses the native Windows MJS adapter and cannot use Linux portable routing. |

Host-submitted `functest_farm.py --san` batches use binary-only image jobs
(`--image TAG` + `--input`, without `--portable` or `--home-only`).
They select the build's content-tagged MML image explicitly: Python,
libasan, libubsan, libc and libstdc++ come from that image, with no disc entry
invoked. The caller checks the image input files against the tested revision.
ASAN_OPTIONS and UBSAN_OPTIONS travel in the batch payload; workers disable
address-space limits and reject sanitizer reports even when a child exits zero.
Only the verified executable is staged. Builds and large retries retain their
existing routing. A real route proof must still record placement and exit.

Source-only pytest: from the host, run
`.venv/bin/python tools/mjs/portable_pytest.py REV`. The caller archives committed
source and submits one image/input job (no portable or home-only flag), using
the image's `/opt/venv`. Only `tests/test_functest_portable.py` is allowed:
its real reads are committed image recipe text and invented tmp_path files;
scheduler and build calls are mocked, and real workers use synthetic binaries.
MJS 261204-032149-ed6be2 proved 67 tests at 2f45c4986d on chris-compiler.
The caller prints its retained input directory and job ID; wait with mjswake
and collect logs. Stages live in `~/.cache/mml-tmp/portable-pytest/`; an accepted
submit writes the stage's receipt `job.json` (job id and key), and the next run removes only stages whose
job `mjs status --json` confirms terminal (`done`, `failed`, `cancelled`, `lost`). A live job (`queued`, `starting`, `running`:
the states MJS's job table uses before a terminal one) keeps its input quietly; an empty or unknown state, a failed status query
and a stage without a readable receipt keep their input and print a `pytest-shard: GAP:` line
(m7-carrysweep4fix1, m7-carrysweep4fix2; age is never a reason). Other test files are not authorized
by this proof. This is an image route, not a native portable Python closure.

Suite/tip split carry (farmmore1fix1): the host reused the sanitizer binary
from home preparation 261204-022608-bad492, and submitted it with committed
source to image child 261204-032213-b32503. `make -o pc pc-test-quick` failed
with exit 2 at `build/pc/pc_selftest: No such file or directory` (Error 127).
A function binary alone is insufficient. The remaining implementation needs
the complete runtime executable/data closure classified per program, separate
home preparation outputs, and a host aggregator that binds every child to the
prepared revision before publishing the suite/tip verdict. Existing suite/tip
callers retain their private monolithic route; this experiment is not a suite
PASS. Disc-backed CD/XA/data programs must keep their data and execution home.

`suite.py pc-gte-unit`, host-submitted plain `functest_farm.py` batches and permuter searches opt into portability. Sanitizer batches use the image route above. Existing tip/CI jobs use the explicit function-test backend within their own allocation. Generic `submit_map`, outer tip jobs, memory retries and replays retain nonportable routing. The same fixed GTE command may be submitted without
`--portable` for comparison; that comparison intentionally exercises the old
entry and its disc extraction, while the GTE test itself still reads no disc.

## Merges and gates

`tools/orch/mergetip.sh` resolves the lane tip in a detached worktree of the integration branch.
It commits the merge there and submits that exact SHA with `tools/mjs/run.py`. The key is
`mml-merge-<lane>-<sha12>`. Configure, Ninja, expected objects, `make check`, `make pc-check`,
`make pc`, `make pc-vk-compile` when either side of a merged tip touched what it compiles ("The step `vk compile`
and the kept Vulkan kit" above), `make pc-win-compile` when either side of a merged tip touched a Windows build input
("The step `windows build`" above; m7-wingate20a) and the selected pytest files run in the worker. Selection compares the committed
index to the merge's first parent. A release-list merge also runs the release smoke tests.
The controller holds both locks across `mjswake.py` and reads the scheduler record and log
before fast-forwarding integration. A hand merge during the wait causes a new candidate
and a new check. The merge log records the job ID. A failed check records its step and
pytest node IDs when available. A resolver conflict retains its index at `.team/orch/merge-conflict`.

`tools/orch/gate.sh N` uses the key `mml-gate-<N>-<sha12>`. Its worker runs the build,
gate pytest shards, PC tests and sanitizer tests in order. The controller rechecks HEAD and
tracked files before recording `GATE60 GREEN <sha>` for the push consumer.
Both jobs use `--game-data` because the project entry reads the disc. They request eight CPUs,
16 GiB and priority 50 (`PRIORITY` in `tools/orch/mjs_job.py`, the HAND MERGE recipe's value; m7-mergeprio1), ahead of
the coder gates, because integration or the push waits for the verdict. MJS leaves the priority out of its keyed-submit
comparison, so a key first submitted at the old priority 1 still reattaches. The merge timeout
is 90 minutes and the gate timeout is four hours. A confirmed infrastructure failure can use
one retry key ending in `-retry1`. An interrupted wait reuses the original key. The controller
submits from a fixed MJS directory and retains each key's pytest timing input under
`.team/orch/mjs-inputs/`, so a new scratch worktree or timing update can reattach to the job.

## Phase 4 adapters

`make pc-test-mjs`, `pc-test-quick-mjs` and `pc-san-test-mjs` refuse a dirty
worktree and submit committed HEAD with `make check; make pc-check; TARGET`.
Each uses 8 CPUs, 12G and a four-hour limit. Run ordinary `make pc-test` and
`pc-test-quick` inside MJS too. Make selects `functest_farm.py --local` explicitly
when `MJS_NODE` or `MJS_JOB_ID` is set, including `tools/ci_local.sh`'s pc-test step. Runtime and
function tests share that existing job's allocation; they never submit children.
For portable batches, run `functest_farm.py` directly on the submitting host.

**A coder's whole suite, parked (m7-homeshrink1; lane rule [C35]).** Whole `make pc-test`, `pc-test-quick` and `pc-san-test`
runs go through these targets, never as a raw `tools/mjs/run.py REV --home-only -- bash -c 'make ... pc-test...'` job: on a
clean committed HEAD with a code-only snapshot the target takes `tip_test.py`'s split route (a home half with only `make check`
and pc-san-test's disc part, a code half off home, the function batches as portable children from the host). The caller
submits, runs the host batches and waits, so it is itself a host job: start it as a Servbot job and park on it,

```sh
servbot job launch --kind local --task ID --cwd "$PWD" -- make pc-test-quick-mjs   # or pc-test-mjs, pc-san-test-mjs; prints jN
servbot park ID --job jN
```

from the lane worktree (`--cwd`: a Servbot job otherwise starts in `~/MML1`, the integration checkout, and tests its HEAD; seen in m7-homeshrink1, job j4981, cancelled) with nothing uncommitted (an untracked file counts: the target refuses a dirty tree, exit 2). Its log
(`~/.local/share/servbot/jobs/jN/out.log`) holds the `mjstest: route:` line, `mjstest: SHA <half> job MJS_ID` per job, the plan
path and one last line `mjstest SHA: PASS|FAIL|NO VERDICT (plan P)`; without a snapshot (or off a clean HEAD) the target falls
back by itself to the one home job and says so (`mjstest: route: home (...)`, then `mjstest SHA: WORD (MJS ID)`). A relaunch at
the same revision reattaches to the same keyed jobs.

House jobs use at most `--max-jobs` batches (default four), each with `-j`
children (default eight). Portable jobs use up to
`max_jobs * max(1, jobs // portable_cpus)` batches, capped by the function count:
the default is 32 one-CPU / 6G jobs. Packing remains longest-first using the
times file, so a dominant function does not accumulate shorter functions while
other batches have room. One pinned MJS preparation builds the executable and
discovers its registered functions under `/mjs/runs/mml-functest/build-TOKEN`.
The exported `.rev` sidecar and `.names.json` inventory bind the binary SHA-256,
revision, sanitizer mode and unique names. A cached binary is reused only with
both valid records; the host never executes `--list`. `make pc` ignores only
the entry's verified tool links before recording provenance; unrelated dirty
files remain errors. Both build modes follow the snapshot and private fallback order above.
The split route installs generated assembly and link metadata, then builds
REV's source and discovers functions inside the job. Build/discovery failure
reports NO VERDICT. Only a content-named executable is staged for children.
Default 4 GiB per-function address-space caps permit one child in each 6G
portable job (1 GiB reserved for overhead); smaller caps permit up to 16 children
within the same budget. A cap above 5 GiB uses the house path. No placement is
pinned. Dirty work, custom binaries or unavailable MJS stop host submission with
NO VERDICT / exit 2. Inside a job the caller refuses unless `--local` explicitly
selects its existing backend; `--local` also refuses outside a job. Make's test
targets and `san_test.py --functest-mjs` select that backend when either job
marker is set. This applies to sanitizer, nonportable and custom-binary invocations too. Compatibility
`--local-in-window` is inert.

The submitting host's `functest_mjs.py` adapter owns cleanup. Input copies
live under `${MML_TMPDIR:-~/.cache/mml-tmp}/functest-portable/`. Each submission
writes a sibling `.job.json` receipt with the key, confirmed group ID when
available, and submitting host/process. Input stays until every job in the
group is confirmed terminal. Interrupted or unconfirmed submissions retain
their copies; the next invocation on that host sweeps confirmed-terminal
receipts after the original process has exited. Live callers remain protected
while preparing retries. Queued, running, unreadable or unknown results stay.
For an unconfirmed submit, the submitting task must reconcile the recorded key
with MJS before removing its input; a key alone never authorizes pruning.

Nested submission is unsupported by design. A caller's exit 2 supplies no batch
verdict; use the host caller -> MJS preparation -> portable children shape above.

The same adapter removes `/mjs/runs/mml-functest/binary-*` house/sanitizer/retry
copies after their group is terminal. It removes `build-*` outputs only after
`stage_binary` has copied and hash-verified them; interrupted build receipts
are swept on a later invocation once the build is terminal and its caller has
exited. These are flat host-owned directories: the submitting host can unlink
worker-UID files through directory ownership. A permission failure prints the
retained path for that host's owner to remove, and a later invocation retries
the cleanup. Copies predating receipts require that owner to reconcile their
jobs before manual removal.

A batch PASS requires terminal scheduler success, exactly one strict worker
verdict and exact function-name coverage. Timeout (`reason=timeout`), lost jobs
and exit 137 get one retry within the overall deadline, on the nonportable house path with 24G (initial portable jobs use 6G; initial house jobs use 12G). There is no separate reliable OOM reason yet. A failed or missing worker
verdict cannot become a PASS. The adapter prints `pc-functest MJS[ QUICK]: PASS`
with group IDs and the full tested revision. Group IDs look like
`g261201-123456-abcdef`; job IDs omit the initial `g`.

`--only NAME` (repeatable) selects exact registered functions for a small proof.
`--non-portable` compares the same selection and binary through the house entry.
The binary-build worker checks the entry's three tool symlink targets before
excluding those exact paths in its private clone's Git info/exclude. Other
untracked or changed inputs still fail the clean-tree check; the pinned maspsx
patch is checked before and after the build, and the sidecar remains hash-bound.
Sanitizer batches use the build's runtime image, without relying on native
worker `libasan`/`libubsan`. Build logs include `ldd`; batch logs print Python,
libc, node and executable hash. A PASS establishes only the recorded placement.
The portable worker embeds the existing `functest_par` runner and its four
stdlib-only support modules in the command, retaining strict verdict parsing,
process cleanup and timeout reruns. It uses `python3` on PATH, never an `/opt`
interpreter path. Runtime scratch and timings stay in its own job folder.

Servbot tip tests use the merge priority (`--priority 50`) for both halves,
function builds, plain and sanitizer maps and retries. Coder calls default to
normal priority unless given `--priority N` or `MML_MJS_PRIORITY`.
Legacy `ci_local.sh` tip tests route `pc-test` and `pc-san-test` through their whole-suite `*-mjs` targets outside MJS and release their local build slot before a remaining tail of MJS waits; inside MJS those steps keep their local commands and retain the slot.
Function tests, PC builds and pytest shards charge `--deadline` from the
first MJS start in each wave through the last finish, sharing the balances
across builds and retries. Time with all jobs queued or starting consumes
`--queue-wait-cap` seconds (`MML_MJS_QUEUE_WAIT_CAP`, default 28800).
Exceeding it reports `queue wait cap exhausted`. The tip launcher's `--wait`
also excludes queue time. The retained scheduler verdict remains authoritative.

Servbot's `mjstest` command job and `tips.test` use `tip_test.py`. Its key
includes the full revision, a digest of the requested make steps and `--attempt N`
(default 0). Incrementing `--attempt` is the only way to rerun a revision
whose job failed for an infrastructure reason; pass the same attempt to launch
and check. Servbot supports `{attempt|0}` in both commands, so the orchestrator
passes `--arg attempt=N` when explicitly retrying. Relaunch
with the same arguments to reattach, including to a failed job; this never
silently replaces a failed run. The checker reads the retained `mjstest: SHA
plan PATH` or `mjstest: SHA job ID` line and queries the scheduler, independently of the waiter's exit
file: exit 0 PASS, 1 FAIL / final NO VERDICT / permanent check error (first output line is the summary/reason), 2 still running, 3 transient `mjs` client error (Servbot warns and retries). No notification hooks are installed, so duplicate notifications cannot
change a verdict. A dead waiter can be relaunched or checked after completion.
The orchestrator's local overlay must select this job type too.

```sh
.venv/bin/python tools/mjs/tip_test.py launch REV --steps check,pc-check,pc-test
.venv/bin/python tools/mjs/tip_test.py check REV --out-file RETAINED_OUT
mjs wait GROUP --timeout 14400 --result
mjs result GROUP --json
mjs status ID --json
mjs logs ID | tail -60
```

Read the scheduler's state, exit code and reason together with the log; a
waiter's exit alone is insufficient. `done` with exit 0 is success. A timeout,
lost record, failed/cancelled job, missing result, or an unconfirmed submission
is never success. The command adapters print `NO VERDICT` for missing scheduler
or result evidence and retain keys/IDs for reconciliation. Cancellation is
limited to IDs submitted by that invocation; an interrupted batch wait cancels
its own group. The tip waiter deliberately leaves its keyed job running so its
checker can recover the result.

For a single permuter search, use the client recipe in
"One-function permuter" above. `tools/permute.sh` executes that MJS client;
its worker count is `--cores`, and it has no `-j` or `--prepare` option.
The low-level preparation command is `.venv/bin/python tools/permute.py FUNC
--unit UNIT --prepare`, run inside an MJS job. The preparation and portable
search have separate resource limits and job IDs; read each with `mjs logs ID`.

`permute_farm.py` and the default `permute_sweep.py` client use MJS. They build,
prepare and search committed clean source in container-local scratch, then
publish a limited package and result under
`/mjs/runs/mml-permute/pf-TOKEN`. Retain the printed key, run directory
and job ID. `permute_farm.py --collect ID` verifies terminal scheduler success,
revision/function proof and a complete package before copying results locally.
An interrupted client retains these identities for the sweep's reconciliation
or repeat collection. No source promotion follows from a permuter score alone.
Timeout/lost/137 gets one retry under the overall deadline (disable with
`--retries 0`); the retry requests 24G. Unavailable MJS exits 2: report it
(the brief's item, what MJS would need), never fall back to a local permuter run (heavy jobs run in MJS only;
user 2026-12-01 22:11). Searches and sweeps keep
explicit limits and the sweep defaults to at most four concurrent clients.

`permute_farm.py FUNC --seed FILE` searches from a prepared start (a
self-contained permuter `base.c`, such as a permsweep batch seed) instead of
the imported one. The client retains it in the
job's own run folder (`pf-TOKEN/seed/base.c`, mode 644) and records its
sha256 in `request.json`. The worker refuses a missing, changed or symlinked
seed. The shared caller/house preparation replaces `base.c`, recompiles a fresh
`base.o` and scores the start before packaging both into the portable input.
`compile.sh`, the settings and `target.o` stay the submitted
revision's. `job.txt` and `result.json` name the seed hash, and `--collect`
checks it against the request.

## Portable jobs

Bare portable jobs use audited inputs in their own folder. Jobs carrying disc data or expected objects use the
[private image route](#private-game-inputs-f79). The adapter selects the image and inputs. Caller-supplied portable
options and arbitrary inputs are refused on the generic route.

**Gate code halves (m7-gatefarm2).** `run.py REV --code-portable [--code-ref SHA]... -c -m -t --key -- CMD` (what
`gate.py` submits for a code half, tip/final and the commit gate's code-only job) is a real `--portable` job whose only
`--input`s are its staged folder, its [tool layers](#tool-layers), the thin bundle's `code-base-<SHA>/` and the
`code-subs-<SHA>/` submodule archives (below) and the verified code-only snapshot
(`tools/mjs/portable_code.py`): `code-<DIGEST>/` (REV's `portable_code_entry.{sh,py}`, a manifest, `layers.txt` and a
`git bundle` of REV and the `--code-ref` tips; DIGEST hashes its SHA256SUMS; no tools, no submodule archives), one folder per
tool layer (`tools-python-`, `tools-venv-`, `tools-binutils-`, `tools-psxcc-<sha>`; every ELF needs at most glibc 2.39), the
base and submodule folders and the verified code-only snapshot folder. **Preparation is an
MJS job (m7-gatefarm2fix1):** run.py publishes REV and the tips to the job mirror and submits ONE `portable_code.py prepare`
job on the code-only route (REV's checkout in the MML image, no disc; `-c 2 -m 4G -t 30m`), keyed
`mml-codeprep-<rev12>-<hash of format, REV, tips, command, snapshot, image tag>`, so the same submission again is a key hit on
the finished job. That job runs the publication guard's tip layout rule (`check_hygiene.py --pre-push`) for REV and the
independent tips (`git merge-base --independent`). Comparison refs reachable from another bundled commit are history,
still present for branchclash even when their old tree layout would fail today. REV always gets checked, including
when it is an ancestor itself. Branchclash lists the nine stable coder branches, excluding transient batch and tip trees.
The job then builds or reuses each tool layer from the image's tools ([Tool layers](#tool-layers)), writes the bundle,
`code-<DIGEST>/` (with `layers.txt`), the submodule archives `code-subs-<SHA>/` and the thin bundle's base `code-base-<SHA>/`
into its own per-key folder `/mjs/runs/mml-codeprep/<key>/` (the layer folders and their `index/` beside them) with its record
`record.json` there, and writes nowhere else; it submits nothing. **Farm-safe output (m7-prepfarm1):** the host creates
that folder empty before `mjs run` and the command names it (`prepare --out /mjs/runs/mml-codeprep/<key>`), because on the farm
a job may write only the `/mjs/runs/<folder>/<subfolder>` paths its command names, and a missing one would fall back to the
whole `mml-codeprep` folder (over the 4 GB per-job limit: home only). At home a layer another key folder already holds (same
fingerprint, its recorded sources unchanged) is hard-linked into this key's folder, not rebuilt or re-hashed, so disk use stays
one copy per layer (the index records each source's size, mtime and executable bit, the bit the tar's member mode follows: a
permission-only change is a rebuild; index format 2, m7-toollayers1fix1; a format-1 index record is never reused). Prep
records (m7-lane3land1): format 1 (`prep/<key>.json`, shared `code-*` folders) is unsupported and never read. Format 4 (tool
layers, base and submodule folders) is what this revision writes. `portable_code.collect()` still accepts the records an older
revision's own committed `prepare` writes in the job: format 2 (one `code-tools-<SHA>/tools.tar`) and m7-thinbundle1's format 3
(that closure plus base and submodule folders) through `collect_closure()`, their jobs keeping that revision's argv form, the
tools folder's name in the layer-set slot (`argv_slot`); a lane3 revision's format 3 (layers, no base) reads as layered. The
format is part of the key, so a format change is always a new preparation job. The host waits once (`mjs wait ID --timeout
3600`), reads only that record, the few-hundred-byte SHA256SUMS and layers.txt and file names and sizes (`portable_code.collect`:
each listed layer must be a plain folder holding only `layer.tar` of the recorded size), and submits the portable job with those
inputs plus REV's reviewer verdicts (above). A failed or unfinished preparation job, a missing record or a missing or mismatched
artifact prints `MJS GAP: portable code preparation ...` and exits 2 with nothing submitted (rerunning the same submission reuses
the job by its key; a failed key needs a new revision). The host never stages, scans or checks. The job argv names only base
names: `sh code-<DIGEST>/entry.sh code-<DIGEST> DIGEST layers-<SETSHA> SNAPSHOT CMD...`, SETSHA the sha256 of `layers.txt`
(the layer folders are inputs that file lists; an older argv with `code-tools-<SHA>` in that slot still parses for
commitorder/commitgate); the base and submodule folders are inputs the manifest names. **Thin bundle (m7-thinbundle1, MJS F73):** the host picks a base
commit (`portable_code.base_commit`: the newest first-parent commit of the merge-base of REV and the integration branch that was
committed before 00:00 UTC of that merge-base's day, so every REV whose merge-base is from one day shares it and a new base
appears about once a day, not per merge; it is part of the preparation key, `prepare --base`), and the preparation writes
`code-base-<sha256 of base.bundle>/` (a full bundle of that commit, `base.json`, SHA256SUMS) beside `code-<DIGEST>/`, whose
`repo.bundle` is then thin (`^BASE`: the day's merges and the lane's commits, a few MiB). One base per base commit (m7-thinbundle1fix1): `git bundle`
bytes differ between hosts, and a farm preparation sees only the folders its command names, so the submitting host resolves
the commit's ONE canonical folder from metadata alone (`portable_code.canonical_base`: the pin `/mjs/runs/mml-codeprep/bases/<commit>.json`,
else the oldest complete `<key>/code-base-*` of that commit, then pinned) and names it on the preparation's command line
(`prepare --base-from FOLDER`, which MJS mirrors); the job hashes it and links or copies it into its own key folder (missing or
wrong: the preparation fails, never a fresh bundle). REV's own `portable_code.py` parses these options, so the submit names `--base` and `--base-from` only when REV's copy defines them (`run.prepare_options`): an older argparse would take the unknown option as the start of the trailing command and fail the job on `required: --snapshot ...`; such a REV gets a full bundle. With no base yet the job bundles one and the finisher pins it
(`publish_base`: the pin is created by a hard link, so the first publication wins). Two preparations of different keys submitted before the commit had a pin each bundle a base (other bytes on another host); the later finisher then submits neither its own base nor its own stage: `run.winning_base` takes the pinned folder and `portable_code.rebase_stage` writes a new content-named `code-<DIGEST>/` beside the old one whose manifest names it (the thin bundle needs only the commit's objects, which every base bundle of it holds; the old stage is never changed), so one base per commit reaches the farm (m7-thinbundle1fix2). The key holds the base commit only;
the submit adds the base folder as an `--input` and the manifest names it (the argv is unchanged). The pinned submodules' `git archive` tars (about 42 MB, the same for every job until a pin changes) move the same way into `code-subs-<sha256 of its SHA256SUMS>/` with `subs.json` (paths, commits, tree ids), reused by identical `subs.json` and linked across key folders; the entry checks every hash in it (missing: `MJS GAP: ... submodule archives ... missing`). What stays per job, not content-named, is `code-<DIGEST>/`: the thin bundle, the manifest, `layers.txt` and the two entry files (well under 1 MB). Every content-named folder obeys MJS
F73 (a `<prefix>-<64 hex>` folder is sent once and never re-checked): its name is its content (`code-<DIGEST>`'s SHA256SUMS
lists every file, the bundle included), it is written by rename only and never rewritten (each tool layer too: layers.publish keeps an existing complete folder). The entry fetches the base first (its sha256 must equal its folder
name), then the thin bundle (git checks the prerequisites); a missing base is `MJS GAP: portable code half: thin bundle base
... missing` (exit 2), a corrupt or wrong one an error (exit 2), never a PASS. A manifest without a base (an older revision's
entry, or no integration merge-base) clones from a full bundle as before. Disc-free: the bundle and archives are committed source (the repo never holds game data, golden rule 1), the layers hold
tools only, and the snapshot is codesnap's verified allow-list (TIM/VAG/SEQ scan, no LOGO). The entry checks every hash (each
layer folder: plain, only `layer.tar`, its sha256 the name's), assembles the tool tree from the `tools-` layers, refuses a
manifest whose layer list differs from `layers.txt`, clones REV from the bundle, re-creates the submodules from
`code-subs-<SHA>` by tree id, installs the snapshot and runs CMD on the code-only graph; a standard tool the
host lacks (`gcc`/`cc` for `make pc-check` and pytest, glibc older than the closure needs, the shell tools its preflight names:
every tool `portable_code_entry.sh` runs, `cut`, `rm` and `mkdir` included) ends
`MJS GAP: portable code half needs standard X` (exit 2), never a PASS. `--code-only` (the image route) and `--route home`
keep working unchanged.

MJS copies back changes in the job folder. Leave only what the caller needs. The portable code entry removes its
`code-work/` checkout, builds and tools on exit, including errors and trapped HUP, INT and TERM, preserving the status.
Write selected results directly to a sibling such as `$MJS_INPUTS/dash-out/functions.csv`. Leave staged inputs untouched.
Logs remain available through `mjs logs`. If MJS reports a failed work-folder copy after exit 0, `gate.py --verdict`
prints `copy-back stop after a PASSing command` separately. The failed job still cannot pass the gate.

### Tool layers

**Tool layers (m7-toollayers1; user 2026-12-11 22:5x: keep the tools on the farm network, never re-upload them).** A portable
job's tools reach it as stable content-addressed `--input` folders (`tools/mjs/layers.py`). MJS's two rules (MJS
Orchestrator 2026-12-11 22:5x, MJS README "Input files"): (a) a layer folder holds only plain files and folders, no link or
special file (a folder holding one is not cached and goes with every job): ours hold exactly one regular file, `layer.tar`
(links inside a tar would be allowed; none are written); (b) the folder's name `<prefix>-<64 hex sha256>` changes when its
content changes and only then: the sha256 is `layer.tar`'s, and the tar is deterministic (sorted members, mtime 0, uid/gid 0,
no owner names, mode 0755 or 0644, no compression). MJS keeps one farm copy per name (and one per home host, F78) and reuses it
for every later job naming it; F79 (LIVE 2026-12-11 23:2x) keeps entries named `tools-*`, `sub-*`, `split-*`, `code-tools-*`,
`code-base-*`, `code-subs-*` for good (the newest 3 per pattern) and uploads them ahead when a queued job names them. A
per-submission folder (`code-<DIGEST>/`, a permuter `permuter-<DIGEST>-*/`) is not pinned and needs no pin.

| Layer | Content | What changes its name |
|---|---|---|
| `tools-python-<sha>` | the venv's base interpreter `py/bin/python3`, its standard library (no tests, Tk, curses, readline), `libpython`, the non-glibc libraries they load (`lib/`) | a new Python build or image system libraries those load |
| `tools-venv-<sha>` | the venv's `site-packages` and the libraries its native modules load that the python layer does not carry | a package added, removed or bumped (`requirements.txt`) |
| `tools-binutils-<sha>` | ninja, make, git, configure.CPP's cpp (driver and cc1 under `sys/`), the `mipsel-linux-gnu-*` binutils, their libraries, the gcc sanitizer runtimes libasan/libubsan as `lib/<SONAME>` (m7-sanbuildfarm1fix1) | an image tool upgrade |
| `tools-psxcc-<sha>` | the PS1 compilers `bin/gcc-*/` only (never `bin/pcsx-redux`, the BIOS) | a compiler added or changed |
| `sub-<path>-<sha>` | `git archive` of one pinned submodule's commit (`/` in the path as `--`); `layers.sub_layer` builds it, but since the lane3 landing (m7-lane3land1) the code half takes its submodules from m7-thinbundle1's one `code-subs-<sha>` folder instead (below), so no current job names a `sub-` layer | the pin moves |
| `tools-permuter-<sha>` | the portable permuter's tools: the unit's `cc1`, relocated cpp/as/objdump with their loader and libraries, maspsx, the permuter, toml, `macro.inc`, `permute_guard.py` | a tool, compiler or the extern rewrite the unit needs changes |

The code half's four `tools-` layers are built in that order; a library an earlier layer carries is not repeated. Every ELF
in them needs at most glibc 2.39 (the farm's), checked when built and again in the job. A built layer is cached by name: an
index `index/<layer>-<fingerprint>.json` (fingerprint: each source's archive name, resolved path, size and mtime, plus the
library names earlier layers provide) records the folder name and the stat list of every source after library closure. A later
preparation whose sources still stat the same reuses the folder (or hard-links it from a sibling key folder at home) without
reading or hashing it; only a miss reads, closes, tars and hashes. The permuter's layer is cut from its audited closure in the
preparation job (`portable_permuter.build`: `layer.tar` beside the per-function `source.tar`, the manifest naming the layer
and its file list); the host's `portable_permuter.submit` moves it into `~/.cache/mml-tmp/mjs-portable/tools-permuter-<sha>/`
(kept when already complete) and passes it as a second `--input`; the worker checks the layer against its name and every
member against the manifest hash before writing any file. Measured upload per submission: see the m7-toollayers1 report.

The remaining direct adapters retain their historical filenames:

- `pc_farm_build.py` builds clean committed HEAD on MJS, verifies hashes and
  full clean-revision sidecars, then fetches regular PC programs and linker
  symbols. Dirty, unavailable, inside-MJS and Windows builds use local nice
  builds. The image has no MinGW. `--collect ID` can recover a retained build.
- `gate_pytest_farm.py --out DIR FILE...` accepts classified pytest files and
  shards them into at most four MJS jobs. Each worker publishes revision, file
  list, pytest log, JUnit and exit 0/1. Missing evidence gives no verdict; rc 1
  fails the gate. Timeout/lost/137 gets one bounded retry with 24G. The shell
  gate runs its pytest shards inside its MJS job. This adapter can also submit
  shards separately.
- `san_test.py --functest-mjs` uses MJS function batches for its function-test
  portion; `pc-san-test-mjs` runs the entire sanitizer suite in one container.
  Checksummary and CI recognize the MJS target names and retain group/revision
  evidence.

Per-function timings from remote batches are currently container-local.
Result retention, walk/card migration and autodecomp draft/score migration
remain separate work. The old farm implementations in these Python modules
are reachable only through explicit legacy test entry points; production CLI
paths never invoke them.

MJS T8 supplies durable `--notify-cmd`, `--notify-group-cmd`, `--notify URL`,
`mjs result GROUP`, and `mjs wait GROUP --result`; this adapter chooses keyed
reattachment instead of notifications. T5 supplies container-local TMPDIR/HOME,
unbuffered Python, four-hour default limits and scheduler result pruning.
Private publication refs and retained permuter results still need a retention
policy; do not prune them while a queued job or collection needs them. The
remaining retired adapters and integration work are listed in the task report.

Rootless Podman normally exposes uid 0 inside the container, mapped to the host
user. The entry transfers only scheduler-local scratch to uid/gid 1000, then
uses setpriv to run the build as that unprivileged container user. Docker
already supplies uid 1000. This makes read-only input/test checks effective on
both hosts. Only the explicit offline mirrors are marked safe for Git when
their mapped ownership differs from the job user. The MJS wrapper retains
responsibility for writing scheduler results outside the build process.

Application results (permuter, build and pytest) use fresh unpredictable run
directories with mode 1777: rootless Podman's build uid maps to a different
host uid, so host-owned mode 775 directories cannot accept its publications.
The sticky bit protects host-owned request files, which are mode 644. Workers
publish new result directories as 755 and regular evidence as 644 (programs
755), so the submitting host can collect them. Existing runs are never chmodded
to enable a new job; their scheduler and revision proof is still required.

## FUNCTIONAL census with live holds

Submit `.venv/bin/python tools/mjs/fnlcensus_job.py [REV]` from the host
(m7-censustool3). This runs `fnlcensus.py REV --md --holds --why` in one plain
image job. The caller snapshots `servbot ls --json`, retains only live task
identity/state/role/brief/lane fields, resolves worktree lane aliases, guards
the live code briefs with reportlint_job's text-only guard and stages their
bytes with the snapshot in one `--input`. `--tasks FILE` replays a saved
snapshot (a guarded `.team/*.txt` file); `--tree DIR` chooses the source repo;
`--dry-run` prints the plan without staging or submitting.

The wrapper imports reportlint_job's publish, staging, guard and terminal-state
cleanup helpers. The plan selects the integration branch, existing branches in the census default
lane list and branches named by live tasks in `run_lane` or `lane`. A live task whose
names are no local branch (a queue lane such as `lane1`) plans the branch checked out in
its `worktree` instead, as `fnlcensus.resolve_lanes` does, and gets that branch as its
`run_lane`. A task lane that neither resolves prints `note: planned lane X has no local
branch`; the caller also prints a `note:` for each other worktree branch it skips. The selected tips, census REV and tool
HEAD go under private `refs/mjs/fnlcensus-<hash>/...` refs in `/mjs/repos/mml.git`.
Before publication, tips already ancestral to the plan's pinned integration
tip are excluded: they contain no unmerged work. The output lists each excluded
lane and its SHA as `excluded: merged into master`. Every remaining planned
branch must publish at its recorded SHA; a refused or moving
branch fails setup rather than silently losing promotions or effort. The key
includes all tips, normalized task data and guarded brief bytes. Identical
submissions reuse their key. A brief that changes during staging is refused.

The entry fetches these refs into an isolated checkout, maps the task briefs
to the staged copies and supplies explicit pinned `--lanes NAME=REF,...` and
`--tasks` inputs. It never invokes Servbot, an MJS client, a compiler or disc
extraction. Placement is `--image` plus `--input`, with neither `--portable`
nor `--home-only`; resources are `-c 1 -m 2G -t 30m`. Output is bracketed by
`fnlcensus-job: begin` and `fnlcensus-job: exit=N`, with the census and tool
SHAs preceding it. Read it with `mjs logs ID`.

The shared staging layout lives under `~/.cache/mml-tmp/censustool3/` (its input
folder keeps reportlint_job's `reportlint-<hash>` basename). Keep it until MJS
confirms the job has ended: the next submission sweeps confirmed terminal
jobs; a failed or ambiguous submit retains its inputs. Codex callers launch
the one `mjswake.py ID` waiter through their task's Servbot job and park.
Synthetic controls and the historical backlogplan4 acceptance contract are in
`tests/test_fnlcensus_job.py`.

## Report lint in MJS

Since SESSLOG-Q1 (user 2026-12-07 22:0x) the report lint runs in the pane (`tools/reportlint.py REPORT --brief BRIEF
[--pre-review]`, about 5 s; "What runs where" above); this MJS route stays for the dispatcher's review-lint job (Servbot
`review_lint`, on in the tracked `config/servbot.yaml` since m7-slmjs2) and for anyone who wants the staged, clone-side run.
Servbot runs the review-lint submit in a detached process (m7-lintasync1, Servbot branch `m7-lintasync1`): the dispatch pass
returns at once and the review prompt names the output file `<Servbot data dir>/reviewlint/<review>.txt`, which gets `exit:`,
`job: <MJS id>` (or `job: -` and an `MJS GAP:` line) when the submit ends, plus the `review-lint ... job=` event; the prompt
gives the reviewer one wait (`tail --pid=PID`) if it has not ended yet. A live run, or an ended one with a job id, is reused when
the review is given out again; one without a job id (a failure or the 600 s timeout) or a dead one starts again (same
`mml-reportlint-<hash>` key: the same job). The background run's specification `<review>.run.json` is written once, before
the spawn, and never rewritten; its pid goes in `<review>.pid.json`, both by temporary file and rename (m7-lintasync1fix1). A run
that cannot read or parse its specification still ends with `exit: 125`, `job: -` and an `MJS GAP:` line.
Measured 12-11: the plan step takes about 1 s; the rest is `publish()`'s pushes to `/mjs/repos/mml.git` (25,000+ `refs/mjs-expired/*` refs over NFS; `git for-each-ref` there alone took 2 min 40 s), 2.5-14 min a
submit, five of 47 killed at the timeout.
A parked task's waiter (`servbot job launch --kind local -- python3 .../mjswake.py ID`) resumes it with the job's
`gate: N/M passed` as its result line once Servbot has `job_verdict` (branch `m7-slmjs2`; `config/servbot.yaml`), not `exit 0`.

`tools/mjs/reportlint_job.py REPORT --brief BRIEF [--tree T] [--pre-review] [--rev SHA] [--head SHA] [--linter REV] [--wait] [--dry-run]`
(m7-reportmjs1) runs `tools/reportlint.py` as an MJS job. reportlint reads files outside git (the report, the brief, `.team/`
attachments, retained runs, the lane's other reports and briefs), so the helper stages them:

- **What is staged.** Exactly what `reportlint.py REPORT --brief BRIEF --list-inputs` prints (the lint's own discovery code;
  files read only to rule another lane's report out are left out, absent they are ruled out the same way), plus one small
  read-only JSON snapshot `jobfacts.json` (mode `0444`, m7-jobfacts20a) of the MJS jobs the report's `[Z8]` evidence tables
  cite (`rowproof.cited_jobs`: one collection pass per lint, querying each unique job ID once for its status and, when final,
  the guarded log lines matching the row quotes). `jobfacts.json` holds `format`, `captured_at` and per-job `status`
  (`record`/`unknown`/`unavailable`), `record` (`id`, `state`, `exit`), `log_state` (`ok`/`empty`/`unreadable`/`cut`/`not_read`/`not_final`)
  and `log_lines`; its semantic digest (`job_facts_sha256`, everything except `captured_at`) goes into `job.json` and the job key,
  so a later submission after a running job finishes is a new job. `reportlint_entry.py` verifies `jobfacts.json` against that
  digest (missing, symlinked, invalid or mismatched fails closed with `MJS GAP`) and passes `--job-facts` to `reportlint.py`,
  where `rowproof.snapshot_readers` serves the same `(job, log)` interface as the live client. Non-final, unknown, unavailable
  and cut/unreadable-log jobs keep their exact live findings or `could not look` notes (never PASS). The copies go, under
  their absolute paths, into one folder `~/.cache/mml-tmp/reportmjs/<key>/reportlint-<key>/` with `job.json` (paths, branch,
  shas, reportlint's arguments), `jobfacts.json` and the in-job entry `tools/mjs/reportlint_entry.py`; that folder is the job's one `--input`.
- **Text-only guard.** Every input must be a regular file under a `.team/` folder, suffix `.md`,
  `.txt`, `.log` or `.out`, at most 64 MiB (256 MiB in all; a real lane run stages about 1,200 files, 57 MB, one report 43 MB), no NUL byte, nothing under `disks/`, `extract/` or `assets/`.
  Lane `.team` links resolving under `~/MML1/.team/` are staged from their guarded real paths,
  with regular copies at the cited aliases; all other links remain refused. Without `--tree`, the report's first-line
  `Worktree:` field selects the lane. Absolute host logs cited by changed documents outside `.team/` are never staged;
  `job.json` lists them as `unchecked_evidence`, the job prints one `reportlint-job: unchecked [V1] evidence PATH ...` line
  each (inside what `--wait` prints) and the clone names them unchecked [V1], which is no pass (m7-toolcarry8). Such a log
  that is not a file on the host, a log the report's own `Evidence:` line cites outside `.team/`, relative evidence outside
  `.team/`, release results and every other unsafe input are still refused: exit 2,
  `reportlint-job: MJS GAP: ...`, nothing submitted. MJS does not check input contents; this guard is the only check, and the
  only route on which a caller's own files become an `--input` (`tools/mjs/run.py` still refuses the option).
- **Why no arguments.** Job command lines and `-e` values show in MJS listings; the staged text never goes there. The command
  is fixed: `/opt/venv/bin/python "$MJS_INPUTS/reportlint-<key>/entry.py" "$MJS_INPUTS/reportlint-<key>"`.
- **Placement.** No `/opt/mml/entry.sh`, no disc, no `make extract`, no `--home-only`: the job uses the image's Python and git
  only, and it is a plain image job: `--image TAG` plus the staged `--input`, neither `--portable` nor `--home-only` (MJS ruling 2026-12-02 22:2x: `--portable` is for jobs that need no particular image; this one needs the mml-job image's Python and `/mjs/repos`). The helper pushes the integration branch and every worktree's branch (not backup or scratch branches; at most ONE push for all of them, see "One push, one ref" below; a side branch the share's pre-push hook refuses, such as a lane tip that still tracks a `.team/` file, is left out with a `note:` line: reportlint reads other lanes' branches only as names), the replayed HEAD and the `--linter` revision to `/mjs/repos/mml.git` under the ONE private
  ref `refs/mjs/reportlint-<key>` (never a developer ref there). The job runs as an unprivileged user with no namespaces
  (probe 261202-191920-78cde5: uid 1000, `unshare` not permitted), so it cannot recreate the host's paths: the entry rebuilds
  the main worktree and the lane worktree under `$TMPDIR/root/<host path>` (lane branch at the replayed HEAD, main's HEAD
  naming its branch), puts the staged files back there, sets `HOME` to the host home under that root and runs reportlint with
  `--path-root $TMPDIR/root` (`tools/pathroot.py`: a host-absolute or `~/` path a report names resolves under the root; only
  path resolution changes) and the same arguments and working folder, mapping its output back to host paths (`-c 1 -m 2G -t 45m`).
- **MJS input facts.** `--input` copies a file or folder by base name to `$MJS_INPUTS/<base name>` when the job STARTS (and
  again on a retry); the originals must stay until the job is terminal, or it fails `input missing`. The copies are writable;
  changes never reach the originals. An input does not make a job home-only.
- **Waiting and clean-up.** `--wait` waits with `mjswake.py` (no polling loop), prints reportlint's output from the job log
  (between `reportlint-job: begin` and `reportlint-job: exit=N`) and exits N (2 when the job ended before reportlint ran).
  **The verdict is that exit line, never the job's state** (m7-lintverdict1): once reportlint has given its verdict (0 no
  findings, 1 findings) the job itself exits 0, because MJS reruns a farm job that exits non-zero at home, behind the disc
  jobs (12-12: two review lints, 261212-082735-c497c2 and 261212-091119-b8aee9, waited 1-1.5 h each for the same answer).
  A job failure still exits non-zero, so that rerun covers it: the entry failing (bad `job.json`, a missing input, the
  rebuild) or a reportlint run with no verdict (a traceback, its exit 2, a signal; the log then says `reportlint-job: no
  verdict ...`). A job MJS calls `done` with no exit line is a failure, never a pass; a reviewer reading `mjs logs ID`
  takes the `reportlint-job: exit=N` line, not the waiter's `done`/exit 0.
  Without `--wait` it prints the job id and leaves a detached waiter that deletes the staging folder when the job ends; each
  run also deletes leftover folders whose job is over. "Ends" means MJS confirms `done`, `failed` or `cancelled`
  (m7-reportmjs1fix1): an unreadable status, a failed waiter or `lost` keeps the folder and prints where it is (delete it by
  hand once `mjs status` shows the end, or the next run's sweep does). A failed submit that reused an earlier submission's
  folder, or that may have reached MJS, reads the key's jobs back (`mjs ls -a --json`; same key, same job) and deletes the
  folder only when every one has ended.
- **Linter.** `--linter REV` (default: the helper's own HEAD) names the reportlint revision; it must know `--path-root`, so
  a replay of an older run uses today's reportlint on the old lane state (`--head SHA`).
- **Key.** `mml-reportlint-<sha256 of job.json and the staged bytes>`: the same submission returns the same job.
- **Gaps.** reportlint's `[M1]` real namepreflight run reads Servbot (`servbot ls --all`), which the job does not have: on a
  report that pastes a namepreflight block it reports the run as not possible (no pass). Servbot job logs (`MML_FARM=1` farm
  rows only) are not staged. `[V1]` logs named in the `docs/**` and `.press` files the review range changed are staged
  (m7-reportmjs1fix1; read at every revision the lint may evaluate). Absolute host evidence outside `.team/` is omitted and
  listed unchecked [V1]; other evidence outside `.team/` is refused like any other input.
- **Servbot's pre-review gate** can call the helper as its command (same arguments plus `--wait`; exit 0 clean, 1 findings,
  2 setup); MJS queue time counts against its timeout.

**Citing an MJS result in a report.** After the job ends, retain it with `.venv/bin/python tools/checksummary.py record --task ID
--check NAME --mjs-job JOB_ID` (once per check the job ran; `docs/commands.md`) (a gate job's sections are recorded by `gate.py --verdict` and
`commitgate.py --collect-only` themselves, m7-gaterecords1) and paste `checksummary.py summary`'s line: the record
is a retained run like a `run` record, so reportlint's [U1]/[K3]/[K4] accept its PASS and `exit 0` (m7-checksumjob1 r1). The
record lives in `.team/`, so this helper stages it like any other retained run.


**Reviewer range-lint batch (m7-revlintbatch1, RETRO1216-Q1 (a), user 2026-12-16).** Servbot's `review_rangelint` entry runs
`tools/mjs/revlint_job.py REPORT --tree WT --out OUT --review ID` in the same detached way as `review_lint` (the dispatch pass never waits).
It reads the review range from the report (`Review range:` field, else the first "review range" line, as reportlint reads it; a fix
round's report names its own range), resolves both ends in the coder's tree at dispatch, and submits ONE job through `tools/mjs/run.py
HEAD --code-portable` (farm-first: the lints read tracked files, git history, the venv and, for tablecheck, the code build; no disc),
falling back to the plain `--game-data` route when HEAD has no code-only snapshot; `-c 2 -m 4G -t 30m` (`-c 4 -m 8G -t 45m` with the code build), `--priority 60`, key
`mml-revlint-<review>-<BASE sha>-<HEAD sha>` (a re-dispatch of the same resolved range gets the same job; a moved BASE or HEAD a new one, m7-revlintbatch1fix3). The job runs `ninja` only when the range changes
`src/`, `include/` or `config/`, then extentlint, xdeclcheck, devicelint, tablecheck, routelint, `git diff --check` and mergeloss between
`revlint: >>> NAME` / `revlint: <<< NAME exit=N` lines, and exits 0. The script writes PENDING with the job id into OUT, waits once
(`mjs wait --timeout 3600`), reads `mjs logs`, and writes OUT whole: per lint its exit code and verdict (0 clean, 1 findings; any other
exit is an `MJS GAP:` for that lint) and its last 60 lines with an `N lines cut` note. A range it cannot read, a failed submit, a job
that ended failed/lost/cancelled, a wait timeout or a job log whose `revlint: plan base=... head=...` line names another range (or none) is one `MJS GAP:` line for the batch and exit 3, so Servbot records no job id and a
later dispatch collects again (same key). Reuse across re-dispatches of one review (m7-revlintbatch1fix2): Servbot reuses an earlier run only
when the checkout's HEAD, the report's bytes and the range resolved NOW (`review_rangelint.identity`: `revlint_job.py REPORT --tree WT
--resolve`, the same `review_range()`) all match, so a named end that moved (`B..candidate`, a symbolic BASE) starts a new run; a failed
resolve never reuses. Tests: `tests/test_revlint_job.py`, Servbot `tests/test_prereview.py` (`range_lint` tests).

### One push, one ref (m7-mirrorpush1)

`tools/mjs/mirrorpush.py` publishes the commits of a lint job (`reportlint_job.py`, `namepreflight_job.py`, `fnlcensus_job.py`):
- **Before the lock.** The tree's own pre-push hook file (found as git finds it, `core.hooksPath` included) is run locally on
  every commit as a new ref, so its layout rules judge each branch tip. All at once first; only when that is refused, runs
  on halves of the set name the refused commits. A refused required commit (HEAD, the own branch, the linter or tool, BASE,
  TIP, the integration branch of a name preflight; any lane of a census) refuses the submit (`MJS GAP`); a refused side
  branch is left out with its `note:` line, as before. A linter or tool revision the tree does not hold yet is brought
  and shown to the hook just before the push, still outside the lock.
- **One ref.** A synthetic bundle commit (the empty tree, the kept commits as its parents, a fixed identity and date, so the
  same set is the same commit) goes under the job's one ref. When the mirror already holds every kept commit
  (`rev-list --objects`, read-only) the bundle commit is written into the mirror directly: no push and no submit lock.
  Otherwise the lock is taken, the test repeated inside it, and ONE `git push` made (the git hook runs on it).
- **What was meant** (m7-mirrorpush1fix1). The hook's verdicts are taken while the job is planned, before its key, and
  written into job.json as `"bundle"`: `parents` (the bundle's parents), `kept` (`{branch: sha}`) and `excluded`
  (`{branch: {"sha": ..., "reason": ...}}`, the reason being the hook's last line with its exit code). Every planned
  branch of `heads` is in exactly one of the two maps. The record is part of the key, so the same key is the same record
  and the same bundle commit. A dry run prints the excluded branches too.
- **In the job.** The entry (report lint, name preflight, function census: one function, the same text in each) fetches
  the one ref and checks it before anything runs: every planned branch is kept at its planned sha or excluded at it with a
  reason, and no other name is; the fetched commit is a bundle (the empty tree, the fixed identity); its parents are
  exactly `parents`. Anything else ends the job with `bundle-heads: MJS GAP: ...; no lint verdict` and a non-zero exit:
  a branch missing by mistake, a changed sha or an ordinary commit under the ref is an error, never a branch left out.
  The job's branches are the kept ones; each excluded one is printed in the lint's output
  (`reportlint-job: branch NAME SHA excluded (...)` after `reportlint-job: begin`; `namepreflight-job: branch ...` after
  the `lane refs:` line). A census requires every planned lane, so a refused one refuses the submit.
  `"publish": 2` in job.json is part of the key, so
  a job of this form never shares a ref or an MJS job with one of the older form; a job queued in the older form still
  runs (its staged entry and its own refs are untouched; the mirror's existing refs are MJS's to clean).

Measured 2026-12-21 on one real report lint (m7-winpath20a r1, 10 to 11 worktree branches, `/mjs` on NFS over Wi-Fi):

| | pushes | refs made | seconds under the submit lock |
| --- | --- | --- | --- |
| before (one push per branch, HEAD, linter) | 12 | 12 | 55.1 (the pushes alone; 97.5 s in `publish` with the wait for the lock) |
| after, a new commit to publish | 1 | 1 | 8.5 |
| after, another submitter published meanwhile (retest under the lock) | 0 | 1 | 3.5 |
| after, the mirror holds every commit | 0 | 1 | 0 (no lock taken) |

With 70 branches the before figures scale to 72 pushes and 72 refs per job; the after figures stay at 1 and 1
(`tests/test_mirrorpush.py`, the 70-branch fixture). `tools/mjs/gate.py` `publish_tips` (the other lanes' tips for
branchclash) now tests each tip outside the lock and takes it only for a tip that needs a push; it and `tools/mjs/run.py`
still make one private ref per published commit (the job fetches each by its sha).

### Reading a job's log without ssh

`tools/mjslog.py JOB_ID [--tail N]` prints an ended job's log from the share (`/mjs/jobs/<ID>/out.log`, complete once
`/mjs/jobs/<ID>/exit` exists), for a pane whose sandbox cannot run `mjs logs` on a farm job (`Bad owner or permissions on
/etc/ssh/ssh_config.d/...`). A job that has not ended goes to `mjs logs`; a failure there, or a broken job folder, is an
`MJS GAP` line and exit 2, never an empty log.

## Name preflight in MJS

`.venv/bin/python tools/mjs/namepreflight_job.py BASE..TIP [--tree DIR] [--master REV] [--lane NAME] [--task ID] [--rule 23|base]
[--late STEP0 --base BASE] [--servbot-state FILE] [--tool REV] [--wait] [--dry-run]` (m7-retrotool21, retro 2026-12-04 #3) runs
`tools/namepreflight.py --evidence BASE..TIP` as an MJS job. **Naming tasks use it for the required evidence run** (every job via
MJS, user 2026-12-02 16:5x); a pane run of namepreflight is a local job. Run it from the lane worktree, in the pane: it is the MJS
client (it refuses to run inside a job), not a job.

- **Why a helper.** A plain `tools/mjs/run.py` job's clone has no `master` ref (`namepreflight: error: master: not a commit`,
  m7-namepass32) and no Servbot. The helper supplies both: it publishes `master` at the commit `--master` names (default: the local
  integration branch), the lane refs reportlint [E2] expects (the integration branch and every worktree's branch, by sha,
  `reportlint_job.published_heads`), BASE, TIP and the tool revision to `/mjs/repos/mml.git` under the ONE private ref
  `refs/mjs/namepreflight-<key>` (at most one push: "One push, one ref"), and takes a Servbot snapshot at submit time: `servbot ls --all --json` and
  `servbot tip ls --all --json` as one `{"tasks": [...], "tips": [...]}` object, which `namepreflight.py --servbot-state FILE`
  reads with the same results as a live read (merged tips included; the old tasks-only list form still proves no tip).
  `--servbot-state FILE` replays a saved snapshot instead (a guarded `.team/` text file).
- **What is staged.** One folder `~/.cache/mml-tmp/namepreflightmjs/<key>/reportlint-<key>/` (the `--input`): `job.json`, the
  snapshot `servbot.json`, the in-job entry `tools/mjs/namepreflight_entry.py` and the `report` file of every finished review
  whose note holds a verdict (the only files `--evidence` reads outside git: `reviewed_tip`), through reportlint's text-only
  guard (`.team/` text, size caps, no NUL, no disc folders). A report the guard refuses is not staged: the job reads no report
  there (as for a missing one) and the header counts it (`not staged N`, the first five named). A report is staged under its
  canonical path; `job.json` `report_map` (snapshot path -> staged name, taken on the submitting host) is how the job finds a
  report the snapshot names through a symlink, since the host link does not exist there (the entry never calls `realpath()`);
  a mapped report whose copy is absent is counted as not staged, never dropped (m7-retrotool21fix1). In the job the entry builds a
  clone with those branches (HEAD naming the lane's branch), points the snapshot's reports at the staged copies and runs
  namepreflight as committed at `--tool` (default the helper's own HEAD) with `--evidence --master <integration> --lane
  <branch> [--task ID] --servbot-state`. A plain image job like reportlint's: `--image TAG` plus `--input`, no `--home-only`,
  no `/opt/mml/entry.sh`, no disc (`-c 1 -m 2G -t 45m`).
- **Output.** Between `namepreflight-job: begin` and `namepreflight-job: exit=N`: `namepreflight-job: master <sha> (...); range
  A..B; tool <sha>`, `lane refs: master <sha10>, lane3 <sha10>, ...` (the clone's branches as the run saw them; paste this line
  for reportlint [E2]), `servbot snapshot: taken <UTC> ..., N tasks, M tips; review reports staged K, not staged U`, then
  namepreflight's own output. `--wait` prints that block and exits N (2 when the job ended before namepreflight ran).
- **Waiting.** Without `--wait` it prints the job id; park on `mjswake.py ID` (or run it in the background), then
  `namepreflight_job.py --collect ID` prints the block (waits, submits nothing). Never resubmit because a wait timed out.
  Clean-up as in "Report lint in MJS" (confirmed end only).
- **Key.** `mml-namepreflight-<sha256 of the plan, the snapshot and the staged reports>`; the snapshot's time is left out, so the
  same state, range and refs are the same job.
- **Gaps.** The snapshot is of submit time, not of the job's start (a task that changes state while the job is queued is judged
  as it was at submit). `--manifest` (its `--formlint` compiles and the claiming tasks' reports) is not covered: it still needs a
  `tools/mjs/run.py` job of its own or the next tool task. A lane branch the share's pre-push hook refuses is left out with a
  `note:` and is missing from the `lane refs:` line.
