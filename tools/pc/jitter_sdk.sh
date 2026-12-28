# Sourced only in the MJS checkout.
set -euo pipefail
: "${MJS_JOB_ID:?}"
py=.venv/bin/python
vkname=$($py tools/pc/vk_sdk.py kept-name)
fsrname=$($py tools/pc/fsr_kept.py kept-name)
store=/mjs/runs/mml-gamedata
if [[ -d "$GAME_WORK/$vkname" ]]; then
    "$py" tools/pc/vk_sdk.py restore "$GAME_WORK/$vkname"
elif [[ -d "$store/$vkname" ]]; then
    "$py" tools/pc/vk_sdk.py restore "$store/$vkname"
else
    make pc-vk-sdk PC_JOBS=4
fi
if [[ -d "$store/$fsrname" ]]; then
    "$py" tools/pc/fsr_kept.py restore "$store/$fsrname"
elif [[ -n ${JITTER_KITS:-} && -d "$JITTER_KITS/$fsrname" ]]; then      # jitter_play.sh prepare kept it; restore checks it whole
    "$py" tools/pc/fsr_kept.py restore "$JITTER_KITS/$fsrname"
else
    PYTHONPATH=tools/pc "$py" -c 'import fsr_kept as f, sys, pathlib; f.build(pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), f.this_identity(), 4)' "$("$py" tools/pc/fsr_sdk.py path)" "$("$py" tools/pc/vk_sdk.py path)"
    "$py" tools/pc/fsr_sdk.py check --target linux
fi
export MML_VK=1 MML_FSR=1
