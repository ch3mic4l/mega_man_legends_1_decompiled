-- redux/frame_probe.lua
-- Passive display-area probe inside PCSX-Redux for the same-moment frame comparison with the PC build (docs/pc-port/same-moment-frames.md, "Same-moment
-- frames"; tools/pc/redux_frame.py runs it). It does not drive the game: redux/boot_smoke.lua runs the boot with MML_SMOKE_NO_INPUT=1 (no
-- pad taps at all) and loads this file at its end when MML_SMOKE_PROBE names it. It writes nothing to RAM or VRAM.
--
-- A moment is named by game events, never by a vblank number (the PC's and Redux's vblank time bases differ):
--   pass:P    the P-th arrival at the top of the game's frame loop (main's loop, the instruction `PC_HOOK(frame)` marks on the PC), counted
--             from 1 since the first entry of `main` (Game_run_frame_loop) with ROCK_NEO's gp
--   cd:N+K    the K-th arrival at that loop top after the N-th entry of Cd_request_finish (N, K >= 1)
-- At the moment the probe takes the display area as Redux's software GPU shows it (PCSX.GPU.takeScreenShot(): the area GP1(05h) and the
-- display range/mode give, straight from VRAM) and writes it raw to <MML_FRAME_OUT>/<k>.raw (k = the moment's index in MML_FRAME_MOMENTS,
-- from 1): the screenshot's bytes, as the GPU has them (16 bpp: little-endian 1555 halfwords, the mask bit included; 24 bpp: R, G, B bytes).
-- When every moment is taken the probe ends the run (MML_SMOKE.finish).
--
-- Scripted input (optional, MML_FRAME_PRESS): the PC side's `pc_game --press MOMENT BUTTON[+BUTTON...][,HOLD]` at the same game event.
-- The smoke runs with MML_SMOKE_NO_INPUT=1 (its own taps are by vsync counts, which differ on the PC), so this probe presses and
-- releases the pad itself: at the loop top that is the press's moment the buttons go down, HOLD tops later they come up; the pad calls
-- are made at the next GPU::Vsync (not from inside a breakpoint), which is when the PC's pad core hands the mask over too (its mask is
-- set at the top, read at the next vblank). Presses may overlap: like the PC's pad core (the masks are ORed) the probe holds the UNION
-- of the buttons of the presses that are down, so a button one press releases stays down while another press still holds it (P.want at
-- the tops, P.applied what the pad has been given; the vsync makes the pad match P.want). MML_FRAME_PRESS = ";"-separated
-- `MOMENT|BUTTON[+BUTTON...]|HOLD` (positive hold in loop tops). MML_FRAME_PRESS_FILE can carry the same text for long routes.
-- A short hold must span a vsync before its release. A press never fires if its moment is passed over; the log lists each as `press <k> <spec> <buttons> down pass=.. cd=.. since=..
-- frame=.. stage=.. window=..` and `up`.
--
-- Pass trace (optional, MML_FRAME_TRACE = a file; diagnostic, `tools/pc/redux_frametrace.py`): one line per event, for the buffer-phase
-- comparison with the PC (docs/pc-port.md, "Buffer phase"): `T <pass> cd=<N> since=<K> frame=<smoke frame> buf=<scratchpad 0> counter=<u16
-- at 2> stage=<Game_stage> window=0x<word> cdstate=<Cd_state> wait=<Cd_state_ticks> res=<Cd_result> st=<Cd_last_status byte 0>` at every loop top, `C frame=..` at an entry of Cd_request_finish, `V a0=<mode> frame=..` /
-- `D a0=<mode> frame=..` / `P frame=..` / `O frame=..` at an entry of VSync / DrawSync / PutDispEnv / DrawOTag and `<name> a0=<n> frame=..` at an
-- entry of the libcd calls and the CD loader's functions (TRACE_CALLS below; addresses by those names in MML_FRAME_SYMS, required when the trace is on) while
-- ROCK_NEO's gp is in use and `main` has been entered. The file is appended to at every dump and closed by the final one; the moments,
-- the presses and everything else are as without it.
--
-- Environment: MML_FRAME_LOG (the log), MML_FRAME_OUT (the directory for the raw files, existing), MML_FRAME_SYMS (a Lua chunk returning
-- { Game_stage, Main_gp, Main_entry, Loop_top, Cd_request_finish, Frame_buf }, written by the runner from the ELF; Frame_buf = the word
-- holding the current display buffer, D_80098934), MML_FRAME_MOMENTS (comma-separated moments, each pass:P or cd:N+K).
--
-- Log (rewritten every 300 vsyncs and by the final dump, which boot_smoke.lua's finish() triggers before it quits):
--   frame 1
--   moment <k> <spec> pass=<P> cd=<N> since=<K> frame=<smoke frame> stage=<Game_stage> window=0x<word at 0x80100000> buf=<scratchpad 0>
--          counter=<u16 at scratchpad 2> db=0x<word at Frame_buf> off=<0|1> sx=<x> sy=<y> mode=<n> w=<W> h=<H> bpp=<16|24> bytes=<n>
--          (one line; off/sx/sy/mode are what the game last commanded through the GP1 port: GP1(03h) display off, GP1(05h) start, GP1(08h)
--          mode bits 0-6, GP1(00h) resetting them to on-after-3 / 0,0 / 0 as psx-spx says: the screenshot reads VRAM whatever the display state)
--   press <k> <spec> <buttons> <down|up> pass=<P> cd=<N> since=<K> frame=<smoke frame> stage=<Game_stage> window=0x<word>
--                                     (the top at which the press went down / came up, not the vsync the pad call is made at)
--   error <k> <text>                  a handler error or a failed write (at most 5 texts)
--   end errors=<n> moments=<n>        last line, only in the final dump; a log without it is incomplete
-- The state words are the same ones the PC prints (pc_game's `dumped moment` line), for the comparison.
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in the global MML_FRAME; every handler runs under
-- pcall; every breakpoint handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_FRAME_LOG"), "MML_FRAME_LOG not set")
local OUT_DIR = assert(os.getenv("MML_FRAME_OUT"), "MML_FRAME_OUT not set")
local SYMS = assert(dofile(assert(os.getenv("MML_FRAME_SYMS"), "MML_FRAME_SYMS not set")), "MML_FRAME_SYMS returned nothing")
local MOMENTS_TEXT = assert(os.getenv("MML_FRAME_MOMENTS"), "MML_FRAME_MOMENTS not set")
local SMOKE = assert(MML_SMOKE, "frame_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")
local GAME_STAGE = assert(SYMS.Game_stage, "MML_FRAME_SYMS has no Game_stage")
local MAIN_GP = assert(SYMS.Main_gp, "MML_FRAME_SYMS has no Main_gp")
local MAIN_ENTRY = assert(SYMS.Main_entry, "MML_FRAME_SYMS has no Main_entry")
local LOOP_TOP = assert(SYMS.Loop_top, "MML_FRAME_SYMS has no Loop_top")
local CD_FINISH = assert(SYMS.Cd_request_finish, "MML_FRAME_SYMS has no Cd_request_finish")
local FRAME_BUF = assert(SYMS.Frame_buf, "MML_FRAME_SYMS has no Frame_buf")

local TRACE_PATH = os.getenv("MML_FRAME_TRACE")
local ROUTE_PATH = os.getenv("MML_FRAME_ROUTE")
local route_state = ROUTE_PATH and dofile(ROUTE_PATH)
local TRACE_FILE, TRACE_BUF = nil, {}
local WINDOW_ADDR = 0x80100000
local DUMP_EVERY = 300
local SHORT_HOLD = 4           -- below the four-pass minimum of inline moments-file presses
local PRESS_TEXT = os.getenv("MML_FRAME_PRESS")
local PRESS_FILE = os.getenv("MML_FRAME_PRESS_FILE")
if PRESS_FILE then
    assert(not PRESS_TEXT, "MML_FRAME_PRESS and MML_FRAME_PRESS_FILE are both set")
    local file = assert(io.open(PRESS_FILE, "rb"))
    PRESS_TEXT = assert(file:read("*a"))
    file:close()
end

MML_FRAME = { handles = {}, vsync = nil, moments = {}, taken = {}, ntaken = 0, errors = {}, nerrors = 0, got_main = false,
               pass = 0, cd = 0, since = 0, want_end = false, ended = false }
local P = MML_FRAME

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local mem32 = ffi.cast("uint32_t*", mem)
local scratch = ffi.cast("uint8_t*", PCSX.getScratchPtr())
local R = PCSX.getRegisters()

local function note_error(text)
    P.nerrors = P.nerrors + 1
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
end

local TRACE_COUNT = { lines = 0, tops = 0, cds = 0, pass = 0 }

local function trace(line)
    if not TRACE_FILE then return end
    TRACE_BUF[#TRACE_BUF + 1] = line
    TRACE_COUNT.lines = TRACE_COUNT.lines + 1
    local tag = line:sub(1, 2)
    if tag == "T " then
        TRACE_COUNT.tops = TRACE_COUNT.tops + 1
        TRACE_COUNT.pass = tonumber(line:match("^T (%d+)")) or TRACE_COUNT.pass
    elseif tag == "C " then
        TRACE_COUNT.cds = TRACE_COUNT.cds + 1
    end
end

-- Writes the buffered lines (the final call adds the completion marker `E lines=.. tops=.. cds=.. pass=..`, the counters of every line
-- written, and closes the file). Returns true, or false and why: a write, flush or close that failed is never silent (the caller notes it
-- as a probe error, so `end errors=N` says the trace is not whole; tools/pc/redux_frame.py validate_trace).
local function trace_flush(final)
    if not TRACE_FILE then return true end
    local text = table.concat(TRACE_BUF, "\n") .. (#TRACE_BUF > 0 and "\n" or "")
    TRACE_BUF = {}
    if final then
        text = text .. string.format("E lines=%d tops=%d cds=%d pass=%d\n", TRACE_COUNT.lines, TRACE_COUNT.tops, TRACE_COUNT.cds, TRACE_COUNT.pass)
    end
    local ok, why = TRACE_FILE:write(text)
    if not ok then return false, "trace write failed: " .. tostring(why) end
    ok, why = TRACE_FILE:flush()
    if not ok then return false, "trace flush failed: " .. tostring(why) end
    if final then
        local f = TRACE_FILE
        TRACE_FILE = nil
        ok, why = f:close()
        if not ok then return false, "trace close failed: " .. tostring(why) end
    end
    return true
end

if TRACE_PATH and TRACE_PATH ~= "" then
    TRACE_FILE = assert(io.open(TRACE_PATH, "w"))
end

-- "pass:P" / "cd:N+K" -> { spec, after_cd, pass, cd, since }; digits only, each >= 1
for spec in string.gmatch(MOMENTS_TEXT, "[^,]+") do
    local m = { spec = spec }
    local p = string.match(spec, "^pass:(%d+)$")
    local n, k = string.match(spec, "^cd:(%d+)%+(%d+)$")
    if p and tonumber(p) >= 1 then
        m.after_cd, m.pass = false, tonumber(p)
    elseif n and tonumber(n) >= 1 and tonumber(k) >= 1 then
        m.after_cd, m.cd, m.since = true, tonumber(n), tonumber(k)
    else
        error("MML_FRAME_MOMENTS: not pass:P or cd:N+K: " .. spec)
    end
    P.moments[#P.moments + 1] = m
end
assert(#P.moments > 0, "MML_FRAME_MOMENTS is empty")
if route_state then
    assert(TRACE_FILE and #P.moments == 1 and P.moments[1].pass, "route observation needs a trace and one end pass")
end

-- Index downs by their trigger and schedule ups at the down pass + hold. Keep script order at a shared top.
P.press_log, P.want, P.applied = {}, {}, {}
local pass_down, cd_down, pass_up, button_counts = {}, {}, {}, {}
local function schedule(index, key, press)
    local list = index[key]
    if not list then
        list = {}
        index[key] = list
    end
    list[#list + 1] = press
end
local press_count = 0
if PRESS_TEXT and PRESS_TEXT ~= "" then
    for item in string.gmatch(PRESS_TEXT, "[^;]+") do
        local spec, buttons, hold = string.match(item, "^([^|]+)|([^|]+)|(%d+)$")
        assert(spec, "MML_FRAME_PRESS: not MOMENT|BUTTON[+BUTTON...]|HOLD: " .. item)
        press_count = press_count + 1
        local pr = { k = press_count, spec = spec, buttons_text = buttons, hold = tonumber(hold), buttons = {} }
        assert(pr.hold > 0, "MML_FRAME_PRESS: hold must be positive: " .. item)
        local p = string.match(spec, "^pass:(%d+)$")
        local n, k = string.match(spec, "^cd:(%d+)%+(%d+)$")
        if p and tonumber(p) >= 1 then
            schedule(pass_down, tonumber(p), pr)
        elseif n and tonumber(n) >= 1 and tonumber(k) >= 1 then
            local cd = tonumber(n)
            if not cd_down[cd] then cd_down[cd] = {} end
            schedule(cd_down[cd], tonumber(k), pr)
        else
            error("MML_FRAME_PRESS: not pass:P or cd:N+K: " .. spec)
        end
        for name in string.gmatch(buttons, "[^+]+") do
            local b = PCSX.CONSTS.PAD.BUTTON[name]
            assert(b ~= nil, "MML_FRAME_PRESS: not a pad button: " .. name)
            pr.buttons[#pr.buttons + 1] = b
        end
    end
end

-- the display state the game commanded (GP1 port stores seen since the start of the run; a reset leaves the display off, start 0,0, mode 0)
local gp1 = { off = 1, sx = 0, sy = 0, mode = 0 }

-- the value of the `sw` at pc (or the instruction before it) that stored to `addr`, or nil
local rom = ffi.cast("uint8_t*", PCSX.getRomPtr())
local function fetch(pc)
    local phys = bit.band(pc, 0x1FFFFFFF)
    if phys >= 0x1FC00000 then return ffi.cast("uint32_t*", rom + bit.band(phys - 0x1FC00000, 0x7FFFF))[0] end
    return ffi.cast("uint32_t*", mem + bit.band(phys, 0x1FFFFF))[0]
end

local function stored_value(addr)
    for _, pc in ipairs({ R.pc, R.pc - 4 }) do
        local w = fetch(pc)
        if bit.rshift(w, 26) == 0x2B then    -- sw rt, imm(rs)
            local rs, rt = bit.band(bit.rshift(w, 21), 31), bit.band(bit.rshift(w, 16), 31)
            local imm = bit.band(w, 0xFFFF)
            if imm >= 0x8000 then imm = imm - 0x10000 end
            if bit.band(R.GPR.r[rs] + imm, 0xFFFFFFFF) == bit.band(addr, 0xFFFFFFFF) then
                return bit.band(R.GPR.r[rt], 0xFFFFFFFF)
            end
        end
    end
    return nil
end

local function on_gp1()
    local v = stored_value(0x1F801814)
    if v == nil then error(string.format("a GP1 store at pc=0x%08x that is not a plain sw", R.pc)) end
    local cmd = bit.rshift(v, 24)
    if cmd == 0x00 then gp1.off, gp1.sx, gp1.sy, gp1.mode = 1, 0, 0, 0
    elseif cmd == 0x03 then gp1.off = bit.band(v, 1)
    elseif cmd == 0x05 then gp1.sx, gp1.sy = bit.band(v, 0x3FF), bit.band(bit.rshift(v, 10), 0x1FF)
    elseif cmd == 0x08 then gp1.mode = bit.band(v, 0x7F) end
end

local function u32(vaddr) return mem32[bit.band(vaddr, 0x1FFFFF) / 4] end

local function take(k, m)
    local gs = mem[bit.band(GAME_STAGE, 0x1FFFFF)]
    if gs >= 128 then gs = gs - 256 end
    local ss = PCSX.GPU.takeScreenShot()
    local w, h, bpp = tonumber(ss.width), tonumber(ss.height), tonumber(ss.bpp)
    if bpp == 0 then bpp = 16 elseif bpp == 1 then bpp = 24 end         -- the enum: BPP_16, BPP_24
    local data = tostring(ss.data)
    local f, why = io.open(string.format("%s/%d.raw", OUT_DIR, k), "wb")
    if not f then error("cannot write the raw file: " .. tostring(why)) end
    f:write(data)
    if not f:close() then error("cannot finish the raw file") end
    P.taken[k] = string.format(
        "moment %d %s pass=%d cd=%d since=%d frame=%d stage=%d window=0x%08x buf=%d counter=%d db=0x%08x off=%d sx=%d sy=%d mode=%d w=%d h=%d bpp=%d bytes=%d",
        k, m.spec, P.pass, P.cd, P.since, SMOKE.frame, gs, u32(WINDOW_ADDR), scratch[0], scratch[2] + 256 * scratch[3], u32(FRAME_BUF),
        gp1.off, gp1.sx, gp1.sy, gp1.mode, w, h, bpp, #data)
    P.ntaken = P.ntaken + 1
end

local function press_line(k, pr, what)
    local gs = mem[bit.band(GAME_STAGE, 0x1FFFFF)]
    if gs >= 128 then gs = gs - 256 end
    P.press_log[#P.press_log + 1] = string.format("press %d %s %s %s pass=%d cd=%d since=%d frame=%d stage=%d window=0x%08x", k, pr.spec,
                                                  pr.buttons_text, what, P.pass, P.cd, P.since, SMOKE.frame, gs, u32(WINDOW_ADDR))
end

-- the scripted presses at this top: the buttons wanted down are the union of the presses that have fired and not yet been released; the pad
-- calls themselves wait for the next vsync (apply_wanted)
local function press_tops()
    local cd = cd_down[P.cd]
    local abs, rel, ups = pass_down[P.pass], cd and cd[P.since], pass_up[P.pass]
    if not (abs or rel or ups) then return end

    local events = {}
    for _, list in pairs({ abs = abs, rel = rel, ups = ups }) do
        for _, pr in ipairs(list) do events[#events + 1] = pr end
    end
    table.sort(events, function(a, b) return a.k < b.k end)
    for _, pr in ipairs(events) do
        local down = not pr.down_frame
        if down then
            pr.down_frame = SMOKE.frame
            schedule(pass_up, P.pass + pr.hold, pr)
        elseif pr.hold < SHORT_HOLD and pr.down_frame == SMOKE.frame then
            note_error("press " .. pr.k .. " (" .. pr.spec .. ") expired before a vsync")
        end
        press_line(pr.k, pr, down and "down" or "up")
        for _, b in ipairs(pr.buttons) do
            local count = (button_counts[b] or 0) + (down and 1 or -1)
            button_counts[b] = count
            P.want[b] = count > 0 or nil
        end
    end
    pass_up[P.pass] = nil
end

-- the vsync: the pad is made to hold exactly P.want (a button is set when wanted and not applied, cleared when applied and not wanted)
local function apply_wanted()
    local pad = PCSX.SIO0.slots[1].pads[1]
    for b in pairs(P.want) do
        if not P.applied[b] then pad.setOverride(b) end
    end
    for b in pairs(P.applied) do
        if not P.want[b] then pad.clearOverride(b) end
    end
    local applied = {}
    for b in pairs(P.want) do applied[b] = true end
    P.applied = applied
end

local function want_differs()
    for b in pairs(P.want) do if not P.applied[b] then return true end end
    for b in pairs(P.applied) do if not P.want[b] then return true end end
    return false
end

-- the loop top: update the counters first, then take every moment this arrival is (an arrival can be several)
local function on_top()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main then return end
    if route_state and P.want_end then return end
    P.pass = P.pass + 1
    P.since = P.since + 1
    if route_state then
        route_state(P, trace, GAME_STAGE)
        press_tops()
        P.want_end = P.pass == P.moments[1].pass
        return
    end
    if TRACE_FILE then
        local gs = mem[bit.band(GAME_STAGE, 0x1FFFFF)]
        if gs >= 128 then gs = gs - 256 end
        trace(string.format("T %d cd=%d since=%d frame=%d buf=%d counter=%d stage=%d window=0x%08x cdstate=%d wait=%d res=%d st=%d", P.pass,
                            P.cd, P.since, SMOKE.frame, scratch[0], scratch[2] + 256 * scratch[3], gs, u32(WINDOW_ADDR),
                            bit.tobit(u32(SYMS.Cd_state)), bit.tobit(u32(SYMS.Cd_state_ticks)), mem[bit.band(SYMS.Cd_result, 0x1FFFFF)],
                            mem[bit.band(SYMS.Cd_last_status, 0x1FFFFF)]))
    end
    press_tops()
    for k, m in ipairs(P.moments) do
        if not P.taken[k] then
            local hit = m.after_cd and (P.cd == m.cd and P.since == m.since) or (not m.after_cd and P.pass == m.pass)
            if hit then take(k, m) end
        end
    end
    if P.ntaken == #P.moments then P.want_end = true end     -- the run ends at the next vsync, not from inside a breakpoint
end

local function on_main()
    if R.GPR.n.gp ~= MAIN_GP or P.got_main then return end
    P.got_main = true
end

local function on_finish_request()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main or (route_state and P.want_end) then return end
    P.cd = P.cd + 1
    P.since = 0
    trace(string.format("C frame=%d", SMOKE.frame))
end

-- the traced library calls (MML_FRAME_TRACE): entry of VSync / DrawSync (with the mode), PutDispEnv, DrawOTag
local function on_call(tag, with_arg)
    return function()
        if R.GPR.n.gp ~= MAIN_GP or not P.got_main then return end
        if with_arg then
            trace(string.format("%s a0=%d frame=%d", tag, bit.tobit(R.GPR.n.a0), SMOKE.frame))      -- the mode, as a signed 32-bit number
        else
            trace(string.format("%s frame=%d", tag, SMOKE.frame))
        end
    end
end

local function make(f)
    return function()
        local ok, err = pcall(f)
        if not ok then note_error(tostring(err)) end
        return true
    end
end

local BREAKPOINTS = { { MAIN_ENTRY, on_main, "Exec" }, { LOOP_TOP, on_top, "Exec" }, { CD_FINISH, on_finish_request, "Exec" } }
if not route_state then
    BREAKPOINTS[#BREAKPOINTS + 1] = { 0x1F801814, on_gp1, "Write" }
end
if TRACE_FILE and not route_state then
    for _, name in ipairs({ "Cd_state", "Cd_state_ticks", "Cd_result", "Cd_last_status" }) do
        assert(SYMS[name], "MML_FRAME_SYMS has no " .. name .. " (MML_FRAME_TRACE is on)")
    end
    -- { symbol, tag, whether the line carries a0 }; the PC's trace (tools/pc/frametrace_gdb.py) uses the same tags
    local TRACE_CALLS = { { "VSync", "V", true }, { "DrawSync", "D", true }, { "PutDispEnv", "P", false }, { "DrawOTag", "O", false },
                          { "CdControl", "CdControl", true }, { "CdControlB", "CdControlB", true },
                          { "Cd_ready_cb_ring", "Cd_ready_cb_ring", true }, { "Cd_ready_cb_buffer", "Cd_ready_cb_buffer", true },
                          { "Cd_sync_cb", "Cd_sync_cb", true }, { "Cd_state_read_chunks", "Cd_state_read_chunks", false } }
    for _, c in ipairs(TRACE_CALLS) do
        BREAKPOINTS[#BREAKPOINTS + 1] = { assert(SYMS[c[1]], "MML_FRAME_SYMS has no " .. c[1] .. " (MML_FRAME_TRACE is on)"),
                                           on_call(c[2], c[3]), "Exec" }
    end
end
for _, spec in ipairs(BREAKPOINTS) do
    local ok, h = pcall(PCSX.addBreakpoint, spec[1], spec[3], 4, "frame", make(spec[2]))
    if ok and h then
        P.handles[#P.handles + 1] = h
    else
        note_error(string.format("breakpoint 0x%08x not set: %s", spec[1], tostring(h)))
    end
end

-- Returns true when the file was written and closed.
local function dump(final)
    local tok, tres, twhy = pcall(trace_flush, final)
    if not tok then
        note_error("trace flush: " .. tostring(tres))
    elseif tres == false then
        note_error(tostring(twhy))
    end
    local f, why = io.open(LOG_PATH, "w")
    if not f then
        note_error("cannot open the log: " .. tostring(why))
        return false
    end
    local ok, err = pcall(function()
        f:write("frame 1\n")
        for k = 1, #P.moments do
            if P.taken[k] then f:write(P.taken[k], "\n") end
        end
        for _, line in ipairs(P.press_log) do f:write(line, "\n") end
        for i, text in ipairs(P.errors) do f:write(string.format("error %d %s\n", i, (text:gsub("[\r\n]", " ")))) end
        if final then f:write(string.format("end errors=%d moments=%d\n", P.nerrors, P.ntaken)) end
    end)
    local closed = f:close()
    if not ok then
        note_error("log write failed: " .. tostring(err))
        return false
    end
    return closed and true or false
end

SMOKE.vsync_listener(function()      -- through vsync_rotate.lua (boot_smoke.lua): fresh listeners every 8,192 events, Redux leaks stack slots
    pcall(function() if SMOKE.frame % DUMP_EVERY == 0 then dump(false) end end)
    if want_differs() then
        local ok, err = pcall(apply_wanted)
        if not ok then note_error("pad: " .. tostring(err)) end
    end
    if P.want_end and not P.ended then
        P.ended = true
        pcall(function() SMOKE.finish(true, string.format("PASS frame-probe moments=%d", P.ntaken)) end)
    end
end)

-- boot_smoke.lua's finish() calls this just before PCSX.quit: the one place the final, marked dump is written.
SMOKE.on_finish = function()
    local ok, err = pcall(dump, true)
    if not ok then print("frame_probe: final dump failed: " .. tostring(err)) end
end

print(string.format("frame_probe: %d breakpoints set, %d moments", #P.handles, #P.moments))
