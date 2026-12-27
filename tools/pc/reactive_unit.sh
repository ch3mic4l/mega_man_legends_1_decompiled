#!/usr/bin/env bash
# In an MJS checkout with the kits staged (or in the job's store): both programs of the mask on made-up pictures, no game data.
#   reactive_unit.sh mask              tests/vk_reactive.c and its planted faults
#   reactive_unit.sh measure|check     tools/pc/reactive_upscale.cpp
set -euo pipefail
: "${MJS_JOB_ID:?}"
py=.venv/bin/python
"$py" tools/pc/vk_sdk.py restore "$GAME_WORK/$("$py" tools/pc/vk_sdk.py kept-name)"
export MML_VK=1
library=()
if [[ $1 != mask ]]; then
    kept=$GAME_WORK/$("$py" tools/pc/fsr_kept.py kept-name)
    if [[ -d $kept ]]; then
        "$py" tools/pc/fsr_kept.py restore "$kept"
    else    # no kept kit of this identity: from the pinned source, as the gate's compile step does
        PYTHONPATH=tools/pc "$py" -c 'import fsr_kept as f, sys, pathlib; f.build(pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), f.this_identity(), 4)' \
            "$("$py" tools/pc/fsr_sdk.py path)" "$("$py" tools/pc/vk_sdk.py path)"
        "$py" tools/pc/fsr_sdk.py check --target linux
    fi
    export MML_FSR=1
    library=(build/pc/fsr/libmml_ffx_fsr_vk.a)
fi
"$py" tools/pc/functest_mjs.py --prepare-checkout
"$py" tools/pc/configure_pc.py
ninja -f build/pc/build.ninja -j4 build/pc/libpcrt.a "${library[@]}" >build/pc/unit.log || { tail -40 build/pc/unit.log; exit 1; }
if [[ $1 == mask ]]; then exec tools/pc/vk_reactive.sh; fi
make pc-fsr-reactive
icd=$("$py" tools/pc/vk_sdk.py swdriver)
export VK_DRIVER_FILES="$icd" VK_ICD_FILENAMES="$icd" LP_NUM_THREADS=4
stdbuf -oL build/pc/pc_reactive_upscale "$1"
