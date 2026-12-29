"""Three programs of the running game's tests, compiled for the step `make pc-vk-compile`, which has no disc: tests/pc_options_live.c, whose own
tests (test_options_live.py, test_gfx_rows_live.py) are skipped without one, tests/pc_gfx_rows.c, whose tests need no Vulkan build, and tests/pc_upscale_play.c, which only the card check
tools/pc/upscale_play.py builds. Each by its tests' own build function; nothing is run."""
import pytest

from test_gfx_rows import program  # noqa: F401  (the fixture: tests/pc_gfx_rows.c)
from test_pc_overlay import compile_probe
from test_pc_steady import WITH_VULKAN

pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="make pc-vk-compile")


def test_the_live_program_compiles(tmp_path):
    assert compile_probe("tests/pc_options_live.c", tmp_path)[0].is_file()


def test_the_upscaled_play_program_compiles(tmp_path):
    assert compile_probe("tests/pc_upscale_play.c", tmp_path)[0].is_file()


def test_the_rows_program_compiles(program):  # noqa: F811
    assert program.is_file()
