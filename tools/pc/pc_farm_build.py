#!/usr/bin/env python3
"""Build committed PC programs on MJS and fetch hash-verified outputs.

Dirty or unreachable checkouts stop without building. The explicit --local
and --win-check backends, or invocation inside MJS, build in the current
runtime root. Heavy builds must run in an MJS job. --collect recovers a
retained scheduler-backed result after the waiter disappears.
"""
import argparse
import json
import math
import os
import re
import secrets
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.append(str(Path(__file__).resolve().parents[1]))
import functest_farm as ff                       # noqa: E402  (mjs_suite and the size rules)
import build_rev                                # noqa: E402  (the link step's build-revision sidecars)

DISC_PROGRAMS = ("build/pc/pc_cdcheck", "build/pc/pc_xacheck", "build/pc/pc_datacheck")


from tip_test import status as mjs_status
import tip_policy


MJS_RUNS = Path('/mjs/runs/mml-mjswire1-build')


def mjs_build_run(value):
    path = Path(value)
    if path.parent != MJS_RUNS or not re.fullmatch(r'pcb-[0-9a-f]{16}', path.name) or path.is_symlink():
        raise ValueError('invalid MJS build run directory')
    return path


def mjs_build_provenance(binary, rev):
    rec = json.loads(build_rev.sidecar(binary).read_text())
    return rec.get('rev') == rev and rec.get('dirty') is False and rec.get('sha256') == build_rev.sha256_file(binary)


def mjs_build_worker(value, root=ROOT):
    run = mjs_build_run(value)
    spec = json.loads((run/'request.json').read_text())
    actual = subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip()
    if actual != spec['rev'] or not os.path.isabs(spec['repo_root']):
        raise ValueError('worker revision/root mismatch')
    cpus = max(1,min(16,int(os.environ.get('MJS_CPUS','1'))))
    env = dict(os.environ, PC_JOBS=str(cpus))
    subprocess.run(['nice','make','all'],cwd=root,env=env,check=True)
    for mode in ('pc','pc-san'):
        cmd = [sys.executable,'tools/pc/configure_pc.py','--repo-root',spec['repo_root']]
        if mode == 'pc-san': cmd.append('--sanitize')
        subprocess.run(cmd,cwd=root,env=env,check=True)
        targets = ['pc',*DISC_PROGRAMS] if mode == 'pc' else ['pc']
        subprocess.run(['nice','ninja','-f',f'build/{mode}/build.ninja','-j',str(cpus),*targets],cwd=root,env=env,check=True)
    stage = run/'result.tmp'
    stage.mkdir()
    files = {}
    for mode in ('pc','pc-san'):
        base = root/'build'/mode
        candidates = [*base.glob('pc_*'),base/'syms.ld']
        for src in candidates:
            if src.is_symlink(): raise ValueError('symlink build output')
            if not src.is_file(): continue
            rel = str(src.relative_to(root))
            if not re.fullmatch(r'build/(?:pc|pc-san)/(?:pc_[A-Za-z0-9_]+(?:\.rev)?|syms\.ld)',rel):
                continue
            dest = stage/rel
            dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src,dest)
            dest.chmod(0o644 if src.suffix in ('.rev','.ld') else 0o755)
            files[rel] = build_rev.sha256_file(dest)
    for mode in ('pc','pc-san'):
        binary = stage/'build'/mode/'pc_functest'
        if not mjs_build_provenance(binary,spec['rev']):
            raise ValueError('missing or dirty build provenance')
    (stage/'manifest.json').write_text(json.dumps(dict(rev=spec['rev'],repo_root=spec['repo_root'],files=files)))
    ff.mjs_suite.readable_tree(stage)
    stage.rename(run/'result')
    print('mjs-pc-build: published '+str(run/'result'),flush=True)
    return 0


def mjs_build_collect(job,root=ROOT):
    record = mjs_status(job)
    run = mjs_build_run(record['argv'][record['argv'].index('--mjs-worker')+1])
    spec = json.loads((run/'request.json').read_text())
    if record.get('key') != f"mml-mjswire1-pcb-{spec['rev']}-{run.name[4:]}":
        raise ValueError('scheduler key/request mismatch')
    if record.get('state') != 'done' or record.get('exit') != 0:
        raise ValueError('build has no successful terminal verdict')
    result = run/'result'
    if result.is_symlink() or (result/'build').is_symlink():
        raise ValueError('symlink result directory')
    manifest = json.loads((result/'manifest.json').read_text())
    if manifest.get('rev') != spec['rev'] or manifest.get('repo_root') != spec['repo_root']:
        raise ValueError('build manifest provenance mismatch')
    files = manifest['files']
    required = {f'build/{m}/{n}' for m in ('pc','pc-san') for n in ('pc_functest','pc_functest.rev','syms.ld')} | set(DISC_PROGRAMS)
    if not required <= files.keys(): raise ValueError('incomplete build manifest')
    for rel,digest in files.items():
        if not re.fullmatch(r'build/(?:pc|pc-san)/(?:pc_[A-Za-z0-9_]+(?:\.rev)?|syms\.ld)',rel):
            raise ValueError('unsafe build output path')
        src = result/rel
        if src.is_symlink() or src.parent.is_symlink() or not src.is_file() or build_rev.sha256_file(src) != digest:
            raise ValueError('build output checksum or type mismatch')
    if (root/'build').is_symlink(): raise ValueError('symlink build destination')
    for mode in ('pc','pc-san'):
        if not mjs_build_provenance(result/'build'/mode/'pc_functest',spec['rev']):
            raise ValueError('missing or dirty build provenance')
        dest = root/'build'/mode
        if dest.is_symlink(): raise ValueError('symlink build destination')
        dest.mkdir(parents=True,exist_ok=True)
    for rel in files:
        dest = root/rel
        temp = dest.with_name(dest.name+'.mjs.tmp')
        if dest.is_symlink() or temp.exists() or temp.is_symlink():
            raise ValueError('occupied or symlink output destination')
    # All outputs are verified before replacing any local program. A missing
    # sidecar can never vouch for a binary retained from an older build.
    for mode in ('pc','pc-san'):
        for old in (root/'build'/mode).glob('pc_*.rev'): old.unlink()
    for rel in files:
        dest = root/rel
        if dest.is_symlink(): raise ValueError('symlink output destination')
        temp = dest.with_name(dest.name+'.mjs.tmp')
        if temp.exists() or temp.is_symlink(): raise ValueError('occupied output staging path')
        shutil.copyfile(result/rel,temp)
        temp.chmod(0o644 if dest.suffix in ('.rev','.ld') else 0o755)
        temp.replace(dest)
    print(f"pc-farm-build: PASS (MJS job {job}; rev {spec['rev']}; {len(files)} verified outputs)",flush=True)
    return 0


def main(argv=None,root=ROOT):
    ap = argparse.ArgumentParser(description='Build committed PC programs on MJS and fetch hash-verified outputs; no automatic outage fallback.')
    ap.add_argument('--repo-root')
    ap.add_argument('--cpus',type=int,default=8)
    ap.add_argument('--mem',default='12G')
    ap.add_argument('--time',default='45m')
    ap.add_argument('--deadline',type=float,default=14400)
    tip_policy.options(ap)
    ap.add_argument('--local',action='store_true',help='explicit build backend for an MJS job')
    ap.add_argument('--local-in-window',action='store_true',help=argparse.SUPPRESS)
    ap.add_argument('--win-check',action='store_true',help='explicit Windows cross-build backend; invoke in an MJS job with MinGW')
    ap.add_argument('--collect')
    ap.add_argument('--mjs-worker',help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    job = None
    try:
        if a.mjs_worker: return mjs_build_worker(a.mjs_worker,root)
        if a.collect: return mjs_build_collect(a.collect,root)
        if not 1 <= a.cpus <= 16 or not ff.SIZE_RE.fullmatch(a.mem) or not 0 < ff.mem_bytes(a.mem) <= 24*(1<<30):
            raise ValueError('--cpus 1..16 and --mem up to 24G required')
        if not re.fullmatch(r'[1-9][0-9]*[smh]?',a.time) or not math.isfinite(a.deadline) or not 1 <= a.deadline <= 14400:
            raise ValueError('invalid time/deadline')
        if a.repo_root and not os.path.isabs(a.repo_root): raise ValueError('--repo-root must be absolute')
        reason = 'requested' if a.local else 'Windows build' if a.win_check else 'inside MJS' if os.environ.get('MJS_NODE') else None
        if not reason:
            rev = ff.mjs_suite.committed(root)
            if not ff.mjs_suite.reachable():
                print('pc-farm-build: NO VERDICT: MJS unavailable; PC builds are MJS jobs only '
                      '(user 2026-12-01 22:11); report it',flush=True)
                return 2
        if reason:
            if a.repo_root and a.repo_root != str(root):
                raise ValueError('explicit backend requires the current runtime root')
            targets = ['win-check'] if a.win_check else ['pc','pc-san']
            print('pc-farm-build: local backend: '+reason,flush=True)
            rc = subprocess.run(['nice','make',f'PC_JOBS={a.cpus}',*targets],cwd=root,timeout=a.deadline).returncode
            print(f"pc-farm-build: LOCAL {'PASS' if rc==0 else 'FAIL'}",flush=True)
            return 0 if rc==0 else 1
        duration = int(a.time.rstrip('smh')) * {'s':1,'m':60,'h':3600}.get(a.time[-1],1)
        deadline = tip_policy.Budget(a.deadline, a.queue_wait_cap)
        for attempt in range(2):
            remaining = int(deadline.run)
            if remaining < 1: raise ValueError('build deadline exhausted')
            run = MJS_RUNS/('pcb-'+secrets.token_hex(8))
            ff.mjs_suite.shared_run(run)
            (run/'request.json').write_text(json.dumps(dict(rev=rev,repo_root=a.repo_root or str(root))))
            (run/'request.json').chmod(0o644)
            key = f'mml-mjswire1-pcb-{rev}-{run.name[4:]}'
            print('pc-farm-build: submitting key '+key+' run '+str(run),flush=True)
            budget = min(duration,max(1,remaining//2) if attempt==0 else remaining)
            args = [sys.executable,str(root/'tools/mjs/run.py'),rev,'-d','-c',str(a.cpus),'-m',a.mem if attempt==0 else '24G',
                    *tip_policy.priority_args(a.priority), '-t',str(budget),'-n','mml-mjswire1-build','--key',key,'--','.venv/bin/python','tools/pc/pc_farm_build.py','--mjs-worker',str(run)]
            reply = subprocess.check_output(args,cwd=root,text=True,timeout=300)
            print(reply,end='',flush=True)
            ids = re.findall(r'^('+ff.mjs_suite.JOB+r')$',reply,re.M)
            if len(ids)!=1: raise ValueError('submit unconfirmed; retain key/run for reattachment')
            job = ids[0]
            try:
                rec = deadline.wait(job, mjs_status)
            except ValueError:
                subprocess.run(['mjs','cancel','--wait','--timeout','60',job],timeout=90,check=True)
                raise
            print(subprocess.check_output(['mjs','logs',job],text=True,timeout=60)[-12000:],flush=True)
            if attempt==0 and ff.mjs_suite.retryable(rec): continue
            return mjs_build_collect(job,root)
    except (KeyboardInterrupt,subprocess.TimeoutExpired):
        if job: subprocess.run(['mjs','cancel','--wait','--timeout','60',job],timeout=90,check=False)
        print('pc-farm-build: NO VERDICT: interrupted or deadline expired',flush=True)
        return 2
    except (OSError,ValueError,KeyError,subprocess.SubprocessError) as error:
        print('pc-farm-build: NO VERDICT: MJS: '+str(error),flush=True)
        return 2


if __name__ == "__main__":
    sys.exit(main())
