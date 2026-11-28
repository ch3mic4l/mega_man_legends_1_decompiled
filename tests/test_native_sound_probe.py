"""Fail-closed instrumentation anchors and compiled original-mixer capture."""
import importlib.util
from pathlib import Path
import shutil
import struct
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('native_sound_probe', ROOT / 'tools/pc/native_sound_probe.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)


def test_anchor_drift_fails_closed(tmp_path):
    with pytest.raises(p.SetupError, match='anchor changed'):
        p.instrument('static void render_frame(int16_t *out) {}',0,1,tmp_path/'parts')


@pytest.mark.parametrize('voices,wet', [(False,False),(True,False),(True,True)])
def test_actual_mix_capture_known_dry_wet_cd_and_main_gain(tmp_path, voices,wet):
    cc = shutil.which('cc')
    if not cc:
        pytest.skip('C compiler unavailable')
    source = (ROOT/'src/pc/spu/mix.c').read_text()
    # Compile the actual render_frame and its inserted probe against small sound doubles.
    # This exercises the instrumentation's placement in the current mixer, including CD subtraction.
    begin = source.index('static void render_frame(int16_t *out) {')
    end = source.index('\n}\n',begin)+3
    source = p.instrument(source,0,1,tmp_path/'parts', tmp_path/'voices' if voices else None,
                          tmp_path/'wet' if wet else None)
    begin = source.index('#define PROBE_START')
    end = source.index('\n}\n',source.index('static void render_frame(int16_t *out) {'))+3
    stub = r'''
#include <stdint.h>
typedef int32_t s32; typedef uint32_t u32;
#define PC_SPU_VOICES 2
typedef struct {u32 start,pitch,adsr1,adsr2,vol_l,vol_r;} PcSpuVoice;
struct Vol {int level;};
static struct {int cd_count,cd_head; int16_t cd_fifo[2][2],cd_vol[2]; struct Vol voice[2][2],main[2];} mix;
#define PC_SPU_CD_FIFO_FRAMES 2
static int clamp16(int x){return x < -32768 ? -32768 : x > 32767 ? 32767 : x;}
static int scale(int x,int g){int64_t p=(int64_t)x*g; return p>=0 ? p/32768 : -((-p+32767)/32768);}
static void vol_tick(struct Vol *v) {(void)v;}
static u32 pc_spu_voice_latch_sends(void) {return 1;}   /* voice 0 sends (the key-on latch, m7-r4latch1) */
static struct {s32 parts[2][2]; s32 wet[2];} *mix_inject;   /* the replay hook (m7-r4latch1fix): off */
static int pc_spu_reverb_active(void){return 1;}
static void pc_spu_reverb_frame(int l,int r,s32 *wet){wet[0]=l/2;wet[1]=r/2;}
static s32 pc_spu_voice_step(int v,int16_t *o){o[0]=o[1]=v?1000:2000; return 32768;}
static void pc_spu_voice_regs(int v,PcSpuVoice *p){(void)v;*p=(PcSpuVoice){0};}
void __real_pc_spu_key_on(u32 mask){(void)mask;}
void __real_pc_spu_key_off(u32 mask){(void)mask;}
void probe_reverb_snapshot(uint64_t sample){if(sample) __builtin_trap();}
'''
    driver = r'''
int main(void){
 int16_t out[2]; mix.cd_count=1; mix.cd_fifo[0][0]=200;mix.cd_fifo[0][1]=-400;
 for(int c=0;c<2;c++){mix.cd_vol[c]=16384;mix.main[c].level=16384;
  for(int v=0;v<2;v++)mix.voice[v][c].level=32768;}
 render_frame(out);return out[0]!=2050 || out[1]!=1900;
}
'''
    cfile,binary = tmp_path/'probe.c',tmp_path/'probe'
    if voices:
        driver = driver.replace('render_frame(out);', '__wrap_pc_spu_key_off(2);render_frame(out);')
    cfile.write_text(stub+source[begin:end]+driver)
    subprocess.run([cc,'-std=gnu17','-Wall','-Werror',str(cfile),'-o',str(binary)],check=True,capture_output=True,text=True)
    result = subprocess.run([binary],capture_output=True,text=True)
    assert result.returncode == 0, result.stderr
    assert struct.unpack('<8i',(tmp_path/'parts').read_bytes()) == (3000,1000,100,16384,3000,1000,-200,16384)
    assert 'sound-probe: complete samples=1' in result.stderr
    if voices:
        assert struct.unpack('<8i', (tmp_path/'voices').read_bytes()) == (32768,2000,2000,2000,32768,1000,1000,1000)
        assert 'native-off: sample=0 voice=1' in result.stderr
    else:
        assert not (tmp_path/'voices').exists()
    if wet:
        assert struct.unpack('<5i',(tmp_path/'wet').read_bytes()) == (1,2000,2000,1000,1000)
