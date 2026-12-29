#!/usr/bin/env bash
# Run once under gpu_run, also when a caller already wrapped a group of checks.
set -euo pipefail
# --asked-only, --screen WxH: for tools/pc/gpu_run.py, where this starts it. Inside a group the outer gpu_run.py has its own.
card=(--window-manager)
while [[ $1 == --asked-only || $1 == --screen ]]; do
    if [[ $1 == --screen ]]; then card+=("$1" "$2"); shift 2; else card+=("$1"); shift; fi
done
if [[ $1 == --fsr ]]; then
    shift
    bash tools/pc/card_play.sh --require-wrapper
    if [[ ${VK_SWDRIVER:-} == cpu ]]; then exec "$@" --device cpu; fi
    exec .venv/bin/python - "$@" <<'PY'
import re
import subprocess
import sys

sys.path.insert(0, "tools/pc")
import gpu_run

run = subprocess.run([*sys.argv[1:], "--device", "gpu"], stdout=subprocess.PIPE, text=True)
print(run.stdout, end="")
if run.returncode:
    sys.exit(run.returncode)
lines = [s for s in run.stdout.splitlines() if s.startswith("fsrtest: device")]
device = len(lines) == 1 and re.fullmatch(
    r"fsrtest: device \d+: (.+) \[(?:discrete|integrated) GPU\], Vulkan \d+\.\d+\.\d+, driver \d+\.\d+\.\d+", lines[0])
if not device or not run.stdout.endswith(("fsrtest: PASS (2 versions, 4 checks each)\n",
                                          "fsrtest: colour study complete (2 versions)\n")):
    sys.exit("fsrtest: missing or invalid card result")
gpu_run.check_device(device[1], "fsrtest")
PY
fi
if [[ $1 == --comparison ]]; then
    exec .venv/bin/python - "$2" <<'PY'
from pathlib import Path
import os
import re
import sys

sys.path.insert(0, "tools/pc")
import gpu_run

lines = [s for s in Path(sys.argv[1]).read_text().splitlines() if s.startswith("pc_gpuvkcmp: device")]
device = len(lines) == 1 and re.fullmatch(r'pc_gpuvkcmp: device "([^"]+)"( \(a software driver\))?, VRAM scale \d+ \(\d+ x \d+\)', lines[0])
if not device or (device[2] and gpu_run.CARD in os.environ):
    sys.exit("pc_gpuvkcmp: missing, ambiguous or invalid device")
gpu_run.check_device(device[1], "pc_gpuvkcmp")
PY
fi
if [[ ${VK_SWDRIVER:-} == cpu ]]; then
    if [[ -n ${MML_CARD:-} || ${MJS_GPU:-} == 1 ]]; then
        echo "CPU diagnostics cannot run in a card job" >&2
        exit 2
    fi
    if [[ $1 == --preflight || $1 == --require-wrapper ]]; then exit 0; fi
    echo "CPU diagnostic only, no proof of drawing on a graphics card" >&2
    icd=$(.venv/bin/python tools/pc/vk_sdk.py swdriver)
    export VK_DRIVER_FILES="${icd:?missing CPU driver}" VK_ICD_FILENAMES="$icd" LP_NUM_THREADS=4
    exec "$@"
fi
if [[ ${MJS_GPU:-} != 1 ]]; then
    echo "No graphics card reserved. Run this check with tools/mjs/run.py --gpu." >&2
    exit 2
fi
if [[ $1 == --preflight ]]; then exit 0; fi
if [[ $1 == --require-wrapper ]]; then
    if [[ -n ${MML_CARD:-} && -n ${MML_CARD_LEDGER:-} ]]; then exit 0; fi
    echo "Run pc-vk-test inside tools/pc/gpu_run.py -- make pc-vk-test" >&2
    exit 2
fi
if [[ -n ${MML_CARD:-} && -n ${MML_CARD_LEDGER:-} ]]; then
    exec "$@"
fi
exec .venv/bin/python tools/pc/gpu_run.py "${card[@]}" -- "$@"
