"""1.0's way for a run with --play, which starts with control scheme 2.0, Fix flicker and eight game options on (docs/pc-port.md, "Option table").
A tool or test that replays recorded buttons or compares with the original names the old way itself, with these."""
ROWS = {"controls.scheme": "1.0", "graphics.fix_flicker": "off", **{f"game.{name}": "off" for name in (
    "run_and_shoot", "fast_loading", "save_anywhere", "play_timer", "skip_cutscenes", "mash_text", "long_drops", "pause_background")}}
CONFIG = "[options]\n" + "".join(f"{key}={value}\n" for key, value in ROWS.items())     # for config-2.0.ini


def options(cd_timing=False):
    """The same as arguments. With --cd-timing (`cd_timing`) without fast_loading, which that option already turns off and refuses beside it."""
    return [arg for key, value in ROWS.items() if not (cd_timing and key == "game.fast_loading") for arg in ("--option", f"{key}={value}")]
