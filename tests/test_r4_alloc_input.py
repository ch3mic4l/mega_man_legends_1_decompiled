"""Invented allocator controls; no game material."""
import os
from pathlib import Path
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools/pc'))
import r4_alloc_input as alloc
from redux_libsnd import SetupError


def test_capture_requires_complete_ordered_candidates():
    text = 'alloc-request: id=1 frame=2 priority=0\n'
    text += ''.join(f'alloc-candidate: id=1 frame=2 voice={v} state=0\n' for v in range(15))
    text += 'alloc-result: id=1 frame=2 voice=6\n'
    alloc.validate_redux(text)
    for bad in ('', text.replace('voice=7 state=0\n', 'voice=6 state=0\n'),
                text.replace('alloc-result: id=1', 'alloc-result: id=2'), text+text):
        with pytest.raises(SetupError):
            alloc.validate_redux(bad)


def test_changed_or_duplicate_anchor_refused():
    for text in ('invented', alloc.ANCHOR*2):
        with pytest.raises(ValueError, match='anchor changed'):
            alloc.instrument(text)


def test_compiled_candidate_hook_observes_without_mutation(tmp_path):
    stub = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { unsigned envx; int phase, endx; } PcSpuVoiceState;
typedef struct { unsigned priority; } Tone;
typedef struct { int active; Tone tone; unsigned serial,on_tick,off_tick; int note; } Note;
static Note notes[3]={{1,{2},3,9,4,60},{0,{1},4,8,9,61},{0,{0},5,7,8,62}};
static unsigned held=2, seq_on=1, seq_off=4, sound_tick=9;
static int hist_enabled(void) { return getenv("TRACE")!=NULL; }
static unsigned pc_clock_vblanks(void) { return 13100; }
static void hist_prefix(const char *kind) { fprintf(stderr,"%s ",kind); }
static unsigned pc_snd_spu_pending(void) { return 4; }
static PcSpuVoiceState pc_spu_voice_state(int c) { return (PcSpuVoiceState){100+c,4,1}; }
int main(void) {
  Note before[3]; memcpy(before,notes,sizeof notes);
  struct { struct { unsigned program; } channel[1]; } track={{{7}}}, *t=&track;
  int ch=0,i=1,key=62,limit=3; Tone tone={0};
'''
    src, exe = tmp_path/'control.c', tmp_path/'control'
    src.write_text(stub+alloc.HOOK+r'''
  if (memcmp(before,notes,sizeof notes) || held!=2 || seq_on!=1 || seq_off!=4 || sound_tick!=9) return 1;
  puts("unchanged"); return 0;
}
''')
    subprocess.run(['cc','-std=c17','-Wall','-Wextra','-Werror',str(src),'-o',str(exe)],check=True)
    env=dict(os.environ);env.pop('TRACE',None)
    off=subprocess.run([str(exe)],env=env,capture_output=True,text=True,check=True)
    on=subprocess.run([str(exe)],env=dict(env,TRACE='1'),capture_output=True,text=True,check=True)
    assert off.stdout==on.stdout=='unchanged\n' and off.stderr==''
    assert 'voice=1 active=0 held=1 pending=0 on=0 off=0 priority=1 env=101 phase=4 endx=1 serial=4 on_tick=8 off_tick=9 same_tick=0 note=61' in on.stderr
    assert 'voice=0 active=1 held=0 pending=0 on=1 off=0 priority=2 env=100' in on.stderr
    assert 'voice=2 active=0 held=0 pending=1 on=0 off=1' in on.stderr


def test_runner_opt_in_and_missing_evidence_fail_closed(tmp_path, monkeypatch):
    import r4_play as play
    from types import SimpleNamespace
    for name in ('build/pc/r4-state/pre-jingle.state', 'build/us/MML.cue',
                 'bin/pcsx-redux/Scph7001.bin', 'redux/r4_play.lua', 'bin/redux'):
        p=tmp_path/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text('invented')
    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(play,'ROOT',tmp_path)
    monkeypatch.setattr(play.libsnd,'BUILD',tmp_path/'build')
    monkeypatch.setattr(play.libsnd,'REDUX',tmp_path/'bin/redux')
    text='r4-play: jingle-key frame=320\nr4-play: PASS frames=1200 game_seconds=20.000\n'
    def run(cmd,cwd,env,**kw):
        assert '-debugger' in cmd and '-interpreter' in cmd
        assert env['MML_R4_ALLOC_SCRIPT']==str(tmp_path/'redux/r4_alloc_input.lua')
        assert env['MML_R4_XA_MARKERS']=='0'
        kw['log'].write_text(text)
        return SimpleNamespace(returncode=0,timed_out=False,exception=None,seconds=1,bios='synthetic')
    monkeypatch.setattr(play.smoke,'run_group',run)
    assert play.main(['--alloc-input','--headless'])==2
    text+='alloc-request: id=1 frame=2 priority=0\n'
    text+=''.join(f'alloc-candidate: id=1 frame=2 voice={v} state=0\n' for v in range(15))
    text+='alloc-result: id=1 frame=2 voice=6\n'
    assert play.main(['--alloc-input','--headless'])==0
