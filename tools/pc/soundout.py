"""Temporary MJS measurement. Build a private copy of the two translation units."""
import os, subprocess, random, time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import numpy as np

b = Path('build/pc')
def build(old=False):
    if not old:
        front=Path('src/pc/game/frontend.c')
        s=front.read_text()
        assert s.count('f->video != NULL && pc_fast_loading_skip();')==1
        front.write_text(s.replace('f->video != NULL && pc_fast_loading_skip();',
                         'f->video != NULL && (pc_hooks_frames_completed() < 21600 || pc_fast_loading_skip());'))
        subprocess.run(['make','all','JOBS=4'],check=True)
        subprocess.run(['.venv/bin/python','tools/pc/configure_pc.py'],check=True)
    ninja = (b/'build.ninja').read_text().replace('$\n','')
    for name, changes in {
        'sdl/audio.c': [
            ('#include "audio.h"', r'''#include "audio.h"
#include "hooks.h"
#include "mojislot.h"
extern MojiSlot Moji_work[];
static _Atomic unsigned sent;
static unsigned heads[100000], blocks;
static FILE *tap;
static unsigned pos[1024];
static PcAudioOut *live;
void control_mark(void);
static void mark(PcAudioOut *, char, int);'''),
            ('d->block_left = DRC_BLOCK;', '''if (blocks >= 100000) abort();
    heads[blocks++] = (unsigned)tail + fill;
    d->block_left = DRC_BLOCK;'''),
            ('static void drc_pull(',r'''static void mark(PcAudioOut *out, char what, int on) {
    unsigned voice=0;
    for(int j=0;j<5;j++) if(Moji_work[j].flags>>31)
        fprintf(stderr,"TEXT %d %x %d %d %d\n",j,Moji_work[j].flags,Moji_work[j].cx,Moji_work[j].cy,Moji_work[j].cnt);
    for(int j=0;j<5;j++) voice |= (Moji_work[j].flags & 0x80040000u)==0x80040000u;
    fprintf(stderr,"EDGE %c %d %u %u %llu %llu %llu %llu %llu %llu %u %u\n",what,on,
        pc_hooks_frames_completed()+1,sent,(unsigned long long)out->ring.head,
        (unsigned long long)out->ring.tail,(unsigned long long)out->frames_in,
        (unsigned long long)out->drc.stalls,(unsigned long long)out->drc.underruns,
        (unsigned long long)out->cd_in,voice,pc_clock_vblanks());
}
void control_mark(void) { if(live) mark(live,'C',0); }
static void drc_pull('''),
            ('double gain = 1.0;', 'double gain = 1.0; pos[k]=0;'),
            ('lr[2u * k] = hermite', 'pos[k]=(unsigned)out->ring.tail; lr[2u * k] = hermite'),
            ('want -= n;', '''if(!tap) tap=fopen(getenv("TAP"),"wb");
        if(!tap || fwrite(buf,4,n,tap)!=n || fwrite(pos,4,n,tap)!=n) abort();
        sent+=n;
        want -= n;'''),
            ('out->ring_on = 1;\n    out->device_opened','out->muted = getenv("HOLD")!=NULL; out->ring_on = 1;\n    out->device_opened'),
            ('out->unpaced = !!on;', '''mark(out,'U',!!on); out->unpaced = !!on;'''),
            ('out->muted = on;', '''if(out->muted != on) { mark(out,'M',on); }
        out->muted = on || getenv("HOLD");'''),
            ('put_ring(out, lr, nframes);', '''live=out; put_ring(out, lr, nframes);'''),
            ('close_device(out);', '''mark(out,'E',0); close_device(out);
    if (getenv("STORE")) {
        FILE *f=fopen("build/pc/schedule","wb");
        if (!f || fwrite(heads,4,blocks,f)!=blocks || fclose(f)) abort();
    }
    if (getenv("REPLAY")) {
        FILE *f=fopen("build/pc/schedule","rb"), *w=fopen("build/pc/random.wav","rb"), *r=fopen("build/pc/replayed","wb");
        PcAudioOut *t=pc_audio_test_open_drc(out->target);
        unsigned h, prev=0;
        s16 buf[32768];
        if(!f || !w || !r || !t || fseek(w,44,SEEK_SET)) abort();
        while(fread(&h,4,1,f)==1){
            if(h-prev>16384 || fread(buf,4,h-prev,w)!=h-prev) abort();
            pc_audio_put(t,buf,h-prev);
            if(pc_audio_test_pull(t,buf,128)!=128 || fwrite(buf,4,128,r)!=128) abort();
            prev=h;
        }
        if(ferror(f) || fclose(f) || fclose(w) || fclose(r)) abort();
        free(t);
    }
    if(!tap || fclose(tap)) abort();
    fprintf(stderr,"TOTAL %u %llu\\n",sent,(unsigned long long)out->muted_frames);'''),
            ('drc_pull(out, buf, n);','''drc_pull(out, buf, n);
        static unsigned interleaved[2048];
        for(unsigned j=0;j<n;j++){ memcpy(interleaved+2*j,buf+2*j,4); interleaved[2*j+1]=pos[j]; }'''),
            ('fwrite(buf,4,n,tap)!=n || fwrite(pos,4,n,tap)!=n','fwrite(interleaved,8,n,tap)!=n')],
        'game/pc_main.c': [
            ('skip_window ? pc_input_ok_held() :',''),
            ('skip_window ? pc_input_ok_bits() :',''),
            ('skip_prompt_up = up;', 'fprintf(stderr,"PROMPT %u %d\\n",pc_hooks_frames_completed()+1,up); skip_prompt_up = up;'),
            ('pc_render_scale_pass(ev->pass);',r'''extern MojiSlot Moji_work[];
    static int voice;
    extern void control_mark(void);
    if(ev->pass==1 || ev->pass==21600) {
        int restore=ev->pass==21600;
        PcOptionId ids[]={PC_OPT_SCHEME,PC_OPT_RUN_AND_SHOOT,PC_OPT_FAST_LOADING,PC_OPT_MASH_TEXT,PC_OPT_LONG_DROPS,PC_OPT_SKIP_CUTSCENES};
        for(unsigned i=0;i<6;i++) pc_option_set_running(ids[i],restore ? pc_option_stored(ids[i]) : 0);
    }
    if(ev->pass==atoi(getenv("POINT")) || ev->pass==atoi(getenv("BACK"))) control_mark();
    int now=0;
    for(int j=0;j<5;j++) now |= (Moji_work[j].flags & 0x80040000u)==0x80040000u;
    if(now!=voice){fprintf(stderr,"VOICE %u %d %u\n",ev->pass,now,pc_clock_vblanks()); voice=now;}
    pc_render_scale_pass(ev->pass);''')]
    }.items():
        path=Path('src/pc')/name
        s=path.read_text()
        if old and name=='sdl/audio.c':
            assert 'if (on && !out->muted' in s
            s=s.replace('if (on && !out->muted','if (0 && on && !out->muted')
        for a,c in changes:
            assert s.count(a)==1,a
            s=s.replace(a,c)
        dest=b/path.name
        if name=='sdl/audio.c':
            unit=path.read_text()
            if old: unit=unit.replace('if (on && !out->muted','if (0 && on && !out->muted')
            dest.write_text(unit.replace('#include "../','#include "../../src/pc/').replace('#include "audio.h"','#include "../../src/pc/sdl/audio.h"'))
            (b/'test.ninja').write_text(ninja.replace(' '+str(path)+'\n',' '+str(dest)+'\n').replace(' '+str(path)+' |',' '+str(dest)+' |'))
            subprocess.run(['ninja','-f',b/'test.ninja','-j4',b/'pc_selftest'],check=True)
            p=subprocess.run([b/'pc_selftest'],capture_output=True,text=True)
            print('SELFTEST',old,p.returncode,(p.stderr+p.stdout)[-900:])
            assert ('stale == 0' in p.stderr+p.stdout and p.returncode!=0) if old else p.returncode==0
        dest.write_text(s.replace('#include "../','#include "../../src/pc/').replace('#include "audio.h"','#include "../../src/pc/sdl/audio.h"'))
        assert str(path) in ninja
        ninja=ninja.replace(' '+str(path)+'\n',' '+str(dest)+'\n').replace(' '+str(path)+' |',' '+str(dest)+' |')
        assert ' '+str(dest) in ninja
    (b/'tap.ninja').write_text(ninja.replace('cflags = -m64', 'cflags = -iquote src/pc/game -m64'))
    subprocess.run(['ninja','-f',b/'tap.ninja','-j4',b/'pc_game'],check=True)

def peaks(x):
    return np.abs(np.diff(x.astype(np.int32),axis=0)).max(axis=1)

def repeated(x):
    # Compare the entire stereo waveform against itself at one-block lags.
    for n in (128,256,512,735,1024,2048,4096):
        same=(x[n:]==x[:-n]).all(axis=1)
        ends=np.flatnonzero(np.diff(np.r_[False,same,False]))
        for i,j in ends.reshape(-1,2):
            if j-i>=n and np.ptp(x[i:j].astype(int))>64:
                return (int(i),n)
    return None

def measure(x,k):
    d=peaks(x)
    a=max(0,k-256)
    peak=int(d[a:k+256].max())
    side=int(max(d[max(0,k-4410):a].max(initial=0),d[k+256:k+4410].max(initial=0)))
    sig=np.flatnonzero(x.any(axis=1))
    i=sig.searchsorted(k)
    return peak,side,int((sig[i] if i<len(sig) else len(x))-(sig[i-1] if i else -1)-1)

def run(args):
    label,start,length,off=args
    folder=(b/label).resolve()
    folder.mkdir(exist_ok=True)
    press=folder/'input.press'
    prefix='pass:235 START,6\npass:374 CROSS,4\npass:395 CROSS,4\n'
    if start and not label.startswith('watch'):
        prefix+=f'pass:{start} START,4\npass:{start+9} CROSS,{length}\n'
    if label.startswith('random'):
        rng=random.Random(357)
        for j in range(750,920,10):
            prefix+=f'pass:{j} {rng.choice(["LEFT","RIGHT","UP","DOWN"])},4\n'
    prefix=''.join(l for l in Path('config/pc_play_kattelox.press').read_text().splitlines(True)
                   if l.startswith('pass:') and int(l.split()[0][5:])<21600)
    if start and not label.startswith('watch'):
        prefix+=f'pass:{start} START,4\npass:{start+9} CROSS,{length}\n'
    press.write_text(prefix)
    end=560 if label=='held' else 3900 if length>=100 and off!='skip_cutscenes' else max(1080,start+330)
    if label.startswith('watch'): end=3900
    end=26500
    cmd=[b/'pc_game','--play','--no-launcher','--chd','disks/us/MEGAMAN_LEGENDS.chd','--dump-shown','--trace-state','--frames',str(end),'--press-file',press,'--audio-wav',str(b/(label+'.wav'))]
    if off: cmd+=['--option','game.'+off+'=off']
    if label.startswith('random'): cmd+=['--option','game.fast_loading=off','--option','game.skip_cutscenes=off']
    t=time.monotonic()
    extra={'held':{'HOLD':'1'},'random':{'STORE':'1'},'randomTwin':{'REPLAY':'1'},'watch':{'WATCH':'1'}}.get(label,{})
    p=subprocess.run(cmd,env=dict(os.environ,POINT=str(start+99),BACK=str(backpass),SDL_VIDEO_DRIVER='dummy',SDL_AUDIO_DRIVER='dummy',SDL_RENDER_DRIVER='software',XDG_CONFIG_HOME=str(folder),XDG_DATA_HOME=str(folder),TAP=str(folder/'raw'),**extra),capture_output=True,text=True,timeout=650)
    log=p.stdout+p.stderr
    print(label,round(time.monotonic()-t,2),p.returncode,flush=True)
    if p.returncode or 'TOTAL ' not in log:
        raise RuntimeError(log[-1400:])
    for l in log.splitlines():
        if label=='watch' and l.startswith('EDGE C') and 750<=int(l.split()[3])<=2100 and int(l.split()[3])!=1019: continue
        if l.startswith(('TEXT','EDGE','VOICE','PROMPT','TOTAL','pc_game: audio','pc_game: skip','pc_game: stage visit','pc_game: seq 0/0','pc_game: fast wait')):
            print(label,l)
    z=np.fromfile(folder/'raw','<u4').reshape(-1,2)
    x=z[:,0].copy().view('<i2').reshape(-1,2)
    pos=z[:,1].astype(int)
    assert len(z)==int(log.split('TOTAL ')[1].split()[0]) and len(x)>44100
    assert bool(x.any())==(label!='held')
    stops=np.flatnonzero(np.diff(np.r_[False,pos==0,False])).reshape(-1,2)
    print(label,'empty',[(int(i),int(j-i),int(np.abs(x[max(0,i-256):j+256].astype(int)).max())) for i,j in stops])
    if label=='randomTwin':
        ref=np.fromfile(b/'random/raw','<u4').reshape(-1,2)[:,0]
        rep=np.fromfile(b/'replayed','<u4')
        assert len(ref)<=len(rep)<len(ref)+128
        bad=np.flatnonzero(ref!=rep[:len(ref)])
        print('device twin',len(ref),'first difference',bad[:1])
        assert not len(bad)
    print(label,'repeat',repeated(x),'backward',int((np.diff(pos[pos>0])<0).sum()))
    if label=='held':
        assert any((b/'held.wav').read_bytes()[44:])
        print('held silent with nonzero source')
        return
    voiced=[]
    for l in log.splitlines():
        if not l.startswith(('EDGE M','EDGE U','EDGE C')): continue
        on,pa,s,h,tail,*_=map(int,l.split()[2:])
        if pa<22000: continue
        if label=='watch' and l.startswith('EDGE C') and 750<=pa<=2100:
            # Prefer an active voiced text window, otherwise a sustained
            # pitched, central XA signal above its stereo accompaniment.
            w=x[s-8820:s].astype(float)
            scores=[]
            for part in np.array_split(w,6):
                v=part.mean(axis=1)
                ac=np.correlate(v,v,'full')[len(v)-1:]
                scores.append(ac[120:480].max()/max(ac[0],1))
            voiced.append((int(l.split()[-2]),min(scores)*w.mean(axis=1).std()/(500+(w[:,0]-w[:,1]).std()/2),pa))
            if pa!=1019: continue
        advance=np.flatnonzero(pos>=h+3)
        if not len(advance): raise RuntimeError('missing drain')
        k=int(advance[0])
        if l.startswith('EDGE M'):
            if on:
                # Periodicity and stereo separation of the outgoing XA mix.
                w=x[s-4410:s].astype(float)
                for part in np.array_split(w,3):
                    v=part.mean(axis=1)
                    ac=np.correlate(v,v,'full')[len(v)-1:]
                    lag=int(ac[110:550].argmax()+110)
                    print(label,'pitch Hz/correlation/center rms/side rms',round(44100/lag),round(ac[lag]/max(ac[0],1),3),round(v.std()),round((part[:,0]-part[:,1]).std()/2))
            pause=np.flatnonzero(pos[max(0,s-4096):k]==0)+max(0,s-4096)
            back=np.flatnonzero(pos[:k]==0)
            a=int(back[-1]+1) if len(back) else 0
            if k-a<16384:
                stop=int(np.flatnonzero(pos[:a]>0)[-1])+1
                print(label,'stall',stop,a,'edges',measure(x,stop),measure(x,a),'stale frames/peak',k-a,int(np.abs(x[a:k].astype(int)).max(initial=0)),'splice',peaks(x[k-5:k+6]).tolist())
        print(label,'at',pa,'edge',k,'delay',k-s,'peak/side/zero',measure(x,k),'next',measure(x,k+256),'gap',int((pos[s:k]==0).sum()),flush=True)
    if label=='normal':
        i=int(np.abs(x[44100:-44100].astype(int)).max(axis=1).argmax())+44100
        y=x.copy()
        y[i+1:i+513]=0
        m=measure(y,i)
        dup=repeated(np.insert(x,i,x[i:i+1024],axis=0))
        print('PLANT',i,m,dup)
        assert m[0]>m[1] and dup
    if voiced:
        print('candidate',max(voiced))
        return max(voiced)[2]
    return log

if __name__=='__main__':
    build()
    backpass=0
    log=run(('watch',0,0,'skip_cutscenes'))
    import re
    spans=[]
    left=None
    for pa,on in re.findall(r'^VOICE (\d+) ([01]) ',log,re.M):
        if on=='1':
            left=int(pa)
        elif left and left>=22400:
            spans.append((int(pa)-left,left))
    print('flagged',spans)
    length,left=max(spans)
    point=left+min(length//2,60)
    log=run(('skip',point-99,110,''))
    edges=re.findall(r'^EDGE M (\d+) (\d+) .*? (\d+) \d+$',log,re.M)
    print('requested',point,'observed',edges)
    assert len(edges)==2 and edges[0][2]=='1'
    backpass=int(edges[1][1])
    with ThreadPoolExecutor(2) as pool:
        rows=list(pool.map(run,[('watchOff',point-99,110,'skip_cutscenes'),('sameOff',point-99,110,'skip_cutscenes')]))
    assert all('EDGE M' not in row for row in rows)
