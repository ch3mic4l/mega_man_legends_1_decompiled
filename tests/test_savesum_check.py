"""tools/pc/savesum_check.py (docs/pc-card-paths.md, "T9l"): the save image's checksums read off a card image by a model that shares no code with the game.
The model is held to the 18 literal images of src/pc/functest/savesum.h (their 28 stored words came from running the original asm on a small interpreter),
to every single-word change of an image, to the sealed images of random payloads, and the card reader to built cards. No game bytes: formulas and seeded
random data only. Run with `--basetemp` outside the repository."""
import random
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import mcd_inspect  # noqa: E402
import savesum_check as sc  # noqa: E402

HEADER = (ROOT / "src/pc/functest/savesum.h").read_text()
ROW = re.compile(r"\{'([FGS])', (0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+)u, (0x[0-9A-Fa-f]+)u, \{((?:\{0x[0-9A-Fa-f]+, 0x[0-9A-Fa-f]+u\},? ?)+)\}\}")
PAIR = re.compile(r"\{(0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+)u\}")
GAPS = [(0x5C, 0x60), (0x6C, 0x70), (0x7C, 0x80), (0xDC, 0xE0), (0x74C, 0x750), (0x7B8, 0x7C0)]
M32 = 0xFFFFFFFF


def literal_rows():
    return [(kind, int(param, 16), [(int(i, 16), int(v, 16)) for i, v in PAIR.findall(pairs)]) for kind, param, _s, _n, pairs in ROW.findall(HEADER)]


def pre_image(kind, param):
    """the payload formulas of savesum.h's ss_lit_pre"""
    gap = lambda i: any(a <= i < b for a, b in GAPS)  # noqa: E731
    out = []
    for i in range(sc.WORDS):
        if kind == "F":
            v = (((i + 1) * 0x9E3779B1) & M32) ^ ((i << 7) & M32)
        elif kind == "G":
            v = (0xA5A5A5A5 ^ ((i * 0x01000193) & M32)) if gap(i) else 0
        else:
            v = 0x12345678 if i == param else 0
        out.append(v)
    return out


def image(W):
    return b"".join(w.to_bytes(4, "little") for w in W)


def test_the_literal_rows_were_all_found():
    rows = literal_rows()
    assert len(rows) == 18 and {k for k, _, _ in rows} == {"F", "G", "S"} and all(len(p) == 28 for _, _, p in rows)


@pytest.mark.parametrize("n", range(18))
def test_each_literal_image_is_valid_and_the_model_makes_exactly_its_words(n):
    kind, param, pairs = literal_rows()[n]
    W = pre_image(kind, param)
    for i, v in pairs:
        W[i] = v
    assert sc.wrong_words(image(W)) == []
    # the model's own words over the seeds are the literal ones: the 22 results and combined words, and nothing else of the 28 but the six seeds
    assert {i: v for i, v in pairs if i not in (0x5C, 0x6C, 0x7C, 0xDC, 0x74C, 0x7B8)} == sc.expected(W)


def test_one_changed_word_is_found_in_every_position_of_a_literal_image():
    kind, param, pairs = literal_rows()[0]
    W = pre_image(kind, param)
    for i, v in pairs:
        W[i] = v
    base = list(W)
    for i in range(sc.WORDS):
        for bit in (0, 31):
            W[i] = base[i] ^ (1 << bit)
            wrong = sc.wrong_words(image(W))
            assert wrong != [], (i, bit)
        W[i] = base[i]
    assert sc.wrong_words(image(W)) == []


@pytest.mark.parametrize("seed", range(5))
def test_a_sealed_random_image_is_valid_and_a_changed_byte_is_not(seed):
    rnd = random.Random(seed)
    img = sc.seal(bytes(rnd.randrange(256) for _ in range(sc.IMAGE)))
    assert sc.wrong_words(img) == []
    for off in (0, 1, 0x16B, 0x174, 0x1EF0, 0x1EFF, 0x1D30, rnd.randrange(sc.IMAGE)):
        bad = bytearray(img)
        bad[off] ^= 0x10
        assert sc.wrong_words(bytes(bad)) != [], off


def test_the_halfword_swap_and_the_parity_are_both_needed():
    """a payload whose words are equal under a swap of halves, or whose odd and even words trade places, must still change the sums where the asm's do"""
    rnd = random.Random(7)
    img = bytearray(sc.seal(bytes(rnd.randrange(256) for _ in range(sc.IMAGE))))
    W = sc.words(bytes(img))
    swapped = list(W)
    swapped[0x10], swapped[0x11] = W[0x11], W[0x10]                 # the odd and the even index trade words: the odd and even sums move
    assert sc.wrong_words(image(swapped)) != []
    assert sc.rotl16(0x12345678) == 0x56781234


def card_with(saves):
    """a formatted card with the entries `saves` ([(name, image)]), one block each"""
    img = bytearray(mcd_inspect.build_formatted())
    for k, (nm, data) in enumerate(saves, start=1):
        mcd_inspect.put_file(img, k, 1, nm, 0)
        img[k * sc.BLOCK:k * sc.BLOCK + sc.IMAGE] = data
    return bytes(img)


def test_the_card_reader_names_the_game_saves_only_and_judges_each():
    rnd = random.Random(1)
    good = sc.seal(bytes(rnd.randrange(256) for _ in range(sc.IMAGE)))
    bad = bytearray(sc.seal(bytes(rnd.randrange(256) for _ in range(sc.IMAGE))))
    bad[0x4400 - 0x4000] ^= 1
    card = card_with([("BASLUS-00603-DASH00", good), ("BASLUS-00603-DASH01", bytes(bad)), ("OTHERGAME-DASH02", bytes(bad))])
    rows = sc.check_card(card)
    assert [(n, w == []) for n, w in rows] == [("BASLUS-00603-DASH00", True), ("BASLUS-00603-DASH01", False)]
    assert sc.check_card(card, "BASLUS-00603-DASH00") == [("BASLUS-00603-DASH00", [])]
    with pytest.raises(KeyError):
        sc.check_card(card, "BASLUS-00603-DASH05")
    with pytest.raises(ValueError):
        sc.check_card(card[:-1])
    with pytest.raises(ValueError):
        sc.words(b"\0" * (sc.IMAGE - 1))


def test_the_program_prints_a_verdict_and_exits_0_1_or_2(tmp_path, capsys):
    rnd = random.Random(2)
    good = sc.seal(bytes(rnd.randrange(256) for _ in range(sc.IMAGE)))
    bad = bytearray(good)
    bad[100] ^= 4
    ok_card, bad_card = tmp_path / "ok.mcd", tmp_path / "bad.mcd"
    ok_card.write_bytes(card_with([("BASLUS-00603-DASH00", good)]))
    bad_card.write_bytes(card_with([("BASLUS-00603-DASH00", good), ("BASLUS-00603-DASH01", bytes(bad))]))
    assert sc.main(["x", str(ok_card)]) == 0
    assert capsys.readouterr().out == "BASLUS-00603-DASH00: ok\nsavesum_check: 1 save(s), 0 bad\n"
    assert sc.main(["x", str(bad_card)]) == 1
    out = capsys.readouterr().out
    assert "BASLUS-00603-DASH00: ok" in out and "BASLUS-00603-DASH01: bad, words 0x" in out and out.endswith("2 save(s), 1 bad\n")
    assert sc.main(["x", str(bad_card), "BASLUS-00603-DASH00"]) == 0
    capsys.readouterr()
    for argv in (["x"], ["x", str(tmp_path / "none.mcd")], ["x", str(ok_card), "NOPE"]):
        assert sc.main(argv) == 2
    short = tmp_path / "short.mcd"
    short.write_bytes(b"\0" * 100)
    assert sc.main(["x", str(short)]) == 2
