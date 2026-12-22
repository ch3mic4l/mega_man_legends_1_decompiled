"""Exercise the shared menu and save handlers against synthetic PS1 memory."""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def test_start_menu_save(tmp_path):
    def run(*args):
        return subprocess.check_output(args, cwd=ROOT)

    flags = ["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude",
             "-funsigned-char", "-fno-strict-aliasing", "-fwrapv", "-fno-inline",
             "-ffunction-sections", "-fdata-sections", "-O1"]
    symbols = (ROOT / "config/symbols.us.main.txt").read_text()
    addresses = dict(re.findall(r"^(\w+) = 0x(\w+);", symbols, re.M))
    traces = []
    for hooks in (False, True):
        objects = []
        for unit in ("src/main/collide_moji_hud", "src/main/start_menu", "src/main/memcard_save",
                     "src/pc/features/start_menu_save", "src/pc/runtime/ps1ram", "tests/start_menu_save"):
            src = ROOT / (unit + ".c")
            obj = tmp_path / (unit.replace("/", "_") + ".o")
            if not hooks and unit.startswith("src/main"):
                lines = src.read_text().splitlines(True)
                src = tmp_path / src.name
                src.write_text("".join(s for s in lines if "PC_HOOK(save_" not in s))
            run(*flags, "-c", src, "-o", obj)
            if unit.startswith("src/main"):
                for name in ("Start_status_strip_draw", "Save_encode_title_glyphs", "Save_header_build",
                             *(f"Buster_sort_parts_by_stat{i}" for i in range(1, 5))):
                    run("objcopy", "--weaken-symbol=" + name, obj)
            objects.append(obj)

        # Bind overlapping data labels as in the game. The packer writes the
        # ring while the loader reads labels inside it and the stage request.
        names = set(re.findall(r" U (\w+)", run("nm", "-u", *objects).decode()))
        aliases = []
        for name in sorted(names):
            addr = int(addresses.get(name, name[2:] if re.fullmatch(r"D_800[0-9A-F]{5}", name) else "0"), 16)
            if 0x80080000 <= addr < 0x80100000:
                aliases.append(f"-Wl,--defsym={name}=ps1ram+{addr - 0x80000000}")
        exe = tmp_path / "save"
        run(*flags, "-Wl,--gc-sections", *objects, *aliases, "-o", exe)
        traces.append(run(exe))
        if hooks:
            run(exe, "on")
    assert traces[0] and traces[0] == traces[1]
