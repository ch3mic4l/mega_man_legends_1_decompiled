# FUNCTIONAL retries at 40–49 differing lines

The claim-revision baselines use `tools/diff.py --nonmatching` and the checked-in compiler settings. The trial recipes select one C body in its normal source unit. Each comparison uses the expected object and resolves relocations against the matching build. A promotion also needs an ordinary rebuilt link, a direct function comparison and the retained fixture.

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
    class_i = "*(u16 *)(D_800A2F4E + i * 12)"
    class_j = "*(u16 *)(D_800A2F4E + j * 12)"
    link_test = "(*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) == (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)"
    high = "((Nearobj_table[i].link ^ Nearobj_table[j].link) & 0xff000000u)"
    allowed = "((D_80097D00[ci] << cj) & 0x80)"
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
    inner_end = positive.index("        }\n    }\n    D_800D9BF8", inner_start)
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
    timer = "(VSync(1) - D_800D9BE4[0])"
    if positive.count(timer) != 2:
        raise ValueError("timestamp sites changed")
    yield "unsigned-tick-difference", pair_indices(positive.replace(timer, "((u32)VSync(1) - (u32)D_800D9BE4[0])"))

    # Give the four halfwords one initializer after the guard. The inner and
    # outer loops share that one array throughout the pass.
    keep_init = "    keep[0] = keep[1] = keep[2] = keep[3] = 0;\n"
    scoped = replace_one(positive, "    s16 keep[4];\n", "")
    start = scoped.index(keep_init)
    end = scoped.index("    D_800D9BF8", start)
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
                 "    D_800D9BE4[0] = VSync(1);",
                 "    Nearobj_pick_screen_centre();",
                 "    D_80097D08 = Nearobj_pick_nearest(D_800B51B0);",
                 "    n = Nearobj_count[0];", "    Nearobj_count[0] = 0;",
                 "    if (n < 2) {", "        return;", "    }",
                 "    sample = VSync(1);",
                 "    D_800D9BF4[0] = (u16)((u32)sample - (u32)D_800D9BE4[0]);"]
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
        permits = "((D_80097D00[ci] << cj) & 0x80)"
        if flags == "mask-right":
            permits = "(D_80097D00[ci] & (0x80u >> cj))"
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
                      "    D_800D9BF8[0] = (u16)((u32)sample - (u32)D_800D9BE4[0]);", "}"])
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
    tail = base[base.index("    D_800D9BF8"):]
    clear = "keep[0] = keep[1] = keep[2] = keep[3] = 0;"
    field = [f"Nearobj_table[{index}].flags" for index in names]
    link = [f"Nearobj_table[{index}].link" for index in names]
    # Replace the two continue branches together. Each walk now owns exactly
    # one post-callback advance of the (possibly modified) inner index.
    action = """u32 ci = LEFT_FLAGS >> 13;
u32 cj = RIGHT_FLAGS >> 13;
if (((D_80097D00[ci] << cj) & 0x80) != 0 &&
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
            # D_800A2F4E is the byte-array label at the first flags, not a
            # halfword array extending past the first NearRec.flags member.
            loads = """u16 first_flags, second_flags;
u32 ci, cj;
__builtin_memcpy(&first_flags, D_800A2F4E + pair[0] * sizeof(NearRec), sizeof(first_flags));
__builtin_memcpy(&second_flags, D_800A2F4E + pair[1] * sizeof(NearRec), sizeof(second_flags));
"""
            inner = inner.replace("u32 ci =", "ci =").replace("u32 cj =", "cj =")
            fields = ["first_flags", "second_flags"]
        elif access == "split-half":
            fields = [f"PS1_GET_BYTES_HALF(D_800A2F4E + {i} * sizeof(NearRec))" for i in names]
        elif access == "class-byte":
            # Same top three bits on this little-endian image. No second
            # object is accessed; the source byte lies in that flags halfword.
            for label, index in zip(("LEFT_FLAGS", "RIGHT_FLAGS"), names):
                inner = inner.replace(label + " >> 13", f"D_800A2F4E[1 + {index} * sizeof(NearRec)] >> 5")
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
            u32 permitted = D_80097D00[first->flags >> 13];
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
            source = replace_one(source, "follow_limit=D_800C1B6B[0]>=2 ? 0x900u:0x800u;",
                                 "follow_limit = 0x800;\n        if (D_800C1B6B[0] >= 2) follow_limit = 0x900;")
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
