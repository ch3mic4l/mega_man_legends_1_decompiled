"""1.0's way for a run with --play, which starts with control scheme 2.0, Fix flicker and eight game options on (docs/pc-port/option-table.md, "Option table").
A tool or test that replays recorded buttons or compares with the original names the old way itself, with these.

"Fix flicker" is on for a player too (m7-padcross20a), and it alone changes pictures only. Its old way is not one value: it followed the
renderer that DRAWS, off with the original one and on with the High resolution one, as a developer run's still does. So options() is told the renderer
(by name: no call without it), and names both together: the renderer's own word and Fix flicker as it was with it. A caller names no renderer of its
own beside it; checked() refuses a whole command whose words do not fit each other (m7-padcross20afix1: tools/pc/backdrop_play.py drew with Vulkan
beside the original renderer's Off). The window's presenter (MML_VK_PRESENT) is no renderer: tools/pc/win/vk_run.ps1 draws with the original one.
CONFIG is the nine rows of ROWS and says nothing of Fix flicker or the renderer, so a run with that file alone has the player's Fix flicker, on."""
import re

ROWS = {"controls.scheme": "1.0", **{f"game.{name}": "off" for name in (
    "run_and_shoot", "fast_loading", "save_anywhere", "play_timer", "skip_cutscenes", "mash_text", "long_drops", "pause_background")}}
CONFIG = "[options]\n" + "".join(f"{key}={value}\n" for key, value in ROWS.items())     # for config-2.0.ini


FLICKER = "graphics.fix_flicker"
RENDERER = "graphics.renderer"
DRAWS = {"original": "off", "vulkan": "on"}     # the renderer that draws: Fix flicker as it was with it (src/pc/features/options/option_table.c default_of)
ROW_DRAWS = {"original": "original", "high": "vulkan"}      # the option row's values (option_table.c `renderers`)
SHADOW = re.compile(r"shadow(:[1-9][0-9]{0,5})?")       # --renderer shadow[:N]: the original renderer draws what is shown (src/pc/features/renderer_opt.c)


def options(*, renderer, cd_timing=False):
    """The same as arguments, with the renderer that draws ("original" or "vulkan": its --renderer word is part of the list) and Fix flicker as it
    was with that renderer. With --cd-timing (`cd_timing`) without fast_loading, which that option already turns off and refuses beside it."""
    if renderer not in DRAWS:
        raise ValueError(f"no such renderer {renderer!r}: {sorted(DRAWS)}")
    return [*(arg for key, value in {**ROWS, FLICKER: DRAWS[renderer]}.items() if not (cd_timing and key == "game.fast_loading")
              for arg in ("--option", f"{key}={value}")), "--renderer", renderer]


def draws(command):
    """The renderer that draws in a run of this command, by its words: "original" or "vulkan"; None when no word names one (then the settings
    file or the program's default decides). The forms are pc_game's own: `--renderer original|vulkan|shadow[:N]` and the option row
    `graphics.renderer=original|high` (after --option). Any other word about the renderer, and two words that name different ones, are refused."""
    words, named = [str(word) for word in command], set()
    for i, word in enumerate(words):
        if word == "--renderer":
            value = words[i + 1] if i + 1 < len(words) else ""
            if value not in DRAWS and not SHADOW.fullmatch(value):
                raise ValueError(f"--renderer {value!r}: not original, vulkan or shadow[:N]")
            named.add(value if value in DRAWS else "original")
        elif word.startswith(RENDERER + "="):
            value = word.split("=", 1)[1]
            if value not in ROW_DRAWS or i == 0 or words[i - 1] != "--option":
                raise ValueError(f"{word!r}: not --option {RENDERER}=original|high")
            named.add(ROW_DRAWS[value])
        elif "--renderer" in word or RENDERER in word:       # --renderer=vulkan, --option=graphics.renderer=high, the row without a value
            raise ValueError(f"{word!r}: a word about the renderer that pc_game does not have")
    if len(named) > 1:
        raise ValueError(f"the command names two renderers: {sorted(named)}")
    return named.pop() if named else None


def checked(command):
    """`command`, a list of words that starts the game the old way: refused (ValueError) unless it names its renderer and names Fix flicker once,
    as it was with that renderer. So no replay draws with another Fix flicker than before m7-padcross20a without saying so."""
    words = [str(word) for word in command]
    renderer = draws(words)
    if renderer is None:
        raise ValueError("the command names no renderer: the settings file would choose it, and Fix flicker followed it")
    said = [word.split("=", 1)[1] for i, word in enumerate(words) if word.startswith(FLICKER + "=") and i and words[i - 1] == "--option"]
    if said != [DRAWS[renderer]] or sum(FLICKER in word for word in words) != 1:
        raise ValueError(f"Fix flicker is named {said or 'not at all'} beside the {renderer} renderer: it was {DRAWS[renderer]} with it")
    return command
