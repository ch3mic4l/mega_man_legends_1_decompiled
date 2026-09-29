# asm-differ settings (tools/asm-differ/diff.py, run from the repo root); tools/diff.py wraps it.
def apply(config, args):
    config["arch"] = "mipsel"
    config["expected_dir"] = "expected/"
    config["source_directories"] = ["src", "include"]
    config["make_command"] = ["ninja"]
    config["objdump_executable"] = "mipsel-linux-gnu-objdump"
    config["show_line_numbers_default"] = False
