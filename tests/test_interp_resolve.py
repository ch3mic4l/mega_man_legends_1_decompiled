"""Forward-only twin for the resolver. All reference arithmetic after scene
generation uses integers (implicit Q12 and Q16 denominators) or Fractions."""
import ctypes as c
from fractions import Fraction
from math import cos, sin, hypot
from pathlib import Path
import random
import signal
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "src/pc/features/interp"


def build(tmp_path, name, source, shared=False):
    out = tmp_path / name
    flags = ["-fPIC", "-shared"] if shared else []
    subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-O2", *flags,
                    "-I", SRC, SRC / "eligible.c", source, ROOT / "tests/interp_resolve.c",
                    "-lm", "-o", out], check=True)
    return out


def test_edges_and_mutants(tmp_path):
    original = SRC / "resolve.c"
    subprocess.run([build(tmp_path, "edges", original)], check=True, cwd=tmp_path)
    for rule, (before, after) in enumerate([
        ("v->previous->r[i][j] * v->model[j]", "v->previous->r[i][j] * v->model[0]"),
        ("delta + 12", "12"),
        (".rule = PC_INTERP_NONE", ".rule = PC_INTERP_WORLD"),
    ], 1):
        mutant = tmp_path / f"rule{rule}.c"
        text = original.read_text()
        assert text.count(before) == 1
        mutant.write_text(text.replace(before, after))
        program = build(tmp_path, f"bad{rule}", mutant)
        run = subprocess.run([program], capture_output=True, cwd=tmp_path)
        assert run.returncode == -signal.SIGABRT and b"Assertion" in run.stderr
        print(f"rule {rule} killed", run.stderr.decode().strip())


def transform(rng, scale):
    yaw, pitch = (rng.uniform(-.35, .35) for _ in range(2))
    c1, s1, c2, s2 = cos(yaw), sin(yaw), cos(pitch), sin(pitch)
    r = [c1, s1*s2, s1*c2, 0, c2, -s2, -s1, c1*s2, c1*c2]
    return [round(x*4096) for x in r] + [rng.randint(-90, 90) << scale for _ in range(3)]


def forward(matrix, point, shift):
    return [4096*matrix[9+i] + (sum(x*y for x, y in zip(matrix[3*i:3*i+3], point)) << shift)
            for i in range(3)]


# RTPS division table and iterations in the form used by the GTE spec.
TABLE = [max(0, ((0x40000 // (i+256) + 1) >> 1) - 257) for i in range(257)]


def project(view, h, offsets):
    z = min(view[2] >> 12, 65535)
    assert 2*z > h
    bits = 16 - z.bit_length()
    divisor = z << bits
    estimate = TABLE[(divisor - 0x7fc0) >> 7] + 257
    correction = (0x2000080 - divisor*estimate) >> 8
    inverse = (correction*estimate + 128) >> 8
    q = min(((h << bits)*inverse + 32768) >> 16, 131071)
    xy = [q*max(-32768, min(x >> 12, 32767)) + o for x, o in zip(view, offsets)]
    packed = sum((max(-1024, min(x >> 16, 1023)) & 65535) << (16*i)
                 for i, x in enumerate(xy))
    return xy, packed


def test_forward_twin(tmp_path):
    lib = c.CDLL(str(build(tmp_path, "resolve.so", SRC / "resolve.c", True)))
    lib.scene.argtypes = [c.POINTER(c.c_int), c.POINTER(c.c_double), c.POINTER(c.c_double)]
    lib.scene.restype = None
    out = (c.c_double * 9)()
    count = 50000
    for keyed in (0, 1):
        rng = random.Random(0x4E33 + keyed)
        peak = total = 0
        for _ in range(count):
            a, b = rng.randrange(4), rng.randrange(4)
            old, now = transform(rng, a), transform(rng, b)
            prev, current = transform(rng, a), transform(rng, b)
            p = [rng.randint(-500, 500), rng.randint(-400, 400), rng.randint(1400, 12000)]
            # Keyed transforms already include model scale. Bake it into
            # both recorded matrices, keeping coefficients signed 16-bit.
            if keyed:
                a, b = min(a, 2), min(b, 2)
                for matrix, s in ((prev, a), (current, b)):
                    matrix[:9] = [x << s for x in matrix[:9]]
                first, last = forward(prev, p, 0), forward(current, p, 0)
            else:
                first, last = forward(old, p, a), forward(now, p, b)
            h, k = rng.randint(200, 400), rng.randint(200, 400)
            offsets = [rng.randint(100 << 16, 180 << 16) for _ in range(4)]
            left, word = project(first, h, offsets[:2])
            right, newest = project(last, k, offsets[2:])
            data = old + now + [a, b, h, k] + offsets + prev + current + p + [keyed]
            record = [x/4096 for x in last] + [x/65536 for x in right] + [newest]
            lib.scene((c.c_int * 60)(*data), (c.c_double * 6)(*record), out)
            assert out[0] == (1 if keyed else 2)
            assert out[1:4] == [x/4096 for x in first]
            assert out[6] == word
            assert out[4:6] == [x/65536 for x in left]
            za, zb = first[2] << b, last[2] << a
            mid = [Fraction(x*za + y*zb, (za+zb)*65536) for x, y in zip(left, right)]
            error = hypot(out[7]-mid[0], out[8]-mid[1])
            peak, total = max(peak, error), total + error
        for scale in (1, 4):
            print(f"keyed={keyed} n={count} {scale}x endpoints exact, midpoint px "
                  f"max={scale*peak:.6g} mean={scale*total/count:.6g}")
        assert peak < 1e-10
