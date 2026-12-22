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
    for variant in ("control", "normal", "mutant"):
        objects = []
        for unit in ("actor_actions", "weapon_attacks", "collide_moji_hud"):
            code = (ROOT / f"src/main/{unit}.c").read_text()
            if variant == "control":
                code = "".join(line for line in code.splitlines(True) if not
                               line.strip().startswith("PC_HOOK(run_"))
            if variant == "mutant" and unit == "actor_actions":
                # Swap turn priority only for the firing twin.
                start = code.index("void Actor_action_choose_followup(u8 *rec) {")
                body = code[start:code.index("\n}", start)+2]
                left = "Actor_try_move_left(rec, 0) != 0"
                forward = "Actor_try_move_forward(rec) != 0"
                assert left in body and forward in body
                code += "\n" + body.replace("Actor_action_choose_followup", "swapped_turn").replace(
                    left, "PLACEHOLDER").replace(forward, left).replace("PLACEHOLDER", forward) + "\n"
            source = tmp_path / f"{unit}.c"
            source.write_text(code)
            obj = source.with_suffix(".o")
            run(*flags, "-c", source, "-o", obj)
            if unit == "actor_actions":
                run("objcopy", "--weaken-symbol=Actor_seek_target", obj)
            objects.append(obj)
        exe = tmp_path / "pad"
        run(*flags, "-D" + variant.upper(), "-Wl,--gc-sections", "tests/run_shoot.c",
            "src/pc/features/run_shoot.c", *objects, "-o", exe)
        if variant != "mutant":
            traces.append(run(exe))
        for mode in ("matrix", "random"):
            if variant == "mutant":
                failure = subprocess.run([exe, "enabled", mode], capture_output=True)
                assert failure.returncode == 1 and failure.stderr.startswith(mode.encode() + b" seed=")
                print("mutation caught", failure.stderr.decode().strip())
                continue
            # Stream the full disabled traces to disk for exact comparison.
            path = tmp_path / f"{variant}-{mode}"
            with path.open("wb") as out:
                subprocess.run([exe, "disabled", mode], stdout=out, check=True)
            if variant == "normal":
                run("cmp", tmp_path / f"control-{mode}", path)
                run(exe, "enabled", mode)
                print(mode, "disabled and enabled twins passed")
        if variant == "normal":
            assert run(exe, "enabled", "controls") == run(exe, "disabled", "controls")
            run(exe, "enabled")
    assert traces[0] and traces[0] == traces[1]
