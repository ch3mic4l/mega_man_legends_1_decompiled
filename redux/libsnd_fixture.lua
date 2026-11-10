-- libsnd_fixture.lua: the opt-in fixture mode of the libsnd probe (m7-sndprobe2; docs/sound-d9-study.md, "Fixture observations").
--
-- PROBE-ONLY. The passive probe (redux/libsnd_probe.lua) only watches; this file drives the game's own linked libsnd while the
-- New Game menu is held (boot_smoke.lua's DWELL state, MML_SMOKE_MENU_DWELL), so that questions the game never asks itself get an
-- answer from the real library: how a sequence ends, what stop / pause / close do to the voices, what SpuGetKeyStatus reports
-- through a note's life, and what the sequencer tick does across suppressed vblanks. Nothing here is a model of the game; every
-- number it logs is an observation of an intervention, and the log says so (`fixture 1 probe-only`, one `poke` line per write).
--
-- How a call is made: at the entry of the game's own VSync (main gp, no probe call pending, once per vsync), the registers are saved,
-- a0..a3 are set, sp drops 0x100, and the pc goes to a slot in a scratch region: `jal fn; nop; b .; nop`. The probe's entry
-- breakpoint sees the call (its ra is the slot's pad); the pad's Exec breakpoint here logs v0, tells the probe the call returned
-- (P.on_return(pad), so its calls and rets stay paired), and either starts the next queued call or restores every register (k0/k1
-- aside) and resumes VSync. ENVX is read by a 4-word stub (`lhu v0,0(a0); nop; jr ra; nop`) called the same way: an SPU register
-- read through the CPU's own bus, as the game would read it.
--
-- What is poked, all of it logged: the slots, the stub and a synthetic SEQ (tools/pc/seq_build.py; bytes from the public format,
-- never from the disc) written into a scratch region that is checked to be zero first and watched for any foreign write; the SEQ's
-- program and note bytes patched so it plays a program and a note the open VAB has (read from the VAB's header in RAM;
-- nothing of the VAB is copied out); the registers around each injected call; and, for fixture (d), the sequencer tick skipped at its
-- entry (pc := ra) for N vsyncs.
--
-- Inputs (environment, set by tools/pc/redux_libsnd_fixtures.py through redux_libsnd.run()):
--   MML_LIBSND_FIXTURE_PLAN  a Lua chunk returning the plan: addresses, Main_gp, scratch, seq_addr, seq_hex, offsets, settle, gap,
--                            fixtures = { { name, len, steps = { { at, fn, args } }, poll = { eos, ks }, suppress = { from, n } } }
--                            (args: numbers or the tokens "acc", "seq", "vab"); drops = { { name, reason } }
--   MML_LIBSND_FIXTURE_LOG   the fixture log (its own file; the probe's log keeps its schema)
--
-- Fixture log lines (t = vsyncs since the fixture's first call; frame = the probe's vsync count):
--   fixture 1 probe-only
--   poke <what> addr=0x.. n=<bytes> [detail]
--   env sp=0x.. region=0x.. zero=<0|1>
--   vab id=<id> head=0x.. prog=<p> tones=<n> min=<m> max=<M> note=<n>
--   start <fx> frame=<n>
--   fx call <fx> <fn> t=<t> a0=.. a1=.. a2=..        fx ret <fx> <fn> t=<t> v0=0x.. s=<signed 16-bit>
--   fx key <fx> on|off 0x...... t=<t> frame=<n> main=<0|1>   (fx is - outside a fixture)
--   fx eos <fx> t=<t> v0=<n>                       (the first poll and every change; t = the polled frame's)
--   fx ks <fx> t=<t> voice=<v> v=<n> envx=0x....   (every change of either, per voice; t = the polled frame's)
--   fx poll <fx> t=<t> eos=<0|1> ks=0x......       (once per polled frame, after its polls: eos=1 SsIsEos returned, ks = the
--                                                   voices whose key status and ENVX reads returned; no line = nothing polled)
--   fx tick <fx> t=<t> tbyt=<n> half=<n> trap=<n> suppressed=<n>   (per vsync inside a fixture; written after the vblank
--                                                   counter advanced, so what was counted while t_now() was T reads t=T+1:
--                                                   suppress = { from, n } is logged at t=from+1..from+n)
--   fx end <fx> t=<t>        fx drop <fx> reason=<text>        fx incomplete <fx> t=<t>
--   region foreign_writes=<n> seq_intact=<0|1> slots_intact=<0|1>
--   done errors=<n> fixtures=<n> calls=<n>
--
-- D9 R2 (the S2 leftovers, docs/sound-d9-study.md "R2 fixture observations"), all optional in the plan:
--   a fixture's own `seq_hex` is written over the SEQ slot at its start (the slot zeroed first, logged as `poke seq ... fx=<fx>`);
--   a fixture's `pokes` = { { area = "tone"|"prog"|"bank", prog, off, width = 1|2, value } } set header fields of the opened VAB
--   in RAM at its start (area tone: that byte/halfword of every tone of the program; prog: the program record's; bank: the
--   header's), each logged and written back at its end; a step's args 5..8 go to the stack words at sp+0x10.. (SsUtKeyOnV); a
--   step's fn "envx" reads the SPU halfword at a0 through the stub; `dump` = { programs } logs those programs' header fields.
--   Extra lines:
--   vabbank mvol=<n> pan=<n>           vabprog p=<p> tones=<n> vol=<n> pan=<n>
--   vabtone p=<p> t=<t> pri=.. mode=.. vol=.. pan=.. center=.. fine=.. min=.. max=.. pbmin=.. pbmax=.. adsr1=0x.. adsr2=0x..
--   restore field fx=<fx> n=<n>
--   fx reg <fx> t=<t> tk=<n> addr=0x.. old=0x....|? new=0x.... by=<fn|->   a store to a voice's volume or pitch (voices 0..15) or
--                                       to the main, reverb, CD or external volume, EON or SPUCNT, when it changes the value or
--                                       comes from an injected call (by = that call; - = the game or the library's interrupt)
--   fx voice <fx> t=<t> tk=<n> v=<v> vl=.. vr=.. pitch=.. addr=.. adsr1=.. adsr2=..   per voice of a key-on line, as last written
--   `tk=` (calls, keys, registers): the SsSeqCalledTbyT entries counted so far in the run (not the suppressed ones)
local ffi = require("ffi")
local P = assert(MML_LIBSND, "libsnd_fixture.lua is loaded by libsnd_probe.lua (MML_LIBSND_FIXTURE)")
local SMOKE = assert(MML_SMOKE, "libsnd_fixture.lua needs the boot smoke")
local PLAN = assert(dofile(assert(os.getenv("MML_LIBSND_FIXTURE_PLAN"), "MML_LIBSND_FIXTURE_PLAN not set")), "the plan returned nothing")
local LOG_PATH = assert(os.getenv("MML_LIBSND_FIXTURE_LOG"), "MML_LIBSND_FIXTURE_LOG not set")

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local R = PCSX.getRegisters()
local RAM_MASK = 0x1FFFFF
local A = PLAN.addr
local MAIN_GP = PLAN.main_gp
local SCRATCH, SEQ_ADDR = PLAN.scratch, PLAN.seq_addr
local REGION = 0x200
local STUB = SCRATCH + (PLAN.stub_offset or 0x80)   -- the ENVX stub, after the call slots (D9 R2: 17 slots, +0x110)
local VAB_MAGIC = 0x56414270    -- "pBAV" as a little-endian word
local SPU_VOICE = 0x1F801C00

local function u8(a) return mem[bit.band(a, RAM_MASK)] end
local function u16(a) return ffi.cast("uint16_t*", mem + bit.band(a, RAM_MASK))[0] end
local function u32(a) return ffi.cast("uint32_t*", mem + bit.band(a, RAM_MASK))[0] end
local function put32(a, v) ffi.cast("uint32_t*", mem + bit.band(a, RAM_MASK))[0] = v end
local function hex(v) return string.format("0x%08x", bit.band(v, 0xFFFFFFFF) % 0x100000000) end
local function u32n(v) return bit.band(v, 0xFFFFFFFF) % 0x100000000 end

local f, why = io.open(LOG_PATH, "w")
assert(f, "cannot open the fixture log: " .. tostring(why))
local nerr = 0
local function w(fmt, ...) f:write(string.format(fmt, ...)) end
local function err(text)
    nerr = nerr + 1
    w("error %s\n", tostring(text):gsub("[^%w%.:=/_ %-%(%)]", "?"):sub(1, 120))
    P.note_error("fixture: " .. tostring(text))
end
local function guarded(fn)
    return function(...)
        local ok, e = pcall(fn, ...)
        if not ok then err("handler: " .. tostring(e)) end
        return true
    end
end
w("fixture 1 probe-only\n")
for _, d in ipairs(PLAN.drops or {}) do w("fx drop %s reason=%s\n", d[1], d[2]) end

-- --- state ----------------------------------------------------------------------------------------------------------------
local F = {
    installed = false, failed = false, done = false, idx = 0, cur = nil, next_start = nil, last_frame = -1, resuming = false,
    vabs = {}, vab_frame = nil, vab = nil, queue = {}, active = nil, saved = nil, calls = 0, foreign = 0,
    ticks = { tbyt = 0, half = 0, trap = 0, suppressed = 0 }, seq_bytes = nil, slot_words = nil, tk = 0, field_saved = nil,
}
local SLOT_OF = {}      -- fn address -> slot address
local PAD = {}          -- pad address -> fn address
local WATCHED = PLAN.watched    -- fn address -> true for the functions the probe sees (their returns go to P.on_return)
local NAME = PLAN.names         -- fn address -> name

-- --- VABs the game has open (from the probe's open hook; closes from an entry breakpoint here) -------------------------------
P.vab_hook = function(id, head, v0)
    local vid = bit.band(v0, 0xFFFF)
    if vid < 0x8000 then
        F.vabs[vid] = head
        F.vab_frame = P.vsync
    end
end
P.handles[#P.handles + 1] = PCSX.addBreakpoint(A.SsVabClose, "Exec", 4, "fixture vabclose", guarded(function()
    if R.GPR.n.gp ~= MAIN_GP then return end
    local vid = bit.band(R.GPR.n.a0, 0xFFFF)
    F.vabs[vid] = nil
    if F.vab and F.vab.id == vid and F.cur then err("the fixture's VAB was closed during " .. F.cur.name) end
end))

-- the first program with tones in the VAB at head, and a note its first tone covers (the public VAB layout: a 0x20-byte header,
-- 128 program records of 16 bytes from +0x20, byte 0 the tone count; then one 512-byte block of 32 tone records per used program
-- from +0x820, a tone's min / max note at +6 / +7)
local function pick_program(id, head)
    for p = 0, 127 do
        local tones = u8(head + 0x20 + p * 16)
        if tones > 0 then
            local tone = head + 0x820          -- the first program with tones owns the first tone block
            local lo, hi = u8(tone + 6), u8(tone + 7)
            local note = math.min(math.max(60, lo), hi)
            return { id = id, head = head, prog = p, tones = tones, lo = lo, hi = hi, note = note }
        end
    end
    return nil
end

-- D9 R2: the header fields the R2 fixtures depend on, as numbers (the bank's volume and pan at +0x18/+0x19; a program's tone
-- count, volume, pan at +0/+1/+4; a tone's priority, mode, volume, pan, centre, fine, key range, bend range and ADSR words)
local function dump_vab(head, progs)
    w("vabbank mvol=%d pan=%d\n", u8(head + 0x18), u8(head + 0x19))
    for _, p in ipairs(progs) do
        local rec = head + 0x20 + 16 * p
        local tones = u8(rec)
        w("vabprog p=%d tones=%d vol=%d pan=%d\n", p, tones, u8(rec + 1), u8(rec + 4))
        local block = 0
        for q = 0, p - 1 do if u8(head + 0x20 + 16 * q) > 0 then block = block + 1 end end
        for t = 0, tones - 1 do
            local tr = head + 0x820 + 512 * block + 32 * t
            w("vabtone p=%d t=%d pri=%d mode=%d vol=%d pan=%d center=%d fine=%d min=%d max=%d pbmin=%d pbmax=%d adsr1=0x%04x adsr2=0x%04x\n",
              p, t, u8(tr), u8(tr + 1), u8(tr + 2), u8(tr + 3), u8(tr + 4), u8(tr + 5), u8(tr + 6), u8(tr + 7), u8(tr + 12),
              u8(tr + 13), u16(tr + 16), u16(tr + 18))
        end
    end
end

-- --- the scratch region ---------------------------------------------------------------------------------------------------
local function jal(target) return u32n(bit.bor(0x0C000000, bit.band(bit.rshift(target, 2), 0x3FFFFFF))) end

local function region_zero()
    for i = 0, REGION - 1 do if u8(SCRATCH + i) ~= 0 then return false end end
    return true
end

local on_pad          -- the pads' breakpoint handler (defined with the calls below)

local function install()
    local sp = u32n(R.GPR.n.sp)
    local zero = region_zero()
    w("env sp=%s region=%s zero=%d\n", hex(sp), hex(SCRATCH), zero and 1 or 0)
    if not zero then return false, "the scratch region is not zero" end
    if sp < SCRATCH + 0x1000 then return false, "the stack is not above the scratch region" end
    -- slots: one per function the plan calls, 16 bytes each from SCRATCH
    local words = {}
    local fns = {}
    for _, fn in ipairs(PLAN.slot_fns) do fns[#fns + 1] = fn end
    fns[#fns + 1] = STUB
    NAME[STUB] = "envx"
    A.envx = STUB
    if 16 * #fns > STUB - SCRATCH then return false, "too many slots for the region" end
    for k, fn in ipairs(fns) do
        local s = SCRATCH + 16 * (k - 1)
        local code = { jal(fn), 0, 0x1000FFFF, 0 }
        for i = 1, 4 do put32(s + 4 * (i - 1), code[i]); words[#words + 1] = { s + 4 * (i - 1), code[i] } end
        SLOT_OF[fn], PAD[s + 8] = s, fn
    end
    w("poke slots addr=%s n=%d fns=%d\n", hex(SCRATCH), 16 * #fns, #fns)
    local stub = { 0x94820000, 0, 0x03E00008, 0 }      -- lhu v0,0(a0); nop; jr ra; nop
    for i = 1, 4 do put32(STUB + 4 * (i - 1), stub[i]); words[#words + 1] = { STUB + 4 * (i - 1), stub[i] } end
    w("poke envx_stub addr=%s n=16\n", hex(STUB))
    F.slot_words = words
    -- the SEQ, patched for the VAB
    local bytes = {}
    for i = 1, #PLAN.seq_hex, 2 do bytes[#bytes + 1] = tonumber(PLAN.seq_hex:sub(i, i + 1), 16) end
    for _, o in ipairs(PLAN.offsets.program) do bytes[o + 1] = F.vab.prog end
    for _, o in ipairs(PLAN.offsets.note) do bytes[o + 1] = F.vab.note end
    for i, b in ipairs(bytes) do mem[bit.band(SEQ_ADDR, RAM_MASK) + i - 1] = b end
    F.seq_bytes = bytes
    w("poke seq addr=%s n=%d program=%d note=%d velocity=unchanged\n", hex(SEQ_ADDR), #bytes, F.vab.prog, F.vab.note)
    -- every pad
    for pad in pairs(PAD) do
        P.handles[#P.handles + 1] = PCSX.addBreakpoint(pad, "Exec", 4, "fixture pad", guarded(function() on_pad(pad) end))
    end
    -- any write into the region that is not ours (ffi writes do not trigger breakpoints)
    P.handles[#P.handles + 1] = PCSX.addBreakpoint(SCRATCH, "Write", REGION, "fixture region", guarded(function()
        F.foreign = F.foreign + 1
    end))
    return true
end

-- --- calls ----------------------------------------------------------------------------------------------------------------
local function resolve(v)
    if v == "acc" then return F.cur and F.cur.acc or 0 end
    if v == "seq" then return SEQ_ADDR end
    if v == "vab" then return F.vab.id end
    return v
end

local function t_now() return F.cur and (P.vsync - F.cur.start) or 0 end
local function fxname() return F.cur and F.cur.name or "-" end

local function start_call(c)
    local slot = assert(SLOT_OF[c.fn], "no slot for " .. hex(c.fn))
    local a = {}
    for i = 1, math.max(4, #c.args) do a[i] = u32n(resolve(c.args[i] or 0)) end
    R.GPR.n.a0, R.GPR.n.a1, R.GPR.n.a2, R.GPR.n.a3 = a[1], a[2], a[3], a[4]
    local sp = F.saved[29] - 0x100
    R.GPR.n.sp = sp
    for i = 5, #a do put32(sp + 0x10 + 4 * (i - 5), a[i]) end     -- the o32 stack arguments (below the game's frame)
    F.active = c
    F.calls = F.calls + 1
    if not c.quiet then
        local more = ""
        for i = 4, #c.args do more = more .. string.format(" a%d=%s", i - 1, hex(a[i])) end
        w("fx call %s %s t=%d tk=%d a0=%s a1=%s a2=%s%s\n", fxname(), NAME[c.fn] or hex(c.fn), t_now(), F.tk, hex(a[1]), hex(a[2]),
          hex(a[3]), more)
    end
    R.pc = slot
end

local function save_regs()
    local s = {}
    for i = 0, 33 do
        local ok, v = pcall(function() return R.GPR.r[i] end)
        if ok then s[i] = v end
    end
    return s
end

local function restore_regs()
    for i = 1, 33 do
        if i ~= 26 and i ~= 27 and F.saved[i] ~= nil then
            local v = F.saved[i]
            pcall(function() R.GPR.r[i] = v end)
        end
    end
    F.saved = nil
    F.resuming = true
    R.pc = A.VSync
end

-- the next queued call whose condition holds now (a call that needs the access number waits for SsSeqOpen's return, so steps
-- queued in the open's own frame see it), else resume the game
local function next_or_resume()
    while true do
        local c = table.remove(F.queue, 1)
        if not c then
            restore_regs()
            return
        end
        local fx = F.cur
        if c.mark then
            -- the end of a frame's polls: record which of them returned
            local m = c.mark
            if m.eos ~= 0 or m.ks ~= 0 then w("fx poll %s t=%d eos=%d ks=0x%06x\n", m.name, m.t, m.eos, m.ks) end
        else
            local skip = (c.needs_acc and not (fx and fx.acc)) or (c.cond and not c.cond()) or (fx and fx.dead)
            if not skip then
                start_call(c)
                return
            end
        end
    end
end

local function s16(v)
    v = bit.band(v, 0xFFFF)
    return v >= 0x8000 and v - 0x10000 or v
end

on_pad = function(pad)
    local c = F.active
    if not c then
        err("a pad hit with no call active")
        if F.saved then restore_regs() end
        return
    end
    F.active = nil
    local v0 = u32n(R.GPR.n.v0)
    if WATCHED[c.fn] then P.on_return(pad) end
    local ok, e = pcall(function()
        if c.on_ret then c.on_ret(v0) end
        if not c.quiet then w("fx ret %s %s t=%d v0=%s s=%d\n", fxname(), NAME[c.fn] or hex(c.fn), t_now(), hex(v0), s16(v0)) end
    end)
    if not ok then err("after a call: " .. tostring(e)) end
    next_or_resume()
end

-- --- fixture steps --------------------------------------------------------------------------------------------------------
-- D9 R2: the header fields a fixture sets (public VAB layout as pick_program's: program records from +0x20, the tone blocks
-- from +0x820, one per program with tones, in program order), saved first and written back at the fixture's end
local function field_addrs(head, e)
    if e.area == "bank" then return { head + e.off } end
    local tones = u8(head + 0x20 + 16 * e.prog)
    if tones == 0 then return nil end
    if e.area == "prog" then return { head + 0x20 + 16 * e.prog + e.off } end
    local block = 0
    for p = 0, e.prog - 1 do if u8(head + 0x20 + 16 * p) > 0 then block = block + 1 end end
    local out = {}
    for t = 0, tones - 1 do out[#out + 1] = head + 0x820 + 512 * block + 32 * t + e.off end
    return out
end

local function poke_fields(name, pokes)
    F.field_saved = {}
    for _, e in ipairs(pokes or {}) do
        local addrs = field_addrs(F.vab.head, e)
        if not addrs then return false end
        for k, a in ipairs(addrs) do
            local old = e.width == 2 and u16(a) or u8(a)
            F.field_saved[#F.field_saved + 1] = { a, old, e.width }
            mem[bit.band(a, RAM_MASK)] = bit.band(e.value, 0xFF)
            if e.width == 2 then mem[bit.band(a, RAM_MASK) + 1] = bit.rshift(e.value, 8) end
            w("poke field addr=%s n=%d fx=%s area=%s prog=%d tone=%d off=%d old=%d new=%d\n", hex(a), e.width, name, e.area,
              e.prog or -1, e.area == "tone" and k - 1 or -1, e.off, old, e.value)
        end
    end
    return true
end

local function restore_fields(name)
    if not F.field_saved then return end
    for _, sv in ipairs(F.field_saved) do
        mem[bit.band(sv[1], RAM_MASK)] = bit.band(sv[2], 0xFF)
        if sv[3] == 2 then mem[bit.band(sv[1], RAM_MASK) + 1] = bit.rshift(sv[2], 8) end
    end
    w("restore field fx=%s n=%d\n", name, #F.field_saved)
    F.field_saved = nil
end

-- a fixture's own SEQ over the slot (zeroed first; the slot holds SEQ_ROOM bytes)
local function write_seq(name, seq_hex)
    for i = 0, PLAN.seq_room - 1 do mem[bit.band(SEQ_ADDR, RAM_MASK) + i] = 0 end
    local bytes = {}
    for i = 1, #seq_hex, 2 do bytes[#bytes + 1] = tonumber(seq_hex:sub(i, i + 1), 16) end
    for i, b in ipairs(bytes) do mem[bit.band(SEQ_ADDR, RAM_MASK) + i - 1] = b end
    F.seq_bytes = bytes
    w("poke seq addr=%s n=%d fx=%s\n", hex(SEQ_ADDR), #bytes, name)
end

local function begin_fixture()
    F.idx = F.idx + 1
    local fx = PLAN.fixtures[F.idx]
    if not fx then
        F.done = true
        return nil
    end
    F.cur = { name = fx.name, plan = fx, start = P.vsync, step = 1, acc = nil, open = false, eos = nil, ks = {}, mask = 0,
              dead = false }
    w("start %s frame=%d\n", fx.name, P.vsync)
    if fx.seq_hex then write_seq(fx.name, fx.seq_hex) end
    if fx.pokes and not poke_fields(fx.name, fx.pokes) then
        F.cur.dead = true
        w("fx drop %s reason=field_poke_program_has_no_tones\n", fx.name)
    end
    return F.cur
end

local function end_fixture(reason)
    local fx = F.cur
    if reason then w("fx incomplete %s t=%d reason=%s\n", fx.name, t_now(), reason) else w("fx end %s t=%d\n", fx.name, t_now()) end
    restore_fields(fx.name)
    F.cur = nil
    F.next_start = P.vsync + PLAN.gap
end

-- the calls for this vsync: the steps due, then the polls
local function queue_frame()
    local fx = F.cur
    local t = t_now()
    local steps = fx.plan.steps
    while not fx.dead and steps[fx.step] and steps[fx.step].at <= t do
        local st = steps[fx.step]
        fx.step = fx.step + 1
        local fn = A[st.fn]
        local c = { fn = fn, args = st.args }
        for _, a in ipairs(st.args) do if a == "acc" then c.needs_acc = true end end
        if st.fn == "SsSeqOpen" then
            c.on_ret = function(v0)
                local s = s16(v0)
                if s < 0 then
                    fx.dead = true
                    w("fx drop %s reason=SsSeqOpen_returned_%d\n", fx.name, s)
                else
                    fx.acc, fx.open = s, true
                end
            end
        elseif st.fn == "SsSeqClose" then
            c.on_ret = function() fx.open = false end
        end
        F.queue[#F.queue + 1] = c
    end
    -- the polls: each sample line carries this frame's t and is written on a change only, so one `fx poll` line per polled
    -- frame (after its polls returned) records which polls ran: an unchanged value and a missing poll then read differently
    local poll = fx.plan.poll or {}
    local pf = { name = fx.name, t = t, eos = 0, ks = 0 }
    local polled = false
    if poll.eos then
        polled = true
        F.queue[#F.queue + 1] = { fn = A.SsIsEos, args = { "acc", 0 }, quiet = true, needs_acc = true,
                                  cond = function() return fx.open end, on_ret = function(v0)
            local v = s16(v0)
            pf.eos = 1
            if fx.eos ~= v then
                w("fx eos %s t=%d v0=%d\n", fx.name, pf.t, v)
                fx.eos = v
            end
        end }
    end
    if poll.ks then
        for v = 0, 23 do
            if bit.band(fx.mask, bit.lshift(1, v)) ~= 0 then
                polled = true
                local rec = fx.ks[v] or {}
                fx.ks[v] = rec
                F.queue[#F.queue + 1] = { fn = A.SpuGetKeyStatus, args = { bit.lshift(1, v) }, quiet = true, on_ret = function(v0)
                    rec.v = s16(v0)
                end }
                F.queue[#F.queue + 1] = { fn = STUB, args = { SPU_VOICE + 16 * v + 0x0C }, quiet = true, on_ret = function(v0)
                    local envx = bit.band(v0, 0xFFFF)
                    pf.ks = bit.bor(pf.ks, bit.lshift(1, v))
                    if rec.lv ~= rec.v or rec.le ~= envx then
                        w("fx ks %s t=%d voice=%d v=%d envx=0x%04x\n", fx.name, pf.t, v, rec.v, envx)
                        rec.lv, rec.le = rec.v, envx
                    end
                end }
            end
        end
    end
    if polled then F.queue[#F.queue + 1] = { mark = pf } end
end

-- --- the trigger: the game's VSync entry ----------------------------------------------------------------------------------
local function ready()
    if SMOKE.state ~= "DWELL" then return false end
    if #P.pending ~= 0 then return false end
    if not F.vab_frame or P.vsync - F.vab_frame < PLAN.settle then return false end
    return true
end

-- a probe-only tone poke (rule A and the pitch rule, docs/sound-d9-alloc.md): the ADSR words (PLAN.adsr) or the centre note and
-- fine bytes (PLAN.tone) of every tone of the named programs, in the opened VAB's header in RAM (libsnd reads a tone from there
-- at key-on), saved first and written back when the run ends
local function poke_tone_bytes(head)
    for _, e in ipairs(PLAN.tone or {}) do
        local block = 0
        for p = 0, e.prog - 1 do if u8(head + 0x20 + 16 * p) > 0 then block = block + 1 end end
        local tones = u8(head + 0x20 + 16 * e.prog)
        if tones == 0 then return false end
        for t = 0, tones - 1 do
            local rec = head + 0x820 + 512 * block + 32 * t
            for k, nv in ipairs({ e.center, e.fine }) do
                local a = rec + 3 + k
                local old = u8(a)
                F.adsr_saved[#F.adsr_saved + 1] = { a, old, 1 }
                mem[bit.band(a, RAM_MASK)] = nv
                w("poke tone addr=%s n=1 prog=%d tone=%d field=%s old=%d new=%d\n", hex(a), e.prog, t,
                  k == 1 and "center" or "fine", old, nv)
            end
        end
    end
    return true
end

local function poke_adsr(head)
    F.adsr_saved = {}
    if not poke_tone_bytes(head) then return false end
    for _, e in ipairs(PLAN.adsr or {}) do
        local block = 0
        for p = 0, e.prog - 1 do if u8(head + 0x20 + 16 * p) > 0 then block = block + 1 end end
        local tones = u8(head + 0x20 + 16 * e.prog)
        if tones == 0 then return false end
        for t = 0, tones - 1 do
            local rec = head + 0x820 + 512 * block + 32 * t
            for k, nv in ipairs({ e.a1, e.a2 }) do
                if nv then
                    local a = rec + 16 + 2 * (k - 1)
                    local old = u16(a)
                    F.adsr_saved[#F.adsr_saved + 1] = { a, old }
                    mem[bit.band(a, RAM_MASK)] = bit.band(nv, 0xFF)
                    mem[bit.band(a, RAM_MASK) + 1] = bit.rshift(nv, 8)
                    w("poke adsr addr=%s n=2 prog=%d tone=%d word=%d old=0x%04x new=0x%04x\n", hex(a), e.prog, t, k, old, nv)
                end
            end
        end
    end
    return true
end

local function restore_adsr()
    if not F.adsr_saved then return end
    for _, sv in ipairs(F.adsr_saved) do
        mem[bit.band(sv[1], RAM_MASK)] = bit.band(sv[2], 0xFF)
        if sv[3] ~= 1 then mem[bit.band(sv[1], RAM_MASK) + 1] = bit.rshift(sv[2], 8) end
    end
    w("restore adsr n=%d\n", #F.adsr_saved)
    F.adsr_saved = nil
end

local function on_vsync_entry()
    if F.resuming then
        F.resuming = false
        return
    end
    if F.failed or R.GPR.n.gp ~= MAIN_GP or F.last_frame == P.vsync or F.saved then return end
    F.last_frame = P.vsync
    if F.done and not F.cur then return end
    if F.cur and SMOKE.state ~= "DWELL" then
        end_fixture("the menu dwell ended")
        F.done = true
        return
    end
    if not ready() then return end
    if not F.installed then
        for id = 0, 15 do
            local head = F.vabs[id]
            if head and u32(head) == VAB_MAGIC then
                F.vab = pick_program(id, head)
                if F.vab then break end
            end
        end
        if not F.vab then
            F.failed = true
            w("fx drop all reason=no_open_VAB_with_a_program\n")
            return
        end
        w("vab id=%d head=%s prog=%d tones=%d min=%d max=%d note=%d\n", F.vab.id, hex(F.vab.head), F.vab.prog, F.vab.tones,
          F.vab.lo, F.vab.hi, F.vab.note)
        local shape = PLAN.vab_shape     -- an absolute-note SEQ (no patch offsets) needs the VAB its notes were written for
        if shape then
            local ps, ts = u16(F.vab.head + 0x12), u16(F.vab.head + 0x14)
            w("vab shape ps=%d ts=%d want_ps=%d want_ts=%d\n", ps, ts, shape.ps, shape.ts)
            if ps ~= shape.ps or ts ~= shape.ts then
                F.failed = true
                w("fx drop all reason=VAB_shape_ps_%d_ts_%d_not_%d_%d\n", ps, ts, shape.ps, shape.ts)
                return
            end
        end
        if PLAN.dump then dump_vab(F.vab.head, PLAN.dump) end
        if (PLAN.adsr or PLAN.tone) and not poke_adsr(F.vab.head) then
            F.failed = true
            w("fx drop all reason=ADSR_poke_program_has_no_tones\n")
            return
        end
        local ok, reason = install()
        if not ok then
            F.failed = true
            w("fx drop all reason=%s\n", reason:gsub(" ", "_"))
            return
        end
        F.installed = true
        F.next_start = P.vsync
    end
    if not F.cur then
        if P.vsync < F.next_start then return end
        if not begin_fixture() then return end
    end
    local fx = F.cur
    -- a step runs at the first game VSync call at or after its `at` (the game calls VSync every second vblank), so the fixture
    -- ends only once its steps have all run
    if t_now() >= fx.plan.len and (fx.dead or not fx.plan.steps[fx.step]) then
        end_fixture()
        return
    end
    F.queue = {}
    queue_frame()
    if #F.queue == 0 then return end
    F.saved = save_regs()
    next_or_resume()
end

P.handles[#P.handles + 1] = PCSX.addBreakpoint(A.VSync, "Exec", 4, "fixture vsync", guarded(function()
    local ok, e = pcall(on_vsync_entry)
    if not ok then
        err("vsync: " .. tostring(e))
        F.failed = true
        F.queue = {}
        if F.saved then restore_regs() end
    end
end))

-- --- key events and the sequencer tick ------------------------------------------------------------------------------------
local function spu_reg(a)
    local x = P.spu[a]
    if x == nil then return "?" end
    return string.format("0x%x", x)
end

P.key_hook = function(on, mask, pc, main)
    if mask == 0 then return end
    w("fx key %s %s 0x%06x t=%d frame=%d main=%d tk=%d\n", fxname(), on and "on" or "off", mask, t_now(), P.vsync, main and 1 or 0,
      F.tk)
    if on and F.cur then
        F.cur.mask = bit.bor(F.cur.mask, mask)
        for v = 0, 23 do
            if bit.band(mask, bit.lshift(1, v)) ~= 0 then
                local b = SPU_VOICE + 16 * v
                w("fx voice %s t=%d tk=%d v=%d vl=%s vr=%s pitch=%s addr=%s adsr1=%s adsr2=%s\n", F.cur.name, t_now(), F.tk, v,
                  spu_reg(b), spu_reg(b + 2), spu_reg(b + 4), spu_reg(b + 6), spu_reg(b + 8), spu_reg(b + 0xA))
            end
        end
    end
end

-- D9 R2: the register stores the S2 leftovers are about (fx reg): voices 0..15's volumes and pitch, and the main (+0x180),
-- reverb output (+0x184), EON (+0x198), SPUCNT (+0x1AA), CD (+0x1B0) and external (+0x1B4) volumes
local REG_GLOBAL = { [0x180] = true, [0x182] = true, [0x184] = true, [0x186] = true, [0x198] = true, [0x19A] = true,
                     [0x1AA] = true, [0x1B0] = true, [0x1B2] = true, [0x1B4] = true, [0x1B6] = true }
P.write_hook = function(a, old, new, pc, main)
    if not F.cur then return end
    local off = a - SPU_VOICE
    if not (REG_GLOBAL[off] or (off < 0x100 and off % 16 <= 4)) then return end
    local by = F.active and (NAME[F.active.fn] or hex(F.active.fn)) or "-"
    if old == new and not F.active then return end
    w("fx reg %s t=%d tk=%d addr=0x%08x old=%s new=0x%04x by=%s\n", F.cur.name, t_now(), F.tk, a,
      old and string.format("0x%04x", old) or "?", new, by)
end

local function suppressing()
    local fx = F.cur
    if not fx or not fx.plan.suppress then return false end
    local t = t_now()
    return t >= fx.plan.suppress.from and t < fx.plan.suppress.from + fx.plan.suppress.n
end

local function tick_bp(addr, key, can_suppress)
    if not addr then return end
    P.handles[#P.handles + 1] = PCSX.addBreakpoint(addr, "Exec", 4, "fixture tick " .. key, guarded(function()
        if can_suppress and suppressing() then
            F.ticks.suppressed = F.ticks.suppressed + 1
            R.pc = R.GPR.n.ra
            return
        end
        F.ticks[key] = F.ticks[key] + 1
        if key == "tbyt" then F.tk = F.tk + 1 end
    end))
end
tick_bp(A.SsSeqCalledTbyT, "tbyt", true)
tick_bp(A._SsSeqCalledTbyT_1per2, "half", false)
tick_bp(A._SsTrapIntrVSync, "trap", false)

P.handles[#P.handles + 1] = PCSX.Events.createEventListener("GPU::Vsync", guarded(function()
    local k = F.ticks
    if F.cur then
        w("fx tick %s t=%d tbyt=%d half=%d trap=%d suppressed=%d\n", F.cur.name, t_now(), k.tbyt, k.half, k.trap, k.suppressed)
    end
    k.tbyt, k.half, k.trap, k.suppressed = 0, 0, 0, 0
end))

-- --- the end: chained in front of the probe's own dump --------------------------------------------------------------------
local probe_finish = SMOKE.on_finish
SMOKE.on_finish = function()
    pcall(function()
        if F.cur then end_fixture("the run ended") end
        restore_adsr()
        if F.installed then
            local seq_ok = true
            for i, b in ipairs(F.seq_bytes) do if mem[bit.band(SEQ_ADDR, RAM_MASK) + i - 1] ~= b then seq_ok = false end end
            local slots_ok = true
            for _, sw in ipairs(F.slot_words) do if u32(sw[1]) ~= u32n(sw[2]) then slots_ok = false end end
            w("region foreign_writes=%d seq_intact=%d slots_intact=%d\n", F.foreign, seq_ok and 1 or 0, slots_ok and 1 or 0)
        end
        w("done errors=%d fixtures=%d calls=%d\n", nerr, F.idx, F.calls)
        f:close()
    end)
    if probe_finish then probe_finish() end
end
print("libsnd_fixture: armed, log " .. LOG_PATH)
