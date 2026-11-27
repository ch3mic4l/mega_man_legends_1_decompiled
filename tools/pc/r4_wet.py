#!/usr/bin/env python3
"""R4 wet-input diagnostics using only the native DSP and opt-in observation records.

Raw state files are host-ABI scratch data, never portable fixtures or game assets.
Redux state records contain sample u32 then 8000 bytes of work RAM (7e0c0..80000).
Native state records contain sample u64, sizeof(ReverbState) u32, that native state,
then 512 KiB sound RAM. Checkpoints precede the indicated sample's reverb operation.
"""
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

# This includes only this project's psx-spx-derived DSP, never the reference DSP.
REPLAY = r'''
#include "reverb.c"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
static void need(int ok) { if (!ok) { fprintf(stderr,"wet replay: invalid input\n"); exit(2); } }
int main(int argc,char **argv) {
    if(argc==2 && !strcmp(argv[1],"--layout")) {
        printf("{\"size\":%zu,\"cur\":%zu,\"frame\":%zu,\"pos\":%zu,\"in\":%zu,\"out\":%zu}\n",
               sizeof(rv),offsetof(ReverbState,cur),offsetof(ReverbState,frame),offsetof(ReverbState,pos),
               offsetof(ReverbState,in),offsetof(ReverbState,out));
        return 0;
    }
    need(argc==6);
    FILE *state=fopen(argv[1],"rb"), *input=fopen(argv[2],"rb"), *out=fopen(argv[3],"wb");
    need(state && input && out);
    unsigned skip=(unsigned)strtoul(argv[4],NULL,10);
    unsigned mode=(unsigned)strtoul(argv[5],NULL,10);
    need(mode<=1);
    uint64_t sample; uint32_t size;
    unsigned char ram[PC_SPU_RAM_SIZE];
    need(!fseek(state,(long)skip*(12+sizeof(rv)+sizeof(ram)),SEEK_SET));
    need(fread(&sample,8,1,state)==1 && fread(&size,4,1,state)==1 && size==sizeof(rv));
    need(fread(&rv,sizeof(rv),1,state)==1 && fread(ram,sizeof(ram),1,state)==1);
    need(rv.base<PC_SPU_RAM_SIZE && rv.pos<FIR_TAPS);
    if(mode) { memset(ram+rv.base,0,sizeof(ram)-rv.base); memset(rv.in,0,sizeof(rv.in)); memset(rv.out,0,sizeof(rv.out)); }
    need(pc_spu_write(0,ram,sizeof(ram))==0);
    int32_t in[2],wet[2]; size_t n;
    while((n=fread(in,1,sizeof(in),input))) {
        need(n==sizeof(in));
        pc_spu_reverb_frame(in[0],in[1],wet);
        need(fwrite(wet,4,2,out)==2);
    }
    need(!ferror(input));
    need(!fclose(state) && !fclose(input) && !fclose(out));
    return 0;
}
'''


def build_replay(output, scratch_parent=None):
    """Use the native build's DSP compile flags for a scratch replay executable."""
    import shlex
    commands = subprocess.check_output(['ninja','-f','build/pc/build.ninja','-t','commands',
                                       'build/pc/obj/src/pc/spu/reverb.o'],cwd=ROOT,text=True)
    command = shlex.split(commands.splitlines()[-1])
    command = command[:command.index('-MMD')]
    with tempfile.TemporaryDirectory(prefix='r4-wet-replay-', dir=scratch_parent) as scratch:
        source = Path(scratch)/'replay.c'
        source.write_text(REPLAY)
        subprocess.run(command+['-no-pie',str(source),'src/pc/spu/spu_ram.c','-o',str(output)],cwd=ROOT,check=True)


def native_states(path):
    """Return exact raw vectors without interpreting opaque host structure offsets."""
    import struct
    data = path.read_bytes()
    records, offset = [], 0
    while offset < len(data):
        if len(data)-offset < 12:
            raise ValueError('truncated native state header')
        sample,size = struct.unpack_from('<QI',data,offset)
        end = offset+12+size+0x80000
        if size>4096 or end>len(data):
            raise ValueError('truncated or invalid native state')
        records.append((sample,data[offset+12:offset+12+size],data[offset+12+size:end]))
        offset=end
    return records


def instrument_reverb(source, start, end, state):
    marker = 'void pc_spu_reverb_frame(s32 in_l, s32 in_r, s32 *wet) {'
    if source.count(marker) != 1:
        raise ValueError('native reverb instrumentation anchor changed')
    helper = r'''
#include <stdio.h>
#include <stdlib.h>
static FILE *wet_state;
static void wet_state_close(void) {
    if (wet_state && fclose(wet_state)) { perror("wet-state close"); exit(2); }
}
void probe_reverb_snapshot(uint64_t sample) {
    if (sample < WET_START || sample >= WET_END || sample % 4410) return;
    if (!wet_state) {
        wet_state = fopen(WET_STATE, "wb");
        if (!wet_state) { perror("wet-state open"); exit(2); }
        atexit(wet_state_close);
    }
    uint32_t size = sizeof(rv);
    if (fwrite(&sample, 8, 1, wet_state) != 1 || fwrite(&size, 4, 1, wet_state) != 1 ||
        fwrite(&rv, sizeof(rv), 1, wet_state) != 1) { perror("wet-state write"); exit(2); }
    for (u32 a = 0; a < PC_SPU_RAM_SIZE; a += 2) {
        uint16_t v = (uint16_t)pc_spu_ram_get16(a);
        if (fputc(v & 255, wet_state) == EOF || fputc(v >> 8, wet_state) == EOF) {
            perror("wet-state RAM write"); exit(2);
        }
    }
}
'''
    config = f'#define WET_START {start}ull\n#define WET_END {end}ull\n#define WET_STATE {json.dumps(str(state))}\n'
    return source.replace(marker, config + helper + '\n' + marker)


def validate_redux(path, frames):
    import struct
    if path.stat().st_size != frames * 24:
        raise ValueError('SPU wet register count differs from WAV')
    data = Path(str(path) + '.state').read_bytes()
    stride = 4 + 0x1f40
    expected = [0] + list(range(3087, frames, 4410))
    if len(data) != stride * len(expected):
        raise ValueError('SPU wet history count differs from WAV')
    if [struct.unpack_from('<I', data, i*stride)[0] for i in range(len(expected))] != expected:
        raise ValueError('SPU wet history sample indices differ from fixed anchor')


def eon_input(voices, frame, mask):
    """Voice-volume products, before the reverb input's 16-bit saturation."""
    return tuple(sum(voices[frame*96+v*4+2+c] for v in range(24) if mask & (1<<v))
                 for c in range(2))


def analyze(folder):
    from array import array
    import hashlib
    import struct
    import sys
    import r4_attrib as a
    import r4_dry as d
    from redux_libsnd import checked_destination
    for name in ('replay','native.input','redux.input','native.replay0','native.replay1',
                 'redux.replay0','redux.replay1','local.input','local.output','history-vectors.json'):
        checked_destination(folder/name,'diagnostic output')
    if sys.byteorder!='little':
        raise ValueError('host-ABI replay requires little-endian host')
    def ints(name,stride):
        data=array('i');data.frombytes((folder/name).read_bytes())
        if len(data)%stride:
            raise ValueError(f'truncated {name}')
        return data
    nw,rw=ints('native.wet',5),ints('redux.wet',6)
    nd,rd=a.parts(folder/'native.parts'),a.parts(folder/'redux.parts')
    count=len(nd)//8
    if len(nw)!=count*5 or len(rw)!=len(rd)//8*6:
        raise ValueError('wet/component frame count differs')
    validate_redux(folder/'redux.wet',len(rd)//8)
    nv,rv=d.read_voices(folder/'native.voices',count),d.read_voices(folder/'redux.voices',len(rd)//8)
    # Declared anchor native 228.000 = Redux 5.170, native tap starts 227.000.
    reference=round(4.17*a.RATE)
    if reference+count>len(rd)//8:
        raise ValueError('reference does not cover native tap')
    states=native_states(folder/'native.wet.state')
    expected=list(range(227*a.RATE,239*a.RATE,4410))
    if [s for s,_,_ in states]!=expected:
        raise ValueError('native checkpoint indices differ from fixed interval')
    native,redux=array('i'),array('i')
    nmask,rmask=set(),set()
    print('Fixed alignment: native 228.000 = Redux 5.170; no lag search or gain fit.')
    for i in range(count):
        r=reference+i
        mask=nw[i*5]; refmask=rw[r*6]|(rw[r*6+1]<<16)
        nmask.add(mask);rmask.add(refmask)
        ni=eon_input(nv,i,mask);ri=eon_input(rv,r,refmask)
        if tuple(nw[i*5+1:i*5+3])!=ni:
            raise ValueError(f'native EON reconstruction differs at {i}')
        if tuple(nw[i*5+3:i*5+5])!=(nd[i*8+1],nd[i*8+5]):
            raise ValueError(f'native wet/components differ at {i}')
        native.extend(map(a.clamp,ni));redux.extend(map(a.clamp,ri))
    for name,data in [('native.input',native),('redux.input',redux)]:
        (folder/name).write_bytes(data.tobytes())
    print(f'EON reconstruction: exact for {count} native frames. Masks N={sorted(nmask)}, R={sorted(rmask)}.')
    print('Redux control, mBASE, vLOUT, vROUT:',[sorted(set(rw[k::6])) for k in range(2,6)])
    print('Inputs are clipped once to signed16. Redux EON input inferred from captured post-volume voice products and register mask.')
    build_replay(folder/'replay')
    layout=json.loads(subprocess.check_output([folder/'replay','--layout'],text=True))
    for source in ('native','redux'):
        for zero in (0,1):
            subprocess.run([str((folder/'replay').resolve()),str(folder/'native.wet.state'),str(folder/f'{source}.input'),
                            str(folder/f'{source}.replay{zero}'),'0',str(zero)],check=True)
    baseline=ints('native.replay0',2)
    for i in range(count):
        if tuple(baseline[i*2:i*2+2])!=tuple(nw[i*5+3:i*5+5]):
            raise ValueError(f'native state/input replay differs at sample {227*a.RATE+i}')
    print(f'Baseline: saved native state + native EON input reproduces all {count} wet stereo frames exactly.')
    variants={f'{s}/'+('zero history' if z else 'native history'):ints(f'{s}.replay{z}',2)
              for s in ('native','redux') for z in (0,1)}
    def mixed(data,ni,c):
        out=[]
        for j in range(4410):
            k=(ni+j)*8+c*4
            out.append(a.clamp(a.clamp(nd[k]+data[(ni+j)*2+c]+nd[k+2])*nd[k+3]//32768))
        return out
    summaries={name:{'pass':0,'failed_original_now_pass':0} for name in variants}
    active=quiet=0
    for tick in range(2280,2380):
        ni=(tick-2270)*4410;r=reference+ni
        for c in (0,1):
            refmix=a.level([a.clamp(a.clamp(sum(rd[(r+j)*8+c*4:(r+j)*8+c*4+3]))*rd[(r+j)*8+c*4+3]//32768) for j in range(4410)])
            original=a.level(mixed(baseline,ni,c))
            if max(original,refmix)<-60:
                quiet+=1;continue
            active+=1
            original_pass=refmix>=-60 and abs(max(original,-60)-refmix)<=1
            for name,data in variants.items():
                lev=a.level(mixed(data,ni,c))
                passed=max(lev,refmix)<-60 or (refmix>=-60 and abs(max(lev,-60)-refmix)<=1)
                summaries[name]['pass']+=passed
                summaries[name]['failed_original_now_pass']+=passed and not original_pass
    print(f'Counterfactual fixed-original-window RMS counts (not R4a fixes): active={active}, quiet={quiet}; {summaries}')
    rstate=(folder/'redux.wet.state').read_bytes();stride=8004
    histories={struct.unpack_from('<I',rstate,i)[0]:rstate[i+4:i+stride] for i in range(0,len(rstate),stride)}
    snapshots=[]
    print('| N window | Ch | EON input N/R dBFS; correlation | Wet N/R dBFS | Wet with Redux input/native history | Wet with N input/zero history | Mix Δ baseline / Redux input |')
    print('|---|---|---|---|---|---|---|')
    for tick in range(2270,2390):
        ni=(tick-2270)*4410;r=reference+ni
        sample,state,ram=states[tick-2270]
        work=ram[0x7e0c0:];refwork=histories[r]
        snapshots.append({'native_sample':sample,'redux_sample':r,'native_state_hex':state.hex(),
                          'native_cur':struct.unpack_from('<I',state,layout['cur'])[0],
                          'native_frame':struct.unpack_from('<I',state,layout['frame'])[0],
                          'native_pos':struct.unpack_from('<I',state,layout['pos'])[0],
                          'native_in':list(struct.unpack_from('<78h',state,layout['in'])),
                          'native_out':list(struct.unpack_from('<78h',state,layout['out'])),
                          'native_work_sha256':hashlib.sha256(work).hexdigest(),
                          'redux_work_sha256':hashlib.sha256(refwork).hexdigest(),
                          'native_work_first16':list(struct.unpack('<16h',work[:32])),
                          'redux_work_first16':list(struct.unpack('<16h',refwork[:32])),
                          'work_equal_words':sum(x==y for x,y in zip(struct.unpack('<4000h',work),struct.unpack('<4000h',refwork)))})
        if not (tick in (2300,2301,2302) or 2353<=tick<=2364):
            continue
        for c in (0,1):
            ninput=native[ni*2+c:(ni+4410)*2:2];rinput=redux[ni*2+c:(ni+4410)*2:2]
            target=a.component(rd,r,4410,c,1)
            def wet_level(data):
                return a.level([data[(ni+j)*2+c]*nd[(ni+j)*8+c*4+3]/32768 for j in range(4410)])
            refmix=a.level([a.clamp(a.clamp(sum(rd[(r+j)*8+c*4:(r+j)*8+c*4+3]))*rd[(r+j)*8+c*4+3]//32768) for j in range(4410)])
            def mix_delta(data):
                return max(a.level(mixed(data,ni,c)),-60)-max(refmix,-60)
            print(f'| {tick/10:.1f} | {"LR"[c]} | {a.level(ninput):.3f}/{a.level(rinput):.3f}; {d.correlation(ninput,rinput):+.6f} | '
                  f'{wet_level(baseline):.3f}/{a.level(target):.3f} | {wet_level(variants["redux/native history"]):.3f} | '
                  f'{wet_level(variants["native/zero history"]):.3f} | {mix_delta(baseline):+.3f}/{mix_delta(variants["redux/native history"]):+.3f} |')
    (folder/'history-vectors.json').write_text(json.dumps(snapshots,indent=2)+'\n')
    print('History vectors: history-vectors.json (raw host state, native FIR arrays/position, physical work-area hashes/words; no reference cursor/FIR equivalence assumed).')
    print('| N window | Ch | Original wet | Local zero input / saved history | Local Redux input / saved history | Native input / local zero history | Initial-history error peak / RMS (227 zero vs saved) |')
    print('|---|---|---:|---:|---:|---:|---|')
    for tick in (2301,2302,2353,2354,2355,2361,2362,2363,2364):
        ni=(tick-2270)*4410
        local={}
        for name,data,zero in [('zero',array('i',[0]*8820),0),
                               ('redux',redux[ni*2:(ni+4410)*2],0),
                               ('cold',native[ni*2:(ni+4410)*2],1),
                               ('baseline',native[ni*2:(ni+4410)*2],0)]:
            (folder/'local.input').write_bytes(data.tobytes())
            subprocess.run([str((folder/'replay').resolve()),str(folder/'native.wet.state'),str(folder/'local.input'),
                            str(folder/'local.output'),str(tick-2270),str(zero)],check=True)
            local[name]=ints('local.output',2)
        if local['baseline']!=baseline[ni*2:(ni+4410)*2]:
            raise ValueError('local saved-state replay differs from continuous baseline')
        for c in (0,1):
            def lev(data):
                return a.level([data[j*2+c]*nd[(ni+j)*8+c*4+3]/32768 for j in range(4410)])
            err=[variants['native/zero history'][(ni+j)*2+c]-baseline[(ni+j)*2+c] for j in range(4410)]
            print(f'| {tick/10:.1f} | {"LR"[c]} | {lev(local["baseline"]):.3f} | {lev(local["zero"]):.3f} | '
                  f'{lev(local["redux"]):.3f} | {lev(local["cold"]):.3f} | {max(map(abs,err))} / {a.level(err):.3f} dBFS |')
    for name in ('native.wet','native.wet.state','redux.wet','redux.wet.state','native.input','redux.input','history-vectors.json'):
        print(name,hashlib.sha256((folder/name).read_bytes()).hexdigest())


if __name__=='__main__':
    import argparse
    import sys
    from redux_libsnd import under_build,SetupError
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    args=parser.parse_args()
    try:
        analyze(under_build(ROOT/args.folder,'diagnostic folder'))
    except (OSError,ValueError,subprocess.CalledProcessError,SetupError) as error:
        print(f'r4-wet: {error}',file=sys.stderr)
        raise SystemExit(2)
