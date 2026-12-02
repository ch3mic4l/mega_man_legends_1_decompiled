"""One opt-in for the retired MML compute farm (user 2026-12-01)."""
import os
import sys

MESSAGE = ("the compute farm is retired for MML (user 2026-12-01); "
           "run the local target: make pc-test / pc-san-test / pc-test-quick")


def enabled():
    return os.environ.get("MML_FARM") == "1"


def require():
    """Refuse before preparation, SSH or submission unless explicitly opted in."""
    if not enabled():
        print(MESSAGE, file=sys.stderr)
        raise SystemExit(2)


if __name__ == "__main__":
    require()
