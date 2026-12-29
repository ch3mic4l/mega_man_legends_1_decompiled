#!/usr/bin/env python3
"""Publish REV and pinned submodules offline, then submit to MJS (see docs/mjs.md)."""
import datetime
import getopt
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys
import tempfile
import time
import uuid

sys.path.append(str(Path(__file__).resolve().parents[1]))
import filenames
import gitrec
import portable
from submit_lock import submit_lock
import verdicts
import codesnap
import code_entry
import mjs_priority
import portable_code
import game_data
import farmfirst
import gateplan
import runprune

ROOT = Path(__file__).resolve().parents[2]
SHARE = Path('/mjs/repos')


def git(*args, cwd=ROOT):
    return subprocess.check_output(['git', *map(str, args)], cwd=cwd, text=True).strip()


def image_tag():
    digest = hashlib.sha256()
    for name in ('tools/mjs/Containerfile', 'requirements.txt', 'tools/mjs/entry.sh'):
        digest.update(name.encode() + b'\0' + (ROOT / name).read_bytes())
    return 'localhost/mml-job:' + digest.hexdigest()[:16]


def gpu_image_tag():
    """The image of a --gpu job: tools/mjs/Containerfile.gpu on top of image_tag()."""
    digest = hashlib.sha256(image_tag().encode() + b'\0' + (ROOT / 'tools/mjs/Containerfile.gpu').read_bytes())
    return 'localhost/mml-job-gpu:' + digest.hexdigest()[:16]


def pin_present(mirror, tag, sha):
    """Read the direct, unpeeled ref even when its object needs repair."""
    result = subprocess.run([*mirror, 'for-each-ref', '--format=%(refname) %(objectname) %(symref)', tag],
                            capture_output=True, check=True, text=True)
    if result.stderr or result.stdout not in ('', f'{tag} {sha} \n'):
        raise ValueError(f'{mirror[-1]}: refusing unexpected pin {tag}: {result.stderr or result.stdout!r}')
    return bool(result.stdout)


def _rev_objects(mirror, sha, *, no_walk=False, check=False):
    cmd = [*mirror, 'rev-list', '--objects']
    if no_walk:
        cmd.append('--no-walk')
    cmd.extend([sha + '^{commit}', '--'])
    walk = subprocess.run(cmd, capture_output=True, text=True)
    if walk.returncode != 0 or walk.stderr:
        if check:
            raise subprocess.CalledProcessError(walk.returncode or 1, walk.args, walk.stdout, walk.stderr)
        return None
    oids = [line.split(None, 1)[0] for line in walk.stdout.splitlines() if line]
    if not oids:
        if check:
            raise ValueError(f'{mirror[-1]}: no objects reachable from {sha}')
        return None
    return oids


def pin_objects(mirror, sha, *, full=False, check=False):
    """Verify every object reachable from SHA exists and can be read.

    When FULL is False (the warm path), every reachable object's header is checked and every object that SHA itself
    checks out (the commit, its trees and its blobs, without parents) is inflated in full; parent commits' exclusive
    blob bodies are not read on the warm path because no job checks out older revisions. When FULL is True (the locked
    path), every reachable object in history is inflated in full.
    """
    oid_list = _rev_objects(mirror, sha, check=check)
    if oid_list is None:
        return False
    payload = ('\n'.join(oid_list) + '\n').encode()
    hdr = subprocess.run([*mirror, 'cat-file', '--batch-check=%(objecttype)'], input=payload, capture_output=True)
    lines = hdr.stdout.splitlines()
    if (hdr.returncode != 0 or hdr.stderr or len(lines) != len(oid_list)
            or any(line not in (b'commit', b'tree', b'blob', b'tag') for line in lines)):
        if check:
            raise subprocess.CalledProcessError(hdr.returncode or 1, hdr.args, hdr.stdout, hdr.stderr)
        return False
    if full:
        read_payload = payload
    else:
        checkout_oids = _rev_objects(mirror, sha, no_walk=True, check=check)
        if checkout_oids is None:
            return False
        read_payload = ('\n'.join(checkout_oids) + '\n').encode()
    read = subprocess.run([*mirror, 'cat-file', '--batch'], input=read_payload,
                          stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if read.returncode != 0 or read.stderr:
        if check:
            raise subprocess.CalledProcessError(read.returncode or 1, read.args, stderr=read.stderr)
        return False
    return True


def publish_pin(source, target, sha, *, locked=False):
    """Warm pins need only reads: headers for reachable history plus a full inflate of the commit, trees and blobs
    checked out by SHA (parent-only blob bodies are not read on the warm path; no job checks them out). Serialize
    creation and repair with pushes, checking full history again after admission."""
    if not re.fullmatch('[0-9a-f]{40}', sha):
        raise ValueError(f'invalid submodule pin: {sha!r}')
    tag = 'refs/tags/pin-' + sha
    mirror = ['git', '--git-dir', str(target)]
    walk = [*mirror, 'rev-list', '--objects', '--quiet', sha + '^{commit}', '--']
    # A concurrent init creates the directory before HEAD.
    if not locked and not (target / 'HEAD').exists():
        return False
    if not (target / 'HEAD').exists():
        subprocess.run(['git', 'init', '--bare', '-q', str(target)], check=True)
    present = pin_present(mirror, tag, sha)
    if not locked:
        return present and pin_objects(mirror, sha, full=False)

    if subprocess.run(walk, stderr=subprocess.DEVNULL).returncode:
        kind = subprocess.run([*mirror, 'cat-file', '--batch-check=%(objecttype)'], input=sha + '\n',
                              text=True, capture_output=True, check=True)
        if kind.stderr or kind.stdout not in ('commit\n', f'{sha} missing\n'):
            raise ValueError(f'{target}: unexpected pin object: {kind.stderr or kind.stdout!r}')
        # A push may omit objects reachable through a damaged advertised ancestor.
        # Transfer without negotiation and prove connectivity before exposing a permanent tag.
        subprocess.run([*mirror, 'fetch', '--refetch', '--no-tags', '--no-write-fetch-head', '--update-shallow',
                        str(source), sha], check=True)
        pin_objects(mirror, sha, full=True, check=True)
        if not present and kind.stdout == f'{sha} missing\n':
            subprocess.run([*mirror, 'config', 'receive.shallowUpdate', 'true'], check=True)
            subprocess.run(['git', '-C', str(source), 'push', '--no-follow-tags', str(target), f'{sha}:{tag}'], check=True)
            present = True
    else:
        pin_objects(mirror, sha, full=True, check=True)
    if not present:
        subprocess.run([*mirror, 'update-ref', '--no-deref', tag, sha, ''], check=True)
    if not pin_present(mirror, tag, sha):
        raise ValueError(f'{target}: missing pin after publication: {tag}')
    return True


def published(source, target, sha, ref, audit=True):
    """Submodules require a complete tagged pin. For ROOT, when TARGET holds every object of SHA the tip layout rule is checked (
    only when AUDIT) and this submission's private REF points at SHA, without a push. False (nothing changed) when anything is
    missing. Needs no submit lock: rev-list only reads, and update-ref writes only this submission's own new ref. AUDIT=False
    is for a caller whose keyed MJS job runs the same layout rule itself (`prep_submit`: portable_code.stage -> check_layout),
    so the submitting host only publishes (m7-gatefarm2fix2); a real push still runs the git pre-push hook either way."""
    if source != ROOT:
        return publish_pin(source, target, sha)
    if not target.exists():
        return False
    # rev-list checks the commit, its trees, blobs and parents up to any shallow boundary.
    if subprocess.run(['git', '--git-dir', str(target), 'rev-list', '--objects', '--quiet', sha, '--'],
                      stderr=subprocess.DEVNULL).returncode != 0:
        return False
    if audit and source == ROOT:
        # Even an already-checked historical object can have a forbidden *tip* layout.
        # An empty commit range asks the existing guard to check precisely this tree.
        subprocess.run([sys.executable, ROOT / 'tools/check_hygiene.py', '--pre-push'], cwd=source,
                       input=f'{sha} {sha} {ref} {sha}\n', text=True, check=True)
    subprocess.run(['git', '--git-dir', str(target), 'update-ref', ref, sha, ''], check=True)
    return True


def publish_all(items, ref, audit=True):
    """Publish each (source, target, sha) under its pin tag (submodules) or REF (ROOT). Each is
    first tested OUTSIDE the submit lock (`published`); the lock is taken only when one needs a real push, and `publish` tests
    again inside it, so two racing submitters push once and neither skips a needed push. Returns the number pushed or repaired
    under the lock. Before m7-slmjs2 the lock covered every test too: 260 submits waited on it, 8.8 h in all (slmjs1). AUDIT
    as in `published`."""
    missing = [item for item in items if not published(*item, ref, audit)]
    if missing:
        with submit_lock(SHARE):
            for item in missing:
                publish(*item, ref, audit)
    return len(missing)


def publish(source, target, sha, ref, audit=True):
    """Make TARGET hold SHA under REF: nothing to push when `published` finds it (also the re-test under the lock), else a push
    of REF (and a refetch when the mirror's copy is damaged). The caller holds the submit lock (`publish_all`)."""
    if source != ROOT:
        publish_pin(source, target, sha, locked=True)
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    mirror = ['git', '--git-dir', str(target)]
    check_objects = [*mirror, 'rev-list', '--objects', '--quiet', sha, '--']
    if published(source, target, sha, ref, audit):
        return
    incomplete = False
    if target.exists():
        incomplete = subprocess.run(
            [*mirror, 'cat-file', '-e', sha + '^{commit}'], stderr=subprocess.DEVNULL
        ).returncode == 0
    else:
        subprocess.run(['git', 'init', '--bare', str(target)], check=True, stdout=subprocess.DEVNULL)
    # Some pinned nested submodules are shallow; retain their explicit boundaries.
    subprocess.run([*mirror, 'config', 'receive.shallowUpdate', 'true'], check=True)
    # Push only this submission's private ref, never a developer branch.
    subprocess.run(['git', '-C', str(source), 'push', str(target), f'{sha}:{ref}'], check=True)
    if incomplete and subprocess.run(check_objects, stderr=subprocess.DEVNULL).returncode != 0:
        # An older ref can advertise the damaged commit, so the hooked push may omit its objects.
        # Fetch the checked SHA without negotiating or creating another ref.
        try:
            subprocess.run([*mirror, 'fetch', '--refetch', '--no-tags', '--no-write-fetch-head', str(source), sha], check=True)
            subprocess.run(check_objects, check=True)
        except (OSError, subprocess.CalledProcessError):
            subprocess.run([*mirror, 'update-ref', '-d', ref, sha], check=True)
            raise


def submodules(source, rev, prefix):
    for mode, _kind, sha, path in gitrec.tree_entries(git('ls-tree', '-r', '-z', rev, cwd=source)):
        if mode != '160000':
            continue
        full = prefix / path
        checkout = source / path
        if not (checkout / '.git').exists():
            raise ValueError(f'initialize pinned submodule first: {full}')
        git('cat-file', '-e', sha + '^{commit}', cwd=checkout)
        yield checkout, SHARE / 'mml-submodules' / (str(full) + '.git'), sha
        yield from submodules(checkout, sha, full)


# The long options of `mjs run` and `mjs map` (identical sets; mjs/cli.py, parser()). MJS's argparse accepts any unique prefix
# of these (allow_abbrev), so the guard resolves each spelling the same way before judging it.
MJS_LONG_OPTIONS = ('--detach', '--cpus', '--mem', '--timeout', '--key', '--env', '--name', '--dir', '--post', '--notify-cmd',
                    '--notify', '--notify-group-cmd', '--priority', '--image', '--host', '--os', '--keep', '--portable',
                    '--input', '--desktop', '--when', '--home-only', '--game-data', '--rerun-failed', '--gpu', '--help')


def mjs_option(spelling):
    """The MJS long option SPELLING (before any '=') names, as argparse resolves it: an exact name, else the one option it is
    a prefix of. A prefix of several options gives 'ambiguous'; anything else (short options, values, unknown names) None."""
    if not spelling.startswith('--') or spelling == '--':
        return None
    if spelling in MJS_LONG_OPTIONS:
        return spelling
    matches = [name for name in MJS_LONG_OPTIONS if name.startswith(spelling)]
    if len(matches) > 1:
        return 'ambiguous'
    return matches[0] if matches else None


def non_portable(options):
    """The first MJS option the generic (nonportable) route refuses, or None: one that would make the job portable
    (farm-eligible, own folder only), or `--when`.

    Abbreviations count as MJS reads them ('--port' is --portable, '--w=x' is --when); an ambiguous prefix is refused too,
    since the guard cannot tell what it means. `--when` is refused with any value: MJS removed it (it ignores it with a
    note) and no MML submit passes it, so a spelling of it here is a mistake, never a schedule."""
    for opt in options:
        spelling = opt.partition('=')[0]
        name = mjs_option(spelling)
        if name == 'ambiguous':
            return spelling + ' (ambiguous MJS option prefix)'
        if name in ('--portable', '--input', '--when'):
            return name
    return None


def rerun_failed(options):
    """OPTIONS with MJS F75's `--rerun-failed` (any spelling MJS resolves to it) in its one exact spelling, or ValueError
    (m7-rerunfail1). With `--key`, a submit whose key's newest job (or map) ended failed, cancelled or lost queues a fresh job
    under the key and prints its id; a done, queued or running job's id comes back as before. Without a key the flag means
    nothing, so it is refused rather than passed on; it takes no value and may appear once."""
    found = [v for v in options if mjs_option(v.partition('=')[0]) == '--rerun-failed']
    if not found:
        return list(options)
    if any('=' in v for v in found):
        raise ValueError('--rerun-failed takes no value')
    if len(found) > 1:
        raise ValueError('duplicate --rerun-failed')
    if not any(mjs_option(v.partition('=')[0]) == '--key' for v in options):
        raise ValueError('--rerun-failed needs --key: it reruns the failed, cancelled or lost newest job under that key '
                         '(MJS F75); without a key every submit is a new job anyway')
    return ['--rerun-failed' if v == found[0] else v for v in options]


# m7-snapchain2: the plain fallback of --code-only / --code-portable (no code-only snapshot) submits another command (the game
# entry + configure wrapper) than a snapshot hit does, and MJS refuses a known key with another command: the fallback route
# always runs under gateplan.plain_key(KEY) (KEY + '-plain'), so the two routes never share a key in either order.
def with_plain_key(options):
    """OPTIONS with every `--key` value (any spelling MJS resolves to --key, `--key K` or `--key=K`) suffixed by
    gateplan.PLAIN_SUFFIX, and the new key (None when there is no key)."""
    out, key, i = [], None, 0
    while i < len(options):
        v = options[i]
        spelling, eq, value = v.partition('=')
        if mjs_option(spelling) == '--key':
            if eq:
                key = gateplan.plain_key(value)
                out.append(spelling + '=' + key)
            elif i + 1 < len(options):
                key = gateplan.plain_key(options[i + 1])
                out += [v, key]
                i += 1
            else:
                out.append(v)
        else:
            out.append(v)
        i += 1
    return out, key


# m7-evidsnap1: `--servbot-snapshot` captures these read-only lists on the host at submit time (no Servbot in a job), publishes
# each content-addressed and write-once in the verdict store and names it to the job in its variable (tools/namepreflight.py
# reads them as --servbot-state / --servbot-tips). A failed capture is a submit error, never a job without the snapshot.
SERVBOT_LISTS = (('MML_SERVBOT_TASKS', ('servbot', 'ls', '--all', '--json')),
                 ('MML_SERVBOT_TIPS', ('servbot', 'tip', 'ls', '--all', '--json')))


class SnapshotError(Exception):
    pass


def servbot_snapshot(store=None):
    """The `-e NAME=PATH` MJS options of a fresh Servbot snapshot (tasks, tips, capture time), or SnapshotError."""
    captured = datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')
    env = []
    for name, cmd in SERVBOT_LISTS:
        try:
            p = subprocess.run(list(cmd), capture_output=True, text=True, timeout=300, stdin=subprocess.DEVNULL)
        except (OSError, subprocess.TimeoutExpired) as error:
            raise SnapshotError(f'{" ".join(cmd)}: {error}') from None
        if p.returncode:
            raise SnapshotError(f'{" ".join(cmd)}: exit {p.returncode}: {(p.stderr or p.stdout).strip()[:200]}')
        try:
            items = json.loads(p.stdout)
        except ValueError as error:
            raise SnapshotError(f'{" ".join(cmd)}: not JSON: {error}') from None
        if not isinstance(items, list) or any(not isinstance(t, dict) or not isinstance(t.get('id'), str)
                                              or not isinstance(t.get('state'), str) for t in items):
            raise SnapshotError(f'{" ".join(cmd)}: not a list of objects with id and state strings')
        try:
            path = verdicts.publish_blob(p.stdout.encode(), 'servbot', store)
        except (OSError, verdicts.VerdictError) as error:
            raise SnapshotError(f'{" ".join(cmd)}: not published: {error}') from None
        env += ['-e', f'{name}={path}']
    return env + ['-e', f'MML_SERVBOT_CAPTURED={captured}']


def game_scripts(sha):
    """Retain committed entry inputs across temporary merge worktrees and retries."""
    scripts = [subprocess.check_output(['git', 'show', f'{sha}:tools/mjs/{name}'], cwd=ROOT)
               for name in ('game/entry.sh', 'game_data.py')]
    digest = hashlib.sha256(b'\0'.join(scripts)).hexdigest()
    dest = game_data.STORE / ('entry-' + digest)
    if not dest.exists():
        with tempfile.TemporaryDirectory(dir=game_data.STORE) as tmp:
            stage = Path(tmp) / 'entry'
            (stage / 'game').mkdir(parents=True)
            (stage / 'game/entry.sh').write_bytes(scripts[0])
            (stage / 'game/entry.sh').chmod(0o755)
            (stage / 'game_data.py').write_bytes(scripts[1])
            try:
                stage.rename(dest)
            except OSError:
                if not dest.is_dir():
                    raise
    if [(dest / name).read_bytes() for name in ('game/entry.sh', 'game_data.py')] != scripts:
        raise ValueError('game entry cache mismatch')
    return dest / 'game', dest / 'game_data.py'


def game_paths(sha):
    """Resolve the private index without publishing scripts, including for dry runs."""
    key = game_data.recipe(sha)
    paths = game_data.inputs(key)
    if paths is None:
        print(f'MJS GAP: game inputs missing (key {key}); fell back to --home-only (staged game entry, pinned names)',
              file=sys.stderr)
    return paths


def game_options(sha):
    """The pinned image, bin and submodule mirrors supply tools. Only the entry and
    verified data need explicit inputs. MJS owns pinning and upload deduplication."""
    paths = game_paths(sha)
    if paths is None:
        return None
    disc, extract, tools, expected = paths
    # m7-dualpath1: MML_TOOLS_BIN_SUM names the published tools so the entry verifies the bin it links (the share's, or its
    # farm mirror); the tree itself is not staged (game_data.resolve, docs/mjs.md "Data paths").
    return ['--portable', '--game-data', '-e', 'MML_DISC=' + disc.name, '-e', 'MML_EXTRACT=' + extract.name,
            '-e', 'MML_EXPECTED=' + expected.name, '-e', 'MML_TOOLS_BIN_SUM=' + tools.name,
            *(v for p in [*game_scripts(sha), disc, extract, expected] for v in ('--input', str(p)))]


def shell_index(command):
    """Walk known launchers only. Never search arbitrary arguments for a shell name."""
    i = 0
    while i < len(command):
        wrapper = Path(command[i]).name
        if wrapper == 'nice':
            i += 1
            if i < len(command) and command[i] == '-n':
                i += 2
        elif wrapper == 'env':
            i += 1
            while i < len(command) and re.match(r'[A-Za-z_][A-Za-z_0-9]*=', command[i]):
                i += 1
        elif wrapper == 'timeout':
            try:
                _, operands = getopt.getopt(command[i + 1:], 'k:s:v',
                                             ['foreground', 'preserve-status', 'kill-after=', 'signal=', 'verbose'])
            except getopt.GetoptError:
                return None
            i = len(command) - len(operands) + 1  # skip duration
        else:
            return i if wrapper in ('bash', 'sh') else None
    return None


def pipeline_command(command):
    """Enable pipefail in a shell's command string, leaving scripts and ordinary argv alone.

    Use POSIX-mode Bash for sh (dash can lack pipefail). Set the default inside the
    script so an explicit set +o pipefail still wins and positional arguments survive.
    """
    start = shell_index(command)
    if start is None:
        return command
    i = start + 1
    while i < len(command) and command[i] in ('--posix', '--norc', '--noprofile'):
        i += 1
    # -c selects command-string mode, but Bash still parses subsequent options.
    has_command = False
    while i < len(command) and re.fullmatch(r'[-+][a-zA-Z]+', command[i]):
        if command[i].startswith('-') and 'c' in command[i]:
            has_command = True
        flags = command[i][1:]
        i += 1
        if flags.endswith(('o', 'O')):
            i += 1
    if i < len(command) and command[i] in ('--', '-'):
        i += 1
    if not has_command or i >= len(command):
        return command
    argv = list(command)
    argv[i] = 'set -o pipefail\n' + argv[i]
    if Path(command[start]).name == 'sh':
        argv[start:start + 1] = ['bash', '--posix']
    return argv


def home_inputs():
    """m7-dualpath1fix1: the home route (an explicit --home-only job, a missing index, the publisher) runs the same verified
    entry as the plain route, not the baked /opt/mml/entry.sh, which linked /mjs/data/mml/{bin,disks} unverified. The entry
    and its resolver are this helper's committed ones (HEAD), so older revisions run under the current entry, as under the
    baked one; the names are the committed pin (game_data.pinned: the bootstrap case has no index), so the entry links only a
    share folder whose digest equals its pinned name and otherwise ends `MJS GAP: no verified <item> ...`, exit 2."""
    names = game_data.pinned()
    env = [v for var, name in zip(('MML_DISC', 'MML_EXTRACT', 'MML_TOOLS_BIN_SUM', 'MML_EXPECTED'), names)
           for v in ('-e', f'{var}={name}')]
    return ['--portable', *env, *(v for p in game_scripts('HEAD') for v in ('--input', str(p)))]


# m7-gpujobs20a: `mjs run --gpu` refuses --portable, which every other route of ours uses for its own folder. The same verified
# entry runs from the folder MJS copied the inputs to; the disc, extract, tools and expected names are the home route's.
GPU_VALUE = {'-c': '--cpus', '-m': '--mem', '-t': '--timeout', '-n': '--name', '-e': '--env', '--cpus': '--cpus', '--mem': '--mem',
             '--timeout': '--timeout', '--name': '--name', '--env': '--env', '--key': '--key', '--priority': '--priority'}
GPU_FLAGS = ('-d', '--detach', '--rerun-failed')
GPU_CPUS = 8
GPU_NOT_ENV = ('MML_DISC', 'MML_EXTRACT', 'MML_EXPECTED', 'MML_TOOLS_BIN', 'MML_GAME_', 'GAME_', 'MML_VERDICTS', 'MML_CARD', 'MJS_')
GPU_BOOTSTRAP = 'cd "$MJS_INPUTS" && exec ./game/entry.sh "$@"'


def gpu_options(options):
    """OPTIONS of a --gpu job when every one is on the closed list above, each spelled exactly, with a limit of time and 1 to
    GPU_CPUS cpus; else ValueError. The farm routes' options and what would replace the image or the entry's inputs are not on it."""
    farm = ('--portable', '--input', '--game-data', '--home-only', '--when')
    out, given, i = [], {}, 0
    while i < len(options):
        spelling, eq, value = options[i].partition('=')
        name = GPU_VALUE.get(spelling)
        if name and eq and spelling.startswith('--'):
            i += 1
        elif name and not eq and i + 1 < len(options):
            value = options[i + 1]
            i += 2
        elif options[i] in GPU_FLAGS:
            out.append(options[i])
            i += 1
            continue
        elif mjs_option(spelling) in farm:
            raise ValueError(f'--gpu refuses {spelling}: a job with the graphics card runs at home, never on the farm, and brings its '
                             'own verified inputs (docs/mjs.md, "GPU jobs")')
        else:
            raise ValueError(f'--gpu does not take {options[i]}: only {" ".join([*GPU_FLAGS, *GPU_VALUE])}')
        if name == '--env' and value.split('=')[0].startswith(GPU_NOT_ENV):
            raise ValueError(f'--gpu refuses -e {value.split("=")[0]}: the verified inputs and the card check set it')
        given[name] = value
        out += [spelling, value]
    if '--timeout' not in given:
        raise ValueError('--gpu needs -t: one job at a time has the card, so say how long it takes')
    if not re.fullmatch('[1-9][0-9]*', given.get('--cpus', '')) or int(given['--cpus']) > GPU_CPUS:
        raise ValueError(f'--gpu needs -c from 1 to {GPU_CPUS}: the card does the drawing')
    return out


def gpu_submit(sha, options, command, dry_run):
    """Submit COMMAND as the one GPU job of its revision: the home route's staged entry and pinned names, not portable."""
    options = gpu_options(options)
    if dry_run:
        print(f'mjs-dry-run: rev={sha} mode=run gpu=yes image={gpu_image_tag()} staged game entry; pinned disc, extract, expected '
              'and bin verified on the share; never the farm')
        return 0
    inputs = [v for v in home_inputs() if v != '--portable']
    return submit_image(sha, [*options, '--gpu', '--game-data', *inputs], pipeline_command(command), gpu=True)


def tools_env():
    """The code-only entry's tools name (code_entry.tools_dir verifies the bin it links against it)."""
    return ['-e', 'MML_TOOLS_BIN_SUM=' + game_data.pinned()[PREFIX_TOOLS]]


PREFIX_TOOLS = game_data.PREFIXES.index('tools-bin')


def merge_input(path):
    # One reserved basename, never an arbitrary entry input or a directory.
    p = Path(path)
    if not re.fullmatch(r'merge-[0-9a-f]{64}\.json', p.name) or p.is_symlink() or not p.is_file():
        raise ValueError('invalid merge checkpoint')
    if p.name != 'merge-' + hashlib.sha256(p.read_bytes()).hexdigest() + '.json':
        raise ValueError('wrong merge checkpoint digest')
    return ['--input', str(p.absolute())]


def main(argv):
    mode = 'map' if argv[:1] == ['--map'] else 'run'
    if mode == 'map':
        argv = argv[1:]
    if argv == ['--image-tag']:
        print(image_tag())
        return 0
    if argv == ['--gpu-image-tag']:
        print(gpu_image_tag())
        return 0
    if '--' not in argv or argv.index('--') < 1 or not argv[argv.index('--') + 1:]:
        print('usage: run.py [--map] REV [mjs options] -- CMD ... | --image-tag | --gpu-image-tag', file=sys.stderr)
        return 2
    split = argv.index('--')
    rev, options, command = argv[0], argv[1:split], argv[split + 1:]
    tip_submit = '--tip-submit' in options
    if tip_submit:
        options.remove('--tip-submit')
    kind = None
    if '--kind' in options:
        index = options.index('--kind')
        if options.count('--kind') != 1 or index + 1 == len(options):
            raise ValueError('--kind requires exactly one value')
        kind = options[index + 1]
        options = options[:index] + options[index + 2:]
    # m7-mjsfarmfirst1: a disc need tools/mjs/farmfirst.py's table misses (the home route's override; kept with the job as the
    # MJS environment value MML_HOME_REASON, which `mjs show`/listings print)
    home_reason = None
    if '--home-reason' in options:
        index = options.index('--home-reason')
        if options.count('--home-reason') != 1 or index + 1 == len(options) or not options[index + 1].strip():
            raise ValueError('--home-reason requires exactly one non-empty TEXT')
        home_reason = ' '.join(options[index + 1].split())
        options = options[:index] + options[index + 2:]
    dry_run = '--dry-run' in options
    # m7-gatevk20a: `--vk-kit NAME` stages the kept Vulkan kit NAME (tools/pc/vk_sdk.py keep; in game_data.STORE) into the
    # job's folder, for `make pc-vk-compile` there (MML_VK_KIT_NAME, set by whoever names it: the name is part of the job's
    # command, so a keyed submit is the same before and after a kit is published). `--fsr-kit NAME`: the same for the FSR kit
    # (tools/pc/fsr_kept.py keep, MML_FSR_KIT_NAME). The image route only.
    kits = {}
    for option, prefix, what in (('--vk-kit', 'tools-vkkit-', 'Vulkan'), ('--fsr-kit', 'tools-fsrkit-', 'FSR')):
        if option not in options:
            continue
        index = options.index(option)
        if options.count(option) != 1 or index + 1 == len(options) or options[index + 1].startswith('-'):
            raise ValueError(f'{option} requires exactly one NAME')
        name = options[index + 1]
        options = options[:index] + options[index + 2:]
        if not re.fullmatch(prefix + r'[0-9a-f]{16}', name) or not (game_data.STORE / name).is_dir():
            raise ValueError(f'{option} {name}: no kept {what} kit of that name in {game_data.STORE}')
        kits[option] = name
    options = [v for v in options if v != '--dry-run']
    code_only = '--code-only' in options
    options = [v for v in options if v != '--code-only']
    snapshot = '--servbot-snapshot' in options
    options = [v for v in options if v != '--servbot-snapshot']
    # m7-gatefarm2: the code-only route as a real --portable job (tools/mjs/portable_code.py); --code-ref SHA adds a tip the
    # job's git may compare with (branchclash), bundled with REV
    code_portable = '--code-portable' in options
    options = [v for v in options if v != '--code-portable']
    code_refs = []
    while '--code-ref' in options:
        index = options.index('--code-ref')
        if index + 1 == len(options):
            raise ValueError('--code-ref requires a SHA')
        code_refs.append(options[index + 1])
        options = options[:index] + options[index + 2:]
    if code_refs and not code_portable:
        raise ValueError('--code-ref is for --code-portable only')
    options = rerun_failed(options)
    # m7-mjsdefprio1: every route (run/map, portable kinds, --code-portable preparation and child) carries MML's default
    # priority when the caller gave none; an explicit --priority, 0 included, wins (tools/mjs/mjs_priority.py)
    options = mjs_priority.with_default(options)
    gpu = [v for v in options if mjs_option(v.partition('=')[0]) == '--gpu']
    if gpu:
        if kits:
            raise ValueError(f'--gpu refuses {next(iter(kits))}: a job with the graphics card stages no kept kit')
        if gpu != ['--gpu'] or mode != 'run':
            raise ValueError('--gpu is given once, without a value, and not with --map: one job runs all cases of a revision')
        if code_only or code_portable or kind is not None or snapshot or home_reason is not None or tip_submit:
            raise ValueError('--gpu refuses --code-only, --code-portable, --kind, --servbot-snapshot, --home-reason and --tip-submit: '
                             'a job with the graphics card runs at home, never on the farm')
        return gpu_submit(git('rev-parse', '--verify', rev + '^{commit}'), [v for v in options if v != '--gpu'], command, dry_run)
    home_options = [v for v in options if mjs_option(v.partition('=')[0]) == '--home-only']
    game = [v for v in options if mjs_option(v.partition('=')[0]) == '--game-data']
    if game and (home_options or code_only or code_portable or kind or any('=' in v for v in game)):
        raise ValueError('--game-data conflicts with --home-only, code or portable kinds, and takes no value')
    options = [v for v in options if v not in game]
    if kind is not None and home_options:
        raise ValueError('portable kind refuses --home-only')
    if code_only and (kind is not None or mode != 'run' or home_options):
        raise ValueError('--code-only requires run, without --kind or --home-only')
    if code_portable and (code_only or kind is not None or mode != 'run' or home_options or snapshot):
        raise ValueError('--code-portable requires run, without --code-only, --kind, --home-only or --servbot-snapshot')
    if home_reason is not None and (code_portable or code_only or kind is not None):
        raise ValueError('--home-reason is for the home route only (not --code-portable, --code-only or --kind)')
    if kits and (code_portable or code_only or kind is not None or mode != 'run'):
        raise ValueError(f'{next(iter(kits))} is for the image route only (run; not --code-portable, --code-only or --kind)')
    home_only = bool(home_options)
    if not home_only:
        rows, _ = farmfirst.classify(command, ROOT, include_fallbacks=False)
        if rows:
            name, reason = rows[0]
            print(f'mjs-submit: --game-data refused, nothing submitted: {name} ({reason}). Use --home-only.',
                  file=sys.stderr)
            return 2
    if code_portable:
        if codesnap.needs_home(' '.join(command)):
            raise ValueError('LOGO contains pictures; use normal preparation with --game-data, without --code-portable')
        return code_portable_submit(rev, options, command, code_refs, dry_run)
    if code_only and codesnap.needs_home(' '.join(command)):
        raise ValueError('LOGO contains pictures; use normal preparation with --game-data, without --code-only')
    checkpoint = []
    if '--merge-checkpoint' in options:
        i = options.index('--merge-checkpoint')
        if (mode != 'run' or kind or code_only or not game or options.count('--merge-checkpoint') != 1
                or i + 1 >= len(options)):
            raise ValueError('--merge-checkpoint requires one file and --game-data')
        checkpoint = merge_input(options[i + 1])
        del options[i:i + 2]
    refused = non_portable(options)
    if refused == '--when' and kind is None:
        print('mjs-submit: --when refused: MJS removed it (it ignores it with a note) and MML never schedules by calendar; '
              'MJS chooses when and where a job runs (docs/mjs.md)', file=sys.stderr)
        return 2
    if refused and kind is None:
        print(f'mjs-submit: {refused} refused: the image route runs the MML entry, which clones '
              '/mjs/repos and reads /mjs/data (private game data); portability requires an audited --kind '
              '(docs/mjs.md, "Source-only portable kinds")',
              file=sys.stderr)
        return 2
    wants_portable = bool(refused)
    if snapshot and (kind is not None or wants_portable):
        raise ValueError('--servbot-snapshot is for the nonportable route only (the snapshot lives in the verdict store)')
    if kind is not None:
        expected = portable.command(kind)
        if mode != 'run' or command != expected:
            raise ValueError('portable kind requires its fixed command (no map, arguments or replay): ' + ' '.join(expected))
        if wants_portable:
            # Keep MJS's abbreviation guard on the generic route. Audited kinds
            # use an even smaller exact-spelling option set, with no raw inputs.
            options = portable.options(options)
    private = not (wants_portable or code_only or home_only)
    if home_only:
        # Normalize caller spellings as well as repeats: the disc-reading entry
        # always declares its data requirement exactly once, for run and map.
        options = [v for v in options if v not in home_options] + ['--home-only']
    sha = git('rev-parse', '--verify', rev + '^{commit}')
    if home_only and kind is None and not farm_first(mode, rev, sha, options, command, home_reason, snapshot):
        return 2
    command = pipeline_command(command)
    if home_only and home_reason is not None:
        options = [*options, '-e', 'MML_HOME_REASON=' + home_reason]
    if dry_run:
        if code_only:
            found, gap = dry_snapshot(sha)
            if gap:
                print(gap, file=sys.stderr)
                return 2
            if found is None:
                print(dry_fallback(sha, mode, options))
                return 0
        if private and game_paths(sha) is None:
            private = False
            home_only = True
        print('mjs-dry-run: rev=' + sha + ' mode=' + mode + ' kind=' + str(kind)
              + ' home-only=' + ('yes' if home_only else 'no')
              + (' game-data=yes' if private or code_only else '') + (' servbot-snapshot=yes' if snapshot else '')
              + (' rerun-failed=yes' if '--rerun-failed' in options else '')
              + ''.join(f' {option[2:]}={name}' for option, name in kits.items())
              + (' source-only git archive; standard cc; no shared inputs' if wants_portable
                 else f' code-only verified {found[2]} snapshot; /mjs/repos; bin; no game resources' if code_only
                 else ' private image; verified disc and extract inputs' if private
                 else ' home route; staged game entry; pinned disc, extract, expected and bin verified on the share'))
        return 0
    if wants_portable:
        staged, digest = portable.bundle(ROOT, sha, kind)
        args = ['mjs', 'run', *options, '--input', str(staged), '--',
                'sh', staged.name + '/entry.sh', staged.name, digest, kind]
        print(f'mjs-submit: rev={sha} kind={kind} bundle={digest} input={staged}', flush=True)
        code, output, recovered = timed_submit(args, detached(options))
        if not recovered:
            print(output, end='', flush=True)
        portable.submitted(staged, code, output)
        if recovered:
            print(output, end='', flush=True)
        return code
    snap_env = []
    if snapshot:
        try:
            snap_env = servbot_snapshot()
        except SnapshotError as error:
            print(f'mjs-submit: --servbot-snapshot failed, nothing submitted: {error}', file=sys.stderr)
            return 2
        print('mjs-submit: servbot snapshot ' + ' '.join(snap_env[1::2]), file=sys.stderr)
    found = codesnap.resolve(sha, ROOT) if code_only else None
    return submit_image(sha, options + checkpoint, command, mode=mode, home_only=home_only, snap_env=snap_env,
                        tip_submit=tip_submit, found=found, fallback=code_only and found is None, kits=kits.values())


def dry_snapshot(sha):
    """(snapshot or None, None) as the real --code-only / --code-portable submit resolves it, or (None, `MJS GAP:` line) when
    the lookup itself fails (m7-snapchain2: fail closed, a dry run never prints a clean route it could not resolve)."""
    try:
        return codesnap.resolve(sha, ROOT), None
    except Exception as error:  # noqa: BLE001 -- any lookup failure is a gap; the real submit raises it
        return None, (f'MJS GAP: code-only snapshot lookup failed for {sha[:12]} ({type(error).__name__}: {error}); '
                      'the real submit would stop there; no route predicted')


# m7-snapchain3: a code-only snapshot carries asm/ and the full-disassembly split (expected/split); the plain fallback's game
# entry carries the verified extract instead, and configure.py regenerates asm/ from it, but nothing built the expected/
# objects (expected/us/...), which tools/progress.py, objdiff and diff-based lints read: dashboard job 261217-120007-ee028e
# failed on expected/us/logo/src/logo/main.c.o. Whether a command reads expected/ cannot be told from its text (a script,
# a heredoc, a tool that opens objdiff.json), so the fallback builds the whole `expected` target before every command (fails
# closed: a failed build ends the job before the command runs) and prints the time it took.
FALLBACK_EXPECTED = ('fallback_t=$SECONDS',
                     'ninja -j"${MJS_CPUS:-4}" expected',
                     'echo "mjs-fallback: expected/ built in $((SECONDS-fallback_t))s (m7-snapchain3)"')


def dry_fallback(sha, mode, options, refs=()):
    """The dry-run line of the plain fallback route submit_image(fallback=True) takes when SHA has no code-only snapshot
    (m7-snapchain2): its own key (gateplan.plain_key), the game entry + configure wrapper, private inputs or home."""
    _, key = with_plain_key(options)
    private = game_paths(sha) is not None
    return ('mjs-dry-run: rev=' + sha + ' mode=' + mode + ' kind=None home-only=' + ('no' if private else 'yes')
            + (' game-data=yes' if private else '') + ' route=plain fallback (no code-only snapshot)'
            + (' key=' + key if key else '')
            + (' rerun-failed=yes' if '--rerun-failed' in options else '')
            + ' game entry + configure wrapper + expected/ build' + (f' + {len(portable_code.norm_refs(sha, refs))} tip fetch(es)' if refs else '')
            + ('; private image; verified disc and extract inputs' if private
               else '; home route; staged game entry; pinned disc, extract, expected and bin verified on the share'))


# m7-smalltools20a: the test that runs the reviewers' wait commands needs MJS's own mjswake.py (gate.WAKE), which no job image holds.
WAIT_TEST = 'tests/test_servbot_config.py'
WAIT_LOOKUP = 'tests/conftest.py'       # hands the job's $MJS_INPUTS/mjswake.py to the test as MJSWAKE_SCRIPT
RUNS_TESTS = re.compile(r'pytest|mergetests|mjs_checks')


def wait_script_input(sha, command):
    """`--input mjswake.py` for a job whose COMMAND may run WAIT_TEST at SHA (a gate's pytest and mergetests-range, a merge job). The
    test fails without it. Inputs belong to MJS's keyed comparison, so a revision whose conftest does not look for it submits as
    before."""
    if not RUNS_TESTS.search(' '.join(map(str, command))):
        return []
    test = subprocess.run(['git', 'show', f'{sha}:{WAIT_LOOKUP}'], cwd=ROOT, capture_output=True, text=True, errors='replace')
    if test.returncode:
        print(f'mjs-submit: {WAIT_LOOKUP} not read at {sha} (git exit {test.returncode}: {test.stderr.strip()}): mjswake.py not sent, '
              f'so {WAIT_TEST} fails in the job if it looks for it', file=sys.stderr)
        return []
    if 'MJSWAKE_SCRIPT' not in test.stdout:
        return []
    import gate
    if not Path(gate.WAKE).is_file():
        print(f'mjs-submit: no {gate.WAKE} on this host: not sent, so {WAIT_TEST} fails in the job', file=sys.stderr)
        return []
    return ['--input', gate.WAKE]


def submit_image(sha, options, command, *, mode='run', home_only=False, snap_env=(), tip_submit=False,
                 found=None, fallback=False, refs=(), gpu=False, kits=()):
    options = list(options)
    for name in kits:       # m7-gatevk20a: the kept Vulkan and FSR kits, staged by name like the game inputs (main() checked them)
        options += ['--input', str(game_data.STORE / name)]
    private = not home_only and found is None and not gpu
    if fallback:
        # The game entry supplies extract but no graph. Keep caller argv separate from shell text.
        options, key = with_plain_key(options)
        print(f'mjs-submit: no code-only snapshot for {sha}; MJS has no job dependency, using plain route'
              + (f' under key {key} (m7-snapchain2: never the snapshot route\'s key)' if key else ''),
              file=sys.stderr)
        if any(not re.fullmatch('[0-9a-f]{40}', r) for r in refs):
            raise ValueError('expected full commit IDs for code refs')
        setup = ['git fetch origin ' + r for r in portable_code.norm_refs(sha, refs)]
        setup += ['.venv/bin/python configure.py --version us', *FALLBACK_EXPECTED, 'exec "$@"']
        command = ['bash', '-ec', '\n'.join(setup), 'snapshot-fallback', *command]
    entry = ['./game/entry.sh', sha, *command]
    image = image_tag()
    if gpu:
        entry = ['bash', '-c', GPU_BOOTSTRAP, 'gpu-entry', sha, *command]
        image = gpu_image_tag()
    if private:
        inputs = game_options(sha)
        if inputs is None:
            private = False
            home_only = True
            options.append('--home-only')
        else:
            options += inputs
    if home_only:
        options += home_inputs()
    if found is not None:
        folder, digest, kind_of = found
        print(f'mjs-submit: code-only {kind_of} snapshot {folder}', file=sys.stderr)
        options += ['--game-data', *tools_env()]
        entry = code_entry.bootstrap(sha, folder, digest, command)
    ref = 'refs/mjs/' + uuid.uuid4().hex
    # Keep the entry and dependency pins tied to this helper's image build inputs.
    for name in ('requirements.txt',):
        blob = subprocess.check_output(['git', 'show', f'{sha}:{name}'], cwd=ROOT)
        if blob != (ROOT / name).read_bytes():
            raise ValueError(f'{name} differs at REV; use the helper/image with matching dependency pins')
    pins = list(submodules(ROOT, sha, Path()))
    publish_all([*pins, (ROOT, SHARE / 'mml.git', sha)], ref)
    for r in portable_code.norm_refs(sha, refs):
        publish_all([(ROOT, SHARE / 'mml.git', r)], 'refs/mjs/' + uuid.uuid4().hex)
    # The reviewer verdict files config/lint_accepted.yaml names (local .team/ files), content-addressed and
    # write-once (verdicts.py); the job checks each by hash. A failed publication leaves the rule failing in the job.
    env = []
    try:
        manifest, missing = verdicts.publish_rev(sha, ROOT)
        for review in missing:
            print('mjs-submit: verdict file missing locally, not published: ' + review, file=sys.stderr)
        if manifest:
            env = ['-e', f'MML_VERDICTS={manifest}']
    except filenames.NameTooLong:
        raise
    except (OSError, ValueError, verdicts.VerdictError) as error:
        print(f'mjs-submit: verdict files not published: {error}', file=sys.stderr)
    options += wait_script_input(sha, command)
    # Explicit entry is needed because MJS starts its own shell wrapper.
    args = ['mjs', mode, '--image', image, *env, *snap_env, *options, '--', *entry]
    print('mjs-submit: rev=' + sha + ' ref=' + ref + ' image=' + image, flush=True)
    submit_dir = Path.cwd() if private else ROOT
    # MJS compares the client's cwd even outside the share. Servbot creates
    # a different checkout per test. Both tip routes use absolute inputs
    # and run in MJS scratch, so only the final CLI needs a stable cwd.
    if tip_submit:
        submit_dir = Path('/')
    if mode != 'run':
        return 2 if input_refused(args) else subprocess.run(args, cwd=submit_dir).returncode
    is_detached = detached(options)
    if not is_detached:
        print('mjs-submit: not detached (-d): no submission record written (tools/commitorder.py)', file=sys.stderr)
    code, output, _ = timed_submit(args, is_detached, cwd=submit_dir)
    print(output, end='', flush=True)
    if code == 0 and is_detached:
        record_submission(output.strip(), sha, entry)
    return code


def farm_first(mode, rev, sha, options, command, home_reason, snapshot):
    """The farm-first check of an explicit --home-only submit (m7-mjsfarmfirst1, user FARMFIRST-1211; m7-dualpath1, user
    2026-12-13; docs/mjs.md "Farm-first check"). Prints why the job goes home and returns True, or prints the plain-route line
    to use instead (--home-only dropped) and returns False (the caller exits 2, nothing submitted). Since m7-dualpath1 the
    disc and tools are on the farm too: a disc or tools need is no reason to stay home, so a run is refused unless it matches
    a row of tools/mjs/farmfirst.py's table (a reason other than the data's place), gives --home-reason, or the published game
    inputs are missing (the plain route itself falls back home then). A map is not judged (its items share one command
    template; MML maps are the suite's home function batches)."""
    rows, movable = farmfirst.classify(command, ROOT)
    for name, reason in rows:
        print(f'mjs-submit: home: {name} ({reason})', file=sys.stderr)
    if rows and movable:
        print(f'mjs-submit: split: the part after {rows[0][0]} could run on the plain route: ' + ' ; '.join(movable)
              + ' (submit it as its own job without --home-only; not split automatically)', file=sys.stderr)
    if home_reason is not None:
        print(f'mjs-submit: home: --home-reason {home_reason}', file=sys.stderr)
    if rows or home_reason is not None or mode != 'run':
        return True
    try:
        paths = game_paths(sha)
    except Exception as error:  # the guard fails safe: a lookup it cannot finish keeps the submit home, as before the guard
        print(f'mjs-submit: home: the game input lookup for {sha[:12]} failed ({type(error).__name__}: {error}); '
              'kept home (farm-first fails safe)', file=sys.stderr)
        return True
    if paths is None:
        print(f'mjs-submit: home: no published game inputs for {sha[:12]} (the plain route would fall back home too; '
              'docs/mjs.md "Private game inputs")', file=sys.stderr)
        return True
    line = farmfirst.plain_line(rev, options, command, snapshot)
    print('mjs-submit: farm-first: refused, nothing submitted: the command matches no home row of tools/mjs/farmfirst.py '
          f'and the published game inputs exist for {sha[:12]}: the plain route finds the disc and tools on home or farm '
          'paths (docs/mjs.md, "Data paths"); use:\n  ' + line
          + '\nor, for a home need the table misses, add --home-reason TEXT (docs/mjs.md, "Farm-first check")',
          file=sys.stderr)
    return False


# The preparation job's size (m7-gatefarm2fix1): a cold closure is a ~600 MB tar plus objdump/ldd over its ELF files, the bundle a
# full-history `git bundle`; a warm one is a key hit. The host waits on it once (no loop, no resubmit on a timeout).
PREP_SIZE = ('-c', '2', '-m', '4G', '-t', '30m')
PREP_WAIT = 3600


def code_portable_submit(rev, options, command, refs, dry_run):
    """Submit a code-only command as a --portable job (m7-gatefarm2) whose inputs were prepared IN MJS (m7-gatefarm2fix1): the
    host publishes REV (and the tips) to the job mirror, submits ONE keyed preparation job on the code-only route
    (portable_code.prep_command), waits for it, collects the record it wrote (portable_code.collect: names, sizes, a few hundred
    bytes of SHA256SUMS) and submits the portable job with those inputs. A failed, unfinished or incomplete preparation is an
    `MJS GAP:` line and exit 2 with nothing submitted. The host never stages, scans the closure or runs a check."""
    opts = portable_code.options(options)
    sha = git('rev-parse', '--verify', rev + '^{commit}')
    refs = [git('rev-parse', '--verify', r + '^{commit}') for r in refs]
    if dry_run:
        if codesnap.needs_home(' '.join(pipeline_command(command))):    # as code_portable_prepare refuses it
            raise ValueError('LOGO contains pictures; cannot prepare a portable code job')
        found, gap = dry_snapshot(sha)
        if gap:
            print(gap, file=sys.stderr)
            return 2
        if found is None:
            print(dry_fallback(sha, 'run', opts, refs))
            return 0
        print('mjs-dry-run: rev=' + sha + ' mode=run kind=None home-only=no game-data=yes code-portable=yes'
              + ' preparation job (code-only route, keyed) stages own-folder inputs (git bundle of REV'
              + (f' and {len(refs)} tip(s)' if refs else '')
              + ', thin over the day-rounded integration base when there is one; submodule archives, native tool closure)'
              + f' + verified {found[2]} snapshot; --portable; no /mjs path in the job'
              + ('; rerun-failed=yes (preparation and job)' if '--rerun-failed' in opts else ''))
        return 0
    pending = code_portable_prepare(sha, opts, command, refs)
    return code_portable_finish(pending) if pending else 2


def check_review_names(sha):
    """Check the committed list before submitting prep. Older trees can lack the list."""
    name = verdicts.LIST
    try:
        found = git('ls-tree', '--name-only', sha, '--', name)
        if not found:
            return
        if found != name:
            raise ValueError(f'unexpected tree entry for {name}: {found!r}')
        verdicts.named_reviews(git('show', f'{sha}:{name}'))
    except (subprocess.CalledProcessError, verdicts.VerdictError) as error:
        raise ValueError(f'cannot check {sha}:{name}: {error}') from error


def code_portable_prepare(sha, opts, command, refs):
    """Return a prep job or a plain submit for the host-side gate finisher. Never wait here."""
    opts = portable_code.options(mjs_priority.with_default(opts))     # gate.py calls this directly (m7-mjsdefprio1)
    command = pipeline_command(command)  # Also called directly by gate.py. Hash the worker argv.
    if codesnap.needs_home(' '.join(command)):
        raise ValueError('LOGO contains pictures; cannot prepare a portable code job')
    found = codesnap.resolve(sha, ROOT)
    if found is None:
        return dict(plain=True, sha=sha, opts=opts, command=list(command), refs=list(refs))
    folder, digest, kind_of = found
    check_review_names(sha)
    # m7-thinbundle1: the thin bundle's base (a day-rounded integration commit; cheap git here, checked again in the job).
    # REV's own portable_code.py parses the preparation's options: one older than thinbundle1 has no --base, and its argparse
    # takes an unknown option as the start of the trailing command (the job then dies on `required: --snapshot ...`;
    # m7-thinbundle1fix1 round 3), so the base is used only when REV's copy takes --base
    takes = prepare_options(sha)
    base = portable_code.base_commit(sha, ROOT) if '--base' in takes else None
    # m7-thinbundle1fix1: the ONE canonical base folder of BASE (lightweight metadata on this host), named on the preparation's
    # command line so that MJS mirrors it to the farm; without one the job bundles the base and code_portable_finish pins it.
    # REV's own portable_code.py runs the preparation: an older one has no --base-from (argparse would fail the job), so the
    # folder is named only when REV's copy takes it (cheap `git show`, as for requirements.txt in prep_submit)
    known = portable_code.canonical_base(base) if base and '--base-from' in takes else None
    key = portable_code.prep_key(sha, refs, command, folder, digest, image_tag(), base, known)
    key = runprune.reserve(portable_code.prep_base(), key)
    priority = [mjs_priority.value(opts) or str(mjs_priority.DEFAULT)]
    # --rerun-failed reaches the preparation job too (m7-rerunfail1): a failed preparation under the same key must rerun, or the
    # gate's resubmit would stop at the old failed preparation; a done one still comes back by its key (no new work)
    job = prep_submit(sha, refs, command, found, key, priority[:1], rerun='--rerun-failed' in opts, base=base, known=known)
    if job is None:
        return None
    return dict(sha=sha, opts=opts, command=list(command), refs=list(refs), folder=str(folder),
                kind=kind_of, key=key, job=job)


def code_portable_finish(pending):
    """Wait once for the saved prep, collect its outputs and submit its keyed child (host client only)."""
    sha, opts, command, refs = (pending[n] for n in ('sha', 'opts', 'command', 'refs'))
    if pending.get('plain'):
        return submit_image(sha, opts, command, fallback=True, refs=refs)
    folder, kind_of, key, job = Path(pending['folder']), pending['kind'], pending['key'], pending['job']
    waited = subprocess.run(['mjs', 'wait', job, '--timeout', str(PREP_WAIT)], cwd=ROOT, stdout=sys.stderr).returncode
    if waited != 0:
        state = 'is still active after the wait' if waited == 124 else 'failed'
        print(f'MJS GAP: portable code preparation job {job} (key {key}) {state} (mjs wait exit {waited}); nothing '
              f'submitted: read `mjs logs {job}`; resubmit the gate to retry a failed prep by its key', file=sys.stderr)
        return 2
    try:
        with runprune.lock(portable_code.prep_base()):
            staged, stage_digest, layer_dirs, rec = portable_code.collect(key, sha, refs, command, folder)
            os.utime(staged.parent, None)
            # the base and submodule folders (content-named, MJS sends each to the farm once) are named in the staged
            # manifest, not in the argv
            content = portable_code.extra_inputs(staged, rec)
            if rec.get("base") and rec.get("base_commit"):
                staged, stage_digest, content = winning_base(staged, stage_digest, rec, content)
    except portable_code.PrepGap as gap:
        print(f'{gap} (preparation job {job})', file=sys.stderr)
        return 2
    # m7-toollayers1: one --input per content-addressed layer (MJS sends a name it already holds no more)
    entry = portable_code.job_argv(staged, stage_digest, portable_code.argv_slot(layer_dirs, rec), folder, command)
    # The prep clone cannot see .team. Publish only REV's reviews alongside the completed prep, never inside its bundle.
    extra = []
    try:
        manifest, missing = verdicts.publish_rev(sha, ROOT, portable_dir=staged.parent)
        for review in missing:
            print('mjs-submit: verdict file missing locally, not published: ' + review, file=sys.stderr)
        if manifest:
            # Relative to the job folder's code-work/repo, two levels below the copied inputs (where older REVs' entries run
            # CMD). The entry (portable_code_entry.absolute_verdicts(job_checkout())) makes it absolute against that folder even
            # when the checkout is in $MJS_SCRATCH (m7-scratchwork1fix1), so CMD and a subprocess with another cwd find it
            # (m7-lintverdict1; older REVs' entries keep it relative).
            relative = Path('../..') / manifest.relative_to(staged.parent)
            extra = ['--input', str(manifest.parent.parent), '-e', f'MML_VERDICTS={relative}']
    except filenames.NameTooLong:
        raise
    except (OSError, ValueError, verdicts.VerdictError) as error:
        print(f'mjs-submit: verdict files not published: {error}', file=sys.stderr)
    extra += wait_script_input(sha, command)
    # m7-toollayers1: one --input per content-addressed tool layer (MJS sends a name it already holds no more), beside the
    # thin bundle's base and submodule folders (m7-thinbundle1) and the --game-data route (m7-farmgamedata1)
    args = ['mjs', 'run', '--portable', '--game-data', '--image', image_tag(), *opts,
            '--input', str(staged), *[a for f in content for a in ('--input', str(f))],
            *[a for d in layer_dirs for a in ('--input', str(d))], '--input', str(folder), *extra, '--', *entry]
    print(f'mjs-submit: rev={sha} code-portable {kind_of} snapshot {folder.name} prepared by {job} staged={staged} '
          f'content-named={",".join(f.name for f in content) or "none (full bundle)"} '
          f'layers={" ".join(d.name for d in layer_dirs)} '
          f'inputs={rec["staged_size"] + rec["layers_size"] + rec.get("base_size", 0) + rec.get("subs_size", 0)} bytes '
          f'+ snapshot (not content-named: {rec["staged_size"]} bytes)', flush=True)
    code, output, _ = timed_submit(args, detached(opts))
    print(output, end='', flush=True)
    if code == 0 and detached(opts):
        record_submission(output.strip().splitlines()[-1] if output.strip() else '', sha, entry)
        if portable_code.prep_base() == runprune.PREP_BASE:
            try:
                runprune.automatic()
            except Exception as exc:
                print(f'mjs-submit: housekeeping skipped: {exc}', file=sys.stderr)
    return code


def winning_base(staged, digest, rec, content):
    """(stage, DIGEST, content inputs) the child submits (m7-thinbundle1fix2, review finding 1). Pin this preparation's base as
    its commit's canonical one if none is (publish_base: the first publication wins, race-safe across processes and hosts by a
    hard link on the shared folder). When another finisher's base won (two preparations of different keys were submitted
    before the commit had a canonical base, so both bundled one), submit a new content-named stage whose manifest names the
    WINNING folder (portable_code.rebase_stage), never this preparation's own base: one base per commit reaches the farm. Any
    failure keeps this preparation's own stage and base (still a valid job), with one line on stderr."""
    own = staged.parent / rec["base"]
    try:
        won = portable_code.publish_base(rec["base_commit"], own)
    except (OSError, ValueError) as error:
        print(f'mjs-submit: canonical base not pinned: {error}', file=sys.stderr)
        return staged, digest, content
    if won is None or won.name == own.name:
        # nothing pinned, or the pinned base has this very content (its name is its content, MJS F73): own stage and folder
        return staged, digest, content
    try:
        moved, moved_digest = portable_code.rebase_stage(staged, won, rec["base_commit"])
    except (OSError, ValueError) as error:
        print(f'mjs-submit: canonical base {won.name} not used, own base {own.name} sent: {error}', file=sys.stderr)
        return staged, digest, content
    print(f'mjs-submit: canonical base {won} (pinned by another preparation) replaces own base {own.name}: stage '
          f'{moved.name}', file=sys.stderr)
    rec["base_size"] = portable_code.total_size(won)
    return moved, moved_digest, [won if f == own else f for f in content]


def input_refused(args):
    """True, with the reason printed, when an --input of ARGS holds a name MJS cannot copy."""
    try:
        filenames.check_inputs(args)
    except (OSError, ValueError) as error:
        print(f'mjs-submit: {error}; nothing submitted', file=sys.stderr)
        return True
    return False


def timed_submit(args, is_detached, *, cwd=None):
    """Return exit code, stdout and whether we recovered an ID after the client timed out. An input MJS could not copy
    (filenames.check_inputs) is refused here, before anything is submitted."""
    if input_refused(args):
        return 2, '', False
    try:
        result = subprocess.run(args, cwd=cwd or ROOT, text=True, capture_output=True, timeout=300)
    except subprocess.TimeoutExpired as error:
        # Partial output is bytes even in text mode. An attached job may already
        # be streaming arbitrary log lines, so prefer the client's announcement.
        stderr = (error.stderr or b'').decode(errors='replace')
        stdout = (error.stdout or b'').decode(errors='replace')
        job = r'([0-9]{6}-[0-9]{6}-[0-9a-f]{6})'
        match = re.search(r'^mjs: job ' + job + r'$', stderr, re.M)
        if not match:
            match = re.search(r'^(?:mjs: job )?' + job + r'$', stdout + '\n' + stderr, re.M)
        if not match:
            print('mjs-submit: unanswered', file=sys.stderr)
            print(stderr, end='', file=sys.stderr)
            print('MJS GAP: submit timed out before MJS returned a job id', file=sys.stderr)
            return 2, '', False
        print(f'mjs-submit: client timed out after MJS accepted job {match[1]}', file=sys.stderr)
        # Acceptance completes a detached submit. An attached wait has no verdict.
        return (0 if is_detached else 124), match[1] + '\n', True
    print(result.stderr or '', end='', file=sys.stderr)
    return result.returncode, result.stdout or '', False


def prep_submit(sha, refs, command, found, key, priority=(), rerun=False, base=None, known=None):
    """Publish REV and the tips (the mirror the job clones) and submit the preparation job by KEY (MJS returns the existing job
    for a known key). Returns its job ID, or None with an MJS GAP line. The host only publishes: a revision the mirror already
    holds gets its ref with no host-side hygiene run (audit=False); the tip layout rule for REV and every tip runs inside the
    keyed preparation job (portable_code.stage -> check_layout), and nothing leaves home unless that job passed. A missing
    revision is a real `git push`, so the git pre-push hook still runs (m7-gatefarm2fix2). RERUN adds MJS F75's
    --rerun-failed (m7-rerunfail1). BASE: the thin bundle's base commit (an ancestor of REV, so already published); KNOWN its canonical
    folder (`--base-from`, part of KEY; m7-thinbundle1fix1)."""
    folder, digest, kind_of = found
    blob = subprocess.check_output(['git', 'show', f'{sha}:requirements.txt'], cwd=ROOT)
    if blob != (ROOT / 'requirements.txt').read_bytes():
        raise ValueError('requirements.txt differs at REV; use the helper/image with matching dependency pins')
    publish_all([*submodules(ROOT, sha, Path()), (ROOT, SHARE / 'mml.git', sha)], 'refs/mjs/' + uuid.uuid4().hex, audit=False)
    for r in portable_code.norm_refs(sha, refs):
        publish_all([(ROOT, SHARE / 'mml.git', r)], 'refs/mjs/' + uuid.uuid4().hex, audit=False)
    entry = code_entry.bootstrap(sha, folder, digest,
                                 portable_code.prep_command(key, sha, refs, folder, digest, kind_of, command, base_rev=base,
                                                            base_from=known))
    # The job's output folder must exist BEFORE the submit (m7-prepfarm1): MJS mirrors the nearest existing folder of each
    # /mjs/runs path a command names, so a missing one would mean the whole mml-codeprep folder (over 4 GB: the job stays home).
    portable_code.out_dir(key).mkdir(parents=True, exist_ok=True)
    # mml1-1.0 (gateasync) always reruns a failed preparation by its key; RERUN is kept for callers and changes nothing more
    extra = ['--priority', priority[0] if priority else str(mjs_priority.DEFAULT)]
    args = ['mjs', 'run', '--image', image_tag(), '--game-data', '-d', *PREP_SIZE, *tools_env(), *extra, '-n', 'mml-codeprep-' + sha[:12],
            '--key', key, '--rerun-failed', '--', *entry]
    print(f'mjs-submit: rev={sha} code-portable preparation key={key}', file=sys.stderr, flush=True)
    code, output, _ = timed_submit(args, True)
    lines = output.strip().splitlines()
    if code != 0 or not lines or not re.fullmatch(r'[A-Za-z0-9][\w.-]*', lines[-1]):
        print(f'MJS GAP: portable code preparation not submitted (mjs run exit {code}); nothing submitted',
              file=sys.stderr)
        return None
    print(f'mjs-submit: preparation job {lines[-1]}', file=sys.stderr, flush=True)
    return lines[-1]


def prepare_options(sha):
    """The thin-bundle options (`--base`, `--base-from`) REV SHA's committed tools/mjs/portable_code.py accepts on `prepare`
    (m7-thinbundle1fix1); an unreadable copy accepts none."""
    try:
        body = subprocess.check_output(['git', 'show', f'{sha}:tools/mjs/portable_code.py'], cwd=ROOT,
                                       stderr=subprocess.DEVNULL)
    except (OSError, subprocess.CalledProcessError):
        return set()
    # the parser's own add_argument lines, not any mention: the file also builds the job command with both names (round 5)
    return {name for name in ('--base', '--base-from')
            if re.search(rb'add_argument\(\s*["\']' + re.escape(name.encode()) + rb'["\']', body)}


def detached(options):
    """OPTIONS ask `mjs run` to submit and return (-d, or --detach as MJS's argparse resolves it)."""
    return any(v == '-d' or mjs_option(v.partition('=')[0]) == '--detach' for v in options)


def record_submission(job, sha, entry):
    """Append the submit to this worktree's record (tools/commitorder.py, the pre-commit check order gate; m7-retrotool25).
    A record that cannot be written only warns: the submit itself succeeded."""
    try:
        if not re.fullmatch(r'[A-Za-z0-9][\w.-]*', job):
            raise ValueError(f'no job id in the output of mjs run: {job[:80]!r}')
        sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
        import commitorder
        commitorder.append_record({'kind': 'submit', 'job': job, 'rev': sha, 'submitted': time.time(),
                                   'argv': [str(a) for a in entry], 'cmd': shlex.join(str(a) for a in entry)}, cwd=ROOT)
    except Exception as error:  # noqa: BLE001 - a record failure must never fail the submit
        print(f'mjs-submit: warning: submission record not written: {error}', file=sys.stderr)


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f'mjs-submit: {error}', file=sys.stderr)
        sys.exit(2)
