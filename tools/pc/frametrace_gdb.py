"""The PC side of the buffer-phase trace: a gdb script (docs/pc-port.md, "Buffer phase"; M7 m7-bufphase).

    TRACE_OUT=build/pc/bufphase/pc.trace gdb -batch -x tools/pc/frametrace_gdb.py --args build/pc/pc_game --cue ... --exe-sha1 ... \\
        --card1 build/pc/cards/NAME.mcd --card1-scratch --press cd:9+400 START,6 --press cd:9+700 START,6 --frames 5300

Prints the lines `redux/frame_probe.lua` writes with MML_FRAME_TRACE, from the PC's own counters, so the two files (`redux_frametrace.py`'s is the other) can be laid side by side, `grep '^[TC]'` per file: `T <pass> cd=<N> since=<K> vbl=<virtual vblanks> buf=<scratchpad 0> counter=<u16 at 2> cdstate=.. wait=.. res=.. st=..` at every call of
`pc_hook_frame` (the loop top: `frame_calls` is read before it counts, so the pass is `frame_calls + 1`), `C vbl=..` at `pc_hook_checkpoint` (an
entry of `Cd_request_finish`), and `<tag> [a0=<n>] vbl=..` at the entries of the same functions the probe watches (TRACE_CALLS there; `a0` the first argument). The
program runs under gdb at about 1,000 passes a second; nothing in the program is changed (`pc_game` is built with `-g`).
"""
import os

import gdb

# (symbol, tag, how the line gets a0: None = none, "rdi" = the register at the first instruction, "name" = the parameter by its name)
CALLS = (("VSync", "V", "rdi"), ("DrawSync", "D", "rdi"), ("PutDispEnv", "P", None), ("DrawOTag", "O", None),
         ("CdControl", "CdControl", "rdi"), ("CdControlB", "CdControlB", "rdi"),
         ("Cd_ready_cb_ring", "Cd_ready_cb_ring", "name"), ("Cd_ready_cb_buffer", "Cd_ready_cb_buffer", "name"),
         ("Cd_sync_cb", "Cd_sync_cb", "name"), ("func_8001BB4C", "func_8001BB4C", None))

out = open(os.environ["TRACE_OUT"], "w")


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
        out.write("T %d cd=%d since=%d vbl=%d buf=%d counter=%d cdstate=%d wait=%d res=%d st=%d\n" % (
            num("frame_calls") + 1, num("cd_finishes"), num("tops_since_finish") + 1, vbl(), num("*(unsigned char*)g_scratch"),
            num("*(unsigned short*)((char*)g_scratch+2)"), num("*(int*)&Cd_state"), num("*(int*)&D_80098828"),
            num("*(unsigned char*)&D_80098A98"), num("*(unsigned char*)&D_80098AB8")))
        return False


class Checkpoint(gdb.Breakpoint):
    def stop(self):
        out.write("C vbl=%d\n" % vbl())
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
        out.write("%s%s vbl=%d\n" % (self.tag, a, vbl()))
        return False


Top("pc_hook_frame")
Checkpoint("pc_hook_checkpoint")
for sym, tag, arg in CALLS:
    Call(sym, tag, arg)
gdb.execute("run")
out.flush()
