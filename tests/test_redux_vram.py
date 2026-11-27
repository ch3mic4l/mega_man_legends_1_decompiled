"""tools/pc/redux_vram.py and the guest it drives (tools/pc/redux/gpu_player.S): the scene pack, the EXE, the comparison and the
images, with no Redux. The scene exporter (`pc_gpusoft --export-scenes`) is compiled straight from the sources, as
tests/test_pc_gpusoft.py does."""
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests"))
import psxexe  # noqa: E402
import redux_vram as rv  # noqa: E402

needs_mips = pytest.mark.skipif(shutil.which("mipsel-linux-gnu-as") is None or shutil.which("mipsel-linux-gnu-ld") is None,
                                reason="needs the MIPS binutils")
needs_gcc = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc")


def words(*ws):
    return struct.pack(f"<{len(ws)}I", *ws)


def chunk(kind, *ws):
    return words((kind << 24) | len(ws), *ws)


def blank():
    return bytes(rv.VRAM_BYTES)


def with_pixels(base, pixels):
    """`base` VRAM bytes with {(x, y): value} stored."""
    b = bytearray(base)
    for (x, y), v in pixels.items():
        struct.pack_into("<H", b, (y * rv.VRAM_W + x) * 2, v)
    return bytes(b)


# --- a strict GPU, psx-spx's port protocol, and a MIPS interpreter for the guest -------------------------------------------

def gp0_total(first):
    """Words of the GP0 command whose command word is `first` (psx-spx command lengths); None for a polyline, which ends at
    its terminator. A0h counts its three command words only (the image words follow), C0h likewise."""
    cmd = first >> 24
    top = cmd >> 5
    if top == 0:
        return 3 if cmd == 0x02 else 1
    if top == 1:
        nv = 4 if cmd & 8 else 3
        return 1 + nv * (1 + ((cmd >> 2) & 1)) + (nv - 1) * ((cmd >> 4) & 1)
    if top == 2:
        if cmd & 8:
            return None
        return 4 if cmd & 0x10 else 3
    if top == 3:
        return 2 + ((cmd >> 2) & 1) + (1 if ((cmd >> 3) & 3) == 0 else 0)
    if top == 4:
        return 4
    if top in (5, 6):
        return 3
    return 1


def polyline_ends(first, words):
    """True when `words` (the command's words so far, the first included) end a polyline: a terminator word, looked for from
    the third vertex on (flat: word 3 on; shaded: every other word from word 4)."""
    shaded = (first >> 28) & 1
    i = len(words) - 1
    if not (i >= 4 and i % 2 == 0) if shaded else i < 3:
        return False
    return (words[i] & 0xF000F000) == 0x50005000


def copy_size(wh):
    return (((wh & 0xFFFF) - 1) & 0x3FF) + 1, ((((wh >> 16) & 0xFFFF) - 1) & 0x1FF) + 1


def data_words(wh):
    w, h = copy_size(wh)
    return (w * h + 1) // 2


class StrictGpu:
    """What psx-spx says of the ports, as strictly as the player's protocol needs: GPUSTAT bit 26 reads 1 only when the GPU
    wants a command word (not while it waits for parameters or A0h data, and for `BUSY` reads after each command it is
    executing), bit 27 only while a C0h read has words left. It accepts parameter and data words whenever they come, and
    notes a command word written while bit 26 was not 1 as a violation. GPUREAD returns pixel f(x, y) = (y * 1024 + x) * 7."""
    BUSY = 3

    def __init__(self, never_reads=False, sticky_upload=False, never_ready=False):
        self.never_reads = never_reads          # a GPU that never offers read data (bit 27 stays 0)
        self.never_ready = never_ready          # a GPU that never wants a command word (bit 26 stays 0)
        self.sticky_upload = sticky_upload      # a GPU whose GP1(01h) does not end an A0h data phase (GP1(00h) does)
        self.commands, self.gp1, self.data, self.violations = [], [], [], []
        self.words, self.mode, self.busy, self.reading = [], "cmd", 0, None
        self.status_reads = self.read_words = 0

    @staticmethod
    def pixel(x, y):
        return (((y & 511) * 1024 + (x & 1023)) * 7) & 0xFFFF

    def status(self):
        self.status_reads += 1
        idle = self.mode == "cmd" and self.busy == 0 and not self.never_ready
        if self.mode == "cmd" and self.busy:
            self.busy -= 1
        return (idle << 26) | ((self.reading is not None and not self.never_reads) << 27)

    def write_gp1(self, w):
        self.gp1.append(w)
        if w >> 24 == 0 or (w >> 24 == 1 and not (self.sticky_upload and self.mode == "data")):
            self.words, self.mode, self.reading = [], "cmd", None

    def write_gp0(self, w):
        if self.mode == "cmd":
            if self.busy or self.reading is not None:
                self.violations.append(f"command word 0x{w:08x} written while bit 26 read 0")
            self.words = [w]
            total = gp0_total(w)
            self.mode = "params"
            if total == 1:
                self.finish()
            return
        if self.mode == "params":
            self.words.append(w)
            total = gp0_total(self.words[0])
            if (total is None and polyline_ends(self.words[0], self.words)) or len(self.words) == total:
                self.finish()
            return
        self.data.append(w)                      # image words
        self.words_left -= 1
        if self.words_left == 0:
            self.mode, self.busy = "cmd", self.BUSY

    def finish(self):
        self.commands.append(list(self.words))
        cmd = self.words[0] >> 24
        self.mode, self.busy = "cmd", self.BUSY
        if cmd == 0xA0:
            self.mode, self.words_left = "data", data_words(self.words[2])
        elif cmd == 0xC0:
            x, y = self.words[1] & 0x3FF, (self.words[1] >> 16) & 0x1FF
            w, h = copy_size(self.words[2])
            self.reading = {"x": x, "y": y, "w": w, "h": h, "i": 0}

    def read(self):
        r = self.reading
        if r is None:
            return 0
        word = 0
        for half in range(2):
            if r["i"] < r["w"] * r["h"]:
                i = r["i"]
                word |= self.pixel(r["x"] + i % r["w"], r["y"] + i // r["w"]) << (16 * half)
                r["i"] += 1
        self.read_words += 1
        if r["i"] >= r["w"] * r["h"]:
            self.reading = None
        return word


class Mips:
    """The R3000 subset the player uses (no load delay; branch delay slots yes), RAM at 0x80000000 and the two GPU ports."""
    IO = {0x1F801810: "gp0", 0x1F801814: "gp1"}

    def __init__(self, gpu):
        self.gpu, self.r, self.pc, self.npc = gpu, [0] * 32, 0, 4
        self.ram = bytearray(0x200000)
        self.mv = memoryview(self.ram).cast("I")
        self.steps = 0

    def load(self, addr, data):
        o = addr & 0x1FFFFF
        self.ram[o:o + len(data)] = data

    def word(self, addr):
        return self.mv[(addr & 0x1FFFFF) >> 2]

    def put(self, addr, value):
        self.mv[(addr & 0x1FFFFF) >> 2] = value & 0xFFFFFFFF

    def lw(self, a):
        if a & 3:
            raise AssertionError(f"unaligned lw 0x{a:08x}")
        if a >> 29 == 0 and (a & 0x1FFFFFFF) == 0x1F801814:
            return self.gpu.status()
        if (a & 0x1FFFFFFF) == 0x1F801810:
            return self.gpu.read()
        if a >> 28 == 0x8:
            return self.mv[(a & 0x1FFFFF) >> 2]
        raise AssertionError(f"lw from 0x{a:08x}")

    def sw(self, a, v):
        if (a & 0x1FFFFFFF) == 0x1F801810:
            self.gpu.write_gp0(v)
        elif (a & 0x1FFFFFFF) == 0x1F801814:
            self.gpu.write_gp1(v)
        elif a >> 28 == 0x8 and not a & 3:
            self.mv[(a & 0x1FFFFF) >> 2] = v
        else:
            raise AssertionError(f"sw to 0x{a:08x}")

    def run_to(self, stop, limit=40_000_000):
        """Runs (at least one instruction) until the next instruction is at `stop` (it is not executed); AssertionError past `limit` steps."""
        r, mv = self.r, self.mv
        pc, npc = self.pc, self.npc
        for n in range(limit):
            if pc == stop and n:
                self.pc, self.npc = pc, npc
                return
            self.steps += 1
            ins = mv[(pc & 0x1FFFFF) >> 2]
            op, rs, rt = ins >> 26, (ins >> 21) & 31, (ins >> 16) & 31
            imm = ins & 0xFFFF
            simm = imm - 0x10000 if imm & 0x8000 else imm
            after = npc + 4
            if op == 0:
                fn, rd, sh = ins & 63, (ins >> 11) & 31, (ins >> 6) & 31
                if fn == 0:
                    v = (r[rt] << sh) & 0xFFFFFFFF
                elif fn == 2:
                    v = r[rt] >> sh
                elif fn == 8:
                    after, v, rd = r[rs], 0, 0
                elif fn == 0x21:
                    v = (r[rs] + r[rt]) & 0xFFFFFFFF
                elif fn == 0x23:
                    v = (r[rs] - r[rt]) & 0xFFFFFFFF
                elif fn == 0x24:
                    v = r[rs] & r[rt]
                elif fn == 0x25:
                    v = r[rs] | r[rt]
                elif fn == 0x2B:
                    v = int(r[rs] < r[rt])
                else:
                    raise AssertionError(f"R-type function {fn:#x} at 0x{pc:08x}")
                if rd:
                    r[rd] = v
            elif op in (2, 3):
                if op == 3:
                    r[31] = pc + 8
                after = ((pc + 4) & 0xF0000000) | ((ins & 0x3FFFFFF) << 2)
            elif op in (4, 5, 6, 7):
                a, b = r[rs], r[rt]
                sa = a - (1 << 32) if a & 0x80000000 else a
                taken = {4: a == b, 5: a != b, 6: sa <= 0, 7: sa > 0}[op]
                if taken:
                    after = pc + 4 + (simm << 2)
            elif op == 9:
                if rt:
                    r[rt] = (r[rs] + simm) & 0xFFFFFFFF
            elif op == 0xC:
                if rt:
                    r[rt] = r[rs] & imm
            elif op == 0xD:
                if rt:
                    r[rt] = r[rs] | imm
            elif op == 0xF:
                if rt:
                    r[rt] = imm << 16
            elif op == 0x23:
                v = self.lw((r[rs] + simm) & 0xFFFFFFFF)
                if rt:
                    r[rt] = v
            elif op == 0x2B:
                self.sw((r[rs] + simm) & 0xFFFFFFFF, r[rt])
            else:
                raise AssertionError(f"opcode {op:#x} at 0x{pc:08x}")
            pc, npc = npc, after
        raise AssertionError(f"no stop at 0x{stop:08x} after {limit} steps (pc 0x{pc:08x})")


def play_scene(tmp_path, scene_words, gpu):
    """Runs the assembled guest on one scene (a chunk stream as bytes) against `gpu`, playing Lua's part. Returns (cpu, syms)."""
    exe, syms = rv.build_player(tmp_path)
    payload = exe.read_bytes()[psxexe.HEADER_SIZE:]
    cpu = Mips(gpu)
    cpu.load(0x80010000, payload)
    cpu.pc, cpu.npc = 0x80010040, 0x80010044
    mb = syms["mailbox"]
    cpu.run_to(syms["sync_point"])                              # first sync: nothing finished yet
    assert cpu.word(mb + 0x10) == 0
    cpu.load(rv.IN_BUF, scene_words)
    cpu.put(mb + 0x0C, len(scene_words) // 4)
    cpu.run_to(syms["sync_point"])                              # the scene is played, VRAM read back
    assert cpu.word(mb + 0x10) == 0x600DF00D
    return cpu, syms


# --- the scene pack ----------------------------------------------------------------------------------------------

def test_scenes_round_trip():
    scenes = [rv.Scene("a-b", 0, 0, chunk(1, 0) + chunk(0, 1, 2, 3)), rv.Scene("grid", 32, 16, b""), rv.Scene("c", 8, 8, chunk(0, 7))]
    assert rv.parse_scenes(rv.write_scenes(scenes)) == scenes
    assert rv.parse_scenes(rv.write_scenes([])) == []


@pytest.mark.parametrize("mutate", [lambda d: b"XXXXXXXX" + d[8:], lambda d: d[:-1], lambda d: d + b"\0", lambda d: d[:10]],
                         ids=["magic", "truncated", "trailing", "short-header"])
def test_malformed_scene_files_are_rejected(mutate):
    data = rv.write_scenes([rv.Scene("x", 0, 0, chunk(0, 1, 2))])
    with pytest.raises(ValueError):
        rv.parse_scenes(mutate(data))


def test_chunks_decode_and_bad_headers_are_rejected():
    s = rv.Scene("x", 0, 0, chunk(1, 5) + chunk(0, 1, 2, 3))
    assert s.chunks() == [(1, [5]), (0, [1, 2, 3])]
    with pytest.raises(ValueError, match="bad chunk"):
        rv.Scene("y", 0, 0, words(0x05000001, 0)).chunks()          # kind 5
    with pytest.raises(ValueError, match="bad chunk"):
        rv.Scene("z", 0, 0, words(0x00000009, 1)).chunks()          # claims 9 words


def test_pack_and_plan():
    a, b = rv.Scene("a", 0, 0, chunk(0, 1)), rv.Scene("b", 0, 0, chunk(0, 2, 3))
    pack, index = rv.make_pack([a, b])
    assert pack == a.words + b.words and index == [(0, 8), (8, 12)]
    plan = rv.plan_lua("/tmp/p.bin", "/tmp/out", index)
    assert plan == 'return { pack="/tmp/p.bin", out="/tmp/out", scenes={{off=0, len=8}, {off=8, len=12}} }\n'
    with pytest.raises(ValueError, match="do not fit"):
        rv.make_pack([rv.Scene("big", 0, 0, bytes(rv.IN_BUF_SIZE + 4))])
    assert rv.make_pack([rv.Scene("max", 0, 0, bytes(rv.IN_BUF_SIZE))])[1] == [(0, rv.IN_BUF_SIZE)]


def test_syms_lua_is_sorted_hex():
    assert rv.syms_lua({"b": 0x80010002, "a": 0x1F}).splitlines()[1:] == ["return { a=0x0000001F, b=0x80010002 }"]


# --- the guest ---------------------------------------------------------------------------------------------------

@needs_mips
def test_the_player_builds_into_an_exe_with_the_symbols_lua_needs(tmp_path):
    exe, syms = rv.build_player(tmp_path)
    data = exe.read_bytes()
    h = psxexe.parse_header(data)
    assert h["t_addr"] == 0x80010000 and h["pc0"] == 0x80010040 and h["s_addr"] == rv.STACK_TOP
    assert h["t_size"] == len(data) - psxexe.HEADER_SIZE and h["t_size"] % psxexe.SECTOR == 0
    assert syms["mailbox"] == 0x80010000 and syms["in_buf"] == rv.IN_BUF and syms["vram_buf"] == rv.VRAM_BUF
    assert 0x80010040 < syms["sync_point"] < syms["finished_spin"] < 0x80010400
    payload = data[psxexe.HEADER_SIZE:]
    assert struct.unpack_from("<I", payload, 0)[0] == 0x50555047            # the mailbox magic "GPUP"
    # the buffers lie inside RAM and beyond the program, the stack above them
    assert syms["in_buf"] + rv.IN_BUF_SIZE <= syms["vram_buf"] and syms["vram_buf"] + rv.VRAM_BYTES <= rv.STACK_TOP - 0x100


PROTOCOL_SCENE = (
    chunk(1, 0)                                                         # GP1(00h)
    + chunk(0, 0x02112233, 0x00100020, 0x00040010)                      # fill: 3 words, the last two are parameters
    + chunk(0, 0xA0000000, 0x00050003, 0x00030003) + chunk(2, 1, 2, 3, 4, 5)       # upload 3x3: 5 data words
    + chunk(0, 0x2C808080, 0x00000000, 0x00000000, 0x00000020, 0x00000100, 0x00000010, 0x00200000, 0x00000020, 0x00200020)
    + chunk(0, 0x48FFFFFF, 0x00000000, 0x00100010, 0x00200000, 0x55555555)          # polyline with its terminator
    + chunk(0, 0xC0000000, 0x00050003, 0x00030005) + chunk(3, 0, 0, 0, 0, 0, 0, 0, 0)       # 5x3 = 15 px: 8 words read
    + chunk(1, 0x01000000, 0x03000001)                                  # two GP1 words in one chunk
    + chunk(0, 0xE1000200)                                              # a one-word command
)


@needs_mips
def test_the_player_follows_the_gpu_port_protocol(tmp_path):
    """The guest runs (in a small R3000 interpreter) against a GPU that is as strict as psx-spx allows: GPUSTAT bit 26 reads 1
    only when it wants a command word, so a player that waited for it before a parameter word or A0h image word would stall
    (the error bits say so); bit 27 only while read data is left. Every word reaches the right port in order, the command
    words only after bit 26, and the GPUREAD words land in the log."""
    gpu = StrictGpu()
    cpu, syms = play_scene(tmp_path, PROTOCOL_SCENE, gpu)
    mb = syms["mailbox"]
    assert cpu.word(mb + 0x1C) == 0                                     # no wait timed out, no data left over
    assert gpu.violations == []
    assert [c[0] for c in gpu.commands] == [0x02112233, 0xA0000000, 0x2C808080, 0x48FFFFFF, 0xC0000000, 0xE1000200, 0xC0000000]
    assert gpu.commands[0] == [0x02112233, 0x00100020, 0x00040010]
    assert gpu.commands[3] == [0x48FFFFFF, 0, 0x00100010, 0x00200000, 0x55555555]
    assert gpu.data == [1, 2, 3, 4, 5]
    assert gpu.gp1 == [0, 0x01000000, 0x03000001, 0x01000000]           # the scene's, then the player's GP1(01h)
    # the 8 words of the 5x3 read are in the log, then the final readback's command: 1024 x 512 at (0, 0)
    assert gpu.commands[-1] == [0xC0000000, 0, 0x02000400]
    assert cpu.word(mb + 0x18) == 8
    want = []
    for k in range(8):
        a, b = 2 * k, 2 * k + 1
        want.append(StrictGpu.pixel(3 + a % 5, 5 + a // 5) | ((StrictGpu.pixel(3 + b % 5, 5 + b // 5) if b < 15 else 0) << 16))
    assert [cpu.word(rv.LOG_BUF + 4 * k) for k in range(8)] == want
    assert cpu.word(mb + 0x14) == 262144
    vram = [cpu.word(rv.VRAM_BUF + 4 * k) for k in range(262144)]
    assert vram == [StrictGpu.pixel(2 * k % 1024, 2 * k // 1024) | (StrictGpu.pixel((2 * k + 1) % 1024, (2 * k + 1) // 1024) << 16)
                    for k in range(262144)]
    assert cpu.word(mb + 0x08) == 0


@needs_mips
def test_a_gpu_that_never_offers_read_data_is_reported_not_waited_on(tmp_path):
    """A renderer that does not raise GPUSTAT bit 27 for a read (PCSX-Redux does this for a read of width 0): the guest gives
    up after its poll limit, abandons the scene and reports error bits 2 (the read), 16 (the final readback command was sent,
    no read data came: not 32, bit 26 was fine) and, as the recovery GP1(00h) and a second try fare no better, 64 and 8."""
    gpu = StrictGpu(never_reads=True)
    scene = chunk(1, 0) + chunk(0, 0xC0000000, 0x00000000, 0x00010002) + chunk(3, 0, 0)
    cpu, syms = play_scene(tmp_path, scene, gpu)
    err = cpu.word(syms["mailbox"] + 0x1C)
    assert err == 2 | 16 | 64 | 8
    assert cpu.word(syms["mailbox"] + 0x18) == 0
    assert gpu.violations == []
    assert gpu.data == []                                               # no readback word was taken as image data
    assert gpu.gp1[-2:] == [0x01000000, 0]                              # GP1(01h), then the recovery GP1(00h)
    assert [c[0] for c in gpu.commands] == [0xC0000000] * 3             # the scene's read, the readback, its second try


@needs_mips
def test_a_gpu_that_never_wants_a_command_gets_no_readback_word(tmp_path):
    """Bit 26 never reads 1: the scene's first command is not accepted (error bit 1), the final readback is not written (bit 32:
    its command readiness failed, which is not the read-data timeout of bit 16), the recovery GP1(00h) and a second try fail
    the same way (64) and the scene has no VRAM image (8). Nothing at all reached GP0, and the marker is still set so that
    the driver does not hang."""
    gpu = StrictGpu(never_ready=True)
    cpu, syms = play_scene(tmp_path, chunk(1, 0) + chunk(0, 0xE1000200), gpu)
    err = cpu.word(syms["mailbox"] + 0x1C)
    assert err == 1 | 32 | 64 | 8
    assert gpu.commands == [] and gpu.data == [] and gpu.violations == []
    assert gpu.gp1 == [0, 0x01000000, 0]


@needs_mips
def test_a_transfer_left_waiting_for_data_is_reported_and_cancelled(tmp_path):
    """The scene sends 1 of the 2 image words of an upload and the GPU (like PCSX-Redux) is not freed by GP1(01h): bit 26 stays 0,
    so the player writes nothing of the final readback (error bit 32; not the read-data timeout 16, and nothing is inferred
    about why bit 26 is low), resets with GP1(00h), awaits bit 26 again and the second readback works (no bit 8, 64). The
    strict GPU saw no protocol violation and took exactly the scene's one image word as data."""
    gpu = StrictGpu(sticky_upload=True)
    scene = chunk(1, 0) + chunk(0, 0xA0000000, 0, 0x00010004) + chunk(2, 1)
    cpu, syms = play_scene(tmp_path, scene, gpu)
    err = cpu.word(syms["mailbox"] + 0x1C)
    assert err == 32 and cpu.word(syms["mailbox"] + 0x14) == 262144
    assert gpu.violations == []
    assert gpu.data == [1]                                              # no readback word became image data
    assert gpu.gp1[-2:] == [0x01000000, 0] and gpu.commands[-1] == [0xC0000000, 0, 0x02000400]
    assert [c[0] for c in gpu.commands] == [0xA0000000, 0xC0000000]    # the readback command exactly once, after the reset


@needs_mips
def test_a_read_that_leaves_data_behind_is_reported(tmp_path):
    """The scene expects 1 word of a read that offers 2 (a renderer that clamps the size differently): error bit 4."""
    gpu = StrictGpu()
    scene = chunk(1, 0) + chunk(0, 0xC0000000, 0x00000000, 0x00010003) + chunk(3, 0)       # 3 x 1 = 3 px: 2 words; expects 1
    cpu, syms = play_scene(tmp_path, scene, gpu)
    assert cpu.word(syms["mailbox"] + 0x1C) & 4
    assert cpu.word(syms["mailbox"] + 0x18) == 1
    assert gpu.violations == []


def test_redux_command_is_headless_software_interpreter():
    cmd = rv.redux_command(Path("/x/redux"), Path("/x/p.exe"), Path("/x/s.lua"), (Path("/m1"), Path("/m2")))
    assert cmd[:3] == ["nice", "-n", "10"]
    for flag in ("-no-ui", "-interpreter", "-softgpu"):
        assert flag in cmd
    assert "-openglgpu" not in cmd and cmd[cmd.index("-exe") + 1] == "/x/p.exe" and cmd[cmd.index("-dofile") + 1] == "/x/s.lua"


# --- comparison --------------------------------------------------------------------------------------------------

def test_equal_images_match():
    d = rv.compare(blank(), blank(), 32, 32)
    assert not d and d.count == 0 and d.bbox is None
    assert rv.describe("x", d) == "MATCH  x"


def test_a_difference_is_counted_boxed_and_measured():
    ours = with_pixels(blank(), {(10, 20): 0x0001, (12, 25): 0x8000 | 0x7C00})
    theirs = with_pixels(blank(), {(10, 20): 0x0004, (12, 25): 0x7C00 | 0x001F})
    d = rv.compare(ours, theirs)
    assert d.count == 2 and d.bbox == (10, 20, 12, 25)
    assert d.max_d == (31, 0, 0)                      # r: 0 vs 31 at the second pixel; b is equal there
    assert d.mask_diffs == 1                          # only the second pixel differs in bit 15
    assert rv.describe("s", d) == "DIFF   s: 2 px differ, bbox (10,20)-(12,25), max |d| r/g/b = 31/0/0, mask-bit diffs 1"


def test_mask_bit_alone_is_a_difference():
    d = rv.compare(with_pixels(blank(), {(0, 0): 0x8000}), blank())
    assert d.count == 1 and d.mask_diffs == 1 and d.max_d == (0, 0, 0)


def test_cells_count_the_grid_cells_that_differ():
    theirs = with_pixels(blank(), {(0, 0): 1, (31, 31): 1, (32, 0): 1, (100, 200): 1})
    d = rv.compare(blank(), theirs, 32, 32)
    assert d.count == 4 and d.cells == 3 and d.total_cells == 32 * 16
    assert "cells 3 of 512" in rv.describe("g", d)
    assert rv.compare(blank(), theirs, 0, 0).total_cells == 0


def test_wrong_sized_images_are_rejected():
    with pytest.raises(ValueError):
        rv.compare(b"\0" * 10, blank())


def test_select_by_substring():
    scenes = [rv.Scene(n, 0, 0, b"") for n in ("fill-basic", "tri-flat", "tri-gouraud")]
    assert [i for i, _ in rv.select(scenes, [])] == [0, 1, 2]
    assert [i for i, _ in rv.select(scenes, ["tri"])] == [1, 2]
    assert [i for i, _ in rv.select(scenes, ["fill", "gouraud"])] == [0, 2]
    assert rv.select(scenes, ["nothing"]) == []


def decode_png(data):
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos, chunks = 8, {}
    while pos < len(data):
        n, tag = struct.unpack_from(">I4s", data, pos)
        chunks.setdefault(tag, b"")
        chunks[tag] += data[pos + 8:pos + 8 + n]
        assert zlib.crc32(tag + data[pos + 8:pos + 8 + n]) == struct.unpack_from(">I", data, pos + 8 + n)[0]
        pos += 12 + n
    w, h = struct.unpack(">II", chunks[b"IHDR"][:8])
    raw = zlib.decompress(chunks[b"IDAT"])
    assert len(raw) == h * (1 + 3 * w)
    return w, h, raw


def test_images_are_valid_pngs_and_mark_the_differences():
    ours = with_pixels(blank(), {(3, 2): 0x001F})
    theirs = with_pixels(blank(), {(3, 2): 0x03E0, (5, 2): 0x7FFF})
    w, h, raw = decode_png(rv.vram_png(ours))
    assert (w, h) == (1024, 512)
    row = raw[2 * (1 + 3 * w) + 1:]
    assert row[3 * 3:3 * 3 + 3] == bytes((255, 0, 0))                  # 31 expands to 255
    w, h, raw = decode_png(rv.diff_png(ours, theirs))
    row = raw[2 * (1 + 3 * w) + 1:]
    assert row[9:12] == b"\xff\xff\x00"                                # Redux's pixel is brighter than ours: yellow
    assert row[15:18] == b"\xff\xff\x00"
    assert row[0:3] == b"\x00\x00\x00"                                 # untouched pixels are black


def test_compare_all_writes_images_only_for_differences(tmp_path):
    (tmp_path / "ours").mkdir()
    (tmp_path / "ours" / "0000.vram").write_bytes(blank())
    (tmp_path / "ours" / "0001.vram").write_bytes(blank())
    scenes = [rv.Scene("same", 0, 0, b""), rv.Scene("odd name/1", 0, 0, b"")]
    res = rv.compare_all(scenes, [0, 1], [rv.Result(blank()), rv.Result(with_pixels(blank(), {(1, 1): 5}))], tmp_path)
    assert [(n, bool(o)) for n, o in res] == [("same", False), ("odd name/1", True)]
    names = sorted(p.name for p in (tmp_path / "diff").iterdir())
    assert names == ["0001-odd_name_1-diff.png", "0001-odd_name_1-ours.png", "0001-odd_name_1-redux.png"]
    assert [p.name for p in (tmp_path / "redux").iterdir()] == ["0001.vram"]


def test_gpuread_words_are_compared_and_reported(tmp_path):
    (tmp_path / "ours").mkdir()
    for i in range(4):
        (tmp_path / "ours" / f"{i:04d}.vram").write_bytes(blank())
    reads = chunk(0, 0xC0000000, 0, 0x00010004) + chunk(3, 0x11, 0x22)
    scenes = [rv.Scene(f"r{i}", 0, 0, reads) for i in range(4)]
    assert scenes[0].reads() == [0x11, 0x22]
    theirs = [rv.Result(blank(), [0x11, 0x22]),                                  # equal
              rv.Result(blank(), [0x11, 0x23]),                                  # a word differs
              rv.Result(blank(), []),                                            # Redux delivered nothing, the guest gave up
              rv.Result(blank(), [0x11, 0x22], error=4)]                         # right words, more data offered
    theirs[2].error = 2
    lines = [rv.describe(n, o) for n, o in rv.compare_all(scenes, range(4), theirs, tmp_path)]
    assert lines[0] == "MATCH  r0 (GPUREAD 2 words equal)"
    assert lines[1] == "DIFF   r1: VRAM equal, GPUREAD 1 of 2 words differ (first at word 1: ours 0x00000022, Redux 0x00000023)"
    assert lines[2] == ("DIFF   r2: VRAM equal, Redux delivered 0 of 2 GPUREAD words, guest: GPUSTAT bit 27 never set "
                        "(GPUREAD data not offered)")
    assert lines[3] == ("DIFF   r3: VRAM equal, GPUREAD 2 words equal, guest: GPUSTAT bit 27 still set after the last expected "
                        "GPUREAD word (more data offered)")
    assert (tmp_path / "redux" / "0001.reads").read_bytes() == words(0x11, 0x23)


def test_a_stalled_vram_readback_is_flagged_in_the_line():
    line = rv.describe("s", rv.Outcome(rv.Diff(), None, error=8))
    assert line == "DIFF   s: VRAM equal, guest: the final VRAM readback stalled or is missing (its image is partial or absent)"
    line = rv.describe("s", rv.Outcome(rv.Diff(), None, error=32))
    assert line == ("DIFF   s: VRAM equal, guest: GPUSTAT bit 26 never set before the final readback command (nothing was "
                    "written; GP1(00h) and a second try followed)")
    assert "no read data came" in rv.guest_error_text(16) and "bit 26 never set" not in rv.guest_error_text(16)
    assert "bit 26 never set" in rv.guest_error_text(32) and "no read data came" not in rv.guest_error_text(32)


def test_read_logs_decode_and_malformed_ones_are_rejected():
    assert rv.read_words(words(1, 2)) == [1, 2] and rv.read_words(b"") == []
    with pytest.raises(ValueError):
        rv.read_words(b"abc")


# --- the acknowledged differences -------------------------------------------------------------------------------

def write_ack(path, text):
    path.write_text(text)
    return path


GOOD_ACK = """scenes:
  s-diff:
    items: [R1, R2]
    note: "a reason"
    px: 1
  s-nocount:
    items: [R9]
    note: "another reason"
"""


def test_the_acknowledged_list_loads(tmp_path):
    acks = rv.load_acknowledged(write_ack(tmp_path / "a.yaml", GOOD_ACK), {"s-diff", "s-nocount", "s-match"})
    assert sorted(acks) == ["s-diff", "s-nocount"]
    assert acks["s-diff"].items == ["R1", "R2"] and acks["s-diff"].note == "a reason" and acks["s-diff"].px == 1
    assert acks["s-nocount"].px is None and acks["s-diff"].label() == "R1+R2: a reason"
    assert rv.load_acknowledged(write_ack(tmp_path / "e.yaml", "scenes: {}\n"), set()) == {}


@pytest.mark.parametrize("text, what", [
    ("", "single key"),
    ("- a\n- b\n", "single key"),
    ("scenes: []\n", "single key"),
    ("scenes: {}\nextra: 1\n", "single key"),
    ("scenes:\n  s-diff: [R1]\n", "mapping"),
    ("scenes:\n  s-diff: {items: [R1]}\n", "mapping"),
    ("scenes:\n  s-diff: {items: [R1], note: x, why: y}\n", "mapping"),
    ("scenes:\n  nope: {items: [R1], note: x}\n", "no such scene"),
    ("scenes:\n  s-diff: {items: [], note: x}\n", "items"),
    ("scenes:\n  s-diff: {items: R1, note: x}\n", "items"),
    ("scenes:\n  s-diff: {items: [R1, R1], note: x}\n", "items"),
    ("scenes:\n  s-diff: {items: [Q1], note: x}\n", "items"),
    ("scenes:\n  s-diff: {items: [R1], note: ''}\n", "note"),
    ("scenes:\n  s-diff: {items: [R1], note: 5}\n", "note"),
    ("scenes:\n  s-diff: {items: [R1], note: x, px: -1}\n", "px"),
    ("scenes:\n  s-diff: {items: [R1], note: x, px: 1.5}\n", "px"),
    ("scenes:\n  s-diff: {items: [R1], note: x, px: true}\n", "px"),
    ("scenes: [unclosed\n", "acknowledged list"),
    # a repeated key is an error at every level, not "the last one wins" (which would drop a `px` count check)
    ("scenes:\n  s-diff: {items: [R1], note: x, px: 1}\n  s-diff: {items: [R1], note: y}\n", "duplicate key 's-diff'"),
    ("scenes:\n  s-diff:\n    items: [R1]\n    note: x\n    px: 1\n    px: 2\n", "duplicate key 'px'"),
    ("scenes:\n  s-diff: {items: [R1], note: x}\nscenes: {}\n", "duplicate key 'scenes'"),
    ("scenes:\n  s-diff: {items: [R1], items: [R2], note: x}\n", "duplicate key 'items'"),
    # merge keys, anchors and aliases are refused outright: a merge operand would be flattened before the duplicate check
    ("scenes:\n  <<:\n    s-diff: {items: [R1], note: x, px: 1}\n    s-diff: {items: [R1], note: x}\n", "merge keys"),
    ("scenes:\n  <<:\n    s-diff: {items: [R1], note: x, px: 1, px: 2}\n", "merge keys"),
    ("scenes:\n  <<: {s-diff: {items: [R1], note: x}}\n  <<: {s-nocount: {items: [R1], note: x}}\n", "merge keys"),
    ("scenes:\n  s-diff: {items: [R1], note: x}\n  s-nocount:\n    <<: {items: [R1], note: x}\n", "merge keys"),
    ("scenes:\n  s-diff: &e {items: [R1], note: x}\n", "anchors"),
    ("scenes:\n  s-diff: {items: [R1], note: x}\n  s-nocount: *e\n", "aliases"),
])
def test_a_malformed_acknowledged_list_is_a_setup_error(tmp_path, text, what):
    with pytest.raises(rv.SetupError, match=what):
        rv.load_acknowledged(write_ack(tmp_path / "a.yaml", text), {"s-diff", "s-nocount"})


def test_a_missing_acknowledged_list_is_a_setup_error(tmp_path):
    with pytest.raises(rv.SetupError, match="acknowledged list"):
        rv.load_acknowledged(tmp_path / "absent.yaml", set())


def diff_of(n):
    d = rv.Diff()
    d.count, d.bbox, d.max_d = n, (0, 0, 1, 1), (1, 1, 1)
    return rv.Outcome(d)


def test_judging_a_scene_against_the_list(tmp_path):
    acks = rv.load_acknowledged(write_ack(tmp_path / "a.yaml", GOOD_ACK), {"s-diff", "s-nocount", "other"})
    # a difference that is not listed fails
    status, lines = rv.judge("other", diff_of(5), acks)
    assert status == "unexpected" and len(lines) == 1 and lines[0].startswith("DIFF   other: 5 px differ")
    # a listed one with the recorded count is acknowledged and says why
    status, lines = rv.judge("s-diff", diff_of(1), acks)
    assert status == "ack" and len(lines) == 1 and lines[0].startswith("ACK    s-diff: 1 px differ")
    assert lines[0].endswith("[R1+R2: a reason]")
    # a listed one whose count changed is reported and fails, with both numbers
    status, lines = rv.judge("s-diff", diff_of(2), acks)
    assert status == "unexpected" and lines[0].startswith("DIFF   s-diff: 2 px differ")
    assert "count changed: listed 1 px, now 2" in lines[0]
    # no recorded count: any count is acknowledged
    assert rv.judge("s-nocount", diff_of(12345), acks)[0] == "ack"
    # a listed scene that now matches is a match with a note naming the entry; an unlisted match is just a match
    status, lines = rv.judge("s-diff", rv.Outcome(rv.Diff()), acks)
    assert status == "match" and lines[0] == "MATCH  s-diff" and "s-diff" in lines[1] and "remove the entry" in lines[1]
    assert rv.judge("other", rv.Outcome(rv.Diff()), acks) == ("match", ["MATCH  other"])
    # a difference in the GPUREAD words alone (VRAM equal) is judged like any other: px 0 is its recorded count
    reads = rv.Outcome(rv.Diff(), rv.ReadDiff([1, 2], [1, 3]))
    assert rv.judge("other", reads, acks)[0] == "unexpected"
    ack_reads = {"r": rv.Ack(["R2"], "x", 0)}
    status, lines = rv.judge("r", reads, ack_reads)
    assert status == "ack" and lines[0].startswith("ACK    r: VRAM equal, GPUREAD 1 of 2 words differ")


def run_main(tmp_path, monkeypatch, ack_text, theirs, capsys, extra=(), bios_lines=None):
    """main() with a fake Redux: three scenes a, b, c whose own VRAMs are blank; `theirs` is {name: {(x, y): value}} (what Redux
    drew); the acknowledged list is `ack_text`. Returns (exit status, stdout lines)."""
    monkeypatch.setattr(rv, "BUILD", tmp_path / "build")
    monkeypatch.setattr(rv, "SCRATCH_PARENT", rv.BUILD / "pc" / "vram-work")
    out = rv.BUILD / "pc" / "vram-test-ack"
    (out / "ours").mkdir(parents=True)
    names = ["a", "b", "c"]
    (out / "scenes.bin").write_bytes(rv.write_scenes([rv.Scene(n, 0, 0, b"") for n in names]))
    for i in range(3):
        (out / "ours" / f"{i:04d}.vram").write_bytes(blank())

    def fake_redux(redux, scenes, work, timeout, log, grace):
        return True, "", {k: rv.Result(with_pixels(blank(), theirs.get(s.name, {}))) for k, s in enumerate(scenes)}, "SCPH-7001 (US) (502224b6)"

    monkeypatch.setattr(rv, "run_exporter", lambda *a, **k: None)
    if bios_lines is None:
        monkeypatch.setattr(rv, "run_redux", fake_redux)
    else:
        import smoke
        monkeypatch.setattr(rv, "build_player", lambda work, big=False: (work / "player.exe", {"in_size": rv.IN_BUF_SIZE}))

        def fake_group(cmd, cwd, env, timeout, **kw):
            plan = Path(env["MML_VRAM_PLAN"]).read_text()
            outdir = Path(re.search(r'out="([^"]*)"', plan).group(1))
            for i in range(3):
                (outdir / f"{i:04d}.vram").write_bytes(blank())
            Path(env["MML_VRAM_RESULT"]).write_text("PASS\n")
            run = smoke.Run()
            run.returncode = 0
            run.bios_lines.extend(bios_lines)
            return run

        monkeypatch.setattr(smoke, "run_group", fake_group)
    monkeypatch.setattr(rv, "redux_version", lambda r: "test")
    ack = write_ack(tmp_path / "ack.yaml", ack_text)
    try:
        code = rv.main(["--out", str(out), "--no-export", "--redux", sys.executable, "--acknowledged", str(ack), *extra])
    finally:
        shutil.rmtree(out, ignore_errors=True)
    return code, capsys.readouterr().out.splitlines()


def test_main_exits_0_when_every_difference_is_acknowledged(tmp_path, monkeypatch, capsys):
    ack = "scenes:\n  b: {items: [R1], note: why, px: 1}\n"
    code, lines = run_main(tmp_path, monkeypatch, ack, {"b": {(3, 3): 7}}, capsys)
    assert code == 0
    assert lines[0] == "MATCH  a" and lines[1].startswith("ACK    b: 1 px differ") and lines[2] == "MATCH  c"
    assert lines[-1] == "pc-vram: 3 scenes, 2 match, 1 acknowledged, 0 unexpected (Redux test -interpreter -softgpu, BIOS SCPH-7001 (US) (502224b6))"


def test_the_real_runner_carries_the_bios_from_the_startup_lines_to_the_last_line(tmp_path, monkeypatch, capsys):
    code, lines = run_main(tmp_path, monkeypatch, "scenes: {}\n", {}, capsys, bios_lines=("Known BIOS detected: SCPH-7001 (US) (502224b6)",))
    assert code == 0 and lines[-1] == "pc-vram: 3 scenes, 3 match, 0 acknowledged, 0 unexpected (Redux test -interpreter -softgpu, BIOS SCPH-7001 (US) (502224b6))"


def test_the_real_runner_says_the_bios_is_unknown_when_redux_printed_no_startup_line(tmp_path, monkeypatch, capsys):
    code, lines = run_main(tmp_path, monkeypatch, "scenes: {}\n", {}, capsys, bios_lines=())
    assert code == 0 and lines[-1].endswith("BIOS unknown (Redux printed no BIOS start-up line))")


def test_main_exits_1_on_an_unlisted_difference_or_a_changed_count(tmp_path, monkeypatch, capsys):
    ack = "scenes:\n  b: {items: [R1], note: why, px: 1}\n"
    code, lines = run_main(tmp_path, monkeypatch, ack, {"b": {(3, 3): 7}, "c": {(1, 1): 2}}, capsys)
    assert code == 1 and lines[2].startswith("DIFF   c: 1 px differ")
    assert lines[-1].startswith("pc-vram: 3 scenes, 1 match, 1 acknowledged, 1 unexpected")
    code, lines = run_main(tmp_path, monkeypatch, ack, {"b": {(3, 3): 7, (4, 3): 7}}, capsys)
    assert code == 1 and "count changed: listed 1 px, now 2" in lines[1]
    assert lines[-1].startswith("pc-vram: 3 scenes, 2 match, 0 acknowledged, 1 unexpected")


def test_main_prints_a_note_for_a_listed_scene_that_now_matches(tmp_path, monkeypatch, capsys):
    ack = "scenes:\n  b: {items: [R1], note: why}\n"
    code, lines = run_main(tmp_path, monkeypatch, ack, {}, capsys)
    assert code == 0 and lines[1] == "MATCH  b" and lines[2].startswith("note:  b ") and "remove the entry" in lines[2]
    assert lines[-1].startswith("pc-vram: 3 scenes, 3 match, 0 acknowledged, 0 unexpected")


def test_main_exits_2_on_a_bad_list_before_redux_starts(tmp_path, monkeypatch, capsys):
    for text in ("scenes:\n  nonexistent: {items: [R1], note: x}\n", "scenes:\n  b: {items: [], note: x}\n",
                 "scenes:\n  b: {items: [R1], note: x, px: 1}\n  b: {items: [R1], note: x}\n",
                 "scenes:\n  b: {items: [R1], note: x, px: 1, px: 9}\n",
                 "scenes:\n  <<:\n    b: {items: [R1], note: x, px: 1}\n    b: {items: [R1], note: x}\n",
                 "scenes:\n  <<: {b: {items: [R1], note: x, px: 1, px: 9}}\n",
                 "scenes:\n  <<: {b: {items: [R1], note: x}}\n  <<: {c: {items: [R1], note: x}}\n",
                 "scenes:\n  <<: {b: {items: [R1], note: x}}\n"):
        def boom(*a, **k):
            raise AssertionError("Redux started")

        out = rv.BUILD / "pc" / "vram-test-ack"
        shutil.rmtree(out, ignore_errors=True)
        (out / "ours").mkdir(parents=True)
        (out / "scenes.bin").write_bytes(rv.write_scenes([rv.Scene(n, 0, 0, b"") for n in "abc"]))
        monkeypatch.setattr(rv, "run_exporter", lambda *a, **k: None)
        monkeypatch.setattr(rv, "run_redux", boom)
        try:
            code = rv.main(["--out", str(out), "--no-export", "--redux", sys.executable,
                            "--acknowledged", str(write_ack(tmp_path / "ack.yaml", text))])
        finally:
            shutil.rmtree(out, ignore_errors=True)
        assert code == 2 and "acknowledged list" in capsys.readouterr().err


@needs_gcc
def test_the_shipped_acknowledged_list_names_real_scenes_and_every_item_is_documented(tmp_path):
    """config/pc_vram_acknowledged.yaml loads against the scenes the exporter writes, and every R item it cites is a bullet of the
    measured record in docs/pc-redux.md."""
    from test_pc_gpusoft import compile_and_link
    exe = compile_and_link(tmp_path)
    out = tmp_path / "v"
    subprocess.run([str(exe), "--export-scenes", str(out)], capture_output=True, check=True)
    names = {s.name for s in rv.parse_scenes((out / "scenes.bin").read_bytes())}
    acks = rv.load_acknowledged(rv.ACK_FILE, names)
    doc = (ROOT / "docs" / "pc-redux.md").read_text()
    for name, ack in acks.items():
        for item in ack.items:
            assert re.search(rf"^\* \*\*{item}\b", doc, re.M), (name, item)


# --- where the outputs go ----------------------------------------------------------------------------------------

@pytest.fixture
def outside(tmp_path):
    """A directory that is certainly not under this repository's build/, whatever TMPDIR pytest's tmp_path lies under (a run with
    TMPDIR=build puts tmp_path inside it): tmp_path itself when it is outside, else a fresh directory under the system's temp or
    /var/tmp, else the test is skipped."""
    build = rv.BUILD.resolve()
    if not tmp_path.resolve().is_relative_to(build):
        yield tmp_path
        return
    for base in ("/tmp", "/var/tmp"):
        if Path(base).is_dir() and not Path(base).resolve().is_relative_to(build):
            d = Path(tempfile.mkdtemp(prefix="mml-outside-", dir=base))
            try:
                yield d
            finally:
                shutil.rmtree(d, ignore_errors=True)
            return
    pytest.skip("no writable directory outside build/ for the 'outside' paths (pytest's tmp_path lies under build/)")


def test_outputs_must_lie_under_build(outside):
    ok = rv.under_build(rv.BUILD / "pc" / "vram-test", "--out")
    assert ok == (rv.BUILD / "pc" / "vram-test").resolve()
    for bad in (outside / "x", Path("/tmp/x"), rv.ROOT / "docs", rv.ROOT, rv.BUILD, rv.BUILD / ".." / "docs", Path("/")):
        with pytest.raises(rv.SetupError, match="not under"):
            rv.under_build(bad, "--out")
    link = outside / "link"
    link.symlink_to(outside)
    with pytest.raises(rv.SetupError):
        rv.under_build(link / "x", "--out")


def test_the_scratch_directory_is_under_build():
    work = rv.make_scratch()
    try:
        assert work.is_dir() and work.resolve().is_relative_to(rv.BUILD.resolve() / "pc" / "vram-work")
    finally:
        work.rmdir()


@pytest.mark.parametrize("flag", ["--out", "--log"])
def test_main_rejects_an_output_outside_build_before_anything_runs(outside, flag, capsys, monkeypatch):
    """An external --out (the system temp directory included) or --log is a setup error (exit 2) that comes before the exporter
    or Redux starts: neither is even looked for, and nothing is created there."""
    def boom(*a, **k):
        raise AssertionError("something ran")

    monkeypatch.setattr(rv, "run_exporter", boom)
    monkeypatch.setattr(rv, "run_redux", boom)
    monkeypatch.setattr(rv.subprocess, "run", boom)
    target = outside / "outside"
    args = [flag, str(target)] + (["--out", str(rv.BUILD / "pc" / "vram-test")] if flag == "--log" else [])
    assert rv.main(args) == 2
    assert "not under" in capsys.readouterr().err
    assert not target.exists() and not (outside / "outside" / "scenes.bin").exists()


# --- the exporter ------------------------------------------------------------------------------------------------

RESET_FILLS = [0x02000000, 0x00000000, 0x01000200, 0x02000000, 0x00000200, 0x01000200,
               0x02000000, 0x01000000, 0x01000200, 0x02000000, 0x01000200, 0x01000200]


def check_framing(scene):
    """The chunking the player relies on, against psx-spx's command lengths (independent of gpu_soft's decoder): kind 0 is one
    whole GP0 command (a polyline ending at its terminator, nothing sooner), an A0h is followed by exactly its image words in
    kind-2 chunks and a C0h by exactly its words in kind-3 chunks, nothing else sits between. Returns the problems."""
    bad, pending, kind_needed, left = [], None, None, 0
    for kind, ws in scene.chunks():
        if left and kind != kind_needed:
            if kind != rv.KIND_GP1:                       # a GP1 may come between
                bad.append(f"a {kind} chunk while {left} words of kind {kind_needed} are owed")
        if kind == rv.KIND_GP0_CMD:
            if left:
                bad.append(f"a command while {left} data words are owed")
            first, total = ws[0], gp0_total(ws[0])
            if total is None:
                if not polyline_ends(first, ws) or any(polyline_ends(first, ws[:k]) for k in range(2, len(ws))):
                    bad.append(f"polyline {first:08x}: not exactly up to its terminator")
            elif len(ws) != total:
                bad.append(f"command {first:08x}: {len(ws)} words, psx-spx says {total}")
            if first >> 24 == 0xA0 and total == len(ws):
                left, kind_needed = data_words(ws[2]), rv.KIND_GP0_DATA
            elif first >> 24 == 0xC0 and total == len(ws):
                left, kind_needed = data_words(ws[2]), rv.KIND_READ
        elif kind in (rv.KIND_GP0_DATA, rv.KIND_READ):
            if kind != kind_needed or len(ws) > left:
                bad.append(f"{len(ws)} kind-{kind} words, {left} owed of kind {kind_needed}")
            left -= min(left, len(ws))
    if left:
        bad.append(f"{left} words still owed at the end")
    return bad


def test_the_framing_check_accepts_a_good_stream_and_rejects_bad_ones():
    good = rv.Scene("g", 0, 0, PROTOCOL_SCENE)
    assert check_framing(good) == []
    cases = {
        "short parameters": chunk(0, 0x02000000, 0),
        "long command": chunk(0, 0xE1000000, 0),
        "upload without data": chunk(0, 0xA0000000, 0, 0x00010002),
        "too many data words": chunk(0, 0xA0000000, 0, 0x00010002) + chunk(2, 1, 2),
        "read data after an upload": chunk(0, 0xA0000000, 0, 0x00010002) + chunk(3, 1),
        "polyline ends early": chunk(0, 0x48FFFFFF, 0, 0x55555555, 0, 0x55555555, 0, 0x55555555),
        "polyline never ends": chunk(0, 0x48FFFFFF, 0, 0x00100010, 0x00200000),
        "read without words": chunk(0, 0xC0000000, 0, 0x00010002),
    }
    for name, words_ in cases.items():
        assert check_framing(rv.Scene(name, 0, 0, words_)), name


def primitive_before_area(scene):
    """The scene's first problem of the kind that made two semi-transparency scenes draw nothing, or None: a primitive (command byte
    20h..7Fh) before the scene has sent both E3h and E4h since its last GP1(00h) (the reset's drawing area is (0,0)-(0,0): everything is clipped)."""
    seen = set()
    for kind, ws in scene.chunks():
        if kind == rv.KIND_GP1:
            if any((w >> 24) & 0x3F == 0 for w in ws):      # GP1(00h) and its mirrors 40h, 80h, C0h reset the drawing area
                seen = set()
            continue
        if kind != rv.KIND_GP0_CMD:
            continue
        cmd = ws[0] >> 24
        if cmd in (0xE3, 0xE4):
            seen.add(cmd)
        elif 0x20 <= cmd <= 0x7F and seen != {0xE3, 0xE4}:
            return f"{scene.name}: primitive {ws[0]:08x} before E3h/E4h"
    return None


def test_the_area_check_flags_a_primitive_before_the_drawing_area_is_set():
    rect = chunk(0, 0x60FFFFFF, 0, 0x00010001)
    area = chunk(0, 0xE3000000) + chunk(0, 0xE40FFBFF)
    assert primitive_before_area(rv.Scene("ok", 0, 0, area + rect)) is None
    assert primitive_before_area(rv.Scene("none", 0, 0, rect)) is not None
    assert primitive_before_area(rv.Scene("half", 0, 0, chunk(0, 0xE3000000) + rect)) is not None
    assert primitive_before_area(rv.Scene("fills only", 0, 0, chunk(0, 0x02000000, 0, 0x00010010))) is None
    reset = chunk(1, 0)
    assert primitive_before_area(rv.Scene("reset", 0, 0, area + rect + reset + rect)) is not None
    assert primitive_before_area(rv.Scene("reset, area again", 0, 0, area + rect + reset + area + rect)) is None
    for gp1 in (0x00000000, 0x40000000, 0x80000000, 0xC0000000):        # GP1 commands mirror: 40h..FFh act as 00h..3Fh
        assert primitive_before_area(rv.Scene("mirror", 0, 0, area + chunk(1, gp1) + rect)) is not None, hex(gp1)
    assert primitive_before_area(rv.Scene("not a reset", 0, 0, area + chunk(1, 0x01000000, 0x41000000) + rect)) is None
    assert primitive_before_area(rv.Scene("reset in a chunk", 0, 0, area + chunk(1, 0x01000000, 0x80000000) + rect)) is not None


GUARD_PROBE = r"""
#include "scenes.h"
#include "gpu_soft.h"
#include "words.h"
#include <stdlib.h>
#include <string.h>

/* argv: DIR CASE GP1WORD; a visible rectangle after E3h/E4h, GP1(GP1WORD), a second rectangle, with E3h/E4h again if CASE is "again" */
int main(int argc, char **argv) {
    int again = argc > 2 && strcmp(argv[2], "again") == 0;
    u32 gp1 = argc > 3 ? (u32)strtoul(argv[3], NULL, 16) : 0;

    if (scenes_open(argv[1]) != 0) {
        return 2;
    }
    scenes_begin("guard", 0, 0);
    GP0(0xE3000000u);
    GP0(0xE407FFFFu);
    GP0(0x60FFFFFFu, 0x00100010u, 0x00080008u);
    gpu_soft_gp1(gp1);
    if (again) {
        GP0(0xE3000000u);
        GP0(0xE407FFFFu);
    }
    GP0(0x60FFFFFFu, 0x00640064u, 0x00080008u);
    scenes_end();
    return scenes_close() == 0 ? 0 : 1;
}
"""


@needs_gcc
def test_the_exporter_rejects_a_primitive_drawn_after_a_gp1_reset_without_the_drawing_area(tmp_path):
    """The recorder's own guard (scenes.c), through its real failure exit: after GP1(00h) (or a mirror, 40h/80h/C0h) the area is
    the reset's again, a drawn primitive is an error even though the VRAM the first one drew stays; sending E3h/E4h again is fine."""
    from test_pc_gpusoft import PC, ROOT, SOURCES
    flags = ["-m64", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing",
             "-fno-pie", "-fcommon", f'-DPC_REPO_ROOT="{ROOT}"', f"-I{ROOT / 'include'}", f"-I{PC / 'runtime'}", f"-I{PC / 'gpu'}",
             f"-I{PC / 'gpusoft'}"]
    probe = tmp_path / "probe.c"
    probe.write_text(GUARD_PROBE)
    srcs = [probe] + [src for src in SOURCES if src.name != "gpusoft.c"]
    objs = []
    for i, src in enumerate(srcs):
        obj = tmp_path / f"p{i}.o"
        subprocess.run(["gcc", *flags, "-c", str(src), "-o", str(obj)], check=True)
        objs.append(str(obj))
    exe = tmp_path / "probe"
    subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(exe), *objs, "-T", str(PC / "runtime" / "arena.ld")], check=True)

    def run(case, gp1):
        r = subprocess.run([str(exe), str(tmp_path / f"out-{case}-{gp1}"), case, gp1], capture_output=True, text=True)
        return r.returncode, r.stderr

    for gp1 in ("00000000", "40000000", "80000000", "C0000000"):
        code, err = run("plain", gp1)
        assert code == 1 and "before the scene has set both corners of the drawing area" in err, (gp1, code, err)
        assert "none of its primitives changed" not in err                   # the first rectangle's pixels stay: GP1 keeps the VRAM
        assert run("again", gp1) == (0, "")
    # a GP1 that is not a reset leaves the area alone
    assert run("plain", "01000000") == (0, "")
    assert run("plain", "41000000") == (0, "")
    # the probe's scene, recorded: the same sequence the Python check judges
    scene = rv.parse_scenes((tmp_path / "out-plain-01000000" / "scenes.bin").read_bytes())[0]
    assert primitive_before_area(scene) is None
    scene = rv.parse_scenes((tmp_path / "out-plain-00000000" / "scenes.bin").read_bytes())[0]
    assert primitive_before_area(scene) is not None


@needs_gcc
def test_the_exporter_writes_scenes_that_start_from_a_reset_and_fit_the_guest(tmp_path):
    from test_pc_gpusoft import compile_and_link
    exe = compile_and_link(tmp_path)
    out = tmp_path / "vram"
    r = subprocess.run([str(exe), "--export-scenes", str(out)], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    assert r.stdout.strip().endswith(f"exported {len(rv.parse_scenes((out / 'scenes.bin').read_bytes()))} scenes to {out}")
    scenes = rv.parse_scenes((out / "scenes.bin").read_bytes())
    names = [s.name for s in scenes]
    assert len(names) == len(set(names)) and {"ot-scene", "tim-scene", "fill-basic", "tex-quad-15-raw"} <= set(names)
    assert {"xfer-cpu-size-w1025", "xfer-cpu-size-h0", "xfer-vram-size-w0", "xfer-vram-size-h512", "xfer-vram-size-h513", "read-right", "read-bottom", "read-both",
            "read-odd", "read-size-w0"} <= set(names)
    assert len(list((out / "ours").iterdir())) == len(scenes)
    for s in scenes:
        assert primitive_before_area(s) is None, s.name
        assert len(s.words) <= rv.IN_BUF_SIZE, s.name
        assert len(s.reads()) * 4 <= rv.LOG_SIZE, s.name
        chunks = s.chunks()
        # every scene opens with GP1(00h) then four GP0(02h) fills of 512 x 256 that clear the VRAM, each a command of its own
        # (a 400h x 200h fill would be empty under psx-spx's masking): both renderers start from the same state
        assert chunks[0] == (1, [0]), s.name
        assert [c for k, c in chunks[1:5] if k == 0] == [RESET_FILLS[i:i + 3] for i in (0, 3, 6, 9)], s.name
        assert check_framing(s) == [], s.name
    for i in range(len(scenes)):
        assert (out / "ours" / f"{i:04d}.vram").stat().st_size == rv.VRAM_BYTES
    # the read scenes carry the words gpu_soft read (what the comparison expects of Redux): 15 pixels are 8 words
    by_name = {s.name: s for s in scenes}
    assert len(by_name["read-odd"].reads()) == 8 and len(by_name["read-right"].reads()) == 16
    assert len(by_name["read-row"].reads()) == 1024 and len(by_name["read-size-w0"].reads()) == 512
    # the isolated upload-size cases are single scenes that end with GP1(01h)
    assert by_name["xfer-cpu-size-w1025"].chunks()[-1] == (1, [0x01000000])
    # deterministic: a second export is identical
    out2 = tmp_path / "vram2"
    subprocess.run([str(exe), "--export-scenes", str(out2)], capture_output=True, check=True)
    assert (out / "scenes.bin").read_bytes() == (out2 / "scenes.bin").read_bytes()
    assert (out / "ours" / "0000.vram").read_bytes() == (out2 / "ours" / "0000.vram").read_bytes()


@needs_gcc
def test_the_exported_vram_of_the_first_scenes_is_the_tested_scene(tmp_path):
    """The ot-scene's saved VRAM is the one whose hash pc_gpusoft prints for the part-1 scene."""
    from test_pc_gpusoft import compile_and_link
    exe = compile_and_link(tmp_path)
    r = subprocess.run([str(exe)], capture_output=True, text=True)
    want = int(r.stdout.split("scene VRAM hash 0x")[1][:8], 16)
    subprocess.run([str(exe), "--export-scenes", str(tmp_path / "v")], capture_output=True, check=True)
    h = 2166136261
    for byte in (tmp_path / "v" / "ours" / "0000.vram").read_bytes():
        h = ((h ^ byte) * 16777619) & 0xFFFFFFFF
    assert h == want


@needs_gcc
def test_the_oversized_copy_scenes_keep_source_and_destination_distinguishable(tmp_path):
    """xfer-vram-size-h512/-h513 (pcredux r3): the 512 source rows hold 512 distinct nonzero codes, the destination band (x 500..899)
    is disjoint from the source band (x 0..399) and starts as 0, so a copy that is ignored, one row, or 512 rows (with the 513th
    the first again) can be told apart whatever the clamp, mask, wrap or restart at the edge. gpu_soft's own result is checked
    here: 512 rows for height 512, exactly one row (psx-spx's masked height 1) for 513."""
    from test_pc_gpusoft import compile_and_link
    exe = compile_and_link(tmp_path)
    out = tmp_path / "v"
    subprocess.run([str(exe), "--export-scenes", str(out)], capture_output=True, check=True)
    names = [s.name for s in rv.parse_scenes((out / "scenes.bin").read_bytes())]

    def vram(name):
        data = (out / "ours" / f"{names.index(name):04d}.vram").read_bytes()
        return struct.unpack(f"<{rv.VRAM_W * rv.VRAM_H}H", data)

    def px(v, x, y):
        return v[y * rv.VRAM_W + x]

    for name, rows in (("xfer-vram-size-h512", 512), ("xfer-vram-size-h513", 1)):
        v = vram(name)
        codes = [px(v, 0, r) for r in range(512)]
        assert len(set(codes)) == 512 and 0 not in codes                    # every source row has a code of its own
        assert all(px(v, x, r) == codes[r] for r in range(512) for x in (0, 399))     # across the band
        assert all(px(v, x, y) == 0 for y in range(512) for x in (400, 499, 900, 1023))   # nothing outside the two bands
        copied = [y for y in range(512) if px(v, 500, y) != 0]
        assert len(copied) == rows, name
        for y in copied:
            assert px(v, 500, y) == codes[(y - 300) % 512] and px(v, 899, y) == px(v, 500, y), (name, y)
    # the width-1025 copy: 1024 distinct nonzero column values on two source rows; gpu_soft's masked width is 1, one column lands at
    # (100, 200..201), a renderer that copies 1024 columns fills both rows (every column a different value)
    v = vram("xfer-vram-size-w1025")
    assert sorted({px(v, x, 0) for x in range(1024)}) == list(range(1, 1025)) and [px(v, x, 1) for x in range(1024)] == [px(v, x, 0) for x in range(1024)]
    assert [x for x in range(1024) if px(v, x, 200) != 0] == [100] and [x for x in range(1024) if px(v, x, 201) != 0] == [100]
    assert px(v, 100, 200) == px(v, 0, 0) == 1 and px(v, 100, 201) == 1
