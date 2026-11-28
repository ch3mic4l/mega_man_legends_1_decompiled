#!/usr/bin/env python3
"""Observe live R4 ENVX before and across save/load, with private Lua copies.

Run with --out build/pc/r4origin1/live [--reload] followed by redux_libsnd
arguments after --. All ordinary libsnd input/output validation remains active.
The snapshot is taken at live vsync 14580; no production source is changed.
"""
import argparse
import os
from pathlib import Path
import tempfile
import redux_libsnd as libsnd


def instrument(source, module):
    anchor = 'P.on_entry, P.on_return, P.w, P.note_error, P.guarded, P.phase_key ='
    if source.count(anchor) != 1:
        raise ValueError('libsnd observer anchor changed')
    # Lua long strings keep the absolute module path literal.
    if ']]' in str(module):
        raise ValueError('unsupported module path')
    return source + '\n' + f'dofile([[{module}]])(SMOKE, P, guarded)\n'


def validate(text, reload):
    import re
    if 'origin: FAIL' in text:
        raise ValueError('observer failed')
    for tag in ('before-save', 'after-save', 'after-load' if reload else 'control'):
        rows = re.findall(rf'^origin: tag={tag} frame=14580 voice=(\d+) .*$', text, re.M)
        if rows != ['6', '8']:
            raise ValueError(f'missing or duplicated {tag} voices')
    for voice in (6, 8):
        reads = re.findall(rf'^origin-read: frame=(\d+) voice={voice} env=(\d+) cycle=(\d+)\s*$', text, re.M)
        if not any(int(f) < 14580 for f, _, _ in reads) or not any(int(f) > 14580 for f, _, _ in reads):
            raise ValueError(f'missing actual CPU reads across boundary for voice {voice}')
    return 'r4-origin: PASS; two voices observed before/after save and actual CPU loads across boundary'


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', required=True)
    ap.add_argument('--reload', action='store_true')
    args, rest = ap.parse_known_args(argv)
    if rest[:1] == ['--']:
        rest = rest[1:]
    out = libsnd.under_build(libsnd.ROOT / args.out, '--out')
    out.mkdir(parents=True, exist_ok=True)
    state = libsnd.checked_destination(out / 'boundary.state', 'boundary state')
    module = libsnd.ROOT / 'redux/r4_origin.lua'
    original = libsnd.PROBE
    env_keys = ('MML_R4_ORIGIN_RELOAD', 'MML_R4_ORIGIN_STATE')
    previous = {k: os.environ.get(k) for k in env_keys}
    try:
        with tempfile.TemporaryDirectory(prefix='observer-', dir=out) as work:
            libsnd.PROBE = Path(work) / 'libsnd_probe.lua'
            libsnd.PROBE.write_text(instrument(original.read_text(), module))
            os.environ.update(MML_R4_ORIGIN_RELOAD='1' if args.reload else '0',
                              MML_R4_ORIGIN_STATE=str(state))
            rc = libsnd.main(rest + ['--out', str(out / 'capture'), '--log', str(out / 'redux.log')])
            if rc:
                return rc
            print(validate((out / 'redux.log').read_text(), args.reload))
            return 0
    finally:
        libsnd.PROBE = original
        for k, value in previous.items():
            if value is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = value


if __name__ == '__main__':
    raise SystemExit(main())
