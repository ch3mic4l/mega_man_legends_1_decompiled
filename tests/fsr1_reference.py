#!/usr/bin/env python3
"""Writes tests/data/fsr1_reference.txt: what AMD's own FSR 1 shader makes of our test pictures.

    fsr1_reference.py FFX_FSR1_H [OUT]

FFX_FSR1_H is ffx-fsr/ffx_fsr1.h of https://github.com/GPUOpen-Effects/FidelityFX-FSR at the commit named below (its sha256 is checked; the
file is not in our repository). The 32-bit EASU and RCAS functions are compiled as they stand, as C++ over a few vector types; only
GLSL's `out` parameters and swizzles are respelled. Needs g++. tests/test_fsr1.py compares our port with the result.
"""
import hashlib
from pathlib import Path
import re
import subprocess
import sys
import tempfile

COMMIT = "a21ffb8f6c13233ba336352bdff293894c706575"
SHA256 = "93c3922362ea7fc99cbcc698ca30c98de4f8c246d1fbb0b09e015ddef38ce3a5"
STOPS = 0.25  # RCAS sharpness: AMD's sample's default
CASES = [(16, 12, 53, 41), (16, 12, 24, 47), (9, 14, 10, 15)]  # source, result: enlarged alike, stretched, hardly at all


def picture(w, h):
    """Text-like strokes, a slope, a gradient, black, white and full colours: rows of RGB bytes, w * h * 3."""
    out = bytearray()
    for y in range(h):
        for x in range(w):
            if x < w // 2 and y < h // 2:
                p = (255, 255, 255) if (x * 5 + y * 3) % 7 < 3 else (0, 0, 0)
            elif x >= w // 2 and y < h // 2:
                p = (200, 40, 30) if x - w // 2 > y else (20, 60, 180)
            elif x < w // 2:
                p = (x * 255 // w, y * 255 // h, (x + y) * 8 % 256)
            else:
                p = ((x * 37 + y * 91) % 256, (x * x + y * 5) % 256, 255 if (x ^ y) & 1 else 0)
            out += bytes(p)
    return bytes(out)


SHIM = r"""
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using uint = unsigned;
struct vec2 { float x, y; vec2() {} vec2(float a) : x(a), y(a) {} vec2(float a, float b) : x(a), y(b) {} };
struct vec3 { float x, y, z; vec3() {} vec3(float a) : x(a), y(a), z(a) {} vec3(float a, float b, float c) : x(a), y(b), z(c) {} };
struct vec4 { float x, y, z, w; vec4() {} vec4(float a) : x(a), y(a), z(a), w(a) {}
    vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {} vec3 rgb() const { return vec3(x, y, z); } };
struct uvec2 { uint x, y; uvec2(uint a, uint b) : x(a), y(b) {} operator vec2() const { return vec2((float)x, (float)y); } };
struct ivec2 { int x, y; ivec2(int a, int b) : x(a), y(b) {} ivec2(uvec2 a) : x((int)a.x), y((int)a.y) {} };
struct uvec4 { uint x, y, z, w; uvec2 xy() const { return uvec2(x, y); } uvec2 zw() const { return uvec2(z, w); } };
#define OP(o) \
 static vec2 operator o(vec2 a, vec2 b) { return vec2(a.x o b.x, a.y o b.y); } \
 static vec3 operator o(vec3 a, vec3 b) { return vec3(a.x o b.x, a.y o b.y, a.z o b.z); } \
 static vec4 operator o(vec4 a, vec4 b) { return vec4(a.x o b.x, a.y o b.y, a.z o b.z, a.w o b.w); }
OP(+) OP(-) OP(*)
static ivec2 operator+(ivec2 a, ivec2 b) { return ivec2(a.x + b.x, a.y + b.y); }
template <class T> static T &operator+=(T &a, T b) { return a = a + b; }
static vec2 &operator-=(vec2 &a, vec2 b) { return a = a - b; }
static vec2 &operator*=(vec2 &a, vec2 b) { return a = a * b; }
static float min(float a, float b) { return std::fmin(a, b); }   /* like a GPU's: the number, when the other is NaN */
static float max(float a, float b) { return std::fmax(a, b); }
static vec3 min(vec3 a, vec3 b) { return vec3(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z)); }
static vec3 max(vec3 a, vec3 b) { return vec3(max(a.x, b.x), max(a.y, b.y), max(a.z, b.z)); }
static vec2 floor(vec2 a) { return vec2(std::floor(a.x), std::floor(a.y)); }
static uint bits(float f) { uint u; std::memcpy(&u, &f, 4); return u; }
static float real(uint u) { float f; std::memcpy(&f, &u, 4); return f; }
/* the names of ffx_a.h that the two functions use */
#define AF1 float
#define AF2 vec2
#define AF3 vec3
#define AF4 vec4
#define AU1 uint
#define AU2 uvec2
#define AU4 uvec4
#define ASU2 ivec2
#define AP1 bool
#define AF1_(a) float(a)
#define AF2_(a) vec2(float(a))
#define AF3_(a) vec3(float(a))
#define AF4_(a) vec4(float(a))
#define AU1_(a) uint(a)
#define AF1_AU1(a) real(a)
#define AU1_AF1(a) bits(a)
static vec2 AF2_AU2(uvec2 a) { return vec2(real(a.x), real(a.y)); }
static float ARcpF1(float a) { return 1.0f / a; }
static float ASatF1(float a) { return min(max(a, 0.0f), 1.0f); }
static float AMax3F1(float a, float b, float c) { return max(a, max(b, c)); }
static float AMin3F1(float a, float b, float c) { return min(a, min(b, c)); }
static vec3 AMax3F3(vec3 a, vec3 b, vec3 c) { return max(a, max(b, c)); }
static vec3 AMin3F3(vec3 a, vec3 b, vec3 c) { return min(a, min(b, c)); }
AF1 APrxLoRcpF1(AF1 a){return AF1_AU1(AU1_(0x7ef07ebb)-AU1_AF1(a));}
AF1 APrxMedRcpF1(AF1 a){AF1 b=AF1_AU1(AU1_(0x7ef19fff)-AU1_AF1(a));return b*(-b*a+AF1_(2.0));}
AF1 APrxLoRsqF1(AF1 a){return AF1_AU1(AU1_(0x5f347d74)-(AU1_AF1(a)>>AU1_(1)));}
#define FSR_RCAS_LIMIT (0.25-(1.0/16.0))
#define abs(a) std::fabs(a)

static int in_w, in_h, out_w, out_h;
static std::vector<vec4> source, large;
/* textureGather with the edge repeated: the four texels round the corner p, from the lower left anticlockwise */
static vec4 gather(vec2 p, float vec4::*c) {
    int x = (int)std::lround(p.x * in_w), y = (int)std::lround(p.y * in_h);
    auto at = [&](int i, int j) { return source[std::clamp(j, 0, in_h - 1) * in_w + std::clamp(i, 0, in_w - 1)].*c; };
    return vec4(at(x - 1, y), at(x, y), at(x, y - 1), at(x - 1, y - 1));
}
static vec4 FsrEasuRF(vec2 p) { return gather(p, &vec4::x); }
static vec4 FsrEasuGF(vec2 p) { return gather(p, &vec4::y); }
static vec4 FsrEasuBF(vec2 p) { return gather(p, &vec4::z); }
/* imageLoad: 0 outside */
static vec4 FsrRcasLoadF(ivec2 p) {
    return p.x < 0 || p.y < 0 || p.x >= out_w || p.y >= out_h ? vec4(0.0f) : large[p.y * out_w + p.x];
}
static void FsrRcasInputF(float &, float &, float &) {}
"""

MAIN = r"""
int main(int argc, char **argv) {
    in_w = atoi(argv[1]); in_h = atoi(argv[2]); out_w = atoi(argv[3]); out_h = atoi(argv[4]);
    source.resize(in_w * in_h);
    large.resize(out_w * out_h);
    for (vec4 &p : source) { int r = getchar(), g = getchar(), b = getchar(); p = vec4(r / 255.0f, g / 255.0f, b / 255.0f, 1.0f); }
    /* FsrEasuCon and FsrRcasCon */
    uvec4 con0 = {bits(in_w * ARcpF1(out_w)), bits(in_h * ARcpF1(out_h)), bits(0.5f * in_w * ARcpF1(out_w) - 0.5f), bits(0.5f * in_h * ARcpF1(out_h) - 0.5f)};
    uvec4 con1 = {bits(ARcpF1(in_w)), bits(ARcpF1(in_h)), bits(1.0f * ARcpF1(in_w)), bits(-1.0f * ARcpF1(in_h))};
    uvec4 con2 = {bits(-1.0f * ARcpF1(in_w)), bits(2.0f * ARcpF1(in_h)), bits(1.0f * ARcpF1(in_w)), bits(2.0f * ARcpF1(in_h))};
    uvec4 con3 = {bits(0.0f), bits(4.0f * ARcpF1(in_h)), 0, 0};
    uvec4 con = {bits(std::exp2(-(float)atof(argv[5]))), 0, 0, 0};
    for (int y = 0; y < out_h; y++) for (int x = 0; x < out_w; x++) {
        vec3 p; FsrEasuF(p, uvec2(x, y), con0, con1, con2, con3);
        large[y * out_w + x] = vec4(p.x, p.y, p.z, 1.0f);
    }
    for (int y = 0; y < out_h; y++) {
        for (int x = 0; x < out_w; x++) {
            float r, g, b; FsrRcasF(r, g, b, uvec2(x, y), con);
            for (float v : {r, g, b}) printf("%02x", (int)(ASatF1(v) * 255.0f + 0.5f));
        }
        printf("\n");
    }
}
"""


def section(text, start):
    """From the line `start` to the #endif that closes it, respelled as C++."""
    lines = text[text.index(start):].splitlines()
    depth = 0
    for i, line in enumerate(lines):
        if re.match(r"\s*#\s*if", line):
            depth += 1
        elif re.match(r"\s*#\s*endif", line):
            depth -= 1
            if depth == 0:
                break
    body = "\n".join(line.split("//")[0] for line in lines[1:i])
    body = re.sub(r"\b(?:inout|out)\s+(A\w+)\s+", r"\1 &", body)
    body = re.sub(r"^ (?:AF4|void) Fsr\w+\([^{}]*\);$", "", body, flags=re.M)  # the callbacks' prototypes: in the shim
    body = re.sub(r"\.(xy|zw|rgb)\b", r".\1()", body)
    return re.sub(r"\.([rgb])\b(?!\()", lambda m: "." + dict(r="x", g="y", b="z")[m[1]], body)


def main():
    header = Path(sys.argv[1]).read_bytes()
    if hashlib.sha256(header).hexdigest() != SHA256:
        sys.exit(f"not ffx_fsr1.h of commit {COMMIT}")
    text = header.decode().replace("\r\n", "\n")
    out = [f"# AMD's ffx_fsr1.h (commit {COMMIT}) on the pictures of tests/fsr1_reference.py, which wrote this file: rows of RRGGBB"]
    with tempfile.TemporaryDirectory() as work:
        source, program = Path(work, "amd.cpp"), Path(work, "amd")
        source.write_text(SHIM + section(text, "#if defined(A_GPU)&&defined(FSR_EASU_F)") +
                          section(text, "#if defined(A_GPU)&&defined(FSR_RCAS_F)") + MAIN)
        subprocess.run(["g++", "-std=c++17", "-O1", "-ffp-contract=off", "-w", source, "-o", program], check=True)
        for case in CASES:
            rows = subprocess.run([program, *map(str, case), str(STOPS)], input=picture(*case[:2]), stdout=subprocess.PIPE, check=True).stdout
            out += ["%d %d %d %d" % case, rows.decode().rstrip("\n")]
    result = "\n".join(out) + "\n"
    if len(sys.argv) > 2:
        Path(sys.argv[2]).write_text(result)
    else:
        print(result, end="")


if __name__ == "__main__":
    main()
