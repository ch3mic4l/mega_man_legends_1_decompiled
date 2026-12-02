"""Single release-gate farm job. Reuse the build runner's ownership/key/reconcile/cleanup contract.

Only the game target is built. The user's disc (and ROCK_NEO.EXE when an entry forges card equipment) is uploaded read-only into this
invocation's owned folder. The farm post hook and the client's finally path unlink the inputs. A later build or release start
sweeps stale runs left by a killed client.
"""
from argparse import Namespace
import json
import os
from pathlib import Path
import shlex
import tempfile
import time

import yaml

import functest_farm as ff
import game_run as gr
import pc_farm_build as pb
import walk_farm


def farm_config_text(doc):
    """The validated manifest for the farm job, private parser data (`_` keys) removed. YAML, not JSON: a generated card's
    `player_bytes` has integer keys, which JSON would turn into strings that the farm side's `load` rejects (m7-pcplay19)."""
    # m7-relcover2fix: the canonical manifest's copy says so, so the farm side keeps the press-file census (release_check.load)
    canonical = {'canonical': True} if doc.get('_canonical') else {}
    return yaml.safe_dump({**{k: v for k, v in doc.items() if not k.startswith('_') and k != 'canonical'}, **canonical, 'milestones': [{k: v for k, v in e.items() if not k.startswith('_')} for e in doc['milestones']]},
                          sort_keys=False)


# m7-e7retire1fix: `--keep-captures` brings the run's per-entry logs, Jev state captures, press scripts and cards back (one sha256-checked
# archive, unpacked under the farm-*/captures/ folder beside results.json), so a review can check each child's start card and endpoint.
# m7-e7retire1fix2: the cards are an optional list (a route-only config, or a replay that fails before its first save, writes none);
# the run directory is always archived, and the job's status stays the replay's.
CAPTURES = '''cards=(); for c in build/pc/cards/release-run-*.mcd; do [ -e "$c" ] && cards+=("$c"); done
(tar -cf - build/pc/release-check/run-* "${cards[@]}" | zstd -q -10 -T8 > "$D/captures.tar.zst" \\
  && sha256sum "$D/captures.tar.zst" > "$D/captures.sha256") || { echo "release farm: captures archive failed" >> "$D/release.log"; rc=2; }
'''


def script(args, disc_option, exe=False, callmap=False, captures=False):
    runargs = ['--no-build', '--config', 'release-config.yaml', '--jobs', str(args.jobs), '--timeout', str(args.timeout)]
    runargs += ['--cd-timing', args.cd_timing]
    if getattr(args, 'stage_setup_charge', True):
        runargs += ['--stage-setup-charge']   # m7-cdcharge1: the farm side merges config/release_charged.yaml again (idempotent)
    else:
        runargs += ['--no-stage-setup-charge']   # m7-cdcharge5: the pre-2026-12-01 default, the manifest alone
    if exe:
        # m7-segroute20: an entry's card equipment reads the user's executable, uploaded like the disc into the run folder
        runargs += ['--exe', '../ROCK_NEO.EXE']
    # The disc is outside tree/, but inside this invocation's owned run folder.
    runargs += [disc_option, '../MML.chd' if disc_option == '--chd' else '../MML.cue']
    # m7-callmap1: the call-map tree (configure_pc.py --callmap) replays the manifest; each leg writes its table to callmap/
    tree, env, merge = 'build/pc', '', ''
    if callmap:
        tree = 'build/pc-callmap'
        runargs += ['--program', 'build/pc-callmap/pc_game']
        env = 'PC_CALLMAP_DIR=$PWD/build/pc-callmap/legs '
        merge = ('.venv/bin/python tools/pc/callmap.py merge --program build/pc-callmap/pc_game --config release-config.yaml '
                 '--legs build/pc-callmap/legs --out "$D/callmap.tsv" >> "$D/release.log" 2>&1 || rc=2\n')
    return '''#!/bin/bash
set -uo pipefail
D=$(pwd -P)
exec >"$D/build.log" 2>&1
fail() { echo "release farm setup: $*"; echo 2 > "$D/status"; exit 2; }
mkdir tree && cd tree || fail mkdir
zstd -dc ../src.tar.zst | tar --no-same-owner -xf - || fail unpack
cp ../release-config.yaml . || fail config
export UV_CACHE_DIR=$D/.uv UV_PYTHON_INSTALL_DIR=$D/.uvpy MML_CPP=cpp MML_SDL3_HEADLESS=1 PC_JOBS=8
uv venv -q --python '>=3.12' .venv || fail venv
uv pip install -q --python .venv/bin/python ''' + ' '.join(map(shlex.quote, pb.PIPS)) + ''' || fail dependencies
export PATH=$PWD/.venv/bin:$PATH
command -v ninja >/dev/null || uv pip install -q --python .venv/bin/python ninja || fail ninja
.venv/bin/python tools/pc/configure_pc.py --repo-root "$PWD"''' + (' --callmap' if callmap else '') + ''' || fail configure
nice -n19 ninja -f ''' + tree + '''/build.ninja -j8 ''' + tree + '''/pc_game || fail build
''' + ('mkdir -p build/pc-callmap/legs || fail callmap\n' if callmap else '') + env + '''.venv/bin/python tools/pc/release_check.py ''' + shlex.join(runargs) + ''' > "$D/release.log" 2>&1
rc=$?
''' + merge + '''# The local runner writes exactly one result directory in this fresh tree.
for f in build/pc/release-check/run-*/results.json; do cp "$f" "$D/results.json" || exit 2; done
''' + (CAPTURES if captures else '') + '''cat "$D/release.log"
printf '%s\n' "$rc" > "$D/status"
exit "$rc"
'''


def rc_uses_equipment(doc):
    import release_check
    return release_check.uses_equipment(doc)


def upload(b, name, source):
    rc, out, err = b.rem.text(f'cd -- {ff.q(b.dir)} && cat > {ff.q(name)}', stdin_path=source, timeout=1800)
    if rc:
        raise ff.FarmError(f'upload {name}: exit {rc}: {(err or out)[:200]}')


def fetch_captures(b, work):
    """captures.tar.zst (sha256-checked) -> WORK/captures/ (build/pc/release-check/run-*/..., build/pc/cards/release-run-*.mcd)."""
    import hashlib
    import subprocess
    want = b.read('captures.sha256').split()
    rc, blob, err = b.rem.run(f"cat -- {ff.q(b.dir + '/captures.tar.zst')}", timeout=1800)
    if rc != 0 or not want:
        raise ff.FarmError(f'cannot fetch the captures (exit {rc}): {err.strip()[:200] if isinstance(err, str) else err}')
    if hashlib.sha256(blob).hexdigest() != want[0]:
        raise ff.FarmError("the fetched captures' sha256 does not match the job's (a broken transfer)")
    dest = work / 'captures'
    dest.mkdir()
    z = subprocess.run([pb.find_zstd(), '-dc'], input=blob, capture_output=True)
    t = subprocess.run(['tar', '--no-same-owner', '-xf', '-'], cwd=dest, input=z.stdout) if not z.returncode else None
    if z.returncode or t.returncode:
        raise ff.FarmError(f'unpacking the captures failed (zstd exit {z.returncode}, tar exit {t and t.returncode})')
    return f'{dest.relative_to(gr.ROOT)}/ ({len(blob)} bytes packed)'


def run(a, doc):
    ff.farm_gate.require()
    # Explicit tag prevents pc_farm_build.Build from asking `servbot current`.
    opts = Namespace(remote=ff.REMOTE, runs_dir=ff.RUNS_DIR, cpus=8, mem='4G', time='90m', deadline=14400,
                     repo_root=str(gr.ROOT), local_in_window=False, tag=os.environ.get('SERVBOT_TASK_ID', ''), farm_wait=ff.FARM_WAIT)
    zstd = pb.find_zstd()
    if not zstd:
        raise ValueError('farm packing needs zstd')
    disc = gr.disc_args(a.cue, [], gr.ROOT, a.chd)
    disc_option, source = disc[:2]
    with ff.Signals() as sig:
        rem = ff.Remote(shlex.split(os.environ.get('FARM_SSH', 'ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30')), opts.remote, sig, pb.say)
        b = pb.Build(opts, rem, gr.ROOT)
        base = gr.ROOT / 'build/pc/release-check'
        base.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix='farm-', dir=base))
        verified = False
        try:
            b.prepare()
            pack, job = work / 'src.tar.zst', work / 'job.sh'
            pb.make_pack(gr.ROOT, pack, zstd)
            callmap = getattr(a, 'callmap', False)
            captures = getattr(a, 'keep_captures', False)
            job.write_text(script(a, disc_option, rc_uses_equipment(doc), callmap, captures).replace('set -uo pipefail', 'set -uo pipefail\nexport MML_RELEASE_REVISION=' + shlex.quote(b.rev)))
            b.stage(pack, job)
            pack.unlink()
            # Use the validated manifest, with private parser data removed.
            config = work / 'release-config.yaml'
            config.write_text(farm_config_text(doc))
            upload(b, config.name, config)
            if disc_option == '--chd':
                upload(b, 'MML.chd', source)
            else:
                cue, image = walk_farm.cue_text(source)
                localcue = work / 'MML.cue'
                localcue.write_text(cue)
                upload(b, 'MML.cue', localcue)
                upload(b, 'MML.bin', image)
            if rc_uses_equipment(doc):
                upload(b, 'ROCK_NEO.EXE', getattr(a, 'exe', None) or gr.ROOT / 'extract/us/disc/ROCK_NEO.EXE')
            post = shlex.join(['rm', '-f', '--', *pb.RELEASE_INPUTS])
            print(f'release-check: farm job {b.submit(post=post)} (8 cores, one job; waiting)', flush=True)
            b.wait(time.monotonic() + opts.deadline)
            rec = b.status()
            output = b.read('release.log')
            (work / 'release.log').write_text(output or b.read('build.log'))
            raw = b.read('results.json')
            status = b.read('status').strip()
            terminal = rec.get('state') == 'done' or (status == '1' and rec.get('state') == 'failed' and rec.get('exit') == 1)
            if not terminal or ff.job_active(rec) or status not in ('0', '1') or rec.get('exit') not in (int(status), None):
                raise ff.FarmError(f'job {b.job} {rec.get("state")}, exit {rec.get("exit")}; see {work.relative_to(gr.ROOT)}/release.log')
            data = json.loads(raw)
            expected = [e['id'] for e in doc['milestones']]
            if data.get('revision') != b.rev or [r['id'] for r in data['results']] != expected or (status == '0') != all(r['pass'] for r in data['results']):
                raise ff.FarmError('farm result does not cover this manifest or contradicts its exit status')
            tmp_results = work / 'results.json.part'
            tmp_results.write_text(raw)
            tmp_results.replace(work / 'results.json')
            if callmap:
                table = b.read('callmap.tsv')
                if not table:
                    raise ff.FarmError(f'no callmap.tsv; see {work.relative_to(gr.ROOT)}/release.log')
                (work / 'callmap.tsv').write_text(table)
                print(f'release-check: call map {work.relative_to(gr.ROOT)}/callmap.tsv', flush=True)
            if captures:
                print(f'release-check: captures {fetch_captures(b, work)}', flush=True)
            verified = True
            print(output, end='', flush=True)
            print(f'release-check: farm evidence {work.relative_to(gr.ROOT)}/results.json (job {b.job}, {rec.get("node")})', flush=True)
            return int(status)
        except ff.Cancelled:
            return 130
        except (ff.FarmError, json.JSONDecodeError) as exc:
            print(f'release-check: farm error: {exc}', flush=True)
            return 2
        finally:
            try:
                b.finish(verified)
            except ff.FarmError as exc:
                raise ValueError(str(exc)) from exc
