"""Synthetic scene tables and replay endpoints only."""
import json
import sys
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from pc import scene_census as census, scene_compare as probe


def test_dispatch_and_skip():
    table = 'dlabel modes\n /* A 80000000 34121080 */ .word child\nenddlabel modes'
    assert list(census.words(table)) == [('modes', 0x80000000, [0x80101234])]
    text = """void scene(void) {
    /* if (Scene_check_skip_request()) { fake(); } */
    if (Scene_check_skip_request() && ready) {
        if (n) { Sce_flag_set(42); }
        h->f04 = 7;
    }
    Stage_request_entry = 5;
}"""
    (name, line, body), = census.functions(census.clean(text))
    assert name == 'scene'
    gate, = census.skips(body, line)
    assert 'L3' in gate and 'ready' in gate and 'Sce_flag_set(42)' in gate
    assert 'f04 = 7' in gate and 'entry' not in gate
    assert 'Stage_request_entry = 5' in census.effects(body)
    assert census.effects('if (Game_zenny != 0) {}') == 'UNKNOWN'


def test_a_trial_starts_from_the_card_its_entry_started_from(tmp_path):
    entries = {'first': {'card': {'generate': True}}, 'second': {'start': 'first', 'card': {'files': 2}},
               'third': {'start': 'second', 'card': {'files': 3}}, 'walk': {'start': 'first'},
               'chained': {'start': 'first', 'card': {'generate': True, 'chain': 'copy'}},
               'slot2': {'start': 'first', 'card': {'generate': True}}, 'after': {'start': 'second'}}
    first = tmp_path / 'release-run-1-first.mcd'
    want = {'first': None, 'second': tmp_path / 'release-run-1-second.mcd', 'third': tmp_path / 'release-run-1-third.mcd', 'walk': first,
            'chained': first, 'slot2': ('slot2', first), 'after': tmp_path / 'release-run-1-second-2.0.mcd'}
    assert {n: probe.start_card(dict(e, id=n), entries, tmp_path, 'run-1') for n, e in entries.items()} == want


def endpoint(frame=10):
    return f'\nLOAD 1\nREQUEST 2\nRESULT 3 0\nend pass={frame} ' + ' '.join(k + '=1' for k in sorted(probe.REQUIRED))


def test_findings():
    watch = endpoint()
    assert probe.evaluate(watch, endpoint(9), 'a').startswith('PASS approved pass')
    for other in (watch, endpoint(11), watch.replace('LOAD 1', 'LOAD 0'),
                  endpoint(9).replace('RESULT 3', 'RESULT 0')):
        assert probe.evaluate(watch, other, 'a') == 'UNKNOWN native skip had no effect'
    for field in ('flags', 'save', 'x', 'request', 'zenny_check'):
        assert probe.compare(watch, watch.replace(field + '=1', field + '=2')).startswith('finding')
    for missing in ('LOAD 1', 'items=1', 'end pass', 'RESULT 3'):
        assert probe.evaluate(watch, endpoint(9).replace(missing, ''), 'a').startswith('UNKNOWN')
    assert 'gate' in probe.evaluate(watch, watch.replace('REQUEST 2', 'REQUEST 0'), 'a')
    assert 'held' in probe.evaluate(watch, watch, 'b')


def test_pacing():
    assert probe.compare(endpoint(), endpoint(), True).startswith('UNKNOWN')
    full = endpoint() + ''.join(f' page{i}=0' for i in range(512))
    assert probe.compare(full, full, True).startswith('PASS')
    for k in ('page511', 'pass'):
        assert probe.compare(full, full.replace(k + '=', k + '=2'), True).startswith('finding')


def test_decisions():
    assert 'not run' in census.disposition(None)
    row = dict(choice=False, a='PASS approved pass', b='not run')
    assert census.disposition(row).startswith('UNKNOWN')
    row['gate'] = [2, 3]
    assert census.disposition(row).startswith("game's own path")
    noop = dict(row, a='PASS approved -', b='PASS approved pass')
    assert census.disposition(noop).startswith('UNKNOWN · A UNKNOWN native skip had no effect')
    assert census.disposition(noop, paced=True).startswith('run fast')
    row['choice'] = True
    assert census.disposition(row).startswith('UNKNOWN')
    row.update(choice=False, a='finding flags', b='PASS approved pass')
    assert census.disposition(row).startswith('UNKNOWN')
    assert census.disposition(row, paced=True).startswith('run fast')


def test_the_census_reads_its_own_run(tmp_path, monkeypatch):
    """Another run makes a folder in the same tree meanwhile: the scenes still come from this run's."""
    base = tmp_path / 'build/pc/release-check'

    def run_local(doc, options, made):
        for name, stage in (('run-other', 5), ('run-own', 0)):
            (base / name).mkdir(parents=True)
            (base / name / 'first.log').write_text(f'VISIT 20 {stage} 1\n')
            (base / name / 'results.json').write_text(json.dumps({'summary': name, 'results': [{'id': 'first', 'pass': True}]}))
        made.append(base / 'run-own')
        return 0
    scripts = []

    def trial(program, script, *_):
        scripts.append(script)
        return ''
    monkeypatch.setattr(probe, 'ROOT', tmp_path)
    monkeypatch.setattr(probe, 'link', lambda: None)
    monkeypatch.setattr(probe, 'trial', trial)
    monkeypatch.setattr(probe.release, 'load', lambda **_: ({'milestones': [{'id': 'first', 'start': 'new_game'}]}, []))
    monkeypatch.setattr(probe.release, 'run_local', run_local)
    out = tmp_path / 'visits.json'
    assert probe.run(SimpleNamespace(jobs=1, timeout=1, pacing_only=False, pacing=None, output=out)) == 0
    told = json.loads(out.read_text())
    assert told['summary'] == 'run-own' and list(told['scenes']) == ['00/01']
    assert set(scripts) == {base / 'run-own/first.press'}
