# FUNCTIONAL retries at 40–49 differing lines

The claim-revision baselines use `tools/diff.py --nonmatching` and the checked-in compiler settings. The trial recipes select one C body in its normal source unit. Each comparison uses the expected object and resolves relocations against the matching build. A promotion also needs an ordinary rebuilt link, a direct function comparison and the retained fixture.

The recipes below take the guarded definitions from the claim revision `2c092bd95a`. The table records the closest ordinary linked comparisons in this pass. A differing-line count compares the two instruction listings. The byte counts are the candidate and original function sizes.

| Row | Source form | Differing lines / score | Candidate / original bytes | MJS evidence |
| --- | --- | --- | --- | --- |
| F116 | Split history initialization, mutable index pair | 41 / 1830 | 424 / 416 | 261204-123527-407f73 |
| F219 | Indexed byte timers, word right and bottom texture coordinates, halfword radius and packet size | 0 / 0 | 436 / 436 | 261204-220342-0931dc |
| F226 | `velocity-z/indexed/on-write/at-use` | 24 / 1025 | 688 / 684 | 261204-112525-8d2e07 |
| F227 | `separate-branches/direct/before-x/signed-half` | 17 / 810 | 716 / 704 | 261204-123915-1b9a18 |
| F234 | `members/before-size/outer/bytes` | 28 / 998 | 528 / 536 | 261204-122539-20c64e |
| F156 | `advance-first/entry-aliases/chain/read-after-call` | 18 / 305 | 720 / 728 | 261204-112212-57147e |
| F153 | `break/product/direct/current-x-first` | 8 / 70 | 372 / 372 | 261204-125810-f6668e |
| F120 | `player-first/per-pool-number/less/signed` | 22 / 565 | 552 / 552 | 261204-125353-4691ee |

F219 reached FAKEMATCH with the registered paired vertex reads, the unwritten pad and four texture coordinates held across the draw loop. Eight of 48 packet alternatives linked exactly in MJS 261204-213724-84f5c9. Widening both the right and bottom coordinates preserved the link. Each of the ten remaining plain-form controls changed it in 261204-215527-8b4c72. The other seven rows stay FUNCTIONAL.

## F116 · Nearobj_collide_pairs

The collision callee can write both indices and all four halfwords of history. The first collision sees four zeros under the port's stack-residue policy. The next collision sees the previous call's values, even after a skipped pair or a change of outer index. The original PS1 call sets two index pointers and the callee reads its own stack for the history. The native fixture checks the third argument on each call. These trials keep that contract.

The first group reconstructs the Astra 7 index-array and high-byte XOR seed, then tests the record fields, pass state, loop bound and timestamp expressions. The second varies where the two indices live, when the history starts, how the pass visits eligible pairs and how each filter reads the records. The raw flag loads in the historical seed serve as a comparison control. The second group reads declared members of `NearRec`.

<details>
<summary>Source recipes for the collision pass</summary>

The input to both generators is the checked-in C definition, including its signature. A recipe yields its name and the replacement definition. All forms call the same declared callee with the same three arguments.

```python
"""Source-only F116 form recipes. Input is the full Nearobj_collide_pairs definition."""
import re
from textwrap import indent


def replace_one(source, old, new):
    if source.count(old) != 1:
        raise ValueError(f"expected one occurrence of {old!r}")
    return source.replace(old, new, 1)


def f116_forms(body):
    separate = "    u32 i, j;\n"
    class_i = "*(u16 *)(Nearobj_pair_records + i * 12)"
    class_j = "*(u16 *)(Nearobj_pair_records + j * 12)"
    link_test = "(*(u32 *)(Nearobj_pair_records + 2 + i * 12) >> 24) == (*(u32 *)(Nearobj_pair_records + 2 + j * 12) >> 24)"
    high = "((Nearobj_table[i].link ^ Nearobj_table[j].link) & 0xff000000u)"
    allowed = "((Nearobj_pair_class_masks[ci] << cj) & 0x80)"
    original_call = "Nearobj_pair_collide(&i, &j, keep);"

    def pair_indices(source):
        source = replace_one(source, separate, "    u32 pair[2];\n")
        return re.sub(r"\b[ij]\b", lambda m: "pair[0]" if m[0] == "i" else "pair[1]", source)

    xor_links = replace_one(body, link_test, high + " == 0")
    yield "original", body
    yield "astra7-link-and-index-seed", pair_indices(xor_links)

    typed = replace_one(xor_links, class_i, "Nearobj_table[i].flags")
    typed = replace_one(typed, class_j, "Nearobj_table[j].flags")
    yield "pair-typed-flags", pair_indices(typed)
    short = f"""            if ({allowed} != 0 &&
                {high} != 0) {{
                {original_call}
            }}"""
    guard_start = typed.index("            if (" + allowed)
    guard_end = typed.index(original_call, guard_start) + len(original_call)
    positive = typed[:guard_start] + short + typed[guard_end:]
    yield "eligible-pair", pair_indices(positive)

    # The mutable indices and keep are the three actual callee arguments. They
    # remain distinct subobjects, including when the call updates both indices.
    aggregate = replace_one(positive, separate, "")
    aggregate = replace_one(aggregate, "    s16 keep[4];\n", "")
    aggregate = re.sub(r"\bi\b", "pass.first", aggregate)
    aggregate = re.sub(r"\bj\b", "pass.second", aggregate)
    aggregate = re.sub(r"\bkeep\b", "pass.keep", aggregate)
    yield "collision-pass-state", replace_one(aggregate, "    u32 n;", """    struct {
        u32 first, second;
        s16 keep[4];
    } pass;
    u32 n;""")

    named_mask = replace_one(positive, "    u32 n;", "    u32 n;\n    const u32 object_id_mask = 0xff000000u;")
    yield "saved-object-id-mask", pair_indices(replace_one(named_mask, "& 0xff000000u)", "& object_id_mask)"))

    # The empty-pass return establishes n >= 2. The last valid index can
    # then serve as the bound for both loops without changing unsigned wrap.
    last_index = replace_one(positive, "    for (i = 0; i < n - 1; i++)",
                             "    n -= 1;\n    for (i = 0; i < n; i++)")
    last_index = replace_one(last_index, "j < n; j++", "j <= n; j++")
    yield "inclusive-last-index", pair_indices(last_index)

    loop_a = "    for (i = 0; i < n - 1; i++) {\n"
    loop_b = "        for (j = i + 1; j < n; j++) {\n"
    inner_start = positive.index(loop_a + loop_b)
    inner_end = positive.index("        }\n    }\n    Draw_elapsed_pool50_or_nearobj_total", inner_start)
    inner = positive[inner_start + len(loop_a + loop_b):inner_end]
    while_loops = ("    i = 0;\n    while (i < n - 1) {\n"
                   "        j = i + 1;\n        while (j < n) {\n" + inner +
                   "            ++j;\n        }\n        ++i;\n    }\n")
    suffix = positive[inner_end + len("        }\n    }\n"):]
    yield "mutable-index-while-walk", pair_indices(positive[:inner_start] + while_loops + suffix)

    # Reacquire each record at each iteration. Each pointer reads flags and
    # link at their declared widths. Neither is carried into the next iteration.
    views = replace_one(positive, "            u32 ci = Nearobj_table[i].flags",
                        "            const NearRec *left = &Nearobj_table[i];\n"
                        "            const NearRec *right = &Nearobj_table[j];\n"
                        "            u32 ci = left->flags")
    views = replace_one(views, "Nearobj_table[j].flags", "right->flags")
    views = replace_one(views, "Nearobj_table[i].link ^ Nearobj_table[j].link", "left->link ^ right->link")
    yield "reacquire-both-records", pair_indices(views)

    # The frame differences use 16 bits. Subtract modulo 2^32 explicitly,
    # still reading the first timestamp after each opaque VSync call.
    timer = "(VSync(1) - Draw_timer_last[0])"
    if positive.count(timer) != 2:
        raise ValueError("timestamp sites changed")
    yield "unsigned-tick-difference", pair_indices(positive.replace(timer, "((u32)VSync(1) - (u32)Draw_timer_last[0])"))

    # Give the four halfwords one initializer after the guard. The inner and
    # outer loops share that one array throughout the pass.
    keep_init = "    keep[0] = keep[1] = keep[2] = keep[3] = 0;\n"
    scoped = replace_one(positive, "    s16 keep[4];\n", "")
    start = scoped.index(keep_init)
    end = scoped.index("    Draw_elapsed_pool50_or_nearobj_total", start)
    loops = scoped[start + len(keep_init):end]
    scoped = (scoped[:start] + "    {\n        s16 keep[4] = {0, 0, 0, 0};\n" +
              indent(loops, "    ") + "    }\n" + scoped[end:])
    yield "pass-scoped-keep-initializer", pair_indices(scoped)

def f116_walks(body):
    """Defined C forms of the pair walk, with the order of the VSync reads explicit."""
    from itertools import product

    head = body[:body.index("    u32 i, j;")]
    for state, visit, flags, links, history in product(
        ("indices", "named", "whole-pass"), ("for", "outer-do", "both-do"),
        ("members", "views", "mask-right"),
        ("xor", "bytes", "different-bits"), ("chain", "lazy", "init-loop"),
    ):
        if state == "indices":
            slots = "    u32 index[2];\n    s16 keep[4];"
            first, second, saved = "index[0]", "index[1]", "keep"
        elif state == "named":
            slots = "    struct { u32 first, second; } pair;\n    s16 keep[4];"
            first, second, saved = "pair.first", "pair.second", "keep"
        else:
            slots = "    struct { s16 keep[4]; u32 first, second; } pass;"
            first, second, saved = "pass.first", "pass.second", "pass.keep"

        declarations = [slots, "    u32 n;", "    s32 sample;"]
        if history == "lazy":
            declarations.append("    int first_hit = 1;")
        if history == "init-loop":
            declarations.append("    unsigned k;")

        lines = [head.rstrip(), *declarations, "",
                 "    Draw_timer_last[0] = VSync(1);",
                 "    Nearobj_pick_screen_centre();",
                 "    Nearobj_target = Nearobj_pick_nearest(D_800B51B0);",
                 "    n = Nearobj_count[0];", "    Nearobj_count[0] = 0;",
                 "    if (n < 2) {", "        return;", "    }",
                 "    sample = VSync(1);",
                 "    Draw_elapsed_pool48_or_nearobj_pick[0] = (u16)((u32)sample - (u32)Draw_timer_last[0]);"]
        clear = f"{saved}[0] = {saved}[1] = {saved}[2] = {saved}[3] = 0;"
        if history == "chain":
            lines.append("    " + clear)
        if history == "init-loop":
            lines.extend(["    for (k = 0; k < 4; ++k) {",
                          f"        {saved}[k] = 0;", "    }"])

        if visit == "for":
            lines.append(f"    for ({first} = 0; {first} < n - 1; ++{first}) {{")
        else:
            lines.extend([f"    {first} = 0;", "    do {"])
        if visit == "both-do":
            # On entry to an outer iteration first < n-1, including after a
            # callback. Thus first + 1 < n for the first inner iteration.
            lines.extend([f"        {second} = {first} + 1;", "        do {"])
        else:
            lines.append(f"        for ({second} = {first} + 1; {second} < n; ++{second}) {{")

        left, right = f"Nearobj_table[{first}].", f"Nearobj_table[{second}]."
        if flags == "views":
            lines.extend([f"            const NearRec *a = &Nearobj_table[{first}];",
                          f"            const NearRec *b = &Nearobj_table[{second}];"])
            left, right = "a->", "b->"
        lines.extend([f"            u32 ci = {left}flags >> 13;",
                      f"            u32 cj = {right}flags >> 13;"])
        permits = "((Nearobj_pair_class_masks[ci] << cj) & 0x80)"
        if flags == "mask-right":
            permits = "(Nearobj_pair_class_masks[ci] & (0x80u >> cj))"
        if links == "xor":
            different = f"(({left}link ^ {right}link) & 0xff000000u) != 0"
        elif links == "bytes":
            different = f"({left}link >> 24) != ({right}link >> 24)"
        else:
            different = f"({left}link & 0xff000000u) != ({right}link & 0xff000000u)"
        lines.append(f"            if ({permits} != 0 && {different}) {{")
        if history == "lazy":
            lines.extend(["                if (first_hit) {", "                    " + clear,
                          "                    first_hit = 0;", "                }"])
        lines.extend([f"                Nearobj_pair_collide(&{first}, &{second}, {saved});",
                      "            }"])
        if visit == "both-do":
            lines.extend([f"            ++{second};", f"        }} while ({second} < n);"])
        else:
            lines.append("        }")
        if visit == "for":
            lines.append("    }")
        else:
            lines.extend([f"        ++{first};", f"    }} while ({first} < n - 1);"])
        lines.extend(["    sample = VSync(1);",
                      "    Draw_elapsed_pool50_or_nearobj_total[0] = (u16)((u32)sample - (u32)Draw_timer_last[0]);", "}"])
        yield "/".join((state, visit, flags, links, history)), "\n".join(lines)
```

</details>

At `9260922646`, MJS `261204-101108-43d450` compiled 254 recipes. The best normal link from the historical flag-base control was 42 differing lines, score 1735, 428/416 B. Reading both fields through the declared records gave 48 lines, score 2175, 428/416 B. The counts in `f116-forms.tsv` use a fixed reference ELF. The three rebuilt comparisons are in `f116-normal-links.tsv`.

The call at 0x8003462C presents the addresses of the two mutable indices. At that point the third argument register still contains the first record's byte offset. The C callee requires a valid address for four halfwords at this interface. Changing the callee's prototype or borrowing an unrelated address would lose the fixture's write-through behavior. The next trials vary when the two indices escape to memory, how the flag halfwords are read, and how the common loop increment handles a callback that advances both indices.

<details>
<summary>Follow-up collision forms</summary>

```python
def f116_followup(body):
    from itertools import product
    from textwrap import indent

    base = dict(f116_forms(body))["pair-typed-flags"]
    names = ("pair[0]", "pair[1]")
    call = "Nearobj_pair_collide(&pair[0], &pair[1], keep);"
    preloop = base[:base.index("    for (")]
    tail = base[base.index("    Draw_elapsed_pool50_or_nearobj_total"):]
    clear = "keep[0] = keep[1] = keep[2] = keep[3] = 0;"
    field = [f"Nearobj_table[{index}].flags" for index in names]
    link = [f"Nearobj_table[{index}].link" for index in names]
    # Replace the two continue branches together. Each walk now owns exactly
    # one post-callback advance of the (possibly modified) inner index.
    action = """u32 ci = LEFT_FLAGS >> 13;
u32 cj = RIGHT_FLAGS >> 13;
if (((Nearobj_pair_class_masks[ci] << cj) & 0x80) != 0 &&
    ((LEFT_LINK ^ RIGHT_LINK) & 0xff000000u) != 0) {
    CALL
}"""

    for access, escape, walk in product(
        ("members", "copy-flags", "split-half", "class-byte", "two-records", "saved-indices"),
        ("both-live", "inner-copy", "outer-copy", "both-copy"),
        ("for", "first-then-inner", "advance-pair"),
    ):
        inner = action
        loads = ""
        fields, links = field.copy(), link.copy()
        if access == "copy-flags":
            # Nearobj_pair_records is the byte-array label at the first flags, not a
            # halfword array extending past the first NearRec.flags member.
            loads = """u16 first_flags, second_flags;
u32 ci, cj;
__builtin_memcpy(&first_flags, Nearobj_pair_records + pair[0] * sizeof(NearRec), sizeof(first_flags));
__builtin_memcpy(&second_flags, Nearobj_pair_records + pair[1] * sizeof(NearRec), sizeof(second_flags));
"""
            inner = inner.replace("u32 ci =", "ci =").replace("u32 cj =", "cj =")
            fields = ["first_flags", "second_flags"]
        elif access == "split-half":
            fields = [f"PS1_GET_BYTES_HALF(Nearobj_pair_records + {i} * sizeof(NearRec))" for i in names]
        elif access == "class-byte":
            # Same top three bits on this little-endian image. No second
            # object is accessed; the source byte lies in that flags halfword.
            for label, index in zip(("LEFT_FLAGS", "RIGHT_FLAGS"), names):
                inner = inner.replace(label + " >> 13", f"Nearobj_pair_records[1 + {index} * sizeof(NearRec)] >> 5")
        elif access == "two-records":
            loads = """const NearRec *first = &Nearobj_table[pair[0]];
const NearRec *second = &Nearobj_table[pair[1]];
"""
            fields = ["first->flags", "second->flags"]
            links = ["first->link", "second->link"]
        elif access == "saved-indices":
            loads = "u32 first = pair[0], second = pair[1];\n"
            fields = ["Nearobj_table[first].flags", "Nearobj_table[second].flags"]
            links = ["Nearobj_table[first].link", "Nearobj_table[second].link"]
        for label, value in zip(("LEFT_FLAGS", "RIGHT_FLAGS", "LEFT_LINK", "RIGHT_LINK"), fields + links):
            inner = inner.replace(label, value)

        passed = call
        if escape == "both-copy":
            passed = """u32 hit[2];
    hit[0] = pair[0];
    hit[1] = pair[1];
    Nearobj_pair_collide(&hit[0], &hit[1], keep);
    pair[0] = hit[0];
    pair[1] = hit[1];"""
        elif escape != "both-live":
            at = 1 if escape == "inner-copy" else 0
            passed = (f"u32 hit_index = {names[at]};\n    " +
                      call.replace("&" + names[at], "&hit_index") +
                      f"\n    {names[at]} = hit_index;")
        inner = loads + inner.replace("CALL", passed)
        if walk == "for":
            loops = ("    for (pair[0] = 0; pair[0] < n - 1; ++pair[0]) {\n"
                     "        for (pair[1] = pair[0] + 1; pair[1] < n; ++pair[1]) {\n" +
                     indent(inner, "            ") + "\n        }\n    }\n")
        elif walk == "first-then-inner":
            loops = ("    pair[0] = 0;\n    do {\n        pair[1] = pair[0] + 1;\n"
                     "        do {\n" + indent(inner, "            ") +
                     "\n        } while (++pair[1] < n);\n    } while (++pair[0] <= n - 2);\n")
        else:
            # n >= 2 on entry. After the callback both indices come from its
            # output; on an inner wrap the original for loop wraps as well.
            loops = ("    pair[0] = 0;\n    pair[1] = 1;\n    for (;;) {\n" +
                     indent(inner, "        ") +
                     "\n        if (++pair[1] >= n) {\n"
                     "            if (++pair[0] >= n - 1) {\n                break;\n            }\n"
                     "            pair[1] = pair[0] + 1;\n        }\n    }\n")
        include = '#include "ps1ops.h"\n' if access == "split-half" else ""
        yield "/".join((access, escape, walk)), include + preloop + loops + tail

    # Aggregate and block initializations still define all four halfwords for
    # an arbitrary first call and never reset them on an outer-loop advance.
    yield "clear-object", replace_one(base, clear, "__builtin_memset(keep, 0, sizeof(keep));")
    yield "declare-zero-history", replace_one(replace_one(base, "s16 keep[4];", "s16 keep[4] = {0};"), "    " + clear + "\n", "")
    yield "last-outer-index", replace_one(base, "pair[0] < n - 1", "pair[0] <= n - 2")
    yield "last-inner-index", replace_one(base, "pair[1] < n;", "pair[1] <= n - 1;")

    # The initialized history is a full eight-byte object. Its two adjacent
    # pairs here start at word-aligned offsets in a struct aligned by index[].
    state = base.replace("    u32 pair[2];", "    struct { u32 index[2]; s16 history[4]; } pass;")
    state = replace_one(state, "    s16 keep[4];\n", "")
    state = replace_one(state, clear, """PS1_SET_HALF_PAIR(keep[0], keep[1], 0, 0);
    PS1_SET_HALF_PAIR(keep[2], keep[3], 0, 0);""")
    state = state.replace("pair[", "pass.index[").replace("keep", "pass.history")
    yield "aligned-history-pairs", '#include "ps1ops.h"\n' + state

    # The filters may use the same first record until the next collision.
    # A collision can change both indices and the table, even if the index
    # value looks unchanged. Refresh only when there will be another pair.
    prefix = preloop + """    for (pair[0] = 0; pair[0] < n - 1; ++pair[0]) {
        pair[1] = pair[0] + 1;
        while (pair[1] < n) {
            const NearRec *first = &Nearobj_table[pair[0]];
            u32 permitted = Nearobj_pair_class_masks[first->flags >> 13];
            do {
                const NearRec *second = &Nearobj_table[pair[1]];
                if (((permitted << (second->flags >> 13)) & 0x80) &&
                    ((first->link ^ second->link) & 0xff000000u)) {
                    Nearobj_pair_collide(&pair[0], &pair[1], keep);
                    ++pair[1];
                    break;
                }
            } while (++pair[1] < n);
        }
    }
"""
    yield "refresh-first-after-collision", prefix + tail
```

</details>

## F219 · St19_sparks_step_draw

The same record's initializer, `St19_init_spark_phase_table`, declares the halfwords and the 32-byte counter area in `StgDialRec`. This gives x, y and z their actual widths and keeps all sixteen stride-two accesses inside one declared array. `St1a_draw_packet_row` makes the same four texture words from named corners, including the zero top coordinate. The four corners are each used twice. The live fourth halfword of the second vertex word follows `PS1_RESIDUE`, as in the retained 300-case fixture.

The historical seed uses Astra 8's packet-indexed diff. The other forms separate the updated counter used by the angle and size from the independent read for y after the second sine. Their texture expressions use the packet's actual UV, CLUT and page fields.

<details>
<summary>Indexed sparks, vertex copies and texture corners</summary>

```python
def f219_forms(body):
    from itertools import product

    no_comments = re.sub(r"[ \t]*/\*[^\n]*?\*/", "", body)
    old_phase = "(u8 *)rec + 0x28 + spark_index * 2"
    indexed = "counters[2 * spark_index]"
    seed = replace_one(no_comments, "    for (spark_index", "    u8 *counters = (u8 *)rec + 0x28;\n    for (spark_index")
    seed = replace_one(seed, "spark_index++)", ")")
    seed = replace_one(seed, old_phase, "counters + 2 * spark_index")
    seed = replace_one(seed, "((*spark_counter >> 3)", "((" + indexed + " >> 3)")
    seed = replace_one(seed, "counter_value = *spark_counter;", "counter_value = " + indexed + ";")
    seed = replace_one(seed, "= rec->f1C +", "= (u16)rec->f1C +")
    seed = replace_one(seed, "vertex_words[2] = *(u16 *)&rec->f20;",
                       "__builtin_memcpy(&vertex_words[2], &rec->f20, sizeof(vertex_words[2]));")
    seed = replace_one(seed, "*(u16 *)((u8 *)rec + 0x1E) - (*spark_counter << 2);",
                       "PS1_GET_WORD_HI_U16(rec->f1C) - (" + indexed + " << 2);\n        ++spark_index;")
    color = "((u32)shade << 16) | ((u32)shade << 8) | 0x2E000000 | shade"
    seed = replace_one(seed, "shade &= 0xFF;", "shade &= 0xFF;\n        shade = 0x2E000000u | (shade << 8) | (shade << 16) | shade;")
    seed = replace_one(seed, color, "shade")
    for i in (0, 2):
        seed = replace_one(seed, f"*(u32 *)&vertex_words[{i}]", f"PS1_GET_HALF_PAIR_WORD(vertex_words[{i}], vertex_words[{i+1}])")
    include = '#include "ps1ops.h"\n'
    yield "historical/astra8-packet-indexed", include + seed

    base = """void St19_sparks_step_draw(StgRec *rec) {
    StgDialRec *dial = (StgDialRec *)rec;
    u8 *counters = dial->pad28;
    INDEX_DECL
    UV_DECL
    VERTEX_DECL
    PS1_RESIDUE(vertex.pad);
    LOOP {
        u8 *write_phase = WRITE_PHASE;
        u8 *phase;
        s32 shade, radius;
        u32 counter_value;
        EXTENT_DECL
        u32 *pkt;
        if (*write_phase < 0x80) {
            *write_phase = *write_phase + 1;
        } else {
            *write_phase = 0;
        }
        phase = READ_PHASE;
        shade = 0x40 - ((*phase >> 3) << 2);
        radius = ((rsin(((u8)dial->f0E & 0x7F) << 5) * 0x3C) >> 12) + 0x50;
        counter_value = *phase;
        EXTENT_SAVE
        vertex.vx = dial->f1C + ((rsin(counter_value << 3) * (u16)radius) >> 12);
        vertex.vz = dial->f20;
        ADVANCE
        vertex.vy = dial->f1E - (*phase << 2);
        pkt = Effect_take_sprite_primitive();
        shade &= 0xFF;
        PACKET
    }
}"""
    xy = "pkt[2] = PS1_GET_HALF_PAIR_WORD(vertex.vx, vertex.vy);"
    zw = "pkt[4] = PS1_GET_HALF_PAIR_WORD(vertex.vz, vertex.pad);"
    uv_values = {
        "literal": ("", ("0x3D480040", "0x2E005F", "0x1F40", "0x1F5F")),
        "corners": ("u8 left = 0x40, right = 0x5F, bottom = 0x1F; u32 top = 0;",
                    ("0x3D480000 | (top << 8) | left", "0x2E0000 | (top << 8) | right",
                     "((u32)bottom << 8) | left", "((u32)bottom << 8) | right")),
        "corner-span": ("u8 left = 0x40, top = 0;",
                        ("0x3D480000 | ((u32)top << 8) | left", "0x2E0000 | ((u32)top << 8) | (left + 31)",
                         "((u32)(top + 31) << 8) | left", "((u32)(top + 31) << 8) | (left + 31)")),
        "packed-corner": ("u32 top = 0; u16 bottom_right = 0x1F5F;",
                          ("0x3D480040 | (top << 8)", "0x2E005F | (top << 8)", "0x1F40", "bottom_right")),
    }
    size_value = "(counter_value >> 1) + 0x14"
    for texture, walk, extent, vertex_copy, order in product(
        uv_values, ("reindex", "alias", "cursor", "end-pointer"), ("late", "word", "half"),
        ("two-pairs", "copy", "split-xy"), ("color-first", "uv-first"),
    ):
        declaration, corners = uv_values[texture]
        if walk == "end-pointer":
            index_decl, loop, access, advance = "", "for (; counters < dial->pad28 + sizeof(dial->pad28); )", "counters", "counters += 2;"
        elif walk == "cursor":
            index_decl, loop, access, advance = "u8 index;", "for (index = 0; index < 16; ++index)", "counters", "counters += 2;"
        else:
            index_decl, loop, access, advance = "u8 index;", "for (index = 0; index < 16; )", "&counters[2 * index]", "++index;"
        extent_decl = {"late": "", "word": "u32 size;", "half": "u16 size;"}[extent]
        save = "" if extent == "late" else "size = " + size_value + ";"
        size = "(u16)(" + size_value + ")" if extent == "late" else "(u16)size"
        writes = [f"pkt[{i}] = {val};" for i, val in zip((3, 5, 7, 9), corners)]
        color_store = "pkt[1] = ((u32)shade << 16) | (((u32)shade << 8) | 0x2E000000) | shade;"
        xword, zword = xy, zw
        if vertex_copy == "copy":
            xword = "__builtin_memcpy(&pkt[2], &vertex, sizeof(u32));"
            zword = "__builtin_memcpy(&pkt[4], (const u8 *)&vertex + sizeof(u32), sizeof(u32));"
        elif vertex_copy == "split-xy":
            xword = "pkt[2] = (u16)vertex.vx | ((u32)(u16)vertex.vy << 16);"
        writes.insert(0 if order == "color-first" else 1, color_store)
        if order == "color-first":
            writes.extend([xword, zword, f"pkt[6] = {size};", "pkt[8] = 0;"])
        else:
            writes.extend([f"pkt[6] = {size};", "pkt[8] = 0;", xword, zword])
        substitutions = dict(INDEX_DECL=index_decl, UV_DECL=declaration, VERTEX_DECL="SVECTOR vertex;",
                             LOOP=loop, WRITE_PHASE=access, READ_PHASE="write_phase" if walk == "alias" else access,
                             EXTENT_DECL=extent_decl, EXTENT_SAVE=save, ADVANCE=advance, PACKET="\n        ".join(writes))
        variant = base
        for marker, replacement in substitutions.items():
            variant = variant.replace(marker, replacement)
        yield "/".join((texture, walk, extent, vertex_copy, order)), include + variant
```

</details>

## F226 and F227 · Scaled motion

The two routines initialize and pass the same five matrix words to the rotation and scale calls. The spinning effect in the same unit already expresses both views with `St1aSpinDraw.transform`. The trials compare it with the shot's named matrix and saved position. On the alternate launch path both signed halfword products fit in a word. The coefficient is read separately for each axis.

The step routine writes the low half of the new fixed Y to the active position before writing the final high half to the active and saved positions. There is no intervening callback. The fixture checks the visible position at the next call. The trials preserve both writes, examine the high-half loads, and keep signed scale validation separate from the unsigned follow limit.

<details>
<summary>Source recipes for both motion states</summary>

```python
from itertools import product


def scaled_draw(source, view):
    raw = "(MATRIX *)((u8 *)record+0x8C)"
    if view == "shot":
        return source.replace(raw, "&((StgChaseShot *)record)->f8C")
    if view == "draw":
        source = replace_one(source, "    VECTOR scale;",
                             "    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)record + 0x88);\n    VECTOR scale;")
        for index, field in enumerate(("f8C", "f90", "f94", "f98", "f9C")):
            source = replace_one(source, f"record->{field}=", f"draw->transform.words[{index}]=")
        return source.replace(raw, "&draw->transform.matrix")
    return source


def f226_forms(body):
    x_slot = "*(s16 *)((u8 *)record+0xAC)"
    alternate = "record->vel_x=(s32)((u32)(s32)record->vel_x*(u32)(s32)D_801330F4[0])>>8;"
    after_x = replace_one(body, "record->vel_y=0;\n        " + alternate, alternate + "\n        record->vel_y=0;")
    saved = after_x.replace(x_slot, "((StgChaseShot *)record)->fAC.x")
    saved = saved.replace("record->fAE=", "((StgChaseShot *)record)->fAC.y=")
    saved = saved.replace("record->fB0=", "((StgChaseShot *)record)->fAC.z=")
    yield "historical/alternate-launch", scaled_draw(saved, "shot")
    for view, clear, velocity, normal in product(
        ("raw", "shot", "draw"), ("word", "fields"), ("unsigned", "signed", "coefficient"),
        ("separate", "byte-offset", "saved-mode"),
    ):
        source = scaled_draw(saved, view)
        if clear == "fields":
            source = source.replace("*(u32 *)((u8 *)record+0xBC)=0",
                                    "STG_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0)")
            source = source.replace("*(u32 *)((u8 *)record+0xC8)=0",
                                    "STG_SET_HALF_BYTE_BYTE(record->fC8, record->fCA, record->fCB, 0, 0, 0)")
        if velocity != "unsigned":
            if velocity == "coefficient":
                source = replace_one(source, "    } else {\n        record->vel_x",
                                     "    } else {\n        s32 coefficient = D_801330F4[0];\n        record->vel_x")
                source = replace_one(source, "        record->vel_z=(s32)",
                                     "        coefficient = D_801330F4[0];\n        record->vel_z=(s32)")
            factor = "coefficient" if velocity == "coefficient" else "D_801330F4[0]"
            for axis in ("x", "z"):
                source = replace_one(source, f"(s32)((u32)(s32)record->vel_{axis}*(u32)(s32)D_801330F4[0])",
                                     f"(record->vel_{axis} * {factor})")
        if normal != "separate":
            source = replace_one(source, "    VECTOR scale;", "    u32 mode;\n    VECTOR scale;")
            source = replace_one(source, "        record->f02=0x32;", "        mode = record->f03;\n        record->f02=0x32;")
            if normal == "byte-offset":
                source = replace_one(source, "mode = record->f03;", "mode = record->f03 * 2;")
                source = source.replace("+record->f03*2)", "+mode)")
            else:
                source = source.replace("+record->f03*2)", "+mode*2)")
        yield "/".join((view, clear, velocity, normal)), source


def f227_forms(body):
    fix = "((StgMove *)record)->fix"
    saved_x = "*(s16 *)((u8 *)record+0xAC)"
    update = f"{fix}.y=(u32){fix}.y+(u32)(record->vel_y*1024);"
    old_y = f"position->y=(u32){fix}.y>>16;"
    size = "record->f6E=(u16)record->f6E+0x100;"
    seed = replace_one(body, old_y, f"{{ s32 y = {fix}.y; position->y = y >> 16; }}")
    yield "historical/reload-fixed-height", replace_one(seed, "record->fAE=position->y;", f"record->fAE={fix}.y >> 16;")
    for height, view, limit_form, magnitude in product(
        ("word", "halfword", "sample-xz", "sample-xyz"), ("raw", "shot", "draw"),
        ("branch", "ordered"), ("chain", "after-rotate"),
    ):
        source = scaled_draw(body, view)
        source = replace_one(source, update, "position->y = " + update)
        source = replace_one(source, "    " + old_y + "\n", "")
        def high(axis):
            return (f"(u32){fix}.{axis}>>16" if height == "word"
                    else f"PS1_GET_WORD_HI_U16({fix}.{axis})")
        if height.startswith("sample"):
            source = replace_one(source, "    StgFx *effect;", "    u16 x, z;\n    StgFx *effect;")
            source = replace_one(source, "    position->y = " + update,
                                 f"    x = {high('x')}; z = {high('z')};\n    position->y = " + update)
        for axis in ("x", "z"):
            source = replace_one(source, f"position->{axis}=(u32){fix}.{axis}>>16",
                                 f"position->{axis}=" + (axis if height.startswith("sample") else high(axis)))
        source = replace_one(source, "    record->fAE=position->y;\n    " + size,
                             "    " + size + "\n    record->fAE=position->y=" + high("y") + ";")
        if height == "sample-xyz":
            source = replace_one(source, "    u16 x, z;", "    u16 x, y, z;")
            source = replace_one(source, "    " + saved_x + "=", f"    y = {high('y')};\n    {saved_x}=")
            source = replace_one(source, "record->fAE=position->y=" + high("y"), "record->fAE=position->y=y")
        if view != "raw":
            for old, axis in ((saved_x, "x"), ("record->fAE", "y"), ("record->fB0", "z")):
                source = source.replace(old + "=", f"((StgChaseShot *)record)->fAC.{axis}=")
        if limit_form == "ordered":
            source = replace_one(source, "follow_limit=Game_stage_mode[0]>=2 ? 0x900u:0x800u;",
                                 "follow_limit = 0x800;\n        if (Game_stage_mode[0] >= 2) follow_limit = 0x900;")
        if magnitude == "after-rotate":
            source = replace_one(source, "scale.vx=scale.vy=scale.vz=record->f6E;",
                                 "{ s32 magnitude = record->f6E; scale.vy=magnitude; scale.vz=magnitude; scale.vx=magnitude; }")
        yield "/".join((height, view, limit_form, magnitude)), source
```

</details>

## F234 · Owner orbit sprite

Each trig call can change the effect's selectors. The signed geometry index is read after each call. The texture selector is needed twice and the two alternate scene checks can observe different halfwords. At full brightness the shade exceeds 255. Each packing below uses bitwise OR for all three channels so overlapping bits never carry into the next channel.

<details>
<summary>Source recipes for the orbit sprite</summary>

```python
def f234_forms(body):
    start = body.index("    if ((u16)(scene -")
    alternate = "sprite->f26 = *PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4);"
    scene = "*(u16 *)(D_800C4C48 + 8)"
    seed = body[:start] + f"""    if (scene == 0x1B00) {{
        {alternate}
        scene = {scene};
    }}
    if (scene == 0x1C00) {{
        {alternate}
    }}
}}"""
    geometry = "(s8)sprite->f0E * 8"
    cosine = "offset = rcos(angle);"
    seed = replace_one(seed, "    u32 shade;", "    s32 geometry;\n    u32 shade;")
    head, tail = seed.split(cosine)
    historical = head + cosine + "\n    geometry = " + geometry + ";" + tail.replace(geometry, "geometry")
    yield "historical/geometry-after-cosine", historical
    default = "sprite->f26 = *PS1_P(u32, PS1_A(D_80138DC8) + (s8)sprite->f0D * 4);"
    shade = "0x2E000000u | shade | (shade << 8) | (shade << 16)"
    for sample, packet, color, scene_read in product(
        ("cosine", "separate", "each-trig"), ("inline", "saved-texture", "texture-and-u"),
        ("high-first", "tripled", "partial", "original"), ("scene-bytes", "scene-scalar"),
    ):
        source = historical if sample == "cosine" else seed
        if sample == "each-trig":
            for call in ("offset = rsin(angle);", cosine):
                source = replace_one(source, call, call + "\n    geometry = " + geometry + ";")
            source = source.replace("PS1_A(D_80138DEA) + " + geometry, "PS1_A(D_80138DEA) + geometry")
            source = source.replace("PS1_A(D_80138DEC) + " + geometry, "PS1_A(D_80138DEC) + geometry")
        if packet != "inline":
            source = replace_one(source, "    u16 scene;", "    s32 texture_offset;\n    u16 scene;")
            source = replace_one(source, "    sprite->f24 =", "    texture_offset = (s8)sprite->f0D * 4;\n    sprite->f24 =")
            source = replace_one(source, default, default.replace("(s8)sprite->f0D * 4", "texture_offset"))
            if packet == "texture-and-u":
                source = replace_one(source, "    s32 texture_offset;", "    s32 texture_offset, uv_offset;")
                source = replace_one(source, "    sprite->f20 += offset;",
                                     "    uv_offset = sprite->f0F * 2;\n    sprite->f20 += offset;")
                source = replace_one(source, "PS1_A(D_80138D6C) + sprite->f0F * 2", "PS1_A(D_80138D6C) + uv_offset")
        if color == "tripled":
            source = replace_one(source, "sprite->f0B * 6u;", "sprite->f0B * 3u;")
            source = replace_one(source, shade, "(shade << 17) | ((shade << 9) | 0x2E000000u) | (shade << 1)")
        elif color == "partial":
            source = replace_one(source, "    u32 shade;", "    u32 shade, command;")
            source = replace_one(source, "    sprite->f18 =", "    command = 0x2E000000u | (shade << 8);\n    sprite->f18 =")
            source = replace_one(source, shade, "(shade << 16) | command | shade")
        elif color == "high-first":
            source = replace_one(source, shade, "(shade << 16) | ((shade << 8) | 0x2E000000u) | shade")
        if scene_read == "scene-bytes":
            source = '#include "ps1ops.h"\n' + source.replace(scene, "PS1_GET_BYTES_HALF(D_800C4C48 + 8)")
        yield "/".join((sample, packet, color, scene_read)), source
```

</details>

## F156 · St06 intro

States zero, one and two can converge on the state advance in case four. An advance after an external call always reloads the state, which the callback can change. Case three increments a little-endian unsigned word spanning four header bytes. The player fields at offsets eight and nine have independent linker names in the st06 declarations. Both spawn arguments derive from the same script address.

<details>
<summary>Source recipes for the intro states</summary>

```python
def f156_forms(body):
    word = "*(u32 *)((u8 *)rec + 0xC) /* PS1-layout */"
    fields = "rec->f0C, rec->f0D, rec->f0E, rec->f0F"
    tick = word + " += 1;\n        if (" + word + " == 0x20)"
    skip = "Scene_check_skip_request() && rec->state == 1 && !Fade_timer && !D_80098788"
    scripts = "Stg_run_row_handler((StgHdlRec *)rec);\n            Camera_step_scene_script();\n            Scene_step_script_record();"
    case4 = body[body.index("    case 4:"):body.index("    case 5:")]
    inverted = replace_one(body, "if (Cd_is_reading()) {", "if (!Cd_is_reading()) break;\n        {")
    yield "historical/inverted-cd", inverted
    for branch, timer, player, spawn in product(
        ("independent", "advance", "negative-skip", "return"), ("packed", "copy", "raw"),
        ("record", "mode-symbols"), ("separate", "shared-address"),
    ):
        source = inverted
        if timer != "raw":
            source = replace_one(source, "    switch (", "    u32 ticks;\n    switch (")
            if timer == "packed":
                source = replace_one(source, word + " = 0", "PS1_SET_BYTE_QUAD_WORD(" + fields + ", 0)")
                clock = "ticks = PS1_GET_BYTE_QUAD_WORD(" + fields + ") + 1;\n        PS1_SET_BYTE_QUAD_WORD(" + fields + ", ticks);"
            else:
                address = "(u8 *)rec + 0xC"
                store = "__builtin_memcpy(" + address + ", &ticks, sizeof(ticks))"
                source = replace_one(source, word + " = 0", "ticks = 0; " + store)
                clock = "__builtin_memcpy(&ticks, " + address + ", sizeof(ticks));\n        ++ticks;\n        " + store + ";"
            source = replace_one(source, tick, clock + "\n        if (ticks == 0x20)")
        if player == "mode-symbols":
            source = source.replace("player->kind = 3;", "D_800B51B8 = 3;")
            source = source.replace("player->f09", "D_800B51B9")
        if spawn == "shared-address":
            source = replace_one(source, "    switch (", "    u8 *spawn;\n    switch (")
            source = replace_one(source, "            Scene_spawn_record(St06_intro_spawn_records);",
                                 "            spawn = St06_intro_spawn_records;\n            Scene_spawn_record(spawn);")
            source = replace_one(source, "PS1_A(St06_intro_spawn_records) + 0x28", "PS1_A(spawn) + 0x28")
        if branch == "advance":
            before, after = source.split("    case 3:")
            before = before.replace("rec->f04++;", "goto advance;")
            source = before + "    case 3:" + after
            replacement = ("    case 4:\n        if (rec->f08 != 0xFF) {\n"
                           "            if (!(" + skip + ")) {\n                " + scripts + "\n                break;\n            }\n"
                           "            Fade_start_task(10);\n        }\n    advance:\n        rec->f04++;\n        break;\n")
            source = replace_one(source, case4, replacement)
        elif branch == "negative-skip":
            replacement = ("    case 4:\n        if (rec->f08 != 0xFF) {\n"
                           "            if (!Scene_check_skip_request() || rec->state != 1 || Fade_timer || D_80098788) {\n"
                           "                " + scripts + "\n                break;\n            }\n"
                           "            Fade_start_task(10);\n        }\n        rec->f04++;\n        break;\n")
            source = replace_one(source, case4, replacement)
        elif branch == "return":
            source = source.replace("break;", "return;")
        yield "/".join((branch, timer, player, spawn)), source

    # States 0 and 1 jump to the same advance as the skip branch in state
    # 4. The three script calls follow that advance in the linked target.
    for layout, player, skip_shape, phase in product(
        ("advance-first", "direct-return"), ("fields", "entry-aliases", "entry-and-exit"),
        ("chain", "individual"), ("inline", "read-after-call"),
    ):
        source = inverted
        before, after = source.split("    case 3:")
        before = before.replace("rec->f04++;", "goto advance;")
        source = before + "    case 3:" + after
        checks = ("            if (!(" + skip + ")) goto scripts;\n" if skip_shape == "chain" else
                  "            if (!Scene_check_skip_request()) goto scripts;\n"
                  "            if (rec->state != 1) goto scripts;\n"
                  "            if (Fade_timer) goto scripts;\n"
                  "            if (D_80098788) goto scripts;\n")
        case = ("    case 4:\n        if (rec->f08 != 0xFF) {\n" + checks +
                "            Fade_start_task(10);\n        }\n    advance:\n"
                "        rec->f04++;\n        break;\n    scripts:\n        " + scripts + "\n        break;\n")
        source = replace_one(source, case4, case)
        if layout == "direct-return":
            source = source.replace("break;", "return;")
        source = source.replace(word + " = 0", "PS1_SET_BYTE_QUAD_WORD(" + fields + ", 0)")
        source = replace_one(source, "    switch (", "    u32 ticks;\n    switch (")
        source = replace_one(source, tick, "ticks = PS1_GET_BYTE_QUAD_WORD(" + fields + ") + 1;\n"
                             "        PS1_SET_BYTE_QUAD_WORD(" + fields + ", ticks);\n        if (ticks == 0x20)")
        if player != "fields":
            source = source.replace("player->kind = 3;", "D_800B51B8 = 3;")
            source = source.replace("player->f09 = 0;", "D_800B51B9 = 0;")
            if player == "entry-and-exit":
                source = source.replace("player->f09++;", "D_800B51B9++;")
            source = source.replace("player->f00 ^= 2;", "((PL_WORK *)D_800B51B0)->f00 ^= 2;")
        if phase == "read-after-call":
            source = replace_one(source, "    u32 ticks;", "    u32 ticks, next_phase;")
            old = "        PS1_SET_BYTE_QUAD_WORD(" + fields + ", 0);\n            goto advance;"
            new = ("        next_phase = rec->f04 + 1;\n            PS1_SET_BYTE_QUAD_WORD(" +
                   fields + ", 0);\n            rec->f04 = next_phase;")
            source = replace_one(source, old, new)
        yield "/".join((layout, player, skip_shape, phase)), source
```

</details>

## F153 · Timed-trial gate crossing

The gate width is one plus an unsigned byte, in units of 64. Both midpoint calculations stay signed. Each crossing difference wraps to 16 bits before testing its sign. Arriving at the line with a nonzero previous difference does not count as a crossing. The signed gate ordinal only changes on a hit at the expected index.

<details>
<summary>Source recipes for the gate walk</summary>

```python
def f153_forms(body):
    crossing = "if ((s16)a * b < 0 || (s16)a == 0)\n            break;"
    yield "historical/split-product", replace_one(body, crossing,
        "if ((s16)a * b < 0) break;\n        if ((s16)a == 0) break;")
    for walk, band, cross, finish in product(
        ("record", "indexed", "details", "sample-z"), ("bounds", "distance", "width"),
        ("product", "signed", "strict-opposite"), ("next", "ordered"),
    ):
        source = body
        if walk == "indexed":
            source = replace_one(source, "Ent6 *e = ", "Ent6 *e;\n    Ent6 *gates = ")
            source = replace_one(source, "for (i = 0; ; i++, e++) {", "for (i = 0; ; i++) {\n        e = &gates[i];")
        elif walk == "details":
            types = ("    typedef struct { s16 z; u8 sub, flat; } GateDetails;\n"
                     "    typedef struct { s16 x; GateDetails details; } Gate;\n"
                     "    PS1_LAYOUT(Gate, 6);\n")
            source = replace_one(source, "    PL_WORK *pl", types + "    PL_WORK *pl")
            source = source.replace("Ent6", "Gate")
            source = replace_one(source, "        xs = e->x;",
                                 "        const GateDetails *details = &e->details;\n        xs = e->x;")
            source = source.replace("e->sub", "details->sub").replace("e->flat", "details->flat")
            source = source.replace("e->z", "details->z")
        elif walk == "sample-z":
            source = replace_one(source, "        xs = e->x;", "        s16 z;\n        xs = e->x;")
            source = source.replace("e->z", "z")
            source = replace_one(source, "        n = e->sub + 1;", "        z = e->z;\n        n = e->sub + 1;")
        if band == "width":
            source = source.replace("n * 64", "n")
            member = "details->sub" if walk == "details" else "e->sub"
            source = replace_one(source, "n = " + member + " + 1;", "n = (" + member + " + 1) * 64;")
        elif band == "distance":
            for center in ({"record":"e->z", "indexed":"e->z", "details":"details->z", "sample-z":"z"}[walk], "xs"):
                old = f"{center} + n * 64 < mid || mid < {center} - n * 64"
                source = replace_one(source, old, f"mid - {center} > n * 64 || {center} - mid > n * 64")
        if cross == "signed":
            source = replace_one(source, "s32 n, a, mid;", "s16 a;\n    s32 n, mid;")
            source = replace_one(source, crossing, "if (a * b < 0 || a == 0) break;")
        elif cross == "strict-opposite":
            source = replace_one(source, crossing, "if ((s16)a == 0 || ((s16)a < 0 && b > 0) || ((s16)a > 0 && b < 0)) break;")
        if finish == "ordered":
            source = replace_one(source, "return e[1].x != 0 ? 3 : 2;", "if (e[1].x == 0) return 2;\n    return 3;")
        yield "/".join((walk, band, cross, finish)), source
```

</details>

## F120 · Actor pool distances

This row was opened last. The three pool sizes and record strides differ. A player snapshot lives through all three walks, and each record has a distance word for each of the two player slots. A difference of signed halfwords is halved before squaring. Each square fits in a signed word, while the sum requires an unsigned word. A sum equal to the cutoff is retained. The trials keep the flag expression from all three original loops.

<details>
<summary>Source recipes for the player and pool walks</summary>

```python
def f120_forms(body):
    player_decl = "PL_WORK *players = (PL_WORK *)D_800B51B0;"
    outer = "for (p = 0; p < 2; ++p)"
    snapshot = "StgPos at = players[p].pos;"
    cutoff = "if (d > 0x10000000) r->distance[p] = -1;\n                    else r->distance[p] = d << 2;"
    for walk, player, square, store in product(
        ("down", "up", "remaining", "index"), ("slot-bytes", "player-pointer", "position-address"),
        ("sum", "x-square", "magnitude"), ("branches", "in-range", "selected"),
    ):
        source = body
        if player == "slot-bytes":
            source = replace_one(source, player_decl, "u32 player_offset = 0;")
            source = replace_one(source, outer, "for (p = 0; p < 2; ++p, player_offset += sizeof(PL_WORK))")
            source = replace_one(source, snapshot, "StgPos at = ((PL_WORK *)(D_800B51B0 + player_offset))->pos;")
        elif player == "player-pointer":
            source = replace_one(source, outer, "for (p = 0; p < 2; ++p, ++players)")
            source = replace_one(source, snapshot, "StgPos at = players->pos;")
        else:
            source = replace_one(source, player_decl, "u32 player_offset = 0;")
            source = replace_one(source, outer, "for (p = 0; p < 2; ++p, player_offset += sizeof(PL_WORK))")
            source = replace_one(source, snapshot, "StgPos at = *PS1_P(StgPos, PS1_A(D_800B51C4) + player_offset);")
        for count in (16, 4, 32):
            loop = f"for (i = 0; i < {count}; i++)"
            if walk == "down":
                source = replace_one(source, loop, f"for (i = {count}; i != 0; --i)")
            elif walk == "remaining":
                source = replace_one(source, loop, f"i = {count};\n            while (i-- != 0)")
            elif walk == "index":
                source = replace_one(source, f"Pool{count} *r = next++;", f"Pool{count} *r = &next[i];")
        if square == "x-square":
            source = source.replace("                    s32 dz =", "                    u32 d = (u32)(dx * dx);\n                    s32 dz =")
            source = source.replace("u32 d = (u32)(dx * dx) + (u32)(dz * dz);", "d += (u32)(dz * dz);")
        elif square == "magnitude":
            source = source.replace("u32 d = (u32)(dx * dx) + (u32)(dz * dz);",
                                    "u32 d;\n                    dx *= dx; dz *= dz;\n                    d = (u32)dx + (u32)dz;")
        if store == "in-range":
            source = source.replace(cutoff, "if (d <= 0x10000000u) r->distance[p] = d << 2;\n                    else r->distance[p] = -1;")
        elif store == "selected":
            source = source.replace(cutoff, "r->distance[p] = d > 0x10000000u ? (u32)-1 : d << 2;")
        yield "/".join((walk, player, square, store)), source
```

</details>

### F219 follow-up after the 21-line link

The register holding the spark size is live across the second sine in the original. The shade and four texture corners become full packet words after allocation. The trials compute the size from the sample that feeds that sine, keep the final counter read for Y after the call, and move complete, independent packet stores. All candidate packet indices refer to distinct words of the primitive returned by the allocator.

```python
def f219_packet(body):
    title = "corners/reindex/late/two-pairs/color-first"
    seed = next(source for label, source in f219_forms(body) if label == title)
    first = "pkt[1] = ((u32)shade << 16) | (((u32)shade << 8) | 0x2E000000) | shade;"
    uleft = "pkt[3] = 0x3D480000 | (top << 8) | left;"
    uright = "pkt[5] = 0x2E0000 | (top << 8) | right;"
    extent = "(counter_value >> 1) + 0x14"
    for dimension, colors, slots, phase_index in product(
        ("half", "signed-half", "full", "shift"), ("material", "high", "components", "after-uv"),
        ("uv-color", "color-uv", "staged"), ("index", "offset-first"),
    ):
        source = seed
        ctype = {"half":"u16", "signed-half":"s16", "full":"s32", "shift":"u32"}[dimension]
        source = replace_one(source, "u32 counter_value;", f"u32 counter_value;\n        {ctype} size;\n        u32 color;")
        source = replace_one(source, f"(u16)({extent})", "(u16)size")
        source = replace_one(source, "counter_value = *phase;", "counter_value = *phase;\n        size = " +
                             ("counter_value >> 1; size += 0x14;" if dimension == "shift" else extent + ";"))
        if phase_index == "offset-first":
            source = source.replace("&counters[2 * index]", "2 * index + counters")
        calculations = {
            "material": "color = ((u32)shade << 16) | (((u32)shade << 8) | 0x2E000000u) | (u32)shade;",
            "high": "color = (u32)shade << 16; color |= ((u32)shade << 8) | 0x2E000000u; color |= shade;",
            "components": "color = 0x2E000000u | ((u32)shade << 8); color = ((u32)shade << 16) | color; color |= shade;",
            "after-uv": "color = (u32)shade | ((u32)shade << 16) | (((u32)shade << 8) | 0x2E000000u);",
        }
        source = replace_one(source, first + "\n        " + uleft + "\n        " + uright, "PACKET_HEAD")
        instructions = [calculations[colors], uleft, "pkt[1] = color;", uright]
        if slots == "color-uv":
            instructions[1:3] = instructions[1:3][::-1]
        elif slots == "staged":
            source = replace_one(source, "u32 color;", "u32 color, first_uv, second_uv;")
            instructions = [calculations[colors], uleft.replace("pkt[3]", "first_uv"), "pkt[3] = first_uv;",
                            uright.replace("pkt[5]", "second_uv"), "pkt[1] = color;", "pkt[5] = second_uv;"]
        if colors == "after-uv" and slots == "uv-color":
            instructions[0:2] = instructions[0:2][::-1]
        source = replace_one(source, "PACKET_HEAD", "\n        ".join(instructions))
        yield "/".join((dimension, colors, slots, phase_index)), source
```

### F153 follow-up on the two gate cursors

The original advances both its six-byte entry pointer and a second address starting at the entry's Z halfword. The latter supplies Z, the width byte and the direction byte. The address form below steps a PS1 address through that same packed list. The indexed form instead finds the tail from the course's first entry and the gate ordinal. Both keep the X sentinel check ahead of all tail loads. A zero final difference is a hit only when the previous difference was also zero.

```python
def f153_cursors(body):
    loop = "for (i = 0; ; i++, e++) {"
    member = "St05_timed_trial_courses[(s8)r->f0F].list"
    crossing = "if ((s16)a * b < 0 || (s16)a == 0)\n            break;"
    types = ("    typedef struct { s16 z; u8 sub, flat; } GateTail;\n"
             "    typedef struct { s16 x; GateTail tail; } GateRow;\n"
             "    PS1_LAYOUT(GateRow, 6);\n")
    for cursor, difference, width, termination in product(
        ("ps1-tail", "indexed-tail", "ordinal-x", "field-address"),
        ("signed16", "signed32", "point-pair", "projections"),
        ("both", "once"), ("break", "hit-label", "saved-result"),
    ):
        s = replace_one(body, "    PL_WORK *pl", types + "    PL_WORK *pl")
        s = s.replace("Ent6", "GateRow")
        if cursor == "ps1-tail":
            s = replace_one(s, "    StgPos *pos", "    u32 tail = PS1_A(e) + STG_OFF(GateRow, tail);\n    StgPos *pos")
            traversal = "for (i = 0; ; ++i, tail += sizeof(*e), ++e) {\n        const GateTail *detail = PS1_P(GateTail, tail);"
        elif cursor == "indexed-tail":
            s = replace_one(s, "    StgPos *pos", "    const GateRow *gates = e;\n    StgPos *pos")
            traversal = "for (i = 0; ; ++i, ++e) {\n        const GateTail *detail = &gates[i].tail;"
        elif cursor == "ordinal-x":
            s = replace_one(s, "    StgPos *pos", "    const GateRow *gates = e;\n    StgPos *pos")
            s = replace_one(s, "xs = e->x;", "xs = gates[i].x;")
            s = replace_one(s, "e[1].x", "gates[i+1].x")
            traversal = "for (i = 0; ; ++i, ++e) {\n        const GateTail *detail = &e->tail;"
        else:
            s = replace_one(s, "    GateRow *e = PS1_P(GateRow, " + member + ");",
                            "    u32 entry = " + member + ";\n    GateRow *e;")
            traversal = ("for (i = 0; ; ++i, entry += sizeof(*e)) {\n"
                         "        const GateTail *detail = PS1_P(GateTail, entry + STG_OFF(GateRow, tail));\n"
                         "        e = PS1_P(GateRow, entry);")
        assignment = re.search(r"const GateTail \*detail = ([^;]+);", traversal)
        traversal = traversal.replace(assignment[0], "const GateTail *detail;")
        s = replace_one(s, loop, traversal)
        s = replace_one(s, "        n = e->sub", "        detail = " + assignment[1] + ";\n        n = e->sub")
        for field in ("z", "sub", "flat"):
            s = s.replace("e->" + field, "detail->" + field)
        if width == "once":
            s = s.replace("n * 64", "n")
            s = replace_one(s, "n = detail->sub + 1;", "n = (detail->sub + 1) * 64;")
        if difference != "signed32":
            s = replace_one(s, "s32 n, a, mid;", "s32 n, mid;\n    s16 a;")
        if difference in ("point-pair", "projections"):
            s = replace_one(s, "    s16 a;", "    s16 a;\n    u16 previous, current;")
            for axis, value in (("x", "xs"), ("z", "(u16)detail->z")):
                reads = f"a = {value} - (u16)pl->pos2.{axis};\n            b = {value} - (u16)pos->{axis};"
                if difference == "point-pair":
                    values = (f"previous = (u16)pl->pos2.{axis}; current = (u16)pos->{axis};\n"
                              f"            a = {value} - previous; b = {value} - current;")
                else:
                    values = f"previous = (u16)pl->pos2.{axis}; current = (u16)pos->{axis};\n            plane = {value};"
                s = replace_one(s, reads, values)
            if difference == "projections":
                s = replace_one(s, "    s16 a;", "    s16 a, plane;")
                s = replace_one(s, "        " + crossing, "        a = plane - previous; b = plane - current;\n        " + crossing)
        if termination == "hit-label":
            s = replace_one(s, crossing, "if ((s16)a * b < 0) goto hit;\n        if ((s16)a == 0) goto hit;")
            s = replace_one(s, "    if (i != r->f0C)", "hit:\n    if (i != r->f0C)")
        elif termination == "saved-result":
            s = replace_one(s, "    s32 i;", "    s32 i;\n    u8 result;")
            s = replace_one(s, "return 0;", "{ result = 0; break; }")
            s = replace_one(s, crossing, "if ((s16)a * b >= 0 && (s16)a != 0) continue;\n"
                            "        result = 1;\n        if (i == r->f0C) {\n"
                            "            ++r->f0C; result = e[1].x ? 3 : 2;\n        }\n        break;")
            s = s[:s.index("    if (i != r->f0C)")] + "    return result;\n}"
        yield "/".join((cursor, difference, width, termination)), s
```

### F226 follow-up on the two velocity products

The launch path reads the velocity and acceleration indices separately after the setup callback. The other path reads its coefficient for X, stores that new velocity and reads the coefficient again for Z. Position halfwords for the saved position have a shorter lifetime than the signed coordinates expanded into the fixed-point position. These forms separate those values and leave the two aggregate copies at the end of each arm.

```python
def f226_launch(body):
    seed = next(source for label, source in f226_forms(body) if label == "draw/fields/signed/separate")
    start, alt = seed.split("    } else {\n", 1)
    X, Z = "record->vel_x", "record->vel_z"
    first = X + "=(" + X + " * D_801330F4[0])>>8;"
    last = Z + "=(" + Z + " * D_801330F4[0])>>8;"
    for tables, capture, multiply, coordinate in product(
        ("indexed", "two-modes", "unsigned-lookup"), ("on-write", "before-clear", "after-x"),
        ("expression", "two-products", "pending-z", "velocity-z"),
        ("at-use", "saved-yz", "saved-xyz"),
    ):
        normal, other = start, alt
        if tables != "unsigned-lookup":
            if tables == "two-modes":
                normal = replace_one(normal, "    VECTOR scale;", "    u32 speed_mode, accel_mode;\n    VECTOR scale;")
                normal = replace_one(normal, "        record->f02=0x32;",
                                     "        speed_mode = record->f03;\n        record->f02=0x32;\n        accel_mode = record->f03;")
            for table, variable in (("D_801330F0", "speed_mode"), ("D_801330F8", "accel_mode")):
                old = "*PS1_P(u16,PS1_A(" + table + ")+record->f03*2)"
                idx = variable if tables == "two-modes" else "record->f03"
                normal = replace_one(normal, old, table + "[" + idx + "]")
        if multiply != "expression":
            other = "        s32 x_product, z_product;\n" + other
            other = replace_one(other, first, "x_product = record->vel_x * D_801330F4[0];")
            other = replace_one(other, "        record->vel_y=0;",
                                "        record->vel_y=0;\n        record->vel_x = x_product >> 8;")
            if multiply == "velocity-z":
                other = "        s16 velocity_z;\n" + other
                other = replace_one(other, "        record->vel_y=0;", "        velocity_z = record->vel_z;\n        record->vel_y=0;")
                operand = "velocity_z"
            else:
                operand = Z
            pending = "z_product = " + operand + " * D_801330F4[0];"
            if multiply in ("pending-z", "velocity-z"):
                other = replace_one(other, "        record->f78=", "        " + pending + "\n        record->f78=")
                other = replace_one(other, last, Z + " = z_product >> 8;")
            else:
                other = replace_one(other, last, pending + "\n        " + Z + " = z_product >> 8;")
        if coordinate != "at-use":
            axes = "yz" if coordinate == "saved-yz" else "xyz"
            for part in ("normal", "other"):
                s = normal if part == "normal" else other
                if part == "normal":
                    s = replace_one(s, "    VECTOR scale;", "    u16 " + ", ".join("saved_" + a for a in axes) + ";\n    VECTOR scale;")
                    site = "        record->f6E=0;"
                else:
                    s = "        u16 " + ", ".join("saved_" + a for a in axes) + ";\n" + s
                    site = ("        record->f78=" if capture == "after-x" else
                            "        record->vel_y=0;" if capture == "before-clear" else
                            "        record->accel_x=0;")
                take = " ".join("saved_" + a + " = motion->pos." + a + ";" for a in axes)
                s = replace_one(s, site, "        " + take + "\n" + site)
                for a in axes:
                    s = replace_one(s, "->fAC." + a + "=motion->pos." + a + ";",
                                    "->fAC." + a + "=saved_" + a + ";")
                if part == "normal":
                    normal = s
                else:
                    other = s
        yield "/".join((multiply, tables, capture, coordinate)), normal + "    } else {\n" + other
```

### F234 follow-up on the orbit and texture tables

The signed selector picks an eight-byte row. Its first three halfwords are the sprite value at 0x24, the orbit radius, and the height adjustment. The fourth halfword is untouched here. The default texture word contributes its low half to the sprite. The two scene checks reread the real adjacent members of `Scene_work` after the first override.

```python
def f234_geometry(body):
    title = "separate/texture-and-u/tripled/scene-bytes"
    seed = next(source for label, source in f234_forms(body) if label == title)
    scene = "PS1_GET_BYTES_HALF(D_800C4C48 + 8)"
    member_scene = "PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09)"
    key = "(s8)sprite->f0E * 8"
    fields = (("s16", "D_80138DEA", "radius"), ("u16", "D_80138DEC", "height"), ("s16", "D_80138DE8", "value"))
    color = "(shade << 17) | ((shade << 9) | 0x2E000000u) | (shade << 1)"
    table = "*PS1_P(u32, PS1_A(D_80138DC8) + texture_offset)"
    types = ("    typedef struct { s16 value, radius; u16 height; s16 unused; } OrbitRow;\n"
             "    PS1_LAYOUT(OrbitRow, 8);\n")
    for layout, sampled, packet, colors in product(
        ("addresses", "typed-each", "typed-after-trig"), ("separate", "y-index", "both-uv"),
        ("direct", "after-size", "after-color"), ("combined", "lanes", "double-last"),
    ):
        s = seed.replace(scene, member_scene)
        if layout != "addresses":
            s = replace_one(s, "    StgFx *sprite", types + "    StgFx *sprite")
            expr = "PS1_P(OrbitRow, PS1_A(D_80138DE8) + " + key + ")"
            for ctype, name, field in fields:
                old = f"*PS1_P({ctype}, PS1_A({name}) + {key})"
                s = s.replace(old, expr + "->" + field)
            if layout == "typed-after-trig":
                s = replace_one(s, "    s32 angle;", "    const OrbitRow *orbit;\n    s32 angle;")
                for call in ("rsin", "rcos"):
                    s = replace_one(s, f"offset = {call}(angle);", f"offset = {call}(angle);\n    orbit = " + expr + ";")
                s = s.replace(expr + "->radius", "orbit->radius")
        if sampled in ("y-index", "both-uv"):
            s = replace_one(s, "    s32 angle;", "    s32 y_index;\n    s32 angle;")
            s = replace_one(s, "    sprite->f1C += offset;", "    y_index = " + key + ";\n    sprite->f1C += offset;")
            idx = s.index("    sprite->f1E -=")
            end = s.index(";", idx)
            s = s[:idx] + s[idx:end].replace(key, "y_index") + s[end:]
        if sampled == "both-uv":
            s = replace_one(s, "    s32 y_index;", "    s32 y_index, v_offset;")
            s = replace_one(s, "    sprite->f22 =", "    v_offset = sprite->f0F * 2;\n    sprite->f22 =")
            s = replace_one(s, "PS1_A(D_80138D6D) + sprite->f0F * 2", "PS1_A(D_80138D6D) + v_offset")
        if packet != "direct":
            s = replace_one(s, "    u32 shade;", "    u32 shade, texture;")
            site = "    shade =" if packet == "after-size" else "    sprite->f18 ="
            s = replace_one(s, "sprite->f26 = " + table + ";", "sprite->f26 = texture;")
            s = replace_one(s, site, "    texture = " + table + ";\n" + site)
        if colors != "combined":
            s = replace_one(s, "    u16 scene;", "    u32 low, high;\n    u16 scene;")
            site = "    sprite->f18 ="
            steps = ("    low = shade << 1;\n    high = (shade << 17) | ((shade << 9) | 0x2E000000u);\n"
                     if colors == "lanes" else
                     "    high = (shade << 9) | 0x2E000000u;\n    high |= shade << 17;\n    low = shade + shade;\n")
            s = replace_one(s, site, steps + site)
            s = replace_one(s, color, "high | low")
        yield "/".join((layout, sampled, packet, colors)), s
```

### F156 follow-up on the last state

The 18-line link agrees through the scene-script paths. The remaining player accesses in case six use the saved pointer to the byte at player offset nine in the original. The same pointer addresses flags and the halfword at offset 0x76. These trials take each field from its actual `PL_WORK` object, with the independent linker byte used only for its own value. The flags are sampled after the last callback.

```python
def f156_exit(body):
    title = "advance-first/entry-aliases/chain/read-after-call"
    seed = next(source for label, source in f156_forms(body) if label == title)
    first, final = seed.split("    case 6:")
    flag = "player->f00 &= 0xFC;"
    direct = "((PL_WORK *)D_800B51B0)"
    for view, flags, increment, phase in product(
        ("global-fields", "case-record", "mode-field", "named-mode", "shared-record"),
        ("compound", "sample", "late-sample"), ("post", "assign"), ("next", "loaded", "shared"),
    ):
        tail = final
        record = direct if view in ("global-fields", "mode-field", "named-mode") else "player"
        decl = ""
        if view == "case-record":
            decl = "PL_WORK *exit_player = (PL_WORK *)D_800B51B0;"
            record = "exit_player"
        mode = record + "->f09"
        if view == "mode-field":
            decl = "u8 *mode;"
            mode = "*mode"
        if view == "named-mode":
            mode = "D_800B51B9"
        tail = replace_one(tail, "player->f09++;",
                           ("mode = &" + record + "->f09;\n            " if view == "mode-field" else "") +
                           ("(" + mode + ")++;" if increment == "post" else mode + " = " + mode + " + 1;"))
        tail = tail.replace("player->f76", record + "->f76")
        if flags != "compound":
            decl += "\n            u8 flags;"
            marker = "D_800C356C = -1;" if flags == "sample" else "D_800C3570 = 2;"
            tail = replace_one(tail, marker, "flags = " + record + "->f00;\n            " + marker)
            tail = replace_one(tail, flag, record + "->f00 = flags & 0xFC;")
        else:
            tail = replace_one(tail, flag, record + "->f00 &= 0xFC;")
        if decl.strip():
            tail = replace_one(tail, "            Cd_enqueue_2(0", "            " + decl.strip() + "\n            Cd_enqueue_2(0")
        source = first + "    case 6:" + tail
        if phase != "next":
            source = replace_one(source, "u32 ticks, next_phase;", "u32 ticks;\n    u8 phase;")
            source = replace_one(source, "next_phase = rec->f04 + 1;", "phase = rec->f04;")
            source = replace_one(source, "rec->f04 = next_phase;",
                                 "goto store_phase;" if phase == "shared" else "rec->f04 = phase + 1;")
            if phase == "shared":
                source = replace_one(source, "    advance:\n        rec->f04++;",
                                     "    advance:\n        phase = rec->f04;\n    store_phase:\n        rec->f04 = phase + 1;")
        source = source.replace("goto advance;\n        break;\n    case 1:", "goto advance;\n    case 1:")
        yield "/".join((view, flags, increment, phase)), source
```

### F120 follow-up on the distance word and pool cursors

The outer loop advances the player number, the byte offset of its record and the offset of its distance word. Each inner loop advances the record pointer before the flag test. The byte-offset forms stay within the two-word distance member. The signed X and Z differences range from −65535 to 65535 before halving, so their separate signed squares fit. The sum uses unsigned arithmetic.

```python
def f120_slots(body):
    decl = "PL_WORK *players = (PL_WORK *)D_800B51B0;"
    outer = "for (p = 0; p < 2; ++p)"
    slot0 = "StgPos at = players[p].pos;"
    dx = "s32 dx = (r->pos.x - at.x) >> 1;"
    dz = "s32 dz = (r->pos.z - at.z) >> 1;"
    total = "u32 d = (u32)(dx * dx) + (u32)(dz * dz);"
    for cursor, slot, square, snapshot in product(
        ("advance", "do", "top-count", "indexed"), ("word", "byte", "member"),
        ("shared", "axis", "reused"), ("player", "position"),
    ):
        source = replace_one(body, decl, "u32 player_offset = 0, distance_offset = 0;\n    StgPos at;")
        source = replace_one(source, "s32 p, i;", "s32 p, i, dx, dz;\n    u32 d;")
        source = replace_one(source, outer,
            "for (p = 0; p < 2; ++p, player_offset += sizeof(PL_WORK), distance_offset += sizeof(u32))")
        pos = ("((PL_WORK *)(D_800B51B0 + player_offset))->pos" if snapshot == "player" else
               "*PS1_P(StgPos, PS1_A(D_800B51C4) + player_offset)")
        source = replace_one(source, slot0, "at = " + pos + ";")
        for count in (16, 4, 32):
            head = f"for (i = 0; i < {count}; i++) {{\n                Pool{count} *r = next++;"
            record = f"Pool{count} *r = next;"
            if cursor == "do":
                head2 = "i = 0;\n            do {\n                " + record + "\n                next = r + 1;\n                ++i;"
            elif cursor == "top-count":
                head2 = f"for (i = 0; i < {count}; ) {{\n                " + record + "\n                ++i;\n                ++next;"
            elif cursor == "indexed":
                head2 = f"for (i = 0; i < {count}; ++i) {{\n                Pool{count} *r = &next[i];"
            else:
                head2 = f"for (i = 0; i < {count}; ++i) {{\n                " + record + "\n                next = r + 1;"
            if slot == "member":
                head2 = re.sub(r"(Pool\d+ \*r = [^;]+;)", r"\1\n                u32 *output = &r->distance[distance_offset / sizeof(u32)];",
                               head2, count=1)
            source = replace_one(source, head, head2)
            if cursor == "do":
                pos = source.index(head2)
                finish = source.index("\n            }\n        }", pos)
                source = source[:finish] + source[finish:].replace("\n            }\n        }",
                    f"\n            }} while (i < {count});\n        }}", 1)
        out = {"word":"r->distance[distance_offset / sizeof(u32)]",
               "byte":"*(u32 *)((u8 *)r->distance + distance_offset)", "member":"*output"}[slot]
        source = source.replace("r->distance[p]", out)
        source = source.replace(dx, dx[4:]).replace(dz, dz[4:]).replace(total, total[4:])
        if square == "axis":
            source = source.replace("dz = (r->pos.z - at.z) >> 1;", "d = (u32)(dx * dx);\n                    dz = (r->pos.z - at.z) >> 1;")
            source = source.replace(total[4:], "d += (u32)(dz * dz);")
        if square == "reused":
            source = source.replace("s32 p, i, dx, dz;", "s32 p, i, dx;")
            source = source.replace("dz = (r->pos.z - at.z) >> 1;", "d = (u32)(dx * dx);\n                    dx = (r->pos.z - at.z) >> 1;")
            source = source.replace(total[4:], "d += (u32)(dx * dx);")
        yield "/".join((cursor, slot, square, snapshot)), source
```

### F226 follow-up on saved and fixed positions

The alternate launch path saves the low 16 bits of Y and Z and later expands signed coordinates into the fixed position. Its two multiplications each read the signed coefficient. These forms vary the lifetime of the saved coordinates in the alternate arm alone. The first arm also tries the existing draw view's color and transform members. The neighboring spinner uses the same view.

```python
def f226_samples(body):
    label = "velocity-z/indexed/on-write/at-use"
    seed = next(s for name, s in f226_launch(body) if name == label)
    first, second = seed.split("    } else {\n", 1)
    read_z = "        velocity_z = record->vel_z;\n"
    clear = "        record->vel_y=0;\n"
    x_fixed = "        motion->fix.x=(u32)(s32)motion->pos.x<<16;\n"
    for base, velocity, saved, expanded in product(
        ("record-fields", "draw-color", "draw-transform"),
        ("narrow-before", "wide-before", "wide-after"),
        ("direct", "yz", "xyz", "yz-after-x"), ("direct", "wide-yz", "wide-xyz"),
    ):
        a, b = first, second
        if base != "record-fields":
            a = replace_one(a, "record->fB4=0x02808080;", "draw->color=0x02808080;")
        if base == "draw-transform":
            a = replace_one(a, "    VECTOR scale;", "    St1aTransform *transform;\n    VECTOR scale;")
            a = replace_one(a, "        draw->transform.words[0]", "        transform = &draw->transform;\n        draw->transform.words[0]")
            a = a.replace("draw->transform.words", "transform->words").replace("&draw->transform.matrix", "&transform->matrix")
        if velocity != "narrow-before":
            b = replace_one(b, "s16 velocity_z;", "s32 velocity_z;")
        if velocity == "wide-after":
            b = replace_one(b, read_z + clear, clear + read_z)
        if saved != "direct":
            axes = "xyz" if saved == "xyz" else "yz"
            decl = ", ".join("saved_" + axis for axis in axes)
            b = "        u16 " + decl + ";\n" + b
            yz = "        saved_y = motion->pos.y; saved_z = motion->pos.z;\n"
            site = x_fixed if saved == "yz-after-x" else clear
            b = replace_one(b, site, site + yz if saved == "yz-after-x" else yz + site)
            if "x" in axes:
                b = replace_one(b, x_fixed, x_fixed + "        saved_x = motion->pos.x;\n")
            for axis in axes:
                b = replace_one(b, "->fAC." + axis + "=motion->pos." + axis + ";", "->fAC." + axis + "=saved_" + axis + ";")
        if expanded != "direct":
            axes = "xyz" if expanded == "wide-xyz" else "yz"
            b = "        s32 " + ", ".join("pos_" + axis for axis in axes) + ";\n" + b
            b = replace_one(b, x_fixed, ("        pos_x = motion->pos.x;\n" if "x" in axes else "") + x_fixed +
                            "        pos_y = motion->pos.y; pos_z = motion->pos.z;\n")
            for axis in axes:
                b = replace_one(b, "(u32)(s32)motion->pos." + axis + "<<16", "(u32)pos_" + axis + "<<16")
        yield "/".join((base, velocity, saved, expanded)), a + "    } else {\n" + b
```

### F219 follow-up on the second sine and the sprite header

The second sine consumes eight times the counter. The extent uses half the same sample plus 20. The Y coordinate takes a fresh sample after that call. These forms give the angle and extent their own lifetimes, move the local index advance around the Y calculation, and form the header from the three equal color components.

```python
def f219_lifetimes(body):
    label = "corners/reindex/late/two-pairs/color-first"
    seed = next(s for name, s in f219_forms(body) if name == label)
    sample = "counter_value = *phase;"
    allocate = "pkt = Effect_take_sprite_primitive();"
    old_extent = "(u16)((counter_value >> 1) + 0x14)"
    start = seed.index("        shade &= 0xFF;")
    end = seed.index("        pkt[7]", start)
    for sized, advance, color, phases in product(
        ("dimension-first", "angle-first", "reuse-angle", "narrow-dimension"),
        ("after-z", "after-y", "after-alloc"), ("channels", "opcode", "color-quad", "uv-first"),
        ("index", "left-index"),
    ):
        s = seed
        decl = "u32 counter_value, angle;"
        decl += " u16 size;" if sized == "narrow-dimension" else " u32 size;"
        calculate = "angle = counter_value << 3;\n        size = (counter_value >> 1) + 20;"
        if sized == "dimension-first":
            calculate = "size = (counter_value >> 1) + 20;\n        angle = counter_value << 3;"
        if sized == "reuse-angle":
            calculate = "size = (counter_value >> 1) + 20;\n        counter_value <<= 3;"
            decl = decl.replace(", angle", "")
        arg = "counter_value" if sized == "reuse-angle" else "angle"
        uv_l = "u32 left_word = 0x3D480000 | (top << 8) | left;"
        uv_r = "u32 right_word = 0x2E0000 | (top << 8) | right;"
        if color == "color-quad":
            head = ["CVECTOR tint;", "tint.r = tint.g = tint.b = (u8)shade; tint.cd = 0x2E;",
                    "pkt[3] = left_word;", "pkt[1] = PS1_GET_BYTE_QUAD_WORD(tint.r, tint.g, tint.b, tint.cd);"]
        else:
            head = ["u32 brightness = (u8)shade;", "u32 blue = brightness << 16;",
                    "u32 green = (brightness << 8) | 0x2E000000u;", "u32 material = blue | green | brightness;",
                    "pkt[3] = left_word;", "pkt[1] = material;"]
            if color == "opcode":
                head[1:4] = ["u32 material = (brightness << 8) | 0x2E000000u;",
                             "material = (brightness << 16) | material;", "material |= brightness;"]
            elif color == "uv-first":
                head[-2:] = ["pkt[3] = left_word;", "pkt[5] = right_word;", "pkt[1] = material;"]
        if color != "uv-first":
            head.append("pkt[5] = right_word;")
        packet = "        {\n            " + "\n            ".join([uv_l, uv_r] + head) + "\n        }\n"
        s = s[:start] + packet + s[end:]
        s = replace_one(s, "u32 counter_value;", decl)
        s = replace_one(s, "rsin(counter_value << 3)", "rsin(" + arg + ")")
        s = replace_one(s, old_extent, "(u16)size")
        s = replace_one(s, sample, sample + "\n        " + calculate)
        if advance != "after-z":
            s = replace_one(s, "        ++index;\n", "")
            after = allocate if advance == "after-alloc" else "vertex.vy = dial->f1E - (*phase << 2);"
            s = replace_one(s, after, after + "\n        ++index;")
        if phases == "left-index":
            s = s.replace("&counters[2 * index]", "2 * index + counters")
        yield "/".join((sized, advance, color, phases)), s
```

### F156 follow-up on the player record in states one and six

The player test in state one receives the record address. Its large member write follows the test. State six increments the mode after the CD call and clears two other bytes after the sound call. Separate locals for the two states let the compiler share or reload the real record and member addresses across those calls.

```python
def f156_player_uses(body):
    label = "advance-first/entry-aliases/chain/read-after-call"
    seed = next(s for name, s in f156_forms(body) if name == label)
    direct = "((PL_WORK *)D_800B51B0)"
    before, after = seed.split("    case 6:")
    decl = "    PL_WORK *player = (PL_WORK *)D_800B51B0;\n"
    call = "            Cd_enqueue_2(0, 1, 0);"
    late = "            func_8002EE90(0x56, 0x80);"
    for entry, exit_view, sample in product(
        ("case-player", "direct-call", "typed-entry"),
        ("entry-mode", "post-cd-mode", "field-names", "post-sound-player"),
        ("compound", "before-fade", "before-halfword"),
    ):
        a = replace_one(before, decl, "")
        if entry == "case-player":
            a = replace_one(a, "    case 1:\n", "    case 1: {\n        PL_WORK *player = (PL_WORK *)D_800B51B0;\n")
            a = replace_one(a, "    case 2:", "    }\n    case 2:")
        else:
            a = replace_one(a, "(u8 *)player", "D_800B51B0")
            a = replace_one(a, "player->f448", direct + "->f448")
            if entry == "typed-entry":
                a = a.replace("D_800B51B8 = 3;", direct + "->kind = 3;").replace("D_800B51B9 = 0;", direct + "->f09 = 0;")
        t = after
        declarations = ["PL_WORK *exit_player;"]
        before_cd = []
        after_cd = []
        after_sound = []
        initialize = "exit_player = (PL_WORK *)D_800B51B0;"
        if exit_view == "post-sound-player":
            after_sound += [initialize]
            t = replace_one(t, "player->f09++;", "D_800B51B9++;")
        else:
            before_cd += [initialize]
            if exit_view == "field-names":
                t = replace_one(t, "player->f09++;", "exit_player->f09++;")
            else:
                declarations.append("u8 *mode;")
                dest = before_cd if exit_view == "entry-mode" else after_cd
                dest.append("mode = &exit_player->f09;")
                t = replace_one(t, "player->f09++;", "++*mode;")
        t = t.replace("player->f76", "exit_player->f76").replace("player->f00", "exit_player->f00")
        if sample != "compound":
            declarations.append("u8 flags;")
            site = "D_800C356D = 0;" if sample == "before-fade" else "exit_player->f76 = 0;"
            t = replace_one(t, site, "flags = exit_player->f00;\n            " + site)
            t = replace_one(t, "exit_player->f00 &= 0xFC;", "exit_player->f00 = flags & 0xFC;")
        indent = "            "
        t = replace_one(t, call, "\n".join(indent + line for line in declarations + before_cd + [call.strip()] + after_cd))
        if after_sound:
            t = replace_one(t, late, late + "\n" + indent + after_sound[0])
        yield "/".join((entry, exit_view, sample)), a + "    case 6:" + t
```

### F120 follow-up on pool base lifetimes

The first base survives both players in the target. Each pool still has its own stride and record count. These forms keep an explicit first base or all three bases outside the player loop, vary when the next record is saved, and compare the aggregate position read with sampling just the two coordinates that enter the distance.

```python
def f120_pool_bases(body):
    outer = "for (p = 0; p < 2; ++p)"
    cutoff = "if (d > 0x10000000) r->distance[p] = -1;\n                    else r->distance[p] = d << 2;"
    records = ((16, "D_8009F108"), (4, "Pool_class40_records"), (32, "Pool_class60_records"))
    for bases, walk, snapshot, store in product(
        ("first-base", "all-bases", "all-ends"), ("prestep", "poststep", "offset-step"),
        ("record", "direct-copy", "axis-samples"), ("branches", "value"),
    ):
        s = body
        declarations = []
        for count, symbol in records:
            typename = "Pool" + str(count)
            var = "base" + str(count)
            init = "(" + typename + " *)" + symbol
            active = bases != "first-base" or count == 16
            if active:
                declarations.append(typename + " *" + var + " = " + init + ";")
                s = replace_one(s, typename + " *next = " + init, typename + " *next = " + var)
            start = f"for (i = 0; i < {count}; i++) {{\n                {typename} *r = next++;"
            if bases == "all-ends":
                end = "end" + str(count)
                declarations.append(typename + " *" + end + " = " + var + " + " + str(count) + ";")
                header = "while (next != " + end + ") {"
            else:
                header = "for (i = 0; i < " + str(count) + "; ++i) {"
            header += "\n                " + typename + " *r = next;"
            if walk == "prestep":
                header += "\n                next = r + 1;"
            elif walk == "offset-step":
                header += "\n                " + typename + " *following = r + 1;"
            s = replace_one(s, start, header)
            if walk != "prestep":
                index = s.index(header)
                close = s.index("\n            }\n        }", index)
                step = "++next;" if walk == "poststep" else "next = following;"
                s = s[:close] + "\n                " + step + s[close:]
        s = replace_one(s, "    s32 p, i;", "    " + "\n    ".join(declarations) + "\n    s32 p, i;")
        s = replace_one(s, outer, "for (p = 0; p < 2; ++p, ++players)")
        pos = "StgPos at = players[p].pos;"
        if snapshot == "record":
            s = replace_one(s, pos, "StgPos at = players->pos;")
        elif snapshot == "direct-copy":
            s = replace_one(s, pos, "StgPos at;\n        __builtin_memcpy(&at, &players->pos, sizeof(at));")
        else:
            s = replace_one(s, pos, "s32 player_x = players->pos.x, player_z = players->pos.z;")
            s = s.replace("at.x", "player_x").replace("at.z", "player_z")
        if store == "value":
            s = s.replace(cutoff, "if (d > 0x10000000u) d = (u32)-1;\n                    else d <<= 2;\n                    r->distance[p] = d;")
        yield "/".join((bases, walk, snapshot, store)), s
```

### F227 follow-up on the motion draw record

The step saves three halfwords starting at 0xAC. The matrix starts four bytes into the same 0x88 draw record. Unlike the spinner in this unit, this effect uses the halfwords after the matrix as a position. These forms take the saved coordinates and matrix from that single view, vary when it becomes live, and test whether the size update can retain the narrowed value until the negative clamp.

```python
def f227_draw_record(body):
    label = "sample-xz/draw/branch/chain"
    seed = next(s for k, s in f227_forms(body) if k == label)
    view = ("    typedef struct { u32 tag; St1aTransform transform; StgPos saved; u32 color; } MotionDraw;\n"
            "    PS1_LAYOUT(MotionDraw, 0x30);\n")
    old = "    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)record + 0x88);"
    decl = "    MotionDraw *draw;"
    initialize = "draw = (MotionDraw *)((u8 *)record + 0x88);"
    fixed = "((StgMove *)record)->fix"
    first_sample = "    x = PS1_GET_WORD_HI_U16(" + fixed + ".x);"
    size = "record->f6E=(u16)record->f6E+0x100;"
    for lifetime, pos, scale, matrix in product(
        ("entry", "after-clamp", "after-height"), ("position", "actor", "movement"),
        ("in-record", "sample-at-store", "sample-with-x"), ("draw", "matrix", "transform"),
    ):
        s = replace_one(seed, old, view + decl)
        s = s.replace("((StgChaseShot *)record)->fAC.", "draw->saved.")
        at = {"entry": "    if (record->f03 == 0)", "after-clamp": first_sample,
              "after-height": "    draw->saved.x="}[lifetime]
        s = replace_one(s, at, "    " + initialize + "\n" + at)
        if pos != "position":
            s = re.sub(r"(?m)^    StgPos \*position = [^\n]+\n", "", s, count=1)
            s = s.replace("position->", "record->pos." if pos == "actor" else "((StgMove *)record)->pos.")
        if scale != "in-record":
            s = replace_one(s, "    u16 x, z;", "    s16 size;\n    u16 x, z;")
            site = "    " + size if scale == "sample-at-store" else first_sample
            s = replace_one(s, site, "    size = (u16)record->f6E + 0x100;\n" + site)
            s = replace_one(s, size, "record->f6E = size;")
            s = replace_one(s, "if(record->f6E<0)", "if(size < 0)")
        if matrix != "draw":
            ty = "MATRIX" if matrix == "matrix" else "St1aTransform"
            what = "&draw->transform.matrix" if matrix == "matrix" else "&draw->transform"
            s = replace_one(s, decl, decl + "\n    " + ty + " *rotation;")
            start = s.index("    draw->transform.words[0]")
            tail = s[start:]
            if matrix == "transform":
                tail = tail.replace("draw->transform.words", "rotation->words")
            tail = tail.replace("&draw->transform.matrix", "rotation" if matrix == "matrix" else "&rotation->matrix")
            s = s[:start] + "    rotation = " + what + ";\n" + tail
        yield "/".join((lifetime, pos, scale, matrix)), s
```

### F234 follow-up on the scene reload and sprite packet

The target reloads the scene halfword after its first alternate texture store. In the 36-line form the compiler reuses the earlier scene value. The sprite is a byte-addressed effect record and the scene bytes belong to the complete scene object. These trials express both accesses through their actual storage, scope the orbit intermediates to the orbit calculation, and vary when the texture selector is read relative to the size and shade.

```python
def f234_packet(body):
    label = "addresses/separate/after-size/lanes"
    seed = next(s for k, s in f234_geometry(body) if k == label)
    pair = "PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09)"
    size = "    sprite->f24 = *PS1_P(s16, PS1_A(D_80138DE8) + (s8)sprite->f0E * 8);"
    select = "    texture_offset = (s8)sprite->f0D * 4;"
    alternate = "*PS1_P(u32, PS1_A(D_80138DD8) + (s8)sprite->f0D * 4)"
    member = "sprite->f26 = "
    for scene, sampler, scope, store in product(
        ("members", "object-bytes", "combined-bytes"), ("before-size", "after-size", "after-shade"),
        ("outer", "orbit-block", "owner-block"), ("member", "copy-half", "bytes"),
    ):
        s = replace_one(seed, "    s32 geometry;\n", "")
        if scene == "object-bytes":
            s = s.replace(pair, "PS1_GET_BYTES_HALF((const u8 *)&Scene_work + STG_OFF(SceneRec, f08))")
        elif scene == "combined-bytes":
            s = s.replace(pair, "((u16)Scene_work.f09 << 8 | Scene_work.f08)")
        if sampler != "before-size":
            s = replace_one(s, select + "\n", "")
            if sampler == "after-size":
                s = replace_one(s, size, size + "\n" + select)
            else:
                texture = "    texture = *PS1_P(u32, PS1_A(D_80138DC8) + texture_offset);"
                shade = "    shade = sprite->f0B * 3u;"
                s = replace_one(s, texture + "\n" + shade, shade + "\n" + select + "\n" + texture)
        if scope == "orbit-block":
            s = replace_one(s, "    s32 angle;\n    s32 offset;\n", "")
            s = replace_one(s, "    angle = ratan2", "    {\n    s32 angle, offset;\n    angle = ratan2")
            s = replace_one(s, "    sprite->f20 += offset;", "    sprite->f20 += offset;\n    }")
        elif scope == "owner-block":
            declaration = "    StgRec *owner = (StgRec *)func_80036294((s8)sprite->f0C);"
            s = replace_one(s, declaration + "\n", "")
            s = replace_one(s, "    player = PS1_P", "    {\n" + declaration + "\n    player = PS1_P")
            s = replace_one(s, "    sprite->f20 = owner->f38.z;", "    sprite->f20 = owner->f38.z;\n    }")
        if store != "member":
            for expr in ("texture", alternate):
                if store == "copy-half":
                    replacement = "{ u16 value = " + expr + "; __builtin_memcpy(&sprite->f26, &value, sizeof(value)); }"
                else:
                    replacement = "PS1_SET_BYTES_HALF(record + STG_OFF(StgFx, f26), (u16)(" + expr + "));"
                s = s.replace(member + expr + ";", replacement)
        yield "/".join((scene, sampler, scope, store)), s
```

### F153 follow-up on gate width and axis projections

The signed gate center and the player's midpoint form separate operands for each bound. The crossing test then uses two truncated differences. In the 45-line form the two bounds become distances from the midpoint. The target instead adds and subtracts the same width from the center. These forms preserve the two inclusive comparisons in both orientations, and let the two projection reads begin after the gate passes the width test.

```python
def f153_projections(body):
    seed = next(s for k, s in f153_forms(body) if k == "details/distance/product/ordered")
    player = "    PL_WORK *pl = (PL_WORK *)D_800B51B0;"
    gates = "    Gate *e = PS1_P(Gate, St05_timed_trial_courses[(s8)r->f0F].list);"
    pos = "    StgPos *pos = &r->pos;"
    for begin, bounds, projection, size in product(
        ("counter-first", "course-first", "after-list"), ("edges", "split", "lower-first"),
        ("separate", "sampled", "signed-pair"), ("times", "shift", "span"),
    ):
        s = replace_one(seed, player + "\n" + gates + "\n" + pos + "\n    s32 i;", {
            "counter-first": "    s32 i = 0;\n" + gates + "\n" + player + "\n" + pos,
            "course-first": gates + "\n" + pos + "\n" + player + "\n    s32 i = 0;",
            "after-list": "    s32 i = 0;\n" + player + "\n" + gates + "\n" + pos,
        }[begin])
        s = replace_one(s, "for (i = 0; ; i++, e++)", "for (; ; ++i, ++e)")
        if projection == "signed-pair":
            s = replace_one(s, "s32 n, a, mid;", "s32 n, mid; s16 a;")
        for axis, origin, middle in (("x", "xs", "details->z"), ("z", "(u16)details->z", "xs")):
            band = "if (mid - " + middle + " > n * 64 || " + middle + " - mid > n * 64)"
            upper = middle + " + width < mid"
            lower = "mid < " + middle + " - width"
            if bounds == "split":
                test = "if (" + upper + ") continue;\n            if (" + lower + ")"
            else:
                tests = (lower, upper) if bounds == "lower-first" else (upper, lower)
                test = "if (" + " || ".join(tests) + ")"
            width = {"times": "n * 64", "shift": "(n << 6)", "span": "span"}[size]
            s = replace_one(s, band, test.replace("width", width))
            a = "a = " + origin + " - (u16)pl->pos2." + axis + ";"
            b = "b = " + origin + " - (u16)pos->" + axis + ";"
            if projection == "sampled":
                s = replace_one(s, a + "\n            " + b,
                    "{ u16 previous = pl->pos2." + axis + ", current = pos->" + axis + ";\n"
                    "              a = " + origin + " - previous; b = " + origin + " - current; }")
        if size == "span":
            s = replace_one(s, "    s16 xs;", "    s16 xs;\n    s32 span;")
            s = replace_one(s, "        n = details->sub + 1;", "        n = details->sub + 1;\n        span = n * 64;")
        yield "/".join((begin, bounds, projection, size)), s
```

### F116 follow-up on collision history and object IDs

The two indices and four history halfwords belong to one collision pass. The object comparison consumes the high byte of each link, and the eligibility table has one bit per class. Initializing history at the first eligible collision is equivalent to initializing it before the walk. A separate validity flag is needed in that form because the callee can write either index. The frame timer is sampled after both the early-out test and the pair walk, and each elapsed value wraps to 16 bits.

```python
def f116_history(body):
    seed = next(s for k, s in f116_followup(body) if k == "split-half/both-live/for")
    clear = "    keep[0] = keep[1] = keep[2] = keep[3] = 0;\n"
    call = "Nearobj_pair_collide(&pair[0], &pair[1], keep);"
    left = "Nearobj_table[pair[0]].link"
    right = "Nearobj_table[pair[1]].link"
    different = "((" + left + " ^ " + right + ") & 0xff000000u) != 0"
    compatible = "((Nearobj_pair_class_masks[ci] << cj) & 0x80) != 0"
    elapsed = "(VSync(1) - Draw_timer_last[0]) & 0xFFFF"
    for history, objects, classes, timer in product(
        ("pass", "first-call", "axis-pairs"), ("xor", "separate-ids", "high-bits", "byte-members"),
        ("shift-row", "mask-class", "test-bit"), ("modular", "sample"),
    ):
        s = seed
        if history == "pass":
            s = replace_one(s, "    u32 pair[2];", "    struct { u32 indices[2]; s16 contact[4]; } pass;")
            s = replace_one(s, "    s16 keep[4];\n", "")
            s = s.replace("pair[", "pass.indices[").replace("keep", "pass.contact")
        elif history == "first-call":
            s = replace_one(s, "    s16 keep[4];", "    s16 keep[4];\n    int have_history = 0;")
            s = replace_one(s, clear, "")
            init = "if (!have_history) {\n                    keep[0] = keep[1] = keep[2] = keep[3] = 0;\n                    have_history = 1;\n                }\n                "
            s = replace_one(s, call, init + call)
        else:
            s = replace_one(s, clear, "    keep[0] = keep[2] = 0;\n    keep[1] = keep[3] = 0;\n")
        l, r, old = left, right, different
        if history == "pass":
            l, r, old = (v.replace("pair[", "pass.indices[") for v in (l, r, old))
        if objects == "separate-ids":
            s = replace_one(s, old, "(" + l + " >> 24) != (" + r + " >> 24)")
        elif objects == "high-bits":
            s = replace_one(s, old, "((" + l + " ^ " + r + ") >> 24) != 0")
        elif objects == "byte-members":
            s = replace_one(s, old, "((const u8 *)&" + l + ")[3] != ((const u8 *)&" + r + ")[3]")
        if classes == "mask-class":
            s = replace_one(s, compatible, "(Nearobj_pair_class_masks[ci] & (0x80u >> cj)) != 0")
        elif classes == "test-bit":
            s = replace_one(s, compatible, "((Nearobj_pair_class_masks[ci] >> (7u - cj)) & 1u) != 0")
        if timer == "modular":
            s = s.replace(elapsed, "(u16)((u32)VSync(1) - (u32)Draw_timer_last[0])")
        else:
            s = replace_one(s, "    u32 n;", "    u32 n, frame;")
            for stamp in ("Draw_elapsed_pool48_or_nearobj_pick", "Draw_elapsed_pool50_or_nearobj_total"):
                s = replace_one(s, "    " + stamp + "[0] = " + elapsed + ";",
                    "    frame = VSync(1);\n    " + stamp + "[0] = (u16)(frame - (u32)Draw_timer_last[0]);")
        yield "/".join((history, objects, classes, timer)), s
```

### F219 follow-up on the queued sprite layout

`Effect_take_sprite_primitive` reserves 0x28 bytes. `Stage_pickup_update` fills the same queue with a color, two words of world position, four interleaved texture words and a radius. The following local view models those fields before the renderer projects the sprite. Its word, field and copy forms keep the second position word's residue and leave the queue tag alone.

```python
def f219_queue_record(body):
    label = "corners/reindex/late/two-pairs/color-first"
    seed = next(s for k, s in f219_forms(body) if k == label)
    layout = """    typedef struct { s16 lo, hi; } PositionPair;
    typedef struct { u8 u, v; u16 page; } TextureWord;
    typedef struct {
        u32 tag; CVECTOR color;
        PositionPair xy; TextureWord top_left;
        PositionPair zp; TextureWord top_right;
        u32 size; TextureWord bottom_left;
        u32 extra; TextureWord bottom_right;
    } QueuedSpark;
    PS1_LAYOUT(QueuedSpark, 0x28);
"""
    start = "        pkt[1] = "
    end = "        pkt[8] = 0;"
    corners = (
        ("top_left", "left", "top", "0x3D48"), ("top_right", "right", "top", "0x2E"),
        ("bottom_left", "left", "bottom", "0"), ("bottom_right", "right", "bottom", "0"),
    )
    for texture, geometry, tint, extent in product(
        ("packet-word", "packet-fields", "copy-tuple"), ("pair-word", "copy-pair", "signed-fields"),
        ("packed", "components", "color-value"), ("packet", "angle-sample"),
    ):
        s = replace_one(seed, "    StgDialRec *dial", layout + "    StgDialRec *dial")
        s = replace_one(s, "u32 *pkt;", "QueuedSpark *pkt;")
        s = replace_one(s, "= Effect_take_sprite_primitive();", "= (QueuedSpark *)Effect_take_sprite_primitive();")
        if tint == "packed":
            lines = ["PS1_SET_BYTE_QUAD_WORD(pkt->color.r, pkt->color.g, pkt->color.b, pkt->color.cd, "
                     "((u32)shade << 16) | (((u32)shade << 8) | 0x2E000000u) | shade);"]
        elif tint == "components":
            lines = ["pkt->color.r = pkt->color.g = pkt->color.b = shade;", "pkt->color.cd = 0x2E;"]
        else:
            lines = ["{ CVECTOR color; color.r = color.g = color.b = shade; color.cd = 0x2E;",
                     "  pkt->color = color; }"]
        for field, u, v, page in corners:
            dst = "pkt->" + field
            if texture == "packet-word":
                word = f"((u32){page} << 16) | ((u32){v} << 8) | {u}"
                lines.append(f"PS1_SET_BYTE_BYTE_HALF_WORD({dst}.u, {dst}.v, {dst}.page, {word});")
            elif texture == "packet-fields":
                lines.extend((f"{dst}.u = {u};", f"{dst}.v = {v};", f"{dst}.page = {page};"))
            else:
                lines.extend(("{ TextureWord corner;", f"  corner.u = {u}; corner.v = {v}; corner.page = {page};",
                              f"  {dst} = corner; }}"))
        for dst, lo, hi in (("xy","vx","vy"), ("zp","vz","pad")):
            first, second = "pkt->" + dst + ".lo", "pkt->" + dst + ".hi"
            if geometry == "pair-word":
                lines.append(f"PS1_SET_HALF_PAIR_WORD({first}, {second}, PS1_GET_HALF_PAIR_WORD(vertex.{lo}, vertex.{hi}));")
            elif geometry == "copy-pair":
                src = "(const u8 *)&vertex + STG_OFF(SVECTOR, " + lo + ")"
                lines.append(f"__builtin_memcpy(&pkt->{dst}, {src}, sizeof(pkt->{dst}));")
            else:
                lines.extend((f"{first} = vertex.{lo};", f"{second} = vertex.{hi};"))
        size = "(u16)((counter_value >> 1) + 0x14)"
        if extent == "angle-sample":
            s = replace_one(s, "u32 counter_value;", "u32 counter_value; u16 size;")
            s = replace_one(s, "counter_value = *phase;", "counter_value = *phase;\n        size = " + size + ";")
            size = "size"
        lines.extend(("pkt->size = " + size + ";", "pkt->extra = 0;"))
        a = s.index(start)
        b = s.index(end, a) + len(end)
        s = s[:a] + "        " + "\n        ".join(lines) + s[b:]
        yield "/".join((texture, geometry, tint, extent)), s
```

### F219 color, texture and phase sampling

The 17-line link has the correct size and matches from the second sine to the packet allocator. The remaining color difference is where the first texture word interrupts the three color channels. These forms compute the color before, during or after the first corner and sample the radius angle on either side of the counter read. The bottom corners, position and size keep their established order.

```python
def f219_material_order(body):
    seed = next(s for k, s in f219_lifetimes(body) if k == "narrow-dimension/after-z/channels/index")
    phase_read = "shade = 0x40 - ((*phase >> 3) << 2);"
    radius_angle = "((u8)dial->f0E & 0x7F) << 5"
    left = "left_word = 0x3D480000 | (top << 8) | left;"
    right = "right_word = 0x2E0000 | (top << 8) | right;"
    brightness = "brightness = (u8)shade;"
    blue = "blue = brightness << 16;"
    green = "green = (brightness << 8) | 0x2E000000u;"
    combine = "material = blue | green | brightness;"
    put_l, put_r, put_color = "pkt[3] = left_word;", "pkt[5] = right_word;", "pkt[1] = material;"
    orders = {
        "tint": (brightness, blue, green, combine, left, put_l, right, put_color, put_r),
        "top-row": (brightness, blue, green, combine, left, put_l, right, put_r, put_color),
        "color-store": (brightness, blue, green, combine, put_color, left, put_l, right, put_r),
        "between-channels": (brightness, blue, left, green, combine, put_l, right, put_color, put_r),
        "corners-together": (brightness, blue, green, combine, left, right, put_l, put_color, put_r),
    }
    for order, sampling, bank, extent in product(orders,
        ("expression", "sample-shade", "angle-after-shade", "phase-then-angle", "angle-then-phase"),
        ("indexed", "record-pairs", "double-index"), ("signed", "unsigned")):
        s = seed
        a = s.index("        {\n", s.index("pkt = Effect_take_sprite_primitive();"))
        b = s.index("        pkt[7]", a)
        block = ["u32 left_word, right_word, brightness, blue, green, material;"] + list(orders[order])
        s = s[:a] + "        {\n            " + "\n            ".join(block) + "\n        }\n" + s[b:]
        if bank == "record-pairs":
            s = replace_one(s, "u8 *counters = dial->pad28;", "u8 (*phases)[2] = (u8 (*)[2])dial->pad28;")
            s = s.replace("&counters[2 * index]", "&phases[index][0]")
        elif bank == "double-index":
            s = s.replace("&counters[2 * index]", "&counters[index + index]")
        if extent == "unsigned":
            s = replace_one(s, "s32 shade, radius;", "u32 shade; s32 radius;")
        if sampling != "expression":
            s = replace_one(s, "u32 counter_value, angle;", "u32 counter_value, angle, sample, wave;")
            sh = "shade = 0x40 - ((sample >> 3) << 2);"
            wave = "wave = (u8)dial->f0E & 0x7F;"
            seq = {
                "sample-shade": ["sample = *phase;", sh],
                "angle-after-shade": [phase_read, wave],
                "phase-then-angle": ["sample = *phase;", wave, sh],
                "angle-then-phase": [wave, "sample = *phase;", sh],
            }[sampling]
            s = replace_one(s, phase_read, "\n        ".join(seq))
            if sampling != "sample-shade":
                s = replace_one(s, radius_angle, "wave << 5")
        yield "/".join((order, sampling, bank, extent)), s
```

### F227 velocity clamp and movement copies

The 21-line draw-record link agrees throughout the impact branch and the final matrix and queue work. The velocity comparison takes the table value on opposite sides depending on the mode. The two copies before it save the old fixed and integer coordinates. These alternatives use those actual values and the fields passed to the scale routine.

```python
def f227_velocity_clamp(body):
    label = "after-clamp/actor/sample-at-store/draw"
    seed = next(s for k, s in f227_draw_record(body) if k == label)
    mv = "((StgMove *)record)->"
    flag = "record->f03"
    velocity = "record->vel_y"
    indexed = "*PS1_P(s16,PS1_A(D_80133100)+record->f03*2)"
    first = "    if(record->f03 == 0) { lower="
    last = "    draw = "
    copies = mv + "fix2=" + mv + "fix; " + mv + "pos2=" + mv + "pos;"
    first_x = "    x = PS1_GET_WORD_HI_U16(" + mv + "fix.x);"
    for clamp, snapshot, y_sample, width in product(
        ("limit-last", "bounds-first", "table-first", "separate-branches", "choose-limit"),
        ("direct", "saved-fix", "saved-pos", "saved-both"),
        ("at-store", "before-x", "after-x"), ("word", "signed-half"),
    ):
        s = seed
        t = "s16" if width == "signed-half" else "s32"
        s = replace_one(s, "s32 limit, lower, upper;", t + " limit, lower, upper;")
        a, b = s.index(first), s.index(last)
        per_mode = {
            "limit-last": (f"lower={velocity}; upper=D_80133100[0]; limit=upper;",
                           f"lower={indexed}; upper={velocity}; limit=lower;"),
            "bounds-first": (f"upper=D_80133100[0]; lower={velocity}; limit=upper;",
                             f"upper={velocity}; lower={indexed}; limit=lower;"),
            "table-first": (f"limit=D_80133100[0]; lower={velocity}; upper=limit;",
                            f"limit={indexed}; upper={velocity}; lower=limit;"),
            "separate-branches": (f"limit=D_80133100[0]; if ({velocity}<limit) {velocity}=limit;",
                                  f"limit={indexed}; if (limit<{velocity}) {velocity}=limit;"),
        }
        if clamp == "choose-limit":
            branches = (f"limit = {flag} == 0 ? D_80133100[0] : {indexed};\n"
                        f"    if ({flag} == 0) {{ lower={velocity}; upper=limit; }}\n"
                        f"    else {{ lower=limit; upper={velocity}; }}\n")
        else:
            zero, moving = per_mode[clamp]
            branches = f"if ({flag} == 0) {{ {zero} }}\n    else {{ {moving} }}\n"
        if clamp != "separate-branches":
            branches += "    if (lower < upper) record->vel_y=limit;\n"
        s = s[:a] + "    " + branches + s[b:]
        if snapshot != "direct":
            use_fix = snapshot in ("saved-fix", "saved-both")
            use_pos = snapshot in ("saved-pos", "saved-both")
            capture = (["StgPos32 saved_fix = " + mv + "fix;"] if use_fix else [])
            capture += (["StgPos saved_pos = " + mv + "pos;"] if use_pos else [])
            capture += [mv + "fix2=" + ("saved_fix" if use_fix else mv+"fix") + ";",
                        mv + "pos2=" + ("saved_pos" if use_pos else mv+"pos") + ";"]
            s = replace_one(s, copies, "{ " + " ".join(capture) + " }")
        if y_sample != "at-store":
            sy = "s32 prior_y;"
            s = replace_one(s, "    u16 x, z;", "    " + sy + "\n    u16 x, z;")
            val = "prior_y = " + mv + "fix.y;"
            if y_sample == "before-x":
                s = replace_one(s, first_x, "    " + val + "\n" + first_x)
            else:
                s = replace_one(s, first_x, first_x + " " + val)
            position_store = "record->pos.y = " + mv + "fix.y=(u32)"
            s = replace_one(s, position_store + mv + "fix.y+", position_store + "prior_y+")
        yield "/".join((clamp, snapshot, y_sample, width)), s
```

### F153 gate-axis samples

The signed X sentinel is also the crossing coordinate for a flat-Z gate. The other orientation takes a signed Z for its span but a 16-bit difference for the side of the plane. Both differences narrow before the product. The following forms keep these values distinct and confine the width and midpoint to the branch using them.

```python
def f153_gate_axes(body):
    seed = next(s for k, s in f153_projections(body) if k == "counter-first/edges/separate/times")
    for span, coord, branch, differences in product(
        ("shared-size", "per-axis-size", "per-axis-width"), ("direct", "signed-axis", "word-axis"),
        ("axis-locals", "common-mid", "bounds-pair"), ("signed-left", "full-both", "half-both"),
    ):
        s = seed
        if span != "shared-size":
            s = replace_one(s, "        n = details->sub + 1;\n", "")
        if differences == "full-both":
            s = replace_one(s, "s16 b;", "s32 b;")
            s = replace_one(s, "(s16)a * b", "(s16)a * (s16)b")
        if differences == "half-both":
            s = replace_one(s, "s32 n, a, mid;", "s32 n, mid; s16 a;")
        for axis, center in (("z", "details->z"), ("x", "xs")):
            sample = f"mid = (pl->pos.{axis} + pl->pos2.{axis}) >> 1;"
            obs = "details->z" if axis == "z" else "xs"
            head = []
            if coord != "direct":
                head.append(("s16" if coord == "signed-axis" else "s32") + " center = " + obs + ";")
                center = "center"
            if branch == "axis-locals":
                head.append("s32 midpoint;")
            if branch == "bounds-pair":
                head.append("s32 low, high;")
            if span != "shared-size":
                head.append("s32 width = " + ("(details->sub + 1) * 64;" if span == "per-axis-width" else "details->sub + 1;"))
            mid = "midpoint" if branch == "axis-locals" else "mid"
            width = {"shared-size":"n * 64", "per-axis-size":"width * 64", "per-axis-width":"width"}[span]
            line = sample.replace("mid =", mid + " =")
            upper, lower = f"{center} + {width}", f"{center} - {width}"
            if branch == "bounds-pair":
                head += [line, "low = " + lower + ";", "high = " + upper + ";"]
                line = ""
                upper, lower = "high", "low"
            old = sample + "\n            if (" + obs + " + n * 64 < mid || mid < " + obs + " - n * 64)"
            head += ([line] if line else []) + [f"if ({upper} < {mid} || {mid} < {lower})"]
            s = replace_one(s, old, "\n            ".join(head))
        yield "/".join((span, coord, branch, differences)), s
```

### F234 sprite texture selector and material

The low and high parts of the material use the same intensity. The selector byte addresses one four-byte texture table entry. Trying the selector at the V write, the extent read or the color calculation preserves the two scene checks after installing the default texture.

```python
def f234_select_material(body):
    seed = next(s for k, s in f234_packet(body) if k == "members/before-size/outer/bytes")
    sel = "    texture_offset = (s8)sprite->f0D * 4;\n"
    default = "    texture = *PS1_P(u32, PS1_A(D_80138DC8) + texture_offset);\n"
    old = "    low = shade << 1;\n    high = (shade << 17) | ((shade << 9) | 0x2E000000u);\n    sprite->f18 = high | low;"
    colors = {
        "intensity": ["low = shade << 1;", "high = (low << 8) | 0x2E000000u;",
                      "high = (low << 16) | high;", "sprite->f18 = high | low;"],
        "channels": ["low = shade << 1;", "high = shade << 17;",
                     "shade = (shade << 9) | 0x2E000000u;", "sprite->f18 = (high | shade) | low;"],
        "green-first": ["high = (shade << 9) | 0x2E000000u;", "low = shade << 1;",
                       "high = (shade << 17) | high;", "sprite->f18 = high | low;"],
        "single": ["shade <<= 1;", "sprite->f18 = (shade << 16) | ((shade << 8) | 0x2E000000u) | shade;"],
    }
    for selector, color, tex, width in product(
        ("before-v", "before-size", "after-size", "at-color"), colors,
        ("before-color", "during-color", "after-color"), ("word", "half"),
    ):
        s = replace_one(seed, sel, "")
        s = replace_one(s, default, "")
        if selector == "at-color":
            s = replace_one(s, "    shade =", sel + "    shade =")
        else:
            token = {"before-v":"    sprite->f23 =", "before-size":"    sprite->f24 =",
                     "after-size":"    shade ="}[selector]
            if selector == "after-size":
                # Preserve the sampled index; scale it when indexing the table.
                s = replace_one(s, token, "    texture_offset = (s8)sprite->f0D;\n" + token)
                default_line = default.strip().replace("+ texture_offset)", "+ texture_offset * 4)")
            else:
                s = replace_one(s, token, sel + token)
        if selector != "after-size":
            default_line = default.strip()
        lines = colors[color].copy()
        if tex == "before-color":
            lines.insert(0, default_line)
        elif tex == "during-color":
            lines.insert(len(lines)-1, default_line)
        else:
            lines.append(default_line)
        s = replace_one(s, old, "    " + "\n    ".join(lines))
        if width == "half":
            s = replace_one(s, "u32 shade, texture;", "u32 shade; u16 texture;")
        yield "/".join((selector, color, tex, width)), s
```

### F120 player offsets and current record

The target starts each inner count at zero, advances the following record before testing the flags and selects one of two distance words. The player position is an eight-byte snapshot. These forms keep the first pool base across the outer loop and give the three inner loops their concrete strides. Each subtraction still halves before squaring.

```python
def f120_player_offset(body):
    player = "PL_WORK *players = (PL_WORK *)D_800B51B0;"
    outer = "for (p = 0; p < 2; ++p)"
    at = "StgPos at = players[p].pos;"
    for walk, player_view, distance, position in product(
        ("count-top", "count-end", "do-count", "while-count"),
        ("player", "position", "copied-position"),
        ("number", "offset", "word-pointer"), ("fields", "actor-copy", "difference-pair"),
    ):
        decl = "u32 player_offset = 0, distance_offset = 0;\n    Pool16 *first = (Pool16 *)D_8009F108;"
        s = replace_one(body, player, decl)
        s = replace_one(s, outer, "for (p = 0; p < 2; ++p, player_offset += sizeof(PL_WORK), distance_offset += 4)")
        read = "*PS1_P(StgPos, PS1_A(D_800B51C4) + player_offset)"
        if player_view == "player":
            read = "((PL_WORK *)(D_800B51B0 + player_offset))->pos"
        new_at = "StgPos at = " + read + ";"
        if player_view == "copied-position":
            new_at = "StgPos at;\n        __builtin_memcpy(&at, PS1_P(u8, PS1_A(D_800B51C4) + player_offset), sizeof(at));"
        s = replace_one(s, at, new_at)
        s = replace_one(s, "Pool16 *next = (Pool16 *)D_8009F108;", "Pool16 *next = first;")
        for count in (16, 4, 32):
            ty = "Pool" + str(count)
            head = f"for (i = 0; i < {count}; i++) {{\n                {ty} *r = next++;"
            arrive = {"count-top":f"for (i = 0; i < {count}; ) {{",
                      "count-end":f"for (i = 0; i < {count}; ++i) {{",
                      "do-count":"i = 0;\n            do {",
                      "while-count":f"i = 0;\n            while (i < {count}) {{"}[walk]
            contents = [ty + " *r = next;"]
            if distance == "word-pointer":
                contents.append("u32 *result = &r->distance[distance_offset / 4];")
            contents.append("next = r + 1;")
            if walk != "count-end":
                contents.append("++i;")
            contents = arrive + "\n                " + "\n                ".join(contents)
            s = replace_one(s, head, contents)
            if walk == "do-count":
                a = s.index(contents)
                b = s.index("\n            }\n        }", a)
                s = s[:b] + s[b:].replace("\n            }", f"\n            }} while (i < {count});", 1)
        out = {"number":"r->distance[p]", "offset":"r->distance[distance_offset / 4]", "word-pointer":"*result"}[distance]
        s = s.replace("r->distance[p]", out)
        dx = "s32 dx = (r->pos.x - at.x) >> 1;"
        dz = "s32 dz = (r->pos.z - at.z) >> 1;"
        if position == "actor-copy":
            s = s.replace(dx, "StgPos object = r->pos;\n                    " + dx.replace("r->pos.x", "object.x"))
            s = s.replace(dz, dz.replace("r->pos.z", "object.z"))
        elif position == "difference-pair":
            s = s.replace(dx, "s32 dx = r->pos.x - at.x;")
            s = s.replace(dz, "s32 dz = r->pos.z - at.z;")
            s = s.replace("u32 d = (u32)(dx * dx) + (u32)(dz * dz);",
                          "u32 d;\n                    dx >>= 1; dz >>= 1;\n                    d = (u32)(dx * dx) + (u32)(dz * dz);")
        yield "/".join((walk, player_view, distance, position)), s
```

### F219 counter bank and first sine

The color-store link matches the last 68 instructions and has the target size. Two address additions reverse their operands. The remaining differences are the independent brightness and wave calculations before the first sine. The surface reads one byte every two bytes in the 32-byte counter bank. The pointer arithmetic below stays within that byte array. The wave phase repeats every 128 ticks.

```python
def f219_phase_wave(body):
    seed = next(s for k, s in f219_material_order(body) if k == "color-store/expression/indexed/signed")
    bank = "    u8 *counters = dial->pad28;\n    u8 index;"
    ptr = "&counters[2 * index]"
    phase_read = "shade = 0x40 - ((*phase >> 3) << 2);"
    radius_angle = "((u8)dial->f0E & 0x7F) << 5"
    for address, brightness, wave, sample in product(
        ("byte-offset", "record-offset", "member-address", "index-first", "split-bank"),
        ("direct", "sample", "subtract", "steps", "masked"),
        ("mask-first", "shift-first", "byte-period", "double-half"),
        ("after-shade", "before-shade"),
    ):
        s = seed
        if address == "byte-offset":
            s = s.replace(ptr, "(2u * index + counters)")
        elif address == "record-offset":
            s = replace_one(s, bank, "    u8 index;")
            s = s.replace(ptr, "((u8 *)dial + (2u * index + STG_OFF(StgDialRec, pad28)))")
        elif address == "member-address":
            s = replace_one(s, bank, "    u8 index;")
            s = s.replace(ptr, "(2u * index + &dial->pad28[0])")
        elif address == "index-first":
            s = replace_one(s, bank, "    u8 index = 0;\n    u8 *counters = dial->pad28;")
            s = replace_one(s, "for (index = 0; index < 16; )", "for (; index < 16; )")
        else:
            s = replace_one(s, "    u8 *counters = dial->pad28;", "    u8 *counters;")
            s = replace_one(s, "    for (index", "    counters = &dial->pad28[0];\n    for (index")
        s = replace_one(s, "u32 counter_value, angle;", "u32 counter_value, angle, wave_tick;")
        expression = {
            "mask-first": "(wave_tick & 0x7Fu) << 5",
            "shift-first": "(wave_tick << 5) & 0xFE0u",
            "byte-period": "(wave_tick % 128u) * 32",
            "double-half": "((u8)(wave_tick * 2u)) << 4",
        }[wave]
        shades = {
            "direct": phase_read,
            "sample": "counter_value = *phase;\n        shade = 64 - ((counter_value >> 3) << 2);",
            "subtract": "shade = 64;\n        shade -= (*phase >> 3) * 4;",
            "steps": "{ u8 steps = *phase >> 3;\n          shade = (16 - steps) * 4; }",
            "masked": "shade = 64 - ((*phase & 0xF8u) >> 1);",
        }[brightness]
        load = "wave_tick = (u8)dial->f0E;"
        s = replace_one(s, phase_read, "\n        ".join((shades, load) if sample == "after-shade" else (load, shades)))
        s = replace_one(s, radius_angle, expression)
        yield "/".join((address, brightness, wave, sample)), s
```

### F153 signed distances on the two sides of the gate

The 11-line link places every instruction at the original address. The differences are register choices for the two signed distances at the end of each orientation. Both distances narrow to 16 bits. The previous position has a second use in the test for a player starting on the gate. These forms keep that test after the signed product and give the two inputs their actual lifetimes.

```python
def f153_gate_sides(body):
    label = "shared-size/direct/axis-locals/half-both"
    seed = next(s for k, s in f153_gate_axes(body) if k == label)
    decl = "    s32 n, mid; s16 a;\n    s16 b; /* the asm truncates b to 16 bits (sll/sra 16) before the product */"
    hit = "if ((s16)a * b < 0 || (s16)a == 0)\n            break;"
    for storage, distances, finish, order in product(
        ("loop-halves", "pair-members", "half-and-bits", "word-and-half", "signed-words"),
        ("differences", "sample-positions", "narrow-inputs", "reverse-assign"),
        ("product-first", "local-product", "split-tests", "repeat-previous"),
        ("previous-first", "current-first"),
    ):
        s = replace_one(seed, decl, "    s32 n;")
        if storage == "pair-members":
            fields = "s16 previous, current;" if order == "previous-first" else "s16 current, previous;"
            slots = "struct { " + fields + " } sides;"
            a, b = "sides.previous", "sides.current"
        else:
            types = {"loop-halves": ("s16", "s16"), "half-and-bits": ("s16", "u16"),
                     "word-and-half": ("s32", "s16"), "signed-words": ("s32", "s32")}[storage]
            a, b = "previous", "current"
            fields = (types[0] + " " + a + ";", types[1] + " " + b + ";")
            slots = " ".join(fields if order == "previous-first" else reversed(fields))
        s = replace_one(s, "        const GateDetails *details", "        " + slots + "\n        const GateDetails *details")
        for axis, origin in (("x", "xs"), ("z", "(u16)details->z")):
            past, now = "(u16)pl->pos2." + axis, "(u16)pos->" + axis
            old = "a = " + origin + " - " + past + ";\n            b = " + origin + " - " + now + ";"
            ea, eb = origin + " - " + past, origin + " - " + now
            if distances == "sample-positions":
                lines = ["{ u16 old_axis = " + past + "; u16 current_axis = " + now + ";",
                         "  " + a + " = " + origin + " - old_axis;",
                         "  " + b + " = " + origin + " - current_axis; }"]
            else:
                if distances == "narrow-inputs":
                    ea, eb = "(s16)(" + ea + ")", "(s16)(" + eb + ")"
                lines = [a + " = " + ea + ";", b + " = " + eb + ";"]
                if distances == "reverse-assign":
                    lines.reverse()
            s = replace_one(s, old, "\n            ".join(lines))
        aa, bb = "(s16)" + a, "(s16)" + b
        product_expr = aa + " * " + bb
        condition = {
            "product-first": "if (" + product_expr + " < 0 || " + aa + " == 0) break;",
            "local-product": "{ s32 crossing = " + product_expr + ";\n          if (crossing < 0 || " + aa + " == 0) break; }",
            "split-tests": "if (" + product_expr + " < 0) break;\n        if (" + aa + " == 0) break;",
            "repeat-previous": "if (" + product_expr + " >= 0 && " + aa + " != 0) continue;\n        break;",
        }[finish]
        s = replace_one(s, hit, condition)
        yield "/".join((storage, distances, finish, order)), s
```

### F226 motion draw record during launch

The motion step reads and writes a saved position immediately following its matrix. The launch function initializes both. The target computes the address of the draw record and then its transform. These trials use the same coordinate, transform and color layout as the step function and vary which branch establishes its draw pointer. The alternate branch saves all three coordinates and computes their fixed-point values.

```python
def f226_draw_launch(body):
    label = "velocity-z/indexed/on-write/at-use"
    seed = next(s for k, s in f226_launch(body) if k == label)
    original = "    St1aSpinDraw *draw = (St1aSpinDraw *)((u8 *)record + 0x88);"
    layout = ("    typedef struct { u32 tag; St1aTransform transform; StgPos saved; u32 color; } MotionDraw;\n"
              "    PS1_LAYOUT(MotionDraw, 0x30);\n    MotionDraw *draw;")
    assign = "draw = (MotionDraw *)((u8 *)record + 0x88);"
    for location, fields, matrix, alternate in product(
        ("before-mode", "in-branches", "at-first-store"), ("coordinates", "all-fields"),
        ("direct", "transform", "matrix"), ("direct", "saved-after", "snap-yz", "snapshot"),
    ):
        s = replace_one(seed, original, layout)
        first, second = s.split("    } else {\n", 1)
        if location == "before-mode":
            first = replace_one(first, "    if (record->f03 < 2)", "    " + assign + "\n    if (record->f03 < 2)")
        else:
            first_store = "        ((StgChaseShot *)record)->fAC.x="
            site = "        record->f78=" if location == "in-branches" else first_store
            first = replace_one(first, site, "        " + assign + "\n" + site)
            site = "        x_product =" if location == "in-branches" else "        ((StgChaseShot *)record)->fAC.y="
            second = replace_one(second, site, "        " + assign + "\n" + site)
        first = first.replace("((StgChaseShot *)record)->fAC.", "draw->saved.")
        second = second.replace("((StgChaseShot *)record)->fAC.", "draw->saved.")
        if fields == "all-fields":
            first = replace_one(first, "record->fB4=0x02808080;", "draw->color=0x02808080;")
        if matrix != "direct":
            ty = "St1aTransform" if matrix == "transform" else "MATRIX"
            rhs = "&draw->transform" if matrix == "transform" else "&draw->transform.matrix"
            first = replace_one(first, "    VECTOR scale;", "    " + ty + " *rotation;\n    VECTOR scale;")
            cut = first.index("        draw->transform.words[0]=")
            tail = first[cut:].replace("&draw->transform.matrix", "&rotation->matrix" if matrix == "transform" else "rotation")
            if matrix == "transform":
                tail = tail.replace("draw->transform.words", "rotation->words")
            first = first[:cut] + "        rotation = " + rhs + ";\n" + tail
        if alternate == "saved-after":
            for axis in ("y", "z"):
                second = replace_one(second, "motion->fix." + axis + "=(u32)(s32)motion->pos." + axis,
                                     "motion->fix." + axis + "=(u32)(s32)draw->saved." + axis)
        elif alternate == "snap-yz":
            second = "        s16 y, z;\n" + second
            sample = "        y = motion->pos.y; z = motion->pos.z;\n"
            site = "        record->accel_x=0;"
            second = replace_one(second, site, sample + site)
            for axis in ("y", "z"):
                second = second.replace("=motion->pos." + axis + ";", "=" + axis + ";")
                second = second.replace("(s32)motion->pos." + axis + "<<16", "(s32)" + axis + "<<16")
        elif alternate == "snapshot":
            second = "        StgPos position;\n" + second
            site = "        motion->fix.x="
            second = replace_one(second, site, "        position = motion->pos;\n" + site)
            second = second.replace("motion->pos.", "position.")
        yield "/".join((location, fields, matrix, alternate)), first + "    } else {\n" + second
```

### F219 stride-two timer entries

The two-line link has the correct shade and wave order. Its two additions of the bank address and the byte offset commute their operands. The initializer in this unit writes the first byte of each two-byte entry. These alternatives express the same storage through a slot, a pair of bytes or the byte bank, and try the index as the byte counter observed at the loop head and tail. Each counter sample remains on the original side of the calls.

```python
def f219_timer_entries(body):
    seed = next(s for k, s in f219_phase_wave(body) if k == "byte-offset/subtract/mask-first/after-shade")
    original = "    u8 *counters = dial->pad28;"
    pointer = "(2u * index + counters)"
    for entry, counter, offset, write in product(
        ("phase-slot", "pair", "byte-bank", "whole-bank", "slot-pointers"),
        ("byte", "word", "signed-word", "half"), ("index", "named", "inline-bytes"),
        ("through-pointer", "as-member", "read-before"),
    ):
        s = seed
        decl = ""
        if entry in ("phase-slot", "slot-pointers"):
            decl = "    typedef struct { u8 value; u8 reserved; } SparkTimer;\n    PS1_LAYOUT(SparkTimer, 2);\n"
            decl += "    SparkTimer *counters = (SparkTimer *)dial->pad28;"
            expr = "&counters[NUMBER].value"
        elif entry == "pair":
            decl = "    u8 (*counters)[2] = (u8 (*)[2])dial->pad28;"
            expr = "&counters[NUMBER][0]"
        elif entry == "whole-bank":
            decl = "    u8 (*counters)[0x20] = &dial->pad28;"
            expr = "&(*counters)[2u * NUMBER]"
        else:
            decl = original
            expr = "&counters[2u * NUMBER]"
        s = replace_one(s, original, decl)
        n = "index" if counter == "byte" else "(u8)index"
        if counter != "byte":
            ty = {"word":"u32", "signed-word":"s32", "half":"u16"}[counter]
            s = replace_one(s, "    u8 index;", "    " + ty + " index;")
            s = replace_one(s, "index < 16;", "(u8)index < 16;")
        before = "        u8 *write_phase = " + pointer + ";"
        after = "        phase = " + pointer + ";"
        if offset == "named":
            numbered = expr.replace("NUMBER", "slot")
            s = replace_one(s, before, "        unsigned slot = " + n + ";\n        u8 *write_phase = " + numbered + ";")
            s = replace_one(s, after, "        slot = " + n + ";\n        phase = " + numbered + ";")
        elif offset == "inline-bytes":
            numbered = "((u8 *)counters + (" + n + " * 2u))"
            s = s.replace(pointer, numbered)
        else:
            numbered = expr.replace("NUMBER", n)
            s = s.replace(pointer, numbered)
        if entry == "slot-pointers":
            s = s.replace("u8 *write_phase = " + numbered, "SparkTimer *write_phase = (SparkTimer *)(" + numbered + ")")
            s = s.replace("*write_phase <", "write_phase->value <").replace("*write_phase = *write_phase + 1", "write_phase->value = write_phase->value + 1")
            s = s.replace("*write_phase = 0", "write_phase->value = 0")
        value = "write_phase->value" if entry == "slot-pointers" else "*write_phase"
        if write == "as-member":
            a = s.index("        if (" + value + " <")
            b = s.index("\n        }", s.index("else {", a)) + len("\n        }")
            s = s[:a] + s[a:b].replace(value, "*(" + numbered + ")") + s[b:]
            line = next(line for line in s.splitlines() if " *write_phase = " in line)
            s = replace_one(s, line + "\n", "")
        elif write == "read-before":
            test = "        if (" + value + " < 0x80) {"
            s = replace_one(s, test, "        u8 ticks = " + value + ";\n        if (ticks < 0x80) {")
            s = replace_one(s, value + " = " + value + " + 1", value + " = ticks + 1")
        yield "/".join((entry, counter, offset, write)), s
```

### F120 half-distance and pool count

Subtracting two signed 16-bit coordinates and halving the result gives a signed 16-bit value throughout its range. The three inner loops reload the pool count from zero and use the same two distance slots. These forms vary the width of the actual half-distances, reset the count before or after the current pool pointer, and keep the player loop's termination explicit.

```python
def f120_half_distances(body):
    seed = next(s for k, s in f120_player_offset(body) if k == "count-top/player/number/fields")
    header = "for (p = 0; p < 2; ++p, player_offset += sizeof(PL_WORK), distance_offset += 4)"
    for halves, count, players, test in product(
        ("words", "halves", "signed-pair", "position-pair", "one-at-a-time"),
        ("reset-first", "pointer-first", "loop-count"), ("word", "half", "byte", "unsigned"),
        ("less", "different", "inclusive"),
    ):
        s = seed.replace("u32 player_offset = 0, distance_offset = 0;", "u32 player_offset = 0;")
        ty = {"word":"s32", "half":"s16", "byte":"u8", "unsigned":"u32"}[players]
        s = replace_one(s, "    s32 p, i;", "    " + ty + " p;\n    s32 i;")
        guard = {"less":"p < 2", "different":"p != 2", "inclusive":"p <= 1"}[test]
        s = replace_one(s, header, "for (p = 0; " + guard + "; ++p, player_offset += sizeof(PL_WORK))")
        dx = "s32 dx = (r->pos.x - at.x) >> 1;"
        dz = "s32 dz = (r->pos.z - at.z) >> 1;"
        square = "u32 d = (u32)(dx * dx) + (u32)(dz * dz);"
        if halves == "halves":
            s = s.replace(dx, dx.replace("s32", "s16")).replace(dz, dz.replace("s32", "s16"))
        elif halves in ("signed-pair", "position-pair"):
            typ = "struct { s16 x, z; }" if halves == "signed-pair" else "StgPos"
            s = s.replace(dx, typ + " delta;\n                    u32 d;\n                    delta.x = (r->pos.x - at.x) >> 1;")
            s = s.replace(dz, "delta.z = (r->pos.z - at.z) >> 1;")
            s = s.replace(square, "d = (u32)(delta.x * delta.x) + (u32)(delta.z * delta.z);")
        elif halves == "one-at-a-time":
            s = s.replace(dx, "s32 delta = (r->pos.x - at.x) >> 1;\n                    u32 d = (u32)(delta * delta);")
            s = s.replace(dz, "delta = (r->pos.z - at.z) >> 1;").replace(square, "d += (u32)(delta * delta);")
        for n, base in ((16, "first"), (4, "(Pool4 *)Pool_class40_records"), (32, "(Pool32 *)Pool_class60_records")):
            ty = "Pool" + str(n)
            old = ty + " *next = " + base + ";\n            for (i = 0; i < " + str(n) + "; )"
            if count == "reset-first":
                new = ty + " *next;\n            i = 0;\n            next = " + base + ";\n            while (i < " + str(n) + ")"
            elif count == "pointer-first":
                new = ty + " *next = " + base + ";\n            i = 0;\n            while (i < " + str(n) + ")"
            else:
                new = ty + " *next;\n            for (i = 0, next = " + base + "; i < " + str(n) + "; )"
            s = replace_one(s, old, new)
        yield "/".join((halves, count, players, test)), s
```

### F153 narrowing at the common crossing test

Both orientations feed the same two signed distances to the multiply. The earlier forms computed each distance in the branch. These forms also try carrying the three sampled coordinates, carrying one unfinished distance, or taking both operands through their final signed conversion after the branches join. The previous position is needed again for the zero test.

```python
def f153_gate_join(body):
    seed = next(s for k, s in f153_gate_axes(body) if k == "shared-size/direct/axis-locals/half-both")
    decl = "    s32 n, mid; s16 a;\n    s16 b; /* the asm truncates b to 16 bits (sll/sra 16) before the product */"
    hit = "if ((s16)a * b < 0 || (s16)a == 0)\n            break;"
    for carry, load, conversion, multiply in product(
        ("raw-distances", "axis-samples", "prior-distance", "current-distance", "narrow-in-branches"),
        ("previous-first", "current-first", "previous-in-place", "current-in-place"),
        ("previous-first", "current-first", "signed-locals", "half-locals"), ("previous-left", "current-left"),
    ):
        s = replace_one(seed, decl, "    s32 n;")
        where = "        const GateDetails *details = &e->details;"
        s = replace_one(s, where, where + "\n        s32 previous, current;" +
                        ("\n        u16 center;" if carry in ("axis-samples", "prior-distance", "current-distance") else ""))
        for axis, origin in (("x", "xs"), ("z", "(u16)details->z")):
            past, now = "(u16)pl->pos2." + axis, "(u16)pos->" + axis
            old = "a = " + origin + " - " + past + ";\n            b = " + origin + " - " + now + ";"
            common = carry in ("axis-samples", "prior-distance", "current-distance")
            center = "center" if common else origin
            lines = (["center = " + origin + ";"] if common else [])
            assign = []
            for dest, coord, precomputed in (
                ("previous", past, carry != "axis-samples" and carry != "current-distance"),
                ("current", now, carry != "axis-samples" and carry != "prior-distance"),
            ):
                if not precomputed:
                    block = [dest + " = " + coord + ";"]
                elif load == dest + "-in-place":
                    block = [dest + " = " + coord + ";", dest + " = " + center + " - " + dest + ";"]
                else:
                    expr = center + " - " + coord
                    block = [dest + " = " + ("(s16)(" + expr + ")" if carry == "narrow-in-branches" else expr) + ";"]
                assign.append(block)
            if load == "current-first":
                assign.reverse()
            for group in assign:
                lines.extend(group)
            s = replace_one(s, old, "\n            ".join(lines))
        updates = []
        if carry in ("axis-samples", "current-distance"):
            updates.append("previous = center - previous;")
        if carry in ("axis-samples", "prior-distance"):
            updates.append("current = center - current;")
        if conversion in ("signed-locals", "half-locals"):
            ty = "s16" if conversion == "half-locals" else "s32"
            updates += ["{ " + ty + " a = (s16)previous;", "  " + ty + " b = (s16)current;"]
            a, b = "a", "b"
        else:
            pair = ["previous = (s16)previous;", "current = (s16)current;"]
            updates += pair if conversion == "previous-first" else pair[::-1]
            a, b = "previous", "current"
        factors = (a, b) if multiply == "previous-left" else (b, a)
        updates += ["if (" + " * ".join(factors) + " < 0 || " + a + " == 0) break;"]
        if conversion in ("signed-locals", "half-locals"):
            updates += ["}"]
        s = replace_one(s, hit, "\n        ".join(updates))
        yield "/".join((carry, load, conversion, multiply)), s
```

### F227 updated velocity feeding both clamp paths

The target stores the low half of the velocity sum before testing the mode. In the zero mode the signed sum supplies the lower bound. In the moving mode it supplies the upper bound. These alternatives keep the newly summed velocity separately from its stored halfword, sample the signed value in each branch, and retain the selected table entry for the common clamp store. All preserve the intermediate Y store and the motion draw record.

```python
def f227_updated_velocity(body):
    seed = next(s for k, s in f227_velocity_clamp(body) if k == "table-first/direct/before-x/word")
    vel = "record->vel_y"
    sum_line = vel + "=(u16)" + vel + "+(u16)record->accel_y;"
    begin = "    if (record->f03 == 0) { limit=D_80133100[0];"
    end = "    draw = (MotionDraw"
    for value, assignment, bound, mode in product(
        ("signed-word", "unsigned-word", "half", "chain"), ("sum-first", "table-first", "bound-first"),
        ("signed-bounds", "word-bounds", "half-limit", "local-limit"), ("field", "mode-byte", "signed-index"),
    ):
        s = seed
        ty = {"signed-word": "s32", "unsigned-word": "u32", "half":"s16", "chain":"s16"}[value]
        decl = {"signed-bounds":"s16 lower, upper; s32 limit;", "word-bounds":"s32 lower, upper, limit;",
                "half-limit":"s32 lower, upper; s16 limit;", "local-limit":"s32 lower, upper, limit;"}[bound]
        prefix = decl + " " + ty + " updated;"
        if mode != "field":
            prefix += " u8 motion_mode;"
        s = replace_one(s, "s32 limit, lower, upper;", prefix)
        value_expr = "(u16)" + vel + "+(u16)record->accel_y"
        store = ("updated = " + vel + " = " + value_expr + ";" if value == "chain" else
                 "updated = " + value_expr + "; " + vel + " = updated;")
        if mode != "field":
            store += " motion_mode = record->f03;"
        s = replace_one(s, sum_line, store)
        a, b = s.index(begin), s.index(end)
        selector = "record->f03" if mode == "field" else "motion_mode"
        index = "(s32)" + selector if mode == "signed-index" else selector
        entry = "*PS1_P(s16,PS1_A(D_80133100)+" + index + "*2)"
        branches = []
        for fixed, vdst, tdst in ((True, "lower", "upper"), (False, "upper", "lower")):
            table = "D_80133100[0]" if fixed else entry
            sample = vdst + " = (s16)updated;"
            if bound == "local-limit":
                lines = ["s16 cap;", sample, "cap = " + table + ";", tdst + " = cap;", "limit = cap;"]
            elif assignment == "sum-first":
                lines = [sample, "limit = " + table + ";", tdst + " = limit;"]
            elif assignment == "table-first":
                lines = ["limit = " + table + ";", sample, tdst + " = limit;"]
            else:
                lines = [sample, tdst + " = " + table + ";", "limit = " + tdst + ";"]
            branches.append(" ".join(lines))
        new = ("    if (" + selector + " == 0) { " + branches[0] + " }\n"
               "    else { " + branches[1] + " }\n    if (lower < upper) " + vel + "=limit;\n")
        s = s[:a] + new + s[b:]
        yield "/".join((value, assignment, bound, mode)), s
```

### F219 phase selection inside the loop

A spark's phase occupies the first of two bytes. The update and draw each select it from the same sixteen-entry bank. The two-line comparison reverses the operands of both address additions. These forms introduce the bank where the sprite is selected, before or after computing the byte displacement. They also try selecting the byte via the array of two-byte entries, or using the actual `pad28` member at both sites. All indexing stays within the record; no integer address conversion is involved.

```python
def f219_local_bank(body):
    seed = next(s for k, s in f219_phase_wave(body) if k == "byte-offset/subtract/mask-first/after-shade")
    head = "    u8 *counters = dial->pad28;\n"
    loc = "        u8 *write_phase = (2u * index + counters);"
    second = "        phase = (2u * index + counters);"
    loop = "    for (index = 0; index < 16; ) {"
    for layout, when, step, ending in product(
        ("array-member", "pair-entries", "array-pointer", "byte-base", "bank-at-each-read"),
        ("slot-first", "bank-first", "split-init"), ("twice", "recompute", "named-slot"),
        ("for", "while", "do"),
    ):
        s = replace_one(seed, head, "")
        if layout == "pair-entries":
            bank = "u8 (*bank)[2] = (u8 (*)[2])dial->pad28;"
            addr = "&bank[slot][0]"
        elif layout == "array-pointer":
            bank = "u8 (*bank)[0x20] = &dial->pad28;"
            addr = "&(*bank)[slot * 2u]"
        elif layout == "array-member":
            bank = "StgDialRec *owner = dial;"
            addr = "&owner->pad28[slot * 2u]"
        elif layout == "bank-at-each-read":
            bank = ""
            addr = "&dial->pad28[slot * 2u]"
        else:
            bank = "u8 *bank = dial->pad28;"
            addr = "bank + slot * 2u"
        slot = "unsigned slot = index;"
        if when == "slot-first":
            lines = [slot, bank]
        elif when == "bank-first":
            lines = [bank, slot]
        else:
            lines = ["unsigned slot;", bank]
        lines = [line for line in lines if line]
        lines.append("u8 *write_phase;")
        s = replace_one(s, loc, "\n        ".join([lines[0]] + lines[1:]))
        update = "        if (*write_phase < 0x80) {"
        before = (["slot = index;"] if when == "split-init" else []) + ["write_phase = " + addr + ";"]
        s = replace_one(s, update, "        " + "\n        ".join(before) + "\n" + update)
        if step == "recompute":
            dest = "phase = " + addr.replace("slot", "((u32)index)") + ";"
        elif step == "named-slot":
            dest = "slot = index;\n        phase = " + addr + ";"
        else:
            dest = "phase = " + addr + ";"
        s = replace_one(s, second, "        " + dest)
        if ending == "while":
            s = replace_one(s, loop, "    index = 0;\n    while (index < 16) {")
        if ending == "do":
            s = replace_one(s, loop, "    index = 0;\n    do {")
            s = replace_one(s, "    }\n}", "    } while (index < 16);\n}")
        yield "/".join((layout, when, step, ending)), s
```

### F219 one-line draw counter follow-up

Directly updating the indexed entry fixed one of the two commuted additions. To test the other, these sources sample the same timer at the brightness, radius and height calculations. They try an indexed read at each site or take the entry address when saving one of those samples. Every post-call sample still reloads the timer.

```python
def f219_draw_phase(body):
    seed = next(s for k, s in f219_timer_entries(body) if k == "phase-slot/byte/index/as-member")
    ptr = "        phase = &counters[index].value;"
    points = ("        shade = 64;", "        counter_value = *phase;", "        vertex.vx =", "        ++index;")
    for select, slot, sites, placement in product(
        ("direct-member", "entry-pointer", "value-pointer", "bank-member"),
        ("index", "byte-slot", "word-slot"), ("all", "shade", "angle", "height", "shade-height"), (0, 1, 2, 3),
    ):
        s = seed
        index = "index" if slot == "index" else "draw_slot"
        prefix = []
        if slot != "index":
            word = "u8" if slot == "byte-slot" else "unsigned"
            s = replace_one(s, "        u8 *phase;", "        u8 *phase;\n        " + word + " draw_slot;")
            prefix.append("draw_slot = index;")
        item = "counters[" + index + "].value"
        if select == "bank-member":
            item = "dial->pad28[2u * " + index + "]"
        direct = {"shade":"shade -= (" , "angle":"counter_value = ", "height":"vertex.vy = "}
        # Height is read after the loop index advances, so use the pre-increment index.
        height = item if slot != "index" else item.replace("index", "(u8)(index - 1)")
        for use, code in direct.items():
            line = next(line for line in s.splitlines() if code in line and "*phase" in line)
            point = {"shade":0, "angle":1, "height":3}[use]
            if select in ("direct-member", "bank-member") or sites == "all" or use in sites or point < placement:
                repl = height if use == "height" else item
                s = replace_one(s, line, line.replace("*phase", repl))
        s = replace_one(s, ptr, "        " + "\n        ".join(prefix) if prefix else "")
        if "*phase" not in s.replace("u8 *phase;", ""):
            s = replace_one(s, "        u8 *phase;\n", "")
        else:
            init = "        phase = &" + item + ";"
            if select == "entry-pointer":
                s = replace_one(s, "        u8 *phase;", "        SparkTimer *phase;")
                init = "        phase = &counters[" + index + "];"
                s = s.replace("(*phase", "(phase->value").replace("= *phase;", "= phase->value;")
            target = next(line for line in s.splitlines() if line.startswith(points[placement].split(" =")[0]))
            s = replace_one(s, target, init + "\n" + target)
        yield "/".join((select, slot, sites, str(placement))), s
```

### F120 player number, player displacement and pool distance slot

The 30-line comparison has the original size. The first inner loop matches from the position copy through its exit. In the two other loops the output slot and next record occupy opposite registers. The target also keeps separate running values for the player number, the byte offset of the player record and the byte offset of the distance. These forms keep those three values explicit and reselect the distance slot before entering each typed pool.

```python
def f120_pool_slot(body):
    seed = next(s for k, s in f120_half_distances(body) if k == "words/reset-first/word/different")
    decl = ("    u32 player_offset = 0;\n    Pool16 *first = (Pool16 *)D_8009F108;\n"
            "    s32 p;\n    s32 i;")
    head = "    for (p = 0; p != 2; ++p, player_offset += sizeof(PL_WORK)) {"
    for setup, slot, end, counter in product(
        ("player-first", "pool-first", "assigned", "offset-first"),
        ("number", "byte-offset", "per-pool-number", "per-pool-byte", "per-pool-after-pointer"),
        ("less", "different", "bottom-less", "outer-while"), ("signed", "unsigned"),
    ):
        s = seed
        n = "s32 p" if counter == "signed" else "u32 p"
        declarations = {
            "player-first":[n + " = 0;", "Pool16 *first = (Pool16 *)D_8009F108;", "u32 dist = 0, player_offset = 0;", "s32 i;"],
            "pool-first":["Pool16 *first = (Pool16 *)D_8009F108;", n + " = 0;", "u32 player_offset = 0, dist = 0;", "s32 i;"],
            "assigned":[n + ";", "Pool16 *first;", "u32 player_offset, dist;", "s32 i;", "p = 0;", "first = (Pool16 *)D_8009F108;", "dist = 0;", "player_offset = 0;"],
            "offset-first":["u32 player_offset = 0;", n + " = 0;", "Pool16 *first = (Pool16 *)D_8009F108;", "u32 dist = 0;", "s32 i;"],
        }[setup]
        if slot in ("number", "per-pool-number"):
            declarations = [l.replace("u32 dist = 0, player_offset", "u32 player_offset").replace(", dist = 0", "").replace(", dist;", ";")
                            for l in declarations if l not in ("u32 dist = 0;", "dist = 0;")]
        s = replace_one(s, decl, "    " + "\n    ".join(declarations))
        advance = (["dist += sizeof(u32);"] if slot not in ("number", "per-pool-number") else []) + ["++p;", "player_offset += sizeof(PL_WORK);"]
        guard = "p != 2" if end == "different" else "p < 2"
        if end == "bottom-less":
            s = replace_one(s, head, "    do {")
            s = replace_one(s, "    }\n}", "        " + "\n        ".join(advance) + "\n    } while (" + guard + ");\n}")
        elif end == "outer-while":
            s = replace_one(s, head, "    while (" + guard + ") {")
            s = replace_one(s, "    }\n}", "        " + "\n        ".join(advance) + "\n    }\n}")
        else:
            steps = ", ".join(l[:-1] for l in advance)
            s = replace_one(s, head, "    for (; " + guard + "; " + steps + ") {")
        for count, pool in ((16, "first"), (4, "(Pool4 *)Pool_class40_records"), (32, "(Pool32 *)Pool_class60_records")):
            ty = "Pool" + str(count)
            a = s.index("            " + ty + " *next;")
            b = s.index("\n        }", a)
            segment = s[a:b]
            arrival = "            i = 0;\n            next = " + pool + ";"
            if slot.startswith("per-pool"):
                after = slot == "per-pool-after-pointer"
                sample = "            selected = " + ("p" if slot == "per-pool-number" else "dist") + ";"
                new = "            u32 selected;\n            i = 0;\n"
                lines = [sample, "            next = " + pool + ";"]
                segment = replace_one(segment, arrival, new + "\n".join(reversed(lines) if after else lines))
            element = {"number":"p", "per-pool-number":"selected", "byte-offset":"dist / sizeof(u32)",
                       "per-pool-byte":"selected / sizeof(u32)", "per-pool-after-pointer":"selected / sizeof(u32)"}[slot]
            segment = segment.replace("r->distance[p]", "r->distance[" + element + "]")
            s = s[:a] + segment + s[b:]
        yield "/".join((setup, slot, end, counter)), s
```

### F219 keeping the selected timer through the height sample

Holding the loop index until height has been read allows three direct member reads at their natural sites. A second family takes a copy of the actual entry number at selection and advances the loop counter independently. The frame phase and texture writes follow the one-line link. The concrete record remains the existing `StgDialRec` and its declared 32-byte bank.

```python
def f219_selected_index(body):
    seed = next(s for k, s in f219_timer_entries(body) if k == "byte-bank/byte/index/as-member")
    pointer = "        phase = &counters[2u * index];"
    bump = "        ++index;\n"
    marks = {"before-shade":"        shade = 64;", "before-height":"        vertex.vy =",
             "after-height":"        pkt = Effect_take_sprite_primitive();", "end":"        pkt[8] = 0;"}
    for bank, select, advance, uses in product(
        ("bytes", "record", "pairs"), ("as-needed", "selected-byte", "selected-word", "entry-address"),
        ("end", "before-height", "after-height", "before-shade", "for"), ("direct", "first-sample", "later-samples"),
    ):
        if select == "as-needed" and advance in ("before-shade", "before-height"):
            continue
        s = seed
        if bank == "record":
            s = replace_one(s, "    u8 *counters = dial->pad28;\n", "")
            s = s.replace("counters[2u * index]", "dial->pad28[2u * index]")
        elif bank == "pairs":
            s = replace_one(s, "    u8 *counters = dial->pad28;", "    u8 (*counters)[2] = (u8 (*)[2])dial->pad28;")
            s = s.replace("counters[2u * index]", "counters[index][0]")
        base = {"bytes":"counters[2u * SLOT]", "record":"dial->pad28[2u * SLOT]", "pairs":"counters[SLOT][0]"}[bank]
        base_index = base.replace("SLOT", "index")
        s = s.replace("*(&" + base_index + ")", base_index)
        a = "        phase = &" + base_index + ";"
        s = replace_one(s, bump, "")
        if advance == "for":
            s = replace_one(s, "for (index = 0; index < 16; )", "for (index = 0; index < 16; ++index)")
        else:
            marker = next(line for line in s.splitlines() if line.startswith(marks[advance]))
            lines = marker + "\n" + bump.rstrip() if advance == "end" else bump + marker
            s = replace_one(s, marker, lines)
        name = "index"
        if select.startswith("selected-"):
            typ = "u8" if select == "selected-byte" else "unsigned"
            s = replace_one(s, "        u8 *phase;", "        u8 *phase;\n        " + typ + " selected;")
            name = "selected"
            s = replace_one(s, a, "        selected = index;\n" + a)
        direct = base.replace("SLOT", name)
        if select == "entry-address":
            # All later direct expressions can use the selected byte through this entry pointer.
            direct = "phase[0]"
        for token in ("shade -=", "counter_value =", "vertex.vy ="):
            line = next(l for l in s.splitlines() if l.strip().startswith(token))
            first = token == "shade -="
            if uses == "direct" or (uses == "first-sample") == first:
                if name == "index" and select != "entry-address" and advance in ("before-height", "before-shade"):
                    continue
                s = replace_one(s, line, line.replace("*phase", direct))
        if "*phase" not in s.replace("u8 *phase;", "") and "phase[0]" not in s:
            s = replace_one(s, a + "\n", "")
            s = replace_one(s, "        u8 *phase;\n", "")
        elif name == "selected":
            s = replace_one(s, a, a.replace(base_index, direct))
        yield "/".join((bank, select, advance, uses)), s
```

### F153 returning from the crossed gate

Both signed halfwords feed the product. Only the previous halfword is live through the zero check. These forms return the gate result at the crossing, branch to the shared result, or fall through to it after the scan. They also test whether sampling the next gate's sentinel in a local affects that lifetime. The gate index is independent of its width throughout.

```python
def f153_cross_result(body):
    seed = next(s for k, s in f153_gate_axes(body) if k == "shared-size/direct/axis-locals/half-both")
    start = "        if ((s16)a * b < 0 || (s16)a == 0)\n            break;"
    tail = seed[seed.index("    if (i != r->f0C)"):seed.rindex("\n}")]
    for route, guard, finish, order in product(
        ("break", "inside", "continue", "label"), ("product", "local-product", "split"),
        ("direct", "next-entry", "next-x", "result-byte"), ("x-first", "current-x-first", "current-z-first", "both-current-first"),
    ):
        s = seed
        result = tail
        if finish == "next-entry":
            result = result.replace("if (e[1].x == 0)", "if ((e + 1)->x == 0)")
        elif finish == "next-x":
            result = result.replace("if (e[1].x == 0) return 2;", "{ s16 next_x = e[1].x; if (next_x == 0) return 2; }")
        elif finish == "result-byte":
            result = result.replace("if (e[1].x == 0) return 2;\n    return 3;",
                                    "{ u8 result = 2; if (e[1].x != 0) ++result; return result; }")
        for axis, center in (("x", "xs"), ("z", "(u16)details->z")):
            if order not in ("both-current-first", "current-" + axis + "-first"):
                continue
            aa = "a = " + center + " - (u16)pl->pos2." + axis + ";"
            bb = "b = " + center + " - (u16)pos->" + axis + ";"
            s = replace_one(s, aa + "\n            " + bb, bb + "\n            " + aa)
        prod = "(s16)a * b"
        if guard == "local-product":
            s = replace_one(s, "        const GateDetails *details", "        s32 product;\n        const GateDetails *details")
        prefix = "product = " + prod + ";\n        " if guard == "local-product" else ""
        value = "product" if guard == "local-product" else prod
        hit = value + " < 0 || (s16)a == 0"
        after = "break;" if route == "break" else "goto crossed;"
        if route == "inside":
            action = "if (" + hit + ") {\n" + indent(result, "        ") + "\n        }"
        elif route == "continue":
            action = "if (" + value + " >= 0 && (s16)a != 0) continue;\n" + indent(result, "    ")
        elif guard == "split":
            action = "if (" + value + " < 0) " + after + "\n        if ((s16)a == 0) " + after
        else:
            action = "if (" + hit + ") " + after
        s = replace_one(s, tail, ("crossed:\n" if route == "label" else "") + result if route in ("break", "label") else "")
        s = replace_one(s, start, "        " + prefix + action)
        yield "/".join((route, guard, finish, order)), s
```

### F219 selecting the draw pointer across the timer update

The last difference in the one-line link is the address used for the post-update reads. The two branches store either the incremented count or zero, then converge on the same entry. These forms bind the draw pointer when that storage is selected, immediately after the store, or at the common continuation. A byte-indexed view uses the declared bank directly. A two-byte view uses the stride of each timer entry.

```python
def f219_after_store(body):
    seed = next(s for k, s in f219_timer_entries(body) if k == "byte-bank/byte/index/as-member")
    old = "        phase = &counters[2u * index];"
    for bank, bind, store, index in product(
        ("byte", "pair", "record-member"), ("common", "each-before", "each-after", "mixed"),
        ("direct", "value-local", "increment"), ("index", "byte-copy", "word-copy"),
    ):
        s = seed.replace("*(&counters[2u * index])", "counters[2u * index]")
        if bank == "record-member":
            s = replace_one(s, "    u8 *counters = dial->pad28;\n", "")
            addr = "dial->pad28[2u * SLOT]"
        elif bank == "pair":
            s = replace_one(s, "    u8 *counters = dial->pad28;", "    u8 (*counters)[2] = (u8 (*)[2])dial->pad28;")
            addr = "counters[SLOT][0]"
        else:
            addr = "counters[2u * SLOT]"
        pos = s.index("        if (counters[")
        stop = s.index(old, pos) + len(old)
        lines = []
        if index != "index":
            lines.append(("u8" if index == "byte-copy" else "unsigned") + " slot = index;")
        entry = addr.replace("SLOT", "index" if index == "index" else "slot")
        if store == "value-local":
            lines.append("u8 timer = " + entry + ";")
        value = "timer" if store == "value-local" else entry
        pointer = "phase = &" + entry + ";"
        lines.append("if (" + value + " < 0x80) {")
        for branch in ("advance", "reset"):
            if branch == "reset":
                lines.append("} else {")
            before = bind == "each-before" or (bind == "mixed" and branch == "advance")
            if before:
                lines.append("    " + pointer)
            if branch == "reset":
                write = entry + " = 0;"
            elif store == "increment":
                write = "++" + entry + ";"
            else:
                write = entry + " = " + value + " + 1;"
            lines.append("    " + write)
            if bind != "common" and not before:
                lines.append("    " + pointer)
        lines.append("}")
        if bind == "common":
            lines.append(pointer)
        s = s[:pos] + "        " + "\n        ".join(lines) + s[stop:]
        yield "/".join((bank, bind, store, index)), s
```

### F219 controls for the byte-identical packet

The byte bank indexed directly through the last read linked at 436/436 bytes, score zero. These controls repeat that link after simplifying the loop and colour expression, folding the rectangle into constants, widening individual values, or removing the redundant-looking casts. The residue and the paired reads use the same R1/R2 macros as the retained st1a textured-panel sibling.

```python
def f219_plain_controls(body):
    seed = next(s for k, s in f219_selected_index(body) if k == "bytes/as-needed/end/direct")
    corners = "u8 left = 0x40, right = 0x5F, bottom = 0x1F; u32 top = 0;"
    block = seed[seed.index("        {\n            u32 left_word"):seed.index("        pkt[7]")]
    plain = ("        {\n            u32 brightness = (u8)shade;\n"
             "            pkt[1] = (brightness << 16) | ((brightness << 8) | 0x2E000000u) | brightness;\n"
             "        }\n        pkt[3] = 0x3D480000 | (top << 8) | left;\n"
             "        pkt[5] = 0x2E0000 | (top << 8) | right;\n")
    for test, packet, loop in product(
        ("original", "const", "wide-corners", "literals", "word-index", "word-size", "no-size-cast",
         "no-radius-cast", "no-wave-cast", "narrow-brightness", "combined-shade"),
        ("packed", "written"), ("for", "bottom"),
    ):
        s = seed
        if packet == "packed":
            s = replace_one(s, block, plain)
        if loop == "for":
            s = replace_one(s, "index < 16; )", "index < 16; ++index)")
            s = replace_one(s, "        ++index;\n", "")
        if test == "const":
            s = replace_one(s, corners, corners.replace("u8 ", "const u8 ").replace("u32 ", "const u32 "))
        elif test == "wide-corners":
            s = replace_one(s, corners, corners.replace("u8 ", "u32 "))
        elif test == "literals":
            s = replace_one(s, corners, "")
            for name, value in (("left", "0x40u"), ("right", "0x5Fu"), ("top", "0u"), ("bottom", "0x1Fu")):
                s = re.sub(r"\b" + name + r"\b", value, s)
        elif test == "word-index":
            s = replace_one(s, "u8 index;", "unsigned index;")
        elif test == "word-size":
            s = replace_one(s, "u16 size;", "u32 size;")
        elif test == "no-size-cast":
            s = replace_one(s, "pkt[6] = (u16)size;", "pkt[6] = size;")
        elif test == "no-radius-cast":
            s = replace_one(s, "(u16)radius", "radius")
        elif test == "no-wave-cast":
            s = replace_one(s, "(u8)dial->f0E", "dial->f0E")
        elif test == "narrow-brightness":
            s = replace_one(s, "(u8)shade", "(shade & 0xFF)")
        elif test == "combined-shade":
            s = replace_one(s, "shade = 64;\n        shade -=", "shade = 64 -")
        yield "/".join((test + "-" + packet, loop)), s
```

### F219 packet expressions and the two halfword masks

At `2f37c52742`, the ordinary link was exact with the increment in the `for` header and the final size cast removed. The const-corner control differed at 22 lines, the literal-corner control at 32, and the word-size control at five. Combining all the packet expressions at once changed 11 lines. These individual controls fold each texture-word temporary into its store, combine the colour channels, and declare the radial scale at its consumed halfword width. The target masks the radial scale at 0x8010FD9C and the packet size at 0x8010FE30.

```python
def f219_packet_fields(body):
    seed = next(s for k, s in f219_plain_controls(body) if k == "no-size-cast-written/for")
    start = seed.index("        {\n            u32 left_word")
    stop = seed.index("        pkt[7]", start)
    for color, uv, scale, angles in product(
        ("channels", "blue-green", "green", "blue", "tint", "direct"),
        ("direct", "named"), ("half", "masked"), ("inline", "named"),
    ):
        lines = ["u32 brightness = shade & 0xFFu;"]
        blue = "(brightness << 16)"
        green = "((brightness << 8) | 0x2E000000u)"
        if color in ("channels", "blue-green", "blue"):
            lines.append("u32 blue = " + blue + ";")
            blue = "blue"
        if color in ("channels", "blue-green", "green"):
            lines.append("u32 green_command = " + green + ";")
            green = "green_command"
        tint = blue + " | " + green + " | brightness"
        if color in ("channels", "tint"):
            lines.append("u32 tint = " + tint + ";")
            tint = "tint"
        if uv == "named":
            lines.append("u32 top_left, top_right;")
        lines.append("pkt[1] = " + tint + ";")
        for word, location, expr in (("top_left", 3, "0x3D480000u | (top << 8) | left"),
                                     ("top_right", 5, "0x2E0000u | (top << 8) | right")):
            if uv == "named":
                lines.append(word + " = " + expr + ";")
                expr = word
            lines.append(f"pkt[{location}] = " + expr + ";")
        packet = "        {\n            " + "\n            ".join(lines) + "\n        }\n"
        s = seed[:start] + packet + seed[stop:]
        if scale == "half":
            s = replace_one(s, "s32 shade, radius;", "s32 shade; u16 radius;")
            s = replace_one(s, "(u16)radius", "radius")
        if angles == "inline":
            s = replace_one(s, "u32 counter_value, angle, wave_tick;", "u32 counter_value;")
            s = replace_one(s, "        wave_tick = (u8)dial->f0E;\n", "")
            s = replace_one(s, "(wave_tick & 0x7Fu)", "((u8)dial->f0E & 0x7Fu)")
            s = replace_one(s, "        angle = counter_value << 3;\n", "")
            s = replace_one(s, "rsin(angle)", "rsin(counter_value << 3)")
        yield "/".join((color + "-" + uv + "-" + scale, angles)), s
```
