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
        ("z > limit ? z : limit", "z > limit ? z : z"),
        (".rule = PC_INTERP_NONE", ".rule = PC_INTERP_WORLD"),
        ("shift(old) - 12", "-12"),
        ("old->view.r[i][j] * v->carried[j]", "old->view.r[j][i] * v->carried[j]"),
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
    z = max(0, min(view[2] >> 12, 65535))
    if 2*z <= h:        # the division overflows: the GTE takes its largest quotient
        return screen(view, 131071, offsets)
    bits = 16 - z.bit_length()
    divisor = z << bits
    estimate = TABLE[(divisor - 0x7fc0) >> 7] + 257
    correction = (0x2000080 - divisor*estimate) >> 8
    inverse = (correction*estimate + 128) >> 8
    return screen(view, min(((h << bits)*inverse + 32768) >> 16, 131071), offsets)


def drawn_depth(view, h):
    """Twice the depth (Q12) the corner stands at on the screen: never nearer than half of H."""
    return max(2*view[2], h << 12)


def screen(view, q, offsets):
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
    # near: corners round the depth where the GTE's division stops, and behind the camera
    # carried: a part on an object that moved, its pose new (between.c, stand)
    for keyed, near, carried in ((0, False, False), (1, False, False), (0, True, False), (1, True, False), (0, False, True), (0, True, True)):
        rng = random.Random(0x4E33 + keyed + 2*near)
        steps = random.Random(0x4E43 + near)
        kinds = [0]*4
        peak = total = 0
        for _ in range(count):
            a, b = rng.randrange(4), rng.randrange(4)
            old, now = transform(rng, a), transform(rng, b)
            prev, current = transform(rng, a), transform(rng, b)
            p = [rng.randint(-500, 500), rng.randint(-400, 400), rng.randint(-600, 900) if near else rng.randint(1400, 12000)]
            # Keyed transforms already include model scale. Bake it into
            # both recorded matrices, keeping coefficients signed 16-bit.
            if keyed:
                a, b = min(a, 2), min(b, 2)
                for matrix, s in ((prev, a), (current, b)):
                    matrix[:9] = [x << s for x in matrix[:9]]
                first, last = forward(prev, p, 0), forward(current, p, 0)
            else:
                step = [steps.randint(-400, 400) for _ in range(3)] if carried else [0]*3
                first, last = forward(old, [x - y for x, y in zip(p, step)], a), forward(now, p, b)
            h, k = rng.randint(200, 400), rng.randint(200, 400)
            offsets = [rng.randint(100 << 16, 180 << 16) for _ in range(4)]
            left, word = project(first, h, offsets[:2])
            right, newest = project(last, k, offsets[2:])
            data = old + now + [a, b, h, k] + offsets + prev + current + p + [keyed] + ([0]*3 if keyed else step)
            record = [x/4096 for x in last] + [x/65536 for x in right] + [newest]
            lib.scene((c.c_int * 63)(*data), (c.c_double * 6)(*record), out)
            assert out[0] == (1 if keyed else 2)
            assert out[1:4] == [x/4096 for x in first]
            assert out[6] == word
            assert out[4:6] == [x/65536 for x in left]
            kinds[2*(first[2] >> 12 <= h//2) + (last[2] >> 12 <= k//2)] += 1
            za, zb = drawn_depth(first, h) << b, drawn_depth(last, k) << a
            mid = [Fraction(x*za + y*zb, (za+zb)*65536) for x, y in zip(left, right)]
            error = hypot(out[7]-mid[0], out[8]-mid[1])
            peak, total = max(peak, error), total + error
        for scale in (1, 4):
            print(f"keyed={keyed} near={near} carried={carried} {kinds} n={count} {scale}x endpoints exact, midpoint px "
                  f"max={scale*peak:.6g} mean={scale*total/count:.6g}")
        assert peak < 1e-10 and (min(kinds) > 1000 if near else kinds == [count, 0, 0, 0])


IDENTITY = [4096, 0, 0, 0, 4096, 0, 0, 0, 4096, 0, 0, 0]


def orbit(origin, s):
    # Camera_build_orbit_matrix at zero yaw and pitch, distance 800.
    x, y, z = origin
    return IDENTITY[:9] + [-x << s, -y << s, (800 << s) - (z << s)]


def halves(values):
    return [c.c_int16(x).value for x in values]


def midpoint(a, b):
    return [(x+y) >> 1 for x, y in zip(a, b)]


def map_points(s):
    # Tile_draw_by_depth and the queued path unpack the same cell.
    sh = (0x20000000 >> 28) + s
    for name in ("Tile_draw", "Tile_draw_subdivided", "map model"):
        row = 63 if name == "Tile_draw_subdivided" else 68
        cell = [63*512-0x7f00, -(0x300 >> 1), row*512-0x7f00]
        origin = [x << s for x in cell]
        corners = []
        for packed in (0xe600e1, 0xe6001f, 0x1a00e1, 0x1a001f):
            x = c.c_int8(packed).value << sh
            z = c.c_int8(packed >> 16).value << sh
            y = 0
            if name == "Tile_draw_subdivided":  # flags & 1
                x, z = z, -x
            elif name == "map model":
                packed |= 0x8100
                y = -(((packed >> 8) & 255) << sh)
            corners.append(halves(o+d for o, d in zip(origin, (x, y, z))))
        for p in corners:
            yield name, p
        if name != "Tile_draw":
            a, b, c0, d = corners
            left, right = midpoint(a, c0), midpoint(d, b)
            for p in (midpoint(a, b), left, right, midpoint(left, right), midpoint(d, c0)):
                yield name + " split", p


def compose(view, part, pos, s):
    # RTIR saves each column through signed IR, RTV0 saves full MACs.
    rotation = view[:9] + [0]*3
    columns = []
    for j in range(3):
        col = halves(x << s for x in part[j::3])
        columns.append([max(-32768, min(32767, x >> 12)) for x in forward(rotation, col, 0)])
    mac = forward(rotation, halves(x << s for x in pos), 0)
    return [x for row in zip(*columns) for x in row] + [
        t + (x >> 12) for t, x in zip(view[9:], mac)]


def test_draw_paths(tmp_path):
    lib = c.CDLL(str(build(tmp_path, "draw.so", SRC / "resolve.c", True)))
    lib.scene.restype = None
    origins = [(72, -17, 30), (-23, 11, 86)]
    cull = [orbit(o, 0) for o in origins]

    def resolve(views, shifts, points, rule=2, parts=None, old_tile=False):
        transforms = parts or views
        first, last = [forward(t, p, 0) for t, p in zip(transforms, points)]
        left, word = project(first, 200, [0, 0])
        right, newest = project(last, 200, [0, 0])
        # Former tile switch selected the unscaled probe translations
        # and zero shifts, even though RTPT received the scaled corners.
        a, b = (0, 0) if old_tile else shifts
        old, now = cull if old_tile else views
        prev, current = transforms
        data = old + now + [a, b, 200, 200] + [0]*4 + prev + current + points[1] + [
            {1: 1, 2: 0, 3: -1}[rule]]
        record = [x/4096 for x in last] + [x/65536 for x in right] + [newest]
        out = (c.c_double * 9)()
        lib.scene((c.c_int * 63)(*data), (c.c_double * 6)(*record), out)
        assert out[0] == rule
        if old_tile:
            return out[1:4] != [x/4096 for x in first]
        if rule == 3:
            first, left, word = last, right, newest
        assert out[1:4] == [x/4096 for x in first]
        assert out[4:7] == [x/65536 for x in left] + [word]
        za, zb = first[2] << b, last[2] << a
        for got, x, y in zip(out[7:], left, right):
            assert abs(got - (x*za+y*zb)/((za+zb)*65536)) < 1e-10

    for shifts in ((0, 0), (1, 1), (2, 2), (1, 2), (2, 0)):
        views = [orbit(o, s) for o, s in zip(origins, shifts)]
        for (name, p), (other, q) in zip(*(map_points(s) for s in shifts), strict=True):
            assert name == other
            resolve(views, shifts, [p, q])
            if name.startswith("Tile"):
                assert resolve(views, shifts, [p, q], old_tile=True) == (shifts != (0, 0))
        print("tile paths", shifts, "old form", "fails" if any(shifts) else "agrees")

        # Shadow_draw_queued_quad, axis-aligned sine/cosine samples.
        for sin12, cos12 in ((0, 4096), (4096, 0)):
            for sign in (-1, 1):
                points = []
                for s in shifts:
                    x, y, z = [v << s for v in (73, 12, 1200)]
                    dx, dz = [(v*37) >> (12-s) for v in (sin12, cos12)]
                    points.append(halves([x+sign*dx, y, z+sign*dz]))
                resolve(views, shifts, points)

        # Player/jointed/stage parts use stored inputs, placed meshes shift both.
        rotated = [[4017, 0, 799, 0, 4096, 0, -799, 0, 4017] + v[9:] for v in views]
        for scales in ((0, 0), shifts):
            parts = [compose(v, [3849, -1401, 0, 1401, 3849, 0, 0, 0, 4096],
                             [47+i, -81, 1053], s)
                     for i, (v, s) in enumerate(zip(rotated, scales))]
            resolve(rotated, shifts, [[-7, 9, 13]]*2, 1, parts)

        # Effect line endpoints enter RTPT directly. The radial mesh only
        # keeps the screen center. Unsupported geometry is a recorder miss.
        for point in ([43, 17, 1103], [-17, 32, 1001]):
            resolve(rotated, shifts, [point]*2, 2 if shifts[0] == shifts[1] else 3)
        point = [-17, 32, 1001]
        resolve(rotated, shifts, [point]*2, 3)
        for kind in ("sprite", "square", "billboard"):
            matrix = IDENTITY if kind != "square" else IDENTITY[:9] + [3, -2, 1]
            for sign in (-1, 0, 1):
                points = []
                for view, s in zip(rotated, shifts):
                    scale = s if kind == "billboard" else 0
                    pos = halves(x << scale for x in point)
                    x, y, z = [x >> 12 for x in forward(view, pos, 0)]
                    r = 23 << scale
                    dy = -r if kind == "billboard" and sign else sign*r
                    points.append(halves([x+sign*r, y+dy, z]))
                resolve(rotated, shifts, points, 3, [matrix]*2)
