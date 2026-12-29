"""Submit one committed merge or gate, wait for its MJS verdict and retain the worker log."""
import base64
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

# The controller imports the submit helper from the integration checkout. Keep it clean.
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'mjs'))
from submit import PRIORITY, SubmitTimeout, submit

JOB = r'[0-9]{6}-[0-9]{6}-[0-9a-f]{6}'
WAKE = Path.home() / 'mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py'
# MJS runs higher priorities first. Integration merges and gates hold up every lane, so they run ahead of the coder
# gates (tools/mjs/gate.py, default priority): the same value as the orchestrator's HAND MERGE recipe (m7-mergeprio1;
# at 1 the t896 merge waited 30+ min behind about 20 coder gates on 2026-12-10). MJS leaves the priority out of its
# keyed-submit comparison (mega_job_scheduler mjs/db.py `_same`), so a key first submitted at 1 still reattaches.
# PRIORITY is shared with the Servbot tip adapter.


def call(argv, **kwargs):
    return subprocess.run(argv, stdin=subprocess.DEVNULL, text=True, errors='replace', **kwargs)


def bounded(argv, timeout, output=subprocess.DEVNULL):
    # subprocess.run waits for SIGKILL on timeout, which can hang forever on
    # a dead mount. Inherit neither service locks nor the caller's pipes.
    child = subprocess.Popen(argv, stdin=subprocess.DEVNULL, stdout=output, stderr=subprocess.DEVNULL)
    try:
        return child.wait(timeout=timeout)
    except subprocess.TimeoutExpired:
        child.kill()
        raise


def probe(timeout=5):
    """Bound scheduler and disc probes independently, before creating a worktree."""
    try:
        with tempfile.TemporaryFile(mode='w+') as output:
            rc = bounded(['mjs', 'hosts'], timeout, output)
            if rc:
                raise ValueError(f'mjs hosts non-zero exit {rc}')
            output.seek(0)
            hosts = output.read()
        lines = hosts.splitlines()
        if not lines or lines[0].split() != 'HOST STATE RUNTIME SLOTS MEM LOAD NOTE'.split():
            raise ValueError('missing MJS host table')
        online = False
        for line in lines[1:]:
            if not line.strip():  # the optional cache listing follows a blank line
                break
            fields = line.split()
            if len(fields) < 6 or fields[1] not in ('online', 'offline', 'unknown', 'disabled'):
                raise ValueError('invalid MJS host row')
            runtime = fields[2]
            if runtime not in ('docker', 'podman', 'farm', 'native') and not re.fullmatch(r'wsl:[^:]+:podman', runtime):
                raise ValueError('unknown MJS runtime')
            online |= fields[1] == 'online' and runtime != 'native'
        if not online:
            raise ValueError('no enabled online build host')
        disc = '/mjs/data/mml/disks/us/MEGAMAN_LEGENDS.chd'
        if 'MML_ORCH_MJS_RUN' in os.environ and 'FAKE_ORCH_MJS' in os.environ:
            disc = str(Path(os.environ['FAKE_ORCH_MJS']) / 'disc')
        try:
            if bounded([sys.executable, '-c', 'import sys; sys.exit(not open(sys.argv[1], "rb").read(1))', disc], timeout):
                raise ValueError('disc unreadable or empty')
        except subprocess.TimeoutExpired:
            raise ValueError('disc read timed out') from None
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f'mergetip.sh: MJS NOT NOW: {error}')
        return 4
    # Signal recovery before Git can refuse a merge or a long worker starts.
    orch = Path('.team/orch')
    paused = orch / 'mjs-paused'
    if paused.exists():
        paused.unlink()
        (orch / 'am-mjs.log').write_text('AUTOMERGE resumed: MJS available\n')
    return 0


def submission_inputs(root, key, mode, worker_args, publisher=None):
    # Both controllers hold their locks here. MJS compares the full environment and command on
    # a keyed submit, even when it is only reattaching to a job whose waiter was interrupted.
    directory = root / '.team/orch/mjs-inputs'
    directory.mkdir(parents=True, exist_ok=True)
    snapshot = directory / (hashlib.sha256(key.encode()).hexdigest() + '.json')
    if snapshot.exists():
        data = json.loads(snapshot.read_text())
    else:
        times = root / '.team/orch/pytest-times.tsv'
        data = {'times': base64.b64encode(times.read_bytes()).decode('ascii') if times.is_file() else '',
                'merge_args': worker_args if mode == 'merge' else None,
                'forced_gate': mode == 'gate' and worker_args == ['1'],
                'vk_kit': vk_kit(Path(publisher)) if mode == 'merge' and publisher else '',
                'fsr_kit': fsr_kit(Path(publisher)) if mode == 'merge' and publisher else ''}
        temp = snapshot.with_suffix('.tmp')
        temp.write_text(json.dumps(data))
        temp.replace(snapshot)
    # A successful forced gate updates splat-inputs.sha. Repeating that gate still asks for
    # its original (stronger) check. A newly required force stays in the submitted command.
    if mode == 'merge':
        # Older snapshots have no arguments. A mismatch then fails closed at MJS.
        saved = data.get('merge_args', worker_args)
        if not isinstance(saved, list) or not all(isinstance(arg, str) for arg in saved):
            raise ValueError('invalid merge argument snapshot')
        if saved[:4] != worker_args[:4]:
            raise ValueError('merge inputs changed under the same key')
        worker_args = saved
    return data['times'], ['1'] if data['forced_gate'] else worker_args, data.get('vk_kit') or '', data.get('fsr_kit') or ''


class AdmissionUnavailable(ValueError):
    """No usable submission answer. Reattach under the same key."""


def submission_id(reply, key):
    ids = re.findall('^(' + JOB + ')$', reply.stdout, re.M)
    if reply.returncode:
        reason = reply.stdout.strip().splitlines()[-1:] or [f'submit exit {reply.returncode}']
        if reply.returncode == 2 and reason[0] in {
                'mjs: no enabled host can ever run this job (check cpus, memory, image, --os)',
                'mjs: share /mjs is not available',
                'MJS GAP: submit timed out before MJS returned a job id'}:
            raise AdmissionUnavailable(f'{reason[0]}; retain key {key}')
        raise ValueError('submission refused: ' + reason[0])
    if len(ids) != 1:
        raise AdmissionUnavailable(f'no unique job ID; retain key {key}')
    return ids[0]


def vk_kit(root):
    """m7-gatevk20a: the kept Vulkan kit's name for the lock of the tree ROOT when the store holds it, else ''. Read once per
    key (the snapshot above): a kit published later does not change a job that is only reattached."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'pc'))
    import vk_sdk
    try:
        return vk_sdk.kept_in_store((root / 'tools/tools.lock').read_text()) or ''
    except (OSError, vk_sdk.Problem):
        return ''


def fsr_kit(root):
    """m7-gatevk20afix1: the same for the kept FSR kit (tools/pc/fsr_kept.py), which the tree ROOT's own script names."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'pc'))
    import fsr_kept
    import vk_sdk
    try:
        return fsr_kept.kept_in_store(root) or ''
    except (OSError, vk_sdk.Problem):
        return ''


def run(mode, name, rev, publisher, result, log, worker_args):
    root = Path.cwd()
    runner = os.environ.get('MML_ORCH_MJS_RUN', str(Path(publisher) / 'tools/mjs/run.py'))
    interpreter = sys.executable if 'MML_ORCH_MJS_RUN' in os.environ else str(root / '.venv/bin/python')
    wake = os.environ.get('MML_ORCH_MJS_WAKE', str(WAKE))
    # The project entry materializes the disc and the build. Both jobs gate integration.
    options = ['-d', '--game-data', '-c', '8', '-m', '16G', '-t', '4h' if mode == 'gate' else '90m',
               '--priority', PRIORITY, '-n', f'mml-{mode}-{name}']
    job = ''
    terminal = False
    # A rerun the orchestrator asked for (`orch_automerge.py --rerun TIP` sets MML_ORCH_MJS_RERUN=N on that tip's merges; m7-splatrc1)
    # gets its own key: the same key would hand back the cached failed job of an unchanged merge sha. N stays set on every later
    # attempt at that tip revision, so a poll after an interrupted wait reattaches to the rerun job instead of launching another.
    rerun = os.environ.get('MML_ORCH_MJS_RERUN', '')
    if rerun and not rerun.isdigit():
        result.write_text(f'unassigned\nMJS: MML_ORCH_MJS_RERUN={rerun!r} is not a count\n')
        return 1
    original_key = f'mml-{mode}-{name}-{rev[:12]}' + (f'-rerun{int(rerun)}' if rerun and int(rerun) else '')
    digest = hashlib.sha256(original_key.encode()).hexdigest()
    snapshot = root / '.team/orch/mjs-inputs' / (digest + '.json')
    receipt = root / '.team/orch/mjs-verdicts' / (digest + '.json')
    try:
        # A small successful-verdict receipt replaces the potentially large timing input.
        # Repeating a green gate must not resubmit with changed timings or a weaker force
        # flag after splat-inputs.sha was updated. Reconfirm its scheduler identity first.
        if receipt.exists():
            saved = json.loads(receipt.read_text())
            job = saved['job']
            record = json.loads(call(['mjs', 'status', job, '--json'], capture_output=True,
                                     check=True, timeout=60).stdout)
            if record is None:
                # MJS prunes old jobs. Their receipts no longer prove a reusable PASS.
                receipt.unlink()
                job = ''
            elif (not isinstance(record, dict) or record.get('id') != job or record.get('key') != saved['key']
                    or record.get('active') or record.get('state') != 'done' or record.get('exit') != 0
                    or saved['rev'] != rev or saved['key'] not in (original_key, original_key + '-retry1')
                    or (mode == 'gate' and worker_args == ['1'] and not saved['forced_gate'])
                    or (mode != 'gate' and saved.get('worker_args') != worker_args)):
                raise ValueError('successful receipt does not prove the requested check')
            else:
                print(f'orch-mjs: reused validated PASS for {rev} job {job}', file=log, flush=True)
                result.write_text(job + '\n')
                return 0
        times, worker_args, kit, fsr = submission_inputs(root, original_key, mode, worker_args, publisher)
        if times:
            options += ['-e', 'MML_PYTEST_TIMES=' + times]
        if kit:     # m7-gatevk20a: the merge check's `make pc-vk-compile` takes the kept kit instead of a download and a build
            options += ['--vk-kit', kit, '-e', 'MML_VK_KIT_NAME=' + kit]
        if fsr:
            options += ['--fsr-kit', fsr, '-e', 'MML_FSR_KIT_NAME=' + fsr]
        for suffix in ('', '-retry1'):
            terminal = False
            key = original_key + suffix
            cmd = [interpreter, runner, rev, *options, '--key', key, '--',
                   'bash', 'tools/orch/mjs_checks.sh', mode, rev, *worker_args]
            # The merge publisher is a fresh temporary worktree on each attempt.
            # Keep the submit cwd stable for MJS's keyed comparison. The absolute
            # runner path still selects the candidate checkout for publication.
            # Only an unanswered submission can defer a merge. Once we have
            # an ID, even a bad status or a missing verdict follows the hold path.
            try:
                reply = submit(cmd, key, cwd=root)
                print(reply.stdout, file=log, flush=True)
                job = submission_id(reply, key)
            except (AdmissionUnavailable, SubmitTimeout, TimeoutError, ConnectionError) as error:
                if mode != 'merge':
                    raise
                result.write_text(f'unassigned\nMJS: {error}\n')
                return 4
            print(f'orch-mjs: {key} job {job}', file=log, flush=True)
            call([sys.executable, wake, job], stdout=log, stderr=subprocess.STDOUT)
            # A waiter can time out or die. Only the scheduler can confirm the keyed job ended.
            record = json.loads(call(['mjs', 'status', job, '--json'], capture_output=True,
                                     check=True, timeout=60).stdout)
            if record.get('id') != job or record.get('key') != key:
                raise ValueError('scheduler record does not match the submission')
            state = record.get('state')
            markers = []
            patch_failed = False
            # The test files the worker selected and how many it says it runs (0: it said there is none), before any test's own output.
            chosen, announced = [], None
            verdict_line = re.compile(r'orch-mjs ' + rev + r' (PASS|FAILED|ERROR|CONFLICT|PARTS)(?: (.*))?')
            with tempfile.TemporaryFile(mode='w+', encoding='utf-8', errors='replace') as output:
                logs = call(['mjs', 'logs', job], stdout=output, stderr=subprocess.STDOUT, timeout=120)
                output.seek(0)
                for line in output:
                    log.write(line)
                    match = verdict_line.fullmatch(line.rstrip('\n'))
                    if match:
                        markers.append((match[1], match[2] or ''))
                    pick = announced is None and re.match(
                        r'mergetests: (?:selected (tests/\S+\.py) |build job: (\d+) files|no test to run )', line)
                    if pick and pick[1]:
                        chosen.append(pick[1])
                    elif pick:
                        announced = int(pick[2] or 0)
                    if line.startswith('maspsx-patch:') and ('neither applies' in line or ' failed' in line):
                        patch_failed = True
                log.flush()
            if logs.returncode:
                raise ValueError('could not read worker logs')
            if record.get('active') or state in ('queued', 'starting', 'running'):
                raise ValueError('wait ended while job was active; reattach using the same key')
            if state == 'done' and record.get('exit') == 0:
                work = Path('/mjs/jobs') / job / 'work'
                if 'MML_ORCH_MJS_RUN' in os.environ and 'FAKE_ORCH_MJS' in os.environ:
                    work = Path(os.environ['FAKE_ORCH_MJS']) / job
                if mode == 'merge' and len(markers) == 1 and markers[0][0] == 'PARTS':
                    # Do not write a build-only receipt. Reattachment revalidates
                    # every keyed part, including its independent collection.
                    from merge_dispatch import dispatch, PartFailure
                    from merge_parts import checkpoint
                    from mergetests import load_times
                    with tempfile.TemporaryDirectory() as folder:
                        tsv = Path(folder) / 'times'
                        tsv.write_bytes(base64.b64decode(times, validate=True))
                        products, plan = markers[0][1].split(' ', 1)
                        if not re.fullmatch('[0-9a-f]{64}', products):
                            raise ValueError('invalid merge build products')
                        paths = checkpoint(work / 'merge-products.json', products)
                        try:
                            jobs = dispatch(json.loads(plan), (rev, worker_args[1], rev, name, rerun),
                                            runner, log, load_times(tsv) or {}, products=paths, force=worker_args[0])
                        except PartFailure as error:
                            if error.deferred:
                                result.write_text(f'unassigned\nMJS: {error}\n')
                                return 4
                            job = error.job
                            raise
                    result.write_text('\n'.join([job, *jobs]) + '\n')
                    return 0
                if markers != [('PASS', '')]:
                    raise ValueError('missing or conflicting worker verdict')
                if mode == 'merge' and announced != len(chosen):
                    raise ValueError(f'worker log names {len(chosen)} selected files, the worker ran {announced}')
                if mode == 'merge' and chosen:
                    from merge_dispatch import confirm_inline
                    from mergetests import load_times
                    with tempfile.TemporaryDirectory() as folder:
                        tsv = Path(folder) / 'times'
                        tsv.write_bytes(base64.b64decode(times, validate=True))
                        confirm_inline(chosen, work / 'merge.jsonl', log, load_times(tsv) or {})
                receipt.parent.mkdir(parents=True, exist_ok=True)
                temp = receipt.with_suffix('.tmp')
                temp.write_text(json.dumps({'job': job, 'key': key, 'rev': rev,
                                            'forced_gate': mode == 'gate' and worker_args == ['1'],
                                            'worker_args': worker_args}))
                temp.replace(receipt)
                terminal = True
                result.write_text(job + '\n')
                return 0
            if state == 'failed' and len(markers) == 1 and markers[0][0] != 'PASS':
                kind, step = markers[0]
                if kind == 'CONFLICT':
                    files = step.split()
                    if not files or set(files) - {'docs/claims.md', 'src/pc/functest/functest.h', 'src/pc/functest/main.c'}:
                        raise ValueError('invalid conflict paths in worker verdict')
                    result.write_text('\n'.join([job, *files]) + '\n')
                    terminal = True
                    return 3
                result.write_text(f'{job}\n{step}\n')
                terminal = True
                return 2 if kind == 'ERROR' else 1
            if state == 'failed' and patch_failed:
                result.write_text(job + '\nsubmodule update: cannot apply maspsx patches\n')
                terminal = True
                return 1
            # A confirmed infrastructure failure gets one new key. A waiter timeout, refusal,
            # normal command failure or cancellation never launches another copy.
            reason = record.get('reason') or state
            infrastructure = state == 'lost' or (state == 'failed' and re.search(
                r'out of memory|node (?:lost|unreachable)|infrastructure|failed to start container',
                reason, re.I))
            if not suffix and infrastructure:
                print(f'orch-mjs: infrastructure failure in {job}: {reason}; one retry', file=log, flush=True)
                continue
            raise ValueError(f'{reason}; no worker verdict')
    except (OSError, ValueError, KeyError, TypeError, IndexError, subprocess.SubprocessError) as error:
        reason = " ".join(str(error).splitlines())
        result.write_text(f'{job or "unassigned"}\nMJS: {reason}\n')
        return 1
    finally:
        # An interrupted waiter, unknown status or lost worker must keep the original
        # keyed command inputs for reattachment until a worker verdict has been accepted.
        if terminal:
            snapshot.unlink(missing_ok=True)


if __name__ == '__main__':
    if sys.argv[1:] == ['--probe']:
        sys.exit(probe())
    mode, name, rev, publisher, result, log, *rest = sys.argv[1:]
    with open(log, 'a') as stream:
        sys.exit(run(mode, name, rev, publisher, Path(result), stream, rest))
