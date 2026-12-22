#!/usr/bin/env bash
# V9 developer check. Run in a game-data job after make check.
set -euo pipefail
export PC_JOBS=4 LP_NUM_THREADS=4
python=.venv/bin/python
make pc-vk-sdk
icd=$("$python" tools/pc/vk_sdk.py swdriver)
export VK_ICD_FILENAMES="$icd" VK_DRIVER_FILES="$icd"
make pc-vk-test VK_SWDRIVER=1
sdk=$("$python" tools/pc/vk_sdk.py path)
build_scale() {
    cc -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie \
        -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include" \
        tests/vk_scale.c "$@" build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o build/pc/pc_vkscale
}
mutate() {
    local rc=0
    sed "$2" src/pc/gpu/vk/gpu_vk.c >build/vk-mutant.c
    build_scale build/vk-mutant.c
    build/pc/pc_vkscale >build/mutation.log 2>&1 || rc=$?
    cat build/mutation.log
    test "$rc" = 1
    grep -Fq "$3" build/mutation.log
    echo "V9 mutation $1 caught"
}
build_scale
build/pc/pc_vkscale
mutate sprite 's/t.flags |= FLAG_SPRITE;/t.flags |= 0u;/' 'image[i] == native'
mutate centre 's/if (!display && g.scale == 1)/if (!display)/' 'actual == coarse'
mutate port 's/return vk_read_word(&g.port);/return vk_read_word(\&g.port) ^ 1;/' 'gpu_vk_gpuread() =='
build_scale
make pc-vk-game
capture() {
    "$python" tools/pc/game_run.py --timeout 240 --log "build/$1.log" -- \
        --dump-gpu-at "$2" "build/$1.scn" --gpu-lead 3 --dump-at "$2" "build/$1.png"
    build/pc/pc_gpuvkcmp --strict "build/$1.scn"
}
capture title cd:9+300
capture stage cd:12+1100
build/pc/pc_vkscale build/pc/vkcmp/scenes.bin build/title.scn build/stage.scn
# Private copyback only. No capture data goes in the verdict or source tree.
"$python" - "${MJS_INPUTS:?}/vkscale20a" <<'PY'
import struct
import sys
import zlib
from pathlib import Path

dest = Path(sys.argv[1])
dest.mkdir(exist_ok=True)

def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

for scene in ("title", "stage"):
    magic, shape, depth, rgb = Path(f"build/{scene}.ppm").read_bytes().split(b"\n", 3)
    w, h = map(int, shape.split())
    assert magic == b"P6" and depth == b"255" and len(rgb) == w*h*3
    scan = b"".join(b"\0" + rgb[i:i+w*3] for i in range(0, len(rgb), w*3))
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    (dest / f"{scene}.png").write_bytes(png + chunk(b"IDAT", zlib.compress(scan)) + chunk(b"IEND", b""))
PY
