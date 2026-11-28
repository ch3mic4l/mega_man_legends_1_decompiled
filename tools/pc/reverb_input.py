#!/usr/bin/env python3
"""Observe the reference's actual pre-reverb mix, rather than infer it from dry voices.

Uses the existing patch-0004 capture boundary and debug field metadata only; it
never reads reference DSP source/disassembly or writes emulated/shared DSP state.
The raw unit/RAM/FIR seed, input and prior-FIR records are ignored host-ABI data.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile

import r4_play
from reverb_parity import ROOT

HISTORY_STRIDE = 477  # 118 s32 FIR samples, phase u8, counter u32 (no padding)
OBJECTS = dict(h44L=156, h44R=156, h22L=80, h22R=80, altLeftTick=1, callCount=4)


def validate_capture(out, begin, frames):
    """Reject partial captures and lost/reset sample counters before publishing metadata."""
    if (out/'input').stat().st_size != frames*8:
        raise ValueError('incomplete stereo input capture')
    first = None
    with (out/'before.history').open('rb') as stream:
        for i in range(frames):
            row = stream.read(HISTORY_STRIDE)
            if len(row) != HISTORY_STRIDE:
                raise ValueError(f'incomplete prior FIR capture at frame {i}')
            count = struct.unpack_from('<I', row, 473)[0]
            if row[472] != ((begin+i) & 1) or count != begin+i:
                raise ValueError(f'prior phase/counter differs at frame {i}')
            if first is None:
                first = row
        if stream.read(1):
            raise ValueError('trailing prior FIR capture')
    for name, size in dict(unit=168, ram=524288, **OBJECTS).items():
        if (out/name).stat().st_size != size:
            raise ValueError(f'incomplete seed {name}')
    if b''.join((out/name).read_bytes() for name in OBJECTS) != first:
        raise ValueError('seed FIR/phase/counter differs from first boundary')


def gdb_script(out, begin, frames):
    config = json.dumps(dict(out=str(out), begin=begin, frames=frames, objects=OBJECTS))
    return '''set pagination off
set confirm off
set startup-with-shell off
set auto-load safe-path /nonexistent
set debuginfod enabled off
set print frame-info location
python
import gdb,json
from pathlib import Path
c=json.loads(CONFIG)
out=Path(c['out'])
class InputProbe(gdb.Breakpoint):
    def __init__(self):
        super().__init__("*&'PCSX::SPU::impl::captureWet()'")
        self.n=0; self.error=None; self.objects=None
        self.input=(out/'input').open('wb'); self.hist=(out/'before.history').open('wb')
    def stop(self):
        try:
            gdb.execute('set $self=(PCSX::SPU::impl*)$rdi')
            sample=int(gdb.parse_and_eval('$self->m_captureFrames'))
            if sample<c['begin'] and not self.n: return False
            if sample!=c['begin']+self.n: raise ValueError('nonsequential capture sample')
            inferior=gdb.selected_inferior()
            if self.objects is None:
                if (int(gdb.parse_and_eval('sizeof(PCSX::SPU::ReverbUnit)'))!=168 or
                    int(gdb.parse_and_eval('sizeof(int)'))!=4):
                    raise ValueError('reference unit ABI changed')
                unit=int(gdb.parse_and_eval('&$self->m_reverb'))
                ram=int(gdb.parse_and_eval('&$self->spuMem[0]'))
                (out/'unit').write_bytes(inferior.read_memory(unit,168).tobytes())
                (out/'ram').write_bytes(inferior.read_memory(ram,524288).tobytes())
                self.objects=[]
                for name,size in c['objects'].items():
                    v=gdb.parse_and_eval("'(anonymous namespace)::%s'"%name)
                    if v.type.sizeof!=size: raise ValueError('reference FIR ABI changed')
                    address=int(v.address); self.objects.append((address,size))
                    (out/name).write_bytes(inferior.read_memory(address,size).tobytes())
            mix=int(gdb.parse_and_eval('$self->m_reverb.mixStart'))
            self.input.write(inferior.read_memory(mix,8).tobytes())
            for address,size in self.objects:
                self.hist.write(inferior.read_memory(address,size).tobytes())
            self.n+=1
            if self.n==c['frames']:
                self.input.close(); self.hist.close(); self.enabled=False
                print('reverb-input: observed complete input and prior FIR boundaries')
            return False
        except Exception as error:
            self.error=str(error); self.enabled=False
            self.input.close(); self.hist.close()
            return True
probe=InputProbe()
end
run
python
if probe.error or probe.n!=c['frames']:
    raise gdb.GdbError(probe.error or 'capture interval not reached')
end
quit
'''.replace('CONFIG', repr(config))


def run(args):
    out = r4_play.libsnd.under_build(args.out.resolve(), '--out')
    if out.exists():
        raise ValueError('--out must be a new directory')
    out.mkdir(parents=True)
    args.scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='input-', dir=args.scratch.resolve()) as temporary:
        work = Path(temporary)
        (work/'probe.gdb').write_text(gdb_script(out, args.begin, args.frames))
        (work/'pcsx.json').write_text('{}\n')
        env = {k:v for k,v in os.environ.items() if not k.startswith(('MML_REDUX_SPU_', 'MML_R4_'))}
        env.update(MML_R4_STATE=str(args.state.resolve()), MML_R4_FRAMES='1200', MML_R4_UNLIMITED='1',
                   MML_R4_PART='jingle', MML_R4_VERIFY_XA='0', SDL_AUDIODRIVER='dummy',
                   MML_REDUX_SPU_WAV=str(out/'playback.wav'), MML_REDUX_SPU_WET=str(work/'playback.wet'))
        cmd = ['gdb','-nx','-batch','-x',str(work/'probe.gdb'),'--args',str(args.redux.resolve()),
               '-lua_stdout','-no-debugger','-no-gdb','-no-webserver','-dynarec','-softgpu',
               '-bios',str(args.bios.resolve()),'-memcard1',str(work/'mc1.mcd'),'-memcard2',str(work/'mc2.mcd'),
               '-iso',str(ROOT/'build/us/MML.cue'),'-run','-dofile',str(ROOT/'redux/r4_play.lua'),'-no-ui']
        with (out/'redux.log').open('w') as log:
            subprocess.run(cmd, cwd=work, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=6000, check=True)
        text = (out/'redux.log').read_text()
        if 'reverb-input: observed complete' not in text or 'r4-play: PASS' not in text:
            raise ValueError('input/Lua completion missing')
        r4_play.validate_tap(out/'playback.wav', text.replace('spu-wav: complete', '\nspu-wav: complete'), 1200)
        validate_capture(out, args.begin, args.frames)
    result = dict(begin=args.begin, frames=args.frames, method='read-only captureWet entry',
                  reference_sha256=hashlib.sha256(args.redux.read_bytes()).hexdigest(),
                  input_sha256=hashlib.sha256((out/'input').read_bytes()).hexdigest(),
                  playback_sha256=hashlib.sha256((out/'playback.wav').read_bytes()).hexdigest())
    (out/'result.json').write_text(json.dumps(result, indent=2)+'\n')
    print('reverb-input: complete', json.dumps(result))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('redux', 'state', 'bios', 'scratch', 'out'):
        parser.add_argument('--'+name, type=Path, required=True)
    parser.add_argument('--begin', type=int, default=183897, help='R4a fixed anchor: 4.17 s')
    parser.add_argument('--frames', type=int, default=529200, help='default 12 s')
    args = parser.parse_args()
    if args.begin<0 or not 1<=args.frames<=1000000 or args.begin+args.frames>800000:
        parser.error('capture must be 1..1000000 frames wholly inside samples 0..800000')
    try:
        run(args)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(2, f'reverb-input: {error}\n')


if __name__ == '__main__':
    main()
