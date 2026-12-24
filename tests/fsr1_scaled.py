"""Generate tests/fsr1_scaled.txt with the pinned header as in fsr1_reference.py."""
import fsr1_reference as ref


def picture(w, h):
    n = w // 8
    return bytes((v << 3) | (v >> 2) for y in range(h) for x in range(w) for c in range(3)
                 for v in [((x // n) * 7 + (y // n) * 11 + c * 13) & 31])


if __name__ == "__main__":
    ref.picture = picture
    ref.CASES = [(8*n, 6*n, 37, 29) for n in (1, 2, 4)]
    ref.main()
