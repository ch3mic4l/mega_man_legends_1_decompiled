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
