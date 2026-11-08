-- redux/libsnd_probe.lua
-- Passive probe of the sound-library calls the game makes on its way to the title, the New Game menu and the first stage inside
-- PCSX-Redux (docs/pc-port.md, "libsnd/libspu stubs"; tools/pc/redux_libsnd.py runs it). It does not drive the game:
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
    local written, keys = STORE.apply(P.spu, ea, width, value)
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

P.handles[#P.handles + 1] = PCSX.Events.createEventListener("GPU::Vsync", guarded(function()
    P.vsync = P.vsync + 1
    if P.finished then return end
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

w("libsnd 2\n")
f:flush()
print("libsnd_probe: started, log " .. LOG_PATH)
