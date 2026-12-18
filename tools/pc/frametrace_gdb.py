"""The PC side of the buffer-phase trace: a gdb script (docs/pc-port.md, "Buffer phase"; M7 m7-bufphase). Run it through
`tools/pc/frametrace_pc.py` (`.venv/bin/python tools/pc/frametrace_pc.py --frames 4400`), which checks the output paths, supervises gdb
and its program as a process group with a wall-clock timeout, and validates the trace; the script itself writes only to a file
descriptor the runner hands it (`TRACE_FD`, `fstat`-checked here against `TRACE_PATH`, the runner's scratch file: an absolute path under
this checkout's `build/` with no link component, a regular file with one link, the same device and inode as the descriptor) and refuses to
start, before the program runs, without one, so it cannot write to a file the runner did not create.

    TRACE_FD=N TRACE_PATH=/abs/build/pc/frame-work/.../trace gdb -batch -x tools/pc/frametrace_gdb.py --args build/pc/pc_game --cue ... --exe-sha1 ... \\
        --card1 build/pc/cards/NAME.mcd --card1-scratch --press cd:9+400 START,6 --press cd:9+700 START,6 --frames 5300

Prints the lines `redux/frame_probe.lua` writes with MML_FRAME_TRACE, from the PC's own counters, so the two files (`redux_frametrace.py`'s is the other) can be laid side by side, `grep '^[TC]'` per file: `T <pass> cd=<N> since=<K> vbl=<virtual vblanks> buf=<scratchpad 0> counter=<u16 at 2> cdstate=.. wait=.. res=.. st=..` at every call of
`pc_hook_frame` (the loop top: `frame_calls` is read before it counts, so the pass is `frame_calls + 1`), `C vbl=..` at `pc_hook_checkpoint` (an
entry of `Cd_request_finish`), and `<tag> [a0=<n>] vbl=..` at the entries of the same functions the probe watches (TRACE_CALLS there; `a0` the first argument). The
program runs under gdb at about 1,000 passes a second; nothing in the program is changed (`pc_game` is built with `-g`).
When the program has exited, the last line is the completion marker `E lines=<n> tops=<n> cds=<n> pass=<last pass>` (the counters of the
lines before it; `redux_frame.validate_trace` judges both sides' files); a trace without it was cut off. A write that fails stops the run
(no marker, gdb exits 1); a program that exits with a nonzero status makes gdb exit with it.
"""
import os

import gdb

# (symbol, tag, how the line gets a0: None = none, "rdi" = the register at the first instruction, "name" = the parameter by its name)
CALLS = (("VSync", "V", "rdi"), ("DrawSync", "D", "rdi"), ("PutDispEnv", "P", None), ("DrawOTag", "O", None),
         ("CdControl", "CdControl", "rdi"), ("CdControlB", "CdControlB", "rdi"),
         ("Cd_ready_cb_ring", "Cd_ready_cb_ring", "name"), ("Cd_ready_cb_buffer", "Cd_ready_cb_buffer", "name"),
         ("Cd_sync_cb", "Cd_sync_cb", "name"), ("Cd_state_read_chunks", "Cd_state_read_chunks", None))

import fcntl
import stat

BUILD = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath(__file__)))), "build")


def refuse(why):
    raise gdb.GdbError("frametrace_gdb.py: " + why)


def checked_scratch_path():
    """`TRACE_PATH`, the runner's scratch file: an absolute path under this checkout's `build/` by its own spelling (no `..`, no symbolic
    link among the components from `build/` down), naming a regular file with one link. Returns its `lstat`."""
    path = os.environ.get("TRACE_PATH", "")
    if not os.path.isabs(path) or path != os.path.normpath(path):
        refuse("TRACE_PATH is not a normalized absolute path (run tools/pc/frametrace_pc.py)")
    rel = os.path.relpath(path, BUILD)
    if rel == os.pardir or rel.startswith(os.pardir + os.sep) or rel == os.curdir:
        refuse("TRACE_PATH is not under build/")
    here = BUILD
    try:
        if stat.S_ISLNK(os.lstat(here).st_mode):
            refuse("build/ is a symbolic link")
        for part in rel.split(os.sep):
            here = os.path.join(here, part)
            if stat.S_ISLNK(os.lstat(here).st_mode):
                refuse("TRACE_PATH has a symbolic link in it: " + here)
        st = os.lstat(path)
    except OSError as e:
        refuse("TRACE_PATH cannot be examined: %s" % e)
    if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
        refuse("TRACE_PATH is not a regular file with one link")
    return st


def open_trace():
    """The runner's file descriptor as a file object, refused unless `TRACE_FD` is a writable descriptor of exactly the file `TRACE_PATH`
    names (same device and inode as its `lstat`) and that path is the runner's checked scratch file under `build/`."""
    try:
        fd = int(os.environ["TRACE_FD"])
        st = os.fstat(fd)
        flags = fcntl.fcntl(fd, fcntl.F_GETFL)
    except (KeyError, ValueError, OSError):
        refuse("TRACE_FD is not set to an open descriptor (run tools/pc/frametrace_pc.py)")
    if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
        refuse("TRACE_FD is not a regular file with one link")
    if flags & os.O_ACCMODE == os.O_RDONLY:
        refuse("TRACE_FD is not open for writing")
    scratch = checked_scratch_path()
    if (st.st_dev, st.st_ino) != (scratch.st_dev, scratch.st_ino):
        refuse("TRACE_FD is not the file TRACE_PATH names (device/inode differ)")
    return os.fdopen(fd, "w", closefd=False)


out = open_trace()
COUNT = {"lines": 0, "tops": 0, "cds": 0, "pass": 0}


def emit(line, tag=None, number=0):
    out.write(line)
    COUNT["lines"] += 1
    if tag == "T":
        COUNT["tops"] += 1
        COUNT["pass"] = number
    elif tag == "C":
        COUNT["cds"] += 1


def num(expr):
    return int(gdb.parse_and_eval(expr))


def signed32(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v >= 1 << 31 else v


ARGUMENTS = ("intr",)        # the first parameter's name in each traced function that has one


def first_argument():
    """The traced function's first parameter, by its name in the debug info (an inlined copy included: there `$rdi` is not the argument),
    as a signed 32-bit value; -1000 when the copy has it optimized out."""
    frame = gdb.selected_frame()
    for symbol in frame.block():
        if symbol.is_argument and symbol.name in ARGUMENTS:
            try:
                return signed32(int(symbol.value(frame)))
            except gdb.error:
                return -1000
    return -1000


def vbl():
    return num("pc_clock_vblanks()")


class Top(gdb.Breakpoint):
    def stop(self):
        n = num("frame_calls") + 1
        emit("T %d cd=%d since=%d vbl=%d buf=%d counter=%d cdstate=%d wait=%d res=%d st=%d\n" % (
            n, num("cd_finishes"), num("tops_since_finish") + 1, vbl(), num("*(unsigned char*)g_scratch"),
            num("*(unsigned short*)((char*)g_scratch+2)"), num("*(int*)&Cd_state"), num("*(int*)&Cd_state_ticks"),
            num("*(unsigned char*)&Cd_result"), num("*(unsigned char*)&Cd_last_status")), "T", n)
        return False


class Checkpoint(gdb.Breakpoint):
    def stop(self):
        emit("C vbl=%d\n" % vbl(), "C")
        return False


class Call(gdb.Breakpoint):
    def __init__(self, sym, tag, arg):
        # a register-argument call is stopped at its first instruction (the library's out-of-line functions); the others at every location
        # gdb finds, the copies GCC inlined included
        super().__init__("*" + sym if arg == "rdi" else sym)
        self.tag, self.arg = tag, arg

    def stop(self):
        a = ""
        if self.arg == "rdi":
            a = " a0=%d" % signed32(num("$rdi"))
        elif self.arg == "name":
            a = " a0=%d" % first_argument()
        emit("%s%s vbl=%d\n" % (self.tag, a, vbl()))
        return False


Top("pc_hook_frame")
Checkpoint("pc_hook_checkpoint")
for sym, tag, arg in CALLS:
    Call(sym, tag, arg)

def finish():
    """The marker, flushed, when the program exited by itself; the exit status gdb leaves with is the program's (1 when it did not exit)."""
    if gdb.selected_inferior().pid != 0:
        gdb.execute("kill")
        out.flush()
        gdb.execute("quit 1")
    code = gdb.convenience_variable("_exitcode")
    out.write("E lines=%d tops=%d cds=%d pass=%d\n" % (COUNT["lines"], COUNT["tops"], COUNT["cds"], COUNT["pass"]))
    out.flush()
    os.fsync(out.fileno())
    if code is not None and int(code) != 0:
        gdb.execute("quit %d" % (int(code) & 0xFF))


try:
    gdb.execute("run")
    finish()
except OSError as e:                # a write, flush or fsync that failed: no marker, a failing status
    gdb.write("frametrace_gdb.py: the trace could not be written: %s\n" % e, gdb.STDERR)
    gdb.execute("quit 1")
