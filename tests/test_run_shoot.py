"""Run the shared action and attack steps with synthetic pad samples and map parts."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def test_run_shoot(tmp_path):
    flags = ["gcc", "-std=gnu17", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude",
             "-funsigned-char", "-fno-strict-aliasing", "-fwrapv", "-fno-inline",
             "-ffunction-sections", "-fdata-sections", "-O1"]

    def run(*args):
        return subprocess.run(args, cwd=ROOT, check=True, stdout=subprocess.PIPE).stdout

    # Compile a control with just this feature's hook lines removed. Compare
    # the whole actor after each pad step, including the disabled feature.
    traces = []
    for hooks in (False, True):
        objects = []
        for unit in ("actor_actions", "weapon_attacks", "collide_moji_hud"):
            code = (ROOT / f"src/main/{unit}.c").read_text()
            if not hooks:
                code = "".join(line for line in code.splitlines(True) if not
                               line.strip().startswith(("PC_HOOK(run_", "PC_HOOK(fire_blocks_move,",
                                                        "PC_HOOK(shot_moves,")))
            source = tmp_path / f"{unit}.c"
            source.write_text(code)
            obj = source.with_suffix(".o")
            run(*flags, "-c", source, "-o", obj)
            if unit == "actor_actions":
                run("objcopy", "--weaken-symbol=Actor_seek_target", obj)
            objects.append(obj)
        exe = tmp_path / "pad"
        run(*flags, "-Wl,--gc-sections", "tests/run_shoot.c", "src/pc/features/run_shoot.c",
            *objects, "-o", exe)
        traces.append(run(exe))
        if hooks:
            assert run(exe, "enabled", "controls") == run(exe, "disabled", "controls")
            run(exe, "enabled")
    assert traces[0] and traces[0] == traces[1]
