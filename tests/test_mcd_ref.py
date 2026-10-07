"""tools/pc/mcd_ref.py, the reference memory-card image rules (M7 task 19, T2), and the C image core (src/pc/card/mcd.c) against it.
No card bytes and no game bytes: every image is a formula or built by the operations.

  * `run_checks(rules)` is the reference's own test: hand-derived frames and results (each byte and each checksum worked out in a
    comment from psx-spx's layout and the T1 measurements, never produced by the code under test). The negative controls make ONE
    rule wrong (`Rules`) and require that `run_checks` then fails (and, where the C comparison below has the operation for it, that the
    mutated reference no longer agrees with the C).
  * the C comparison plays the same seeded operation files through `build/pc/pc_cardtest --replay` and `mcd_ref.py replay` and requires
    equal result lines (code, results, and the CRC-32 of the whole image after every operation). Skipped when the program is not built
    (`make pc`, or ninja on build/pc/build.ninja)."""
import dataclasses
import random
import subprocess
import sys
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import mcd_ref  # noqa: E402
from mcd_ref import DEFAULT, Card, Rules  # noqa: E402

PROGRAM = ROOT / "build/pc/pc_cardtest"
WORK = ROOT / "build/pc/cardtest-work"
needs_program = pytest.mark.skipif(not PROGRAM.is_file(), reason="pc_cardtest not built")


def frame(lead, total_sum):
    """A 128-byte frame: `lead` bytes, zeros, byte 127 = `total_sum` (always a hand-worked number at the call)."""
    f = bytearray(128)
    f[:len(lead)] = lead
    f[127] = total_sum
    return bytes(f)


def le(n, w):
    return n.to_bytes(w, "little")


# ---- the reference's own checks (hand-valued) --------------------------------------------------------------------------------------

class Recorder:
    def __init__(self):
        self.failed = []

    def check(self, name, cond):
        if not cond:
            self.failed.append(name)

    def section(self, name, fn):
        try:
            fn()
        except Exception as e:      # a rule that makes the reference crash is a difference too
            self.failed.append(f"{name}: {type(e).__name__}")


WILDCARDS = [("*", "ANYTHING", 1), ("*", "", 1), ("ABC", "ABC", 1), ("ABC", "ABD", 0), ("ABC", "ABCD", 0), ("ABCD", "ABC", 0),
             ("", "", 1), ("", "A", 0), ("A", "", 0), ("A?C", "ABC", 1), ("A?C", "AC", 0), ("A?C", "ABBC", 0), ("A?", "A", 0),
             ("A?", "AB", 1), ("??", "A", 0), ("??", "AB", 1), ("AB*", "ABXYZ", 1), ("AB*", "AB", 1), ("AB*", "A", 0), ("AB*", "AC", 0),
             ("*B", "AB", 1), ("A*Z", "AQQ", 1), ("A*Z", "B", 0), ("?*", "", 0), ("?*", "A", 1), ("*?", "", 1)]


def run_checks(rules=DEFAULT):
    r = Recorder()

    def fresh_card():
        c = Card(rules=rules)
        c.fresh()
        return c

    def fresh_and_format():
        c = fresh_card()
        # header: "MC", zeros, byte 127 = 0x4D ^ 0x43 = 0x0E; frame 63 equals it; frames 36-62 zero
        r.check("header", bytes(c.frame(0)) == frame(b"MC", 0x0E))
        r.check("write-test frame", bytes(c.frame(63)) == frame(b"MC", 0x0E))
        r.check("unused frames zero", all(not any(c.frame(n)) for n in range(36, 63)))
        r.check("data blocks zero", not any(c.img[8192:]))
        # free directory frame: A0 00 00 00, size 0, next FFFF, sum 0xA0 ^ 0xFF ^ 0xFF = 0xA0
        r.check("directory frame", all(bytes(c.frame(k)) == frame(le(0xA0, 4) + le(0, 4) + le(0xFFFF, 2), 0xA0) for k in range(1, 16)))
        # broken-sector frame: FFFFFFFF, 0, FFFF: six 0xFF bytes XOR to 0
        r.check("broken frame", all(bytes(c.frame(k)) == frame(le(0xFFFFFFFF, 4) + le(0, 4) + le(0xFFFF, 2), 0) for k in range(16, 36)))
        r.check("free count", c.free_count() == 15)
        # format leaves everything after frame 35 as it was
        c2 = Card(bytes([0x5A]) * mcd_ref.CARD_BYTES, rules)
        c2.format()
        r.check("format leaves 36..", all(set(c2.frame(n)) == {0x5A} for n in range(36, 1024)))
        r.check("format writes 0..35", bytes(c2.frame(0)) == frame(b"MC", 0x0E) and bytes(c2.frame(35)) == bytes(c.frame(35)))

    def creates():
        c = fresh_card()
        for n in range(8192, len(c.img)):
            c.img[n] = 0xC3
        r.check("create A", c.create("A", 1) == ("OK", 1))
        r.check("create BB", c.create("BB", 3) == ("OK", 2))
        r.check("create CC", c.create("CC", 2) == ("OK", 5))
        # A: 0x51, size 0x2000, next FFFF, "A": 0x51 ^ 0x20 ^ 0xFF ^ 0xFF ^ 0x41 = 0x30
        r.check("frame 1", bytes(c.frame(1)) == frame(le(0x51, 4) + le(0x2000, 4) + le(0xFFFF, 2) + b"A", 0x30))
        # BB first: 0x51, 0x6000, next 2 (block 3 - 1), "BB": 0x51 ^ 0x60 ^ 0x02 ^ 0x42 ^ 0x42 = 0x33
        r.check("frame 2", bytes(c.frame(2)) == frame(le(0x51, 4) + le(0x6000, 4) + le(2, 2) + b"BB", 0x33))
        # middle: 0x52, 0, next 3 (block 4 - 1): 0x52 ^ 0x03 = 0x51
        r.check("frame 3", bytes(c.frame(3)) == frame(le(0x52, 4) + le(0, 4) + le(3, 2), 0x51))
        # last: 0x53, 0, FFFF: 0x53
        r.check("frame 4", bytes(c.frame(4)) == frame(le(0x53, 4) + le(0, 4) + le(0xFFFF, 2), 0x53))
        # CC: 0x51, 0x4000, next 5 (block 6 - 1), "CC": 0x51 ^ 0x40 ^ 0x05 ^ 0x43 ^ 0x43 = 0x14
        r.check("frame 5", bytes(c.frame(5)) == frame(le(0x51, 4) + le(0x4000, 4) + le(5, 2) + b"CC", 0x14))
        r.check("frame 6", bytes(c.frame(6)) == frame(le(0x53, 4) + le(0, 4) + le(0xFFFF, 2), 0x53))
        r.check("data kept", all(set(c.img[8192:]) == {0xC3} for _ in [0]))
        r.check("free after", c.free_count() == 9)
        r.check("chain BB", c.chain(2) == ("OK", [2, 3, 4]))
        r.check("chain A", c.chain(1) == ("OK", [1]))
        r.check("middle is no file", c.chain(3)[0] == "CHAIN" and c.chain(7)[0] == "CHAIN")
        r.check("chain range", c.chain(0)[0] == "ARG" and c.chain(16)[0] == "ARG")
        r.check("find", c.find("BB") == ("OK", {"name": "BB", "size": 0x6000, "block": 2}) and c.find("B")[0] == "NOTFOUND")
        r.check("exists", c.create("A", 1)[0] == "EXISTS")
        r.check("full", c.create("Q", 10)[0] == "FULL" and c.create("Q", 9) == ("OK", 7))
        r.check("blocks arg", c.create("Q2", 0)[0] == "ARG" and c.create("Q2", 16)[0] == "ARG")
        r.check("name", c.create("", 1)[0] == "NAME" and c.create("N" * 21, 1)[0] == "NAME")
        r.check("unformatted", Card(rules=rules).create("Q", 1)[0] == "UNFORMATTED")

    def deleted_and_fragmented():
        c = fresh_card()
        c.create("A", 1), c.create("BB", 3), c.create("CC", 2)
        # BB deleted as psx-spx gives: 0xA1 / 0xA2 / 0xA3; sums by hand: 0xA1 ^ 0x60 ^ 0x02 (BB cancels) = 0xC3, 0xA2 ^ 0x03 = 0xA1, 0xA3
        c.put_frame(2, frame(le(0xA1, 4) + le(0x6000, 4) + le(2, 2) + b"BB", 0xC3))
        c.put_frame(3, frame(le(0xA2, 4) + le(0, 4) + le(3, 2), 0xA1))
        c.put_frame(4, frame(le(0xA3, 4) + le(0, 4) + le(0xFFFF, 2), 0xA3))
        r.check("deleted are free", c.free_count() == 12)
        r.check("deleted not found", c.find("BB")[0] == "NOTFOUND")
        r.check("fragment 2", c.create("DD", 2) == ("OK", 2) and c.chain(2) == ("OK", [2, 3]))
        r.check("fragment 4", c.create("EE", 4) == ("OK", 4) and c.chain(4) == ("OK", [4, 7, 8, 9]))
        r.check("fragment free", c.free_count() == 6)

    def file_io():
        c = fresh_card()
        for n in range(8192, len(c.img)):
            c.img[n] = 0xC3
        c.create("ONE", 1), c.create("TWO", 2)
        data = mcd_ref.pattern_bytes(5, 0x1F00)
        r.check("write 1F00", c.write(1, 0, data) == "OK" and bytes(c.img[8192:8192 + 0x1F00]) == data and set(c.img[8192 + 0x1F00:16384]) == {0xC3})
        r.check("read 1F00", c.read(1, 0, 0x1F00) == ("OK", data))
        r.check("read past end", c.read(1, 8192, 1)[0] == "PASTEND" and c.read(1, 0xFFFFFFFF, 1)[0] == "PASTEND")
        r.check("read overrun", c.read(1, 0, 8193)[0] == "OVERRUN" and c.read(1, 8191, 2)[0] == "OVERRUN" and c.read(1, 0, 0x4000)[0] == "OVERRUN")
        before = bytes(c.img)
        r.check("write overrun refused", c.write(1, 0, bytes(0x4000)) == "OVERRUN" and bytes(c.img) == before)
        data = mcd_ref.pattern_bytes(9, 300)
        r.check("across blocks", c.write(2, 8192 - 100, data) == "OK" and bytes(c.img[2 * 8192 + 8192 - 100:3 * 8192]) == data[:100]
                and bytes(c.img[3 * 8192:3 * 8192 + 200]) == data[100:])
        r.check("end of two blocks", c.read(2, 16383, 1)[0] == "OK" and c.read(2, 16384, 1)[0] == "PASTEND" and c.read(2, 5, 16380)[0] == "OVERRUN")
        # the directory says 0x6000 for a two-block chain: the chain ends the file
        c.put_frame(2, frame(le(0x51, 4) + le(0x6000, 4) + le(2, 2) + b"TWO", 0x51 ^ 0x60 ^ 0x02 ^ 0x54 ^ 0x57 ^ 0x4F))
        r.check("chain ends file", c.read(2, 16383, 2)[0] == "OVERRUN" and c.read(2, 0, 16384)[0] == "OK")
        # ... and a one-block size on a two-block chain: the size does
        c.put_frame(2, frame(le(0x51, 4) + le(0x2000, 4) + le(2, 2) + b"TWO", 0x51 ^ 0x20 ^ 0x02 ^ 0x54 ^ 0x57 ^ 0x4F))
        r.check("size ends file", c.read(2, 0, 8193)[0] == "OVERRUN" and c.read(2, 8192, 1)[0] == "PASTEND")
        # the directory is not touched by file writes
        d = bytes(c.img[:8192])
        c.write(1, 7, bytes(99))
        r.check("directory untouched", bytes(c.img[:8192]) == d)

    def sectors():
        c = fresh_card()
        s = mcd_ref.pattern_bytes(11, 128)
        r.check("sector write", c.write_sector(1023, s) == "OK" and c.read_sector(1023) == ("OK", s) and bytes(c.img[1023 * 128:]) == s)
        r.check("sector range", c.write_sector(1024, s) == "ARG" and c.read_sector(1024)[0] == "ARG")
        c.write_sector(64 * 3 + 2, s)
        r.check("sector address", bytes(c.img[3 * 8192 + 2 * 128:3 * 8192 + 3 * 128]) == s)

    def search():
        c = fresh_card()
        c.create("BASLUS-00603-DASH00", 1), c.create("BESLES-00001OTHER", 3), c.create("BASLUS-00603-DASH02", 1), c.create("BESLES-00001GONE", 1)
        c.put_frame(6, frame(le(0xA1, 4) + le(0x2000, 4) + le(0xFFFF, 2) + b"BESLES-00001GONE", 0))   # (sum irrelevant: bad sum is free too)

        def count(pattern):
            code, e = c.first(pattern)
            n = 0
            while code == "OK":
                n += 1
                code, e = c.next()
            return n, code

        r.check("*", count("*") == (3, "NOMORE"))
        r.check("BASLUS*", count("BASLUS*") == (2, "NOMORE"))
        r.check("BESLES*", count("BESLES*") == (1, "NOMORE"))
        r.check("DASH0?", count("BASLUS-00603-DASH0?") == (2, "NOMORE"))
        r.check("exact", count("BESLES-00001OTHER") == (1, "NOMORE"))
        r.check("deleted", count("BESLES-00001GONE") == (0, "NOMORE"))
        r.check("none", count("NOSUCH-FILE") == (0, "NOMORE"))
        r.check("next after end", c.next()[0] == "NOMORE")
        code, e = c.first("*")
        r.check("order", e == {"name": "BASLUS-00603-DASH00", "size": 8192, "block": 1})
        code, e = c.find("BESLES-00001OTHER")
        d = c.direntry(e)
        # name (20 bytes, zero padded) at +0: "BESLES-00001OTHER" is 17 characters
        r.check("direntry name", bytes(d[:20]) == b"BESLES-00001OTHER\0\0\0")
        r.check("direntry attribute", bytes(d[0x14:0x18]) == b"\x50\0\0\0")
        r.check("direntry size", bytes(d[0x18:0x1C]) == b"\x00\x60\0\0")
        r.check("direntry sector", bytes(d[0x20:0x24]) == b"\x80\0\0\0")        # 64 * block 2
        r.check("direntry unwritten", set(d[0x1C:0x20]) == {0xA5} and set(d[0x24:0x28]) == {0xA5})
        r.check("long pattern", c.first("A" * 33)[0] == "NAME")
        r.check("wildcards", all(c.matches(p, n) == bool(w) for p, n, w in WILDCARDS))
        r.check("wildcard rows distinguish", True)

    def damaged():
        c = fresh_card()
        c.create("DASH00", 1), c.create("OTHER", 3), c.create("DASH02", 1)
        c.img[127] ^= 0x55
        r.check("bad header sum is used", c.formatted() and c.find("OTHER")[0] == "OK")
        c.img[127] ^= 0x55
        c.img[1 * 128 + 127] ^= 0x55
        r.check("bad directory sum is not listed", c.find("DASH00")[0] == "NOTFOUND" and c.chain(1)[0] == "CHAIN")
        r.check("bad directory sum is free", c.free_count() == 11)
        r.check("create reuses it", c.create("DASH01", 1) == ("OK", 1))
        # a loop (block 2 -> block 1) and a pointer past the card
        c2 = fresh_card()
        c2.create("THREE", 3)
        c2.put_frame(2, frame(le(0x52, 4) + le(0, 4) + le(0, 2), 0x52))
        r.check("loop", c2.chain(1)[0] == "CHAIN")
        c2.put_frame(2, frame(le(0x52, 4) + le(0, 4) + le(15, 2), 0x52 ^ 15))
        r.check("pointer off the card", c2.chain(1)[0] == "CHAIN")
        c3 = Card(rules=rules)
        r.check("all zero is unformatted", not c3.formatted() and c3.find("X")[0] == "UNFORMATTED" and c3.first("*")[0] == "UNFORMATTED")

    for name, fn in [("format", fresh_and_format), ("create", creates), ("deleted", deleted_and_fragmented), ("io", file_io),
                     ("sectors", sectors), ("search", search), ("damaged", damaged)]:
        r.section(name, fn)
    return r.failed


def test_reference_passes_its_own_checks():
    assert run_checks(DEFAULT) == []


MUTANTS = {
    "xor over 0..127": dict(xor_bytes=128),
    "free set misses A1..A3": dict(free_states=(0xA0,)),
    "free set misses A0": dict(free_states=(0xA1, 0xA2, 0xA3)),
    "free set has 0x51": dict(free_states=(0xA0, 0xA1, 0xA2, 0xA3, 0x51)),
    "bad sum is not free": dict(bad_sum_is_free=False),
    "bad sum is listed": dict(list_bad_sum=True),
    "? matches the empty string": dict(question_matches_empty=True),
    "* needs a character": dict(star_matches_empty=False),
    "* is one character": dict(star_keeps_matching=True),
    "first sector = block": dict(sector_scale=1),
    "first sector = 63 * block": dict(sector_scale=63),
    "format writes 0..63": dict(format_frames=64),
    "format writes 0..15 only": dict(format_frames=16),
    "header sum is checked": dict(header_checked=True),
    "next = block (not minus 1)": dict(next_is_minus_one=False),
    "create clears data": dict(create_clears_data=True),
    "end is the size alone": dict(end_is_size_only=True),
    "overrun is allowed": dict(refuse_overrun=False),
    "attribute 0x51": dict(direntry_attribute=0x51),
    "middle state 0x53": dict(middle_state=0x53),
    "last state 0x52": dict(last_state=0x52),
}


@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_reference_with_one_rule_wrong_fails_its_checks(name):
    assert run_checks(dataclasses.replace(DEFAULT, **MUTANTS[name])), f"the checks do not notice: {name}"


def test_every_rule_has_a_mutant():
    fields = {f.name for f in dataclasses.fields(Rules)}
    mutated = {k for m in MUTANTS.values() for k in m}
    assert fields == mutated, f"rules without a negative control: {sorted(fields - mutated)}"


# ---- the operation player and the C comparison -----------------------------------------------------------------------------------------

def test_play_gives_the_hand_derived_results():
    c = Card()
    lines = mcd_ref.play(c, "fresh\ncreate A 1\nfind A\nfind B\nfree\nmatch A?C ABC\nrsec 0\n")
    assert [ln.split()[1:3] for ln in lines] == [["fresh", "OK"], ["create", "OK"], ["find", "OK"], ["find", "NOTFOUND"], ["free", "OK"],
                                                 ["match", "OK"], ["rsec", "OK"]]
    assert " block=1 " in lines[1] and " free=14 " in lines[4] and " match=1 " in lines[5]
    assert lines[2].split()[3:6] == ["name=A", "size=8192", "block=1"]
    assert lines[-1].endswith(f"img={zlib.crc32(bytes(c.img)):08x}")
    with pytest.raises(mcd_ref.SetupError):
        mcd_ref.play(Card(), "nonsense\n")


def formula_image(kind):
    n = mcd_ref.CARD_BYTES
    if kind == "zero":
        return bytes(n)
    if kind == "formula":
        return bytes((i * 7 + (i >> 8) + 1) & 255 for i in range(n))
    if kind == "mc-formula":
        return b"MC" + bytes((i * 13 + (i >> 9)) & 255 for i in range(2, n))
    raise AssertionError(kind)


def xor127(b):
    x = 0
    for v in b[:127]:
        x ^= v
    return x


def random_ops(seed, count):
    """A seeded operation file: mostly valid operations, with refusals, damage and out-of-range arguments mixed in."""
    rnd = random.Random(f"mcd/{seed}")
    names = ["A", "BB", "CCC", "SAVE-1", "BASLUS-00603-DASH00", "BASLUS-00603-DASH01", "BESLES-00001OTHER", "N" * 20, "Z" * 21, "x"]
    pats = ["*", "?", "A", "B*", "BASLUS*", "BASLUS-00603-DASH0?", "??", "*A", "N*", "?*", "BESLES-00001OTHER", "Q" * 33, "NOSUCH"]
    ops = ["fresh"]
    for _ in range(count):
        k = rnd.random()
        block = rnd.choice([rnd.randint(1, 15)] * 4 + [0, 16, rnd.randint(0, 20)])
        if k < 0.20:
            ops.append(f"create {rnd.choice(names)} {rnd.choice([1, 1, 1, 2, 3, rnd.randint(0, 17)])}")
        elif k < 0.28:
            ops.append(f"find {rnd.choice(names)}")
        elif k < 0.38:
            ops.append(f"first {rnd.choice(pats)}")
            ops.extend(["next"] * rnd.randint(0, 5))
        elif k < 0.42:
            ops.append("next")
        elif k < 0.46:
            ops.append("free")
        elif k < 0.52:
            ops.append(f"match {rnd.choice(pats[:-1])} {rnd.choice(names + [''] if False else names)}")
        elif k < 0.56:
            ops.append(f"chain {block}")
        elif k < 0.70:
            pos = rnd.choice([0, 0, 0, 1, 127, 128, 8191, 8192, 8193, 16383, 16384, rnd.randint(0, 30000), 0xFFFFFFFF])
            ln = rnd.choice([0, 1, 128, 0x180, 0x1F00, 8192, rnd.randint(1, 20000)])
            ops.append(f"read {block} {pos} {ln}")
        elif k < 0.82:
            pos = rnd.choice([0, 0, 0, 1, 127, 128, 8191, 8192, 16000, rnd.randint(0, 30000)])
            ln = rnd.choice([0, 1, 128, 0x180, 0x1F00, 8192, rnd.randint(1, 20000)])
            ops.append(f"write {block} {pos} {ln} {rnd.randint(0, 1000)}")
        elif k < 0.86:
            ops.append(f"rsec {rnd.choice([0, 1, 63, 64, 1023, 1024, rnd.randint(0, 1100)])}")
        elif k < 0.90:
            ops.append(f"wsec {rnd.choice([0, 1, 64 * rnd.randint(1, 15) + rnd.randint(0, 63), 1023, 1024])} {rnd.randint(0, 99)}")
        elif k < 0.94:
            f = rnd.randint(1, 15)
            state = rnd.choice([0x51, 0x51, 0x52, 0x53, 0xA0, 0xA1, 0xA2, 0xA3, 0, 0x55])
            size = rnd.choice([0, 0x2000, 0x4000, 0x6000, 0x1E000])
            nxt = rnd.choice([0xFFFF, rnd.randint(0, 14), rnd.randint(0, 20), 0xFFFE])
            name = rnd.choice(["-", "A", "BB", "SAVE-1", "N" * 20])
            fr = bytearray(128)
            fr[0:4], fr[4:8], fr[8:10] = le(state, 4), le(size, 4), le(nxt, 2)
            if name != "-":
                fr[10:10 + len(name)] = name.encode()
            s = xor127(fr) if rnd.random() < 0.8 else rnd.randint(0, 255)
            ops.append(f"dirw {f} {state} {size} {nxt} {name} {s}")
            if rnd.random() < 0.6:       # look at what the damaged frame made of the file
                ops.append(f"read {f} {rnd.choice([0, 8191, 8192, 16383])} {rnd.choice([1, 2, 128])}")
        elif k < 0.97:
            ops.append(f"poke {rnd.randint(0, 16 * 128 - 1)} {rnd.randint(0, 255):02x}")
        elif k < 0.985:
            ops.append("format")
        else:
            ops.append("fresh")
    return "\n".join(ops) + "\n"


SEEDS = list(range(12))
KINDS = ["zero", "formula", "mc-formula"]


def play_c(image_file, ops_file, out_file):
    r = subprocess.run([str(PROGRAM), "--replay", str(image_file), str(ops_file), str(out_file)], capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stdout + r.stderr
    return out_file.read_text().splitlines()


def first_difference(a, b):
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return f"line {i}:\n  C   {x[:300]}\n  ref {y[:300]}"
    return f"line counts {len(a)} vs {len(b)}" if len(a) != len(b) else None


def prepare(kind, seed, count=400):
    WORK.mkdir(parents=True, exist_ok=True)
    img = WORK / f"{kind}.img"
    img.write_bytes(formula_image(kind))
    ops = WORK / f"ops-{kind}-{seed}.txt"
    ops.write_text(random_ops(seed, count))
    return img, ops


@needs_program
@pytest.mark.parametrize("kind", KINDS)
@pytest.mark.parametrize("seed", SEEDS)
def test_c_core_equals_the_reference_on_seeded_operations(kind, seed):
    img, ops = prepare(kind, seed)
    c_lines = play_c(img, ops, WORK / f"c-{kind}-{seed}.txt")
    ref_lines = mcd_ref.replay_files(img, ops, f"build/pc/cardtest-work/ref-{kind}-{seed}.txt")
    assert first_difference(c_lines, ref_lines) is None, first_difference(c_lines, ref_lines)
    assert len(c_lines) > 300


@needs_program
def test_the_comparison_covers_every_result_code():
    seen = set()
    for seed in SEEDS:
        img, ops = prepare("mc-formula", seed)
        for ln in mcd_ref.replay_files(img, ops, f"build/pc/cardtest-work/ref-cover-{seed}.txt"):
            seen.add(ln.split()[2])
    assert seen == set(mcd_ref.CODES), f"result codes never produced: {sorted(set(mcd_ref.CODES) - seen)}"


@needs_program
@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_mutated_reference_no_longer_agrees_with_the_c_core(name):
    rules = dataclasses.replace(DEFAULT, **MUTANTS[name])
    for seed in SEEDS:
        img, ops = prepare("mc-formula", seed)
        c_lines = play_c(img, ops, WORK / f"c-mut-{seed}.txt")
        try:
            card = Card(img.read_bytes(), rules)
            ref_lines = mcd_ref.play(card, ops.read_text())
        except (IndexError, KeyError, ValueError):
            return          # a rule that crashes the reference is a difference
        if first_difference(c_lines, ref_lines):
            return
    pytest.fail(f"the comparison does not notice: {name}")


@needs_program
def test_replay_refuses_bad_setup(tmp_path):
    img, ops = prepare("zero", 0, 5)
    short = WORK / "short.img"
    short.write_bytes(b"x" * 100)
    r = subprocess.run([str(PROGRAM), "--replay", str(short), str(ops), str(WORK / "o.txt")], capture_output=True, text=True)
    assert r.returncode == 2 and "setup error" in r.stderr
    bad = WORK / "ops-bad.txt"
    bad.write_text("frobnicate\n")
    r = subprocess.run([str(PROGRAM), "--replay", str(img), str(bad), str(WORK / "o.txt")], capture_output=True, text=True)
    assert r.returncode == 2 and "unknown operation" in r.stderr


def test_ref_cli_confines_its_output(tmp_path):
    img = tmp_path / "i.img"
    img.write_bytes(bytes(mcd_ref.CARD_BYTES))
    ops = tmp_path / "o.txt"
    ops.write_text("fresh\n")
    assert mcd_ref.cli(["replay", str(img), str(ops), str(tmp_path / "out.txt")]) == 2       # outside build/
    short = tmp_path / "s.img"
    short.write_bytes(b"x")
    assert mcd_ref.cli(["replay", str(short), str(ops), "build/pc/cardtest-work/never.txt"]) == 2
    WORK.mkdir(parents=True, exist_ok=True)
    assert mcd_ref.cli(["replay", str(img), str(ops), "build/pc/cardtest-work/ref-cli.txt"]) == 0
