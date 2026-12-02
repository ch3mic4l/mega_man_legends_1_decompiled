# MML jobs with MJS

MJS runs one Linux container per job on the house hosts. Phase 2 supplies the
image and offline inputs; the function-test backend, tip test, permuter and
Servbot integration remain phase 4 work. Host addresses belong in local MJS/SSH
configuration, never this repository.

## Image

`tools/mjs/Containerfile` uses Ubuntu 24.04, the runner apt package set, pinned
CMake 3.28.3 and mipsel binutils 2.42, CPython 3.14.3, and requirements.txt in
`/opt/venv`. Downloads have the runner's SHA-256 pins (Python also pinned).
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
directories, the two disc tools, SDL3 source and its checksum marker, extract
and expected. Existing differing data fails closed;
refreshing a dataset needs a separate deliberate operation while jobs are idle.
The source disc is only read. The copies lose all write bits. Jobs must never
write under `/mjs/data`; Unix permissions enforce this for their uid.
Unrelated downloads (including BIOS, signature data, Windows tools and external
symlinks) are excluded from bin. Private game inputs stay on the share and are
never tracked or put in an image. `--check` does not create anything.

The helper pushes only a fresh `refs/mjs/<uuid>` into `/mjs/repos/mml.git` and
matching pinned recursive submodule mirrors under `/mjs/repos/mml-submodules/`.
No developer branches are pushed, and no remote internet access is needed by
jobs. The entry uses Git file transport and explicitly fetches the submitted SHA;
it does not walk private incoming-object directories in shared mirrors. Mirrors accept explicit shallow boundaries for pinned nested submodules;
the submitter does not need to unshallow them from the internet. Initialize the
submitter's submodules before publishing. A share lock serializes mirror initialization/configuration/publication across
helpers; it is released before submission or waiting. Private refs are
retained so queued jobs can still clone; pruning these refs is future work.

## Submit

```sh
.venv/bin/python tools/mjs/run.py REV -c 8 -m 12G --timeout 3600 -- make check
.venv/bin/python tools/mjs/run.py REV -c 8 -m 12G --timeout 3600 -- bash -ec 'make check; make pc-test-quick'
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

## Phase 4 needs

MJS now supplies `-e NAME=VALUE`, `-n LABEL`, map groups, `cancel --wait`,
`--post` and `ls --active` (orchestrator update, mjs-core 6390b68). Pass
`-e`, `-n` and `--post` through the helper as ordinary run options; use the MJS CLI
for groups, cancellation and history. The entry sets MML_TMPDIR, worker
limits and MAKEFLAGS; scheduler cwd inheritance is immaterial because it changes into
the fresh checkout. Phase 4 needs MML adapters for terminal states, suite group
aggregation and retained logs. A durable completion notification to Servbot
remains useful; `--post` runs in the container and is not an external notifier.
T5 (mjs-core 3e4a9d1, under review at task completion) supplies a four-hour
default limit, container-local writable TMPDIR/HOME, PYTHONUNBUFFERED=1,
`prune --older-than DUR`, and bounded `ls --since DUR` / `--last N` history.
These close the scratch, unbuffered output, default timeout and retention CLI
gaps. The entry uses scheduler TMPDIR and leaves HOME unchanged, removing its
own cleanup trap so read-only files made by CMD cannot mask CMD's exit status. The
examples set an explicit timeout. Phase 4 still needs policy for pruning
private refs and job results, and MML/Servbot terminal-state adapters. No farm tools or MJS source are changed
in phase 2.

Rootless Podman normally exposes uid 0 inside the container, mapped to the host
user. The entry transfers only scheduler-local scratch to uid/gid 1000, then
uses setpriv to run the build as that unprivileged container user. Docker
already supplies uid 1000. This makes read-only input/test checks effective on
both hosts. Only the explicit offline mirrors are marked safe for Git when
their mapped ownership differs from the job user. The MJS wrapper retains
responsibility for writing scheduler results outside the build process.
