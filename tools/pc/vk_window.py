"""Evidence from a pc_game run that requested Vulkan on SDL's offscreen driver."""
import re


def problem(text):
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
    if len(windows) != 1 or not re.fullmatch(r"pc_game: video=offscreen renderer=vulkan \(.+\)", windows[0]):
        return "expected one offscreen Vulkan window"
    summaries = [line for line in lines if line.startswith("gpu_select: renderer=")]
    if len(summaries) != 1 or not re.fullmatch(
            r"gpu_select: renderer=vulkan \(.+\) frames=\d+ commands=\d+ fallbacks=0", summaries[0]):
        return "renderer fallback or missing Vulkan summary"
    if lines.index(summaries[0]) < lines.index(windows[0]):
        return "Vulkan summary before window startup"
    return None
