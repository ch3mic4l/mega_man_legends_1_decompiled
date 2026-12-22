"""Synthetic dispatch, C spellings and fail-closed controls for F04."""
from collections import defaultdict
from dataclasses import replace
from pathlib import Path
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import reccensus as rc  # noqa: E402


SOURCE = """void act(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgTail *t = (StgTail *)((u8 *)r + 0x364); /* PS1-layout */
    *(u16 *)&r->state = 1; /* PS1-layout */
    ((SceneRec *)x)->state = 0; /* PS1-layout */
    s->cur = PS1_A(q + 1); /* PS1-layout: script byte stream */
    PS1_SET_SCRATCH_WORD(0, PS1_GET_SCRATCH_WORD(4));
    PS1_SET_BYTE_PAIR_HALF(r->state, r->f0B, 0);
    PS1_COPY_UNKNOWN(a,b); /* PS1-layout */ /* PS1-layout */
    PS1_FN(StgFn, states[r->f08])(r);
    PS1_FN(StgFn, children[x->f08])(x);
}
#ifdef NON_MATCHING
void alt(StgRec *r) {
    ((StgLeashRec *)r)->home = r->pos;
}
#else
void alt(StgRec *r) {
    use((u8 *)x + 0x364); /* PS1-layout */
}
#endif
"""


def scan(text=SOURCE):
    tables = defaultdict(set)
    sites, views, names = rc.scan(Path('src/ovl/st00/x.c'), text, {'StgRec', 'StgLeashRec'}, tables)
    return sites, views, names, tables


def test_plain_text():
    sites, views, names, tables = scan()
    assert [s.group for s in sites] == ['kind', 'pair', 'other', 'script', 'scratch', 'scratch',
                                        'pair', 'UNKNOWN', 'UNKNOWN', 'UNKNOWN']
    assert [s.line for s in sites] == [3, 4, 5, 6, 7, 7, 8, 9, 9, 19]
    assert views['alt'] == {'StgRec', 'StgLeashRec'}
    assert names == {'act', 'alt'}
    assert tables == {('st00', 'act'): {'states'}}
    rc.check_counts(SOURCE, sites)


@pytest.mark.parametrize('change', ['lost', 'extra', 'wrong', 'class'])
def test_corrupt(change):
    sites = scan()[0]
    if change == 'lost':
        sites.pop()
    elif change == 'extra':
        sites.append(sites[0])
    elif change == 'wrong':
        sites[0] = replace(sites[0], line=2)
    else:
        sites[0] = replace(sites[0], group='guess')
    with pytest.raises(ValueError):
        rc.check_counts(SOURCE, sites)


@pytest.mark.parametrize('form', ['// PS1_SET_X(a)', '/* PS1_SET_X(a) */', '"PS1_SET_X(a)"'])
def test_foreign_call(form):
    with pytest.raises(ValueError):
        rc.check_counts(form, scan(form)[0])


def test_unterminated():
    with pytest.raises(ValueError):
        scan('void act(ObjHdr *h) {\n')


def test_source_identity(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    path = Path('a.c')
    path.write_bytes(b'x')
    digest = rc.hashlib.sha256(b'a.c\0x\0').hexdigest()
    assert rc.read_sources('.', '*.c', digest) == {path: 'x'}
    for data in (b'y', b'', b'\xff'):
        path.write_bytes(data)
        with pytest.raises(ValueError):
            rc.read_sources('.', '*.c', digest)
    path.write_bytes(b'x')
    path.rename('b.c')
    with pytest.raises(ValueError):
        rc.read_sources('.', '*.c', digest)
    Path('b.c').unlink()
    with pytest.raises(ValueError):
        rc.read_sources('.', '*.c', digest)


@pytest.mark.parametrize('error', [PermissionError, FileNotFoundError, UnicodeError, KeyError,
                                   IndexError, rc.tc.SetupError, ValueError])
def test_gap(error, monkeypatch, capsys):
    def fail():
        raise error('bad input')
    monkeypatch.setattr(rc, 'census', fail)
    monkeypatch.setattr(sys, 'argv', ['reccensus'])
    assert rc.main() == 1
    assert 'GAP:' in capsys.readouterr().err


@pytest.mark.parametrize('bad', ['missing', 'duplicate', 'order', 'unknown', 'syntax'])
def test_store_order(bad):
    lines = [f'SCRATCHPAD(0x{s})) = PS1_A({a}root{i})' for i, (s, a) in
             enumerate(zip(['58', '5C', '60', '64', '68', '6C'], ['&', '', '', '', '', '']))]
    assert rc.roots('\n'.join(lines)) == [f'root{i}' for i in range(6)]
    if bad == 'missing':
        lines.pop()
    elif bad == 'duplicate':
        lines.append(lines[-1])
    elif bad == 'order':
        lines.reverse()
    elif bad == 'syntax':
        lines[0] = lines[0].replace('&', '*')
    else:
        lines[0] = lines[0].replace('58', 'FF')
    with pytest.raises(ValueError):
        rc.roots('\n'.join(lines))


class Facts:
    def __init__(self):
        self.sym_value = dict(zip(rc.POOLS, range(1000, 7000, 1000)), states=8000)
        self.func_at = {10: 'act', 20: 'alt'}
        self.words = {1000: 7000, 1004: 7000, 2000: 7000, 3000: 10, 4000: 30, 5000: 0,
                      6000: 20, 7000: 0, 7004: 10, 8000: 20}
        self.sizes = {1000: 8, 7000: 8}

    def container_of(self, address):
        if address in self.words:
            return 'table', 0, address + self.sizes.get(address, 4)

    def func_name(self, address):
        return {**self.func_at, 30: 'shared'}.get(address)


@pytest.fixture
def facts(monkeypatch):
    monkeypatch.setattr(rc, 'WIDTHS', [(2, 1, 1, 1, 1, 1)])
    return Facts()


def dispatch(facts):
    return rc.dispatch('st00', facts, rc.POOLS, {('st00', 'act'): {'states'}, ('st00', 'alt'): {'states'}})


def test_direct_nested_shared(facts, capsys):
    rows = dispatch(facts)
    both = [('st00', 'act'), ('st00', 'alt')]
    assert rows == {('st00', '20', 0): both, ('st00', '20', 1): both, ('st00', '40', 0): both,
                    ('st00', '60', 0): both, ('st00', '80', 0): [('main', 'shared')],
                    ('st00', 'E0', 0): [('st00', 'alt')]}
    sites = scan()[0]
    rc.render(rows, sites, defaultdict(set), 'inventory')
    output = capsys.readouterr().out
    assert output.count('\nSITE\t') == 10
    assert 'HANDLERS kind=1 pair=2 other=1 script=1 scratch=2 UNKNOWN=3 total=10' in output


@pytest.mark.parametrize('bad', ['truncated', 'missing', 'width', 'unaligned', 'large', 'empty',
                                 'unknown', 'symbol', 'state'])
def test_bad_table(facts, bad):
    if bad == 'truncated':
        del facts.words[7004]
    elif bad == 'missing':
        del facts.words[7000]
    elif bad == 'width':
        facts.sizes[1000] = 4
    elif bad == 'unaligned':
        facts.sizes[7000] = 5
    elif bad == 'large':
        facts.sizes[7000] = 1028
    elif bad == 'empty':
        facts.words[7004] = 0
    elif bad == 'unknown':
        facts.words[3000] = 999
    elif bad == 'symbol':
        del facts.sym_value['20']
    else:
        facts.words[8000] = 999
    with pytest.raises((ValueError, KeyError)):
        dispatch(facts)


@pytest.mark.parametrize('bad', ['deleted', 'moved', 'replaced', 'reversed', 'undefined'])
def test_membership(facts, bad):
    rows = dispatch(facts)
    definitions = {('st00', 'act'), ('st00', 'alt'), ('main', 'shared')}
    digest = rc.hashlib.sha256(repr(sorted(rows.items())).encode()).hexdigest()
    rc.verify_rows(dict(reversed(list(rows.items()))), definitions, digest)
    key = ('st00', '20', 1)
    if bad == 'deleted':
        del rows[key]
    elif bad == 'moved':
        rows['st00', '20', 2] = rows.pop(key)
    elif bad == 'replaced':
        rows[key][0] = ('main', 'shared')
    elif bad == 'reversed':
        rows[key].reverse()
    else:
        definitions.remove(('st00', 'act'))
    with pytest.raises(ValueError):
        rc.verify_rows(rows, definitions, digest)


def test_prose():
    text = """/* PS1_GET_S8_SCALAR (docs/x.md) */
void act(StgRec *r) {
    char c = '}';
    char *p = "escaped \\" }";
    // PS1-layout
    PS1_SET_HALF_PAIR_WORD(r->fBC, r->fBE, 0);
}
"""
    sites = scan(text)[0]
    assert [(s.owner, s.group) for s in sites] == [('act', 'UNKNOWN'), ('act', 'pair')]
    rc.check_counts(text, sites)


@pytest.mark.parametrize('table', rc.SPLITS)
def test_split(facts, table):
    span, n = rc.SPLITS[table]
    facts.sym_value[table] = 9000
    facts.sizes[9000] = span * 4
    facts.words.update({9000 + i * 4: 10 if i < n else 99 for i in range(span)})
    assert rc.state_words(facts, ('st00', 'act'), table) == [10] * n
    facts.words[9000 + n * 4] = 20
    with pytest.raises(ValueError):
        rc.state_words(facts, ('st00', 'act'), table)
    facts.sizes[9000] -= 4
    with pytest.raises(ValueError):
        rc.state_words(facts, ('st00', 'act'), table)


def test_child_span(facts):
    table = 'St18_type_0E_child_states'
    facts.sym_value[table] = 9000
    facts.sizes[9000] = 26
    facts.words.update({9000 + 4*i: x for i, x in enumerate([10, 20, 30, 99, 0, 99])})
    target = ('st18', 'act')
    assert rc.state_words(facts, target, table) == [10, 20, 30]
    facts.words[9012] = 10
    with pytest.raises(ValueError, match='child targets'):
        rc.state_words(facts, target, table)
    facts.sizes[9000] = 24
    with pytest.raises(ValueError, match='child span'):
        rc.state_words(facts, target, table)


def test_aliases(facts):
    facts.sym_value['St0b_turret_sweep_handlers'] = 8000
    assert rc.state_words(facts, ('st0b', 'Stg_update_multi_part_actor'), 'handlers') == [20]
    facts.sym_value.update(St1a_actor_track_cue_handlers=8000, St1b_tile_variant_state_rows=9020,
                           St1a_script_actor_variant_cue_tables=1000)
    assert rc.state_words(facts, ('st1a', 'MainGate_dispatch_actor_track_cue'), 'cue_table') == [20]
    assert rc.state_words(facts, ('st1a', 'act'), 'St1a_script_actor_variant_cue_tables') == [0, 10, 0, 10]
    facts.sizes.update({9000: 8, 9008: 12, 9020: 44})
    for i, x in enumerate([10, 20, 10, 20, 30, 9000, 9008, 9000] + [123] * 8):
        facts.words[9000 + 4*i] = x
    target = ('st1b', 'Stg_variant_state_dispatch')
    assert rc.state_words(facts, target, 'handlers') == [10, 20, 10, 20, 30]
    facts.words[9020] = 9008
    with pytest.raises(ValueError):
        rc.state_words(facts, target, 'handlers')
    with pytest.raises(KeyError):
        rc.state_words(facts, ('st00', 'act'), 'handlers')


def test_empty(facts, monkeypatch):
    key = ('st00', '20', 0)
    monkeypatch.setattr(rc, 'EMPTY', {key})
    facts.words.update({1000: 9000, 9000: 0})
    assert dispatch(facts)[key] == []
    facts.sizes[9000] = 8
    facts.words[9004] = 0
    with pytest.raises(ValueError):
        dispatch(facts)


def test_mixed():
    text = """void mixed(StgRec *r) {
    use((u8 *)r + 0x1C /* PS1-layout */, ((PL_WORK *)Player_work)->fix);
    use(((StgRecWords *)r)->w44, ((PL_WORK *)Player_work)->pos); /* PS1-layout: word over f44/f46 */
    use((u8 *)r + 0x348); /* PS1-layout */
    use((u8 *)r + 0x574); /* PS1-layout */
    use(SCRATCHPAD(0x50)); /* PS1-layout */
}
"""
    assert [s.group for s in scan(text)[0]] == ['UNKNOWN', 'pair', 'kind', 'UNKNOWN', 'scratch']


@pytest.mark.parametrize('arg', ['h', '(StgRec *)h', '((StgRec *)h)', 'r',
                                 '(u8 *)((StgRec *)h)', '(StgRec *)(u8 *)h'])
def test_slot_spelling(arg):
    text = SOURCE.replace('states[r->f08])(r)', f'states[((StgRec *)h)->f08])({arg}, extra)')
    assert scan(text)[3] == {('st00', 'act'): {'states'}}


@pytest.mark.parametrize('view', ['StgFx', 'u8', 'StgAnim'])
def test_multiline_view(view):
    body = f"""void act(ObjHdr *h) {{
    {view} *fx = ({view} *)h;
    PS1_FN(StgFn, subtype[fx->f3])(
        fx, extra);
}}
"""
    assert scan(body)[3] == {('st00', 'act'): {'subtype'}}


def test_chained_view():
    body = """void act(ObjHdr *hdr) {
    u8 *h = (u8 *)hdr;
    StgRec *rec = (StgRec *)h;
    StgRec *tmp = (StgRec *)h;
    tmp = next;
    PS1_FN(StgFn, states[rec->f08])((u8 *)rec);
    PS1_FN(StgFn, spawned[tmp->f08])(tmp);
}
"""
    assert scan(body)[3] == {('st00', 'act'): {'states'}}


def test_condition_dispatch():
    body = """void act(StgRec *r) {
    if (PS1_FN(CheckFn, checks[i])(r) != 0 && flags[0]) {
        return;
    }
}
"""
    assert scan(body)[3] == {('st00', 'act'): {'checks'}}


def test_computed_companion():
    expr = '(PS1_P(u32, (PS1_P(u32, addr))[other->f02]))[other->f04]'
    call = f'PS1_FN(ObjCall, {expr})((ObjHdr *)other);'
    assert list(rc.indexed_calls(call, {'actor'})) == [(0, expr, 'computed')]


def test_local_dispatch():
    body = """void act(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgFn *fn;
    if (r->f0C == 0) {
        fn = PS1_FN(StgFn, parent[r->f08]);
    } else {
        fn = PS1_FN(StgFn, child[r->f08]);
    }
    fn(r);
    PS1_FN(StgFn, spawned[x->f08])(x);
    PS1_FN(StgFn, PS1_P(u32, r->script)[1])(r);
}
"""
    ledger, tables = defaultdict(list), defaultdict(set)
    rc.scan(Path('st00/x.c'), body, set(), tables, ledger)
    key = ('st00', 'act')
    rows = {('st00', '20', 0): [key]}
    expected = [('st00', 'act', 'child'), ('st00', 'act', 'parent')]
    digest = rc.hashlib.sha256(repr(expected).encode()).hexdigest()
    calls = rc.verify_calls(rows, ledger, tables, digest)
    assert [c[-1] for c in calls] == ['follow', 'follow', 'other-object', 'computed', 'follow']
    assert calls[-1][1:] == (9, 'act', 'local:fn', 'follow')
    tables[key].remove('parent')
    ledger[key].pop(0)
    with pytest.raises(ValueError, match='state tables changed'):
        rc.verify_calls(rows, ledger, tables, digest)


@pytest.mark.parametrize('suffix', ['(r + 1);', ';', '(choose(r));'])
def test_unparsed_dispatch(suffix):
    text = SOURCE.replace('states[r->f08])(r);', 'states[r->f08])' + suffix)
    ledger = defaultdict(list)
    rc.scan(Path('st00/x.c'), text, set(), defaultdict(set), ledger)
    with pytest.raises(ValueError, match='unparsed dispatch'):
        rc.verify_calls({0: [('st00', 'act')]}, ledger, {}, '')


def test_storage_regions():
    offsets = [0xC3, 0xC4, 0xCB, 0xCC, 0x17F, 0x180, 0x2C7, 0x2C8,
               0x307, 0x308, 0x328, 0x348, 0x34F, 0x573, 0x574]
    lines = [f'    use((u8 *)r + {n:#x}); /* PS1-layout */' for n in offsets]
    sites = scan('void act(StgRec *r) {\n' + '\n'.join(lines) + '\n}\n')[0]
    assert [n for n, s in zip(offsets, sites, strict=True) if s.group == 'kind'] == [
        0xC4, 0xCB, 0x180, 0x2C7, 0x308, 0x328, 0x348, 0x34F, 0x573]
    assert {s.reason for s in sites if s.group == 'UNKNOWN'} == {
        'incoming-AC-C3', 'incoming-CC-17F', 'incoming-2C8-307', 'incoming-other'}


def test_reasons_and_velocity():
    text = """void act(StgRec *r) {
    StgSub *p = &r->sub;
    /* PS1-layout */
    use((u8 *)p + 0x10); /* PS1-layout */
    use(p->x); /* PS1-layout */
    use(p->x, r->x); /* PS1-layout */
    PS1_SET_HALF_PAIR_WORD(r->vel_x, r->vel_y, 0);
}
"""
    sites = scan(text)[0]
    assert [s.reason for s in sites] == ['prose', 'local-offset', 'local-member', 'mixed', '']
    assert sites[-1].group == 'pair'


def test_sample():
    sites = [replace(s, path=f'src/ovl/st{i:02x}/x.c') for i in range(20) for s in scan()[0]]
    draw = rc.sample(sites)
    assert draw == rc.sample(sites[::-1])
    assert len(set(draw)) == 60
    assert {s.group for s in draw} == set(rc.CLASSES)
    assert len({s.path for s in draw}) >= 8


def test_indexed():
    text = """void entry(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(StgFn, PS1_P(u32, rows[r->f03])[r->f08])(r, extra);
    PS1_FN(StgFn, PS1_P(u32, unused[x->f03])[x->f08])(x);
}
"""
    assert scan(text)[3] == {('st00', 'entry'): {'rows'}}


@pytest.mark.parametrize('which', ['ovl', 'main', 'headers', 'symbols'])
def test_input_sets(which, monkeypatch):
    mapping = {'ovl': 'src/ovl', 'main': 'src/main', 'headers': 'include/ovl', 'symbols': 'config'}

    def read(directory, suffix, expected):
        if directory == mapping[which]:
            raise ValueError('changed ' + directory)
        return {}

    monkeypatch.setattr(rc, 'read_sources', read)
    monkeypatch.setattr(rc.tc, 'main_functions', lambda path: {10: 'main'})
    with pytest.raises(ValueError, match='changed ' + mapping[which]):
        rc.census()


def test_no_main(monkeypatch):
    monkeypatch.setattr(rc, 'read_sources', lambda *args: {})
    monkeypatch.setattr(rc.tc, 'main_functions', lambda path: {})
    with pytest.raises(ValueError, match='missing main'):
        rc.census()


def test_bad_elf(tmp_path):
    path = tmp_path / 'st00.elf'
    for content in (None, b'broken', b'\x7fELF\x01\x01'):
        if content is not None:
            path.write_bytes(content)
        with pytest.raises((rc.tc.SetupError, rc.tc.struct.error, IndexError)):
            rc.tc.Elf(path)


LOCAL_ADDRESS = """void act(StgRec *r) {
    u32 fn;
    if (r->f0D) {
        fn = first[r->f03];
    } else {
        fn = second[r->f08];
    }
    PS1_FN(StgFn, fn)(r);
}
"""


def test_address_branches():
    ledger, tables = defaultdict(list), defaultdict(set)
    rc.scan(Path('st00/x.c'), LOCAL_ADDRESS, set(), tables, ledger)
    key = ('st00', 'act')
    assert tables[key] == {'first', 'second'}
    assert ledger[key] == [('st00/x.c', 8, 'first,second', 'follow')]


@pytest.mark.parametrize('body', [
    LOCAL_ADDRESS.replace('second[r->f08]', 'get_address(r)'),
    'void act(StgRec *r, u32 fn) { PS1_FN(StgFn, fn)(r); }',
    LOCAL_ADDRESS.replace('second[r->f08]', 'first[0] + second[1]'),
])
def test_unresolved_address(body):
    ledger, tables = defaultdict(list), defaultdict(set)
    rc.scan(Path('st00/x.c'), body, set(), tables, ledger)
    with pytest.raises(ValueError, match='unparsed dispatch'):
        rc.verify_calls({0: [('st00', 'act')]}, ledger, tables, '')


def test_byte_pointer_and_repeated_tag():
    body = """void act(StgRec *r) {
    u8 *sub;
    u16 *words;
    use(*(s16 *)(sub + 0x3A)); /* PS1-layout */
    use(sub[0x25]); /* PS1-layout */
    use(words[1]); /* PS1-layout */
    use((u8 *)r + 0x180); /* PS1-layout */ /* PS1-layout */
}
"""
    assert [s.reason for s in scan(body)[0]] == [
        'byte-local', 'byte-local', 'unresolved', 'multiple-tags']
