#!/usr/bin/env python3
"""Bounded, paced player soak. Private XDG cards, minute telemetry, explicit verdict.

Build the normal player first (make pc-game). --mode both runs two processes, each
with at most four CPUs. The observer links the production objects with three API
wrappers, enables pcperf2's measurements and samples malloc/sound counters. It does
not replace game, timing, video, or audio behavior. Null audio tests virtual sound
clock drift; device underruns are unavailable on that sink.
"""
import argparse
import concurrent.futures
import csv
import json
import os
from pathlib import Path
import random
import re
import shlex
import signal
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]


def build_observed(out):
    obj = out / 'observer.o'
    subprocess.run(['gcc', '-std=gnu17', '-O2', '-DVERSION_PC', '-funsigned-char',
                    '-Iinclude', '-Isrc/pc/sdl', '-Isrc/pc/runtime', '-c',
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
    args += [str(obj), '-Wl,--wrap=pc_video_open', '-Wl,--wrap=pc_video_present',
             '-Wl,--wrap=pc_audio_install']
    subprocess.run(args, cwd=ROOT, check=True)
    return binary


def route_script(seconds, seed):
    # Preserve committed lane6 presses; append deterministic exploration and reset.
    route = (ROOT / 'config/pc_play_kattelox.press').read_text()
    rng = random.Random(seed)
    lines = []
    for base in range(0, int(seconds * 60) + 36000, 36000):
        for raw in route.splitlines():
            line = raw.split('#')[0].strip()
            if line:
                moment, button = line.split()
                lines.append(f'pass:{int(moment[5:]) + base} {button}')
        for p in range(base + 27000, base + 35000, 120):
            lines.append(f'pass:{p} {rng.choice(["UP", "DOWN", "LEFT", "RIGHT", "R2+SQUARE", "CROSS", "CIRCLE"])},60')
        lines.append(f'pass:{base + 35000} SELECT+START,150')
    return '\n'.join(lines) + '\n'


def menu_script(seconds):
    # CD anchors follow boot and resets; large pass gaps exercise idle/attract.
    # Savepoint seed is made separately by the existing stage-card generator.
    source = (ROOT / 'config/pc_play_savepoint.press').read_text()
    return source + '\npass:12500 START,6\npass:12800 TRIANGLE,6\npass:13100 START,6\npass:17000 SELECT+START,150\n' + '\n'.join(
        f'pass:{p} {button},6' for p in range(35000, int(seconds * 60) + 1, 18000)
        for p, button in [(p, 'START'), (p + 300, 'TRIANGLE'), (p + 600, 'START'),
                          (p + 900, 'START')]) + '\n'


def snapshot(pid, directory, elapsed):
    status = Path(f'/proc/{pid}/status').read_text()
    match = re.search(r'^VmRSS:\s+(\d+)', status, re.M)
    return {'elapsed_s': elapsed, 'rss_bytes': int(match[1]) * 1024 if match else 0,
            'host_load': os.getloadavg(),
            'fds': len(list(Path(f'/proc/{pid}/fd').iterdir())),
            'files': {str(p.relative_to(directory)): p.stat().st_size
                      for p in directory.rglob('*') if p.is_file() and not p.is_symlink()}}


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
    values['stalls50'] = sum(int(m['stalls50']) for m in metrics)
    values['max_interval_ms'] = max((float(m['max_ms']) for m in metrics), default=0)
    names = sorted({name for row in samples for name in row['files']})
    values['files'] = {name:endpoints([dict(elapsed_s=r['elapsed_s'], size=r['files'].get(name, 0))
        for r in samples], 'size') for name in names}
    return values


def coverage(directory, mode):
    """Reject a paced but inactive route or an uncompleted in-game save."""
    probes = []
    trace = directory / 'game.jev'
    for line in trace.read_text().splitlines() if trace.exists() else []:
        if line.startswith('S '):
            probes.append(dict(re.findall(r'(\w+)=(-?\d+)', line)))
    failures = []
    facts = {'state_probes': len(probes)}
    if not probes:
        return facts, ['missing scenario state probes']
    if mode == 'route':
        # Moving a prompt selection is not renewed route/gameplay progress.
        ignored = ('pass', 'ask', 'sel')
        last = {k:v for k,v in probes[-1].items() if k not in ignored}
        first_same = len(probes)-1
        while first_same and {k:v for k,v in probes[first_same-1].items() if k not in ignored} == last:
            first_same -= 1
        facts['unchanged_tail_passes'] = int(probes[-1]['pass'])-int(probes[first_same]['pass'])
        if facts['unchanged_tail_passes'] >= 3600:
            failures.append('route state unchanged for >=3600 passes despite scripted input')
        facts['stages'] = sorted({int(p['stage']) for p in probes})
    else:
        # The supplied seed has DASH00; the script explicitly saves into file 2.
        card_path = directory / 'xdg/data/mml-pc/card1.mcd'
        card = card_path.read_bytes() if card_path.exists() else b''
        facts['saved_file_2'] = any(card[i*128] == 0x51 and
            card[i*128+10:i*128+30].rstrip(b'\0') == b'BASLUS-00603-DASH01'
            for i in range(1, 16)) if len(card) == 131072 else False
        if not facts['saved_file_2']:
            failures.append('menu did not create the scripted DASH01 save')
    return facts, failures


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
        shutil.copyfile(args.card, data / 'card1.mcd')
    script = directory / 'press.txt'
    script.write_text(route_script(args.seconds, args.seed) if mode == 'route' else menu_script(args.seconds))
    env = dict(os.environ, XDG_CONFIG_HOME=str(xdg / 'config'), XDG_DATA_HOME=str(xdg / 'data'),
               SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy',
               SOAK_METRICS=str(directory / 'metrics.csv'))
    command = [str(binary), '--play', '--no-audio', '--press-file', str(script),
               '--jev-log', str(directory / 'game.jev'), '--jev-record', '--jev-step', '1800', '--trace-state']
    samples = []
    start = time.monotonic()
    with (directory / 'stdout.log').open('w') as stdout, (directory / 'stderr.log').open('w') as stderr:
        p = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stdout, stderr=stderr)
        cpus = sorted(os.sched_getaffinity(0))
        os.sched_setaffinity(p.pid, cpus[:4] if mode == 'route' else cpus[4:8] or cpus[:4])
        (directory / 'setup.json').write_text(json.dumps({'command':command, 'pid':p.pid, 'start_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()), 'cpus':sorted(os.sched_getaffinity(p.pid)), 'seed':args.seed}, indent=2))
        with (directory / 'samples.jsonl').open('w') as log:
            next_sample = start
            while p.poll() is None and time.monotonic() - start < args.seconds:
                now = time.monotonic()
                if now >= next_sample:
                    try: row = snapshot(p.pid, directory, now-start)
                    except (FileNotFoundError, ProcessLookupError, PermissionError): break
                    samples.append(row); log.write(json.dumps(row)+'\n'); log.flush()
                    next_sample += 60
                time.sleep(min(1, max(0, start + args.seconds - time.monotonic())))
            duration = time.monotonic() - start
            if p.poll() is None:
                samples.append(snapshot(p.pid, directory, duration))
                log.write(json.dumps(samples[-1])+'\n'); log.flush()
                p.terminate()
            try: code = p.wait(timeout=20)
            except subprocess.TimeoutExpired:
                p.kill(); code = p.wait()
    metric_path = directory / 'metrics.csv'
    with metric_path.open() if metric_path.exists() else open(os.devnull) as log:
        metrics = list(csv.DictReader(log))
    failures = assess(samples, metrics, duration, args.seconds, code)
    facts, missing = coverage(directory, mode)
    failures.extend(missing)
    summary = {'mode':mode, 'duration_s':duration, 'returncode':code, 'samples':len(samples),
               'metric_minutes':len(metrics), 'measurements':measurements(samples, metrics),
               'coverage':facts, 'failures':failures, 'verdict':'FAIL' if failures else 'PASS'}
    (directory / 'summary.json').write_text(json.dumps(summary, indent=2)+'\n')
    print(f'soak {mode}: {summary["verdict"]} ({duration:.1f}s): {"; ".join(failures)}', flush=True)
    return summary


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--seconds', type=float, default=1200)
    p.add_argument('--mode', choices=['route','menu','both'], default='both')
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--disc', type=Path, required=True)
    p.add_argument('--card', type=Path, help='optional scratch seed card for the real in-game save/load menu')
    p.add_argument('--seed', type=int, default=117)
    args = p.parse_args()
    if args.seconds < 60 or not args.disc.is_file(): p.error('duration must be >=60 s and disc must exist')
    if args.mode in ('menu', 'both') and (not args.card or not args.card.is_file()):
        p.error('--menu/--both needs --card pointing to a scratch stage-3 support-car seed (docs/pc-playthrough.md, row 16)')
    args.disc = args.disc.resolve(); args.out = args.out.resolve()
    if not args.out.is_relative_to(ROOT / 'build/pc'):
        p.error('--out must be under build/pc/')
    args.out.mkdir(parents=True, exist_ok=False)
    binary = build_observed(args.out)
    modes = ['route','menu'] if args.mode == 'both' else [args.mode]
    with concurrent.futures.ThreadPoolExecutor(max_workers=len(modes)) as pool:
        results = list(pool.map(lambda mode: run_one(mode, args.out, binary, args), modes))
    return int(any(r['failures'] for r in results))


if __name__ == '__main__':
    raise SystemExit(main())
