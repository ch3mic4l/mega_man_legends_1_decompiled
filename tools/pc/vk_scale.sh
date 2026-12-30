#!/usr/bin/env bash
# V9 developer check. Run in a game-data job after make check.
set -euo pipefail
if [[ ${1:-} != --card-play-child ]]; then
    exec bash tools/pc/card_play.sh bash "$0" --card-play-child "$@"
fi
shift
bash tools/pc/card_play.sh --require-wrapper
mkdir -p build
apply_sed() {
    local label=$1 expr=$2 src=$3 dst=$4 sed_rc=0 rc=0
    sed "$expr" "$src" >"$dst" || sed_rc=$?
    if [[ $sed_rc -ne 0 ]]; then
        echo "V9 fault $label: sed failed ($sed_rc) on $src" >&2
        exit 1
    fi
    cmp -s "$src" "$dst" || rc=$?
    if [[ $rc -eq 0 ]]; then
        echo "V9 fault $label: sed had no effect on $src" >&2
        exit 1
    fi
    if [[ $rc -ne 1 ]]; then
        echo "V9 fault $label: cmp failed ($rc) on $src" >&2
        exit 1
    fi
}
run_sub() {
    local out=$1 err=$2 rc_var=$3 rc=0
    shift 3
    set +e
    (set -euo pipefail; "$@") >"$out" 2>"$err"
    rc=$?
    set -e
    printf -v "$rc_var" '%s' "$rc"
}
verify_mutate() {
    test "$1" = 1 || { echo "mutate: unexpected exit $1" >&2; return 1; }
    grep -Fq "$2" build/mutation.log
}
verify_shader_fault() {
    test "$1" = 1 || { echo "shader_fault: unexpected exit $1" >&2; return 1; }
    grep -F "scale ${3:-3}: $2" build/mutation.log ||
        { echo "shader_fault: not refused by scale ${3:-3}: $2, but by:" >&2; tail -n 3 build/mutation.log >&2; return 1; }
}
verify_capture_fault() {
    test "$1" = 1 || { echo "capture_fault: unexpected exit $1" >&2; return 1; }
    grep -F "scale 2: compare_display(index,ref,samples,NULL)" build/capture-fault.err
    grep -E "^V9 N=2 $2 FAIL$" build/capture-fault.log
}
verify_removal_fault() {
    test "$1" = 1 || { echo "removal_fault: unexpected exit $1" >&2; return 1; }
    grep -F "scale 4: $2" build/capture-fault.err
    if [[ -n $3 ]]; then
        grep -E "$3" build/capture-fault.log
    fi
}

# Feed the same validators as the real children. First prove that every
# diagnostic and row passes, then change only the child's status or stderr.
probe_status() {
    local validator=$1 wrong result
    shift
    "$validator" 1 "$@"
    for wrong in 0 2; do
        run_sub build/status.out build/status.err result "$validator" "$wrong" "$@"
        if [[ $result != 1 ]]; then
            echo "$validator accepted exit $wrong or failed unexpectedly ($result)" >&2
            exit 1
        fi
        grep -Fx "${validator#verify_}: unexpected exit $wrong" build/status.err
    done
}
printf '%s\n' 'scale 3: image[i] == native[k]' >build/mutation.log
probe_status verify_mutate 'image[i] == native'
probe_status verify_shader_fault 'image[i] == native[k]'
echo 'V9 N=2 parts display changed=1 exact=0 FAIL' >build/capture-fault.log
echo 'scale 2: compare_display(index,ref,samples,NULL)' >build/capture-fault.err
parts_row='parts display changed=1 .*exact=0'
probe_status verify_capture_fault "$parts_row"
echo 'scale 2: 0' >build/capture-fault.err
run_sub build/stderr.out build/stderr.err stderr_result verify_capture_fault 1 "$parts_row"
if [[ $stderr_result != 1 ]]; then
    echo "verify_capture_fault accepted wrong stderr or failed unexpectedly ($stderr_result)" >&2
    exit 1
fi
echo "V9 capture stderr grep guard caught"
echo 'V9 removal Buy native=1 box=350' >build/capture-fault.log
echo 'scale 4: affected >= minimum' >build/capture-fault.err
probe_status verify_removal_fault 'affected >= minimum' '^V9 removal Buy native=[0-9]+ box=350$'
# Verify apply_sed fails closed on no-op sed, cmp error (status > 1), sed syntax error, and missing source.
run_sub build/noop-fault.log build/noop-fault.err noop_rc \
    apply_sed noop 's/__no_such_vk_scale_pattern__/x/' tests/vk_scale.c build/noop-fault.c
test "$noop_rc" = 1
grep -F "V9 fault noop: sed had no effect on tests/vk_scale.c" build/noop-fault.err
echo "V9 sed no-op guard caught"
run_cmp_err() {
    cmp() { return 2; }
    apply_sed cmp-err '1s|^|/* cmp-err */ |' tests/vk_scale.c build/cmp-err-fault.c
}
run_sub build/cmp-err-fault.log build/cmp-err-fault.err cmp_err_rc run_cmp_err
test "$cmp_err_rc" = 1
grep -F "V9 fault cmp-err: cmp failed (2) on tests/vk_scale.c" build/cmp-err-fault.err
echo "V9 cmp error guard caught"
run_sub build/sed-err-fault.log build/sed-err-fault.err sed_err_rc \
    apply_sed sed-err 's/unterminated' tests/vk_scale.c build/sed-err-fault.c
test "$sed_err_rc" = 1
grep -F "V9 fault sed-err: sed failed (" build/sed-err-fault.err
echo "V9 sed error guard caught"
run_sub build/sed-missing-fault.log build/sed-missing-fault.err sed_missing_rc \
    apply_sed sed-missing '1s/^/x/' tests/__no_such_vk_scale__.c build/sed-missing-fault.c
test "$sed_missing_rc" = 1
grep -F "V9 fault sed-missing: sed failed (" build/sed-missing-fault.err
echo "V9 sed missing-file guard caught"
export PC_JOBS=4
python=.venv/bin/python
make pc-vk-sdk
make pc-vk-test
sdk=$("$python" tools/pc/vk_sdk.py path)
build_scale() {
    cc -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie \
        -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include" \
        "${scale_source:-tests/vk_scale.c}" "$@" build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o build/pc/pc_vkscale
}
mutate() {
    local rc=0
    apply_sed "$1" "$2" src/pc/gpu/vk/gpu_vk.c build/vk-mutant.c
    build_scale build/vk-mutant.c
    build/pc/pc_vkscale >build/mutation.log 2>&1 || rc=$?
    cat build/mutation.log
    verify_mutate "$rc" "$3"
    echo "V9 mutation $1 caught"
}
if [[ ${1:-} != captures ]]; then
build_scale
build/pc/pc_vkscale
mutate copyright 's/quad && sprite_quad(v)/quad \&\& sprite_quad(v) \&\& (g.scale == 1 || v[3].x-v[0].x != 256)/' 'image[i] == base[flip]'
mutate scaled-copy '/vkCmdCopyImage(g.cmd, g.rt,/s/vkCmdCopyImage/if (g.scale == 1) vkCmdCopyImage/' 'scaled triangle mismatch N=3'
mutate centre 's/if (!display && g.scale == 1)/if (!display)/' 'actual == coarse'
# Exact corners that are dropped: whole ones give the right pixel for corners on whole pixels, so the count has to say it.
mutate exact-dropped 's/int have_exact = g.exact_n == nv/int have_exact = 0 \&\& g.exact_n == nv/' '"drawn with exact corners"'
mutate port 's/return vk_read_word(&g.port);/return vk_read_word(\&g.port) ^ 1;/' 'gpu_vk_gpuread() =='
shader_fault() {
    local rc=0
    apply_sed "$1" "$2" src/pc/gpu/vk/shaders/prim.frag build/fault.frag
    "$sdk/bin/glslang" -V --quiet --vn prim_frag_spv -o build/prim_frag.spv.h build/fault.frag
    # Quoted includes pick up the mutant header beside this copy only.
    cp src/pc/gpu/vk/gpu_vk.c build/vk-mutant.c
    build_scale build/vk-mutant.c
    build/pc/pc_vkscale >build/mutation.log 2>&1 || rc=$?
    verify_shader_fault "$rc" "$3" "${4:-3}"
    echo "V9 mutation $1 caught"
}
# The enlarged sprite by the card's own value. (Without FLAG_SPRITE the corners would hold what a polygon's do not: scale 1 breaks first.)
shader_fault sprite 's/^    if (sprite) {$/    if (sprite \&\& nativePass) {/' 'image[i] == native[k]'
shader_fault lone 's/lone = (v_mode/lone = nativePass \&\& (v_mode/' 'image[i] == native[k]'
# Ties: without the integers, with a tie sent down, and with the integers used where the corners drawn are others.
shader_fault ties 's/if ((v_flags & 8u) != 0u || /if (true || /' 'got == want && "a tie goes up"' 1
shader_fault tie-down 's/^    ivec3 over = \(.*\);$/    ivec3 over = \1 - (area < 0 ? -1 : 1);/' 'got == want && "a tie goes up"' 1
shader_fault tie-left 's/at\.x--;//' 'got == want && "a tie goes up"' 1
shader_fault tie-filter 's/if ((v_flags & 8u) != 0u || /&half_ == 0 || /' 'got == want && "a tie goes up"'
shader_fault tie-grid 's/ || (v_mode \& MODE_OFF_GRID) != 0u//' 'got == want && "off the grid"'
# The size of the card's own error, which round_at stands on.
apply_sed probe 's|^    if (pc.ink == 0) {|    uint part = v_tex.z >> 4, all32 = floatBitsToUint(part < 2u ? v_uv.x : v_col.r), w = all32 >> (16u * (part \& 1u));\n    if (pc.ink == 0) { o_color = vec4(vec3(uvec3(w, w >> 5, w >> 10) \& 31u) / 31.0, float((w >> 15) \& 1u)); return; }\n&|' \
    src/pc/gpu/vk/shaders/prim.frag build/probe.frag
"$sdk/bin/glslang" -V --quiet --vn prim_frag_spv -o build/prim_frag.spv.h build/probe.frag
cp src/pc/gpu/vk/gpu_vk.c build/vk-mutant.c
build_scale build/vk-mutant.c -DTIE_PROBE
build/pc/pc_vkscale
shader_fault palette '/^        uint t = lookup(uv);/a\        if (!nativePass && sprite && ((v_flags >> 4) & 3u) < 2u) discard;' 'image[i] == base[k]'
# Verify build, shader compile, exit-code, and diagnostic grep guards fail closed.
run_build_err() {
    apply_sed build-err 's/^#define main comparison_main/#error V9_BUILD_ERR/' tests/vk_scale.c build/build-err-fault.c
    scale_source=build/build-err-fault.c build_scale
}
run_sub build/build-err-fault.log build/build-err-fault.err build_err_rc run_build_err
test "$build_err_rc" -ne 0
grep -F "V9_BUILD_ERR" build/build-err-fault.err
echo "V9 build error guard caught"
run_sub build/glslang-err-fault.log build/glslang-err-fault.err glslang_err_rc \
    shader_fault glslang-err 's/^layout(push_constant)/#error V9_GLSL_ERR/' 'unused'
test "$glslang_err_rc" -ne 0
grep -F "V9_GLSL_ERR" build/glslang-err-fault.log build/glslang-err-fault.err
echo "V9 glslang error guard caught"
run_sub build/grep-miss-fault.log build/grep-miss-fault.err grep_miss_rc \
    mutate grep-miss 's/quad && sprite_quad(v)/quad \&\& sprite_quad(v) \&\& (g.scale == 1 || v[3].x-v[0].x != 256)/' '__no_such_vk_scale_diag__'
test "$grep_miss_rc" -ne 0
grep -Fq "image[i] == base[flip]" build/grep-miss-fault.log
! grep -Fq "V9 mutation grep-miss caught" build/grep-miss-fault.log
echo "V9 diagnostic grep guard caught"
run_sub build/shader-grep-fault.log build/shader-grep-fault.err shader_grep_rc \
    shader_fault shader-grep-miss 's/lone = (v_mode/lone = nativePass \&\& (v_mode/' '__no_such_shader_diag__'
test "$shader_grep_rc" -ne 0
grep -Fq "scale 3: image[i] == native[k]" build/mutation.log
! grep -Fq "V9 mutation shader-grep-miss caught" build/shader-grep-fault.log
echo "V9 shader grep guard caught"
build_scale
fi
make pc-vk-game
capture() {
    "$python" tools/pc/game_run.py --timeout 240 --log "build/$1.log" "${@:3}" -- \
        --dump-gpu-at "$2" "build/$1.scn" --gpu-lead 3 --dump-at "$2" "build/$1.png"
    build/pc/pc_gpuvkcmp --strict "build/$1.scn"
}
capture title cd:9+300
capture stage cd:12+1100
new=(--press cd:9+400 START,6 --press cd:9+700 CROSS,6)
for stage in 4 5; do
    entry=0 pos=0,-1,0,0
    if [[ $stage == 4 ]]; then entry=1 pos=-52,-1,317,0; fi
    "$python" tools/pc/game_run.py "${new[@]}" --frames 8100 --save-at pass:8000 0 \
        --save-card "v9-$stage.mcd" --save-stage "$stage" --save-entry "$entry" --save-pos="$pos"
    "$python" tools/pc/story_card.py "build/pc/cards/v9-$stage.mcd" "build/pc/cards/v9-story-$stage.mcd" \
        --chapter 10 --equipment maingate
done
cont=(--press-file config/pc_play_seg_maingate_ending.press --card1-scratch)
capture street pass:5480 "${cont[@]}" --card1 build/pc/cards/v9-story-5.mcd --press pass:5400 UP,100
talk=("${cont[@]}" --card1 build/pc/cards/v9-story-4.mcd --press pass:5300 UP,28 \
    --press pass:5350 CIRCLE,6 --press pass:5400 CIRCLE,6 --press pass:5450 CIRCLE,6)
capture talk pass:5500 "${talk[@]}"
for ((p=5550;p<6250;p+=65)); do talk+=(--press "pass:$p" CROSS,5); done
capture shop pass:6250 "${talk[@]}"
head -69 config/pc_play_area2.press >build/v9.press
play=(--no-card1 --press-file build/v9.press)
capture map pass:2010 "${play[@]}" --press pass:1900 SELECT,6
menu=("${play[@]}" --press pass:1900 START,6)
capture items pass:2140 "${menu[@]}" --press pass:1980 DOWN,6 --press pass:2060 CROSS,6
capture parts pass:2140 "${menu[@]}" --press pass:1980 DOWN,6 --press pass:2020 DOWN,6 --press pass:2060 CROSS,6
capture options pass:2140 "${menu[@]}" --press pass:1980 UP,6 --press pass:2020 UP,6 --press pass:2060 CROSS,6
scenes=(build/pc/vkcmp/scenes.bin build/{title,stage,street,talk,items,parts,options,map,shop}.scn)
if [[ ${1:-} == captures ]]; then exit 0; fi
build/pc/pc_vkscale "${scenes[@]}"
# Damage only the enlarged display after native equality was established.
capture_fault() {
    local rc=0
    apply_sed "$1" '/CHECK(gpu_vk_read_display(x\*n,y\*n,w\*n,h\*n,samples));/a\    if (n == 2) '"$2" tests/vk_scale.c build/capture-fault.c
    scale_source=build/capture-fault.c build_scale
    build/pc/pc_vkscale "${scenes[@]}" >build/capture-fault.log 2>build/capture-fault.err || rc=$?
    verify_capture_fault "$rc" "$3"
    echo "V9 mutation $1 caught"
}
capture_fault text 'if (!strcmp(names[index],"items")) for (u32 r=34*n;r<44*n;r++) samples[r*w*n+114*n+1] ^= 1;' 'items display changed=0 .*exact=20'
capture_fault menu 'if (!strcmp(names[index],"parts")) samples[0] ^= 1;' 'parts display changed=1 .*exact=0'
# Coverage-guard faults: each must fail at its aimed CHECK message at N=4.
removal_fault() {
    local name=$1 expr=$2 check=$3 row=$4 rc=0
    apply_sed "$name" "$expr" tests/vk_scale.c build/capture-fault.c
    scale_source=build/capture-fault.c build_scale
    build/pc/pc_vkscale "${scenes[@]}" >build/capture-fault.log 2>build/capture-fault.err || rc=$?
    verify_removal_fault "$rc" "$check" "$row"
    echo "V9 removal fault $name caught ($check)"
}
removal_fault letters-off 's/"Buy",LETTERS,117,35,52,60,66/"Buy",LETTERS,117,62,52,87,66/' 'affected >= minimum' '^V9 removal Buy native=[0-9]+ box=350$'
removal_fault bar-wall 's/"segment",BAR,30,17,155,23,160/"segment",BAR,30,60,130,66,135/' 'affected >= minimum' '^V9 removal segment native=[0-9]+ box=30$'
removal_fault gauge-off 's/"gauge",GAUGE,1800,2,134,38,228/"gauge",GAUGE,1800,42,134,78,228/' 'affected >= minimum' '^V9 removal gauge native=[0-9]+ box=3384$'
removal_fault no-ground 's/"Buy",LETTERS,117,35,52,60,66/"Buy",LETTERS,117,200,52,208,66/' 'ground >= 0' '^V9 N=4 talk display .* PASS$'
# Verify capture_fault and removal_fault exit-code and grep guards fail closed.
run_sub build/cap-row-fault.log build/cap-row-fault.err cap_row_rc \
    capture_fault capture-row-miss 'if (!strcmp(names[index],"parts")) samples[0] ^= 1;' '__no_such_capture_row__'
test "$cap_row_rc" -ne 0
grep -F "scale 2: compare_display(index,ref,samples,NULL)" build/cap-row-fault.log
! grep -Fq "V9 mutation capture-row-miss caught" build/cap-row-fault.log
echo "V9 capture row grep guard caught"
run_sub build/rem-check-fault.log build/rem-check-fault.err rem_check_rc \
    removal_fault removal-check-miss 's/"Buy",LETTERS,117,35,52,60,66/"Buy",LETTERS,117,62,52,87,66/' '__no_such_check__' '^V9 removal Buy native=[0-9]+ box=350$'
test "$rem_check_rc" -ne 0
grep -Fq "scale 4: affected >= minimum" build/capture-fault.err
! grep -Fq "V9 removal fault removal-check-miss caught" build/rem-check-fault.log
echo "V9 removal check grep guard caught"
run_sub build/rem-row-fault.log build/rem-row-fault.err rem_row_rc \
    removal_fault removal-row-miss 's/"Buy",LETTERS,117,35,52,60,66/"Buy",LETTERS,117,62,52,87,66/' 'affected >= minimum' '^V9 removal __no_such_row__$'
test "$rem_row_rc" -ne 0
grep -F "scale 4: affected >= minimum" build/rem-row-fault.log
! grep -Fq "V9 removal fault removal-row-miss caught" build/rem-row-fault.log
echo "V9 removal row grep guard caught"
# Private copyback only. No capture data goes in the verdict or source tree.
"$python" - "${MJS_INPUTS:?}/vkscale20afix1" <<'PY'
import struct
import sys
import zlib
from pathlib import Path

dest = Path(sys.argv[1])
dest.mkdir(exist_ok=True)

def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

for scene in ("title", "stage", "street", "talk", "items", "parts", "options", "map", "shop"):
    magic, shape, depth, rgb = Path(f"build/{scene}.ppm").read_bytes().split(b"\n", 3)
    w, h = map(int, shape.split())
    assert magic == b"P6" and depth == b"255" and len(rgb) == w*h*3
    if scene == "stage":
        # Same patch of sky on both sides, enlarged four more times below.
        assert w == 2560 and h == 960
        for y in range(128, 256):
            row = b"".join(rgb[i:i+3]*4 for half in (0, w//2) for x in range(600, 920)
                           for i in [3*(y*w+half+x)])
            rgb += row*4
        h += 512
    scan = b"".join(b"\0" + rgb[i:i+w*3] for i in range(0, len(rgb), w*3))
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    (dest / f"{scene}.png").write_bytes(png + chunk(b"IDAT", zlib.compress(scan)) + chunk(b"IEND", b""))
PY
