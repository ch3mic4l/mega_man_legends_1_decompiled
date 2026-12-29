"""Evidence from a pc_game run that requested a Vulkan window: on SDL's offscreen driver, or on the driver its caller names.

Each caller says which driver its launcher asked for, and the program's own line has to name that one: tools/pc/try_dist.py starts the packed
game itself on `offscreen` (the default here, and the only one it takes); tools/pc/fsr_play.py's windows go through tools/pc/gpu_run.py's
child_env, which sends them to the hidden screen of a card job (`x11`), so it passes gpu_run.window_driver()."""
import re


def problem(text, driver="offscreen"):
    # The drawing device and window can fail independently, even after startup.
    for warning in ("Vulkan cannot start:", "Vulkan stopped:", "using the original renderer",
                    "using the standard renderer", "not shown through Vulkan", "FSR 1 unavailable"):
        if warning in text:
            return f"unexpected {warning}"
    # video_vk.c: "pc_game: Vulkan: WHY; started again on DEVICE": the window lost its device once; still Vulkan, but not a clean run
    if re.search(r"^pc_game: Vulkan: ", text, re.M):
        return "unexpected pc_game: Vulkan: (the window lost its device and started again)"
    if re.search(r"--option\b.*has no effect", text):
        return "an --option has no effect"
    lines = text.splitlines()
    windows = [line for line in lines if line.startswith("pc_game: video=")]
    if not isinstance(driver, str) or not re.fullmatch(r"[a-z0-9]+", driver):
        return f"no video driver to expect: {driver!r}"
    if len(windows) != 1 or not re.fullmatch(rf"pc_game: video={driver} renderer=vulkan \(.+\)", windows[0]):
        return f"expected one {driver} Vulkan window, found {windows}"
    summaries = [line for line in lines if line.startswith("gpu_select: renderer=")]
    if len(summaries) != 1 or not re.fullmatch(
            r"gpu_select: renderer=vulkan \(.+\) frames=\d+ commands=\d+ fallbacks=0", summaries[0]):
        return "renderer fallback or missing Vulkan summary"
    if lines.index(summaries[0]) < lines.index(windows[0]):
        return "Vulkan summary before window startup"
    return None
