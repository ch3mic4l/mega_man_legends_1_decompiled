# MML jobs with MJS

MJS runs one Linux container per job on the house hosts. Phase 2 supplies the
image and offline inputs. Phase 4 wires Servbot tip tests, suite targets,
function-test batches and permuter sweeps to the scheduler. Host addresses belong in local MJS/SSH
configuration, never this repository.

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

`tools/mjs/run.py` publishes the submitted commit and its recursive submodule pins under a fresh
`refs/mjs/<uuid>` in `/mjs/repos/mml.git` and the corresponding mirrors under `/mjs/repos/mml-submodules/`.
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
No other `.team/` file, game data or asm is published. Entries are never
deleted; a changed verdict file gets a new object.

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
for the whole run: it is the cap. Known gap: `tests/test_orch_mergetests.py::
test_mml_temp_same_group_does_not_forward_a_second_sigint` timed out once
under a parallel mergetests run (job 261202-053842-3caaf1) but passed 5 of 5
alone in a job (261202-063117-1712cd; the job shell is in process group 1,
which the test does not rely on): a flake under load, nothing changed.

## Submit

```sh
.venv/bin/python tools/mjs/run.py REV -d -c 8 -m 12G -t 1h --key mml-check-REV -- make check
.venv/bin/python tools/mjs/run.py REV -d -c 8 -m 12G -t 4h --key mml-quick-REV -- bash -ec 'make check; make pc-test-quick'
```

The PC build needs the matching build's main ELF, so build/check PS1 first in
the same job, as above. For host proofs add `--host HOST`; for asynchronous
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

### Submit timeout

`tools/mjs/run.py` publishes the revision and every pinned submodule to `/mjs/repos` before it submits. On a busy share that
alone can take several minutes. Tip tests in `tools/mjs/tip_test.py`, automerge and gate checks in `tools/orch/mjs_job.py`,
function-test and other maps through `submit_map` in `tools/mjs/suite.py`, and permuter jobs in `tools/permute_farm.py`
all call `run.py` through `tools/mjs/submit.py` (m7-submitwait1). Each try may take `MML_MJS_SUBMIT_TIMEOUT` seconds (default 1200).
A try that times out is reissued ONCE with the identical arguments and `--key`: MJS de-duplicates by key (an identical
`mjs run` or `mjs map` with a recent key returns the existing job or group, `mjs/db.py` `submit`/`submit_group`), so the
retry either reads back the job the first try queued or submits it. A second timeout is an error naming the key (retain
it; a later identical submit reattaches). Never raise the timeout to paper over a hung share: report it.

## Source-only portable kinds

User ruling TC3-Q1 (2026-12-02): "jobs can go in the farm as long as they don't
need a copy of the game disc". The interpretation (orchestrator, 2026-12-02) includes **all disc-derived inputs**: `disks/`,
`extract/`, `asm/`, `assets/`, `expected/`, build outputs from them (including
`build/us`, splat output and PS1 RAM images), game RAM dumps, save states,
replay captures/endpoint hashes. These stay nonportable. The user's 14:0x ruling
(2026-12-02) adds this exception for the `permuter` kind only: "YES - a permuter job may send ONE function's target asm (target.s/.o disassembled from
the disc, plus the expected/ objects built from it) to the farm. Still no disc images or bulk game data."
Tracked project source/tools/tests/config/docs and needed `bin/` compilers are
permitted. Unknown closures stay nonportable.

The allow-list has the source-only kind, binary-only function batches, and the
one-function permuter exception below:

| Kind | Command / caller | Inputs and tools | Scope |
|---|---|---|---|
| `pc-gte-unit` | `sh tools/mjs/portable_gte.sh`; `.venv/bin/python tools/mjs/suite.py pc-gte-unit` submits clean committed HEAD with `--portable` | Fifteen explicit tracked source/header/script files in `portable.KINDS`, archived from REV; standard `/usr/bin` shell, tar, sha256sum, cc and libc headers/libraries. No bundled compiler. | The GTE's 830 hand-derived checks. A zero-initialized test buffer supplies `ps1ram`; the test writes its own eight invented bytes. No game loader, replay arguments, RAM snapshot or normal PC configuration. |
| Plain function-test batches | `tools/pc/functest_farm.py`; user ruling 2026-12-02 10:3x | Exactly one `pc_functest-plain-<sha256>` executable from the committed repo C; clean hash/revision sidecar checked before staging, hash checked again in the worker. Python runner and its stdlib-only source closure are embedded in the command. No times file or runtime library is staged. | Synthetic PS1-layout inputs; no build, checkout, disc files, image tools or network shares in the portable worker. Python >=3.10 and the binary's libc/libm ABI are required. Farm job `261202-122421-faef40` passed 15,152 checks on 2026-12-02 with Python 3.12.3 and glibc 2.39. |
| `permuter` and sweep | `tools/permute.sh FUNC` / `tools/permute_farm.py FUNC`; fixed worker `python3 tools/mjs/portable_permuter_entry.py` | One imported `base.c`, generated `compile.sh`/`settings.toml`, the named function's `target.s`/`target.o`, its pinned PS1 `cc1`, maspsx/permuter source and pure Python closure, native CPP/as/objdump plus their ELF loader/libraries. SHA-256 lists cover every file and are checked before extraction. | User's 14:0x exception. The target object must define exactly the named function covering `.text` except GAS's zero alignment tail; no other executable section or bulk data. No whole-unit expected object is staged. Preparation/build/linked preflight stay house-only; the search is plain `--portable`. |

```sh
.venv/bin/python tools/mjs/run.py REV --kind pc-gte-unit --portable \
    -d -c 1 -m 2G -t 10m -n mml-gte --key mml-gte-REV -- sh tools/mjs/portable_gte.sh
.venv/bin/python tools/mjs/run.py REV --kind pc-gte-unit --portable --dry-run \
    -c 1 -m 2G -t 10m --key mml-gte-plan-REV -- sh tools/mjs/portable_gte.sh
.venv/bin/python tools/mjs/inventory.py REV
```

`run.py` selects a separate entry from the committed source bundle, never
`/opt/mml/entry.sh`. `git archive` selects only the audited kind's files;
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
shared mirrors/data/verdicts or network. House runs select the existing MML
image's standard apt tools; farm runs use the native standard environment.
A source-only farm placement is unproved: `cc`, `tar` and `sha256sum` have not been measured there. A job may end in `MJS GAP: pc-gte-unit needs standard cc` (or the other missing tool) until MJS happens to place a successful plain `--portable` run on the farm. A house PASS proves the house path. The entry checks required tools and reports `MJS GAP: ... needs standard X` if absent. No image build or tool download is performed.

The source-only bundle builder rejects any member under `disks/`, `extract/`, `asm/`,
`assets/`, `expected/` or `build/` (also nested/case variants), the suffixes
`.bin/.cue/.chd/.iso/.img`, links, special files, duplicate/unlisted members
and escaping paths. The complete staged bundle must fit 2 GiB. Raw `--input`
is refused. `--portable` requires a known `--kind` and
its exact fixed command; arbitrary commands, arguments, maps, environment,
cwd, image overrides and post-commands are refused. Explicit `-c`, `-m`, `-t`
and `--key` are required, with at most 16 CPUs and 6 GiB. `--when` is refused
for every value on portable submits. A new kind needs an
input/tool audit and boundary tests before it enters this allow-list.

### One-function permuter

The default client first submits a committed house preparation job, using the
normal disc-reading entry. It builds expected/linked objects, imports one C
function, checks its target against the expected function, and reports its base
score and both linked comparisons. It performs no search. It then builds the
audited bundle. The client submits that bundle as a separate portable search;
the sweep uses this same client. `--non-portable` keeps the former combined
house build/preflight/search path for comparison or an unsupported tool closure.
Prepared `--seed` starts retain that house path automatically: replacing `base.c`
leaves the importer's `base.o` describing the original start, so its compiled
fingerprint cannot yet prove portable seed parity. Seed bytes and SHA-256
provenance still use the existing checked house staging/collection path.

The portable entry checks the outer list digest, all outer hashes, the complete
archive manifest and the one-function boundary before extracting anything.
Its 96 MiB cap is far below MJS's 2 GiB limit and accommodates the native CPP,
binutils, shared libraries and Python source without permitting bulk game trees.
Second-function asm/objects, whole-unit asm/expected objects, disc paths/suffixes,
EXE/RAM images, links, unlisted members and oversized inputs are refused even
when listed in a supplied manifest. Only `package/target.s` and `package/target.o`
are allowed assembly/object paths; the assembly names one function and the
ELF32 MIPS object must contain exactly its text. Related switch tables are bounded.

Native CPP/as/objdump and their transitive libraries are copied during house
preparation, including the ELF loader; generated wrappers use those own-folder
paths. The pinned static PS1 compiler, maspsx, permuter, its nested pycparser and
toml 0.10.2 are bundled and hashed. The fixed scorer uses difflib, so it needs
no native Levenshtein package. The native environment must supply x86_64 Linux
with IA32 execution, Python >=3.10, shell/bash, realpath and the Python standard
library. Nothing is downloaded at runtime. Missing/unbundleable requirements
fail as `MJS GAP: portable permuter needs X`. No `/opt`, `/mjs` share, checkout,
disc file or network service is read by the portable worker.

Before searching, the portable worker checks the base score and compiled `.text`
plus relocation disassembly fingerprint against preparation. It samples the
search process group's summed RSS (shared pages counted per process, conservative)
and records the peak in `job.txt`/`result.json`. Preparation defaults to 8 CPUs /
12G for its build; the CPU-bound search reserves the requested `--cores` (default
8) and `--search-mem` (default 2G, at most 6G), independently of build memory.

```sh
tools/permute.sh FUNC --unit UNIT --time 2m --cores 2 --search-mem 1G --detach
# Wait on the printed preparation ID with mjswake.py; then resume once:
.venv/bin/python tools/permute_farm.py --collect PREPARATION_ID --detach
# Wait on the printed portable search ID; collect its returned results:
.venv/bin/python tools/permute_farm.py --collect SEARCH_ID --out build/permute-result
tools/permute.sh FUNC --unit UNIT --time 2m --cores 2 --non-portable --detach
```

Without `--detach` the client waits once per phase. A timed-out wait or Ctrl-C
retains the active job and its identity; it never cancels or resubmits it.
`--collect PREPARATION_ID` resumes the single requested search using an exclusive
submit marker and receipt; repeated collection reattaches that same search.
An uncertain submit leaves its key/input intact for reconciliation, rather than
issuing another submit. Keep staged `--input` files until the job has started;
this client retains them until confirmed terminal completion. Search results
return under `/mjs/jobs/SEARCH_ID/work/permuter-work/result`, with the existing
package, `output-<score>-<n>`, score and hit-message format. No farm result uses
`/mjs/runs`. `--collect` validates scheduler state/exit, key, revision, function,
seed and the returned manifest; repeat collection is supported.

### Portable jobs

Farm job listings expose command lines and `-e` values; pass any secret as a file through `--input`, never on the command line or in `-e`.

Use plain `--portable`, with no `--when` (user ruling relayed by the
orchestrator, 2026-12-02 14:0x). MJS chooses placement: house capacity first,
then possible farm overflow. A calendar restriction would prevent house placement.
Retain the ID, actual placement, status/exit/reason and log. A successful
house run proves the staged path there; it is not a measured farm run.

The inventory helper performs read-only adapter-plan dry runs using the
current caller commands and invented payloads; it never invokes a worker,
legacy farm CLI, Windows process or replay. Its table covers these exclusions:

| Kind | Why it remains nonportable |
|---|---|
| Generic `run.py`, `suite.submit_map`, tip tests and `pc-test[-quick/-san]-mjs` make targets | The normal entry links disc inputs and always runs `make extract`. Tip and full PC suites also use the PS1 main/overlay ELF and generated symbols. |
| Function binary build / sanitizer function batches / memory retry | Only the build reads disc-derived ELF/symbols. Sanitizer batches keep the normal house entry because native farm libasan/libubsan ABI is unproved. Timeout/lost/137 retries use the old 24G house path and the same verified binary. |
| Gate pytest shards / general tool pytest | A `class-farm` label does not prove source-only inputs. The entry extracts the disc and workers publish to `/mjs/runs`. A separate source-only tool shard has an MJS GAP: it needs its pinned pytest/Python package closure without `/opt/venv`; no such bundle is proved here. |
| Whole `make pc-check` / other PC unit programs | The current checker reads generated `build/pc/syms.ld` when present, the normal entry extracts the disc, and the normal PC build reads main/overlay ELF. Individual syntax or unit shards need their own closure audit. |
| PC build adapter | PS1 main/overlay ELF and generated linker symbols, plus shared result paths. |
| Linux and Windows release replay | Disc CHD, cards, game captures and endpoint hashes. Linux needs an outer MJS job; Windows uses the native Windows MJS adapter and cannot use Linux portable routing. |

`suite.py pc-gte-unit`, plain `functest_farm.py` batches and permuter searches opt into portability. Generic `submit_map`, tip tests, builds, sanitizer batches, memory retries and replays retain nonportable routing. The same fixed GTE command may be submitted without
`--portable` for comparison; that comparison intentionally exercises the old
entry and its disc extraction, while the GTE test itself still reads no disc.

## Merges and gates

`tools/orch/mergetip.sh` resolves the lane tip in a detached worktree of the integration branch.
It commits the merge there and submits that exact SHA with `tools/mjs/run.py`. The key is
`mml-merge-<lane>-<sha12>`. Configure, Ninja, expected objects, `make check`, `make pc-check`,
`make pc` and the selected pytest files run in the worker. Selection compares the committed
index to the merge's first parent. A release-list merge also runs the release smoke tests.
The controller holds both locks across `mjswake.py` and reads the scheduler record and log
before fast-forwarding integration. A hand merge during the wait causes a new candidate
and a new check. The merge log records the job ID. A failed check records its step and
pytest node IDs when available. A resolver conflict retains its index at `.team/orch/merge-conflict`.

`tools/orch/gate.sh N` uses the key `mml-gate-<N>-<sha12>`. Its worker runs the build,
gate pytest shards, PC tests and sanitizer tests in order. The controller rechecks HEAD and
tracked files before recording `GATE60 GREEN <sha>` for the push consumer.
Both jobs use `--home-only` because the project entry reads the disc. They request eight CPUs,
16 GiB and priority 1 because integration or the push waits for the verdict. The merge timeout
is 90 minutes and the gate timeout is four hours. A confirmed infrastructure failure can use
one retry key ending in `-retry1`. An interrupted wait reuses the original key. The controller
submits from a fixed MJS directory and retains each key's pytest timing input under
`.team/orch/mjs-inputs/`, so a new scratch worktree or timing update can reattach to the job.

## Phase 4 adapters

`make pc-test-mjs`, `pc-test-quick-mjs` and `pc-san-test-mjs` refuse a dirty
worktree and submit committed HEAD with `make check; make pc-check; TARGET`.
Each uses 8 CPUs, 12G and a four-hour limit. Ordinary `make pc-test` and
`pc-test-quick` build here, then `functest_farm.py` fans out MJS map batches.
House jobs use at most `--max-jobs` batches (default four), each with `-j`
children (default eight). Portable jobs use up to
`max_jobs * max(1, jobs // portable_cpus)` batches, capped by the function count:
the default is 32 one-CPU / 6G jobs. Packing remains longest-first using the
times file, so a dominant function does not accumulate shorter functions while
other batches have room. A clean caller binary at the exact committed revision is reused only when its `.rev` sidecar hash matches. Otherwise one nonportable MJS build produces the executable before discovery or batching; build failure reports NO VERDICT and never runs tests locally. Only a content-named binary copy is staged. Default 4 GiB per-function address-space caps permit one child in each 6G portable job (1 GiB reserved for overhead); smaller caps permit up to 16 children while fitting the same budget. A requested cap above 5 GiB uses the house path. No placement is pinned. Dirty work, unavailable MJS and a custom `--binary` stop with NO VERDICT / exit 2 before binary discovery, build or test execution; report the MJS gap. Existing `--local` explicitly selects the backend (run heavy batches in an MJS job); execution already inside MJS uses that backend too. Compatibility `--local-in-window` is inert, not local opt-in. Thus whole-suite MJS targets run their function tests inside their own container without nested submissions.

The submitting host's `functest_mjs.py` adapter owns cleanup. Local input copies
live under `${MML_TMPDIR:-~/.cache/mml-tmp}/functest-portable/`. Each submission
writes a sibling `.job.json` receipt with the key, confirmed group ID when
available, and submitting host/process. Input stays until every job in the
group is confirmed terminal. Interrupted or unconfirmed submissions retain
their copies; the next invocation on that host sweeps confirmed-terminal
receipts after the original process has exited. Live callers remain protected
while preparing retries. Queued, running, unreadable or unknown results stay.
For an unconfirmed submit, the submitting task must reconcile the recorded key
with MJS before removing its input; a key alone never authorizes pruning.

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
Sanitizer batches stay nonportable until native farm `libasan`/`libubsan`
compatibility is proved. Build logs include `ldd`; portable logs print Python,
libc, node and executable hash. House PASS does not establish farm ABI support.
The portable worker embeds the existing `functest_par` runner and its four
stdlib-only support modules in the command, retaining strict verdict parsing,
process cleanup and timeout reruns. It uses `python3` on PATH, never an `/opt`
interpreter path. Runtime scratch and timings stay in its own job folder.

Servbot's `mjstest` command job and `tips.test` use `tip_test.py`. Its key
includes the full revision, a digest of the requested make steps and `--attempt N`
(default 0). Incrementing `--attempt` is the only way to rerun a revision
whose job failed for an infrastructure reason; pass the same attempt to launch
and check. Servbot supports `{attempt|0}` in both commands, so the orchestrator
passes `--arg attempt=N` when explicitly retrying. Relaunch
with the same arguments to reattach, including to a failed job; this never
silently replaces a failed run. The checker reads the retained `mjstest: SHA
job ID` line and queries the scheduler, independently of the waiter's exit
file. No notification hooks are installed, so duplicate notifications cannot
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

A single permuter search in an MJS job (m7-mjsgap2): commit the base, then
`tools/mjs/run.py REV -c 1 -m 2G -t 40m -n mml-<task>-perm-<F> --key mml-<task>-perm-<F>-REV -- tools/permute.sh FUNC --unit UNIT --time 30m -j 1`.
The job's clone has only `make extract`, so `tools/permute.sh` builds what its linked comparison needs first
(configure.py, the unit's expected object, its linked ELF; `-j` = the job's cpus) and says so on `permute: building ...`
lines. Give `--unit` (from `tools/diff.py`): without it and without any expected object the build is all of
`ninja expected`. Keep `--time` under `-t`, which also pays for that build (a few minutes at one cpu). The job stays
non-portable; read the result with `mjs logs ID`.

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
the imported one. The seed is private, so it is not an MJS `--input`, which
MJS accepts only for portable or Windows jobs. Instead the client copies it to the
job's own run folder (`pf-TOKEN/seed/base.c`, mode 644) and records its
sha256 in `request.json`. The worker refuses a missing, changed or symlinked
seed. It replaces the prepared directory's `base.c` with the seed before the
start is scored. `compile.sh`, the settings and `target.o` stay the submitted
revision's. `job.txt` and `result.json` name the seed hash, and `--collect`
checks it against the request.

## Portable jobs

MJS may send a `--portable` job to the farm. Such a job must use only its own
folder: no `/mjs/data`, no `/mjs/repos`, no image tools and no private data.
User TC3-Q1 permits jobs that need no disc or disc-derived data; the user's
2026-12-02 14:0x ruling also permits one function's target assembly/object for
the audited `permuter` kind. That kind, `pc-gte-unit` and plain binary-only
function batches use the audited paths in
[Source-only portable kinds](#source-only-portable-kinds). Generic jobs,
tip tests, permuter preparation and explicit non-portable searches, full PC builds and pytest shards retain `/opt/mml/entry.sh`, which clones `/mjs/repos/mml.git` and links
`/mjs/data/mml/{bin,disks}`. Their portable options (including MJS option
abbreviations) are refused before publication; raw `--input` is refused on
the generic and source-kind routes; the binary batch adapter fixes its one executable input itself. New kinds require an input/tool audit and boundary tests.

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

## Report lint in MJS

`tools/mjs/reportlint_job.py REPORT --brief BRIEF [--tree T] [--pre-review] [--rev SHA] [--head SHA] [--linter REV] [--wait] [--dry-run]`
(m7-reportmjs1) runs `tools/reportlint.py` as an MJS job. reportlint reads files outside git (the report, the brief, `.team/`
attachments, retained runs, the lane's other reports and briefs), so the helper stages them:

- **What is staged.** Exactly what `reportlint.py REPORT --brief BRIEF --list-inputs` prints (the lint's own discovery code;
  files read only to rule another lane's report out are left out, absent they are ruled out the same way). The copies go, under
  their absolute paths, into one folder `~/.cache/mml-tmp/reportmjs/<key>/reportlint-<key>/` with `job.json` (paths, branch,
  shas, reportlint's arguments) and the in-job entry `tools/mjs/reportlint_entry.py`; that folder is the job's one `--input`.
- **Text-only guard.** Every input must be a regular file under a `.team/` folder, reached through no symlink, suffix `.md`,
  `.txt`, `.log` or `.out`, at most 64 MiB (256 MiB in all; a real lane run stages about 1,200 files, 57 MB, one report 43 MB), no NUL byte, nothing under `disks/`, `extract/` or `assets/`.
  Anything else (a cited `build/.../release-check/<run>/results.json`, an `Evidence:` log outside `.team/`) is refused: exit 2,
  `reportlint-job: MJS GAP: ...`, nothing submitted. MJS does not check input contents; this guard is the only check, and the
  only route that gives an MML job `--input` (`tools/mjs/run.py` still refuses it).
- **Why no arguments.** Job command lines and `-e` values show in MJS listings; the staged text never goes there. The command
  is fixed: `/opt/venv/bin/python "$MJS_INPUTS/reportlint-<key>/entry.py" "$MJS_INPUTS/reportlint-<key>"`.
- **Placement.** No `/opt/mml/entry.sh`, no disc, no `make extract`, no `--home-only`: the job uses the image's Python and git
  only, and it is a plain image job: `--image TAG` plus the staged `--input`, neither `--portable` nor `--home-only` (MJS ruling 2026-12-02 22:2x: `--portable` is for jobs that need no particular image; this one needs the mml-job image's Python and `/mjs/repos`). The helper pushes the integration branch and every worktree's branch (not backup or scratch branches; one push per ref, and a side branch the share's pre-push hook refuses, such as a lane tip that still tracks a `.team/` file, is left out with a `note:` line: reportlint reads other lanes' branches only as names), the replayed HEAD and the `--linter` revision to `/mjs/repos/mml.git` under the private
  ref `refs/mjs/reportlint-<key>/...` (never a developer ref there). The job runs as an unprivileged user with no namespaces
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
  (m7-reportmjs1fix1; read at every revision the lint may evaluate), and one outside `.team/` is refused like any other input.
- **Servbot's pre-review gate** can call the helper as its command (same arguments plus `--wait`; exit 0 clean, 1 findings,
  2 setup); MJS queue time counts against its timeout.
