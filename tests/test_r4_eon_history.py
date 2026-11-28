"""Invented controls for the scratch recorder; no game material."""
import importlib.util
import os
from pathlib import Path
import subprocess

import pytest

SPEC = importlib.util.spec_from_file_location('history', Path(__file__).resolve().parents[1]/'tools/pc/r4_eon_history.py')
history = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(history)


def test_instrument_fails_closed():
    with pytest.raises(ValueError, match='anchor changed'):
        history.instrument('invented source')
    source = '#define ACCESS_MAX 2\n    seq_off = seq_on = 0;\n        seq_key_on(1u << v, (tone.mode & 4) != 0);'
    result = history.instrument(source)
    assert 'hist_prefix("note")' in result and 'hist_prefix("flush")' in result
    assert result.count('seq_key_on(1u << v, (tone.mode & 4) != 0);') == 1
    with pytest.raises(ValueError):
        history.instrument(source+source)


def test_native_record_clock_required():
    assert history.native_records('hist-kon: sample=7 vblank=3 tick=2 mask=4 eon=1')[0][1]['mask'] == 4
    for bad in ('nothing', 'hist-bad', 'hist-store: sample=2 reg=198 value=4'):
        with pytest.raises(ValueError):
            history.native_records(bad)


def test_compiled_recorder_is_observational(tmp_path):
    # Compile the actual helper against a deliberately tiny invented API.
    for name in ('clock.h', 'sound_clock.h'):
        (tmp_path/name).write_text('')
    stub = r'''
typedef unsigned u32; typedef unsigned short u16;
typedef struct { unsigned start, pitch, adsr1, adsr2, vol_l, vol_r; } PcSpuVoice;
typedef struct { unsigned on_mask; } Rvb;
#define PC_SPU_REG_EON_LO 0x198
#define PC_SPU_REG_EON_HI 0x19a
static unsigned writes, keys, mask;
unsigned long long pc_sound_frames(void) { return 7; }
unsigned pc_clock_vblanks(void) { return 3; }
unsigned pc_snd_seq_now(void) { return 2; }
u16 pc_spu_reverb_reg_read(u32 reg) { (void)reg; return mask; }
Rvb pc_spu_reverb_get(void) { return (Rvb){mask}; }
void pc_spu_voice_regs(int v, PcSpuVoice *p) { *p=(PcSpuVoice){100+v,200,300,400,500,600}; }
void __real_pc_spu_reverb_reg_write(u32 reg, u16 value) { (void)reg; writes++; mask=value; }
void __real_pc_spu_key_on(u32 value) { keys+=value; }
'''
    main = r'''
int main(void) {
    __wrap_pc_spu_reverb_reg_write(PC_SPU_REG_EON_LO, 9);
    __wrap_pc_spu_key_on(4);
    printf("writes=%u keys=%u mask=%u\n",writes,keys,mask);
    return 0;
}
'''
    src, exe = tmp_path/'stub.c', tmp_path/'stub'
    src.write_text(stub+history.HELPER+main)
    subprocess.run(['cc', '-std=c17', '-Wall', '-Wextra', '-Werror', '-I', str(tmp_path), str(src), '-o', str(exe)], check=True)
    env = dict(os.environ)
    env.pop('MML_R4_EON_TRACE', None)
    off = subprocess.run([str(exe)], env=env, capture_output=True, text=True, check=True)
    on = subprocess.run([str(exe)], env=dict(env, MML_R4_EON_TRACE='1'), capture_output=True, text=True, check=True)
    assert off.stdout == on.stdout == 'writes=1 keys=4 mask=9\n'
    assert not off.stderr
    records = history.native_records(on.stderr)
    assert [r[0] for r in records] == ['store', 'kon', 'key']
    assert records[0][1]['old'] == 0 and records[0][1]['value'] == 9
    assert records[2][1]['voice'] == 2 and records[2][1]['start'] == 102
