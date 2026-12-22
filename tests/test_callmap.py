"""tools/pc/callmap.py on a tiny fixture: two legs, a fake symbol table, one source file (m7-callmap1)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/pc'))
import callmap  # noqa: E402

NM = """\
0000000000401000 T Moji_draw\t/farm/tree/src/main/moji.c:10
0000000000401100 T func_80040000\t/farm/tree/src/main/game_x.c:20
0000000000401200 t func_80040100\t/farm/tree/src/main/game_x.c:40
0000000000401300 T st09__func_80100330\t/farm/tree/src/ovl/st09/stage_entry_and_linked_chaser.c:5
0000000000401400 T func_80040500\t/farm/tree/src/main/game_x.c:60
0000000000402000 D some_data
"""
HEADER = 'fn\tcount\tfirst_pass\tlast_pass\tstage\tarea\tgmode\tstep\tscene\tsmode\tsite_over\tsites\tancestry\n'
# leg a: Moji_draw calls func_80040000 (site inside Moji_draw), which calls func_80040100; the scene is off (its mode byte stale, 3)
LEG_A = ('# callmap 2 leg=a functions=2 table_full=0 other_thread=0 passes=50 stacks=1 no_stack=0 unwind_miss=0\n' + HEADER +
         '401100\t3\t10\t40\t5\t1\t3\t0\t0\t3\t0\t401010:3\t401010\n'
         '401200\t3\t10\t40\t5\t1\t3\t0\t0\t3\t0\t401150:3\t401150,401100:401010\n')
# leg b: the overlay function calls func_80040000 too, more often, in scene mode 6
LEG_B = ('# callmap 2 leg=b functions=1 table_full=0 other_thread=0 passes=90 stacks=1 no_stack=0 unwind_miss=0\n' + HEADER +
         '401100\t7\t2\t90\t9\t0\t3\t1\t1\t6\t1\t401320:7\t401320\n')
# leg c: func_80040500 first runs in scene mode 14, called from func_80040100, but the frame below is not func_80040100's (a gap)
LEG_C = ('# callmap 2 leg=c functions=1 table_full=0 other_thread=0 passes=20 stacks=2 no_stack=0 unwind_miss=0\n' + HEADER +
         '401400\t1\t5\t5\t2\t0\t3\t1\t1\t14\t0\t401250:1\t401250,401000:401020\n')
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

void func_80040500(void) {
}
"""


def fixture(tmp_path):
    legs = tmp_path / 'legs'
    legs.mkdir()
    (legs / 'a.callmap.tsv').write_text(LEG_A)
    (legs / 'b.callmap.tsv').write_text(LEG_B)
    (legs / 'c.callmap.tsv').write_text(LEG_C)
    (tmp_path / 'nm.txt').write_text(NM)
    (tmp_path / 'm.yaml').write_text('milestones:\n- id: a\n- id: b\n- id: c\n')
    src = tmp_path / 'src/main/game_x.c'
    src.parent.mkdir(parents=True)
    src.write_text(SRC)
    return legs, src


def merge(tmp_path, legs, out):
    return callmap.main(['merge', '--nm', str(tmp_path / 'nm.txt'), '--config', str(tmp_path / 'm.yaml'),
                         '--legs', str(legs), '--out', str(out)])


def test_merge_and_evidence(tmp_path, capsys):
    legs, src = fixture(tmp_path)
    out = tmp_path / 't.tsv'
    assert merge(tmp_path, legs, out) == 0
    assert 'from 3 legs' in capsys.readouterr().out
    table = callmap.read_table(out)
    f = table['func_80040000']
    assert f['file'] == 'src/main/game_x.c'
    assert f['count'] == '10' and f['legs'] == ['a', 'b'] and f['nlegs'] == '2'
    assert (f['first_leg'], f['first_pass'], f['stage'], f['area'], f['gmode']) == ('a', '10', '5', '1', '3')
    assert (f['last_leg'], f['last_pass']) == ('b', '90')
    # aggregate callers over all calls, kept apart from the first call's own chain
    assert f['callers'] == {'st09__func_80100330': 7, 'Moji_draw': 3, '?more': 1}
    # the review's mismatch (m7-callmap1fix): the first call (leg a) came from Moji_draw, not from leg b's more frequent overlay caller
    assert f['first_chain'] == 'Moji_draw'
    assert table['func_80040100']['callers'] == {'func_80040000': 3}
    assert table['func_80040100']['first_chain'] == 'func_80040000<Moji_draw'
    # a frame below that is not the caller's: the chain ends unknown, never joined from another call
    assert table['func_80040500']['first_chain'] == 'func_80040100<?'

    assert callmap.defined(src) == ['func_80040000', 'func_80040100', 'Named_thing', 'func_80040400', 'func_80040500']
    rows = {r['name']: r for r in callmap.evidence(table, [src])}
    assert set(rows) == {'func_80040000', 'func_80040100', 'func_80040400', 'func_80040500'}
    assert rows['func_80040400']['called'] == 'never'
    assert rows['func_80040000']['first'] == 'a@10' and rows['func_80040000']['nearest'] == 'Moji_draw'
    assert rows['func_80040000']['context'].endswith('scene=off')
    assert callmap.main(['evidence', '--table', str(out), str(src)]) == 0
    printed = capsys.readouterr()
    assert 'func_80040400 (' in printed.out and 'never called' in printed.out and '3 of 4 functions called' in printed.err
    assert "first call's chain func_80040100<?" in printed.out


def test_scene_mode_kept(tmp_path):
    """Two active scenes (modes 6 and 14) stay apart; an inactive one prints as off (m7-callmap1fix finding 2)."""
    legs, _ = fixture(tmp_path)
    (tmp_path / 'm.yaml').write_text('milestones:\n- id: b\n- id: c\n- id: a\n')
    out = tmp_path / 't.tsv'
    assert merge(tmp_path, legs, out) == 0
    table = callmap.read_table(out)
    assert (table['func_80040000']['scene'], table['func_80040000']['smode']) == ('1', '6')
    assert (table['func_80040500']['scene'], table['func_80040500']['smode']) == ('1', '14')
    assert callmap.context(table['func_80040000']).endswith('scene=mode 6')
    assert callmap.context(table['func_80040500']).endswith('scene=mode 14')
    assert callmap.context(table['func_80040100']) == 'stage=5 area=1 gmode=3 step=0 scene=off'


def test_first_chain_links(tmp_path):
    addrs, syms = callmap.parse_nm(NM)
    # unnamed caller whose own frame is next: followed to the named one
    assert callmap.first_chain(addrs, syms, [(0x401200, 0x401150), (0x401100, 0x401010)]) == ['func_80040000', 'Moji_draw']
    # the ancestry runs out at an unnamed caller: unknown above it
    assert callmap.first_chain(addrs, syms, [(0x401200, 0x401150)]) == ['func_80040000', '?']
    # no ancestry at all (an old row): unknown
    assert callmap.first_chain(addrs, syms, []) == ['?']


def test_missing_leg_fails(tmp_path, capsys):
    """A manifest entry without its leg table fails the merge, named, and writes nothing (m7-callmap1fix finding 3)."""
    legs, _ = fixture(tmp_path)
    (legs / 'c.callmap.tsv').unlink()
    out = tmp_path / 't.tsv'
    assert merge(tmp_path, legs, out) == 1
    assert 'no leg table: c' in capsys.readouterr().err
    assert not out.exists()
    for t in legs.glob('*.callmap.tsv'):
        t.unlink()
    assert merge(tmp_path, legs, out) == 1
    assert '3 of 3 manifest entries have no leg table: a, b, c' in capsys.readouterr().err
    assert not out.exists()


def test_stray_leg_is_left_out(tmp_path, capsys):
    legs, _ = fixture(tmp_path)
    (tmp_path / 'm.yaml').write_text('milestones:\n- id: a\n')
    assert merge(tmp_path, legs, tmp_path / 't.tsv') == 0
    assert 'left out, no entry: b, c' in capsys.readouterr().out
    assert callmap.read_table(tmp_path / 't.tsv')['func_80040000']['count'] == '3'


def test_not_a_table_is_an_error(tmp_path):
    legs, _ = fixture(tmp_path)
    (legs / 'a.callmap.tsv').write_text('junk\n')
    assert merge(tmp_path, legs, tmp_path / 't.tsv') == 2


def test_cut_short_leg_fails(tmp_path, capsys):
    """A v2 leg table whose data rows differ from its writer's functions= count, or whose column header is not the writer's, fails the
    merge with the leg named and writes nothing (m7-callmap1fix2, review finding 1)."""
    legs, _ = fixture(tmp_path)
    out = tmp_path / 't.tsv'
    cut = LEG_A.split('\n')
    (legs / 'a.callmap.tsv').write_text('\n'.join(cut[:2]) + '\n')         # first line and column header, no data row
    assert merge(tmp_path, legs, out) == 1
    err = capsys.readouterr().err
    assert 'leg a:' in err and '0 data rows, the writer declared functions=2' in err
    assert not out.exists()
    (legs / 'a.callmap.tsv').write_text('\n'.join(cut[:3]) + '\n')         # one of the two rows
    assert merge(tmp_path, legs, out) == 1
    assert '1 data rows, the writer declared functions=2' in capsys.readouterr().err
    (legs / 'a.callmap.tsv').write_text(LEG_A + LEG_A.split('\n')[2] + '\n')  # one row too many
    assert merge(tmp_path, legs, out) == 1
    assert '3 data rows, the writer declared functions=2' in capsys.readouterr().err
    (legs / 'a.callmap.tsv').write_text(cut[0] + '\n')                     # first line only: no column header
    assert merge(tmp_path, legs, out) == 1
    err = capsys.readouterr().err
    assert 'leg a:' in err and 'column header is missing' in err
    (legs / 'a.callmap.tsv').write_text(LEG_A[:-20])                       # the last row cut mid-line
    assert merge(tmp_path, legs, out) == 1
    assert 'the last line has no newline' in capsys.readouterr().err
    (legs / 'a.callmap.tsv').write_text(LEG_A[:-25] + '\n')                # cut mid-row, then a newline: too few cells
    assert merge(tmp_path, legs, out) == 1
    assert 'a cut-short row' in capsys.readouterr().err
    assert not out.exists()
    (legs / 'a.callmap.tsv').write_text(LEG_A)
    assert merge(tmp_path, legs, out) == 0


# The hooks themselves (m7-callmap1fix2, review finding 2): src/pc/callmap/callmap.c and the coroutine runtime, linked with a driver that
# calls the entry/exit hooks by hand. A coroutine enters two functions, destroys itself and switches out (the deferred reap the game
# uses); the next coroutine, given the same record address, enters a third function, whose first-call ancestry must be its call site
# alone (an empty shadow stack). Then 200 coroutines, each destroyed mid-frame, must never run the 64-slot pool dry.
# m7-callmap1fix3 (review P2): the reuse is made, not hoped for. The link wraps calloc and free (-Wl,--wrap): while `arm` is set (around
# each pc_coro_new) calloc hands out one record slot, and free of that slot gives it back, so every coroutine record lives at the same
# address. The old address is kept as a uintptr_t taken while the record was live, never a freed pointer.
# m7-callmap1fix4 (review P2): the slot is one real heap allocation from __real_calloc (allocated storage, so the runtime may use it as
# a PcCoro; a declared byte array keeps its type), kept across the intercepted frees, zeroed before each reissue, and released with
# __real_free when the driver finishes.
DRIVER = r"""
#include "common.h"
#include "coro.h"
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s8 Game_stage;
s8 D_800C1B61[4];
u8 Game_work[4];
u8 D_800C4C48[4];
u32 pc_hooks_frames_completed(void) { return 7; }
void ps1_fatal(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap); exit(3); }
void __cyg_profile_func_enter(void *fn, void *site);

/* the allocator seam: one record slot, handed out only while armed */
void *__real_calloc(size_t n, size_t size);
void __real_free(void *p);
#define SLOT_SIZE 16384
static void *slot;                      /* one heap block, allocated on the first armed calloc */
static int arm, slot_busy, slot_frees;
void *__wrap_calloc(size_t n, size_t size) {
    if (!arm) {
        return __real_calloc(n, size);
    }
    if (slot_busy || n == 0 || size > SLOT_SIZE / n) {
        fprintf(stderr, "seam: slot busy or record too big (%zu x %zu)\n", n, size);
        exit(4);
    }
    if (slot == NULL) {
        slot = __real_calloc(1, SLOT_SIZE);
        if (slot == NULL) {
            fprintf(stderr, "seam: no memory for the slot\n");
            exit(4);
        }
    }
    slot_busy = 1;
    memset(slot, 0, n * size);          /* calloc's zeroing, again on every reissue */
    return slot;
}
void __wrap_free(void *p) {
    if (p != NULL && p == slot) {       /* kept: the record goes back into the slot, not to the heap */
        slot_busy = 0;
        slot_frees++;
        return;
    }
    __real_free(p);
}
static PcCoro *new_coro(void (*entry)(void)) {
    PcCoro *c;

    arm = 1;
    c = pc_coro_new(entry, 0);
    arm = 0;
    return c;
}

static PcCoro *a, *b;
static void enter(uintptr_t fn, uintptr_t site) { __cyg_profile_func_enter((void *)fn, (void *)site); }
/* a destroys itself two frames deep, then switches out: main, switched to, reaps it */
static void body_a(void) { enter(0x1000, 0x9000); enter(0x2000, 0x1010); pc_coro_destroy(a); pc_coro_switch(a, pc_coro_main()); }
static void body_b(void) { enter(0x3000, 0x9100); pc_coro_switch(b, pc_coro_main()); }
static void body_n(void) { enter(0x5000, 0x9300); enter(0x6000, 0x5010); pc_coro_switch(pc_coro_current(), pc_coro_main()); }

int main(void) {
    uintptr_t old;
    int i;

    enter(0x4000, 0x9200);              /* the main coroutine's own frame stays */
    a = new_coro(body_a);
    old = (uintptr_t)a;                 /* taken while a is live */
    pc_coro_switch(pc_coro_main(), a);  /* a stops two frames deep, doomed; the switch back reaps it */
    printf("reaped=%d\n", !slot_busy && slot_frees == 1);
    b = new_coro(body_b);
    printf("reused=%d\n", (uintptr_t)b == old);
    pc_coro_switch(pc_coro_main(), b);
    pc_coro_destroy(b);                 /* direct destruction */
    for (i = 0; i < 200; i++) {
        PcCoro *c = new_coro(body_n);
        pc_coro_switch(pc_coro_main(), c);
        pc_coro_destroy(c);
    }
    printf("frees=%d\n", slot_frees);
    __real_free(slot);                  /* the driver is done with the slot */
    slot = NULL;
    return 0;
}
"""


def test_hook_stack_released_with_its_coroutine(tmp_path):
    import shutil
    import subprocess
    if shutil.which('gcc') is None:
        import pytest
        pytest.skip('no host gcc')
    root = Path(__file__).resolve().parents[1]
    sys.path.insert(0, str(root / 'tools/pc'))
    import configure_pc
    (tmp_path / 'driver.c').write_text(DRIVER)
    exe = tmp_path / 'hooktest'
    flags = [f for f in configure_pc.PC_FLAGS if f != '-fcommon'] + configure_pc.OWN_WARN
    subprocess.run(['gcc', *flags, *(f'-I{root / i[2:]}' for i in configure_pc.RUNTIME_INCLUDES), str(tmp_path / 'driver.c'),
                    str(root / 'src/pc/callmap/callmap.c'), str(root / 'src/pc/runtime/coro.c'), '-o', str(exe), *configure_pc.LINK_FLAGS, '-Wl,--wrap=calloc,--wrap=free', '-lpthread'],
                   check=False, capture_output=True, text=True)
    assert exe.exists(), 'build failed'
    run = subprocess.run([str(exe), '--press-file', 'x/leg9.press'], env={'PC_CALLMAP_DIR': str(tmp_path)}, capture_output=True, text=True)
    assert run.returncode == 0, run.stderr
    assert 'reaped=1' in run.stdout          # a's record went through the deferred reap before b was made
    assert 'reused=1' in run.stdout          # the seam gave b a's record address: the case the review names
    assert 'frees=202' in run.stdout         # every record freed back into the one slot
    lines = (tmp_path / 'leg9.callmap.tsv').read_text().splitlines()
    rows = {r['fn']: r for r in (dict(zip(callmap.LEG_COLUMNS, line.split('\t'))) for line in lines[2:])}
    assert rows['2000']['ancestry'] == '1010,1000:9000'   # a's second frame saw its first
    assert rows['3000']['ancestry'] == '9100'             # b starts empty: no frame of the destroyed a below it
    assert rows['5000']['ancestry'] == '9300'
    assert rows['6000']['count'] == '200' and rows['6000']['ancestry'] == '5010,5000:9300'
    head = dict(f.split('=', 1) for f in lines[0].split()[3:])
    assert head['functions'] == '6' and head['no_stack'] == '0'
    assert head['stacks'] == '2'             # at most the main coroutine and one other live at once
    assert head['stacks_freed'] == '202'
