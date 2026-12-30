-- redux/libsnd_probe.lua
-- Passive probe of the sound-library calls the game makes on its way to the title, the New Game menu and the first stage inside
-- PCSX-Redux (docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"; tools/pc/redux_libsnd.py runs it). It does not drive the game:
-- redux/boot_smoke.lua does (title -> New Game menu -> first stage -> N live frames) and loads this file at its end when
-- MML_SMOKE_PROBE names it. It records facts only (addresses, arguments, return values, sizes, counts and offsets; never memory
-- contents) in the file named by MML_LIBSND_LOG, appended as the run goes and flushed every vsync, so a run stopped from outside
-- leaves what it saw (without the `end` line, which the runner treats as an incomplete run).
--
-- MML_LIBSND_SYMS is a Lua chunk written by the runner from the ELF:
--   { Game_stage = addr, Main_gp = value,
--     Funcs = { Name = addr, ... },                       the library functions watched (entry breakpoints)
--     Sites = { { addr = <return address>, fn = Name }, ... },   one per `jal` to a watched function in main.elf, addr = jal + 8
--     Lib = { { lo, hi }, ... },                          main.elf's library text (sorted, merged, hi exclusive): not game code
--     Vab_open = Name, Vab_close = Name }
--
-- What it logs (a phase is `<smoke state>/win=0x<word at 0x80100000>/gs=<Game_stage>`; only while gp is ROCK_NEO's: LOGO.EXE has
-- its own gp and its own library):
--   libsnd 2
--   call <seq> <phase> <fn> a0=<hex> a1=<hex> a2=<hex> a3=<hex> ra=<hex> from=<game|lib> frame=<n>
--                                            at every entry (from: where ra lies; frame: the GPU::Vsync events seen so far)
--   ret <seq> v0=<hex>                       at the return address of the call: the Exec breakpoint on every `jal` site's jal + 8
--                                            (a call without a `ret` line returned through a path with no such breakpoint; the runner
--                                            fails a run holding one, and so a pending list overflowing is an `error` line)
--   vab <seq> id=<n> head=<hex> form=<0|1> ver=<n> fsize=<n> ps=<n> ts=<n> vs=<n> vagtab=<hex> vagsum8=<n> vagn=<n> hsize=<n>
--       changed=<n> ranges=<lo>-<hi>[,...]   after SsVabOpenHeadSticky returned: the head's header fields as numbers (fsize the
--       file size, ps programs, ts tones, vs VAGs; vagtab the offset of the 256-entry VAG size table implied by ps, vagsum8 the sum
--       of its halfwords times 8, vagn how many are non-zero, hsize = vagtab + 0x200, the head size implied), the number of bytes
--       of the head that the call changed in place and the offset ranges of the changes (offsets only)
--   key <frame> on|off <mask hex> in=<seq|-> pc=<hex>   a store to KON (0x1F801D88/8A) or KOFF (0x1F801D8C/8E); mask = the 24
--                                            voice bits the store set: only the bytes it wrote count (a byte store of KON+1
--                                            gives voices 8..15, of KON+3 none; a zero byte gives mask 0, still a line); in = the
--                                            innermost watched call not yet returned, - when none (the sequencer's interrupt callback)
--   voice <frame> <v> vl=<hex> vr=<hex> pitch=<hex> addr=<hex> adsr1=<hex> adsr2=<hex> repeat=<hex>   after a key-on line, one per
--                                            voice it keys on: that voice's registers as last written (addr and repeat in bytes,
--                                            the register times 8; `?` = never written since the probe started)
--   tick <frame> <n> after=<seq>             at every entry of the library's sequencer tick (SsSeqCalledTbyT, main gp): n counts
--                                            them, after = the seq of the last call logged before it (D9 R1)
--   reg <frame> <address> <old|?> <new> in=<seq|-> gp=<main|other> pc=<hex>   a store to a reverb register: every one to vLOUT/vROUT,
--                                            mBASE and the 32 preset registers, a value change of EON, a bit-7 change of SPUCNT (D9 R1)
--   spuread ... / snap ... / snapv ... / snapram ...   opt-in (MML_LIBSND_READS, MML_LIBSND_SNAPS): the library's ENVX/ENDX loads
--                                            with their values, and save-state figures of the SPU (D9 R1, R3; the block "D9 R1/R3")
--   headread <phase> id=<n> from=<game|lib> off=<hex> w=<bytes> n=<count>   at the end: loads from the head region by pc, per offset
--   phase <phase> frames=<n>                 vsyncs seen in the phase
--   spu <hex address> <n>                    at the end: the stores seen per SPU register halfword (main gp only)
--   bios_writes <n>                          at the end: SPU stores whose pc lies in BIOS ROM (any gp): counted, never decoded
--   error <k> <text>                         a handler error or a failed log write (at most 5 texts)
--   end errors=<n> calls=<n> rets=<n>        last line, written only by the final dump (boot_smoke.lua's finish() calls
--                                            MML_SMOKE.on_finish before it quits)
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in the global MML_LIBSND; every handler
-- runs under pcall; every breakpoint handler returns true (a false deletes the breakpoint).
--
-- The SPU shadow: one Write breakpoint over the SPU registers (0x1F801C00, 0x200 bytes). Its invoker runs just before the store and
-- is not told the value, so the probe decodes the instruction at pc (or pc - 4, a store in a branch delay slot), checks that it is
-- an sb/sh/sw whose address (rs + imm) lies in the range, and reads the source register (redux/frame_probe.lua does the same for
-- GP1). Only RAM is fetched: a candidate pc in BIOS ROM (physical 0x1FC00000 and up) is never read (docs/legal.md, the BIOS is a
-- black box); such a store is counted in bios_writes and not decoded. The shadow is kept for every store (any gp); lines are written
-- only while gp is the main EXE's. The probe never writes a register, and SPU RAM (filled by DMA) is not looked at: the sample
-- address is the voice's start register. The store rule (decode, split into halfwords, key masks) is the pure block marked
-- `>>> store rule` below; tests/test_redux_libsnd.py runs it under a stock Lua and mirrors it in Python over its case table, and
-- the probe runs the same cases when it loads (a mismatch is an `error` line).

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_LIBSND_LOG"), "MML_LIBSND_LOG not set")
local SYMS = assert(dofile(assert(os.getenv("MML_LIBSND_SYMS"), "MML_LIBSND_SYMS not set")), "MML_LIBSND_SYMS returned nothing")
local SMOKE = assert(MML_SMOKE, "libsnd_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")
-- Optional scripted input (tools/pc/redux_libsnd.py --press): MML_LIBSND_FRAME_PROBE names redux/frame_probe.lua, which this file loads
-- first so that its game-event presses (MML_FRAME_PRESS) drive the pad and its last moment ends the run; the boot smoke then runs with
-- MML_SMOKE_NO_INPUT=1. Its final dump is chained from ours below.
local FRAME_PROBE = os.getenv("MML_LIBSND_FRAME_PROBE")
local frame_finish
if FRAME_PROBE then
    dofile(FRAME_PROBE)
    frame_finish = SMOKE.on_finish
end

MML_LIBSND = { handles = {}, errors = {}, nerrors = 0, seq = 0, rets = 0, pending = {}, heads = {}, reads = {}, read_order = {},
               frames = {}, frame_order = {}, vsync = 0, spu = {}, spu_writes = {}, spu_order = {}, bios_writes = 0 }
local P = MML_LIBSND

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local R = PCSX.getRegisters()
local RAM_MASK = 0x1FFFFF
local MAIN_GP = assert(SYMS.Main_gp, "MML_LIBSND_SYMS has no Main_gp")
local GAME_STAGE = assert(SYMS.Game_stage, "MML_LIBSND_SYMS has no Game_stage")
local LIB = assert(SYMS.Lib, "MML_LIBSND_SYMS has no Lib")
local HEAD_CAP = 0x20000        -- a head implied larger than this is not watched (the header was not what it was taken for)
local PENDING_CAP = 64

local function u32(a) return ffi.cast("uint32_t*", mem + bit.band(a, RAM_MASK))[0] end
local function u16(a) return ffi.cast("uint16_t*", mem + bit.band(a, RAM_MASK))[0] end
local function hex(v) return string.format("0x%08x", v) end


local f, f_why = io.open(LOG_PATH, "w")
assert(f, "cannot open the log: " .. tostring(f_why))

local function note_error(what)
    P.nerrors = P.nerrors + 1
    local text = tostring(what):gsub("[^%w%.:=/_ %-%(%)]", "?"):sub(1, 120)
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
    print("libsnd_probe: " .. text)
end

local function w(...)
    local ok, why = f:write(string.format(...))
    if not ok then note_error("cannot write the log: " .. tostring(why)) end
end

local function in_lib(a)
    a = bit.band(a, 0x1FFFFFFF) + 0x80000000      -- KSEG0 form
    local lo, hi = 1, #LIB
    while lo <= hi do
        local mid = math.floor((lo + hi) / 2)
        local r = LIB[mid]
        if a < r[1] then hi = mid - 1 elseif a >= r[2] then lo = mid + 1 else return true end
    end
    return false
end

local function phase_key()
    local win = u32(0x80100000)
    local gs = mem[bit.band(GAME_STAGE, RAM_MASK)]    -- a signed byte
    if gs >= 128 then gs = gs - 256 end
    return string.format("%s/win=0x%x/gs=%d", SMOKE.state, win, gs)
end

-- --- the head of a VAB ---------------------------------------------------------------------------------------------------
-- Public VAB layout (the PS1 sound-bank file format): a 32-byte header (form, version, id, file size, programs, tones, VAGs, ...),
-- 128 program records of 16 bytes, 16 tone records of 32 bytes per program that exists, and a table of 256 halfwords, the VAG sizes
-- in units of 8 bytes. The head is everything before the first VAG.
local function head_fields(head)
    local ps = u16(head + 0x12)
    local vagtab = 0x20 + 0x800 + 0x200 * ps
    local d = { form = (u32(head) == 0x56414270) and 1 or 0, ver = u32(head + 4), fsize = u32(head + 12), ps = ps,
                ts = u16(head + 0x14), vs = u16(head + 0x16), vagtab = vagtab, vagsum8 = 0, vagn = 0 }
    d.hsize = vagtab + 0x200
    if d.hsize <= HEAD_CAP and bit.band(head, RAM_MASK) + d.hsize <= 0x200000 then
        for i = 0, 255 do
            local v = u16(head + vagtab + 2 * i)
            d.vagsum8 = d.vagsum8 + 8 * v
            if v ~= 0 then d.vagn = d.vagn + 1 end
        end
    end
    return d
end

local function snapshot(head, size)
    local t = ffi.new("uint8_t[?]", size)
    ffi.copy(t, mem + bit.band(head, RAM_MASK), size)
    return t
end

local function changed_ranges(before, head, size)
    local now = mem + bit.band(head, RAM_MASK)
    local n, ranges, lo = 0, {}, nil
    for i = 0, size - 1 do
        if before[i] ~= now[i] then
            n = n + 1
            if not lo then lo = i end
        elseif lo then
            ranges[#ranges + 1] = string.format("0x%x-0x%x", lo, i - 1)
            lo = nil
        end
    end
    if lo then ranges[#ranges + 1] = string.format("0x%x-0x%x", lo, size - 1) end
    return n, ranges
end

local function on_head_read(id, base)
    return function(address, width)
        local key = string.format("%s id=%d from=%s off=0x%x w=%d", phase_key(), id,
                                  in_lib(R.pc) and "lib" or "game", bit.band(address, 0x1FFFFFFF) - bit.band(base, 0x1FFFFFFF), width)
        local e = P.reads[key]
        if not e then
            e = { key = key, n = 0 }
            P.reads[key] = e
            P.read_order[#P.read_order + 1] = key
        end
        e.n = e.n + 1
        return true
    end
end

local function guarded(fn)
    return function(...)
        local ok, err = pcall(fn, ...)
        if not ok then note_error("handler error: " .. tostring(err)) end
        return true
    end
end

local function drop_head(id)
    local h = P.heads[id]
    if h and h.bp then
        h.bp:remove()
        h.bp = nil
    end
end

-- --- entries and returns -------------------------------------------------------------------------------------------------
local function on_entry(name)
    if R.GPR.n.gp ~= MAIN_GP then return end
    P.seq = P.seq + 1
    local seq, ra = P.seq, R.GPR.n.ra
    w("call %d %s %s a0=%s a1=%s a2=%s a3=%s ra=%s from=%s frame=%d\n", seq, phase_key(), name, hex(R.GPR.n.a0), hex(R.GPR.n.a1),
      hex(R.GPR.n.a2), hex(R.GPR.n.a3), hex(ra), in_lib(ra) and "lib" or "game", P.vsync)
    local entry = { seq = seq, ra = ra, name = name }
    if name == SYMS.Vab_open then
        local head, id = R.GPR.n.a0, bit.band(R.GPR.n.a1, 0xFFFF)
        local d = head_fields(head)
        entry.head, entry.id, entry.fields = head, id, d
        if d.hsize <= HEAD_CAP and bit.band(head, RAM_MASK) + d.hsize <= 0x200000 then
            entry.before = snapshot(head, d.hsize)
            drop_head(id)
            P.heads[id] = { bp = PCSX.addBreakpoint(head, "Read", d.hsize, "libsnd head " .. id, guarded(on_head_read(id, head))) }
        else
            note_error(string.format("head 0x%08x implies a size of 0x%x", head, d.hsize))
        end
    elseif name == SYMS.Vab_close then
        drop_head(bit.band(R.GPR.n.a0, 0xFFFF))
    end
    P.pending[#P.pending + 1] = entry
    if #P.pending > PENDING_CAP then
        -- an entry whose return was never seen is evidence lost: report it (the runner fails the run on any error), never drop it quietly
        local dropped = table.remove(P.pending, 1)
        note_error(string.format("pending calls exceed %d: the return of call %d (%s) was never seen", PENDING_CAP, dropped.seq, dropped.name))
    end
end

local function on_return(address)
    if R.GPR.n.gp ~= MAIN_GP then return end
    for i = #P.pending, 1, -1 do
        local e = P.pending[i]
        if e.ra == address then
            table.remove(P.pending, i)
            P.rets = P.rets + 1
            w("ret %d v0=%s\n", e.seq, hex(R.GPR.n.v0))
            if e.fields then
                local d = e.fields
                if P.vab_hook then P.vab_hook(e.id, e.head, R.GPR.n.v0) end
                local n, ranges = 0, {}
                if e.before then n, ranges = changed_ranges(e.before, e.head, d.hsize) end
                w("vab %d id=%d head=%s form=%d ver=%d fsize=%d ps=%d ts=%d vs=%d vagtab=0x%x vagsum8=%d vagn=%d hsize=%d changed=%d ranges=%s\n",
                  e.seq, e.id, hex(e.head), d.form, d.ver, d.fsize, d.ps, d.ts, d.vs, d.vagtab, d.vagsum8, d.vagn, d.hsize, n,
                  #ranges > 0 and table.concat(ranges, ",") or "-")
            end
            return
        end
    end
end

-- --- the SPU shadow -------------------------------------------------------------------------------------------------------
-- >>> store rule (pure: only `bit` and plain Lua 5.1/5.4 syntax, no ffi, PCSX or probe state; the tests cut this block out and run it)
local SPU_LO, SPU_SIZE = 0x1F801C00, 0x200
local KON, KOFF = 0x1F801D88, 0x1F801D8C
local STORE_WIDTH = { [0x28] = 1, [0x29] = 2, [0x2B] = 4 }     -- sb, sh, sw
local STORE_OP = { [1] = 0x28, [2] = 0x29, [4] = 0x2B }
local STORE = {}

function STORE.in_bios(pc) return bit.band(pc, 0x1FFFFFFF) >= 0x1FC00000 end

-- The store about to happen into the SPU range at one of pcs (R.pc, then R.pc - 4 for a store in a delay slot): returns
-- (physical address, width, value masked to the width, pc); "bios" when a candidate pc lies in BIOS ROM and no RAM candidate
-- decodes (the ROM is never fetched); nil when none decodes. fetch(pc) reads an instruction word from RAM, reg(i) register i.
function STORE.pick(pcs, fetch, reg)
    local bios = false
    for _, pc in ipairs(pcs) do
        if STORE.in_bios(pc) then
            bios = true
        else
            local ins = fetch(pc)
            local width = STORE_WIDTH[bit.rshift(ins, 26)]
            if width then
                local rs, rt = bit.band(bit.rshift(ins, 21), 31), bit.band(bit.rshift(ins, 16), 31)
                local imm = bit.band(ins, 0xFFFF)
                if imm >= 0x8000 then imm = imm - 0x10000 end
                local ea = bit.band(reg(rs) + imm, 0x1FFFFFFF)
                if ea >= SPU_LO and ea < SPU_LO + SPU_SIZE then
                    local v = reg(rt)
                    if width == 1 then v = bit.band(v, 0xFF) elseif width == 2 then v = bit.band(v, 0xFFFF) end
                    return ea, width, v, pc
                end
            end
        end
    end
    if bios then return "bios" end
    return nil
end

-- A store as halfwords { address, value, enable }: value is the halfword after the store (a byte store merges into the shadow's
-- old halfword, spu[address], 0 when never written), enable the bytes of it the store wrote (0x00FF / 0xFF00 for sb, 0xFFFF else).
function STORE.split(spu, ea, width, value)
    if width == 4 then
        return { { ea, bit.band(value, 0xFFFF), 0xFFFF }, { ea + 2, bit.band(bit.rshift(value, 16), 0xFFFF), 0xFFFF } }
    end
    local a = bit.band(ea, bit.bnot(1))
    if width == 2 then return { { a, bit.band(value, 0xFFFF), 0xFFFF } } end
    local old = spu[a] or 0
    if ea == a then return { { a, bit.bor(bit.band(old, 0xFF00), bit.band(value, 0xFF)), 0x00FF } } end
    return { { a, bit.bor(bit.band(old, 0x00FF), bit.lshift(bit.band(value, 0xFF), 8)), 0xFF00 } }
end

-- The voice bits a halfword (a, value, enable) sets in the 24-bit key register at base (KON or KOFF): only the bytes written count
-- (the merged-in old byte is the shadow, not a key command); the upper half holds voices 16..23 in its low byte. nil: not that register.
function STORE.key_bits(a, value, enable, base)
    local bits = bit.band(value, enable)
    if a == base then return bits end
    if a == base + 2 then return bit.lshift(bit.band(bits, 0xFF), 16) end
    return nil
end

-- Applies a decoded store to the shadow spu (address -> halfword): returns the addresses written (in range) and the key masks set,
-- keys.on / keys.off (nil when the store did not touch KON / KOFF).
function STORE.apply(spu, ea, width, value)
    local written, keys = {}, {}
    for _, h in ipairs(STORE.split(spu, ea, width, value)) do
        local a, v, enable = h[1], h[2], h[3]
        if a < SPU_LO + SPU_SIZE then
            spu[a] = v
            written[#written + 1] = a
            local on, off = STORE.key_bits(a, v, enable, KON), STORE.key_bits(a, v, enable, KOFF)
            if on then keys.on = bit.bor(keys.on or 0, on) end
            if off then keys.off = bit.bor(keys.off or 0, off) end
        end
    end
    return written, keys
end

-- One case of STORE.CASES against a shadow carried from case to case: pc is what the breakpoint reports; the store (an sb/sh/sw with
-- rs = 1 holding the KSEG0 form of ea, rt = 2 the value, imm 0) sits at pc, or at pc - 4 when the case's 9th field is "delay" (pc then
-- holds a non-store word). pick looks at pc and pc - 4. Returns the result (on, off, none, bios or nodecode), the mask, the shadow
-- halfword at ea afterwards and how many words were fetched.
function STORE.run_case(spu, c)
    local pc, ea, width, value = c[2], c[3], c[4], c[5]
    local at = pc
    if c[9] == "delay" then at = pc - 4 end
    local ins = bit.bor(bit.lshift(STORE_OP[width], 26), bit.bor(bit.lshift(1, 21), bit.lshift(2, 16)))
    local fetches = 0
    local function fetch(p)
        fetches = fetches + 1
        if p == at then return ins end
        return 0
    end
    local function reg(i)
        if i == 1 then return bit.bor(ea, 0x80000000) end
        if i == 2 then return value end
        return 0
    end
    local got, gw, gv = STORE.pick({ pc, pc - 4 }, fetch, reg)
    local result, mask = "none", 0
    if got == "bios" then
        result = "bios"
    elseif got == nil then
        result = "nodecode"
    else
        local _, keys = STORE.apply(spu, got, gw, gv)
        if keys.off then result, mask = "off", keys.off end
        if keys.on then result, mask = "on", keys.on end
    end
    return result, mask, spu[bit.band(ea, bit.bnot(1))] or 0, fetches
end

-- Every case in order on one shadow: a list of mismatch texts (empty when the rule holds). A bios case must fetch nothing.
function STORE.check()
    local spu, bad = {}, {}
    for _, c in ipairs(STORE.CASES) do
        local result, mask, shadow, fetches = STORE.run_case(spu, c)
        if result ~= c[6] or mask ~= c[7] or shadow ~= c[8] or (result == "bios") ~= (fetches == 0) then
            bad[#bad + 1] = string.format("store rule case %s gave %s mask=0x%06x shadow=0x%04x fetches=%d", c[1], result, mask, shadow, fetches)
        end
    end
    return bad
end

-- >>> store cases (one sequence on one shadow: { name, pc, ea, width, value, result, mask, shadow halfword at ea afterwards[, "delay"] })
STORE.CASES = {
    { "kon_half_0100",       0x80012000, 0x1F801D88, 2, 0x0100,     "on",   0x000100, 0x0100 },
    { "kon_byte_01_after",   0x80012004, 0x1F801D88, 1, 0x01,       "on",   0x000001, 0x0101 },
    { "kon_plus1_byte",      0x80012008, 0x1F801D89, 1, 0x02,       "on",   0x000200, 0x0201 },
    { "kon_zero_byte_after", 0x8001200C, 0x1F801D88, 1, 0x00,       "on",   0x000000, 0x0200 },
    { "kon_plus2_byte",      0x80012010, 0x1F801D8A, 1, 0x80,       "on",   0x800000, 0x0080 },
    { "kon_plus3_byte",      0x80012014, 0x1F801D8B, 1, 0x7F,       "on",   0x000000, 0x7F80 },
    { "kon_word",            0x80012018, 0x1F801D88, 4, 0x00FF00F0, "on",   0xFF00F0, 0x00F0 },
    { "koff_half",           0x8001201C, 0x1F801D8C, 2, 0x0003,     "off",  0x000003, 0x0003 },
    { "koff_zero_hi_after",  0x80012020, 0x1F801D8D, 1, 0x00,       "off",  0x000000, 0x0003 },
    { "voice0_pitch_byte",   0x80012024, 0x1F801C05, 1, 0x10,       "none", 0x000000, 0x1000 },
    { "delay_slot_sh",       0x0001202C, 0x1F801D88, 2, 0x0004,     "on",   0x000004, 0x0004, "delay" },
    { "bios_kseg1_pc",       0xBFC01234, 0x1F801D88, 2, 0xFFFF,     "bios", 0x000000, 0x0004 },
    { "bios_kseg0_pc",       0x9FC00010, 0x1F801D8C, 1, 0xFF,       "bios", 0x000000, 0x0003 },
}
-- <<< store cases
-- <<< store rule

for _, why in ipairs(STORE.check()) do note_error(why) end

local function vreg(v, off)
    local x = P.spu[SPU_LO + 16 * v + off]
    if x == nil then return "?" end
    return string.format("0x%x", x)
end

local function vreg8(v, off)
    local x = P.spu[SPU_LO + 16 * v + off]
    if x == nil then return "?" end
    return string.format("0x%x", x * 8)
end

local function log_key(on, mask, pc)
    local inner = P.pending[#P.pending]
    w("key %d %s 0x%06x in=%s pc=%s\n", P.vsync, on and "on" or "off", mask, inner and tostring(inner.seq) or "-", hex(pc))
    if not on then return end
    for v = 0, 23 do
        if bit.band(mask, bit.lshift(1, v)) ~= 0 then
            w("voice %d %d vl=%s vr=%s pitch=%s addr=%s adsr1=%s adsr2=%s repeat=%s\n", P.vsync, v, vreg(v, 0), vreg(v, 2),
              vreg(v, 4), vreg8(v, 6), vreg(v, 8), vreg(v, 0xA), vreg8(v, 0xE))
        end
    end
end

-- The reverb registers' stores get a `reg` line (D9 R1, docs/sound-d9-plan.md "Redux recordings"): every store to vLOUT/vROUT
-- (+0x184/6), mBASE (+0x1A2) and the 32 preset registers (+0x1C0..+0x1FE), the same value again included (RVB_REG true: they are
-- written a few times a run, and a repeat tells which call programs them); EON (+0x198/A) only when its value changes, SPUCNT
-- (+0x1AA) only when its bit 7, the reverb master enable, changes (RVB_REG "change": the key ons and the voice code write them).
local SPUCNT = SPU_LO + 0x1AA
local RVB_REG = { [SPU_LO + 0x184] = true, [SPU_LO + 0x186] = true, [SPU_LO + 0x198] = "change", [SPU_LO + 0x19A] = "change",
                  [SPU_LO + 0x1A2] = true, [SPUCNT] = "change" }
for off = 0x1C0, 0x1FE, 2 do RVB_REG[SPU_LO + off] = true end

-- The instruction words come from main RAM only (u32 masks into its 2 MB); STORE.pick never passes it a BIOS ROM pc.
local function on_spu_write()
    local ea, width, value, pc = STORE.pick({ R.pc, R.pc - 4 }, u32, function(i) return R.GPR.r[i] end)
    if ea == "bios" then
        P.bios_writes = P.bios_writes + 1
        return
    end
    if not ea then
        note_error(string.format("an SPU store at pc 0x%08x did not decode", R.pc))
        return
    end
    local main = R.GPR.n.gp == MAIN_GP
    local before = {}
    for _, h in ipairs(STORE.split(P.spu, ea, width, value)) do before[h[1]] = P.spu[h[1]] or false end
    local written, keys = STORE.apply(P.spu, ea, width, value)
    for _, a in ipairs(written) do
        local old, new = before[a], P.spu[a]
        local kind = RVB_REG[a]
        if kind == true or (kind and old ~= new and (a ~= SPUCNT or not old or bit.band(bit.bxor(old, new), 0x80) ~= 0)) then
            local inner = P.pending[#P.pending]
            w("reg %d 0x%08x %s 0x%04x in=%s gp=%s pc=%s\n", P.vsync, a, old and string.format("0x%04x", old) or "?", new,
              inner and tostring(inner.seq) or "-", main and "main" or "other", hex(pc))
        end
    end
    if P.write_hook then        -- the fixture mode's register lines (D9 R2); nil in a plain recording
        for _, a in ipairs(written) do P.write_hook(a, before[a], P.spu[a], pc, main) end
    end
    if P.key_hook then
        if keys.off then P.key_hook(false, keys.off, pc, main) end
        if keys.on then P.key_hook(true, keys.on, pc, main) end
    end
    if not main then return end
    for _, a in ipairs(written) do
        if not P.spu_writes[a] then
            P.spu_writes[a] = 0
            P.spu_order[#P.spu_order + 1] = a
        end
        P.spu_writes[a] = P.spu_writes[a] + 1
    end
    if keys.off then log_key(false, keys.off, pc) end
    if keys.on then log_key(true, keys.on, pc) end
end

P.handles[#P.handles + 1] = PCSX.addBreakpoint(SPU_LO, "Write", SPU_SIZE, "libsnd spu", guarded(on_spu_write))

for name, addr in pairs(SYMS.Funcs) do
    P.handles[#P.handles + 1] = PCSX.addBreakpoint(addr, "Exec", 4, "libsnd " .. name, guarded(function() on_entry(name) end))
end
local sites = {}
for _, s in ipairs(SYMS.Sites) do sites[s.addr] = true end
for addr in pairs(sites) do
    P.handles[#P.handles + 1] = PCSX.addBreakpoint(addr, "Exec", 4, "libsnd return", guarded(function() on_return(addr) end))
end

-- --- D9 R1/R3: the sequencer tick, the library's ENVX/ENDX reads and SPU snapshots ------------------------------------------
-- The library's sequencer tick (SYMS.Tick, SsSeqCalledTbyT, called from its VSync callback): one `tick` line per entry.
P.ticks = 0
P.handles[#P.handles + 1] = PCSX.addBreakpoint(assert(SYMS.Tick, "MML_LIBSND_SYMS has no Tick"), "Exec", 4, "libsnd tick", guarded(function()
    if R.GPR.n.gp ~= MAIN_GP then return end
    P.ticks = P.ticks + 1
    w("tick %d %d after=%d\n", P.vsync, P.ticks, P.seq)
end))

-- "A,B-C" (decimal frames) -> { [frame] = true }, and its lowest and highest frame; nil for an unset variable
local function frame_set(spec)
    if not spec or spec == "" then return nil end
    local set, lo, hi = {}, nil, nil
    for part in spec:gmatch("[^,]+") do
        local a, b = part:match("^(%d+)%-(%d+)$")
        a, b = tonumber(a or part), tonumber(b or a or part)
        assert(a and b and a <= b and b - a <= 100000, "bad frame list: " .. spec)
        for x = a, b do set[x] = true end
        lo, hi = math.min(lo or a, a), math.max(hi or b, b)
    end
    return set, lo, hi
end

-- Exec breakpoints made on demand, one per address and kept to the end (a breakpoint's FFI callback is freed only by remove, and
-- LuaJIT has a fixed number of them): each holds the waiters for its next execution.
local waits = {}
local function wait_exec(addr, fn)
    local q = waits[addr]
    if not q then
        q = { list = {} }
        waits[addr] = q
        q.bp = PCSX.addBreakpoint(addr, "Exec", 4, "libsnd read", guarded(function()
            if #q.list == 0 then return end
            local list = q.list
            q.list = {}
            for _, f in ipairs(list) do f(addr) end
        end))
        P.handles[#P.handles + 1] = q.bp
    end
    q.list[#q.list + 1] = fn
end

-- The register an instruction writes (0: none, or one this decoder does not know): R-type rd, I-type ALU ops and loads rt, jal and
-- the linking regimm branches ra, mfc0/mfc2/cfc2 rt.
local function dest_reg(ins)
    local op = bit.rshift(ins, 26)
    local rt = bit.band(bit.rshift(ins, 16), 31)
    if op == 0 then
        local fn = bit.band(ins, 0x3F)
        if fn == 8 or fn == 12 or fn == 13 or fn == 0x11 or fn == 0x13 or (fn >= 0x18 and fn <= 0x1B) then return 0 end
        return bit.band(bit.rshift(ins, 11), 31)
    end
    if op == 3 or (op == 1 and (rt == 0x10 or rt == 0x11)) then return 31 end
    if (op >= 8 and op <= 15) or (op >= 0x20 and op <= 0x26) then return rt end
    if op == 0x10 or op == 0x12 then
        local rs = bit.band(bit.rshift(ins, 21), 31)
        if rs == 0 or rs == 2 then return rt end
    end
    return 0
end

-- The target of the branch or jump `ins` at pc (registers as they are now), nil when it is neither.
local function branch_target(pc, ins)
    local op = bit.rshift(ins, 26)
    if op == 0 then
        local fn = bit.band(ins, 0x3F)
        if fn == 8 or fn == 9 then return R.GPR.r[bit.band(bit.rshift(ins, 21), 31)] end
        return nil
    end
    if op == 2 or op == 3 then
        return (pc + 4) - (pc + 4) % 2 ^ 28 + (ins % 2 ^ 26) * 4      -- the jump's 256 MB region, its 26-bit word index
    end
    if op == 1 or (op >= 4 and op <= 7) then
        local imm = bit.band(ins, 0xFFFF)
        if imm >= 0x8000 then imm = imm - 0x10000 end
        return pc + 4 + imm * 4
    end
    return nil
end

-- MML_LIBSND_READS (frames "A,B-C"): every load by main-gp code of a voice's ENVX (+0xC of 0x1F801C00 + 16 v) or of ENDX (+0x19C,
-- +0x19E) in those frames, with the value it loaded. The Read breakpoint fires before the load at pc runs; the loaded value is in rt
-- once the next instruction (pc + 4, or the branch target when the load sits in a branch delay slot) has run, so the probe waits
-- for that one and reads rt when the one after it is reached (`?` when that next instruction itself writes rt).
--   spuread <frame> <address> w=<bytes> v=<hex|?> in=<seq|-> tick=<n> pc=<hex>
local LOAD_WIDTH = { [0x20] = 1, [0x24] = 1, [0x21] = 2, [0x25] = 2, [0x23] = 4 }     -- lb, lbu, lh, lhu, lw
local ENDX = SPU_LO + 0x19C
local READS, READS_LO, READS_HI = frame_set(os.getenv("MML_LIBSND_READS"))
P.nreads = 0

local function on_spu_read()
    if R.GPR.n.gp ~= MAIN_GP or not READS[P.vsync] then return end
    local x = R.pc
    if STORE.in_bios(x) then return end
    local ins = u32(x)
    local width = LOAD_WIDTH[bit.rshift(ins, 26)]
    if not width then return end
    local rs, rt = bit.band(bit.rshift(ins, 21), 31), bit.band(bit.rshift(ins, 16), 31)
    local imm = bit.band(ins, 0xFFFF)
    if imm >= 0x8000 then imm = imm - 0x10000 end
    local ea = bit.band(R.GPR.r[rs] + imm, 0x1FFFFFFF)
    if not ((ea < SPU_LO + 0x180 and bit.band(ea, 0xF) == 0xC) or ea == ENDX or ea == ENDX + 2) or rt == 0 then return end
    local inner = P.pending[#P.pending]
    local frame, inn, tick = P.vsync, inner and tostring(inner.seq) or "-", P.ticks
    local span = 2 ^ (8 * width)
    local done = false
    local function next_ran(n)        -- n: the instruction that runs after the load (its value lands in rt once n has run)
        if done then return end
        done = true
        local clobbered = dest_reg(u32(n)) == rt
        wait_exec((n + 4) % 2 ^ 32, function()
            P.nreads = P.nreads + 1
            local v = clobbered and "?" or string.format("0x%x", R.GPR.r[rt] % span)
            w("spuread %d 0x%08x w=%d v=%s in=%s tick=%d pc=%s\n", frame, ea, width, v, inn, tick, hex(x))
        end)
    end
    wait_exec((x + 4) % 2 ^ 32, next_ran)
    local t = branch_target(x - 4, u32(x - 4))
    if t then wait_exec(t % 2 ^ 32, next_ran) end
end

-- MML_LIBSND_SNAPS (frames "A,B-C"): at the vsync that opens each frame, a save state of the emulator, decoded at once (protobuf;
-- Redux's src/core/sstate.h, field numbers below) and dropped; only these figures are kept (saving stops and restarts Redux's SPU
-- thread, src/spu/freeze.cc; it writes no emulated state, and the run's calls and keys are compared with a run without it):
--   snap <frame> endx=<hex> ctrl=<hex> stat=<hex> vlout=<hex> vrout=<hex> eon=<hex> mbase=<hex>   (ENDX, SPUCNT, SPUSTAT; the
--                                            others from the SPU's register area as Redux holds it)
--   snapv <frame> <v> state=<n> env=<hex> on=<0|1> stop=<0|1> rvb=<0|1> cur=<hex> loop=<hex>   per voice: the mixer's envelope
--                                            phase (0 attack, 1 decay, 2 sustain, 3 release, 4 stopped) and level, its on/stop
--                                            and reverb flags, the current and loop addresses in bytes (-1 none)
--   snapram <frame> <lo>-<hi> file=<name>    with MML_LIBSND_SNAP_RAM ("0xLO-0xHI", bytes) and MML_LIBSND_SNAP_DIR: that span of
--                                            SPU RAM written to <dir>/<name> (game data: the runner keeps it under build/)
local SNAPS = frame_set(os.getenv("MML_LIBSND_SNAPS"))
local SNAP_DIR = os.getenv("MML_LIBSND_SNAP_DIR")
local SAVE_FRAME = tonumber(os.getenv("MML_LIBSND_SAVE_FRAME"))
local SAVE_FILE = os.getenv("MML_LIBSND_SAVE_FILE")
local RAM_LO, RAM_HI
do
    local spec = os.getenv("MML_LIBSND_SNAP_RAM")
    if spec and spec ~= "" then
        local a, b = spec:match("^0x(%x+)%-0x(%x+)$")
        RAM_LO, RAM_HI = tonumber(a or "", 16), tonumber(b or "", 16)
        assert(RAM_LO and RAM_HI and RAM_LO < RAM_HI and RAM_HI <= 512 * 1024 and SNAP_DIR, "bad MML_LIBSND_SNAP_RAM: " .. spec)
    end
end

local function pb_varint(p, i)
    local v, mul = 0, 1
    while true do
        local b = p[i]
        i = i + 1
        v = v + bit.band(b, 0x7F) * mul
        if b < 0x80 then return v, i end
        mul = mul * 128
    end
end

-- the fields of the message in p[lo, hi): fn(field, wire, value) for a varint, fn(field, 2, start, length) for bytes or a message
local function pb_each(p, lo, hi, fn)
    local i = lo
    while i < hi do
        local key
        key, i = pb_varint(p, i)
        local field, wire = math.floor(key / 8), key % 8
        if wire == 0 then
            local v
            v, i = pb_varint(p, i)
            fn(field, 0, v)
        elseif wire == 2 then
            local n
            n, i = pb_varint(p, i)
            fn(field, 2, i, n)
            i = i + n
        elseif wire == 5 then i = i + 4
        elseif wire == 1 then i = i + 8
        else error("save state: protobuf wire type " .. wire) end
    end
end

local function s32n(v) if v >= 2 ^ 31 then return v - 2 ^ 64 end return v end

local function snapshot_spu(frame)
    local slice = PCSX.createSaveState()
    local p, size = ffi.cast("const uint8_t*", slice.data), slice.size
    local spu
    pb_each(p, 0, size, function(field, wire, at, n) if field == 6 and wire == 2 then spu = { at, n } end end)
    assert(spu, "save state: no SPU message")
    local s = { voices = {} }
    pb_each(p, spu[1], spu[1] + spu[2], function(field, wire, at, n)
        if field == 1 and wire == 2 then s.ram = { at, n }
        elseif field == 2 and wire == 2 then s.ports = { at, n }
        elseif field == 6 and wire == 2 then s.voices[#s.voices + 1] = { at, n }
        elseif field == 8 then s.ctrl = at
        elseif field == 9 then s.stat = at
        elseif field == 19 then s.endx = at end
    end)
    assert(s.ram and s.ram[2] == 512 * 1024 and s.ports and s.ports[2] == 0x200 and #s.voices == 24, "save state: unexpected SPU layout")
    local function port(off) return p[s.ports[1] + off] + 256 * p[s.ports[1] + off + 1] end
    w("snap %d endx=0x%x ctrl=0x%x stat=0x%x vlout=0x%x vrout=0x%x eon=0x%x mbase=0x%x\n", frame, s.endx or 0, s.ctrl or 0,
      s.stat or 0, port(0x184), port(0x186), port(0x198) + 65536 * port(0x19A), port(0x1A2))
    for v, c in ipairs(s.voices) do
        local d = { state = 0, env = 0, on = 0, stop = 0, rvb = 0, cur = 0, loop = 0 }
        pb_each(p, c[1], c[1] + c[2], function(field, wire, at, n)
            if field == 1 and wire == 2 then
                pb_each(p, at, at + n, function(f2, _, x)
                    if f2 == 10 then d.on = x elseif f2 == 11 then d.stop = x elseif f2 == 12 then d.rvb = x
                    elseif f2 == 8 then d.cur = s32n(x) elseif f2 == 9 then d.loop = s32n(x) end
                end)
            elseif field == 3 and wire == 2 then
                pb_each(p, at, at + n, function(f2, _, x)
                    if f2 == 1 then d.state = x elseif f2 == 11 then d.env = x end
                end)
            end
        end)
        w("snapv %d %d state=%d env=0x%x on=%d stop=%d rvb=%d cur=%d loop=%d\n", frame, v - 1, d.state, d.env, d.on, d.stop, d.rvb,
          d.cur, d.loop)
    end
    if RAM_LO then
        local name = string.format("spuram-%d.bin", frame)
        local out = assert(io.open(SNAP_DIR .. "/" .. name, "wb"))
        assert(out:write(ffi.string(p + s.ram[1] + RAM_LO, RAM_HI - RAM_LO)))
        assert(out:close())
        w("snapram %d 0x%x-0x%x file=%s\n", frame, RAM_LO, RAM_HI, name)
    end
end

if os.getenv("MML_R4_SUBTICK") == "1" then
    local script_dir = assert(debug.getinfo(1, "S").source:match("^@(.*/)"))
    P.subtick = dofile(script_dir .. "r4_subtick_clock.lua")(function() return P.vsync end, guarded, false)
end

SMOKE.vsync_listener(guarded(function()      -- through vsync_rotate.lua: a plain listener dies of Redux's stack leak (R5 at vsync ~21,800)
    P.vsync = P.vsync + 1
    if P.finished then return end
    if P.subtick then P.subtick.vsync() end
    if SAVE_FRAME and P.vsync == SAVE_FRAME then
        local slice = PCSX.createSaveState()
        local out = assert(io.open(assert(SAVE_FILE), "wb"))
        assert(out:write(ffi.string(slice.data, slice.size)))
        assert(out:close())
        print(string.format("libsnd: saved state at opening frame %d (%d bytes)", P.vsync, slice.size))
    end
    if READS and P.vsync == READS_LO then
        P.read_bp = PCSX.addBreakpoint(SPU_LO, "Read", 0x1A0, "libsnd envx", guarded(on_spu_read))
    elseif P.read_bp and P.vsync > READS_HI then
        P.read_bp:remove()
        P.read_bp = nil
    end
    if SNAPS and SNAPS[P.vsync] then snapshot_spu(P.vsync) end
    local k = phase_key()
    if not P.frames[k] then
        P.frames[k] = 0
        P.frame_order[#P.frame_order + 1] = k
    end
    P.frames[k] = P.frames[k] + 1
    f:flush()
end))

-- boot_smoke.lua's finish() calls this just before PCSX.quit (PASS or FAIL): the one place the final, marked dump is written.
SMOKE.on_finish = function()
    P.finished = true
    local ok, err = pcall(function()
        for _, k in ipairs(P.read_order) do
            local e = P.reads[k]
            local phase, rest = k:match("^(%S+) (.*)$")
            local id, from, off, width = rest:match("^id=(%d+) from=(%a+) off=(0x%x+) w=(%d+)$")
            w("headread %s id=%s from=%s off=%s w=%s n=%d\n", phase, id, from, off, width, e.n)
        end
        for _, k in ipairs(P.frame_order) do w("phase %s frames=%d\n", k, P.frames[k]) end
        table.sort(P.spu_order)
        for _, a in ipairs(P.spu_order) do w("spu 0x%08x %d\n", a, P.spu_writes[a]) end
        w("bios_writes %d\n", P.bios_writes)
        for i, text in ipairs(P.errors) do w("error %d %s\n", i, text) end
        w("end errors=%d calls=%d rets=%d\n", P.nerrors, P.seq, P.rets)
        local c1, why = f:close()
        if not c1 then error("cannot close the log: " .. tostring(why), 0) end
    end)
    if not ok then print("libsnd_probe: final dump failed: " .. tostring(err)) end
    if frame_finish then pcall(frame_finish) end
end

-- The opt-in fixture mode (tools/pc/redux_libsnd_fixtures.py): MML_LIBSND_FIXTURE names redux/libsnd_fixture.lua, loaded last so
-- that it sees this probe's state. All of its active code (register and RAM writes) lives in that file; this one only exports.
P.on_entry, P.on_return, P.w, P.note_error, P.guarded, P.phase_key = on_entry, on_return, w, note_error, guarded, phase_key
local FIXTURE = os.getenv("MML_LIBSND_FIXTURE")
if FIXTURE then dofile(FIXTURE) end
if os.getenv("MML_R4_ENVX_FIX") == "1" then
    assert(not FIXTURE, "the S20 ENVX correction cannot run with a libsnd fixture")
    local script_dir = debug.getinfo(1, "S").source:match("^@(.*/)")
    dofile(assert(script_dir) .. "r4_envx_fix.lua")(P, pb_each)
end

w("libsnd 2\n")
f:flush()
print("libsnd_probe: started, log " .. LOG_PATH)
