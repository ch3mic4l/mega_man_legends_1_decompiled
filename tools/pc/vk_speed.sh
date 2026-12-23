#!/usr/bin/env bash
# V14 developer replay, after make check in a game-data job.
set -euo pipefail
case ${1-check} in check|time) ;; *) echo "usage: $0 [check|time]" >&2; exit 2;; esac
case ${V14_GPU-0} in 0) unset V14_GPU;; 1) ;; *) echo "expected V14_GPU=0 or 1" >&2; exit 2;; esac
# Serialize preparation too, since the captures and binaries share names.
exec 9>>"/dev/shm/mml-v14-$UID.lock"
flock -n 9 || { echo "V14 busy: cannot lock replay" >&2; exit 75; }
export PC_JOBS=4 LP_NUM_THREADS=4
bash tools/pc/vk_scale.sh captures
sdk=$(.venv/bin/python tools/pc/vk_sdk.py path)
icd=$(.venv/bin/python tools/pc/vk_sdk.py swdriver)
flags=(-std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie
       -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include")
src=src/pc/gpu/vk/gpu_vk.c
git show "e25663ef040d770ec6748af1f155cc0b9f284d34:$src" >build/v14-base.c
compile() {
    cc "${flags[@]}" -DVK_COST_RECORD -include tests/vk_cost.h -c "$1" -o build/cost.o
    cc "${flags[@]}" tests/vk_speed.c build/cost.o build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o "build/$2"
}
compile build/v14-base.c v14-base
compile "$src" v14-tip
# Only fd 3 carries pixels. Keep stdout (including validation output) out of it.
twins() {
    local rc=0
    build/v14-base base 3>&1 >build/v14-before.log |
        build/v14-tip tip 3<&0 >build/v14-after.log || rc=$?
    cat build/v14-before.log build/v14-after.log
    return "$rc"
}
controls() {
    local rc=0
    sed "$2" "$src" >build/v14-fault.c
    compile build/v14-fault.c v14-fault
    build/v14-fault probe >build/v14-fault.log 2>&1 || rc=$?
    cat build/v14-fault.log
    test "$rc" = 1
    grep -Fq "$3" build/v14-fault.log
    echo "V14 caught $1"
}
software() (
    export VK_ICD_FILENAMES="$icd" VK_DRIVER_FILES="$icd" LP_NUM_THREADS=2
    build/v14-tip probe
    controls sample '/vkCmdCopyImage(g.cmd, g.stage,/s/vkCmdCopyImage/if (c[0].extent.width >= 1024) vkCmdCopyImage/' 'frame[128*80+68]==31'
    controls blend '/vkCmdCopyImage(g.cmd, g.rt,/s/vkCmdCopyImage/if (c[0].extent.width >= 1024) vkCmdCopyImage/' 'frame[124*80+64]==0x3ff'
    controls mask 's/if (reads && dirty_touch(box))/if (reads \&\& !g.mask_check \&\& dirty_touch(box))/' 'frame[128*80+64]==0x801f'
    controls count '/g.stats.tex_syncs++/a\    cost.copies++;' 'cost.copies==8'
    controls staging '/g.stage_used += bytes;/a\    if (x == 4 && y == 4) cost.bytes -= 8;' 'cost.bytes==7*6*52+16'
    controls wall '/g.stats.submits++/a\    cost.fence_ns = 0;' 'cost.fence_ns > wall'
    controls timestamps '/g.stats.submits++/a\    cost.samples++;' 'cost.samples == (pool ? 2 : 0)'
    controls upload '/stage_region(&c, r, g.stage_used);/a\    if (x == 4 && y == 4) g.smap[g.stage_used+1] = 0;' 'frame[16*80+48]==0x3e0'
    controls native '/out\[i\] = (u16)(c8_to_5/a\        if (!display && x == 12) out[i] ^= 1;' 'frame[0]==0x3e0'
    if V14_SHORT_DRAW=1 build/v14-tip tip 3</dev/null >build/v14-draw.log 2>&1; then exit 1; fi
    grep -F 'gpu_vk_gp0(draw,sizeof(draw)/sizeof(*draw)-truncate)==3' build/v14-draw.log
    if V14_BAD_PIXEL=1 twins >build/v14-bad.log 2>&1; then exit 1; fi
    grep -F 'V14 mismatch seed14ad3731 scene 1 N=1 scaled pixel 5183' build/v14-bad.log
    if build/v14-tip tip 3</dev/null >build/v14-short.log 2>&1; then exit 1; fi
    grep -F 'fread(expected' build/v14-short.log
    twins
    echo 'V14 BASE twins PASS'
)
diagnostic() {
    grep -m1 -E "(SYNC-HAZARD-(READ-AFTER-WRITE|WRITE-AFTER-(READ|WRITE)).*\| $1\(\): +Hazard |VUID-$1-.*[Ll]ayout)" "$2"
}

site_fault() {
    local site=$1 call=$2 command=$3 line hits=0 rc=0 log="build/v14-$1.log"
    while IFS= read -r line; do
        if [[ $line == "    prepare_images($call);" ]]; then
            hits=$((hits+1))
        else
            printf '%s\n' "$line"
        fi
    done <"$src" >build/v14-fault.c
    if (( hits != 1 )); then echo "V14 $site: expected one site, got $hits"; exit 1; fi
    compile build/v14-fault.c v14-fault
    build/v14-fault probe >"$log" 2>&1 || rc=$?
    echo "V14 deleted $site (probe exit $rc)"
    if (( rc != 0 )); then tail -12 "$log"; exit 1; fi
    grep -Fx 'V14 N=4 sample blend mask upload native PASS' "$log"
    # Require the consumer's diagnostic on the same line as the hazard
    # or layout error. A later error on another command cannot stand in.
    if ! diagnostic "$command" "$log"; then
        head -15 "$log"
        exit 1
    fi
}
validate_sites() {
    site_fault pass_begin 'n == g.scale ? TARGET : 0, SAMPLE, n == g.scale ? 0 : TARGET, SAMPLE' 'vkCmd(Draw|BeginRenderPass)'
    site_fault tex_sync 'SOURCE, DEST, g.scale > 1 ? SOURCE : 0, DEST' vkCmdCopyImage
    site_fault blit_stage 'to_rt ? DEST : SOURCE, 0, to_rt ? SOURCE : DEST, 0' vkCmdBlitImage
    site_fault write_region '0, 0, DEST, 0' vkCmdCopyBufferToImage
    site_fault read_tile 'display ? SOURCE : 0, 0, display ? 0 : SOURCE, 0' vkCmdCopyImageToBuffer
}
validate() (
    # Noble amd64, checksum from packages.ubuntu.com/noble/amd64/vulkan-validationlayers/download
    local deb=vulkan-validationlayers_1.3.275.0-1_amd64.deb
    .venv/bin/python -c 'import sys,urllib.request; urllib.request.urlretrieve("https://archive.ubuntu.com/ubuntu/pool/universe/v/vulkan-validationlayers/"+sys.argv[1],"build/layer.deb")' "$deb"
    echo '3f5e9b53fbaabe32d770d3608912c04a33b8683385df9a5472fe062c16850746  build/layer.deb' | sha256sum -c -
    dpkg-deb -x build/layer.deb build/v14-layer
    export VK_LAYER_PATH="$PWD/build/v14-layer/usr/share/vulkan/explicit_layer.d"
    export LD_LIBRARY_PATH="$PWD/build/v14-layer/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
    export VK_ICD_FILENAMES="$icd" VK_DRIVER_FILES="$icd" LP_NUM_THREADS=2
    export VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation
    export VK_LAYER_ENABLES=VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT
    validate_sites
    diagnostic_controls
    unset VK_INSTANCE_LAYERS VK_LAYER_ENABLES
    build/v14-base base 3>&1 >build/v14-reference.log |
        VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation VK_LAYER_ENABLES=VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT \
        build/v14-tip tip 3<&0 >build/v14-validation.log 2>&1 || { tail -40 build/v14-validation.log; exit 1; }
    grep -Fx 'V14 N=4 sample blend mask upload native PASS' build/v14-validation.log
    local rc=0
    grep -v '^V14 ' build/v14-validation.log || rc=$?
    test "$rc" = 1
    echo 'V14 sync validation PASS'
)
table() (
    if [[ ! ${V14_GPU-} ]]; then
        export VK_ICD_FILENAMES="$icd" VK_DRIVER_FILES="$icd"
    fi
    .venv/bin/python - <<'PY'
import re
import subprocess
from statistics import median
from tempfile import TemporaryFile

names = "title stage street talk items parts options map shop".split()
keys = [(name, n) for n in range(1, 9) for name in names]
device = None
supported = None

def read_run(side, stream):
    global device, supported
    rows = {}
    for name, n in keys:
        if name == "title":
            header = stream.readline()
            match = re.fullmatch(fr"V14 time-{side} N={n} device (\S.*)\n", header)
            if not match or device not in (None, match[1]):
                raise ValueError(f"unexpected device record: {header!r}")
            device = match[1]
        line = stream.readline()
        fields = line.split()
        if (not line.endswith("\n") or len(fields) != 18 or
                fields[:4] != ["V14", side, name, str(n)] or
                not all(re.fullmatch("[1-9][0-9]*", x) for x in fields[4:15])):
            raise ValueError(f"expected {side} {name} N={n}, got {line!r}")
        gpu = fields[-1] != "unsupported"
        times = fields[15:18 if gpu else 17]
        if supported not in (None, gpu) or not all(re.fullmatch(r"[0-9]{1,12}\.\d{3}", x) for x in times):
            raise ValueError(f"invalid times: {line!r}")
        supported = gpu
        rows[name, n] = fields[4:15], [int(x.replace(".", "")) for x in times]
    if stream.read(1):
        raise ValueError("extra V14 records")
    return rows

def compare(a, b):
    ma, mb = median(a), median(b)
    sa, sb = max(a)-min(a), max(b)-min(b)
    delta = mb-ma
    result = "no measurable difference" if abs(delta) <= max(sa, sb) else f"{delta/1000:+.3f}"
    return f"{ma/1000:.3f}/{sa/1000:.3f} {mb/1000:.3f}/{sb/1000:.3f} {result}"

runs = {"base": [], "tip": []}
for r in range(6):
    order = ("base", "tip") if r % 2 else ("tip", "base")
    print("V14", f"round {r}" if r else "warm-up discarded", *order, flush=True)
    for side in order:
        with TemporaryFile(mode="w+", dir="build") as output:
            subprocess.run([f"build/v14-{side}", f"time-{side}"], stdout=output, check=True)
            output.seek(0)
            rows = read_run(side, output)
        if r:
            runs[side].append(rows)

print("V14 device", device)
print("V14 counts: passes pipelines sets barriers copies pixels blits submits waits reads bytes")
print("V14 ms/pass: metric base_median/spread tip_median/spread tip-base")
for key in keys:
    samples = []
    for side in runs:
        counts = runs[side][0][key][0]
        if any(run[key][0] != counts for run in runs[side]):
            raise ValueError(f"inconsistent counts {side} {key}")
        print("V14 counts", *key, side, *counts)
        samples.append([run[key][1] for run in runs[side]])
    for i, metric in enumerate(("cpu", "wall", "gpu")):
        result = "unsupported" if i == 2 and not supported else compare(
            *([row[i] for row in group] for group in samples))
        print("V14 time", *key, metric, result)
PY
)

diagnostic_controls() {
    local raw reverse
    # Full validation record from 261222-181252-5afb2d, then exchange roles.
    raw='SYNC-HAZARD-READ-AFTER-WRITE(ERROR / SPEC): msgNum: -455515022 - Validation Error: [ SYNC-HAZARD-READ-AFTER-WRITE ] Object 0: handle = 0x10000000001, type = VK_OBJECT_TYPE_IMAGE; | MessageID = 0xe4d96472 | vkCmdCopyImage():  Hazard READ_AFTER_WRITE for srcImage VkImage 0x10000000001[], region 0. Access info (usage: SYNC_COPY_TRANSFER_READ, prior_usage: SYNC_COLOR_ATTACHMENT_OUTPUT_COLOR_ATTACHMENT_WRITE, write_barriers: 0, command: vkCmdEndRenderPass, seq_no: 12, renderpass: VkRenderPass 0x120000000012[], reset_no: 1).'
    reverse=${raw/vkCmdCopyImage()/vkCmdEndRenderPass()}
    reverse=${reverse/command: vkCmdEndRenderPass/command: vkCmdCopyImage}
    check_reporter "$raw" vkCmdCopyImage vkCmdEndRenderPass
    check_reporter "$reverse" vkCmdEndRenderPass vkCmdCopyImage
    # Also exercise actual reverse dependencies from this layer.
    local line
    while IFS= read -r line; do
        if [[ $line =~ \|\ (vkCmd[A-Za-z]+)\(\):\ +Hazard.*command:\ (vkCmd[A-Za-z]+), ]]; then
            if [[ ${BASH_REMATCH[1]} != "${BASH_REMATCH[2]}" ]]; then
                check_reporter "$line" "${BASH_REMATCH[1]}" "${BASH_REMATCH[2]}"
            fi
        fi
    done <build/v14-pass_begin.log
}
check_reporter() {
    local rc=0
    diagnostic "$2" - <<<"$1"
    diagnostic "$3" - <<<"$1" || rc=$?
    test "$rc" = 1
    echo "V14 refused prior $3 for reporter $2"
}

if [[ ${1-check} == time ]]; then
    table
else
    software
    if compgen -G '/dev/dri/renderD*' >/dev/null || [[ -e /dev/nvidia0 ]]; then
        V14_GPU=1 twins
    else
        echo "V14 no GPU device exposed"
    fi
    validate
fi
