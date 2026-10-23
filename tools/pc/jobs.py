"""The one parallel-job cap of the PC builds and the permuter (`PC_JOBS`; the Makefile's `PC_JOBS` has the same value, and
tests/test_configure_pc.py checks that it does).

It is 16, always run under `nice`: one job per physical core of the Ryzen 9 5900XT (16 cores / 32 threads) the machine has since
2026-10-22, with 62 GiB of RAM. It was 12 from 2026-10-09 (RAM 31 -> 62 GiB), and 3 before that, when `-j24` and `-j8` C++ builds froze
the 31 GiB machine. It is a fixed value, not a user-facing knob: the user set it.
"""
PC_JOBS = 16

if __name__ == "__main__":
    print(PC_JOBS)
