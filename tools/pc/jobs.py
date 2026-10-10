"""The one parallel-job cap of the PC builds and the permuter (`PC_JOBS`; the Makefile's `PC_JOBS` has the same value, and
tests/test_configure_pc.py checks that it does).

It is 12, always run under `nice`: the machine has 62 GiB of RAM since 2026-10-09 (it had 31 GiB when `-j24` and `-j8` C++ builds
froze it, which is why the cap was 3 before). It is a fixed value, not a user-facing knob: the user set it.
"""
PC_JOBS = 12

if __name__ == "__main__":
    print(PC_JOBS)
