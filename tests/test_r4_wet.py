"""Wet diagnostics: omitted EON voices, history indices, and native state replay."""
from array import array
from pathlib import Path
import shutil
import struct
import subprocess
import sys

import pytest

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools/pc'))
import r4_wet as wet


def test_eon_input_uses_selected_post_volume_voices_before_clamping():
    voices=array('i',[0]*192)
    voices[2:4]=array('i',[30000,-20000])
    voices[94:96]=array('i',[4000,-15000])
    assert wet.eon_input(voices,0,(1<<23)|1)==(34000,-35000)
    assert wet.eon_input(voices,0,1)==(30000,-20000)
    assert wet.eon_input(voices,1,0xffffff)==(0,0)


def test_reference_history_indices_and_frame_count_fail_closed(tmp_path):
    path=tmp_path/'wet'
    path.write_bytes(bytes(3090*24))
    state=Path(str(path)+'.state')
    state.write_bytes(struct.pack('<I',0)+bytes(8000)+struct.pack('<I',3087)+bytes(8000))
    wet.validate_redux(path,3090)
    state.write_bytes(state.read_bytes()[:-1])
    with pytest.raises(ValueError,match='history count'):
        wet.validate_redux(path,3090)
    state.write_bytes(struct.pack('<I',1)+bytes(8000)+struct.pack('<I',3087)+bytes(8000))
    with pytest.raises(ValueError,match='sample indices'):
        wet.validate_redux(path,3090)
    with pytest.raises(ValueError,match='register count'):
        wet.validate_redux(path,3091)


def test_native_state_header_and_payload_must_be_complete(tmp_path):
    path=tmp_path/'state'
    path.write_bytes(struct.pack('<QI',0,4)+b'abcd'+bytes(0x80000))
    assert wet.native_states(path)==[(0,b'abcd',bytes(0x80000))]
    path.write_bytes(path.read_bytes()[:-1])
    with pytest.raises(ValueError,match='truncated'):
        wet.native_states(path)
    path.write_bytes(b'x')
    with pytest.raises(ValueError,match='header'):
        wet.native_states(path)


def test_actual_native_state_roundtrip_replays_exactly_and_history_matters(tmp_path):
    cc=shutil.which('cc')
    if not cc:
        pytest.skip('C compiler unavailable')
    state=tmp_path/'state'
    source=wet.instrument_reverb((ROOT/'src/pc/spu/reverb.c').read_text(),0,1,state)
    source+=r'''
int main(void) {
    PcSpuReverb cfg={2,0x3fff,0x3fff,1,1};
    pc_spu_reverb_set(&cfg);
    for(u32 a=rv.base;a<PC_SPU_RAM_SIZE;a+=2) pc_spu_ram_set16(a,1234);
    int32_t out[2];
    for(int i=0;i<100;i++) pc_spu_reverb_frame(2000,-3000,out);
    probe_reverb_snapshot(0);
    for(int i=0;i<200;i++) { pc_spu_reverb_frame(i*10,-i*20,out); if(fwrite(out,4,2,stdout)!=2)return 2; }
    return 0;
}
'''
    flags=[cc,'-std=gnu17','-O2','-DVERSION_PC','-DNON_MATCHING','-fwrapv','-funsigned-char',
           '-I'+str(ROOT/'include'),'-I'+str(ROOT/'src/pc/runtime'),'-I'+str(ROOT/'src/pc/spu')]
    capture=tmp_path/'capture.c';capture.write_text(source)
    ram=str(ROOT/'src/pc/spu/spu_ram.c')
    subprocess.run(flags+[str(capture),ram,'-o',str(tmp_path/'capture')],check=True,capture_output=True)
    expected=subprocess.check_output([tmp_path/'capture'])
    replay=tmp_path/'replay.c';replay.write_text(wet.REPLAY)
    subprocess.run(flags+[str(replay),ram,'-o',str(tmp_path/'replay')],check=True,capture_output=True)
    inputs=tmp_path/'input';inputs.write_bytes(b''.join(struct.pack('<ii',i*10,-i*20) for i in range(200)))
    outputs=[]
    for mode in (0,1):
        output=tmp_path/f'output{mode}'
        subprocess.run([tmp_path/'replay',state,inputs,output,'0',str(mode)],check=True)
        outputs.append(output.read_bytes())
    assert outputs[0]==expected
    assert outputs[1]!=expected
