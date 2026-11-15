"""Synthetic checks for the native-PC Lake observation summary."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc'))
import lake_damage as ld


def hit(p, a, b, hp=100, pause=0):
    return dict(event='boat_hit', p=p, boat=[hp, 2048], pause=pause,
                rec=dict(hitwords=[hex(a), '0x0', hex(b), '0x0']))


def test_boat_uses_larger_flagged_word_and_ignores_pause_and_dead_boat():
    rows = [hit(1, 0x04000004, 0x1000000a), hit(2, 0x0a, 0x04000004),
            hit(3, 0x04000030, 0, pause=1), hit(4, 0x04000030, 0, hp=0),
            hit(5, 0x04000030, 0)]
    result = ld.summarize(rows, 1, 4)
    assert result['boat_damage_counts'] == {4: 1, 10: 1}
    assert result['boat_nominal_damage'] == 14


def test_part_hits_count_accepted_damage_before_clamping():
    rows = [dict(event='part_hit', p=8, parts=[dict(hp=5, hit='0x08000020'),
                    dict(hp=0, hit='0x08000020'), dict(hp=20, hit='0x20')]),
            dict(event='state', p=8, boat=[100, 2048], parts=[5, 0]),
            dict(event='state', p=9, boat=[90, 2048], parts=[0, 0])]
    result = ld.summarize(rows, 8, 9)
    assert result['part_damage_counts'] == {32: 1}
    assert result['part_nominal_damage'] == 32
    assert result['first']['parts'] == [5, 0]
    assert result['last']['parts'] == [0, 0]
    assert result['boat_hp_lost'] == 10
    assert result['part_hp_lost'] == [5, 0]
    assert ld.summarize(rows, 10, 11)['first'] is None


def test_generated_gdb_observer_is_valid_python():
    script = ld.GDB_SCRIPT.replace('OUT', repr('build/pc/lake-damage/test')).replace('START_PASS', '1').replace('END_PASS', '2').replace('SOURCE_TRACE', 'True')
    compile(script, 'generated-native-pc-observer', 'exec')
