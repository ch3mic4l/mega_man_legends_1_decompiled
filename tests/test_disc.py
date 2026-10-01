"""tools/disc/cdsector.py (EDC/ECC), patch_image.py and verify.py on synthetic images (no game data),
plus a round trip over sectors of the user's image when it is present."""
import os
import random
import struct
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "disc"))
import cdsector  # noqa: E402
import patch_image  # noqa: E402
import verify  # noqa: E402

BASE_BIN = ROOT / "disks" / "us" / "MML.bin"
needs_disc = pytest.mark.skipif(not BASE_BIN.exists(), reason="run `make extract`")


# --- reference implementations, written separately from cdsector's tables -------------------------

def gf_mul(a, b):
    """GF(2^8) product, x^8+x^4+x^3+x^2+1, shift-and-add."""
    r = 0
    for _ in range(8):
        if b & 1:
            r ^= a
        a = (a << 1) ^ (0x11D if a & 0x80 else 0)
        b >>= 1
    return r


def gf_pow2(n):
    r = 1
    for _ in range(n):
        r = gf_mul(r, 2)
    return r


def syndromes_ok(symbols):
    """Both parity checks of a codeword (list of bytes): sum = 0 and sum c_i * 2^(N-1-i) = 0."""
    n = len(symbols)
    s0 = s1 = 0
    for i, c in enumerate(symbols):
        s0 ^= c
        s1 ^= gf_mul(c, gf_pow2(n - 1 - i))
    return s0 == 0 and s1 == 0


def polymul_gf2(a, b):
    r = 0
    while b:
        if b & 1:
            r ^= a
        a <<= 1
        b >>= 1
    return r


def bit_reverse(v, bits):
    return int(format(v, f"0{bits}b")[::-1], 2)


def reference_edc(data):
    """Bit-serial CRC-32 with the ECMA-130 polynomial (x^16+x^15+x^2+1)(x^16+x^2+x+1), LSB first."""
    poly = polymul_gf2(0x18005, 0x10007) & 0xFFFFFFFF  # the x^32 term is implicit
    assert poly == 0x8001801B
    rpoly = bit_reverse(poly, 32)
    crc = 0
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ rpoly if crc & 1 else crc >> 1
    return crc


def form1_sector(rng, lba=150, submode=0x08):
    s = bytearray(cdsector.SYNC) + bytes([0, 2, lba % 75, 2]) + bytes([1, 1, submode, 0]) * 2
    s += bytes(rng.randrange(256) for _ in range(2048)) + bytes(cdsector.SECTOR - len(s) - 2048)
    return s


# --- EDC / ECC ---------------------------------------------------------------------------------

def test_edc_matches_the_bit_serial_reference():
    rng = random.Random(1)
    for n in (4, 8, 2056):
        data = bytes(rng.randrange(256) for _ in range(n))
        assert cdsector.edc(data) == reference_edc(data)
    assert cdsector.edc(bytes(2056)) == 0


def test_a_zero_sector_has_zero_edc_and_ecc():
    s = bytearray(cdsector.SECTOR)
    cdsector.encode_form1(s)
    assert s == bytes(cdsector.SECTOR)


def codewords(s):
    """The 86 P and 52 Q codewords of an encoded sector, as symbol lists (header taken as zero)."""
    w = bytes(4) + bytes(s[16:2248])
    for i in range(86):  # 24 data bytes of a column (stride 86), then its two parity bytes
        yield [w[86 * r + i] for r in range(24)] + [s[2076 + i], s[2076 + 86 + i]]
    for m in range(52):
        yield [w[(86 * (m >> 1) + (m & 1) + 88 * j) % 2236] for j in range(43)] + [s[2248 + m], s[2248 + 52 + m]]


def test_encoded_sectors_satisfy_the_parity_checks_of_both_codes():
    rng = random.Random(2)
    for _ in range(3):
        s = cdsector.encode_form1(form1_sector(rng))
        assert all(syndromes_ok(c) for c in codewords(s))


def test_a_flipped_data_bit_breaks_the_parity_checks():
    s = cdsector.encode_form1(form1_sector(random.Random(3)))
    s[500] ^= 0x10
    assert not all(syndromes_ok(c) for c in codewords(s))


def test_the_header_address_does_not_enter_the_ecc():
    a = cdsector.encode_form1(form1_sector(random.Random(4), lba=10))
    b = bytearray(a)
    b[12:15] = bytes([0x12, 0x34, 0x56])
    cdsector.encode_form1(b)
    assert b[16:] == a[16:] and b[12:15] != a[12:15]


def test_encoding_keeps_sync_header_and_subheader():
    s = form1_sector(random.Random(5))
    out = cdsector.encode_form1(bytearray(s))
    assert out[:24] == s[:24] and out[24:2072] == s[24:2072]


def test_form1_detection():
    s = form1_sector(random.Random(6))
    assert cdsector.is_form1(s)
    s[18] |= 0x20
    assert not cdsector.is_form1(s)


@needs_disc
def test_real_sectors_are_reproduced_from_their_user_data():
    rng = random.Random(7)
    checked = 0
    with open(BASE_BIN, "rb") as f:
        for lba in [16, 17, 18, 23, 24, 172, 575, 600, *rng.sample(range(207145), 150)]:
            f.seek(lba * cdsector.SECTOR)
            s = bytearray(f.read(cdsector.SECTOR))
            if not cdsector.is_form1(s):
                continue
            assert bytes(cdsector.encode_form1(bytearray(s))) == bytes(s), f"LBA {lba}"
            checked += 1
    assert checked > 30


# --- patch_image on a synthetic disc -----------------------------------------------------------

def iso_record(name, lba, size, is_dir=False):
    ident = name.encode()
    rec = bytearray(33 + len(ident))
    rec[0] = len(rec) + (len(rec) & 1)
    rec += bytes(rec[0] - len(rec))
    struct.pack_into("<I", rec, 2, lba)
    struct.pack_into("<I", rec, 10, size)
    rec[25] = 2 if is_dir else 0
    rec[32] = len(ident)
    rec[33:33 + len(ident)] = ident
    return bytes(rec)


def make_disc(tmp_path, form2_at=None):
    """A 40-sector image: PVD at 16, root directory at 18 holding DAT/{A.BIN (2 sectors, LBA 22),
    B.BIN (100 bytes, LBA 24)} and a top-level EXE.EXE (LBA 26, 3 sectors); junk elsewhere.
    Returns (cfg, base path, xml path, built dir, dict of the original sectors)."""
    rng = random.Random(9)
    sectors = {lba: cdsector.encode_form1(form1_sector(rng, lba, 0x08 if lba % 2 else 0x00)) for lba in range(40)}
    pvd = bytearray(2048)
    pvd[0:6] = b"\x01CD001"
    pvd[156:190] = iso_record("\0", 18, 2048, True)[:34]
    dat = iso_record("DAT", 19, 2048, True)
    root = iso_record("\0", 18, 2048, True) + iso_record("\1", 18, 2048, True) + dat + iso_record("EXE.EXE;1", 26, 3 * 2048)
    datdir = (iso_record("\0", 19, 2048, True) + iso_record("\1", 18, 2048, True)
              + iso_record("A.BIN;1", 22, 2 * 2048) + iso_record("B.BIN;1", 24, 100))
    for lba, content in ((16, pvd), (18, root), (19, datdir)):
        s = sectors[lba]
        s[24:2072] = content.ljust(2048, b"\0")
        cdsector.encode_form1(s)
    if form2_at is not None:
        sectors[form2_at][18] = sectors[form2_at][22] = 0x20
    image = b"".join(bytes(sectors[lba]) for lba in range(40))
    disks = tmp_path / "disks"  # the protected source directory: outputs go elsewhere
    disks.mkdir()
    base = disks / "MML.bin"
    base.write_bytes(image)
    base.with_suffix(".cue").write_text('FILE "MML.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    xml = tmp_path / "disc.xml"
    xml.write_text('<iso_project><track type="data"><directory_tree offs="18">'
                   '<file name="EXE.EXE" source="disc/EXE.EXE" type="data" offs="26"/>'
                   '<dir name="DAT" source="disc/DAT" offs="19">'
                   '<file name="A.BIN" source="disc/DAT/A.BIN" type="data" offs="22"/>'
                   '<file name="B.BIN" source="disc/DAT/B.BIN" type="data" offs="24"/>'
                   '</dir></directory_tree></track></iso_project>')
    build = tmp_path / "build"
    (build / "disc" / "DAT").mkdir(parents=True)
    chd = disks / "MML.chd"
    chd.write_bytes(b"synthetic chd")
    cfg = {"bin": str(base), "chd": str(chd), "cue": str(base.with_suffix(".cue")), "sector_size": cdsector.SECTOR}
    return cfg, base, xml, build, sectors


def built(build, rng):
    files = {"disc/DAT/A.BIN": bytes(rng.randrange(256) for _ in range(2 * 2048)),
             "disc/DAT/B.BIN": bytes(rng.randrange(256) for _ in range(100)),
             "EXE.EXE": bytes(rng.randrange(256) for _ in range(3 * 2048))}
    for rel, data in files.items():
        (build / rel).write_bytes(data)
    return files, [str(build / rel) for rel in files]


def test_patch_writes_user_data_and_regenerates_edc_ecc(tmp_path):
    cfg, base, xml, build, orig = make_disc(tmp_path)
    files, paths = built(build, random.Random(10))
    before = base.read_bytes()
    out = tmp_path / "out" / "MML.bin"
    n_files, n_sectors = patch_image.patch(cfg, paths, out, xml, build, jobs=2)
    assert (n_files, n_sectors) == (3, 2 + 1 + 3)
    assert base.read_bytes() == before  # the base image is only read
    img = out.read_bytes()
    assert len(img) == len(before)
    sector = lambda lba: bytearray(img[lba * 2352:(lba + 1) * 2352])  # noqa: E731
    for lba, data in ((22, files["disc/DAT/A.BIN"][:2048]), (23, files["disc/DAT/A.BIN"][2048:]),
                      (24, files["disc/DAT/B.BIN"].ljust(2048, b"\0")), (26, files["EXE.EXE"][:2048])):
        s = sector(lba)
        assert s[24:2072] == data
        assert s[:24] == orig[lba][:24]  # sync, header and subheader stay
        assert cdsector.encode_form1(bytearray(s)) == s  # EDC/ECC are those of the new data
    for lba in set(range(40)) - {22, 23, 24, 26, 27, 28}:
        assert sector(lba) == orig[lba]  # everything else is copied unchanged
    assert out.with_suffix(".cue").read_text() == base.with_suffix(".cue").read_text()


def test_patch_rewrites_edc_ecc_even_when_the_data_is_unchanged(tmp_path):
    cfg, base, xml, build, orig = make_disc(tmp_path)
    a = bytearray(orig[22])  # damage the stored EDC/ECC of one sector of A.BIN in the base image
    a[2072] ^= 0xFF
    a[2300] ^= 0xFF
    raw = bytearray(base.read_bytes())
    raw[22 * 2352:23 * 2352] = a
    base.write_bytes(raw)
    files = {"disc/DAT/A.BIN": bytes(orig[22][24:2072]) + bytes(orig[23][24:2072])}
    (build / "disc/DAT/A.BIN").write_bytes(files["disc/DAT/A.BIN"])
    out = tmp_path / "MML.out.bin"
    patch_image.patch(cfg, [str(build / "disc/DAT/A.BIN")], out, xml, build, jobs=1)
    assert out.read_bytes()[22 * 2352:24 * 2352] == bytes(orig[22]) + bytes(orig[23])


def test_a_larger_file_is_refused_naming_the_gate(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    (build / "disc/DAT/A.BIN").write_bytes(bytes(2 * 2048 + 1))
    with pytest.raises(patch_image.DiscError, match=r"A\.BIN.*D7"):
        patch_image.patch(cfg, [str(build / "disc/DAT/A.BIN")], tmp_path / "o.bin", xml, build, jobs=1)
    assert sorted(p.name for p in tmp_path.glob("o.bin*")) == []  # neither the output nor a leftover temp file


def test_a_smaller_file_is_refused(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    (build / "disc/DAT/A.BIN").write_bytes(bytes(2048))
    with pytest.raises(patch_image.DiscError, match="directory record"):
        patch_image.patch(cfg, [str(build / "disc/DAT/A.BIN")], tmp_path / "o.bin", xml, build, jobs=1)


def test_a_file_that_is_not_on_the_disc_is_refused(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    (build / "disc/DAT/C.BIN").write_bytes(bytes(10))
    with pytest.raises(patch_image.DiscError, match="not in disc.xml"):
        patch_image.patch(cfg, [str(build / "disc/DAT/C.BIN")], tmp_path / "o.bin", xml, build, jobs=1)


def test_a_form2_sector_in_an_extent_is_refused_naming_the_lba(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path, form2_at=23)
    _, paths = built(build, random.Random(11))
    with pytest.raises(patch_image.DiscError, match="LBA 23 is not a Mode 2 Form 1"):
        patch_image.patch(cfg, paths, tmp_path / "o.bin", xml, build, jobs=1)


def test_a_disc_xml_that_disagrees_with_the_directory_is_refused(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    xml.write_text(xml.read_text().replace('offs="22"', 'offs="21"'))
    _, paths = built(build, random.Random(12))
    with pytest.raises(patch_image.DiscError, match="LBA 21"):
        patch_image.patch(cfg, paths, tmp_path / "o.bin", xml, build, jobs=1)


def test_the_output_may_not_be_the_base_image(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    _, paths = built(build, random.Random(13))
    with pytest.raises(patch_image.DiscError, match="protected"):
        patch_image.patch(cfg, paths, base, xml, build, jobs=1)


class Protected:
    """The synthetic protected files (BIN, CHD, source cue) and a check that nothing wrote to them."""

    def __init__(self, cfg):
        self.paths = [Path(cfg[k]) for k in ("bin", "chd", "cue")]
        self.before = [(p.read_bytes(), p.stat().st_ino) for p in self.paths]

    def assert_unchanged(self):
        assert [(p.read_bytes(), p.stat().st_ino) for p in self.paths] == self.before


def refused(tmp_path, out, *, protect=True):
    """Run patch on a fresh synthetic disc with `out(cfg, tmp_path)` as the output; return the outcome
    (exception or None) with the protected files checked afterwards."""
    cfg, base, xml, build, _ = make_disc(tmp_path)
    _, paths = built(build, random.Random(14))
    guard = Protected(cfg)
    dest = out(cfg, tmp_path)
    try:
        patch_image.patch(cfg, paths, dest, xml, build, jobs=1)
        outcome = None
    except patch_image.DiscError as e:
        outcome = e
    guard.assert_unchanged()
    return outcome, dest, cfg


def test_the_chd_is_refused_as_the_output(tmp_path):
    err, dest, cfg = refused(tmp_path, lambda cfg, tp: Path(cfg["chd"]))
    assert err and "protected" in str(err)
    assert not list(tmp_path.glob("*.tmp"))


@pytest.mark.parametrize("alias", ["dotdot", "symlink", "hardlink", "symlink_to_symlink"])
def test_an_alias_of_the_bin_or_chd_is_refused_as_the_output(tmp_path, alias):
    for key in ("bin", "chd"):
        sub = tmp_path / key
        sub.mkdir()

        def out(cfg, tp, key=key, sub=sub):
            target = Path(cfg[key])
            if alias == "dotdot":
                (sub / "d").mkdir()
                return sub / "d" / ".." / "disks" / target.name
            dest = sub / "MML.out"
            if alias == "symlink":
                dest.symlink_to(target)
            elif alias == "symlink_to_symlink":
                (sub / "mid").symlink_to(target)
                dest.symlink_to(sub / "mid")
            else:
                os.link(target, dest)
            return dest

        err, dest, cfg = refused(sub, out)
        assert err and "protected" in str(err), (alias, key)
        assert not list(sub.glob("*.tmp"))


@pytest.mark.parametrize("key", ["bin", "chd", "cue"])
@pytest.mark.parametrize("link", ["symlink", "hardlink"])
def test_a_cue_path_that_is_a_link_to_a_protected_file_is_refused_before_any_write(tmp_path, key, link):
    def out(cfg, tp):
        (tp / "out").mkdir()
        cue = tp / "out" / "MML.cue"
        if link == "symlink":
            cue.symlink_to(cfg[key])
        else:
            os.link(cfg[key], cue)
        return tp / "out" / "MML.bin"

    err, dest, cfg = refused(tmp_path, out)
    assert err and "protected" in str(err)
    assert not dest.exists() and not list(dest.parent.glob("*.tmp"))


def test_the_source_cue_is_refused_as_the_derived_cue_destination(tmp_path):
    err, dest, cfg = refused(tmp_path, lambda cfg, tp: Path(cfg["cue"]).with_name("MML.other"))  # .cue next to it is the source cue
    assert err and "protected" in str(err)
    assert not dest.exists()


class SourceDir:
    """Everything in the synthetic source directory (names and bytes) and in the tree around it: a refusal
    must leave both exactly as they were (no new file, temporary file or directory)."""

    def __init__(self, tmp_path, cfg):
        (Path(cfg["bin"]).parent / "notes.txt").write_bytes(b"unrelated")
        (Path(cfg["bin"]).parent / "rebuilt.bin").write_bytes(b"an existing file that must survive")
        self.root = tmp_path
        self.before = self.snapshot()

    def snapshot(self):
        return {str(p.relative_to(self.root)): (p.read_bytes() if p.is_file() and not p.is_symlink() else None)
                for p in sorted(self.root.rglob("*")) if p.name != "build" and "build" not in p.relative_to(self.root).parts}

    def assert_untouched(self):
        assert self.snapshot() == self.before


def run_in_source_dir(tmp_path, out):
    """Patch with `out(source_dir, tmp_path)` as the output; return (error, cfg); the tree must be unchanged."""
    cfg, base, xml, build, _ = make_disc(tmp_path)
    _, paths = built(build, random.Random(17))
    dest = out(base.parent, tmp_path)  # may create the test's own symlinks: before the snapshot
    guard = SourceDir(tmp_path, cfg)
    try:
        patch_image.patch(cfg, paths, dest, xml, build, jobs=1)
        err = None
    except patch_image.DiscError as e:
        err = e
    guard.assert_untouched()
    return err, cfg


def test_an_output_in_the_source_directory_is_refused_before_any_write(tmp_path):
    err, _ = run_in_source_dir(tmp_path, lambda src, tp: src / "rebuilt.bin")  # replaces an existing file otherwise
    assert err and "protected" in str(err)


def test_an_output_in_a_new_subdirectory_of_the_source_directory_is_refused_before_any_mkdir(tmp_path):
    err, _ = run_in_source_dir(tmp_path, lambda src, tp: src / "new-output" / "deeper" / "MML.bin")
    assert err and "protected" in str(err)
    assert not (tmp_path / "disks" / "new-output").exists()


def test_a_directory_symlink_alias_of_the_source_directory_is_refused(tmp_path):
    def out(src, tp):
        (tp / "alias").symlink_to(src, target_is_directory=True)
        return tp / "alias" / "rebuilt.bin"

    err, _ = run_in_source_dir(tmp_path, out)
    assert err and "protected" in str(err)


def test_a_symlinked_alias_of_a_new_subdirectory_is_refused_before_any_mkdir(tmp_path):
    def out(src, tp):
        (tp / "alias").symlink_to(src, target_is_directory=True)
        return tp / "alias" / "fresh" / "MML.bin"

    err, _ = run_in_source_dir(tmp_path, out)
    assert err and "protected" in str(err)
    assert not (tmp_path / "disks" / "fresh").exists()


def test_a_dotdot_path_into_the_source_directory_is_refused_and_makes_no_directory(tmp_path):
    # tp/nope/../disks/x/MML.bin: `nope` does not exist, so a recursive mkdir of the raw path would create
    # tp/nope; the resolved path is tp/disks/x/MML.bin, in the source directory.
    err, _ = run_in_source_dir(tmp_path, lambda src, tp: tp / "nope" / ".." / "disks" / "x" / "MML.bin")
    assert err and "protected" in str(err)
    assert not (tmp_path / "nope").exists()


def test_dotdot_cannot_make_directories_outside_the_resolved_output(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    _, paths = built(build, random.Random(18))
    out = tmp_path / "made" / "a" / ".." / "b" / "MML.bin"
    patch_image.patch(cfg, paths, out, xml, build, jobs=1)
    assert (tmp_path / "made" / "b" / "MML.bin").exists()
    assert not (tmp_path / "made" / "a").exists()


def test_a_sibling_directory_with_a_shared_name_prefix_is_allowed(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    _, paths = built(build, random.Random(19))
    out = tmp_path / "disks-out" / "MML.bin"
    patch_image.patch(cfg, paths, out, xml, build, jobs=1)
    assert out.exists()


def test_the_output_bin_and_cue_may_not_be_one_file(tmp_path):
    err, dest, cfg = refused(tmp_path, lambda cfg, tp: tp / "out.cue")
    assert err


@pytest.mark.parametrize("link", ["symlink", "hardlink"])
def test_existing_links_at_the_outputs_are_replaced_never_written_through(tmp_path, link):
    """Links to unprotected files: the destination entry is replaced by a regular file, the link target stays."""
    cfg, base, xml, build, _ = make_disc(tmp_path)
    _, paths = built(build, random.Random(15))
    guard = Protected(cfg)
    out_dir = tmp_path / "out"
    out_dir.mkdir()
    victims = {}
    for name in ("MML.bin", "MML.cue"):
        victim = tmp_path / f"victim-{name}"
        victim.write_bytes(b"precious " + name.encode())
        victims[name] = victim
        if link == "symlink":
            (out_dir / name).symlink_to(victim)
        else:
            os.link(victim, out_dir / name)
    patch_image.patch(cfg, paths, out_dir / "MML.bin", xml, build, jobs=1)
    guard.assert_unchanged()
    for name, victim in victims.items():
        assert victim.read_bytes() == b"precious " + name.encode()
        assert not (out_dir / name).is_symlink() and (out_dir / name).stat().st_ino != victim.stat().st_ino
    assert (out_dir / "MML.bin").stat().st_size == base.stat().st_size
    assert (out_dir / "MML.cue").read_text() == base.with_suffix(".cue").read_text()
    assert not list(out_dir.glob("*.tmp"))


def test_a_predictable_tmp_symlink_is_not_followed(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    _, paths = built(build, random.Random(16))
    victim = tmp_path / "victim"
    victim.write_bytes(b"precious")
    (tmp_path / "MML.out.bin.tmp").symlink_to(victim)
    (tmp_path / "MML.out.cue.tmp").symlink_to(victim)
    patch_image.patch(cfg, paths, tmp_path / "MML.out.bin", xml, build, jobs=1)
    assert victim.read_bytes() == b"precious"


def test_a_failed_run_leaves_no_temp_file_and_no_output(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    (build / "disc/DAT/A.BIN").write_bytes(bytes(2 * 2048 + 1))
    with pytest.raises(patch_image.DiscError):
        patch_image.patch(cfg, [str(build / "disc/DAT/A.BIN")], tmp_path / "out" / "MML.bin", xml, build, jobs=1)
    assert list((tmp_path / "out").iterdir()) == []


def test_protected_paths_come_from_the_config():
    real = yaml.safe_load((patch_image.ROOT / "config" / "disc.us.yaml").read_text())
    got = patch_image.protected_paths(real)
    assert got == [patch_image.ROOT / real["bin"], patch_image.ROOT / real["chd"], patch_image.ROOT / real["cue"]]
    assert got[1].suffix == ".chd"


def test_iso_walk_lists_the_synthetic_tree(tmp_path):
    _, base, _, _, _ = make_disc(tmp_path)
    with open(base, "rb") as f:
        assert patch_image.iso_files(f, 2352) == {"DAT/A.BIN": (22, 4096), "DAT/B.BIN": (24, 100), "EXE.EXE": (26, 6144)}


def test_verify_names_the_files_of_differing_sectors(tmp_path):
    cfg, base, xml, build, _ = make_disc(tmp_path)
    cfg = {**cfg, "track1_sectors": 40}
    files, paths = built(build, random.Random(14))
    out = tmp_path / "o.bin"
    patch_image.patch(cfg, paths, out, xml, build, jobs=1)
    lines = verify.differing_sectors(cfg, out)
    assert "sectors 22..23 differ from the original: DAT/A.BIN" in lines
    assert "sectors 24..24 differ from the original: DAT/B.BIN" in lines
    assert any("EXE.EXE" in l for l in lines)
    assert verify.differing_sectors(cfg, base) == []


def test_the_real_check_files_track_1_config_is_consistent():
    cfg = yaml.safe_load((ROOT / "config" / "disc.us.yaml").read_text())
    assert cfg["bin_sectors"] * cfg["sector_size"] > cfg["track1_sectors"] * cfg["sector_size"]
    assert cfg["bin_sectors"] - cfg["track1_sectors"] == 15750


@pytest.mark.parametrize("chunk", [1, 3, 4, 100])
def test_check_bin_hashes_track_1_and_the_whole_image_in_one_pass(tmp_path, monkeypatch, chunk):
    import hashlib
    monkeypatch.setattr(verify, "CHUNK_SECTORS", chunk)
    image = bytes(range(256)) * 2 + bytes(64)  # 8 sectors of 80 bytes: track 1 is the first 6
    path = tmp_path / "i.bin"
    path.write_bytes(image[:80 * 6] + bytes(160))
    cfg = {"bin": str(path), "sector_size": 80, "bin_sectors": 8, "track1_sectors": 6,
           "bin_sha1": hashlib.sha1(path.read_bytes()).hexdigest(),
           "track1_sha1": hashlib.sha1(image[:80 * 6]).hexdigest()}
    assert all(ok for ok, _ in verify.check_bin(cfg)), verify.check_bin(cfg)
    path.write_bytes(image[:80 * 6 - 1] + b"\xff" + bytes(160))
    ok = [ok for ok, _ in verify.check_bin(cfg)]
    assert ok == [True, False, False, True]


def test_patch_image_matches_built_files_under_the_build_dir_option(tmp_path, monkeypatch):
    """`--build-dir` (a second build tree) is what the built files' paths are taken relative to, and the default
    output goes into it; without the option it is build/<version> as before."""
    seen = []
    monkeypatch.setattr(patch_image, "patch",
                        lambda cfg, files, out, xml, build_dir, **kw: seen.append((files, out, build_dir)) or (1, 1))
    assert patch_image.main(["--version", "us", "x"]) == 0
    assert patch_image.main(["--version", "us", "--build-dir", "build/us-alt", "x"]) == 0
    assert patch_image.main(["--version", "us", "--build-dir", "build/us-alt", "-o", str(tmp_path / "o.bin"), "x"]) == 0
    assert seen[0][1:] == (patch_image.ROOT / "build/us/MML.bin", patch_image.ROOT / "build/us")
    assert seen[1][1:] == (patch_image.ROOT / "build/us-alt/MML.bin", patch_image.ROOT / "build/us-alt")
    assert seen[2][1:] == (tmp_path / "o.bin", patch_image.ROOT / "build/us-alt")
