"""tools/pc/callmap.py on a tiny fixture: two legs, a fake symbol table, one source file (m7-callmap1)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc'))
import callmap  # noqa: E402

NM = """\
0000000000401000 T Moji_draw\t/farm/tree/src/main/moji.c:10
0000000000401100 T func_80040000\t/farm/tree/src/main/game_x.c:20
0000000000401200 t func_80040100\t/farm/tree/src/main/game_x.c:40
0000000000401300 T st09__func_80100330\t/farm/tree/src/ovl/st09/text.c:5
0000000000402000 D some_data
"""
HEADER = 'fn\tcount\tfirst_pass\tlast_pass\tstage\tarea\tgmode\tstep\tscene\tsite_over\tsites\n'
# leg a: Moji_draw calls func_80040000 (site inside Moji_draw), which calls func_80040100
LEG_A = ('# callmap 1 leg=a functions=2 table_full=0 other_thread=0 passes=50\n' + HEADER +
         '401100\t3\t10\t40\t5\t1\t3\t0\t0\t0\t401010:3\n'
         '401200\t3\t10\t40\t5\t1\t3\t0\t0\t0\t401150:3\n')
# leg b: the overlay function calls func_80040000 too, more often
LEG_B = ('# callmap 1 leg=b functions=1 table_full=0 other_thread=0 passes=90\n' + HEADER +
         '401100\t7\t2\t90\t9\t0\t3\t1\t1\t1\t401320:7\n')
SRC = """\
#include "common.h"

void func_80040000(s32 arg0) {
    func_80040100();
}

static void func_80040100(void)
{
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_x", func_80040200);

void func_80040300(void);

s32 Named_thing(void) {
    return 0;
}

void func_80040400(void) {
}
"""


def fixture(tmp_path):
    legs = tmp_path / 'legs'
    legs.mkdir()
    (legs / 'a.callmap.tsv').write_text(LEG_A)
    (legs / 'b.callmap.tsv').write_text(LEG_B)
    (tmp_path / 'nm.txt').write_text(NM)
    (tmp_path / 'm.yaml').write_text('milestones:\n- id: a\n- id: b\n- id: c\n')
    src = tmp_path / 'src/main/game_x.c'
    src.parent.mkdir(parents=True)
    src.write_text(SRC)
    return legs, src


def test_merge_and_evidence(tmp_path, capsys):
    legs, src = fixture(tmp_path)
    out = tmp_path / 't.tsv'
    assert callmap.main(['merge', '--nm', str(tmp_path / 'nm.txt'), '--config', str(tmp_path / 'm.yaml'),
                         '--legs', str(legs), '--out', str(out)]) == 0
    assert 'no table: c' in capsys.readouterr().out
    table = callmap.read_table(out)
    f = table['func_80040000']
    assert f['file'] == 'src/main/game_x.c'
    assert f['count'] == '10' and f['legs'] == ['a', 'b'] and f['nlegs'] == '2'
    assert (f['first_leg'], f['first_pass'], f['stage'], f['area'], f['gmode']) == ('a', '10', '5', '1', '3')
    assert (f['last_leg'], f['last_pass']) == ('b', '90')
    assert f['callers'] == {'st09__func_80100330': 7, 'Moji_draw': 3, '?more': 1}
    assert table['func_80040100']['callers'] == {'func_80040000': 3}
    # the most frequent caller of func_80040000 is an unnamed overlay function: the chain stops there (no callers of its own)
    assert callmap.nearest_named(table, 'func_80040100') == ['func_80040000', 'st09__func_80100330']

    assert callmap.defined(src) == ['func_80040000', 'func_80040100', 'Named_thing', 'func_80040400']
    rows = {r['name']: r for r in callmap.evidence(table, [src])}
    assert set(rows) == {'func_80040000', 'func_80040100', 'func_80040400'}
    assert rows['func_80040400']['called'] == 'never'
    assert rows['func_80040000']['first'] == 'a@10' and rows['func_80040000']['nearest'] == 'st09__func_80100330'
    assert callmap.main(['evidence', '--table', str(out), str(src)]) == 0
    printed = capsys.readouterr()
    assert 'func_80040400 (' in printed.out and 'never called' in printed.out and '2 of 3 functions called' in printed.err


def test_named_caller_stops_chain(tmp_path):
    table = {'func_80040100': {'callers': {'func_80040000': 3}}, 'func_80040000': {'callers': {'Moji_draw': 9, 'func_80040100': 1}},
             'Moji_draw': {'callers': {'func_80040000': 1}}}
    assert callmap.nearest_named(table, 'func_80040100') == ['func_80040000', 'Moji_draw']


def test_stray_leg_is_left_out(tmp_path, capsys):
    legs, _ = fixture(tmp_path)
    (tmp_path / 'm.yaml').write_text('milestones:\n- id: a\n')
    assert callmap.main(['merge', '--nm', str(tmp_path / 'nm.txt'), '--config', str(tmp_path / 'm.yaml'),
                         '--legs', str(legs), '--out', str(tmp_path / 't.tsv')]) == 0
    assert 'left out, no entry: b' in capsys.readouterr().out
    assert callmap.read_table(tmp_path / 't.tsv')['func_80040000']['count'] == '3'


def test_not_a_table_is_an_error(tmp_path):
    legs, _ = fixture(tmp_path)
    (legs / 'a.callmap.tsv').write_text('junk\n')
    assert callmap.main(['merge', '--nm', str(tmp_path / 'nm.txt'), '--config', str(tmp_path / 'm.yaml'),
                         '--legs', str(legs), '--out', str(tmp_path / 't.tsv')]) == 2
