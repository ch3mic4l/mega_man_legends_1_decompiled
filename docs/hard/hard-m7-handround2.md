# Hand round 2 on four FUNCTIONAL rows

Lane7, 2026-12-17. One hand round per function on `ba59090ceefe76efc0fcfbaa6787b94ba8fa811b`.
The [census](tail-census.md) gives the starting point for each row. Compare the whole
NON_MATCHING unit and the single-function control separately. Opening the other guards in
the same unit can change both the line count and the score.

MJS `261217-021229-bcf6df` ran the perm-hard 2 status check on a copy of the shared ledger at submission,
then `make all` and `make expected`. For each unit it ran
`tools/diff.py FUNCTION --unit UNIT --nonmatching` on the unchanged source.
For each control and trial it opened only that function's guard, rebuilt the appropriate ELF
with `ninja -j4`, and ran `tools/diff.py FUNCTION --unit UNIT` against the linked symbols.
The source and the ELF were restored between functions. Each comparison used the linked
address in the requested unit.

Each result is **differing lines / score / built bytes**. Equal results are grouped.
The names after each row ID in the MJS log identify the forms below. Controls repeat a published
measurement to isolate the effect of this round's change. Counts of new forms exclude controls.
F1 wraps one statement in `do { S; } while (0);`. Nothing wraps an entire lookup block.
Including the F216 follow-ups, the three jobs made 132 isolated linked comparisons.
These cover four stock bodies, four further controls and 124 new forms
(55 for F216, 22 for F139, 18 for F094 and 29 for F020).

For the compiler evidence the same job used `m2ctx.unit_compiler` and
`configure.cc_stages` for the unit, preprocessed its single open guard and ran the project's
cc1 with `-da -dumpbase hand.c` in scratch. Numbers in the analysis are cc1 instruction IDs
and pseudo registers within that dump. `sched` precedes allocation and `sched2` follows it.
Target order and register use come from the corresponding reference functions. The build
uses the normal unit flags throughout [D1].

## F216 · st17/air_battle_timeline · Stg_spawn_linked_records

[Previous clamp form](hard-m7-hardhand4.md#st17-stg_spawn_linked_records-srcovlst17air_battle_timelinec-1096-b). The target needs 1096 B. The aim was to
end the lifetime of the header's 1 when the copied kind replaces the local, leaving a fresh
1 for the signed clamp.

Start with F1 on the Y store and the fixed-point stores in X, Y, Z order. `plain`
keeps one animation store after the clamp. `arms` duplicates that store on the two outcomes
of the clamp, as in `dup_control`. Each `kind` form sets a local to 1 for f00 and f04, then
overwrites it with the owner's f03 for the kind copy. `reuse` sets the same local again
for the two animation choices. `mark_anim` instead wraps each assignment of animation 1 in F1.
In `tail` both paths select the animation into a local and store it just before publishing the
pool record. `tail_pre` selects 1 before the clamp. Each `boundary` adds a separate F1 on
one operation in `plain` (stock increment, owner link or cap store).

| Form in 261217-021229-bcf6df | New forms | Lines / score / bytes |
|---|---:|---|
| Full NON_MATCHING and isolated stock | – | 25 / 625 / 1092 |
| `dup_control` | – | 8 / 430 / 1096 |
| `plain_kind` and `arms_kind`, each s32 or u8 | 4 | 4 / 70 / 1096 |
| `plain_reuse`, s32 or u8 | 2 | 12 / 450 / 1096 |
| `arms_reuse`, s32 or u8 | 2 | 6 / 80 / 1096 |
| `plain_mark_anim` and `arms_mark_anim` | 2 | 8 / 430 / 1096 |
| `tail` and `tail_pre`, each s32 or u8 | 4 | 16 / 665 / 1096 |
| `grow_boundary` | 1 | 28 / 965 / 1096 |
| `owner_boundary` | 1 | 17 / 530 / 1096 |
| `cap_boundary` | 1 | 16 / 375 / 1092 |

In stock CSE the header 1 (insn 31, pseudo 82) still feeds animation store 195.
`sched2` assigns it to a3. Even though `dup_control` has two new 1s in CSE (125 and
126), by `combine` both stores 205 and 215 use 82 again. The useful change is
`plain_kind_s32`, with this header and the original single store after the clamp.

```c
active = 1;
pool_rec->f00 = active;
pool_rec->f02 = 0xA;
pool_rec->f04 = active;
active = owner->f03;
pool_rec->f03 = active;
```

With `s32 active`, insns 31 and 206 retain separate pseudos 77 and 124 through
`sched`, then get v1 and v0 in `sched2`, as required. Two differences remain
in the kind copy and two in the coordinate setup. The Z clear (72) precedes
the X reload (95) in `combine`,
and both scheduling passes keep that order. The target reloads X at +0x6c before
clearing Z, then reloads Z.

### Finishing the X reload in the same hand round

MJS `261217-023514-616dea` starts from `plain_kind_s32` with the owner link written as
`STG_SET_HALF_PAIR_WORD(pool_rec->f328, pool_rec->f32A, PS1_A(owner))` in every form
(`pair`). The two adjacent halfwords are real unsigned fields. Use the same linked
comparison and dump method as above. The `OFF` rows additionally locate changed
words outside relocation sites in the two objects. Only the linked comparison
decides the result.

`no_wrap` drops the Y boundary. `xzy` keeps it but restores the X, Z, Y fixed-point
order. `swap` moves the boundary and `add` adds a second one. The sites are the
kind load, kind copy, X clear, Z clear, rotation Z clear and fixed X store.
For `early`, move the full fixed X assignment before the named clear. For `active`
and `px`, read X there into the reused local or a fresh s32 and leave the shift
and store at the original site. The four insertion points are the clears of
pos.z, rot_z, rot_x and vel_z.

The `y` and `z` families reuse `active` for −0x400 or zero. `load` puts F1
on the assignment to the local, `store` on the write to the coordinate.
`use` keeps the original Y boundary. In `y_use` this surrounds both assignments,
so that one is a diagnostic only and falls outside F1. The last four forms set
the animation 1 in `active` or a fresh `s32 anim` immediately before assigning
`level` or testing the signed clamp.

| Form in 261217-023514-616dea | New forms | Lines / score / bytes |
|---|---:|---|
| `pair` | 1 | 4 / 70 / 1096 |
| `no_wrap` | 1 | 15 / 490 / 1096 |
| `xzy` | 1 | 8 / 90 / 1096 |
| `swap_kind`, `swap_copy` | 2 | 23 / 625 / 1100 |
| `swap_x` | 1 | 24 / 490 / 1100 |
| `add_kind`, `add_copy`, `add_x` | 3 | 16 / 280 / 1100 |
| `swap_z` | 1 | 8 / 340 / 1096 |
| `add_z` | 1 | 6 / 425 / 1096 |
| `swap_rz` | 1 | 8 / 535 / 1096 |
| `add_rz` | 1 | 8 / 485 / 1096 |
| `swap_fx` | 1 | 30 / 1100 / 1100 |
| `add_fx` | 1 | 27 / 895 / 1100 |
| `early_z`, `px_z` | 2 | 21 / 360 / 1100 |
| `active_z` | 1 | 22 / 505 / 1100 |
| `early` and `px`, each at `rz`, `rx`, `vz` | 6 | 4 / 70 / 1096 |
| `active` at `rz`, `rx`, `vz` | 3 | 11 / 450 / 1096 |
| `y_use`, `y_store` | 2 | 6 / 80 / 1096 |
| `y_load` | 1 | 4 / 20 / 1096 |
| `z_use` | 1 | 4 / 70 / 1096 |
| `z_load` | 1 | 7 / 280 / 1096 |
| `z_store` | 1 | 8 / 340 / 1096 |
| `active_level`, `active_if` | 2 | 20 / 495 / 1096 |
| `anim_level`, `anim_if` | 2 | 16 / 910 / 1096 |

For `pair`, the differences outside relocations are at +0x58, +0x60, +0x6c
and +0x70. Pulling X ahead of the Z clear in `early_z` and `px_z` brings
the Y reload ahead of that clear too in `sched2` and costs a word.
`y_load` fixes the order at +0x6c and +0x70, but now differs at +0x58,
+0x60, +0x64 and +0x68. All 37 trials still differ in the linked comparison.

### Register choice at +0x58

MJS `261217-024617-aa9fbf` repeated two controls and stopped on its first new form.

| Form | New forms | Lines / score / bytes |
|---|---:|---|
| `ctrl_pair` | – | 4 / 70 / 1096 |
| `ctrl_y_load` | – | 4 / 20 / 1096 |
| `direct_z0` | 1 | linked MATCH / 1096 |

In `ctrl_y_load` all four operations have the right order but use v1 where
the target uses v0. In `combine` the header 1 (31), the kind read and copy
(46, 49) and Y setup (58, 70) all use pseudo 77. The first scheduler
already puts the X reload (96) before clearing Z (73). Allocation in
`greg` ties all four wrong registers to the header's v1.

`direct_z0` copies f03 directly, assigns −0x400 to a second s32 inside F1
and reuses the header local for the Z clear. Now the last use of the
header 1 is the store to f04 (42). In `combine` and `sched`, the kind
(45, 47) uses pseudo 85 and Y (56, 68) uses 78. Both get v0 in `greg`,
while 77 gets v1. Both scheduling passes put the X reload (97) before
the Z clear (74). Animation 1 still gets its own load (208) in v0.
There were zero differing words outside relocations and the normal
linked comparison matched all 1096 bytes.

The promotion is FAKEMATCH under [P1] and [P3] for F1 and parked constants.
The pool owner link uses the computed pair on aligned f328 and f32A
([M32], [M34]). The other link is a single word in a class 0x40 pod at
+0x3c0, the address passed by `St17_group_12_dispatch_f03_variant`.
The committed source also makes the existing unsigned access to the
signed stock halfword explicit with a corresponding `u16 *` cast.
The naming pass calls the two locals `header_flag_or_z` and `initial_y`.
The registered fixture stays in place.

## F139 · st03/area_spawns_and_forest_scenes · St03_step_area_2_scene_select

[Earlier view and call experiment](hard-m7-fbxarg1.md#finding-l2-does-not-reproduce-asm-fact-2). The target needs 724 B. State 4
saves slot 0, calls `Scene_start_transition(0x60)` and puts the word back. Can a statement
boundary or a shared local let cc1 discard the slot address at the call?

Use a single view throughout states 4 and 5, either `Scene_slot_actors[0]` or `Scene_work.f24`.
Save the word in its existing `u32` or reuse the state 0 `u8 *spawned` with `PS1_P` and `PS1_A`.
Each combination has five F1 placements, with **separate** wrappers on the named statements.
The last two forms instead use the state 5 `ObjHdr *actor` for the state 4 save and restore.
The state 3 no-argument call is unchanged throughout. No scalar extern, mixed view or new call type.

| Form in 261217-021229-bcf6df, same result for either view | New forms | Lines / score / bytes |
|---|---:|---|
| Full NON_MATCHING and isolated stock | – | 37 / 1132 / 728 |
| `word_load` | 2 | 37 / 1132 / 728 |
| `word_call`, `word_store`, `word_both` (load and store), `word_all` | 8 | 36 / 887 / 728 |
| `shared_load` | 2 | 53 / 1102 / 732 |
| `shared_call`, `shared_store`, `shared_both`, `shared_all` | 8 | 52 / 857 / 732 |
| `save_actor` | 2 | 41 / 1212 / 728 |

The first divergence in `array_word_call` is address reuse. CSE has two address
definitions for `Scene_slot_actors`, insn 387 (pseudo 108) before call 397 and
409 (109) after it. By `combine` the second is gone. The first scheduler retains
108 across the call and `sched2` gives it s0. The target saves the slot word in
s0 and rebuilds the address for the restore. Carrying the address too costs a
saved register. None of the 22 forms reaches 724 B. The pointer trials only
measure allocation. They do not establish a round trip for every raw slot word.
Keep the original word save and restore, FUNCTIONAL.

## F094 · main/collide_moji_hud · Hud_draw_weapon_gauge

[Earlier lookup experiments](hard-m7-fbmain2.md#f094-hud_draw_weapon_gauge-520-b-frame-0x38). The target needs 520 B.
Keep the sibling frame pad and the signed selector. Use the real height branch to see
whether cc1 will materialize the table address and unlimited marker before loading the selector.

`base_in_arms` makes the zero height an explicit else and puts the base sprite call in both arms.
`tab` sets a `u32 *` to `Weapon_slot_stat_tables`, `cap` sets an `s32` to 32767, and `pair` does both.
`pre` and `post` set the locals in each arm before or after its call. `hoist` uses the same
assignments in each arm but one call after the join. `init` leaves the height code unchanged
and gives each initializer its own F1 before or after the base call. Finally, `reuse_limit`
sets both locals after the call and reuses the signed or unsigned limit as the fill top.
The lookup itself stays outside all these wrappers.

In MJS `261217-021229-bcf6df` the full NON_MATCHING unit gave 38 / 890 / 516 and
isolated stock gave 24 / 820 / 516. Of 18 new forms, `base_in_arms` gave 53 / 1195 / 516
and both widths of `reuse_limit` gave 34 / 2190 / 512. The other 15 were as follows.

| Local | pre | post | hoist | init_before | init_after |
|---|---|---|---|---|---|
| tab | 44 / 1045 / 520 | 37 / 620 / 520 | 16 / 670 / 520 | 24 / 820 / 516 | 24 / 820 / 516 |
| cap | 56 / 1225 / 516 | 52 / 1000 / 516 | 27 / 850 / 516 | 31 / 1070 / 516 | 23 / 625 / 516 |
| pair | 45 / 1050 / 520 | 37 / 430 / 520 | 14 / 660 / 520 | 31 / 1070 / 516 | 23 / 625 / 516 |

The target sets the table base and limit in a2 and a3 after the first sprite call,
before reading the signed selector. Isolated stock CSE defines the table base at
93 (pseudo 103) after selector load 82. By `combine` it is part of memory access 104.
The limit arrives only at 148. Moving both initializations into the height arms
(`pair_hoist`, fewest lines) goes too far. CSE and `sched` have both definitions
(62/65 and 76/79, pseudos 84/85) **before** call 96. In `sched2` the pair occupies
s0/s1 across the call and the selector at 101 reads through s2. The lower score
of `pair_post` still leaves 37 lines. Duplicating these assignments to get the
right size adds work to the source and leaves the wrong register lifetimes.
Keep the original lookup, FUNCTIONAL.

## F020 · main/cd_loader · Sound_init

[Earlier short seed](hard-m7-hardhand7.md#starting-forms). The target needs 436 B.
All trials start with `short_control`. It assigns 127 to `i` after storing the queue tail,
uses it for both volumes, all four fades and both serial levels, and keeps the earlier
slot loop with `s16 empty`, `u16 unused` and F1 on `unused = 0xFF;`.

`index` narrows `i` itself. `level` uses a narrow level and leaves both loops on `s32 i`.
`level_bank` reuses that level for the bank loop. `widen` and `divide` copy 127 from
`i` to the narrow level. In `widen` the serial call uses `i`, in `divide` the two
volume stores use `i`, with the other consumers on the narrow copy. In the separate
`clear` family one zero supplies the initial clears, both serial calls, the reverb
clears and the environment value. It is set before the table-size call, before the
queue store or just after the queue store.

In MJS `261217-021229-bcf6df` the full NON_MATCHING unit gave 40 / 960 / 436,
isolated stock 25 / 885 / 436 and `short_control` 3 / 65 / 436. The 29 new forms
include 20 level and loop variants and nine ways to share the zero.

| Type | index | level | level_bank | widen | divide |
|---|---|---|---|---|---|
| s16 | 37 / 2665 / 476 | 23 / 825 / 436 | 25 / 1555 / 456 | 23 / 825 / 436 | 23 / 825 / 436 |
| u16 | 25 / 1730 / 456 | 23 / 825 / 436 | 17 / 1055 / 448 | 23 / 825 / 436 | 23 / 825 / 436 |
| u8 | 43 / 2480 / 456 | 23 / 825 / 436 | 35 / 1805 / 448 | 23 / 825 / 436 | 24 / 775 / 440 |
| s8 | 50 / 3070 / 496 | 19 / 620 / 456 | 34 / 1940 / 476 | 19 / 620 / 456 | 27 / 865 / 448 |

| Type of `initial` | clear at table | clear at queue | clear at tail |
|---|---|---|---|
| s32 | 3 / 65 / 436 | 3 / 65 / 436 | 3 / 65 / 436 |
| s16 | 11 / 181 / 436 | 11 / 181 / 436 | 11 / 181 / 436 |
| u8 | 7 / 155 / 436 | 7 / 155 / 436 | 7 / 155 / 436 |

In `clear_s32_table`, `combine` has the queue address (31, pseudo 75), the tail
store (33), the level 127 (36, pseudo 72), and the two argument clears (102, 104).
The first scheduler moves 36 immediately after tick call 28, ahead of both
clears and the queue address. `sched2` keeps 127 in v1 at +0x2c. The target
wants it at +0x3c, after the clears and address but before the tail store.
No width or placement improved on the three lines already tried with the
permuter in hardhand7. Leave the original FUNCTIONAL body and fixture intact.

## Rechecking the committed bodies

After the normal build, `make expected` and `make pc PC_JOBS=4`, run this block with
`.venv/bin/python -u` in MJS.
It verifies the normal linked match for F216 and the three full NON_MATCHING
line counts, and looks for each function in the compiler's allocation and scheduling dumps.
The trial numbers above use the separate single-guard builds.

Run each fixture in the normal PC binary first. For a separate check of teardown,
relink the same objects in scratch with a wrapper around the test runner's main.
Compare all PS1 RAM and scratchpad bytes across each test. This leaves the original
binary, its revision stamp, the fixtures and the game objects alone.

```python
import re
import shlex
import subprocess as sp
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, "tools")
import configure
import diff
import m2ctx

rows = [
    ("st17/air_battle_timeline", "Stg_spawn_linked_records", 0),
    ("st03/area_spawns_and_forest_scenes", "St03_step_area_2_scene_select", 37),
    ("main/collide_moji_hud", "Hud_draw_weapon_gauge", 38),
    ("main/cd_loader", "Sound_init", 40),
]
for name, fn, lines in rows:
    unit = diff.resolve(Path.cwd(), fn, name)
    flags = ["--nonmatching"] if lines else []
    p = sp.run([sys.executable, "tools/diff.py", fn, "--unit", name, *flags],
               stdout=sp.PIPE, text=True)
    verdict = p.stdout.splitlines()[-1].strip()
    print(verdict)
    prefix = f"diff: {fn} ({name})"
    if lines:
        if p.returncode != 1 or not verdict.startswith(f"{prefix} (nonmatching): {lines} differing lines"):
            raise SystemExit(2)
    elif p.returncode != 0 or verdict != f"{prefix}: MATCH":
        raise SystemExit(2)
    c = m2ctx.unit_compiler(name, source=unit["source"])
    defines = (configure.NON_MATCHING_DEFINE,) if lines else ()
    cpp, cc1, _, _ = configure.cc_stages(c, c["g"], defines)
    pp = sp.check_output([*cpp, unit["source"]])
    cc1[0] = str(Path(cc1[0]).absolute())
    with tempfile.TemporaryDirectory(prefix="handround2-") as d:
        sp.run([*cc1, "-da", "-dumpbase", "hand.c"], cwd=d, input=pp,
               stdout=sp.DEVNULL, check=True)
        stages = set()
        for f in Path(d).iterdir():
            if re.search(r"(?m)^;; Function " + fn + r"\b", f.read_text(errors="replace")):
                stages.add(f.suffix[1:])
        print(fn, "cc1 -da", sorted(stages))
        if not {"sched", "lreg", "greg", "sched2"}.issubset(stages):
            raise SystemExit(2)

tests = ["st17_Stg_spawn_linked_records",
         "st17_St17_place_player_for_entry_mode_2",
         "st17_St17_place_player_for_entry_mode_3",
         "st03_St03_step_area_2_scene_select", "Hud_draw_weapon_gauge", "Sound_init"]
runner = "build/pc/pc_functest"
for test in tests:
    print("fixture", test)
    sp.run([runner, "--only", test], check=True)

wrapper = """
#include <stdio.h>
#include <string.h>
#include "memmap.h"
extern unsigned char ps1ram[PS1_RAM_SIZE], g_scratch[PS1_SCRATCH_SIZE];
extern int __real_main(int, char **);
int __wrap_main(int argc, char **argv) {
    static unsigned char ram[sizeof ps1ram], scratch[sizeof g_scratch];
    memcpy(ram, ps1ram, sizeof ram);
    memcpy(scratch, g_scratch, sizeof scratch);
    int rc = __real_main(argc, argv);
    if (memcmp(ram, ps1ram, sizeof ram)) return 3;
    if (memcmp(scratch, g_scratch, sizeof scratch)) return 4;
    puts("RAM and scratch identical");
    return rc;
}
"""
with tempfile.TemporaryDirectory(prefix="handround2-") as d:
    probe = Path(d) / "restore"
    source = Path(d) / "restore.c"
    source.write_text(wrapper)
    cmds = sp.check_output(["ninja", "-f", "build/pc/build.ninja", "-t", "commands", runner],
                           text=True)
    link = shlex.split(cmds.splitlines()[-1].split(" && ", 1)[0])
    out = link.index("-o") + 1
    if link[0] != "gcc" or link[out] != runner:
        raise SystemExit("unexpected pc_functest link command")
    link[out] = str(probe)
    sp.run([*link, "-Iinclude", "-Wl,--wrap=main", source], check=True)
    for test in tests:
        result = sp.check_output([probe, "--only", test], text=True)
        if "RAM and scratch identical" not in result.splitlines():
            raise SystemExit(f"{test}: main wrapper did not report a comparison")
        print("restore", test, "RAM and scratch identical")
```
