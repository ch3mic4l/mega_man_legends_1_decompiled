# D9 S22: door XA against R4b (m7-sndxa2 / m7-sndxa3 / m7-sndxa4 r1)

**Current level verdict (sndxa4): PASS after compensating the Redux reference's CD packet cadence.**
All **732/732** original active channel-windows meet ±1 dB and **42/42** third-octave channel-bands meet ±3 dB.
The reference inserts 97 isolated silent frames on one XA packet-boundary lattice, about **59 ppm** accumulated
content delay; the native documented decoder/resampler and all gains stay unchanged. See the sndxa4 section below
for the declared compensation, controls and source attribution. Command-to-onset start remains **PASS +9.804 samples,
drive path only; scene-to-command scheduling untested (±1 vblank)**. Full scene-start acceptance is still unproved;
this does not establish an unconditional S22 PASS or reverb acceptance.

Original sndxa2 measurement, 2026-11-11 in lane3, BASE `aa7e3c056d08139546d4d78a60f8fe293ef7bfb5`.
**Original S22 level FAIL:** 604/732 active channel/100 ms windows meet ±1 dB; third-octave bands pass 21/21 on each channel.
Original start acceptance is **not established** at sector precision: scene-state-anchored +0.51 vblank
(≈+372 samples, native later), ±1 vblank quantization; double-speed sector time is 294 samples.
The content-aligned −69 samples is a self-consistency check, not a start measurement.
The sndxa3 follow-up below measures command-to-onset start **PASS, +9.804 samples native later**, against a
new marked **interpreter** reference; it does not retroactively timestamp the original dynarec R4b.
Level was **FAIL 604/732** on the original fixed alignment. Named cause: documented zigzag attenuation
plus CD content-rate drift against the reference; independent models reproduce the native path exactly.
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
reference interpolation from native table/rounding behavior before a sink change. At this stage S22 level was FAIL.
S20 closed as an [acknowledged Redux deviation](sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1) under
R-Q6 (user, 2026-11-29). The user’s S23 listening check is the 1.0 audio sign-off. The original R4b mixed WAV remains available.
CD-only acceptance here addresses XA and does not establish full mixed-output equivalence.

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


## sndxa3 follow-up: independently anchored start

2026-11-11, task BASE `3a0939ab3da538c98e1bf3b7192483fd09ff95dd`; review correction first committed as
`92210313ff194fc0a642d2bf945774f200dcfbaf`. The earlier scene-state and content-alignment statements above
are retained as historical evidence. The new start anchor is the **ReadS command**, independent of audio.

`native_sound_probe.py --xa-markers` inserts a passive `fprintf` immediately after `issue(ReadS)` in a private
CD-drive object (10 nonblank added C lines including includes, default off). It records the unchanged drive tick and
rendered-frame count. No call advances time, no game source changes, no production object is replaced.
The principal command has no implicit Setloc delay: LBA 91731, mode 200, file 1/channel 3.
`r4_play.py --xa-markers` observes the byte command write at `0x1f801801`, CD index zero, through a Lua Write
breakpoint. The store instruction supplies the command value; CPU cycles supply time. It never writes game RAM
or registers. The option enables the debugger and interpreter; ordinary playback retains its selected core.
The runner refuses missing ReadS evidence and markers outside the captured sample clock before publishing WAVs.

A dynarec attempt produced **no breakpoint callbacks** and was refused, so the new measured reference is explicitly
interpreter-mode R4b playback. It differs from the original dynarec WAV. An unmarked interpreter control has the
**identical complete WAV and sidecar hashes** to the marked run; native marked output is identical to sndxa2.
These controls establish observation neutrality within each selected core, not equivalence of the two Redux cores.

| Clock / onset evidence | Native | Redux interpreter |
|---|---:|---:|
| WAV clock origin | tick 27331 | cycle 5559277380 |
| Principal ReadS issue | tick 1306074 | cycle 5670759111 (relative frame 197) |
| Issue coordinate in WAV samples | 6265840.700000 | 145158.50390625 |
| Principal CD-only onset, absolute sample, threshold 256 | 6319957 | 199265 |
| Command-to-onset latency, samples | 54116.300000 | 54106.49609375 |

Native sample coordinate is `(issue_tick - origin_tick) * 49/10`; rendered count is its floor 6265840.
Redux coordinate is `(issue_cycle - begin_cycle) / 768`. The CD lane includes recorded effective main gain,
as in sndxa2. Search begins at native 140 s / reference 3 s to exclude title/save-state replay.
No envelope alignment or gain fit participates in this subtraction.
**Native minus Redux = +9.803906 samples (+0.222311 ms), PASS against 294 samples at double speed.**
The native drive tick resolves 4.9 samples and a Redux CPU cycle resolves 1/768 sample; the observed issue is an
exact native model tick, with its fractional sample phase retained. Even allowing one native tick plus sample
threshold quantization leaves ample sector margin. This measures play-command-to-audible-onset latency; it does
not measure scene entry to play-command scheduling.

| Onset threshold (absolute PCM16 amplitude) | Native-minus-Redux latency, samples |
|---:|---:|
| 64 | +10.803906 |
| 128 | +9.803906 |
| 256 (declared criterion) | +9.803906 |
| 512 | +19.803906 |
| 1024 | +55.803906 |

## sndxa3 follow-up: the 128 level failures

This analysis keeps the **original sndxa2 dynarec reference, global 138.810 s envelope anchor and all 732
channel-windows**, with no gain fit. `tools/pc/xa_level_study.py` reproduces every original delta to 1e-10 dB.
`build/pc/sndxa3/failed-windows.tsv` enumerates all 128 failures by native/reference time, channel, delta,
local amplitude-ramp diagnostic and sector phase; `study.json` contains statistics, lags and hashes.
All failures are native below reference. They are distributed throughout sustained content, rather than only
at the principal onset or the last quiet stretch.

| Native interval start (s); length | L failures | R failures | Mean delta L / R (dB) |
|---|---:|---:|---:|
| 143.311247; 5 s | 6/50 | 9/50 | -0.8694 / -0.8898 |
| 148.311247; 5 s | 10/50 | 8/50 | -0.8852 / -0.8843 |
| 153.311247; 5 s | 7/50 | 8/50 | -0.8671 / -0.8931 |
| 158.311247; 5 s | 8/50 | 9/50 | -0.8621 / -0.8469 |
| 163.311247; 5 s | 6/50 | 7/50 | -0.8530 / -0.8629 |
| 168.311247; 5 s | 10/50 | 9/50 | -0.8905 / -0.8784 |
| 173.311247; 5 s | 10/50 | 10/50 | -0.8918 / -0.8882 |
| 178.311247; 1.6 s | 4/16 | 7/16 | -0.8974 / -0.8883 |
| Total, 36.6 s | **61/366** | **67/366** | **-0.8752 / -0.8782** |

Worst L: 179.811247..179.911247 s, **-1.377106 dB**; worst R: 157.011247..157.111247 s,
**-1.795421 dB**. All-window minima/maxima: L -1.377106..-0.333297 dB, R -1.795421..-0.324122 dB.
Standard deviation is 0.14825 / 0.16955 dB. The mean is nearly constant across the clip, with ramp-dependent scatter.
The first/last 10 ms RMS difference within each reference window gives a positive correlation with level delta
of 0.4485 / 0.4212: **107/128 failed windows are falling ramps** (56 L, 51 R). A fixed time displacement on a
decay compares lower native energy with earlier, louder reference energy. Rising ramps tend toward the opposite error.

The single 10 ms envelope anchor also leaves growing waveform displacement. Diagnostic per-second correlation
searches (every third sample, both channels, one-second windows, integer lags 40..240) find:

| Native second | Additional reference lag beyond original anchor (samples) | Correlation |
|---:|---:|---:|
| 144 | 72 | 0.99940 |
| 150 | 88 | 0.99873 |
| 156 | 106 | 0.99930 |
| 162 | 125 | 0.99821 |
| 168 | 136 | 0.99751 |
| 174 | 152 | 0.99946 |
| 179 | 164 | 0.99962 |

The endpoint change is 92 samples / 35 s, about **60 ppm apparent CD content-rate drift**, distinct from the
unchanged 44.1 kHz WAV clock. A single sustained-waveform anchor on 145..153 s chooses +81 samples and reduces
failures to **43/732** (18 L, 25 R), but does not remove drift. For diagnosis only, following the independently
measured per-second lags with linear interpolation at window midpoints yields **0/732 failures**: L range
-0.90340..-0.58332 dB, R -0.89924..-0.46949 dB; means -0.87655 / -0.87386 dB, SD 0.02681 / 0.03550.
**This local realignment is not the acceptance method and does not promote the 604/732 result.** It isolates the
failure mechanism: modest constant attenuation leaves little room below -1 dB, and clock/window misregistration
pushes decaying windows past it. No gain correction was applied in any diagnostic.

The independent source/rate/boundary checks are stronger than a correlation alone:

- Read LBA 91731..97730, filter file 1/channel 3: **750 sectors**, 1512000 stereo frames at **37800 Hz**, coding
  byte 0x01 throughout, no reserved formats or stream resets. The C decoder and `xa_ref.py` PCM are byte-identical,
  SHA256 `c979ed153093ce4fda879b1865d44c3862143b96c4a3f2c71957709a5ed613ba`.
- Every ADPCM filter is exercised: sound-unit counts for filters 0/1/2/3 are **2899 / 3784 / 99627 / 1690**.
  This rules out an implemented filter/history error against the documented independent decoder for this material.
- The independent `xa_zigzag_ref.TABLE`, vectorized with the same documented per-term floor, zero initial history,
  six-input/seven-output conversion, clamps and observed CdMix/CD/main gains reproduces **1662159 consecutive
  native stereo frames exactly** from global sample **6275841 (142.309319728 s)** to 180 s. This includes the
  entire judged interval and all its sector boundaries. There is no native sector-gap, history-reset or SRC defect
  relative to that independent psx-spx model. No dropped native CD frames were recorded.
- Failures occupy all eight eighth-sector start-phase bins: totals **16,14,18,12,13,26,13,16** out of 90 or 92
  channel-windows each. There is no isolated boundary-only failure class; content and phase are not independent
  enough to infer causation from these counts alone. Exact continuous model agreement is the boundary check.
- Table-only phase-averaged sinusoidal amplitude response is **-0.854745 dB at DC**, -0.854851 at 100 Hz,
  -0.864688 at 1 kHz, -0.925576 at 5 kHz, -0.868680 at 10 kHz. This explains the roughly -0.88 dB baseline.
  The original native/reference band deltas still rise to about +2.1 dB near 10 kHz: the two paths have differing
  frequency responses, not just one gain knob. Redux's internal interpolation algorithm was not read or inferred
  as a particular implementation. The native table stays psx-spx-first.

**sndxa3 level verdict: FAIL on that declared comparison; no sink-side defect found.** Named cause is the documented
37.8→44.1 kHz zigzag attenuation combined with reference-relative CD content-rate drift and fixed-window
misregistration. The internal source of the reference drift remains unlocalized. Proposed follow-up only:
**S22 reference CD cadence/SRC calibration, 0.5–1 day**. Use passive command/sector/queue timestamps and isolated
CD captures to separate cadence from SRC, keep interpreter/dynarec identities explicit, and agree a documented
single clock/alignment policy before rerunning acceptance. If hardware documentation conflicts, resolve that
first; do not fit a gain or warp into the native sink to imitate the reference. No task was queued here.

## sndxa3 reproduction and local evidence

Both investigations completed within their 1 h / 1.5 h boxes: marker work 04:32–04:46 PST and level diagnosis
04:37–04:45 PST, overlapping capture/control work (local log and statistic timestamps).
All outputs remain ignored under `build/pc/sndxa3/`; only tools and numeric findings are committed.
Use the existing prepared pre-door state, patched tap and locally configured PC build:

```sh
make pc
.venv/bin/python tools/pc/native_sound_probe.py --xa-markers --out build/pc/sndxa3/pc_game_probe --parts build/pc/sndxa3/native.parts --start 5953500 --end 7938000
.venv/bin/python tools/pc/game_run.py --program build/pc/sndxa3/pc_game_probe --timeout 1500 --press cd:9+400 START --press cd:9+700 START --frames 5420 --log build/pc/sndxa3/native.log --trace-state -- --audio-wav build/pc/sndxa3/native.wav
.venv/bin/python tools/pc/r4_play.py --xa-markers --headless --unlimited --state build/pc/r4-state/pre-door-xa.state --part door-xa --frames 3000 --spu-wav build/pc/sndxa3/redux.wav --spu-parts build/pc/sndxa3/redux.parts --log build/pc/sndxa3/redux.log --timeout 240
.venv/bin/python tools/pc/r4_play.py --interpreter --headless --unlimited --state build/pc/r4-state/pre-door-xa.state --part door-xa --frames 3000 --spu-wav build/pc/sndxa3/redux-control.wav --spu-parts build/pc/sndxa3/redux-control.parts --log build/pc/sndxa3/redux-control.log --timeout 240
mkdir -p build/pc/sndxa3/decoded
ninja -f build/pc/build.ninja -j2 build/pc/pc_xacheck
build/pc/pc_xacheck --cue build/us/MML.cue --lba 91731 --count 6000 --out build/pc/sndxa3/decoded --stream 1:3
.venv/bin/python tools/pc/xa_ref.py decode --cue build/us/MML.cue --lba 91731 --count 6000 --file 1 --channel 3 --out build/pc/sndxa3/reference.pcm
OPENBLAS_NUM_THREADS=1 .venv/bin/python tools/pc/xa_level_study.py
```

The statistics tool uses the repository venv and NumPy 2.4.4 pinned in `requirements.txt`. Exit zero validates inputs,
original deltas, independent decoder identity and native resampler identity; it does **not** mean level acceptance.
It preserves the original `build/pc/sndxa2/analysis.json` and reference sidecar. A stale farm-built `pc_xacheck`
initially refused the local output root; rebuilding its configured local target fixed setup before measurement.

| New local artifact | SHA256 |
|---|---|
| native.wav (same as sndxa2) | `ba1583574b091300544c6e5a619b8c13d232bedc974dd8a3afbf5cac9ecfbca4` |
| native.parts (same as sndxa2) | `285bd1a9093bffaaca686c367dbc0795e2306ef36fcc3ceb427baa0e4289a12f` |
| redux.wav = redux-control.wav (interpreter) | `8d45dcb0c93c1d5b0fa5e0f430e1e6877c2d6a0fb85451818c2420b6fda38b9e` |
| redux.parts = redux-control.parts (interpreter) | `c185bdd45037a8408e52189aab5e6ca0aa07685e9870b81ca8e237831b606d3a` |

New interpreter tap: 2204679 frames / 3000 vsyncs / 1693194011 CPU cycles, `cd_frames 2053296`,
`cd_used 2051530`, `cd_max_depth 2352`. Native counts are unchanged from sndxa2. Logs are `native.log`,
`redux.log`, `redux-control.log`, their `*-run.log` files, `decode-c.log`, `decode-ref.log`, `study.log`;
statistics are `study.json` and `failed-windows.tsv`. No emulator/BIOS implementation was read for this study.

## sndxa4: reference CD cadence localized

Task `m7-sndxa4-r1` explicitly permits read-only Redux source inspection to localize its reference drift.
Only timing/count facts were taken from the existing patched checkout, HEAD
`6a5223a169b6fff6001128f505c5906f586a424d`; no emulator implementation was copied or ported, and no production
source/header changed. The preceding sndxa2/sndxa3 studies used black-box evidence. No BIOS or SDK was read.

**Cause: accumulating CD read-interrupt delivery lateness, visible as CD-queue underflow in the reference.**
The source-backed attribution and the measured effective cadence are distinct: there is no per-interrupt
timestamp trace here, so the overshoot of each particular interrupt was not measured.

| Candidate | Source/count check in the local Redux checkout | Conclusion |
|---|---|---|
| CD delivery cadence | `src/core/cdrom.cc:134–136,1188–1194`: nominal period is CPU clock / 75 (halved at double speed), with the next read scheduled from the callback's current cycle. `src/core/r3000a.h:309–315` uses current cycle plus delay; `src/core/r3000a.cc:364–389` polls due interrupts after their target. Late delivery therefore carries into the next deadline. | Accumulating lateness is possible; measured packet gaps below show it in this capture. |
| XA output count | `src/spu/xa.cc:42`: 2,016 stereo input frames at 37,800 Hz produce exactly 2,352 output frames. Each sector resets its interpolation phase; quantization within a sector cannot accumulate an output-count error. The log has 2,053,296 CD frames = 873 × 2,352. | No fractional sample-count drift for this format. This does not assert that Redux and native interpolation waveforms are identical. |
| Capture tap | `src/spu/spu.cc:893–905,908–914,947–970` and `src/spu/xa.cc:35,158–160`: capture advances on emulated CPU cycles, carries the fractional remainder, and consumes queued CD frames or silence. CPU clock is 33,868,800 (`src/core/psxemulator.h:235`), exactly 768 cycles/output frame. | No host resampling or capture-clock rounding drift. `floor((7252471390−5559277380)/768) = 2204679`, exactly the captured frame count, remainder 538 cycles. |

From the original dynarec reference's principal onset (sample 198,505) through reference 42 s, there are
**97 stereo-zero frames, all isolated**. If their ordered positions are `g[i]`, every `(g[i]−i) mod 2352`
equals **1519**. First/last gaps are 201,439 / 1,840,879; every spacing is a whole number of packets plus
one inserted frame. There are no other stereo-zero runs in that interval. The 96 extra frames between those
endpoints imply **58.5566 ppm** content delay. Across the corrected native 144.5..179.5 s endpoints, the gap
count grows by **91**, **58.9569 ppm**; the old uncorrected waveform diagnostic measured 92 samples / 35 s.
This is about 13 CPU cycles of average lateness per nominal 225,792-cycle double-speed physical sector,
an inference from the effective rate, not an interrupt trace. The native independent model is continuous
through all judged boundaries, so the two clocks' displacement is reference delivery rather than native SRC.

The marked **interpreter** control (sndxa3) has **301 silent frames in 246 runs**, first/last 213,959 /
1,844,195, same packet-lattice test with phase 2279 after subtracting preceding gap lengths. Run lengths
1/2/3/4/5/8 have counts 228/3/4/3/7/1; effective endpoint delay is **184.0224 ppm**. This control establishes
core-dependent cadence; it does not replace the original dynarec level reference or timestamp its ReadS.

## sndxa4: declared compensation and level acceptance

The method was stated before re-judging: remove **only** the isolated stereo-zero frames on the verified
packet lattice, then choose **one global integer waveform anchor** on native 145..153 s, within ±294 samples
of the old anchor. No sample interpolation, gain fit, per-window alignment or native audio change. This
specialized method requires every zero run in the inspected sustained-content interval to pass the lattice
test; it is not suitable for arbitrary material with natural silence. A malformed lattice or longer run
fails setup. Capture hashes and all original 732 level deltas are checked before judging.
Of the 97 inspected gaps, 95 fall inside the compensated 36.6 s judged span; the final two are after it.

The one anchor is **+69 samples**, normalized stereo waveform correlation **0.999948406**, after removing
the gaps. Its sign and value describe content alignment only; this is not a new start measurement.
Diagnostic one-second searches at every native second 144..179 all choose **+69** (correlation
0.998878..0.999986); these searches are not fed into acceptance. The same 366 original native 100 ms windows,
global samples **6,320,026..7,934,086** (143.311247166..179.911247166 s), are judged on each channel.

| Compensated result (native minus Redux) | Left | Right |
|---|---:|---:|
| Active windows meeting ±1 dB | **366/366** | **366/366** |
| Minimum / maximum (dB) | -0.903396 / -0.583322 | -0.899238 / -0.469488 |
| Mean / standard deviation (dB) | -0.876742 / 0.026672 | -0.874082 / 0.035434 |
| Third-octave bands meeting ±3 dB | **21/21** | **21/21** |
| Band delta range, 100 Hz..10 kHz (dB) | -0.888893..+2.523799 | -0.889199..+2.520679 |

Bands use the original R4 method: 8,192-point periodic-Hann Welch, half overlap, the same 21 centres and
±1/6-octave band edges, independently per channel over the matched 36.6 s span. The tool's vectorized power
calculation is tested against `wet_compare.spectrum` / `bands`. All original thresholds remain unchanged.
As a negative control, multiplying native by **0.8** after alignment fails **732/732** RMS checks. Synthetic
tests also reject a stray natural zero and an excessive gap, retain a real gain defect, and check band equivalence.

**Compensated S22 level: PASS, 732/732 RMS and 42/42 bands.** Keep the psx-spx decoder, zigzag table, sample
clock and measured gains. The roughly −0.88 dB baseline remains, consistent with the documented zigzag
attenuation; native matched the independent model on 1,662,159 frames in sndxa3. Under the psx-spx-first
hybrid rule, Redux's packet-cadence delay is an **acknowledged reference deviation**, not a reason to introduce
native gaps or a gain adjustment. The original fixed-anchor FAIL remains a historical result; it is superseded
for level acceptance by this task's explicitly authorized drift compensation.

**Start scope unchanged:** command-to-onset **PASS +9.804 samples**, against marked interpreter Redux,
**drive path only; scene-to-command scheduling untested (±1 vblank)**. The original dynarec command marker
is unmeasured. The full door-scene start-within-one-sector criterion is still unproved; no unconditional
whole-S22 PASS and no reverb acceptance follow from this level result.

## sndxa4 reproduction and evidence identities

The existing original captures are reused; no new game audio or source data is committed. With the pinned
venv and sndxa2/sndxa3 inputs above, run from the checkout root (output directory must exist):

```
mkdir -p build/pc/sndxa4
OPENBLAS_NUM_THREADS=1 .venv/bin/python tools/pc/xa_drift_study.py
OPENBLAS_NUM_THREADS=1 .venv/bin/python -m pytest tests/test_xa_drift_study.py -q
```

Exit 0 means compensated level PASS (start scope is unchanged); exit 1 means level FAIL, exit 2 setup/input
failure. Statistics only: `build/pc/sndxa4/drift.json` contains hashes, gap counts, clock arithmetic, all
band deltas, the one anchor and residual diagnostics; `windows.tsv` lists all 732 deltas and their native
and original-reference coordinates; `gaps.tsv` lists the 97 removed frame coordinates. No corrected audio is saved.

| Input | SHA256 |
|---|---|
| sndxa3/native.parts | `285bd1a9093bffaaca686c367dbc0795e2306ef36fcc3ceb427baa0e4289a12f` |
| sndxa2/redux.parts (original dynarec) | `d9ba59fa794aa728da0c66459ba18f2d2a05928dfc295aa00b49e11de9e79b16` |
| sndxa3/redux.parts (marked interpreter control) | `c185bdd45037a8408e52189aab5e6ca0aa07685e9870b81ca8e237831b606d3a` |
| sndxa2/redux.log | `9ca8a73a568a8274285211e5c6e867e0d7efb06d9ac690afba5d1067ddae6837` |

The read-only source identity is also saved locally in `build/pc/sndxa4/redux-source-identity.json`.
Because the Redux checkout has local tap patches, HEAD alone is not its full identity:

| Inspected Redux file | SHA256 |
|---|---|
| src/spu/xa.cc | `7e1e66265228e4214d4396761e6b5497b3bbb8b3deecb5dbf3ba1d24870e45d6` |
| src/spu/spu.cc | `0feb6f923b0d0a9a231a72a62897465ff40bef643a717f7df320f72eed2cfe2a` |
| src/core/cdrom.cc | `2a74140bb71a3c8064c81fcc4197d1066f1e5426e078a4473f763b064b1af926` |
| src/core/r3000a.h | `20173780ebdb5c6262b3aea15fe2660dcf2fa58edf75ef270b50d0f7c9cc14dd` |
| src/core/r3000a.cc | `56403219ea36cd2a16309c92f5d3f31ab455affc8615c6029a94f1271ef0d0d3` |
| src/core/psxemulator.h | `18a9825c651fdd514eecd25e5bf1de24e46490b5c414fc34865f3fefac63862f` |
