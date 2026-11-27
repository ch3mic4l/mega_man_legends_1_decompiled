#!/usr/bin/env python3
"""Observe a patched Redux reverb unit with controlled input, without reading its DSP.

Requires the debug-symbol binary used by patch 0004 and the R4 Lua playback inputs.
The probe runs at the first captureWet boundary, on a separate unit/RAM, either
zeroed or initialized from a validated observed seed. Shared FIR histories/counters
are saved, initialized, verified and restored byte for byte;
the live SPU RAM must remain unchanged. Normal Lua playback then finishes.
The x86-64 member-call ABI and debug field names are reference-build observations,
not an implementation of reference DSP. No reference source is loaded by this tool.
Generated state, input, traces, cards and WAVs belong under ignored build/ paths.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import struct
import subprocess
import tempfile

import r4_play
import r4_wet

ROOT = Path(__file__).resolve().parents[2]
HISTORY_STRIDE = 120*4
STRIDE = 12 + 8000  # cursor in halfwords, wet L/R s32, work RAM little endian
FIELDS = """FB_SRC_A FB_SRC_B IIR_ALPHA ACC_COEF_A ACC_COEF_B ACC_COEF_C
ACC_COEF_D IIR_COEF FB_ALPHA FB_X IIR_DEST_A0 IIR_DEST_A1 ACC_SRC_A0
ACC_SRC_A1 ACC_SRC_B0 ACC_SRC_B1 IIR_SRC_A0 IIR_SRC_A1 IIR_DEST_B0
IIR_DEST_B1 ACC_SRC_C0 ACC_SRC_C1 ACC_SRC_D0 ACC_SRC_D1 IIR_SRC_B1
IIR_SRC_B0 MIX_DEST_A0 MIX_DEST_A1 MIX_DEST_B0 MIX_DEST_B1 IN_COEF_L IN_COEF_R""".split()

# Only call the already-built black box. Never embed its DSP implementation.
DRIVER = r'''
#include <stdint.h>
#include <stdio.h>
typedef int (*Left)(void *, int, unsigned short *, unsigned short);
typedef int (*Right)(void *);
int probe_run(void *unit, unsigned short *ram, int *mix, Left left, Right right,
              int frames, const char *input, const char *output, const char *history,
              int *h44l, int *h44r, int *h22l, int *h22r, unsigned char *phase, unsigned *count) {
    FILE *in = fopen(input,"rb"), *out = fopen(output,"wb");
    FILE *hist=fopen(history,"wb");
    if (!in || !out || !hist) return 2;
    for (int n=0; n<frames; ++n) {
        int32_t v[2], row[3];
        if (fread(v,8,1,in)!=1) return 3;
        mix[0]=v[0]; mix[1]=v[1];
        row[1]=left(unit,0,ram,0x80); row[2]=right(unit);
        row[0]=((int *)unit)[1]; /* observed REVERBInfo::CurrAddr offset */
        if (fwrite(row,12,1,out)!=1 || fwrite((char *)ram+0x7e0c0,8000,1,out)!=1) return 4;
        int32_t h[120];
        for (int k=0;k<39;++k) { h[k]=h44l[k]; h[39+k]=h44r[k]; }
        for (int c=0;c<2;++c) for (int k=0;k<20;++k)
            h[78+20*c+k]=(k==19 && c!=(*phase^1)) ? 0 : (c ? h22r : h22l)[k];
        h[118]=*phase; h[119]=*count;
        if (fwrite(h,sizeof(h),1,hist)!=1) return 6;
    }
    int bad=ferror(in); bad|=fclose(hist); bad|=fclose(in); bad|=fclose(out); return bad ? 5 : 0;
}
'''

# Native implementation only. Also emit a zero state for r4_wet's existing replay.
NATIVE = r'''
#include "reverb.c"
#include <stdio.h>
#include <stdlib.h>
static void need(int ok) { if (!ok) exit(2); }
int main(int argc, char **argv) {
    need(argc==6);
    FILE *in=fopen(argv[1],"rb"), *out=fopen(argv[2],"wb"), *state=fopen(argv[3],"wb");
    FILE *hist=fopen(argv[5],"wb");
    need(in && out && state && hist);
    pc_spu_ram_clear(); pc_spu_reverb_reset();
    PcSpuReverb cfg={2,0x4080,0x4080,1,1}; pc_spu_reverb_set(&cfg);
    uint64_t sample=0; uint32_t size=sizeof(rv);
    need(fwrite(&sample,8,1,state)==1 && fwrite(&size,4,1,state)==1 && fwrite(&rv,size,1,state)==1);
    for (u32 a=0; a<PC_SPU_RAM_SIZE; a+=2) {
        int16_t v=pc_spu_ram_get16(a); need(fwrite(&v,2,1,state)==1);
    }
    need(fclose(state)==0);
    for (int n=0; n<atoi(argv[4]); ++n) {
        int32_t v[2], wet[2]; need(fread(v,8,1,in)==1);
        pc_spu_reverb_frame(v[0],v[1],wet);
        uint32_t cur=rv.cur/2;
        need(fwrite(&cur,4,1,out)==1 && fwrite(wet,8,1,out)==1);
        for (u32 a=rv.base; a<PC_SPU_RAM_SIZE; a+=2) {
            int16_t value=pc_spu_ram_get16(a); need(fwrite(&value,2,1,out)==1);
        }
        int32_t h[120];
        for (int c=0;c<2;++c) {
            for (int k=0;k<39;++k) h[c*39+k]=rv.in[c][(rv.pos+39-k)%39];
            for (int k=0;k<20;++k) {
                int age=2*k+(c!=(int)((rv.frame-1)&1));
                h[78+20*c+k]=age>=39 ? 0 : rv.out[c][(rv.pos+39-age)%39];
            }
        }
        h[118]=rv.frame&1; h[119]=rv.frame;
        need(fwrite(h,sizeof(h),1,hist)==1);
    }
    need(fclose(hist)==0);
    need(!ferror(in) && fclose(in)==0 && fclose(out)==0);
}
'''



def load_seed(path):
    """Validate the observed type-2 ABI seed; never interpret reference DSP code."""
    import reverb_input
    import spu_reverb_ref
    metadata = json.loads((path/'result.json').read_text())
    begin, frames = metadata['begin'], metadata['frames']
    if type(begin) is not int or type(frames) is not int or begin < 0 or not 1 <= frames <= 1000000:
        raise ValueError('invalid seed interval')
    reverb_input.validate_capture(path, begin, frames)
    values = struct.unpack('<40i', (path/'unit').read_bytes()[:160])
    phase = (path/'altLeftTick').read_bytes()[0]
    count = struct.unpack('<I', (path/'callCount').read_bytes())[0]
    regs = [x & 65535 for x in values[8:]]
    expected = [int(x, 16) for x in spu_reverb_ref.EXAMPLES[2][2].split()]
    if (values[0] != 0x3f060 or not 0x3f060 <= values[1] < 0x40000 or
            values[2:4] != (0x4080, 0x4080) or regs != expected or phase != count & 1):
        raise ValueError('seed is not the supported type-2 configuration/phase')
    for name in ('h44L', 'h44R', 'h22L', 'h22R'):
        raw = (path/name).read_bytes()
        if any(not -32768 <= x <= 32767 for x in struct.unpack('<%di' % (len(raw)//4), raw)):
            raise ValueError('seed FIR sample outside s16')
    return dict(cursor=values[1], phase=phase, count=count)


def native_seed_setup(path, seed):
    """Map observed newest-first FIR values to our native ring, not its host layout."""
    return r'''
    FILE *seed=fopen(SEED "/ram","rb"); unsigned char ram[PC_SPU_RAM_SIZE];
    need(seed && fread(ram,sizeof(ram),1,seed)==1 && !fclose(seed));
    need(pc_spu_write(0,ram,sizeof(ram))==0);
    rv.cur=CUR; rv.frame=COUNT; rv.pos=0;
    for(int c=0;c<2;++c) {
        int32_t h[39]; char file[4096];
        snprintf(file,sizeof(file),"%s/h44%c",SEED,c?'R':'L'); seed=fopen(file,"rb");
        need(seed && fread(h,156,1,seed)==1 && !fclose(seed));
        for(int k=0;k<39;++k) rv.in[c][(39-k)%39]=h[k];
        snprintf(file,sizeof(file),"%s/h22%c",SEED,c?'R':'L'); seed=fopen(file,"rb");
        need(seed && fread(h,80,1,seed)==1 && !fclose(seed));
        for(int k=0;k<20;++k) {
            int age=2*k+(c!=(PHASE^1));
            if(age<39) rv.out[c][(39-age)%39]=h[k];
        }
    }
'''.replace('SEED', json.dumps(str(path))).replace('CUR', str(seed['cursor']*2)).replace(
        'COUNT', str(seed['count'])).replace('PHASE', str(seed['phase']))


def compare(native, redux, frames, replay=None):
    """Retain the first differing boundary, not just a whole-file score."""
    result = dict(frames=frames, first_state_difference=None, first_wet_difference=None)
    hashes = [hashlib.sha256(), hashlib.sha256()]
    with native.open('rb') as a, redux.open('rb') as b:
        for n in range(frames):
            x, y = a.read(STRIDE), b.read(STRIDE)
            if len(x) != STRIDE or len(y) != STRIDE:
                raise ValueError(f'truncated trace at frame {n}')
            for h, data in zip(hashes, (x, y)):
                h.update(data)
            if x != y and result['first_state_difference'] is None:
                result['first_state_difference'] = dict(
                    frame=n, native=struct.unpack('<Iii', x[:12]), redux=struct.unpack('<Iii', y[:12]),
                    cells=[dict(index=i, native=struct.unpack_from('<h', x, 12+2*i)[0],
                                redux=struct.unpack_from('<h', y, 12+2*i)[0])
                           for i in range(4000) if x[12+2*i:14+2*i] != y[12+2*i:14+2*i]])
            if x[4:12] != y[4:12] and result['first_wet_difference'] is None:
                result['first_wet_difference'] = n
                result['first_wet_values'] = dict(native=struct.unpack('<ii',x[4:12]),
                                                   redux=struct.unpack('<ii',y[4:12]))
            if replay is not None and replay.read(8) != x[4:12]:
                raise ValueError(f'r4_wet replay differs from native trace at frame {n}')
        if a.read(1) or b.read(1) or (replay is not None and replay.read(1)):
            raise ValueError('trailing trace/replay data')
    result['native_sha256'], result['redux_sha256'] = [h.hexdigest() for h in hashes]
    return result


def compare_history(native, redux, frames):
    """Compare FIR samples newest first and phase/counter after every frame.

    The inactive channel's age-39 output sample cannot enter a 39-tap FIR;
    normalize that unused slot to zero in both producers.
    """
    first = None
    hashes = [hashlib.sha256(), hashlib.sha256()]
    with native.open('rb') as a, redux.open('rb') as b:
        for frame in range(frames):
            x, y = a.read(HISTORY_STRIDE), b.read(HISTORY_STRIDE)
            if len(x) != HISTORY_STRIDE or len(y) != HISTORY_STRIDE:
                raise ValueError(f'truncated FIR history at frame {frame}')
            for h, data in zip(hashes, (x, y)):
                h.update(data)
            if x != y and first is None:
                vx, vy = struct.unpack('<120i', x), struct.unpack('<120i', y)
                first = dict(frame=frame, cells=[dict(index=i, native=u, redux=v)
                             for i, (u,v) in enumerate(zip(vx,vy)) if u != v])
        if a.read(1) or b.read(1):
            raise ValueError('trailing FIR history data')
    return dict(first_history_difference=first,
                native_history_sha256=hashes[0].hexdigest(), redux_history_sha256=hashes[1].hexdigest())


def stage_boundary(out, frame):
    """Derive public-formula stages from a common boundary; never read reference code.

    Intermediate Redux arithmetic is inferred, not observed. Only its RAM writes,
    FIR samples and returned wet samples are observations. The two saturation
    candidates below are hypotheses to compare with those observations.
    """
    import spu_reverb_ref as ref
    def record(name, stride, index):
        with (out/name).open('rb') as stream:
            stream.seek(stride*index)
            data = stream.read(stride)
        if len(data) != stride:
            raise ValueError('incomplete stage boundary')
        return data
    before = record('native.trace', STRIDE, frame-1) if frame else (
        (out/'initial.trace').read_bytes() if (out/'initial.trace').exists() else struct.pack('<Iii',0x3f060,0,0)+bytes(8000))
    other = record('redux.trace', STRIDE, frame-1) if frame else before
    if before != other:
        raise ValueError('stage attribution requires common preceding state')
    if frame and record('native.history', HISTORY_STRIDE, frame-1) != record('redux.history', HISTORY_STRIDE, frame-1):
        raise ValueError('stage attribution requires common preceding FIR history')
    x, y = [record(name+'.trace', STRIDE, frame) for name in ('native','redux')]
    hn, hr = [record(name+'.history', HISTORY_STRIDE, frame) for name in ('native','redux')]
    if hn[:78*4] != hr[:78*4]:
        raise ValueError('stage attribution requires common input FIR history')
    history = struct.unpack('<120i', hn)
    if hn[118*4:] != hr[118*4:] or history[118] not in (0, 1) or history[118] != history[119] & 1:
        raise ValueError('stage attribution requires common valid phase/counter')
    c = history[118]^1
    sd, od = ('R' if c else 'L'), ('L' if c else 'R')
    unit = ref.Unit(2,0x4080,0x4080)
    unit.addr = struct.unpack_from('<I',before)[0]*2
    unit.mem = {unit.base+2*i:v for i,v in enumerate(struct.unpack('<4000h',before[12:]))}
    mixed = ref.sat(sum(a*b for a,b in zip(ref.FIR, history[c*39:c*39+39])) >> 15)
    m = lambda a,b: (a*b)>>15
    lin = m(mixed,unit.vol('v'+sd+'IN'))
    vw, vi = unit.vol('vWALL'), unit.vol('vIIR')
    result = dict(frame=frame, channel=sd, filtered_input=mixed, input_gain=lin,
                  provenance='derived from public formula and observed common prior RAM/input FIR; Redux intermediates are hypotheses')
    def observed(name):
        cell=(unit.at(unit.units(name))-unit.base)//2
        return dict(cell=cell,native=struct.unpack_from('<h',x,12+2*cell)[0],
                    redux=struct.unpack_from('<h',y,12+2*cell)[0])
    for stage, source in (('SAME',sd),('DIFF',od)):
        delay = unit.get(unit.units('d'+source+stage))
        prev = unit.get(unit.units('m'+sd+stage)-2)
        total = lin+m(delay,vw)
        wide = m(total,vi)+m(prev,0x8000-vi)
        candidate = m(ref.sat(total),vi)+m(prev,0x8000-vi)
        result[stage] = dict(delay=delay, previous=prev, wall=m(delay,vw), input_plus_wall=total,
                             wide=wide, memory=ref.sat(wide), pre_iir_clamp_candidate=ref.sat(candidate),
                             observed=observed('m'+sd+stage))
    # Unit.side uses the project's independent psx-spx reading and R3 rounding.
    # Verify all writes and the pre-interpolator output against native first.
    made=unit.side(sd,od,mixed)
    predicted=struct.pack('<4000h',*(unit.mem.get(unit.base+2*i,0) for i in range(4000)))
    if predicted != x[12:] or made != history[78+20*c]:
        raise ValueError('public-formula boundary reconstruction differs from native')
    comb=[unit.get(unit.units('m'+sd+'COMB'+str(i))) for i in range(1,5)]
    total=sum(m(v,unit.vol('vCOMB'+str(i))) for i,v in enumerate(comb,1))
    result['COMB']=dict(inputs=comb,sum=total)
    alternative=total
    for i in (1,2):
        delay=unit.get(unit.units('m'+sd+'APF'+str(i))-unit.units('dAPF'+str(i)))
        gain=unit.vol('vAPF'+str(i))
        wide=total-m(delay,gain)
        altwrite=alternative-m(delay,gain)
        total=m(wide,gain)+delay
        alternative=m(ref.sat(altwrite),gain)+delay
        result['APF'+str(i)]=dict(delay=delay,prewrite=wide,memory=ref.sat(wide),wide_continuation=total,
                                  clamped_continuation_candidate=alternative,
                                  clamped_path_memory=ref.sat(altwrite),observed=observed('m'+sd+'APF'+str(i)))
    result['output_volume']=dict(native=made,redux_observed=struct.unpack('<120i',hr)[78+20*c],
                                 clamped_apf_path_candidate=ref.sat(m(alternative,0x4080)))
    return result


def gdb_script(work, out, frames, regs, seed=None):
    config = dict(work=str(work), out=str(out), frames=frames, regs=regs, fields=FIELDS, seed=str(seed) if seed else None)
    return '''set pagination off
set confirm off
set startup-with-shell off
set auto-load safe-path /nonexistent
set debuginfod enabled off
set print frame-info location
break PCSX::SPU::impl::captureWet()
run
disable breakpoints
python
import gdb,json
from pathlib import Path
c=json.loads(CONFIG)
inferior=gdb.selected_inferior()
assert int(gdb.parse_and_eval('sizeof(PCSX::SPU::ReverbUnit)'))==168
assert int(gdb.parse_and_eval('sizeof(int)'))==4
live_ram=int(gdb.parse_and_eval('&this->spuMem[0]'))
live_before=inferior.read_memory(live_ram,0x80000).tobytes()
live_unit=int(gdb.parse_and_eval('&this->m_reverb'))
unit_before=inferior.read_memory(live_unit,168).tobytes()
saved=[]
addresses=[]
for name in ('h22L','h22R','h44L','h44R','altLeftTick','callCount'):
    value=gdb.parse_and_eval("'(anonymous namespace)::%s'"%name)
    address=int(value.address); size=value.type.sizeof
    assert size==dict(h22L=80,h22R=80,h44L=156,h44R=156,altLeftTick=1,callCount=4)[name]
    addresses.append(address)
    saved.append((address,inferior.read_memory(address,size).tobytes()))
    initial=(Path(c['seed'])/name).read_bytes() if c['seed'] else bytes(size)
    assert len(initial)==size
    inferior.write_memory(address,initial)
    assert inferior.read_memory(address,size).tobytes()==initial
    print('declared-state',name,size)
gdb.execute('set $u=(PCSX::SPU::ReverbUnit*)calloc(1,sizeof(PCSX::SPU::ReverbUnit))')
gdb.execute('set $ram=(unsigned short*)calloc(1,0x80000)')
gdb.execute('set $mix=(int*)calloc(90,4)')
if c['seed']:
    inferior.write_memory(int(gdb.parse_and_eval('$u')),(Path(c['seed'])/'unit').read_bytes())
    inferior.write_memory(int(gdb.parse_and_eval('$ram')),(Path(c['seed'])/'ram').read_bytes())
gdb.execute('set $u->mixStart=$mix')
for field,value in [('StartAddr',0x3f060),('CurrAddr',0x3f060),('VolLeft',0x4080),('VolRight',0x4080)]:
    gdb.execute('set $u->rvb.%s=%d'%(field,value))
for i,(name,value) in enumerate(zip(c['fields'],c['regs'])):
    if not (i<2 or 10<=i<30) and value>=32768: value-=65536
    gdb.execute('set $u->rvb.%s=%d'%(name,value))
if c['seed']:
    import struct
    cur=struct.unpack_from('<i',(Path(c['seed'])/'unit').read_bytes(),4)[0]
    gdb.execute('set $u->rvb.CurrAddr=%d'%cur)
    expected=(Path(c['seed'])/'ram').read_bytes()
else: expected=bytes(0x80000)
assert inferior.read_memory(int(gdb.parse_and_eval('$ram')),0x80000).tobytes()==expected
gdb.execute('set $handle=(void*)dlopen(%s,2)'%json.dumps(c['work']+'/driver.so'))
gdb.execute('set $probe=(int (*)())dlsym($handle,"probe_run")')
left=int(gdb.parse_and_eval("&'PCSX::SPU::ReverbUnit::mixLeft(int, unsigned short*, unsigned short)'"))
right=int(gdb.parse_and_eval("&'PCSX::SPU::ReverbUnit::mixRight()'"))
gdb.execute('set $result=$probe($u,$ram,$mix,(void*)%d,(void*)%d,%d,%s,%s,%s,%s)'%(left,right,c['frames'],json.dumps(c['out']+'/input'),json.dumps(c['out']+'/redux.trace'),json.dumps(c['out']+'/redux.history'),','.join('(void*)%d'%addresses[i] for i in (2,3,0,1,4,5))))
assert int(gdb.parse_and_eval('$result'))==0
for address,data in saved:
    inferior.write_memory(address,data)
    assert inferior.read_memory(address,len(data)).tobytes()==data
assert inferior.read_memory(live_ram,0x80000).tobytes()==live_before
assert inferior.read_memory(live_unit,168).tobytes()==unit_before
print('reverb blackbox: restored histories/counters exactly; live SPU RAM unchanged (524288 bytes)')
print('reverb blackbox: captured %d frames'%c['frames'])
end
continue
quit
'''.replace('CONFIG', repr(json.dumps(config)))


def run(args):
    out = r4_play.libsnd.under_build(args.out.resolve(), '--out')
    if out.exists():
        raise ValueError('--out must be a new directory')
    out.mkdir(parents=True)
    if args.input:
        data = args.input.read_bytes()
        if not data or len(data) % 8:
            raise ValueError('input must contain complete stereo s32 frames')
        frames = len(data)//8
        if frames > 1000000:
            raise ValueError('input exceeds the 1000000-frame bound')
    else:
        frames = args.frames
        data = b''.join(struct.pack('<ii', 16384 if args.stimulus == 'step' or n == 0 else 0, 0)
                        for n in range(frames))
    (out/'input').write_bytes(data)
    seed_path = args.seed.resolve() if args.seed else None
    seed = load_seed(seed_path) if seed_path else None
    if seed:
        (out/'initial.trace').write_bytes(struct.pack('<Iii', seed['cursor'], 0, 0)+(seed_path/'ram').read_bytes()[0x7e0c0:])
    scratch = args.scratch.resolve()
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='probe-', dir=scratch) as temporary:
        work = Path(temporary)
        (work/'driver.c').write_text(DRIVER)
        native = NATIVE
        if seed:
            native = native.replace('pc_spu_reverb_set(&cfg);', 'pc_spu_reverb_set(&cfg);'+native_seed_setup(seed_path, seed))
        (work/'native.c').write_text(native)
        subprocess.run(['cc','-shared','-fPIC','-O2',str(work/'driver.c'),'-o',str(work/'driver.so')], check=True)
        commands = subprocess.check_output(['ninja','-f','build/pc/build.ninja','-t','commands',
                                           'build/pc/obj/src/pc/spu/reverb.o'],cwd=ROOT,text=True)
        command = shlex.split(commands.splitlines()[-1])
        command = command[:command.index('-MMD')]
        subprocess.run(command+['-no-pie',str(work/'native.c'),'src/pc/spu/spu_ram.c',
                                '-o',str(work/'native')],cwd=ROOT,check=True)
        subprocess.run([str(work/'native'),str(out/'input'),str(out/'native.trace'),
                        str(work/'native.state'),str(frames),str(out/'native.history')], check=True)
        r4_wet.build_replay(work/'replay', work)
        subprocess.run([str(work/'replay'),str(work/'native.state'),str(out/'input'),
                        str(work/'replay.wet'),'0','0'], check=True)
        import spu_reverb_ref
        regs = [int(v,16) for v in spu_reverb_ref.EXAMPLES[2][2].split()]
        (work/'probe.gdb').write_text(gdb_script(work, out, frames, regs, seed_path))
        (work/'pcsx.json').write_text('{}\n')
        env = {k:v for k,v in os.environ.items() if not k.startswith(('MML_REDUX_SPU_', 'MML_R4_'))}
        env.update(MML_R4_STATE=str(args.state.resolve()),MML_R4_FRAMES='1200',MML_R4_UNLIMITED='1',
                   MML_R4_PART='jingle',MML_R4_VERIFY_XA='0',SDL_AUDIODRIVER='dummy',
                   MML_REDUX_SPU_WAV=str(out/'playback.wav'),MML_REDUX_SPU_WET=str(work/'playback.wet'))
        cmd = ['gdb','-nx','-batch','-x',str(work/'probe.gdb'),'--args',str(args.redux.resolve()),
               '-lua_stdout','-no-debugger','-no-gdb','-no-webserver','-dynarec','-softgpu',
               '-bios',str(args.bios.resolve()),'-memcard1',str(work/'mc1.mcd'),'-memcard2',str(work/'mc2.mcd'),
               '-iso',str(ROOT/'build/us/MML.cue'),'-run','-dofile',str(ROOT/'redux/r4_play.lua'),'-no-ui']
        with (out/'redux.log').open('w') as log:
            subprocess.run(cmd,cwd=work,env=env,stdout=log,stderr=subprocess.STDOUT,timeout=180,check=True)
        text = (out/'redux.log').read_text()
        if 'reverb blackbox: restored histories/counters exactly' not in text or 'r4-play: PASS' not in text:
            raise ValueError('probe/restoration/Lua completion missing')
        # GDB thread output may share a line with the tap's final record.
        text = text.replace('spu-wav: complete', '\nspu-wav: complete')
        r4_play.validate_tap(out/'playback.wav', text, 1200)
        with (work/'replay.wet').open('rb') as replay:
            result = compare(out/'native.trace', out/'redux.trace', frames, replay)
        result.update(compare_history(out/'native.history', out/'redux.history', frames))
        first_frames = [result[key]['frame'] for key in ('first_state_difference', 'first_history_difference')
                        if result[key] is not None]
        if first_frames:
            stage=stage_boundary(out,min(first_frames))
            (out/'stage.json').write_text(json.dumps(stage,indent=2)+'\n')
        result.update(stimulus='external' if args.input else args.stimulus, initial_state=seed or 'zero',
                      input_sha256=hashlib.sha256(data).hexdigest(),
                      reference_sha256=hashlib.sha256(args.redux.read_bytes()).hexdigest(),
                      playback_sha256=hashlib.sha256((out/'playback.wav').read_bytes()).hexdigest(),
                      native_replay='exact', shared_history_restore='exact', live_ram='unchanged')
    (out/'result.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,sort_keys=True))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('redux','state','bios','scratch','out'):
        parser.add_argument('--'+name,type=Path,required=True)
    parser.add_argument('--stimulus',choices=('impulse','step'),default='impulse')
    parser.add_argument('--frames',type=int,default=16384)
    parser.add_argument('--input',type=Path,help='optional stereo s32 input, never committed')
    parser.add_argument('--seed',type=Path,help='optional validated reverb_input.py capture directory; default zero history')
    args = parser.parse_args()
    if not 1 <= args.frames <= 1000000:
        parser.error('--frames must be 1..1000000')
    try:
        run(args)
    except (OSError,ValueError,KeyError,TypeError,subprocess.SubprocessError) as error:
        parser.exit(2,f'reverb-parity: {error}\n')


if __name__ == '__main__':
    main()
