"""Installed-overlay trace folding and stage-coverage provenance."""
import json
from pathlib import Path
import sys

import pytest
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc'))
import release_check as rc
import stagecover as sc


def test_stage_trace_ignores_queued_window_and_tracks_areas():
    visits = rc.stage_visits('\n'.join([
        'pc_game: stage visit pass=5 stage=15 win=25 area=0 play=1 input=1',
        'pc_game: stage visit pass=7 stage=15 win=34 area=0 play=0 input=0',
        'pc_game: stage visit pass=9 stage=15 win=34 area=0 play=1 input=0',
        'pc_game: stage visit pass=12 stage=15 win=34 area=0 play=1 input=1',
        'pc_game: stage visit pass=15 stage=15 win=34 area=1 play=1 input=1',
        'pc_game: stage visit pass=19 stage=15 win=34 area=0 play=1 input=1',
    ]))
    assert visits == [dict(stage=15, area=0, load=7, live=9, input=12),
                      dict(stage=15, area=1, load=15, live=15, input=15)]


def test_cli_defaults_to_current_manifest_chain_tip(tmp_path, capsys):
    tip = 'seg_lake_earned_mb_maingate_through'
    entries = yaml.safe_load((rc.ROOT / rc.CONFIG).read_text())['milestones']
    evidence = tmp_path / 'results.json'
    evidence.write_text(json.dumps({'results': [
        {'id': entry['id'], 'stage_trace': True, 'pass': True,
         'stage_visits': [dict(stage=27, area=1, load=4, input=5)] if entry['id'] == tip else []}
        for entry in entries
    ]}))

    assert sc.main([str(evidence)]) == 0
    assert f'| 27 | Earned chain | 5 / `{tip}` (area 1) | 1 |' in capsys.readouterr().out


def test_cli_rejects_unknown_chain_tip(tmp_path, capsys):
    manifest = tmp_path / 'manifest.yaml'
    manifest.write_text('milestones: [{id: earned}]\n')
    evidence = tmp_path / 'results.json'
    evidence.write_text('''{"results": [{"id": "earned", "pass": true, "stage_trace": true, "stage_visits": []}]}''')

    with pytest.raises(SystemExit) as exc:
        sc.main([str(evidence), '--manifest', str(manifest), '--chain-tip', 'missing-tip'])
    assert exc.value.code == 1
    out, err = capsys.readouterr()
    assert not out
    assert err == 'stagecover: chain tip missing-tip is not in the manifest\n'


def test_census_preserves_provenance_and_checks_table(tmp_path):
    entries = [
        dict(id='earned'),
        dict(id='survey', milestone=15, card=dict(stage=15)),
        dict(id='sweep-continue', start='survey'),
        dict(id='spawn', card=dict(stage=15, entry=0, pos=[1, -1, 3, 0])),
        dict(id='spawn-continue', start='spawn'),
        dict(id='gear', card=dict(equipment='some-set')),
        dict(id='gear-continue', start='gear'),
    ]
    visits = [
        [dict(stage=1, area=0, load=2, input=3), dict(stage=0, area=0, load=4, input=5)],
        [],
        [dict(stage=15, area=5, load=6, input=10), dict(stage=16, area=2, load=8, input=11)],
        [],
        [dict(stage=15, area=0, load=15, input=22)],
        [],
        [dict(stage=15, area=2, load=20, input=25)],
    ]
    result = {'results': [dict(id=e['id'], stage_trace=True, stage_visits=v, **{'pass': True})
                          for e, v in zip(entries, visits)]}
    seen = sc.census(entries, result, 'earned')
    assert seen[0] == {'Earned chain': [(5, 'earned', 0)]}
    assert seen[1] == {'Scene': [(2, 'earned', 0)]}
    assert seen[15] == {'Sweep load only': [(6, 'sweep-continue', 5)],
                        'Relocated-card play': [(22, 'spawn-continue', 0)],
                        'Inherited forge': [(25, 'gear-continue', 2)]}
    assert not seen[16]

    doc, manifest, evidence = [tmp_path / name for name in ('table.md', 'manifest.yaml', 'results.json')]
    doc.write_text(sc.markdown(seen) + '\n')
    manifest.write_text(yaml.safe_dump({'milestones': entries}))
    evidence.write_text(json.dumps(result))
    args = [str(evidence), '--manifest', str(manifest), '--chain-tip', 'earned', '--check', str(doc)]
    assert sc.main(args) == 0
    doc.write_text(doc.read_text().replace('22 /', '23 /'))
    with pytest.raises(SystemExit, match='1'):
        sc.main(args)
    result['results'][0]['stage_trace'] = False
    with pytest.raises(ValueError, match='passing stage trace'):
        sc.census(entries, result, 'earned')
