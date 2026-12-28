#!/usr/bin/env python3
"""Bounded, paced player soak. Private XDG cards, minute telemetry, explicit verdict.

Build the normal player first (make pc-game). --mode both runs two processes, each
with at most four CPUs. The observer links the production objects with link
wrappers, enables pcperf2's measurements and samples malloc/sound counters. It does
not replace game, timing, video, or audio behavior. Null audio tests virtual sound
clock drift; device underruns are unavailable on that sink.
"""
import argparse
import concurrent.futures
import csv
import json
import hashlib
import math
import multiprocessing
from functools import partial
import os
from pathlib import Path
import re
import shlex
import signal
import select
import socket
import sys
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/pc"))
import original
from soak_control import Controller, given_card, played_card, saved_card


def build_observed(out, repo_root=None):
    obj = out / 'observer.o'
    subprocess.run(['gcc', '-std=gnu17', '-O2', '-DVERSION_PC', '-funsigned-char',
                    '-Iinclude', '-Isrc/pc/sdl', '-Isrc/pc/runtime', '-Isrc/pc/game', '-Isrc/pc/cd', '-c',
                    'tools/pc/soak_observer.c', '-o', str(obj)], cwd=ROOT, check=True)
    commands = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja', '-t',
                                        'commands', 'build/pc/pc_game'], cwd=ROOT, text=True)
    command = commands.splitlines()[-1]
    env = dict(os.environ, PKG_CONFIG_PATH=str(ROOT / 'build/pc/sdl3/install/lib/pkgconfig'))
    libs = subprocess.check_output(['pkg-config', '--static', '--libs', 'sdl3'], env=env, text=True)
    command, replacements = re.subn(r'\$\(.*?pkg-config --static --libs sdl3\)', libs.strip(), command)
    if replacements != 1:
        raise RuntimeError('unrecognized production link command')
    args = shlex.split(command)
    binary = out / 'pc_game'
    args[args.index('-o') + 1] = str(binary)
    if repo_root:
        original = 'build/pc/obj/src/pc/game/pc_main.o'
        compile_command = subprocess.check_output(['ninja', '-f', 'build/pc/build.ninja',
            '-t', 'commands', original], cwd=ROOT, text=True).splitlines()[-1]
        cc = shlex.split(compile_command)
        cc = [f'-DPC_REPO_ROOT="{repo_root}"' if x.startswith('-DPC_REPO_ROOT=') else x for x in cc]
        cc[cc.index('-o')+1] = str(out / 'pc_main.o')
        cc[cc.index('-MF')+1] = str(out / 'pc_main.o.d')
        subprocess.run(cc, cwd=ROOT, check=True)
        args[args.index(original)] = str(out / 'pc_main.o')
    args += [str(obj)] + ['-Wl,--wrap='+name for name in (
        'pc_video_open', 'pc_video_present', 'pc_audio_install', 'pc_jev_top',
        'pc_clock_set_vblank_observer', 'pc_cd_image_read', 'pc_cardhost_flush',
        'read', 'pread', 'fread', 'fseeko', 'fseeko64', 'write', 'pwrite', 'fsync', 'fdatasync', 'renameat')]
    subprocess.run(args, cwd=ROOT, check=True)
    return binary


def optional_text(path):
    """Record unavailable optional kernel telemetry explicitly (e.g. cgroup v1)."""
    try:
        return Path(path).read_text()
    except FileNotFoundError:
        return 'unavailable'


def snapshot(pid, directory, elapsed):
    status = Path(f'/proc/{pid}/status').read_text()
    match = re.search(r'^VmRSS:\s+(\d+)', status, re.M)
    return {'elapsed_s': elapsed, 'rss_bytes': int(match[1]) * 1024 if match else 0,
            'host_load': os.getloadavg(),
            'pressure': {name: Path('/proc/pressure/'+name).read_text() for name in ('cpu','memory','io')},
            'cpu_stat': Path('/proc/stat').read_text(),
            'scheduler': Path(f'/proc/{pid}/schedstat').read_text(),
            'cgroup_cpu': optional_text('/sys/fs/cgroup/cpu.stat'),
            'fds': len(list(Path(f'/proc/{pid}/fd').iterdir())),
            'files': {str(p.relative_to(directory)): p.stat().st_size
                      for p in directory.rglob('*') if p.is_file() and not p.is_symlink()}}


def sample_process(pid, controller_pid, directory, start, stop, digest_socket):
    """All proc/file scans live here, never on the input queue's consumer path."""
    next_sample = start
    card_stamp = None
    with (directory / 'samples.jsonl').open('w') as log:
        while not stop.is_set():
            now = time.monotonic()
            try:
                if now >= next_sample:
                    row = snapshot(pid, directory, now-start)
                    row['controller_schedstat'] = Path(f'/proc/{controller_pid}/schedstat').read_text()
                    log.write(json.dumps(row)+'\n'); log.flush()
                    next_sample += 60
                # The real SUPPORT save has no stdout marker. Watch the private
                # card in this process; validate only after its atomic replacement.
                card = played_card(directory)
                info = card.stat() if card.exists() else None
                changed = (info.st_ino, info.st_mtime_ns, info.st_size) if info else None
                if changed != card_stamp:
                    card_stamp = changed
                    digest = saved_card(card)
                    if digest:
                        digest_socket.send(digest.encode())
            except (FileNotFoundError, ProcessLookupError):
                break
            stop.wait(1)
        try:
            row = snapshot(pid, directory, time.monotonic()-start)
            row['controller_schedstat'] = Path(f'/proc/{controller_pid}/schedstat').read_text()
            log.write(json.dumps(row)+'\n')
        except (FileNotFoundError, ProcessLookupError):
            pass
    digest_socket.close()


def control_loop(player, channel, digests, controller, start, args):
    """Input only: no proc reads, directory walks, card hashing or game rendezvous."""
    while player.poll() is None and time.monotonic()-start < args.seconds:
        ready = select.select([channel, digests], [], [], .1)[0]
        if digests in ready:
            controller.digest = digests.recv(128).decode()
        if channel in ready:
            packet = channel.recv(4096)
            if not packet:
                break
            state = {k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)', packet.decode())}
            action = controller.step(state)
            if action is None:
                break
            for target, mask, hold in controller.scheduled:
                channel.send(f'{target} {mask} {hold}'.encode())
            controller.scheduled.clear()
            # No empty replies: the game consumes queued presses without waiting.
            if action[0]:
                channel.send(f'0 {action[0]} {action[1]}'.encode())
            if args.pilot and controller.cycles >= args.cycles:
                break


def assess(samples, metrics, duration, requested, returncode):
    failures = []
    if duration < requested: failures.append('ended before requested duration')
    if returncode not in (0, -signal.SIGTERM): failures.append(f'exit {returncode}')
    if len(samples) < int(requested // 60) - 1: failures.append('missing process telemetry')
    if len(metrics) < int(requested // 60) - 1: failures.append('missing minute telemetry')
    if not metrics: failures.append('no frame measurements')
    if any(abs(float(m['mean_hz']) - 60) > .6 for m in metrics): failures.append('mean pacing outside 60 Hz +/-1%')
    if any(int(m['stalls50']) for m in metrics): failures.append('presentation stalls >50 ms')
    if any(abs(float(m['drift_ppm'])) > 50 for m in metrics): failures.append('virtual sound/frame drift >50 ppm')
    if any(int(m['underruns']) or int(m['dropped']) for m in metrics): failures.append('audio underrun/drop')
    # Compare the final half: loading/warmup in the first half is reported separately.
    tail = samples[len(samples)//2:]
    if len(tail) > 1:
        if tail[-1]['rss_bytes'] - tail[0]['rss_bytes'] > 8*1024*1024: failures.append('late RSS growth >8 MiB')
        if endpoints(samples, 'rss_bytes')['late_per_hour'] > 4*1024*1024: failures.append('late RSS slope >4 MiB/h')
        if tail[-1]['fds'] > tail[0]['fds']: failures.append('late fd growth')
    heap_tail = metrics[len(metrics)//2:]
    if len(heap_tail) > 1 and int(heap_tail[-1]['heap_bytes']) - int(heap_tail[0]['heap_bytes']) > 8*1024*1024:
        failures.append('late allocated heap growth >8 MiB')
    if endpoints(metrics, 'heap_bytes') and endpoints(metrics, 'heap_bytes')['late_per_hour'] > 4*1024*1024:
        failures.append('late allocated heap slope >4 MiB/h')
    if samples and any(size > 128*1024*1024 for size in samples[-1]['files'].values()):
        failures.append('output file exceeds 128 MiB budget')
    return failures


def endpoints(rows, key, time_key='elapsed_s'):
    """Endpoints and least-squares growth, including the last half after warmup."""
    if not rows:
        return None
    def slope(part):
        if len(part) < 2:
            return 0
        xs = [float(r[time_key]) for r in part]
        ys = [float(r[key]) for r in part]
        xm, ym = sum(xs)/len(xs), sum(ys)/len(ys)
        denominator = sum((x-xm)**2 for x in xs)
        return sum((x-xm)*(y-ym) for x,y in zip(xs,ys))/denominator*3600 if denominator else 0
    return dict(start=float(rows[0][key]), end=float(rows[-1][key]),
                per_hour=slope(rows), late_per_hour=slope(rows[len(rows)//2:]))


def measurements(samples, metrics):
    values = {k:endpoints(samples, k) for k in ['rss_bytes','fds']}
    values.update({k:endpoints(metrics, k) for k in ['heap_bytes','mean_hz','p50_ms','p99_ms',
        'drift_ppm','underruns','dropped','reanchors']})
    for index, name in enumerate(('cpu_ns', 'runnable_delay_ns', 'timeslices')):
        rows = [dict(elapsed_s=r['elapsed_s'], value=int(r['controller_schedstat'].split()[index]))
                for r in samples if 'controller_schedstat' in r]
        values['controller_'+name] = endpoints(rows, 'value')
    values['control_max_ms'] = max((float(m.get('control_max_ms', 0)) for m in metrics), default=0)
    values['state_drops'] = sum(int(m.get('state_drops', 0)) for m in metrics)
    values['stalls50'] = sum(int(m['stalls50']) for m in metrics)
    values['max_interval_ms'] = max((float(m['max_ms']) for m in metrics), default=0)
    names = sorted({name for row in samples for name in row['files']})
    values['files'] = {name:endpoints([dict(elapsed_s=r['elapsed_s'], size=r['files'].get(name, 0))
        for r in samples], 'size') for name in names}
    return values


def coverage(directory, mode, minimum_cycles=1):
    events = [json.loads(line) for line in (directory / 'cycles.jsonl').read_text().splitlines()]
    required = (['title', 'active', 'gameplay_done', 'reset', 'attract', 'attract_seen', 'complete']
                if mode == 'route' else ['title', 'active', 'support', 'saved', 'support_done',
                                        'reset', 'attract', 'attract_seen', 'complete'])
    completed, rejected = [], []
    for end in (e for e in events if e['event'] == 'complete'):
        cycle = [e for e in events if e['cycle'] == end['cycle'] and e['event'] != 'boot']
        if [e['event'] for e in cycle] == required:
            completed.append(end)
        else:
            rejected.append(end['cycle'])
    facts = {'completed_cycles': len(completed), 'required_cycles': minimum_cycles,
             'rejected_cycles': rejected, 'states': sorted({e['event'] for e in events})}
    return facts, ([] if len(completed) >= minimum_cycles else
                   [f'{mode} completed {len(completed)}/{minimum_cycles} required cycles'])


def run_one(mode, out, binary, args):
    directory = out / mode
    directory.mkdir()
    xdg = directory / 'xdg'
    config = xdg / 'config/mml-pc'
    data = xdg / 'data/mml-pc'
    config.mkdir(parents=True); data.mkdir(parents=True)
    (config / 'config.ini').write_text(f'disc={args.disc}\nscale=1\n')
    if mode == 'menu' and args.card:
        import shutil
        shutil.copyfile(args.card, given_card(directory))
    parent, child = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
    controller = Controller(mode, ROOT, directory)
    env = dict(os.environ, XDG_CONFIG_HOME=str(xdg / 'config'), XDG_DATA_HOME=str(xdg / 'data'),
               SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy',
               SOAK_METRICS=str(directory / 'metrics.csv'), SOAK_CONTROL_FD=str(child.fileno()))
    command = original.checked([str(binary), '--play', *original.options(renderer='original'), '--no-audio', '--jev-log', str(directory / 'game.jev'),
                                '--jev-record', '--jev-step', '1800', '--trace-state'])
    if args.pilot:
        command += ['--headless']
    if args.loader:
        command = [str(args.loader.resolve()), '--library-path', str(args.loader.resolve().parent)] + command
    samples = []
    start = time.monotonic()
    with (directory / 'stdout.log').open('w') as stdout, (directory / 'stderr.log').open('w') as stderr:
        p = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stdout, stderr=stderr, pass_fds=(child.fileno(),))
        child.close()
        cpus = sorted(os.sched_getaffinity(0))
        chosen = cpus[:4] if mode == 'route' else cpus[4:8] or cpus[:4]
        os.sched_setaffinity(p.pid, chosen)
        loads = []
        if args.host_load:
            for cpu in chosen:
                loads.append(subprocess.Popen(['taskset', '-c', str(cpu), sys.executable, '-c',
                    'while True: sum(i*i for i in range(10000))'], stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL))
        (directory / 'setup.json').write_text(json.dumps({
            'command':command, 'pid':p.pid, 'start_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()),
            'cpus':chosen, 'host_load':args.host_load, 'load_pids':[load.pid for load in loads],
            'cpu_siblings': {cpu:Path(f'/sys/devices/system/cpu/cpu{cpu}/topology/thread_siblings_list').read_text().strip()
                             for cpu in chosen},
            'cpu_max':optional_text('/sys/fs/cgroup/cpu.max')}, indent=2))
        ctx = multiprocessing.get_context('spawn')
        digest_parent, digest_child = socket.socketpair(socket.AF_UNIX, socket.SOCK_DGRAM)
        stop = ctx.Event()
        sampler = ctx.Process(target=sample_process,
            args=(p.pid, os.getpid(), directory, start, stop, digest_child))
        sampler.start()
        digest_child.close()
        try:
            control_loop(p, parent, digest_parent, controller, start, args)
            duration = time.monotonic() - start
            stop.set()
            sampler.join(timeout=10)
            if sampler.is_alive():
                sampler.terminate(); sampler.join()
                controller.failure = 'sampler failed to stop'
            elif sampler.exitcode:
                controller.failure = f'sampler exit {sampler.exitcode}'
            if p.poll() is None:
                p.terminate()
            try: code = p.wait(timeout=20)
            except subprocess.TimeoutExpired:
                p.kill(); code = p.wait()
        finally:
            stop.set()
            if sampler.is_alive():
                sampler.terminate(); sampler.join()
            digest_parent.close()
            if p.poll() is None:
                p.terminate()
                try: p.wait(timeout=20)
                except subprocess.TimeoutExpired:
                    p.kill(); p.wait()
            for load in loads:
                load.terminate()
            for load in loads:
                load.wait(timeout=5)
    controller.close()
    parent.close()
    samples = [json.loads(line) for line in (directory / 'samples.jsonl').read_text().splitlines()]
    metric_path = directory / 'metrics.csv'
    with metric_path.open() if metric_path.exists() else open(os.devnull) as log:
        metrics = list(csv.DictReader(log))
    failures = assess(samples, metrics, duration, args.seconds, code)
    gaps = [float(x) for x in re.findall(r'soak stall elapsed=\S+ ms=(\S+)',
                                        (directory / 'stderr.log').read_text())]
    if gaps and 'presentation stalls >50 ms' not in failures:
        failures.append('presentation stalls >50 ms')
    if args.pilot: failures = []  # Coverage pilot, explicitly not a pacing/release check.
    if controller.failure: failures.append(controller.failure)
    facts, missing = coverage(directory, mode, args.cycles)
    failures.extend(missing)
    summary = {'mode':mode, 'duration_s':duration, 'returncode':code, 'samples':len(samples),
               'metric_minutes':len(metrics), 'measurements':measurements(samples, metrics),
               'coverage':facts, 'failures':failures, 'verdict':'FAIL' if failures else 'PASS'}
    summary['all_gaps'] = {'count':len(gaps), 'max_ms':max(gaps, default=0)}
    summary['host_load'] = args.host_load
    (directory / 'summary.json').write_text(json.dumps(summary, indent=2)+'\n')
    print(f'soak {mode}: {summary["verdict"]} ({duration:.1f}s): {"; ".join(failures)}', flush=True)
    return summary


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--seconds', type=float, default=1800)
    p.add_argument('--mode', choices=['route','menu','both'], default='both')
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--disc', type=Path, required=True)
    p.add_argument('--card', type=Path, help='optional scratch seed card for the real in-game save/load menu')
    p.add_argument('--cycles', type=int, default=2, help='minimum completed cycles per scenario')
    p.add_argument('--binary', type=Path, help='prelinked observer binary (farm package)')
    p.add_argument('--loader', type=Path, help='matching ELF loader; libraries beside it (farm package)')
    p.add_argument('--repo-root', help='root baked into the farm observer player')
    p.add_argument('--revision', help='source revision of a prelinked farm package')
    p.add_argument('--pilot', action='store_true', help='unpaced coverage only; never release evidence')
    p.add_argument('--host-load', action='store_true', help='one owned CPU pressure worker per assigned CPU')
    args = p.parse_args()
    if args.cycles < 1: p.error('--cycles must be positive')
    if not math.isfinite(args.seconds) or args.seconds < 60 or not args.disc.is_file():
        p.error('duration must be finite, >=60 s and disc must exist')
    if args.mode in ('menu', 'both') and (not args.card or not args.card.is_file()):
        p.error('--menu/--both needs --card pointing to a scratch stage-3 support-car seed (docs/pc-playthrough.md, row 16)')
    args.disc = args.disc.resolve(); args.out = args.out.resolve()
    if not args.out.is_relative_to(ROOT / 'build/pc'):
        p.error('--out must be under build/pc/')
    args.out.mkdir(parents=True, exist_ok=False)
    binary = args.binary.resolve() if args.binary else build_observed(args.out, args.repo_root)
    revision = args.revision
    if revision is None and (ROOT / '.git').exists():
        revision = subprocess.check_output(['git','rev-parse','HEAD'], cwd=ROOT, text=True).strip()
    sources = [binary, ROOT/'tools/pc/soak.py', ROOT/'tools/pc/soak_control.py',
               ROOT/'config/pc_play_kattelox.press', ROOT/'config/pc_play_savepoint.press']
    (args.out / 'manifest.json').write_text(json.dumps({'revision':revision, 'pilot':args.pilot,
        'sha256':{str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in sources}}, indent=2)+'\n')
    modes = ['route','menu'] if args.mode == 'both' else [args.mode]
    with concurrent.futures.ProcessPoolExecutor(max_workers=len(modes),
            mp_context=multiprocessing.get_context('spawn')) as pool:
        results = list(pool.map(partial(run_one, out=args.out, binary=binary, args=args), modes))
    return int(any(r['failures'] for r in results))


if __name__ == '__main__':
    raise SystemExit(main())
