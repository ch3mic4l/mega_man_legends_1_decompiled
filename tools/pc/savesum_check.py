#!/usr/bin/env python3
"""The save image's checksums, checked on a memory-card image (docs/pc-card-paths.md, "T9l"). Facts only: verdicts and word indices, never a data byte.

    .venv/bin/python tools/pc/savesum_check.py FILE.mcd           every game save of the card (the entries named BASLUS-00603-*): ok / bad
    .venv/bin/python tools/pc/savesum_check.py FILE.mcd NAME      the one entry NAME

A save is the first 0x1F00 bytes of the first block of its entry (the 0x7C0 little-endian words of the game's save ring `D_800B5DB0`): six blocks of words, each with its
seed word and three result words after it, and four combined words at the end (what `func_80065384` writes and `Save_image_check` checks; the production C is
`Save_sum_*` in src/main/game_80064060.c). The model below is written from `src/pc/functest/savesum.h` (itself the asm's order and bounds, checked against 18
images made by running the original asm), and shares no code with the game. Exit 0: every save checked is valid; 1: one is not; 2: usage, an unreadable or
not 131,072-byte file, no such entry.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

WORDS = 0x7C0
IMAGE = WORDS * 4
BLOCK = 8192
FRAME = 128
M32 = 0xFFFFFFFF

# (first word of the block, its seed word S, the head of the first result, a, b): the first result is head + s10 with the head S, ~S or S ^ constant, the second
# (S ^ a) + s14 and the third (S ^ b) + s18; s10 sums the halfword-swapped words, s14 and s18 the words xor (S + index) over the odd and the even indices
BLOCKS = [
    (0x00, 0x5C, "S", 0xE1E1E1E1, 0x57575757),
    (0x60, 0x6C, "~S", 0x33333333, 0xCCCCCCCC),
    (0x70, 0x7C, 0x69696969, 0x2B2B2B2B, 0xB8B8B8B8),
    (0x80, 0xDC, "S", 0x1E1E1E1E, 0x75757575),
    (0xE0, 0x74C, "~S", 0x33333333, 0xCCCCCCCC),
    (0x750, 0x7B8, 0x96969696, 0xB2B2B2B2, 0x8B8B8B8B),
]


def rotl16(w):
    return ((w << 16) | (w >> 16)) & M32


def block_results(W, first, seed_idx, kind, a, b):
    S = W[seed_idx]
    s10 = s14 = s18 = 0
    for i in range(first, seed_idx):
        s10 = (s10 + rotl16(W[i])) & M32
        if i & 1:
            s14 = (s14 + (W[i] ^ ((S + i) & M32))) & M32
        else:
            s18 = (s18 + (W[i] ^ ((S + i) & M32))) & M32
    head = S if kind == "S" else (~S & M32) if kind == "~S" else S ^ kind
    return ((head + s10) & M32, ((S ^ a) + s14) & M32, ((S ^ b) + s18) & M32)


def combined(W):
    a = (((W[0x5D] + W[0x6D]) & M32 ^ W[0x5C]) + ((W[0x7D] + W[0xDD]) & M32 ^ W[0x7C]) + ((W[0x74D] + W[0x7B9]) & M32 ^ W[0x74C])) & M32
    b = (((W[0x5E] + W[0x6E]) & M32 ^ W[0x6C]) + ((W[0x7E] + W[0xDE]) & M32 ^ W[0xDC]) + ((W[0x74E] + W[0x7BA]) & M32 ^ W[0x7B8])) & M32
    c = (((W[0x5F] + W[0x6F]) & M32 ^ W[0x5C]) + ((W[0x7F] + W[0xDF]) & M32 ^ W[0x6C]) + ((W[0x74F] + W[0x7BB]) & M32 ^ W[0x7C])) & M32
    return a, b, c, (~a + (b ^ 0xAAAAAAAA) + (c ^ 0x55555555)) & M32


def words(image):
    if len(image) != IMAGE:
        raise ValueError("a save image is 0x1F00 bytes")
    return [int.from_bytes(image[4 * i:4 * i + 4], "little") for i in range(WORDS)]


def expected(W):
    """{word index: the value the pack stores there} for the 18 results and the 4 combined words, from the seeds and payload words of W"""
    out = {}
    for first, seed_idx, kind, a, b in BLOCKS:
        for k, v in enumerate(block_results(W, first, seed_idx, kind, a, b)):
            out[seed_idx + 1 + k] = v
    W2 = list(W)
    for i, v in out.items():
        W2[i] = v
    ca, cb, cc, cd = combined(W2)
    out.update({0x7BD: ca, 0x7BE: cb, 0x7BF: cc, 0x7BC: cd})
    return out


def wrong_words(image):
    """the indices of the stored result and combined words that differ from the recomputation (empty: a valid image)"""
    W = words(image)
    return sorted(i for i, v in expected(W).items() if W[i] != v)


def seal(image):
    """the image with its 18 results and 4 combined words computed over its payload words and seed words (a test's way to make a valid one)"""
    W = words(image)
    for i, v in expected(W).items():
        W[i] = v
    return b"".join(w.to_bytes(4, "little") for w in W)


def entries(card):
    """[(name, first block)] of the first blocks of the directory (frames 1..15)"""
    out = []
    for k in range(1, 16):
        fr = card[k * FRAME:(k + 1) * FRAME]
        if int.from_bytes(fr[0:4], "little") == 0x51:
            out.append((fr[10:30].split(b"\0")[0].decode("ascii", "replace"), k))
    return out


def check_card(card, name=None):
    """[(entry name, wrong word indices)] for the game saves of the card (or the one entry `name`)"""
    if len(card) != 16 * BLOCK:
        raise ValueError("a card image is 131,072 bytes")
    found = [(n, k) for n, k in entries(card) if (n == name if name else n.startswith("BASLUS-00603-"))]
    if name and not found:
        raise KeyError(name)
    return [(n, wrong_words(card[k * BLOCK:k * BLOCK + IMAGE])) for n, k in found]


def main(argv):
    if len(argv) not in (2, 3):
        sys.stderr.write(__doc__)
        return 2
    try:
        card = Path(argv[1]).read_bytes()
        rows = check_card(card, argv[2] if len(argv) == 3 else None)
    except (OSError, ValueError, KeyError) as e:
        sys.stderr.write("savesum_check: %s\n" % (e if not isinstance(e, KeyError) else "no entry " + str(e)))
        return 2
    bad = 0
    for n, wrong in rows:
        if wrong:
            bad += 1
            print("%s: bad, words %s" % (n, " ".join("0x%X" % i for i in wrong)))
        else:
            print("%s: ok" % n)
    print("savesum_check: %d save(s), %d bad" % (len(rows), bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
