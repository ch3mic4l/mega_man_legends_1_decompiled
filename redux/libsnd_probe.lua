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
--                                            voice bits the store set (a halfword store fills its half only); in = the innermost
--                                            watched call not yet returned, - when none (the sequencer's interrupt callback)
--   voice <frame> <v> vl=<hex> vr=<hex> pitch=<hex> addr=<hex> adsr1=<hex> adsr2=<hex> repeat=<hex>   after a key-on line, one per
--                                            voice it keys on: that voice's registers as last written (addr and repeat in bytes,
--                                            the register times 8; `?` = never written since the probe started)
--   headread <phase> id=<n> from=<game|lib> off=<hex> w=<bytes> n=<count>   at the end: loads from the head region by pc, per offset
--   phase <phase> frames=<n>                 vsyncs seen in the phase
--   spu <hex address> <n>                    at the end: the stores seen per SPU register halfword (main gp only)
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
-- GP1). The shadow is kept for every store (any gp); lines are written only while gp is the main EXE's. The probe never writes a
-- register, and SPU RAM (filled by DMA) is not looked at: the sample address is the voice's start register.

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
               frames = {}, frame_order = {}, vsync = 0, spu = {}, spu_writes = {}, spu_order = {} }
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

local rom = ffi.cast("uint8_t*", PCSX.getRomPtr())
local SPU_LO, SPU_SIZE = 0x1F801C00, 0x200
local KON, KOFF = 0x1F801D88, 0x1F801D8C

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
local function fetch(pc)
    local phys = bit.band(pc, 0x1FFFFFFF)
    if phys >= 0x1FC00000 then return ffi.cast("uint32_t*", rom + bit.band(phys - 0x1FC00000, 0x7FFFF))[0] end
    return ffi.cast("uint32_t*", mem + bit.band(phys, RAM_MASK))[0]
end

local STORE_WIDTH = { [0x28] = 1, [0x29] = 2, [0x2B] = 4 }     -- sb, sh, sw

-- (physical address, width, value) of the store about to happen at pc or pc - 4 into the SPU range; nil when none decodes
local function spu_store()
    for _, pc in ipairs({ R.pc, R.pc - 4 }) do
        local ins = fetch(pc)
        local width = STORE_WIDTH[bit.rshift(ins, 26)]
        if width then
            local rs, rt = bit.band(bit.rshift(ins, 21), 31), bit.band(bit.rshift(ins, 16), 31)
            local imm = bit.band(ins, 0xFFFF)
            if imm >= 0x8000 then imm = imm - 0x10000 end
            local ea = bit.band(R.GPR.r[rs] + imm, 0x1FFFFFFF)
            if ea >= SPU_LO and ea < SPU_LO + SPU_SIZE then
                local v = R.GPR.r[rt]
                if width == 1 then v = bit.band(v, 0xFF) elseif width == 2 then v = bit.band(v, 0xFFFF) end
                return ea, width, v, pc
            end
        end
    end
    return nil
end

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

local function on_spu_write()
    local ea, width, value, pc = spu_store()
    if not ea then
        note_error(string.format("an SPU store at pc 0x%08x did not decode", R.pc))
        return
    end
    local main = R.GPR.n.gp == MAIN_GP
    -- split into halfwords: (address, value, byte mask of the half written)
    local halves = {}
    if width == 4 then
        halves[1] = { ea, bit.band(value, 0xFFFF) }
        halves[2] = { ea + 2, bit.band(bit.rshift(value, 16), 0xFFFF) }
    elseif width == 2 then
        halves[1] = { bit.band(ea, bit.bnot(1)), value }
    else
        local a = bit.band(ea, bit.bnot(1))
        local old = P.spu[a] or 0
        if ea == a then halves[1] = { a, bit.bor(bit.band(old, 0xFF00), value) }
        else halves[1] = { a, bit.bor(bit.band(old, 0x00FF), bit.lshift(value, 8)) } end
    end
    local kmask = { [KON] = 0, [KOFF] = 0 }
    local khit = { }
    for _, h in ipairs(halves) do
        local a, v = h[1], h[2]
        if a < SPU_LO + SPU_SIZE then
            P.spu[a] = v
            if main then
                if not P.spu_writes[a] then
                    P.spu_writes[a] = 0
                    P.spu_order[#P.spu_order + 1] = a
                end
                P.spu_writes[a] = P.spu_writes[a] + 1
            end
            if a == KON or a == KON + 2 then
                kmask[KON] = bit.bor(kmask[KON], a == KON and v or bit.lshift(bit.band(v, 0xFF), 16))
                khit[KON] = true
            elseif a == KOFF or a == KOFF + 2 then
                kmask[KOFF] = bit.bor(kmask[KOFF], a == KOFF and v or bit.lshift(bit.band(v, 0xFF), 16))
                khit[KOFF] = true
            end
        end
    end
    if main then
        if khit[KOFF] then log_key(false, kmask[KOFF], pc) end
        if khit[KON] then log_key(true, kmask[KON], pc) end
    end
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
        for i, text in ipairs(P.errors) do w("error %d %s\n", i, text) end
        w("end errors=%d calls=%d rets=%d\n", P.nerrors, P.seq, P.rets)
        local c1, why = f:close()
        if not c1 then error("cannot close the log: " .. tostring(why), 0) end
    end)
    if not ok then print("libsnd_probe: final dump failed: " .. tostring(err)) end
    if frame_finish then pcall(frame_finish) end
end

w("libsnd 2\n")
f:flush()
print("libsnd_probe: started, log " .. LOG_PATH)
