# D9 S22: door XA against R4b (m7-sndxa2 r1)

Measured 2026-11-11 in lane3, BASE `aa7e3c056d08139546d4d78a60f8fe293ef7bfb5`.
**S22 FAIL:** 604/732 active channel/100 ms windows meet ±1 dB; third-octave bands pass 21/21 on each channel.
Start acceptance is **not established** at sector precision: scene-state-anchored +0.51 vblank
(≈+372 samples, native later), ±1 vblank quantization; double-speed sector time is 294 samples.
The content-aligned −69 samples is a self-consistency check, not a start measurement.
No native sink defect established and no production change. Reverb stays **unverified**.

## Captures and gains

Both mixed WAVs are PCM16 stereo at 44,100 Hz, before host queues, pacing and resampling.
The native probe is an observation-only scratch mixer executable built from unchanged production code;
its sidecar covers global samples 5,953,500..7,938,000 (135..180 s), eight s32LE fields per stereo frame.
R4b is the emulated-clock mixed-SPU tap, restored from the frame-9850 pre-door state, no playback input.
It is the same complete R4b WAV as r4tap1 (SHA256 below); adding the CD sidecar changes no output.

Native run: 7,972,505 stereo frames over 1,627,042 ticks from tick 27,331, 10,847 vblanks;
2,651 XA sectors decoded, 6,235,152 CD frames accepted, `cd_dropped 0`.
R4b: 2,204,679 frames over 1,693,194,010 CPU cycles / 3,000 vsyncs (49.992721088 s);
`cd_frames 2053296`, `cd_used 2052513`, `cd_max_depth 2352` (53.333 ms).
Its first tiny CD block is save-state replay: CD is then silent until the principal onset near 4.5 s.
Onset search starts at Redux 3 s and native 140 s, excluding that replay and the title stream.

At R4b relative frames 240 and 300: 37,800 Hz, 2,016 decoded frames/sector, file 1/channel 3,
CdMix 127/0/127/0, SPU CD volume 0x7ffe/0x7ffe; sampled control 0xc081, main 0x3fff/0x3fff.
Native observation logs CdMix 1/0/1/0 at sample 5,953,500, 126/0/126/0 at 6,267,305,
and 127/0/127/0 at 6,268,766, before onset; CD volumes stay 32766/32766.
Effective main gains in every native and reference sidecar frame are 32766/32766.
The gain-observation repeat gives the identical native WAV hash.

## Alignment and acceptance

Use R4a's 10 ms stereo RMS-envelope correlation with **one global anchor**, no gain fit,
time stretch or per-window lag. Fit native 145..175 s (sustained XA, excluding onset) against R4b:
**native 145.000 = Redux 6.190 s**, correlation **0.9838901060492002**.
This gives native minus Redux = 138.810 s. At threshold max(|L|,|R|) >= 256 after main gain:

| Measurement | Native | Redux |
|---|---:|---:|
| Onset sample in its WAV | 6,319,957 | 198,505 |
| Onset seconds | 143.309682540 | 4.501247166 |
| Onset vblank units (735 samples) | 8598.580952381 | 270.074829932 relative to load |

Residual after the sustained-content anchor: **−69 samples**, −1.564626 ms. This is a
self-consistency check, not a start measurement: aligning the same stream's sustained content absorbs
any start delay. The 10 ms alignment grid has half-bin resolution 220.5 samples.
The independent scene-state check observes state 3/2 at native vblank 8521 and Redux relative
frame 193: native onset minus state = 77.581 vblanks, Redux = 77.075 vblanks.
Thus scene-state-anchored start is **+0.51 vblank (≈+372 samples, native later), ±1 vblank
(735 samples) quantization**. At double speed one sector takes **294 samples**. The nominal offset
exceeds that, but vblank quantization cannot resolve sector precision: **S22 start acceptance unproved**.
Raw boot vblank numbers differ because the runs spend different times in loaders; do not compare
native 8598 directly with Redux 9850+270. A sample- or cycle-stamped XA play/`CdlReadS` command marker
on both sides is needed to measure command-anchored start.

Judge the complete common 100 ms windows from the aligned Redux principal onset:
native **143.311247166..179.911247166 s**, Redux **4.501247166..41.101247166 s** (36.6 s).
Use the CD component alone, with its recorded main gain, excluding voices and wet output.
Both complete mixed WAVs reconstruct exactly from all recorded component frames: native 1,984,500,
Redux 2,204,679. Thus isolation retains the real CD and main gain rather than fitting its level.

| Channel | RMS windows within ±1 dB | Native minus Redux dB, min..max | Mean dB | Bands within ±3 dB |
|---|---:|---:|---:|---:|
| L | 305/366 | −1.377106..−0.333297 | −0.875180 | 21/21 |
| R | 299/366 | −1.795421..−0.324122 | −0.878157 | 21/21 |
| Both | 604/732 | −1.795421..−0.324122 | −0.876668 | 42/42 |

No window has both inputs below −60 dBFS. All 128 failures are low native level.
Per-window native/reference dBFS and deltas are reproducibly written to ignored `build/pc/sndxa2/windows.tsv`
and `analysis.json` by the script below. Bands use R4's Hann Welch 8,192 points, half overlap,
21 nominal centres with edges centre × 2^(±1/6), each channel separately:

| Hz | L delta dB | R delta dB |
|---:|---:|---:|
| 100 | -0.883715 | -0.888017 |
| 125 | -0.885764 | -0.889574 |
| 160 | -0.891075 | -0.892752 |
| 200 | -0.875335 | -0.876727 |
| 250 | -0.881130 | -0.877436 |
| 315 | -0.859627 | -0.860881 |
| 400 | -0.901466 | -0.903240 |
| 500 | -0.893912 | -0.894061 |
| 630 | -0.856864 | -0.855438 |
| 800 | -0.872143 | -0.874991 |
| 1000 | -0.882901 | -0.882100 |
| 1250 | -0.833293 | -0.833254 |
| 1600 | -0.829221 | -0.829048 |
| 2000 | -0.780192 | -0.775176 |
| 2500 | -0.708534 | -0.705365 |
| 3150 | -0.605907 | -0.604450 |
| 4000 | -0.371708 | -0.379283 |
| 5000 | -0.209106 | -0.177367 |
| 6300 | +0.421238 | +0.427287 |
| 8000 | +1.230674 | +1.242061 |
| 10000 | +2.108347 | +2.135976 |

The broad −0.88 dB deficit is consistent with the published native zigzag tables' previously documented
DC gain (about 0.906, −0.86 dB; `docs/pc-port.md`, “XA into the sink”). This is an inference, not an
established resampler defect or a measurement of Redux's internal interpolator. Spectral differences
are frequency dependent and do not justify a uniform gain patch. No CD-volume mismatch or sink drop
is observed. Preserve the psx-spx table implementation; do not adjust gain or replace it with a curve
chosen to pass Redux. Next obtain a declared-input XA response and phase trace to distinguish
reference interpolation from native table/rounding behavior before a sink change. S22 remains FAIL;
S20/reverb remains unverified. The original R4b mixed WAV remains available; CD-only acceptance here
addresses XA and does not establish full mixed-output equivalence.

## Reproduction

Refresh the normal native build before probing. In this checkout Ninja's unchanged closure outputs
had older timestamps than their inputs despite reporting “0 of 4 files rewritten”; refreshing only
those ignored generated files and rebuilding cleared the probe's stale-build guard. No tracked file changed.

```sh
.venv/bin/python tools/pc/native_sound_probe.py --out build/pc/sndxa2/pc_game_probe --parts build/pc/sndxa2/native.parts --start 5953500 --end 7938000
.venv/bin/python tools/pc/game_run.py --program build/pc/sndxa2/pc_game_probe --timeout 1500 --press cd:9+400 START --press cd:9+700 START --frames 5420 --log build/pc/sndxa2/native.log --trace-state -- --audio-wav build/pc/sndxa2/native.wav
.venv/bin/python tools/pc/r4_play.py --headless --unlimited --state build/pc/r4-state/pre-door-xa.state --part door-xa --frames 3000 --spu-wav build/pc/sndxa2/redux.wav --spu-parts build/pc/sndxa2/redux.parts --log build/pc/sndxa2/redux.log --timeout 180
```

Save this analysis as `/tmp/sndxa2_analyze.py` and run `nice -n 19 .venv/bin/python /tmp/sndxa2_analyze.py`.
Exit 0 means valid diagnostic inputs; the acceptance counts above are FAIL. No game bytes enter docs or git.

```python
import sys, math, json, hashlib, wave
from array import array
from pathlib import Path
sys.path.insert(0, '/home/chris/MML1-lane3/tools/pc')
import wet_compare as w

ROOT=Path('/home/chris/MML1-lane3/build/pc/sndxa2')
def parts(name):
    a=array('i'); a.frombytes((ROOT/(name+'.parts')).read_bytes())
    assert sys.byteorder=='little' and len(a)%8==0
    return a
def cd(a):
    return tuple(array('h', (max(-32768,min(32767,a[i+c+2]))*a[i+c+3]//32768 for i in range(0,len(a),8))) for c in (0,4))
def wav(name, data):
    a=array('h',(v for p in zip(*data) for v in p))
    with wave.open(str(ROOT/name),'wb') as f:
        f.setparams((2,2,44100,0,'NONE','not compressed')); f.writeframes(a.tobytes())
def onset(d, start):
    return next(i for i in range(start,len(d[0])) if max(abs(d[0][i]),abs(d[1][i]))>=256)
def level(a): return w.db(w.rms(a))
def main():
    n,r=parts('native'),parts('redux')
    nc,rc=cd(n),cd(r)
    wav('native-cd.wav',nc);wav('redux-cd.wav',rc)
    # Every tapped complete mixed sample must reconstruct exactly. Native origin 135 s.
    for name,a,origin in [('native',n,135*44100),('redux',r,0)]:
        with wave.open(str(ROOT/(name+'.wav'))) as f:
            f.setpos(origin); raw=array('h');raw.frombytes(f.readframes(len(a)//8))
        assert len(raw)==len(a)//4
        assert all(raw[2*i+c//4]==max(-32768,min(32767,(max(-32768,min(32767,sum(a[8*i+c:8*i+c+3])))*a[8*i+c+3])//32768)) for i in range(len(a)//8) for c in (0,4))
        print(name,'exact mixed reconstruction',len(raw)//2,flush=True)
    # Same R4a 10 ms RMS-envelope method, one global lag; no level fit or per-window realignment.
    start,end=145,175
    nat=tuple(ch[(start-135)*44100:(end-135)*44100] for ch in nc)
    off,corr=w.align(w.envelope(*nat),w.envelope(*rc)); rs=off*w.ENV
    anchor=start-rs/44100
    print('anchor native',start,'redux',rs/44100,'correlation',corr,'native-minus-redux seconds',anchor,flush=True)
    no=onset(nc,5*44100)+135*44100; ro=onset(rc,3*44100)
    print('onsets native sample',no,'redux sample',ro,'native_vblank',no/735,'redux_relative_vblank',ro/735,'residual samples',no-ro-round(anchor*44100),flush=True)
    summary={'native_onset':no,'redux_onset':ro,'anchor_seconds':anchor,'envelope_correlation':corr,'residual_samples':no-ro-round(anchor*44100)}
    # Acceptance over the whole common XA programme from main onset to native 180 s.
    ns=round((anchor+ro/44100-135)*44100); length=min(len(nc[0])-ns,len(rc[0])-ro)
    length=length//4410*4410
    nat=tuple(ch[ns:ns+length] for ch in nc)
    red=tuple(ch[ro:ro+length] for ch in rc)
    print('judged interval native',135+ns/44100,135+(ns+length)/44100,'redux',ro/44100,(ro+length)/44100,flush=True)
    inside,judged,line=w.compare_rms(nat,red,0,-60);print(line,flush=True)
    rows=[]
    for k in range(length//4410):
        row=[round(135+ns/44100+k/10,6)]
        for ch in (0,1):
            a,b=(level(d[ch][k*4410:(k+1)*4410]) for d in (nat,red));row.extend([a,b,a-b])
        rows.append(row)
    summary.update(rms_inside=inside,rms_judged=judged,windows=rows)
    for ch in (0,1):
        pn,pr=(w.bands(w.spectrum(d[ch])) for d in (nat,red))
        delta=[10*math.log10(a/b) for a,b in zip(pn,pr)]
        summary['bands_'+str(ch)]=list(zip(w.CENTRES,delta))
        print('bands',ch,sum(abs(x)<=3 for x in delta),'/21','min',min(delta),'max',max(delta),flush=True)
    summary['hashes']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in ROOT.iterdir() if p.suffix in ('.wav','.parts')}
    (ROOT/'analysis.json').write_text(json.dumps(summary,indent=2)+'\n')
    (ROOT/'windows.tsv').write_text('native_s\tnL\trL\tdL\tnR\trR\tdR\n'+'\n'.join('\t'.join(str(v) for v in row) for row in rows)+'\n')
if __name__=='__main__':main()
```

The additional gain observer below uses the same scratch build helper. Save as `/tmp/sndxa2_gains.py`, run it
with `.venv/bin/python`, then repeat the native command with `--program build/pc/sndxa2/pc_game_gain_probe`,
`--log build/pc/sndxa2/native-gains.log`, and WAV `build/pc/sndxa2/native-gains.wav`.
The observation-only repeat must have the same complete WAV hash.

```python
import sys
sys.path.insert(0,'/home/chris/MML1-lane3/tools/pc')
import native_sound_probe as p
from pathlib import Path
original=p.instrument
def instrument(*args,**kwargs):
    source=original(*args,**kwargs)
    helper='''
#include "/home/chris/MML1-lane3/src/pc/cd/cd_drive.h"
static void gain_probe(uint64_t sample) {
    static int last[6] = {-1,-1,-1,-1,-1,-1};
    CdlATV v; pc_cd_get_mix(&v);
    int now[6]={v.val0,v.val1,v.val2,v.val3,mix.cd_vol[0],mix.cd_vol[1]};
    if (sample >= PROBE_START && sample < PROBE_END) {
        int change=0;for(int i=0;i<6;i++)change |= now[i]!=last[i];
        if(change)fprintf(stderr,"xa-gain: sample=%llu CdMix=%d,%d,%d,%d CD=%d,%d main=%d,%d\\n",
          (unsigned long long)sample,now[0],now[1],now[2],now[3],now[4],now[5],mix.main[0].level,mix.main[1].level);
        for(int i=0;i<6;i++)last[i]=now[i];
    }
}
'''
    source=source.replace('static void probe_frame(const s32 *dry_cd',helper+'\nstatic void probe_frame(const s32 *dry_cd',1)
    source=source.replace('    probe_sample++;','    gain_probe(probe_sample);\n    probe_sample++;',1)
    return source
p.instrument=instrument
root=Path('/home/chris/MML1-lane3/build/pc/sndxa2')
p.build(root/'pc_game_gain_probe',root/'native-gains.parts',135*44100,180*44100)
```

## Input identity

| Local artifact under build/pc/sndxa2/ | SHA256 |
|---|---|
| native-cd.wav | `99f47cd478c9407e6f84dbd4f52888594609f07a04cf29c8d733655332a9b98d` |
| native.parts | `285bd1a9093bffaaca686c367dbc0795e2306ef36fcc3ceb427baa0e4289a12f` |
| redux.wav | `5a0f3653b4e8d26189b7edfe8bbb3f1da48cea37bbad6aa1c633ef7e425d5ed4` |
| redux.parts | `d9ba59fa794aa728da0c66459ba18f2d2a05928dfc295aa00b49e11de9e79b16` |
| native.wav | `ba1583574b091300544c6e5a619b8c13d232bedc974dd8a3afbf5cac9ecfbca4` |
| redux-cd.wav | `ba672d4de98314cd21085e3a0f827bc67d1f0305a65659a1d9c3173eba51d3aa` |
