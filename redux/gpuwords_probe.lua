-- redux/gpuwords_probe.lua
-- Passive probe inside PCSX-Redux for the GPU input capture (docs/pc-port/gpu-input-capture.md, "GPU input capture"; tools/pc/redux_gpucap.py --redux-words
-- runs it): the primitives the game hands Redux's GPU in the passes before one moment, as words, and the display area Redux's software GPU
-- shows at the moment. redux/boot_smoke.lua runs the boot with MML_SMOKE_NO_INPUT=1 and loads this file at its end when MML_SMOKE_PROBE
-- names it (the frame_probe.lua arrangement; nothing is written to RAM or VRAM).
--
-- The moment is cd:N+K (the K-th arrival at the game's frame loop top after the N-th entry of Cd_request_finish; `docs/pc-port/same-moment-frames.md`,
-- "Same-moment frames"). At every DrawOTag entry from the loop top of since = K - lead (inclusive) up to the loop top of since = K the
-- probe walks the list the DMA would walk (the 24-bit chain from the OT head in a0, what redux/otmap_probe.lua does) and logs each packet:
-- its words, and the address of the last ordering-table entry (a tag with no words) the walk passed, which names the OT slot. At the loop
-- top of since = K it takes the display area as frame_probe.lua does and ends the run.
--
-- Environment: MML_GW_LOG (the log), MML_GW_RAW (the screenshot's raw file), MML_GW_MOMENT (cd:N+K), MML_GW_LEAD (>= 1), MML_GW_SYMS (a Lua
-- chunk returning { Main_gp, Main_entry, Loop_top, Cd_request_finish, DrawOTag }), optional MML_GW_PAUSE (a file name): at the moment the
-- probe writes the log and the screenshot, creates that file and pauses the emulator, so that the runner can read the whole VRAM through
-- Redux's web server (GET /api/v1/gpu/vram/raw; Lua has no VRAM accessor) and resume it (POST /api/v1/execution-flow?function=resume); the
-- run then ends at the next vsync as without it.
--
-- Log (every line begins with a word; the file is rewritten by the final dump, which boot_smoke.lua's finish() triggers):
--   moment <spec> pass=<P> cd=<N> since=<K> w=<W> h=<H> bpp=<16|24> bytes=<n>
--   otag <call> since=<k> head=0x<a0> packets=<n> tags=<n>        one per DrawOTag call in the window
--   p <call> <slot> <addr> <n> <w0> ... <w(n-1)>                 hex; `slot` the OT entry's address (0 = none before the packet)
--   error <text>                                                  a handler error (at most 5)
--   end errors=<n> calls=<n> packets=<n>                         last line, only in the final dump
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): the listeners live in the global MML_GW; every handler runs under pcall;
-- every breakpoint handler returns true.

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_GW_LOG"), "MML_GW_LOG not set")
local RAW_PATH = assert(os.getenv("MML_GW_RAW"), "MML_GW_RAW not set")
local SYMS = assert(dofile(assert(os.getenv("MML_GW_SYMS"), "MML_GW_SYMS not set")), "MML_GW_SYMS returned nothing")
local SPEC = assert(os.getenv("MML_GW_MOMENT"), "MML_GW_MOMENT not set")
local LEAD = tonumber((assert(os.getenv("MML_GW_LEAD"), "MML_GW_LEAD not set")))
local PAUSE_PATH = os.getenv("MML_GW_PAUSE")
local SMOKE = assert(MML_SMOKE, "gpuwords_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")
local MAIN_GP, MAIN_ENTRY, LOOP_TOP = assert(SYMS.Main_gp), assert(SYMS.Main_entry), assert(SYMS.Loop_top)
local CD_FINISH, DRAW_OTAG = assert(SYMS.Cd_request_finish), assert(SYMS.DrawOTag)

local WANT_CD, WANT_SINCE = string.match(SPEC, "^cd:(%d+)%+(%d+)$")
assert(WANT_CD and tonumber(WANT_SINCE) >= 1, "MML_GW_MOMENT: not cd:N+K: " .. SPEC)
WANT_CD, WANT_SINCE = tonumber(WANT_CD), tonumber(WANT_SINCE)
assert(LEAD and LEAD >= 1 and LEAD < WANT_SINCE, "MML_GW_LEAD out of range")

MML_GW = { handles = {}, lines = {}, errors = {}, nerrors = 0, got_main = false, pass = 0, cd = 0, since = 0, calls = 0, packets = 0,
           taken = nil, want_end = false, ended = false }
local P = MML_GW

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local mem32 = ffi.cast("uint32_t*", mem)
local R = PCSX.getRegisters()
local RAM = 0x200000
local MAX_STEPS = 200000

local function note_error(text)
    P.nerrors = P.nerrors + 1
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
end

local function in_window()
    return P.got_main and P.cd == WANT_CD and P.since >= WANT_SINCE - LEAD and P.since < WANT_SINCE
end

local function walk(head)
    local call = P.calls
    local addr = bit.band(head, 0xFFFFFF)
    local slot, steps, tags, packets = 0, 0, 0, 0
    while addr ~= 0xFFFFFF do
        steps = steps + 1
        if steps > MAX_STEPS then error("the chain does not end") end
        if addr >= RAM or bit.band(addr, 3) ~= 0 then error(string.format("a tag at 0x%08x outside RAM or off the word grid", addr)) end
        local w = mem32[addr / 4]
        local n = bit.rshift(w, 24)
        tags = tags + 1
        if n == 0 then
            slot = addr
        else
            if addr + 4 + 4 * n > RAM then error("a packet runs past RAM") end
            local words = {}
            for i = 1, n do words[i] = string.format("%08x", mem32[addr / 4 + i]) end
            P.lines[#P.lines + 1] = string.format("p %d %x %x %d %s", call, slot, addr, n, table.concat(words, " "))
            packets = packets + 1
        end
        addr = bit.band(w, 0xFFFFFF)
    end
    P.packets = P.packets + packets
    P.lines[#P.lines + 1] = string.format("otag %d since=%d head=0x%08x packets=%d tags=%d", call, P.since, head, packets, tags)
end

local function on_draw()
    if not in_window() then return end
    P.calls = P.calls + 1
    walk(R.GPR.n.a0)
end

local dump       -- defined below; on_top pauses after a complete dump

local function take()
    local ss = PCSX.GPU.takeScreenShot()
    local w, h, bpp = tonumber(ss.width), tonumber(ss.height), tonumber(ss.bpp)
    if bpp == 0 then bpp = 16 elseif bpp == 1 then bpp = 24 end
    local data = tostring(ss.data)
    local f, why = io.open(RAW_PATH, "wb")
    if not f then error("cannot write the raw file: " .. tostring(why)) end
    f:write(data)
    if not f:close() then error("cannot finish the raw file") end
    P.taken = string.format("moment %s pass=%d cd=%d since=%d w=%d h=%d bpp=%d bytes=%d", SPEC, P.pass, P.cd, P.since, w, h, bpp, #data)
end

local function on_top()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main then return end
    P.pass = P.pass + 1
    P.since = P.since + 1
    if P.cd == WANT_CD and P.since == WANT_SINCE and not P.taken then
        take()
        P.want_end = true       -- the run ends at the next vsync, not from inside a breakpoint
        if PAUSE_PATH then
            -- pause here, at the loop top: the VRAM the runner reads is the one of the moment (a later vsync would be mid-pass)
            P.paused = true
            SMOKE.done = true       -- boot_smoke.lua reads a pause as a CPU exception unless done; the probe ends the run itself
            P.self_finish = true
            pcall(dump, true)
            local f = io.open(PAUSE_PATH, "w")
            if f then
                f:write("paused\n")
                f:close()
            end
            PCSX.pauseEmulator()
        end
    end
end

local function on_main()
    if R.GPR.n.gp ~= MAIN_GP or P.got_main then return end
    P.got_main = true
end

local function on_finish_request()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main then return end
    P.cd = P.cd + 1
    P.since = 0
end

local function make(f)
    return function()
        local ok, err = pcall(f)
        if not ok then note_error(tostring(err)) end
        return true
    end
end

for _, spec in ipairs({ { MAIN_ENTRY, on_main }, { LOOP_TOP, on_top }, { CD_FINISH, on_finish_request }, { DRAW_OTAG, on_draw } }) do
    local ok, h = pcall(PCSX.addBreakpoint, spec[1], "Exec", 4, "gpuwords", make(spec[2]))
    if ok and h then
        P.handles[#P.handles + 1] = h
    else
        note_error(string.format("breakpoint 0x%08x not set: %s", spec[1], tostring(h)))
    end
end

dump = function(final)
    local f, why = io.open(LOG_PATH, "w")
    if not f then
        note_error("cannot open the log: " .. tostring(why))
        return false
    end
    local ok, err = pcall(function()
        if P.taken then f:write(P.taken, "\n") end
        for _, l in ipairs(P.lines) do f:write(l, "\n") end
        for _, text in ipairs(P.errors) do f:write("error ", (text:gsub("[\r\n]", " ")), "\n") end
        if final then f:write(string.format("end errors=%d calls=%d packets=%d\n", P.nerrors, P.calls, P.packets)) end
    end)
    local closed = f:close()
    if not ok then
        note_error("log write failed: " .. tostring(err))
        return false
    end
    return closed and true or false
end

P.vsync = PCSX.Events.createEventListener("GPU::Vsync", function()
    if P.want_end and not P.ended then
        P.ended = true
        local text = string.format("PASS gpuwords-probe calls=%d packets=%d", P.calls, P.packets)
        if P.self_finish then
            pcall(function()
                local f = io.open(assert(os.getenv("MML_SMOKE_RESULT")), "w")
                if f then
                    f:write(text, "\n")
                    f:close()
                end
                print("gpuwords_probe: " .. text)
                PCSX.quit(0)
            end)
        else
            pcall(function() SMOKE.finish(true, text) end)
        end
    end
end)

SMOKE.on_finish = function()
    local ok, err = pcall(dump, true)
    if not ok then print("gpuwords_probe: final dump failed: " .. tostring(err)) end
end

print(string.format("gpuwords_probe: %d breakpoints set, moment %s lead %d", #P.handles, SPEC, LEAD))
