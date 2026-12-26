"""1.0's way for a run with --play, which since 2.0-test4 starts with control scheme 2.0 and seven game options on (docs/pc-port.md, "Option table").
A tool or test that replays recorded buttons or compares with the original names the old way itself, with these.

"Fix flicker" is the ninth a player starts with on (m7-padcross20a), and it alone changes pictures only. Its old way is not one value: it followed the
renderer, off with the original one and on with the High resolution one, as a developer run's still does. options() names that (`high`: the run draws
with the High resolution renderer); CONFIG is the eight and says nothing of it, so a run with that file alone has the player's Fix flicker."""
ROWS = {"controls.scheme": "1.0", **{f"game.{name}": "off" for name in (
    "run_and_shoot", "fast_loading", "save_anywhere", "play_timer", "skip_cutscenes", "mash_text", "long_drops")}}
CONFIG = "[options]\n" + "".join(f"{key}={value}\n" for key, value in ROWS.items())     # for config-2.0.ini


FLICKER = "graphics.fix_flicker"


def options(cd_timing=False, high=False):
    """The same as arguments, and Fix flicker as it was with this renderer. With --cd-timing (`cd_timing`) without fast_loading, which that option
    already turns off and refuses beside it."""
    return [arg for key, value in {**ROWS, FLICKER: "on" if high else "off"}.items() if not (cd_timing and key == "game.fast_loading")
            for arg in ("--option", f"{key}={value}")]
