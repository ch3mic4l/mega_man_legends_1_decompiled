-- redux/fncov_probe.lua
-- Passive function-coverage probe inside PCSX-Redux (docs/pc-port/function-coverage.md, "Function coverage"; tools/pc/redux_fncov.py runs it).
-- It does not drive the game: redux/boot_smoke.lua does (title -> New Game menu [-> dwell] -> first stage -> N live frames) and
-- loads this file at its end when MML_SMOKE_PROBE names it. It puts an Exec breakpoint on every address of a list and counts, per
-- (smoke state, Game_stage, word at 0x80100000), how often each was entered. Facts only (addresses and counts, never memory
-- contents), in the file named by MML_FNCOV_LOG, rewritten every 300 vsyncs so a run stopped from outside leaves its last state.
--
-- Environment: MML_FNCOV_LIST (a file: one hex address per line, the function entries of this pass), MML_FNCOV_LOG (the log),
-- MML_FNCOV_SYMS (a Lua chunk returning { Game_stage = addr, Main_gp = value }, written by the runner from the ELF).
--
-- Only entries made while gp is ROCK_NEO.EXE's count: LOGO.EXE (the movie player that runs first) has its own gp and its own code
-- at the same addresses. A breakpoint is an entry, not a visit: a jump into the middle of a function is not seen.
--
-- Redux allows about 600 live FFI callbacks (LuaJIT), one per breakpoint: the runner splits the full list into passes of at most
-- that many; each pass boots the game again.
--
-- Output lines:
--   fncov 1
--   list <N>                     addresses in MML_FNCOV_LIST
--   breakpoints <N>              Exec breakpoints that were set (a pass counts only if it equals the list)
--   hit <STATE> gs=<n> win=0x<word> 0x<addr> <count>
--   error <k> <text>             a handler error or a failed log write (at most 5 texts)
--   end errors=<n> hits=<n> vsyncs=<n>   last line, written only by the final dump (boot_smoke.lua's finish() calls
--                                        MML_SMOKE.on_finish before it quits); a log without it is incomplete
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in the global MML_FNCOV; every handler runs
-- under pcall; every breakpoint handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_FNCOV_LOG"), "MML_FNCOV_LOG not set")
local LIST_PATH = assert(os.getenv("MML_FNCOV_LIST"), "MML_FNCOV_LIST not set")
local SYMS = assert(dofile(assert(os.getenv("MML_FNCOV_SYMS"), "MML_FNCOV_SYMS not set")), "MML_FNCOV_SYMS returned nothing")
local SMOKE = assert(MML_SMOKE, "fncov_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")
local GAME_STAGE = assert(SYMS.Game_stage, "MML_FNCOV_SYMS has no Game_stage")
local MAIN_GP = assert(SYMS.Main_gp, "MML_FNCOV_SYMS has no Main_gp")

local WINDOW_ADDR = 0x80100000
local DUMP_EVERY = 300

MML_FNCOV = { handles = {}, vsync = nil, hits = {}, listed = 0, set = 0, nhits = 0, errors = {}, nerrors = 0, final = false }
local P = MML_FNCOV

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local R = PCSX.getRegisters()
local function u32(a) return ffi.cast("uint32_t*", mem + bit.band(a, 0x1FFFFF))[0] end

local function note_error(text)
    P.nerrors = P.nerrors + 1
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
end

-- hits[state][gs + 128 + win * 256][addr] = count: three levels, numeric keys (win is 32 bits, so the sum stays exact in a double)
local function hit(addr)
    if R.GPR.n.gp ~= MAIN_GP then return end
    local gs = mem[bit.band(GAME_STAGE, 0x1FFFFF)]
    if gs >= 128 then gs = gs - 256 end
    local by_state = P.hits[SMOKE.state]
    if not by_state then
        by_state = {}
        P.hits[SMOKE.state] = by_state
    end
    local key = gs + 128 + u32(WINDOW_ADDR) * 256
    local by_phase = by_state[key]
    if not by_phase then
        by_phase = {}
        by_state[key] = by_phase
    end
    by_phase[addr] = (by_phase[addr] or 0) + 1
    P.nhits = P.nhits + 1
end

local function make(addr)
    return function()
        local ok, err = pcall(hit, addr)
        if not ok then note_error(tostring(err)) end
        return true
    end
end

local n = 0
for line in io.lines(LIST_PATH) do
    local a = tonumber(line, 16)
    if a then
        n = n + 1
        local ok, h = pcall(PCSX.addBreakpoint, a, "Exec", 4, "fncov", make(a))
        if ok and h then
            P.handles[#P.handles + 1] = h
            P.set = P.set + 1
        else
            note_error(string.format("breakpoint 0x%08x not set: %s", a, tostring(h)))
        end
    end
end
P.listed = n

-- Returns true when the file was written and closed. A failure is recorded (and reaches the final dump, if that one gets written);
-- a final dump that cannot be written leaves no `end` line behind, which the runner treats as a failed run.
local function dump(final)
    local f, why = io.open(LOG_PATH, "w")
    if not f then
        note_error("cannot open the log: " .. tostring(why))
        return false
    end
    local lines = {}
    for state, by_state in pairs(P.hits) do
        for key, by_phase in pairs(by_state) do
            local gs = key % 256 - 128
            local win = (key - key % 256) / 256
            for addr, count in pairs(by_phase) do
                lines[#lines + 1] = string.format("hit %s gs=%d win=0x%08x 0x%08x %d", state, gs, win, addr, count)
            end
        end
    end
    table.sort(lines)
    local ok, err = pcall(function()
        f:write("fncov 1\n", string.format("list %d\n", P.listed), string.format("breakpoints %d\n", P.set))
        for _, l in ipairs(lines) do f:write(l, "\n") end
        for i, text in ipairs(P.errors) do f:write(string.format("error %d %s\n", i, (text:gsub("[\r\n]", " ")))) end
        if final then f:write(string.format("end errors=%d hits=%d vsyncs=%d\n", P.nerrors, P.nhits, SMOKE.frame)) end
    end)
    local closed = f:close()
    if not ok then
        note_error("log write failed: " .. tostring(err))
        return false
    end
    return closed and true or false
end

P.vsync = PCSX.Events.createEventListener("GPU::Vsync", function()
    if P.final then return end
    pcall(function() if SMOKE.frame % DUMP_EVERY == 0 then dump(false) end end)
end)

-- boot_smoke.lua's finish() calls this just before PCSX.quit (PASS or FAIL): the one place the final, marked dump is written.
-- PCSX.quit takes effect a little later, so the intermediate dumps stop here: one more would overwrite the marked log.
SMOKE.on_finish = function()
    P.final = true
    local ok, err = pcall(dump, true)
    if not ok then print("fncov_probe: final dump failed: " .. tostring(err)) end
end

print(string.format("fncov_probe: %d of %d breakpoints set", P.set, P.listed))
