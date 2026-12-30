"""A save made in the opening ruin says Ocean Tower in the save and load lists, an empty slot still says No data. (docs/design-2.0/save-timer.md).

tests/save_label.c runs the game's own slot screens over random cards; tests/save_label_game.py plays the real game."""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
FEATURE, SCREENS = "src/pc/features/start_menu_save.c", "src/main/memcard_save.c"
LIST = "PC_HOOK(save_label, 1, rec, PS1_P(u8, Save_slot_label_buffers[i]));"
ASKED = "PC_HOOK(save_label, ((SaveSlotRecord *)rec)->read_status == 0, rec, PS1_P(u8, Save_slot_label_buffers[5]));"
WRITTEN = "PC_HOOK(save_label, 1, rec, PS1_P(u8, Save_slot_label_buffers[5]));"
FAULTS = [      # file, text, replacement, the check that must refuse it
    (SCREENS, LIST, "", "a used slot in the list"),
    (SCREENS, ASKED, "", "a used slot in the question"),
    (SCREENS, WRITTEN, "", "the slot just written"),
    (SCREENS, ASKED, ASKED.replace("((SaveSlotRecord *)rec)->read_status == 0", "1"), "an empty slot in the question"),
    (FEATURE, "names_places && used &&", "names_places &&", "an empty slot in the question"),
    (FEATURE, "record[0] == 'S' && record[1] == 'C' &&", "", "an empty slot in the list"),
    (FEATURE, "record[0x100] == STAGE_OPENING_RUIN", "record[0x100] <= STAGE_TITLE", "a used slot in the list"),
    (FEATURE, '"Ocean Tower"', '"Ocean Towen"', "a used slot in the list"),
    (FEATURE, 'letters(label, "Ocean Tower");', 'letters(label, "Ocean Tower"), ((u8 *)record)[0x100] = 3;', "the record of a slot"),
    (FEATURE, 'letters(label, "Ocean Tower");', 'letters(label, "Ocean Tower"), label[13] = 1;', "memory beside the labels")]


def test_save_label(tmp_path):
    def run(*args):
        return subprocess.check_output(args, cwd=ROOT)

    flags = ["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude", "-funsigned-char", "-fno-strict-aliasing", "-fwrapv",
             "-fno-inline", "-ffunction-sections", "-fdata-sections", "-O1"]
    addresses = dict(re.findall(r"^(\w+) = 0x(\w+);", (ROOT / "config/symbols.us.main.txt").read_text(), re.M))
    objects = {}

    def compile_one(unit, source=None):
        obj = tmp_path / (Path(unit).stem + ("_test.o" if unit.startswith("tests") else ".o"))
        run(*flags, "-iquote", (ROOT / unit).parent, "-c", source or ROOT / unit, "-o", obj)
        if unit == SCREENS:     # the card itself and the packer are the test's
            for name in ("Card_file_read", "Card_file_write", "Card_probe", "Save_image_build", "Save_image_seal", "Save_image_check"):
                run("objcopy", "--weaken-symbol=" + name, obj)
        objects[unit] = obj

    def link():
        names = set(re.findall(r" U (\w+)", run("nm", "-u", *objects.values()).decode()))
        data = {n: int(addresses.get(n, n[2:] if re.fullmatch(r"D_800[0-9A-F]{5}", n) else "0"), 16) for n in sorted(names)}
        exe = tmp_path / "label"
        run(*flags, "-Wl,--gc-sections", *objects.values(),
            *(f"-Wl,--defsym={n}=ps1ram+{a - 0x80000000}" for n, a in data.items() if 0x80080000 <= a < 0x80100000), "-o", exe)
        return subprocess.run([exe], cwd=tmp_path, capture_output=True, text=True)

    for unit in (SCREENS, FEATURE, "src/pc/features/options/option_table.c", "src/pc/features/save_rescue.c", "src/pc/runtime/ps1ram.c", "src/pc/runtime/finalizer.c", "tests/save_label.c"):
        compile_one(unit)
    good = link()
    assert good.returncode == 0 and good.stdout == "save label: 600 random cards\n", good.stderr
    for unit, text, replacement, refusal in FAULTS:
        source = (ROOT / unit).read_text()
        assert source.count(text) == 1, text
        mutant = tmp_path / "mutant.c"
        mutant.write_text(source.replace(text, replacement))
        compile_one(unit, mutant)
        bad = link()
        assert bad.returncode == -6 and f"save label: {refusal}, run " in bad.stderr, (text, replacement, bad)
        print("caught:", replacement or f"no {text}", "->", bad.stderr.strip())
        compile_one(unit)
