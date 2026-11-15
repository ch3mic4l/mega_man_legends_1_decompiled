"""tools/pc/doorroute.py on synthetic data only (no disc, no build): the Stg_ent decoder on hand-built bytes, the quarter rule and
the approach points for each quarter, the plan's legs, and the walker's decisions on made-up state lines."""
import json
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import doorroute as dr  # noqa: E402

BASE = 0x80100000


def ent(flags, pos, ang, dst=(0, 0, 0), dst_ang=0, b6=0, b7=0, kind=0, h4=0):
    return struct.pack("<hhhBB4h4h", flags, kind, h4, b6, b7, *pos, ang, *dst, dst_ang)


def end():
    return struct.pack("<h", -1) + bytes(dr.ENT_SIZE - 2)


def image():
    """A table of 3 area pointers at BASE, then the lists: area 0 empty, area 1 a local door and a transfer, area 2 one door."""
    lists = [end(),
             ent(0, (-256, 0, -9472), 0) + ent(-0x8000, (-256, 0, -5376), 2048, (-256, -1, 6272), 2048, b7=2) + end(),
             ent(-0x8000, (100, -384, 200), 1024, (1, 2, 3), 3072, b7=3) + end()]
    off = 0x10
    table, body = b"", b""
    for chunk in lists:
        table += struct.pack("<I", BASE + off + len(body))
        body += chunk
    data = table.ljust(0x10, b"\0") + body
    return dr.Image(data, BASE)


def test_decode_table():
    out = dr.decode_table(image(), BASE, 3)
    assert [len(a["doors"]) for a in out] == [0, 2, 1]
    local, transfer = out[1]["doors"]
    assert local["transfer"] is False and local["pos"] == [-256, 0, -9472] and local["ang"] == 0
    assert transfer["transfer"] is True and transfer["flags"] == 0x8000 and transfer["b7"] == 2
    assert transfer["pos"] == [-256, 0, -5376] and transfer["ang"] == 2048 and transfer["dst"] == [-256, -1, 6272]
    assert out[2]["doors"][0]["dst_ang"] == 3072 and out[2]["doors"][0]["index"] == 0


def test_decode_errors():
    img = image()
    with pytest.raises(dr.RouteError):
        img.u32(BASE - 4)
    with pytest.raises(dr.RouteError):
        dr.decode_table(dr.Image(struct.pack("<I", 0x80200000), BASE), BASE, 1)   # a pointer past the image
    unended = dr.Image(ent(0, (0, 0, 0), 0) * 3, BASE)
    with pytest.raises(dr.RouteError):
        dr.decode_list(unended, BASE, limit=3)


def test_ram_image_base():
    data = bytearray(0x200)
    struct.pack_into("<I", data, 0x100, 0x80000150)
    data[0x150:0x150 + dr.ENT_SIZE] = end()
    out = dr.decode_table(dr.Image(bytes(data), dr.RAM_BASE), 0x80000100, 1)
    assert out == [{"area": 0, "list": "0x80000150", "doors": []}]


@pytest.mark.parametrize("ang,q", [(0, 0), (0x1FF, 0), (0x200, 1), (0x400, 1), (0x600, 2), (0x800, 2), (0xC00, 3), (0xE00, 0)])
def test_quarter(ang, q):
    assert dr.quarter(ang) == q


def test_facing():
    for ang, want in ((0, (0, -1)), (1024, (-1, 0)), (2048, (0, 1)), (3072, (1, 0))):
        fx, fz = dr.facing(ang)
        assert (round(fx), round(fz)) == want


@pytest.mark.parametrize("ang", [0, 1024, 2048, 3072, 300, 1800])
@pytest.mark.parametrize("far", [False, True])
def test_approach_side_rule(ang, far):
    door = {"pos": [1000, 0, -2000], "ang": ang}
    x, z, face = dr.approach(door, far)
    assert face == (ang + (0x800 if far else 0)) & 0xFFF
    assert abs(((x - 1000) ** 2 + (z + 2000) ** 2) ** 0.5 - dr.APPROACH) < 1.5
    assert dr.side_ok(face, door, x, z)
    # the point ahead of the approach lies toward the door
    fx, fz = dr.facing(face)
    assert (1000 - x) * fx + (-2000 - z) * fz > 0


def test_side_ok_each_quarter():
    door = {"pos": [0, 0, 0]}
    assert dr.side_ok(0, door, 0, 10) and not dr.side_ok(0, door, 0, -10)
    assert dr.side_ok(1024, door, 10, 0) and not dr.side_ok(1024, door, -10, 0)
    assert dr.side_ok(2048, door, 0, -10) and not dr.side_ok(2048, door, 0, 10)
    assert dr.side_ok(3072, door, -10, 0) and not dr.side_ok(3072, door, 10, 0)


def test_plan_transfer_and_local():
    doors = dr.decode_table(image(), BASE, 3)
    legs = dr.plan(doors, 1, 1, via=[(5, 6)])
    assert legs[0] == {"x": 5, "z": 6}
    assert (legs[1]["x"], legs[1]["z"]) == (-256, -5472)
    assert legs[2]["act"] == "CIRCLE" and legs[2]["yaw"] == 2048 and legs[2]["arrive"] == [-256, 6272]
    local = dr.plan(doors, 1, 0)
    assert "arrive" not in local[-1] and local[-1]["yaw"] == 0 and (local[0]["x"], local[0]["z"]) == (-256, -9376)
    far = dr.plan(doors, 1, 0, far=True)
    assert far[-1]["yaw"] == 2048 and far[0]["z"] == -9568
    with pytest.raises(dr.RouteError):
        dr.plan(doors, 0, 0)
    with pytest.raises(dr.RouteError):
        dr.plan(doors, 7, 0)


def st(p, x=0, z=0, yaw=0, **kw):
    s = {"pass": p, "stage": 0, "x": x, "y": 0, "z": z, "yaw": yaw, "hp": 80, "gmode": 3, "msg": 0, "ask": 0, "sel": 0, "stun": 0}
    s.update(kw)
    return s


def test_walker_steers_and_reaches():
    w = dr.Walker([{"x": 0, "z": -1000}], fight=False)
    assert w(st(1, z=0, yaw=0)) == "A UP 6"            # facing -z, the point ahead
    assert w(st(2, z=-50, yaw=2048)) == "A DOWN 6"     # facing +z, the point behind
    assert w(st(3, z=-100, yaw=1024)) == "A LEFT 6"    # facing -x, -z is the player's left (y points down)
    assert w(st(4, z=-980)) == "A - 4"                 # within r: the leg is done
    assert w(st(5, z=-980)) == "Q route done"


def test_walker_jump_then_detour_when_stuck():
    w = dr.Walker([{"x": 0, "z": -5000}], fight=False)
    out = [w(st(p, z=0)) for p in range(1, 7)]
    assert out[:3] == ["A UP 6"] * 3                    # the first state sets the reference; then three blocked steps
    assert out[3] == "A UP+CROSS 6" and out[4:6] == ["A UP 6", "A UP 6"]     # a jump toward the wall's direction
    rest = [w(st(p, z=0)) for p in range(7, 13)]
    assert rest[:3] == ["A UP 6"] * 3                   # walking again: three blocked steps
    side = rest[5]
    assert rest[3:5] == ["A DOWN 6"] * 2 and side in ("A LEFT 6", "A RIGHT 6")     # back off (blocked: dropped), then side-step
    # the side-step goes on while it moves (60 units a step across the facing)
    x = 0
    for p in range(13, 16):
        x += 60 if side == "A LEFT 6" else -60
        assert w(st(p, x=x, z=40)) == side


def test_walker_detour_drops_a_blocked_move():
    w = dr.Walker([{"x": 0, "z": -5000}], fight=False)
    for p in range(1, 7):
        w(st(p, z=0))
    for p in range(7, 11):
        w(st(p, z=0))
    assert w.plan and w.plan[0][3] == 1                  # the back-off's first step
    assert w(st(11, z=0)) == "A DOWN 6"                 # its second step (not judged before 2 presses)
    side = w(st(12, z=0))                               # blocked on its second press: dropped, the side-step starts
    assert side in ("A LEFT 6", "A RIGHT 6") and len(w.plan) == 1


def test_pad_dir_inverts_steer():
    for yaw in (0, 1024, 2048, 3072, 512):
        for way in ("UP", "DOWN", "LEFT", "RIGHT", "UP+LEFT", "DOWN+RIGHT"):
            ux, uz = dr.pad_dir(way, yaw)
            assert dr.steer(ux, uz, 1, yaw) == way
    assert dr.pad_dir("CIRCLE", 0) is None


def wall_world(route, start, yaw, walls, steps, speed=60):
    """The walker in a flat world of axis-aligned wall boxes (x0, x1, z0, z1): the d-pad moves `speed` units a step along
    `pad_dir`, a move into a box keeps only its free axis (a slide), jumps and turns do not move. Returns the walker and the path."""
    def free(x, z):
        return not any(x0 <= x <= x1 and z0 <= z <= z1 for x0, x1, z0, z1 in walls)
    w = dr.Walker(route, fight=False)
    x, z = start
    path = []
    for p in range(steps):
        r = w(st(p, x=round(x), z=round(z), yaw=yaw))
        path.append((round(x), round(z), r))
        if not r.startswith("A "):
            break
        way = r.split()[1]
        v = None if "CROSS" in way else dr.pad_dir(way, yaw)
        if v is None:
            continue
        nx, nz = x + v[0] * speed, z + v[1] * speed
        if free(nx, nz):
            x, z = nx, nz
        elif free(nx, z):
            x = nx
        elif free(x, nz):
            z = nz
    return w, path


# P13 (m7-pcplay4's shops run): facing -x (yaw 1024), the player stands at the storefront (-4127, 7041) and its approach point
# (-4064, 7608) is on the far side of a shopfront that sticks out into the street (to x -3950, from z 7080 to 7300); the
# shop wall itself runs at x -4130. The walk toward the point presses RIGHT (+z) into the shopfront.
P13_WALLS = [(-5000, -4131, 6000, 9000), (-5000, -3950, 7080, 7300)]


def test_walker_p13_storefront_detour_reaches_the_point():
    w, path = wall_world([{"x": -4064, "z": 7608, "r": 48}], (-4127, 7041), 1024, P13_WALLS, 200)
    assert w.i == 1, path[-5:]                          # the leg is done
    assert len(path) < 60
    assert any(r == "A DOWN 6" for _, _, r in path)     # the side-step went +x (DOWN for a facing of -x), the point's side


def test_walker_p13_far_shopfront_needs_the_second_side():
    """A shopfront too long to pass on the point's side (to x 0): the side-steps alternate and grow until the other side is taken."""
    walls = [(-5000, -4131, 6000, 9000), (-5000, 0, 7080, 7300), (-4500, -4131, 6000, 9000)]
    w, path = wall_world([{"x": -4064, "z": 6600, "r": 48}, {"x": -4064, "z": 6000, "r": 48}], (-3500, 7041), 1024, walls, 300)
    assert w.i == 2, path[-5:]


def test_walker_message_and_question():
    w = dr.Walker([{"x": 0, "z": -5000}])
    assert w(st(1, msg=1)) == "A CROSS 4"
    assert w(st(2, msg=1)) == "A - 4"
    assert w(st(3, msg=1, ask=1, sel=0)) == "A RIGHT 4"


def test_walker_answers_the_legs_choice():
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 50, "sel": 0}], fight=False)
    assert w(st(1, msg=1, ask=1, sel=0)) == "A CROSS 4"   # sel 0 wanted: CROSS at once ("Yes")
    assert w(st(2, msg=1, ask=1, sel=0)) == "A - 4"       # every other step: nothing
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 50, "sel": 2}], fight=False)
    assert w(st(1, msg=1, ask=1, sel=0)) == "A RIGHT 4"
    w(st(2, msg=1, ask=1, sel=1))
    assert w(st(3, msg=1, ask=1, sel=2)) == "A CROSS 4"
    w(st(4, msg=1, ask=1, sel=3))
    assert w(st(5, msg=1, ask=1, sel=3)) == "A LEFT 4"
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 50}], fight=False)
    assert w(st(1, msg=1, ask=1, sel=0)) == "A RIGHT 4"   # the default: 1, as before


def test_walker_question_on_its_choice_releases_cross():
    """A question whose cursor already sits on the leg's choice: CROSS on every other tap, so a 2-pass step (livewalk) lets it go
    between presses (m7-segroute66: at every tap the CROSS 4 overlapped the next and the question never closed)."""
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 50, "sel": 0}], fight=False)
    got = [w(st(k, msg=1, ask=1, sel=0)) for k in range(1, 10)]
    assert got == ["A CROSS 4", "A - 4", "A - 4", "A - 4", "A CROSS 4", "A - 4", "A - 4", "A - 4", "A CROSS 4"]
    assert w(st(10, msg=1)) == "A - 4"                   # a plain message: every other step, as before
    assert w(st(11, msg=1)) == "A CROSS 4"
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 50}], fight=False)
    got = [w(st(k, msg=1, ask=1, sel=1)) for k in range(1, 5)]
    assert got == ["A CROSS 4", "A - 4", "A CROSS 4", "A - 4"]  # no "sel" on the leg: the old taps


def test_walker_vertical_menu():
    """Roll's menu (m7-pcplay6): RIGHT leaves the cursor at 0, so the walker goes on with DOWN to the leg's sel (4: Leave)."""
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 50, "sel": 4}], fight=False)
    assert w(st(1, msg=3, ask=1, sel=0)) == "A RIGHT 4"
    w(st(2, msg=3, ask=1, sel=0))
    assert w(st(3, msg=3, ask=1, sel=0)) == "A DOWN 4"    # RIGHT did nothing
    w(st(4, msg=3, ask=1, sel=1))
    assert w(st(5, msg=3, ask=1, sel=1)) == "A DOWN 4"
    w(st(6, msg=3, ask=1, sel=4))
    assert w(st(7, msg=3, ask=1, sel=4)) == "A CROSS 4"
    w(st(8, msg=0))                                       # the window closed: the next question starts with RIGHT again
    w(st(9, msg=1, ask=1, sel=0))
    assert w(st(10, msg=1, ask=1, sel=0)) == "A RIGHT 4"


def test_walker_choice_past_the_last():
    """The Yes / No before Roll's menu under the same leg (sel 4): RIGHT moves to No, then stops; the walker takes No."""
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 50, "sel": 4}], fight=False)
    assert w(st(1, msg=1, ask=1, sel=0)) == "A RIGHT 4"
    w(st(2, msg=1, ask=1, sel=1))
    assert w(st(3, msg=1, ask=1, sel=1)) == "A RIGHT 4"   # moved: still sideways
    w(st(4, msg=1, ask=1, sel=1))
    assert w(st(5, msg=1, ask=1, sel=1)) == "A CROSS 4"   # stopped at the last choice: take it


def test_walker_fight_on_hit():
    w = dr.Walker([{"x": 0, "z": -5000}])
    w(st(1))
    assert w(st(2, hp=70)).startswith("A R2")
    nofight = dr.Walker([{"x": 0, "z": -5000}], fight=False)
    nofight(st(1))
    assert nofight(st(2, hp=70)) == "A UP 6"


def test_walker_circle_turns_presses_and_arrives():
    leg = {"x": 0, "z": 0, "r": 100000, "act": "CIRCLE", "yaw": 2048, "arrive": [0, 9000]}
    w = dr.Walker([leg])
    assert w(st(1, yaw=1500)) == "A R1 4"              # turn toward 2048 first
    assert w(st(2, yaw=2600)) == "A L1 4"
    out = [w(st(p, yaw=2048)) for p in range(3, 6)]
    assert out == ["A CIRCLE 4"] * 3
    assert w(st(6, yaw=2048)) == "A - 4"               # waiting for the transfer
    assert w(st(7, z=9100, yaw=2048)) == "A - 4"       # arrived: next leg
    assert w.arrived == [(0, 7)]
    assert w(st(8, z=9100)) == "Q route done"


def test_yaw_to_inverts_facing():
    for ang in (0, 0x400, 0x800, 0xC00, 300, 3500):
        fx, fz = dr.facing(ang)
        assert dr.yaw_to(fx * 1000, fz * 1000) == ang


def test_walker_shoot_turns_then_fires_n_shots():
    leg = {"x": 0, "z": 0, "r": 100000, "act": "SHOOT", "at": [-1000, 0], "n": 3}   # the point at -x: angle 0x400
    w = dr.Walker([leg], fight=False)
    assert w(st(1, yaw=0)) == "A R1 4"
    assert w(st(2, yaw=0x500)) == "A L1 4"
    assert w(st(3, yaw=0x400 + 40)) == "A L1 4"          # still over 20 units off
    assert w(st(4, yaw=0x400 - 21)) == "A R1 4"
    out = [w(st(p, yaw=0x400 + 20)) for p in range(5, 12)]
    assert out == ["A R2+SQUARE 4", "A R2 4"] * 3 + ["A - 4"]
    assert w(st(12, yaw=0x400)) == "Q route done"


def test_walker_transfer_retries_then_gives_up():
    legs = [{"x": 0, "z": -50, "r": 48}, {"x": 0, "z": -50, "r": 100000, "act": "CIRCLE", "yaw": 0, "arrive": [0, 9000],
                                          "door": [2, 1]}]
    w = dr.Walker(legs, fight=False)
    w(st(1, z=-40))                                   # leg 0 done at once
    outs = [w(st(p, z=-40)) for p in range(2, 2000)]
    assert "A DOWN 6" in outs                          # a retry walks the approach again
    assert any(o.startswith("Q door [2, 1] did not transfer") for o in outs)


def test_walker_explore_is_seeded():
    leg = [{"x": 0, "z": 0, "r": 100000, "act": "EXPLORE", "n": 40, "seed": 7}]
    a = [dr.Walker(leg, fight=False)(st(1))]
    w1, w2 = dr.Walker(leg, fight=False), dr.Walker(leg, fight=False)
    s1 = [w1(st(p, x=p * 20)) for p in range(1, 60)]
    s2 = [w2(st(p, x=p * 20)) for p in range(1, 60)]
    assert s1 == s2 and a
    assert s1[-1] == "Q route done" and len(w1.seen) >= 1
    w3 = dr.Walker(leg, fight=False)
    seq = [w3(st(p)) for p in range(1, 40)]
    assert "A CIRCLE 4" in seq                         # no move after a walking step: CIRCLE, then a jump and a shot
    i = seq.index("A CIRCLE 4")
    assert seq[i + 1:i + 5] == ["A UP+CROSS 6", "A UP 6", "A R2+SQUARE 4", "A R2 4"]
    assert seq[i + 5] != "A CIRCLE 4"                  # the bump's own presses are not a bump: a new walking leg follows


def test_cli_decode_and_plan(tmp_path, capsys):
    img = image()
    f = tmp_path / "ovl.bin"
    f.write_bytes(img.data)
    assert dr.main(["decode", "--ovl", str(f), "--vram", hex(BASE), "--table", hex(BASE), "--areas", "3"]) == 0
    doors = json.loads(capsys.readouterr().out)
    (tmp_path / "d.json").write_text(json.dumps(doors))
    assert dr.main(["plan", str(tmp_path / "d.json"), "--area", "2", "--door", "0", "--via", "1,2"]) == 0
    legs = json.loads(capsys.readouterr().out)
    assert legs[0] == {"x": 1, "z": 2} and legs[-1]["yaw"] == 1024 and legs[-1]["arrive"] == [1, 3]
    assert dr.main(["plan", str(tmp_path / "d.json"), "--area", "5", "--door", "0"]) == 2


def test_walker_no_gain_is_stuck_too():
    """Moving along the press's direction but no nearer to the point over 8 steps (a circle round it): a stuck event, a jump first."""
    w = dr.Walker([{"x": 0, "z": -5000}], fight=False)
    out = []
    for p in range(1, 10):
        out.append(w(st(p, z=-((p % 2) * 20))))   # each UP press gains 20 units, then loses them: moving, never nearer
    assert out[:8] == ["A UP 6"] * 8
    assert out[8] == "A UP+CROSS 6"


def test_walker_through_walks_in_until_arrival():
    leg = {"x": 0, "z": 0, "r": 100000, "act": "THROUGH", "to": [0, -1000], "arrive": [0, 9000], "n": 5, "door": [0, 1]}
    w = dr.Walker([leg], fight=False)
    assert w(st(1, yaw=0)) == "A UP 6"                 # toward the point past the door
    assert w(st(2, z=9100)) == "A - 4"                 # moved to the destination: an arrival
    assert w.arrived == [(0, 2)] and w(st(3, z=9100)) == "Q route done"
    give_up = dr.Walker([dict(leg, n=2)], fight=False)
    assert [give_up(st(p)) for p in range(1, 4)] == ["A UP 6", "A UP 6", "Q door [0, 1] did not transfer"]


def test_walker_fight_cycles_and_ends_on_a_jump():
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "FIGHT", "n": 3}])
    assert [w(st(p)) for p in range(1, 5)] == ["A R2+SQUARE+LEFT 6", "A R2+LEFT 6", "A R2+SQUARE+LEFT 6", "A - 4"]
    j = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "FIGHT", "seq": ["R2 4"]}])
    assert j(st(1)) == "A R2 4"
    assert j(st(2, x=5000)) == "A - 4" and j.arrived == [(0, 2)]


def test_walker_kite_fires_far_runs_near_and_ends_on_the_kill():
    leg = {"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 900, "turn": 700, "n": 100}
    w = dr.Walker([leg])
    assert w(st(1)) == "A - 4"                                              # no life bar yet
    far = dict(foe=500, fx=0, fz=-2000)
    assert w(st(2, yaw=0, **far)) == "A R2 4" and w(st(3, yaw=0, **far)) == "A R2+SQUARE 4"
    near = dict(foe=500, fx=0, fz=-500)
    assert w(st(4, yaw=0, **near)) == "A DOWN+RIGHT 6"                      # away from the foe (+z), turned to one side
    assert w(st(5, yaw=0, **near)) == "A DOWN+RIGHT 6"
    assert w(st(6, yaw=0, **near)) == "A DOWN+LEFT 6"                       # no move twice: the other side
    assert w(st(7, foe=0, fx=0, fz=-500)) == "A - 4"                        # life 0: the leg is won
    assert w(st(8)) == "Q route done"


def test_walker_kite_holds_its_weapon_when_far():
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 900, "hold": "TRIANGLE"}])
    far = dict(foe=500, fx=0, fz=-2000)
    assert [w(st(p, yaw=0, **far)) for p in (1, 2)] == ["A R2+TRIANGLE 6"] * 2
    assert w(st(3, yaw=0, foe=500, fx=0, fz=-500)) == "A DOWN+RIGHT 6"     # near: the same run as without "hold"
    a = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 900, "hold": "TRIANGLE", "aim": 100}])
    assert a(st(1, yaw=0, foe=500, fx=0, fz=-2000)) == "A TRIANGLE 6"       # angle 0 faces -z: the foe is ahead
    assert a(st(2, yaw=0, foe=500, fx=-2000, fz=0)) == "A R1 6"             # the foe at -x needs angle 0x400: turn up
    assert a(st(3, yaw=0, foe=500, fx=2000, fz=0)) == "A L1 6"              # at +x: angle -0x400, turn down
    assert a(st(4, yaw=0x3A0, foe=500, fx=-2000, fz=0)) == "A TRIANGLE 6"   # within 100 units


def test_walker_kite_pulses_a_once_per_press_weapon():
    # m7-pcplay43: the Active Buster fires once per TRIANGLE press, so "pulse" releases it on every other step (R2 stays held)
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 900, "hold": "TRIANGLE", "pulse": True}])
    far = dict(foe=500, fx=0, fz=-2000)
    assert [w(st(p, yaw=0, **far)) for p in (1, 2, 3, 4)] == ["A R2+TRIANGLE 4", "A R2 4"] * 2


def test_walker_kite_runfire_fires_while_it_backs_away_locked_on():
    # m7-pcplay44: the Clozer boss is won with the buster held: R2 keeps the player facing the foe, so the run's d-pad press backs it
    # away, and "runfire" adds the weapon on every other step; farther than "near", "hold" keeps R2 + SQUARE down (the buster autofires)
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 700, "turn": 0, "runfire": "SQUARE", "hold": "SQUARE"}])
    near = dict(foe=500, fx=0, fz=-300)                     # the foe ahead (yaw 0 faces -z), nearer than 700: run straight back
    assert [w(st(p, yaw=0, z=0, **near)) for p in (1, 2)] == ["A R2+SQUARE+DOWN 6", "A R2+DOWN 6"]
    assert w(st(3, yaw=0, z=0, foe=500, fx=0, fz=-2000)) == "A R2+SQUARE 6"


def test_walker_kite_skips_the_hit_burst_and_logs_the_foe():
    import io
    buf = io.StringIO()
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE"}], log=buf)
    near = dict(foe=300, fx=0, fz=-500, fm=0x102)
    w(st(1, yaw=0, **near))
    assert w(st(2, yaw=0, hp=70, **near)).startswith("A DOWN")              # a hit: the leg keeps running, no R2 burst
    assert "foe=300 fx=0 fz=-500 fm=0x102" in buf.getvalue()


def test_walker_kite_far_walks_to_the_foe_and_rush_closes_in_on_a_still_one():
    # m7-pcplay11: st05 area 1's robots (no lock-on turns the player to them): farther than "far" the leg walks toward the foe;
    # with "rush" a foe that did not move since the previous step is closed in on to that distance and shot, whatever near says
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 1200, "far": 2500, "rush": 350, "n": 100}])
    assert w(st(1, yaw=0, foe=500, fx=0, fz=-3000)) == "A UP 6"             # far, first sight (no earlier point): toward it
    assert w(st(2, yaw=0, foe=500, fx=0, fz=-3000)) == "A UP 6"             # still, 3000 > rush: toward it
    assert w(st(3, yaw=0, foe=500, fx=0, fz=-300)) == "A DOWN+RIGHT 6"     # it moved and is near: run away (KITE)
    assert w(st(4, yaw=0, foe=500, fx=0, fz=-300)) == "A R2 4"              # still and within 350: lock on and fire
    assert w(st(5, yaw=0, foe=500, fx=8, fz=-300)) == "A R2+SQUARE 4"       # 8 units is still
    assert w(st(6, yaw=0, foe=500, fx=0, fz=-2000)) == "A R2 4"             # moved, between near and far: fire from here
    k = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 0, "far": 350}])
    assert k(st(1, yaw=0, foe=500, fx=0, fz=-2000)) == "A UP 6" and k(st(2, yaw=0, foe=500, fx=0, fz=-200)) == "A R2 4"


def test_walker_kite_await_ignores_the_scene_jumps_until_its_foe_is_seen():
    leg = {"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 0, "far": 350}
    w = dr.Walker([dict(leg, **{"await": True})])
    assert w(st(1)) == "A - 4" and w(st(2, x=5000)) == "A - 4" and w.arrived == []    # the scene moves the player: no foe yet
    assert w(st(3, x=5000, foe=500, fx=5000, fz=-100)) == "A R2+SQUARE 4"
    assert w(st(4, x=9000)) == "A - 4" and w.arrived == [(0, 4)]           # seen: a jump is an arrival again
    p = dr.Walker([leg])
    assert p(st(1)) == "A - 4" and p(st(2, x=5000)) == "A - 4" and p.arrived == [(0, 2)]   # without "await": the old rule


def test_walker_kite_strafes_while_firing_and_flips_on_a_wall():
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "near": 400, "strafe": "LEFT"}])
    foe = dict(foe=500, fx=0, fz=-800)
    assert w(st(1, yaw=0, **foe)) == "A R2+SQUARE+LEFT 4"
    assert w(st(2, x=100, yaw=0, **foe)) == "A R2+LEFT 4"                   # moving: the same side
    assert w(st(3, x=100, yaw=0, **foe)) == "A R2+SQUARE+LEFT 4"            # one step without a move
    assert w(st(4, x=100, yaw=0, **foe)) == "A R2+RIGHT 4"                  # two: the other side


def test_walker_logs_the_record_count():
    import io
    buf = io.StringIO()
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "far": 350, "near": 0}], log=buf)
    w(st(1, foe=1856, fx=1016, fz=8120, fm=0x600, fk=0x1C, fn=3))
    w(st(2, foe=-1, fn=0))
    assert "foe=1856 fx=1016 fz=8120 fm=0x600 fn=3" in buf.getvalue() and buf.getvalue().splitlines()[1].endswith("fn=0 -> A - 4")


def test_walker_kite_ambush_waits_fires_in_reach_and_walks_home():
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "ambush": True, "fire": 2000, "home": [0, 0], "n": 100}])
    assert w(st(1, yaw=0, foe=500, fx=0, fz=-3000)) == "A - 4"              # out of reach, at home: wait
    assert w(st(2, yaw=0, foe=500, fx=0, fz=-1500)) == "A R2 4"             # in reach: fire (no lock-on, along the facing)
    assert w(st(3, yaw=0, foe=500, fx=0, fz=-1500)) == "A R2+SQUARE 4"
    assert w(st(4, x=400, yaw=0, foe=500, fx=0, fz=-1500)) == "A R2 4"      # pushed off, but the foe is in reach: keep firing
    assert w(st(5, z=400, yaw=0, foe=500, fx=0, fz=-3000)) == "A UP 6"      # pushed 400 off, none in reach: back home (-z)
    n = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "ambush": True}])
    assert n(st(1, z=900, yaw=0, foe=500, fx=0, fz=-3000)) == "A - 4"       # no "home": wait where it stands


def test_walker_kite_ambush_rapid_fires_every_step():
    # m7-pcplay13: R2 turns the player to the robot; "rapid" presses SQUARE on every step, out of reach it still waits
    w = dr.Walker([{"x": 0, "z": 0, "r": 100000, "act": "KITE", "ambush": True, "rapid": True, "fire": 2000, "home": [0, 0], "n": 100}])
    assert w(st(1, yaw=0, foe=500, fx=0, fz=-3000)) == "A - 4"
    assert [w(st(k, yaw=0, foe=500, fx=0, fz=-1500)) for k in (2, 3, 4)] == ["A R2+SQUARE 4"] * 3
    assert w(st(5, z=400, yaw=0, foe=500, fx=0, fz=-3000)) == "A UP 6"


def test_walker_fine_leg_takes_short_presses_near_its_point():
    # m7-pcplay35: inside "fine" units, 4-pass presses (the live minimum) and no wall-contact rule; outside, the 6-pass walk
    w = dr.Walker([{"x": 0, "z": -1000, "r": 25, "fine": 250}], fight=False)
    assert w(st(1, z=0, yaw=0)) == "A UP 6"                              # 1000 away: the normal press
    assert w(st(2, z=-800, yaw=0)) == "A UP 4"                           # 200 away: a short one
    for p in range(3, 9):                                                # no gain, step after step: no stuck event inside
        assert w(st(p, z=-800, yaw=0)) == "A UP 4"
    assert w.stuck_n == 0


def test_aim_turn_raises_the_yaw_with_right():
    # m7-pcplay46: with R2 held, RIGHT raises the yaw; the target due -x of the player is yaw 0x400
    assert dr.yaw_to(-100, 0) == 0x400
    assert dr.aim_turn(0x300, 0, 0, -100, 0, 50) == "R2+RIGHT"
    assert dr.aim_turn(0x500, 0, 0, -100, 0, 50) == "R2+LEFT"
    assert dr.aim_turn(0x3E0, 0, 0, -100, 0, 50) is None
    # across the wrap: yaw 0xFF0 toward a target due -z (yaw 0) is a small raise
    assert dr.aim_turn(0xF00, 0, 0, 0, -100, 50) == "R2+RIGHT"
    assert dr.aim_turn(0x100, 0, 0, 0, -100, 50) == "R2+LEFT"


def test_dodge_point_sidesteps_east_west():
    assert dr.dodge_point((-7100, 8850), 1, 650, 250) == (-7750, 9100)
    assert dr.dodge_point((-7100, 8850), -1, 650, 250) == (-6450, 9100)
    assert dr.dodge_point((-7100, 8850), 1, 600) == (-7700, 8850)
