"""EDC and ECC of CD-ROM XA Mode 2 Form 1 sectors, written from the published definitions.

Sources (public standards, nothing copied from an implementation):
  - ECMA-130 (2nd ed., 1996), "Data interchange on read-only 120 mm optical data disks (CD-ROM)":
    clause 14 (sector layout), clause 14.3 / annex A (EDC), annex A / clause 14.5 (ECC: the P and Q
    Reed-Solomon codes over GF(2^8), primitive polynomial x^8+x^4+x^3+x^2+1).
  - "CD-ROM XA" (Yellow Book extension; Philips/Sony): Mode 2 Form 1 layout, and that the header
    address is taken as zero while the ECC is computed.

Mode 2 Form 1 sector, 2352 bytes:
    0..11 sync   12..15 header (MSF, mode)   16..23 subheader (2 copies of 4 bytes)
    24..2071 user data   2072..2075 EDC   2076..2247 P parity (172)   2248..2351 Q parity (104)

EDC: a 32-bit CRC of bytes 16..2071 (subheader + data), generator polynomial
(x^16+x^15+x^2+1)(x^16+x^2+x+1), zero initial value, no final inversion, stored little-endian.

ECC: over bytes 12..2075 (header zeroed) plus the P parity for Q. 2064 bytes are read as 24 rows x 43
columns of 16-bit words; the two bytes of a word are separate codewords (even bytes, odd bytes).
  P: 43 columns x 2 bytes = 86 codewords (26, 24), each a column of 24 bytes -> 2 parity bytes;
     the first parity bytes of the 86 codewords come first (86 bytes), then the second ones.
  Q: 26 diagonals x 2 bytes = 52 codewords (45, 43): the i-th diagonal takes the words
     (44*j + 43*i) mod 1118, j = 0..42, from the 1118 words of data + P parity; 52 first parity bytes,
     then 52 second ones.
Both codes have the parity-check matrix rows (1 ... 1) and (a^(N-1) ... a 1), N the codeword length,
a = 2 (the polynomial x). With two parity symbols p0, p1 at the end, and A = sum of the data symbols,
B = sum of c_i * a^(N-1-i) over them:  p0 = (A + B) / 3,  p1 = A + p0.
"""
from operator import itemgetter

SECTOR = 2352
SYNC = bytes([0]) + bytes([0xFF] * 10) + bytes([0])
HEADER_OFF, SUBHEADER_OFF, DATA_OFF, DATA_LEN = 12, 16, 24, 2048
EDC_OFF, P_OFF, Q_OFF = 2072, 2076, 2248
_ECC_START, _ECC_LEN = 12, 2236  # bytes 12..2247: the 2064 covered bytes and the P parity

_EDC_POLY_REFLECTED = 0xD8018001  # bit-reversed 0x8001801B = (x^16+x^15+x^2+1)(x^16+x^2+x+1) sans x^32


def _edc_tables():
    """Slicing-by-4 tables of the reflected CRC (t[0] is the plain byte-at-a-time table)."""
    t0 = []
    for n in range(256):
        c = n
        for _ in range(8):
            c = (c >> 1) ^ _EDC_POLY_REFLECTED if c & 1 else c >> 1
        t0.append(c)
    tables = [t0]
    for _ in range(3):
        prev = tables[-1]
        tables.append([(prev[i] >> 8) ^ t0[prev[i] & 0xFF] for i in range(256)])
    return tables


_T0, _T1, _T2, _T3 = _edc_tables()


def edc(data):
    """The 32-bit EDC of `data` (length a multiple of 4)."""
    crc = 0
    for i in range(0, len(data), 4):
        crc ^= data[i] | data[i + 1] << 8 | data[i + 2] << 16 | data[i + 3] << 24
        crc = _T3[crc & 0xFF] ^ _T2[crc >> 8 & 0xFF] ^ _T1[crc >> 16 & 0xFF] ^ _T0[crc >> 24]
    return crc


# GF(2^8), x^8+x^4+x^3+x^2+1 (0x11D): multiplication by x, and division by 3 (= x+1)
_MUL2 = bytes(((x << 1) ^ 0x11D) & 0xFF if x & 0x80 else x << 1 for x in range(256))


def _gf_mul(a, b):
    r = 0
    while b:
        if b & 1:
            r ^= a
        a = _MUL2[a]
        b >>= 1
    return r


_DIV3 = bytearray(256)
for _p in range(256):
    _DIV3[_gf_mul(3, _p)] = _p
_DIV3 = bytes(_DIV3)


def _parity(vectors, width):
    """(p0, p1) bytes of `width` codewords at once. `vectors`: the K data symbols of each codeword,
    in codeword order, as K byte strings of length `width` (symbol i of every codeword)."""
    a = 0  # A: the plain sum
    h = bytes(width)  # Horner: sum of c_i * x^(K-i)
    for v in vectors:
        a ^= int.from_bytes(v, "little")
        h = (int.from_bytes(h, "little") ^ int.from_bytes(v, "little")).to_bytes(width, "little").translate(_MUL2)
    b = int.from_bytes(h.translate(_MUL2), "little")  # B = x * h
    p0 = (a ^ b).to_bytes(width, "little").translate(_DIV3)
    p1 = (a ^ int.from_bytes(p0, "little")).to_bytes(width, "little")
    return p0, p1


# byte offsets (into the 2236 covered bytes) of Q element j of each of the 52 codewords
_Q_GETTERS = [itemgetter(*[(86 * (m >> 1) + (m & 1) + 88 * j) % _ECC_LEN for m in range(52)]) for j in range(43)]


def ecc(sector):
    """(P, Q) parity, 172 and 104 bytes, of a sector whose bytes 16..2075 are final.
    The header address (bytes 12..15) is taken as zero, as in Mode 2."""
    w = bytes(4) + bytes(sector[16:2076])  # 2064 covered bytes
    p = b"".join(_parity((w[86 * r:86 * r + 86] for r in range(24)), 86))
    w += p
    q = b"".join(_parity((bytes(g(w)) for g in _Q_GETTERS), 52))
    return p, q


def encode_form1(sector):
    """Recompute the EDC and ECC of a Mode 2 Form 1 sector in place (bytearray of 2352)."""
    sector[EDC_OFF:EDC_OFF + 4] = edc(sector[SUBHEADER_OFF:EDC_OFF]).to_bytes(4, "little")
    p, q = ecc(sector)
    sector[P_OFF:Q_OFF] = p
    sector[Q_OFF:SECTOR] = q
    return sector


def is_form1(sector):
    """True for a sector with mode byte 2 and the Form 2 bit clear in both copies of the submode."""
    return sector[15] == 2 and not (sector[18] & 0x20) and not (sector[22] & 0x20)
