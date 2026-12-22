"""Check the real tree independently of the synthetic configure_pc fixture."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import configure_pc  # noqa: E402


def test_game_builds_and_installs_aim():
    _, _, sdl, *_ = configure_pc.pc_sources(ROOT)
    assert "src/pc/features/aim/aim.c" in sdl
    main = (ROOT / "src/pc/game/pc_main.c").read_text()
    assert 'strcmp(argv[i], "--aim-2.0") == 0' in main
    assert "pc_hooks_set_aim(&aim_hooks);" in main
    assert "pc_hooks_set_pass_start(on_aim_pass);" in main
