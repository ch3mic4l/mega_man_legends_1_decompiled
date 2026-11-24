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

# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); its tests and their parameter cases write fixed names in build/pc/cardtest-work (`{kind}.img`, fmt-ops.txt, zero-refuse.img, ...), so the tests of this file share
# one xdist_group and run on one worker, one after another, as they did serially.
pytestmark = pytest.mark.xdist_group("mcd_ref_cardtest_work")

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
             ("", "", 1), ("", "A", 0), ("A", "", 0), ("A?C", "ABC", 1), ("A?C", "ABBC", 0), ("A?C", "ABD", 0), ("A?", "AB", 1),
             ("A?", "ABC", 0), ("?", "A", 1), ("?", "AB", 0), ("??", "AB", 1), ("AB*", "ABXYZ", 1), ("AB*", "AB", 1), ("AB*", "A", 0),
             ("AB*", "AC", 0), ("*B", "AB", 1), ("A*Z", "AQQ", 1), ("A*Z", "B", 0), ("?*", "A", 1), ("*?", "", 1),
             # psx-spx: "If '?' matches the ending 00h byte of a name, then any further characters in the search expression are ignored
             # (eg. 'FILE?.DAT' would match to 'FILE2.DAT', but accidently also to 'FILE')."
             ("FILE?.DAT", "FILE2.DAT", 1), ("FILE?.DAT", "FILE", 1), ("FILE?.DAT", "FILE2.XXX", 0), ("FILE?.DAT", "FIL", 0),
             ("FILE?.DAT", "FILE2", 0), ("A?", "A", 1), ("A?C", "A", 1), ("A?C", "AC", 0), ("?", "", 1), ("A?", "", 0), ("??", "A", 1),
             ("A??", "A", 1), ("A?B", "AXB", 1), ("A?B", "AXC", 0), ("?*", "", 1)]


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

    def wildcard_terminator_search():
        # directory order is block order: FILE 1, FILE2.DAT 2, FILE2.XXX 3, FIL 4
        c = fresh_card()
        for name in ("FILE", "FILE2.DAT", "FILE2.XXX", "FIL"):
            c.create(name, 1)

        def names(pattern):
            out = []
            code, e = c.first(pattern)
            while code == "OK":
                out.append(e["name"])
                code, e = c.next()
            return out

        r.check("FILE?.DAT", names("FILE?.DAT") == ["FILE", "FILE2.DAT"])
        r.check("FIL?", names("FIL?") == ["FILE", "FIL"])           # '?' takes the E of FILE, faces the terminator of FIL
        r.check("FILE?", names("FILE?") == ["FILE"])

    def checksum_boundary():
        # a directory frame whose byte 126 is 0x5A: 0x51 ^ 0x20 (size 0x2000 = 00 20 00 00) ^ 0xFF ^ 0xFF (next FFFF) ^ "EDGE"
        # (0x45 ^ 0x44 ^ 0x47 ^ 0x45 = 0x03) = 0x72; with byte 126 = 0x5A: 0x72 ^ 0x5A = 0x28 (bytes 0..125 alone give 0x72)
        c = fresh_card()
        f = bytearray(le(0x51, 4) + le(0x2000, 4) + le(0xFFFF, 2) + b"EDGE" + bytes(128 - 10 - 4))
        f[126], f[127] = 0x5A, 0x28
        c.put_frame(1, f)
        r.check("byte 126 counts: found", c.find("EDGE") == ("OK", {"name": "EDGE", "size": 0x2000, "block": 1}))
        r.check("byte 126 counts: chain", c.chain(1) == ("OK", [1]) and c.free_count() == 14)
        f[126] = 0x5B                                   # the right sum is now 0x29, the stored 0x28 is wrong
        c.put_frame(1, f)
        r.check("byte 126 changed: not found", c.find("EDGE")[0] == "NOTFOUND" and c.chain(1)[0] == "CHAIN" and c.free_count() == 15)
        f[127] = 0x29
        c.put_frame(1, f)
        r.check("byte 126 changed, sum fixed", c.find("EDGE")[0] == "OK")

    def loaded_images():
        # worked out from the formulas (see formula_image): zero has 15 right-sum frames of state 0: none free; formula is not "MC";
        # mc-formula has right sums in frames 1, 2, 3, 8, 9, 10, 11 (states not 0x51, not free), a wrong sum in 4-7 and 12-15
        z = Card(formula_image("zero"), rules)
        r.check("zero image", not z.formatted() and z.find("A")[0] == "UNFORMATTED" and z.first("*")[0] == "UNFORMATTED"
                and z.create("L", 1)[0] == "UNFORMATTED" and z.free_count() == 0)
        fo = Card(formula_image("formula"), rules)
        r.check("formula image", not fo.formatted() and fo.find("A")[0] == "UNFORMATTED" and fo.create("L", 1)[0] == "UNFORMATTED"
                and fo.free_count() == 8)
        m = Card(formula_image("mc-formula"), rules)
        r.check("mc image formatted", m.formatted() and m.find("A")[0] == "NOTFOUND" and m.first("*")[0] == "NOMORE"
                and m.free_count() == 8 and m.chain(1)[0] == "CHAIN")
        before = bytes(m.img)
        r.check("mc image create", m.create("LOADED", 1) == ("OK", 4) and m.find("LOADED")[0] == "OK" and m.free_count() == 7)
        r.check("mc image create touched frame 4 only", bytes(m.img[:4 * 128]) == before[:4 * 128] and bytes(m.img[5 * 128:]) == before[5 * 128:])
        for kind in ("zero", "formula", "mc-formula"):
            card = Card(formula_image(kind), rules)
            loaded = bytes(card.img)
            card.format()
            r.check(f"{kind}: format keeps the rest", bytes(card.img[36 * 128:]) == loaded[36 * 128:] and card.formatted() and card.free_count() == 15)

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
                     ("sectors", sectors), ("search", search), ("damaged", damaged), ("terminator search", wildcard_terminator_search),
                     ("checksum boundary", checksum_boundary), ("loaded images", loaded_images)]:
        r.section(name, fn)
    return r.failed


def test_reference_passes_its_own_checks():
    assert run_checks(DEFAULT) == []


MUTANTS = {
    "xor over 0..127": dict(xor_bytes=128),
    "xor over 0..125": dict(xor_bytes=126),
    "free set misses A1..A3": dict(free_states=(0xA0,)),
    "free set misses A0": dict(free_states=(0xA1, 0xA2, 0xA3)),
    "free set has 0x51": dict(free_states=(0xA0, 0xA1, 0xA2, 0xA3, 0x51)),
    "bad sum is not free": dict(bad_sum_is_free=False),
    "bad sum is listed": dict(list_bad_sum=True),
    "? at the terminator is refused": dict(question_at_nul="reject"),
    "? at the terminator is one more step": dict(question_at_nul="empty"),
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


LOADED_PROLOGUE = ["find A", "first *", "next", "free", "chain 1", "read 1 0 128", "rsec 0", "rsec 40", "create LOADED 1", "find LOADED", "free"]


def boundary_gadget(rnd):
    """A directory frame whose byte 126 is nonzero, valid by its correct sum, then that byte changed (and the sum put right again)."""
    f = rnd.randint(1, 15)
    fr = bytearray(128)
    fr[0:4], fr[4:8], fr[8:10] = le(0x51, 4), le(0x2000, 4), le(0xFFFF, 2)
    fr[10:14] = b"EDGE"
    fr[126] = 0x5A
    right = xor127(fr)                       # bytes 0..126, byte 126 included
    b126, b127 = f * 128 + 126, f * 128 + 127
    ops = [f"dirw {f} 81 8192 65535 EDGE 0", f"poke {b126} 5a", f"poke {b127} {right:02x}", "find EDGE", f"chain {f}", "free",
           f"poke {b126} 5b", "find EDGE", f"chain {f}", "free", f"poke {b127} {right ^ 0x5A ^ 0x5B:02x}", "find EDGE"]
    return ops


def random_ops(seed, count, start="fresh"):
    """A seeded operation file: mostly valid operations, with refusals, damage and out-of-range arguments mixed in. start="fresh": first
    a `fresh` card. start="loaded": the image as the file has it: a prologue of lookups and a create, then `count // 2` operations with no
    `fresh` and no `format` (the supplied image is observed and changed by everything else first), then the rest as usual."""
    rnd = random.Random(f"mcd/{seed}/{start}")
    names = ["A", "BB", "CCC", "SAVE-1", "BASLUS-00603-DASH00", "BASLUS-00603-DASH01", "BESLES-00001OTHER", "N" * 20, "Z" * 21, "x"]
    pats = ["*", "?", "A", "B*", "BASLUS*", "BASLUS-00603-DASH0?", "??", "*A", "N*", "?*", "BESLES-00001OTHER", "BB?X", "A?B", "SAVE-1?.DAT",
            "Q" * 33, "NOSUCH"]
    ops = ["fresh"] if start == "fresh" else list(LOADED_PROLOGUE)
    no_reset_until = count // 2 if start == "loaded" else 0
    for i in range(count):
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
            ops.append(f"match {rnd.choice(pats[:-1])} {rnd.choice(names)}")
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
        elif k < 0.955:
            ops.append(f"poke {rnd.randint(0, 16 * 128 - 1)} {rnd.randint(0, 255):02x}")
        elif k < 0.975:
            ops.extend(boundary_gadget(rnd))
        elif i < no_reset_until:
            ops.append(f"poke {rnd.randint(0, 16 * 128 - 1)} {rnd.randint(0, 255):02x}")
        elif k < 0.988:
            ops.append("format")
        else:
            ops.append("fresh")
    return "\n".join(ops) + "\n"


SEEDS = list(range(12))
KINDS = ["zero", "formula", "mc-formula"]
STARTS = ["fresh", "loaded"]


def play_c(image_file, ops_file, out_file):
    r = subprocess.run([str(PROGRAM), "--replay", str(image_file), str(ops_file), str(out_file)], capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stdout + r.stderr
    return out_file.read_text().splitlines()


def first_difference(a, b):
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return f"line {i}:\n  C   {x[:300]}\n  ref {y[:300]}"
    return f"line counts {len(a)} vs {len(b)}" if len(a) != len(b) else None


def prepare(kind, seed, count=400, start="fresh"):
    WORK.mkdir(parents=True, exist_ok=True)
    img = WORK / f"{kind}.img"
    img.write_bytes(formula_image(kind))
    ops = WORK / f"ops-{start}-{kind}-{seed}.txt"
    ops.write_text(random_ops(seed, count, start))
    return img, ops


@needs_program
@pytest.mark.parametrize("start", STARTS)
@pytest.mark.parametrize("kind", KINDS)
@pytest.mark.parametrize("seed", SEEDS)
def test_c_core_equals_the_reference_on_seeded_operations(kind, seed, start):
    img, ops = prepare(kind, seed, start=start)
    c_lines = play_c(img, ops, WORK / f"c-{start}-{kind}-{seed}.txt")
    ref_lines = mcd_ref.replay_files(img, ops, f"build/pc/cardtest-work/ref-{start}-{kind}-{seed}.txt")
    assert first_difference(c_lines, ref_lines) is None, first_difference(c_lines, ref_lines)
    assert len(c_lines) > 300


def test_a_loaded_stream_observes_the_image_before_anything_initialises_it():
    """The first operations of a "loaded" stream run on the image as supplied: their results (from the reference, which the C
    comparison above equals) are the ones worked out from the formulas, and no `fresh`/`format` comes before the 200th operation."""
    # per operation of LOADED_PROLOGUE, worked out by hand: an unformatted image refuses lookups, searches (a started search stays
    # started, so `next` refuses too) and create; `free` always counts; block 1's frame is a right-sum frame of state 0 (zero) or
    # of a state that is not 0x51 (the others): no file, CHAIN for `chain` and `read`; a header-less sector read is fine. The mc-formula image
    # is formatted: nothing is listed (NOTFOUND, a finished search NOMORE twice) and create takes block 4 (OK, then found, then free).
    unformatted = ["UNFORMATTED", "UNFORMATTED", "UNFORMATTED", "OK", "CHAIN", "CHAIN", "OK", "OK", "UNFORMATTED", "UNFORMATTED", "OK"]
    expect = {"zero": unformatted, "formula": unformatted,
              "mc-formula": ["NOTFOUND", "NOMORE", "NOMORE", "OK", "CHAIN", "CHAIN", "OK", "OK", "OK", "OK", "OK"]}
    for kind in KINDS:
        ops = random_ops(3, 400, "loaded")
        head = ops.splitlines()
        assert head[:len(LOADED_PROLOGUE)] == LOADED_PROLOGUE
        assert not any(op in ("fresh", "format") for op in head[:200])
        lines = mcd_ref.play(Card(formula_image(kind)), "\n".join(LOADED_PROLOGUE) + "\n")
        assert [ln.split()[2] for ln in lines] == expect[kind], kind
        assert " free=0 " in lines[3] if kind == "zero" else " free=8 " in lines[3]
        assert " block=4 " in lines[8] if kind == "mc-formula" else True
    assert "fresh" in random_ops(3, 400, "fresh").splitlines()[:1]
    assert any(op in ("fresh", "format") for op in random_ops(3, 400, "loaded").splitlines()[200:])


def expected_image_after_format(loaded):
    """The whole image after `format`, built by hand from psx-spx's layout (not by the reference): header "MC" with sum 0x0E, 15 free
    directory frames (A0 00 00 00, size 0, next FFFF, sum 0xA0), 20 empty broken-sector frames (FFFFFFFF, size 0, FFFF, sum 0x00), and
    everything from frame 36 on exactly as loaded."""
    head = frame(b"MC", 0x0E)
    free_dir = frame(le(0xA0, 4) + le(0, 4) + le(0xFFFF, 2), 0xA0)
    broken = frame(le(0xFFFFFFFF, 4) + le(0, 4) + le(0xFFFF, 2), 0x00)
    return head + free_dir * 15 + broken * 20 + loaded[36 * 128:]


@pytest.mark.parametrize("kind", KINDS)
def test_format_of_a_loaded_image_keeps_everything_after_frame_35(kind, tmp_path):
    loaded = formula_image(kind)
    want = expected_image_after_format(loaded)
    assert len(want) == mcd_ref.CARD_BYTES
    c = Card(loaded)
    c.format()
    assert bytes(c.img) == want
    line = mcd_ref.play(Card(loaded), "format\n")[0]
    assert line.endswith(f"img={zlib.crc32(want):08x}") and " OK " in line
    if PROGRAM.is_file():
        WORK.mkdir(parents=True, exist_ok=True)
        img = WORK / f"fmt-{kind}.img"
        img.write_bytes(loaded)
        ops = WORK / "fmt-ops.txt"
        ops.write_text("format\n")
        assert play_c(img, ops, WORK / f"fmt-c-{kind}.txt") == [line]
    # a card that was cleared first would give another hash (for the zero image there is nothing to keep)
    assert (zlib.crc32(want) == zlib.crc32(expected_image_after_format(bytes(len(loaded))))) == (kind == "zero")


@needs_program
def test_the_comparison_covers_every_result_code():
    seen = set()
    for start in STARTS:
        for seed in SEEDS:
            img, ops = prepare("mc-formula", seed, start=start)
            for ln in mcd_ref.replay_files(img, ops, f"build/pc/cardtest-work/ref-cover-{start}-{seed}.txt"):
                seen.add(ln.split()[2])
    assert seen == set(mcd_ref.CODES), f"result codes never produced: {sorted(set(mcd_ref.CODES) - seen)}"


@needs_program
@pytest.mark.parametrize("name", sorted(MUTANTS))
def test_a_mutated_reference_no_longer_agrees_with_the_c_core(name):
    rules = dataclasses.replace(DEFAULT, **MUTANTS[name])
    for start in STARTS:
        for seed in SEEDS:
            img, ops = prepare("mc-formula", seed, start=start)
            c_lines = play_c(img, ops, WORK / f"c-mut-{seed}.txt")
            try:
                card = Card(img.read_bytes(), rules)
                ref_lines = mcd_ref.play(card, ops.read_text())
            except (IndexError, KeyError, ValueError):
                return          # a rule that crashes the reference is a difference
            if first_difference(c_lines, ref_lines):
                return
    pytest.fail(f"the comparison does not notice: {name}")


# ---- malformed operation files: a setup error (exit 2) from both programs, nothing run, no output file --------------------------------

MALFORMED = [
    ("create\n", "create takes 2 arguments, got 0"),
    ("fresh\ncreate A\n", "line 2: create takes 2 arguments, got 1"),
    ("find\n", "find takes 1 argument, got 0"),
    ("find A B\n", "find takes 1 argument, got 2"),
    ("first\n", "first takes 1 argument"),
    ("next now\n", "next takes 0 arguments, got 1"),
    ("format x\n", "format takes 0 arguments"),
    ("fresh x y\n", "fresh takes 0 arguments"),
    ("free 1\n", "free takes 0 arguments"),
    ("chain\n", "chain takes 1 argument"),
    ("match A\n", "match takes 2 arguments, got 1"),
    ("read 1 0\n", "read takes 3 arguments, got 2"),
    ("read 1\n", "read takes 3 arguments"),
    ("write 1 0 1\n", "write takes 4 arguments, got 3"),
    ("rsec\n", "rsec takes 1 argument"),
    ("wsec 1\n", "wsec takes 2 arguments, got 1"),
    ("poke 0\n", "poke takes 2 arguments, got 1"),
    ("dirw 1 81 8192 65535 A\n", "dirw takes 6 arguments, got 5"),
    ("dirw\n", "dirw takes 6 arguments, got 0"),
    ("create A 1 2\n", "create takes 2 arguments, got 3"),
    ("create A x\n", "bad number 'x'"),
    ("create A -1\n", "bad number '-1'"),
    ("create A 010\n", "bad number '010'"),
    ("create A 0x\n", "bad number '0x'"),
    ("create A 1.5\n", "bad number '1.5'"),
    ("chain 4294967296\n", "past 0xFFFFFFFF"),
    ("chain 0x100000000\n", "past 0xFFFFFFFF"),
    ("read 1 0 131073\n", "read length 131073 is more than 131072"),
    ("write 1 0 4294967295 1\n", "write length 4294967295 is more than 131072"),
    ("poke 0 5\n", "bad hex bytes '5'"),
    ("poke 0 zz\n", "bad hex bytes 'zz'"),
    ("poke 0 abc\n", "bad hex bytes 'abc'"),
    ("poke 131071 0000\n", "poke past the image"),
    ("poke 0xFFFFFFFF 00\n", "poke past the image"),
    ("dirw 0 81 8192 65535 A 0\n", "dirw frame 0 is not 1..15"),
    ("dirw 16 81 8192 65535 A 0\n", "dirw frame 16 is not 1..15"),
    ("dirw 1 81 8192 65536 A 0\n", "dirw next 65536 is past 0xFFFF"),
    ("dirw 1 81 8192 65535 " + "N" * 21 + " 0\n", "dirw name is longer than 20 characters"),
    ("dirw 1 81 8192 65535 A 256\n", "dirw sum 256 is past 255"),
    ("frobnicate\n", "unknown operation 'frobnicate'"),
    ("fresh\n" + "x" * 600 + "\n", "line 2: line too long"),
    ("fresh # " + "c" * 600 + "\n", "line 1: line too long"),
    ("fresh\tx\x01\n", "bad character 0x01"),
    ("fresh \xe9\n", "bad character 0xe9"),
    ("fresh\x00\n", "bad character 0x00"),
    ("fresh\rfresh\n", "bad character 0x0d"),
    ("# \x07 a comment\n", "bad character 0x07"),
]


def malformed_file(tmp_name, text):
    WORK.mkdir(parents=True, exist_ok=True)
    f = WORK / tmp_name
    f.write_bytes(text.encode("latin-1"))
    return f


@pytest.mark.parametrize("index", range(len(MALFORMED)))
def test_the_reference_refuses_a_malformed_operation_file(index, capsys):
    text, why = MALFORMED[index]
    img = WORK / "zero-refuse.img"
    WORK.mkdir(parents=True, exist_ok=True)
    img.write_bytes(bytes(mcd_ref.CARD_BYTES))
    ops = malformed_file("ops-malformed-ref.txt", text)
    out = WORK / "ref-malformed-out.txt"
    out.unlink(missing_ok=True)
    assert mcd_ref.cli(["replay", str(img), str(ops), "build/pc/cardtest-work/ref-malformed-out.txt"]) == 2
    err = capsys.readouterr().err
    assert "mcd_ref: setup error:" in err and why in err, err
    assert not out.exists()


@needs_program
@pytest.mark.parametrize("index", range(len(MALFORMED)))
def test_the_c_player_refuses_a_malformed_operation_file(index):
    text, why = MALFORMED[index]
    img = WORK / "zero-refuse.img"
    WORK.mkdir(parents=True, exist_ok=True)
    img.write_bytes(bytes(mcd_ref.CARD_BYTES))
    ops = malformed_file("ops-malformed-c.txt", text)
    out = WORK / "c-malformed-out.txt"
    out.unlink(missing_ok=True)
    r = subprocess.run([str(PROGRAM), "--replay", str(img), str(ops), str(out)], capture_output=True, text=True)
    assert r.returncode == 2, (r.returncode, r.stderr)
    assert "pc-cardtest: setup error:" in r.stderr and why in r.stderr, r.stderr
    assert not out.exists()


def test_a_valid_file_with_comments_blanks_and_crlf_is_accepted():
    text = "# a comment\r\n\r\n  fresh   # trailing\r\ncreate A 0x1\nread 1 0 0\n\nfind A"
    assert [op for op, _ in mcd_ref.parse_ops(text)] == ["fresh", "create", "read", "find"]
    assert mcd_ref.parse_ops("") == [] and mcd_ref.parse_ops("\n\n") == []
    assert mcd_ref.parse_ops("x" and "fresh " + "#" * 490)[0][0] == "fresh"       # 496 characters: inside the limit


@needs_program
def test_the_c_player_accepts_the_same_valid_file(tmp_path):
    text = "# a comment\r\n\r\n  fresh   # trailing\r\ncreate A 0x1\nread 1 0 0\n\nfind A"
    img = WORK / "zero-refuse.img"
    WORK.mkdir(parents=True, exist_ok=True)
    img.write_bytes(bytes(mcd_ref.CARD_BYTES))
    ops = malformed_file("ops-valid-crlf.txt", text)
    c_lines = play_c(img, ops, WORK / "c-valid-crlf.txt")
    ref_lines = mcd_ref.replay_files(img, ops, "build/pc/cardtest-work/ref-valid-crlf.txt")
    assert len(c_lines) == 4 and first_difference(c_lines, ref_lines) is None


@needs_program
def test_replay_refuses_bad_setup(tmp_path):
    img, ops = prepare("zero", 0, 5)
    short = WORK / "short.img"
    short.write_bytes(b"x" * 100)
    r = subprocess.run([str(PROGRAM), "--replay", str(short), str(ops), str(WORK / "o.txt")], capture_output=True, text=True)
    assert r.returncode == 2 and "setup error" in r.stderr
    r = subprocess.run([str(PROGRAM), "--replay", str(img), str(WORK / "no-such-ops.txt"), str(WORK / "o.txt")], capture_output=True, text=True)
    assert r.returncode == 2 and "setup error" in r.stderr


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
