"""One build for all pytest-xdist workers of a run (m7-testspeed20a). A module fixture is set up again in each worker that runs a test of its file."""
import fcntl
import os
from pathlib import Path
import tempfile
import time


def once(tmp_path_factory, name, make):
    """The folder `make(folder)` filled, made by the first caller of this pytest run and shared by its workers; NAME must say everything the result
    depends on that is not the same for the whole run. A `make` that raises leaves nothing behind for the others: the next caller makes its own.
    The folder is for reading: a test that writes copies what it needs."""
    root = tmp_path_factory.getbasetemp()
    if "PYTEST_XDIST_WORKER" in os.environ:
        root = root.parent                      # a worker's own folder is ROOT/popen-gwN; ROOT is new for each run
    ready = root / f"shared-{name}.ready"
    with open(root / f"shared-{name}.lock", "a") as lock:
        while True:                             # asked for again and again: on NFS a waiting flock sleeps up to 30 s between two tries of its own
            try:
                fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
                break
            except BlockingIOError:
                time.sleep(.1)
        if not ready.exists():
            folder = Path(tempfile.mkdtemp(prefix=f"shared-{name}-", dir=root))
            make(folder)
            part = root / f"shared-{name}.part"
            part.write_text(folder.name)
            part.rename(ready)                  # last, and whole
        return root / ready.read_text()
