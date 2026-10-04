-- redux/ramhash_probe.lua
-- Passive RAM-hash probe inside PCSX-Redux for the boot-rung comparison with the PC build (docs/pc-port.md, "Boot-rung RAM
-- comparison"; tools/pc/redux_ramhash.py runs it). It does not drive the game: redux/boot_smoke.lua does (title -> New Game menu ->
-- first stage -> N live frames) and loads this file at its end when MML_SMOKE_PROBE names it. It writes nothing to RAM.
--
-- Checkpoints (both sides use the same logical events, numbered from the program's start):
--   0   kind=main        the first entry of `main` (func_80011C90, the first game function; MML_RAMHASH_SYMS Main_entry) while
--                        gp is ROCK_NEO.EXE's (LOGO.EXE, which runs first, has its own gp and code at the same addresses)
--   1.. kind=cd_finish   every entry of Cd_request_finish (the CD request's completion) while gp is ROCK_NEO's
-- At each: the frame (SMOKE.frame), the smoke state, the word at 0x80100000 (the overlay window: 0x14 = the title overlay chunk is
-- in), Game_stage, and 512 page hashes of the 2 MiB (4 KiB pages, redux/ramhash_fnv.lua). Only hashes leave the process, never
-- memory contents.
--
-- Stopping: MML_RAMHASH_MAX = N > 0 takes checkpoints 0..N and no more; 0 (default) takes them through the first cd_finish whose
-- window word is 0x14 ("title loaded"), plus MML_RAMHASH_MARGIN (default 1) further cd_finish checkpoints. The smoke carries on to
-- its end (the breakpoints stay set, cheap: they only count).
--
-- Line mode: when MML_RAMHASH_LINES names a file, the probe also hashes every 64-byte line of the 2 MiB at each checkpoint (the same hash
-- over 16 words; 32768 per checkpoint) and writes them there, in the final dump only:
--   lines 1
--   hash fnv1a32-words line=64 lines=64 pages=512
--   cl n=<k> pages=<512 groups of 64 hashes, 8 hex digits each, the groups comma separated>
--   end checkpoints=<n>
-- (the page log is unchanged; the narrowing is tools/pc/ramhash_compare.py's).
--
-- Environment: MML_RAMHASH_LOG (the log), MML_RAMHASH_LINES (optional), MML_RAMHASH_SYMS (a Lua chunk returning { Game_stage, Main_gp, Main_entry,
-- Cd_request_finish }, written by the runner from the ELF), MML_RAMHASH_FNV (redux/ramhash_fnv.lua), MML_RAMHASH_MAX,
-- MML_RAMHASH_MARGIN.
--
-- Output lines (rewritten every 300 vsyncs and at the end, so a run stopped from outside leaves its last state):
--   ramhash 1
--   hash fnv1a32-words page=4096 pages=512
--   cp n=<k> kind=<main|cd_finish> frame=<f> state=<STATE> window=0x<word> stage=<Game_stage> pages=<512 hashes, 8 hex digits, comma separated>
--   error <k> <text>                  a handler error or a failed log write (at most 5 texts)
--   end errors=<n> checkpoints=<n>    last line, written only by the final dump (boot_smoke.lua's finish() calls
--                                     MML_SMOKE.on_finish before it quits); a log without it is incomplete
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in the global MML_RAMHASH; every handler
-- runs under pcall; every breakpoint handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_RAMHASH_LOG"), "MML_RAMHASH_LOG not set")
local SYMS = assert(dofile(assert(os.getenv("MML_RAMHASH_SYMS"), "MML_RAMHASH_SYMS not set")), "MML_RAMHASH_SYMS returned nothing")
local FNV = assert(dofile(assert(os.getenv("MML_RAMHASH_FNV"), "MML_RAMHASH_FNV not set")), "MML_RAMHASH_FNV returned nothing")
local SMOKE = assert(MML_SMOKE, "ramhash_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")
local LINES_PATH = os.getenv("MML_RAMHASH_LINES")
if LINES_PATH == "" then LINES_PATH = nil end
local MAX = tonumber(os.getenv("MML_RAMHASH_MAX") or "0") or 0
local MARGIN = tonumber(os.getenv("MML_RAMHASH_MARGIN") or "1") or 1
local GAME_STAGE = assert(SYMS.Game_stage, "MML_RAMHASH_SYMS has no Game_stage")
local MAIN_GP = assert(SYMS.Main_gp, "MML_RAMHASH_SYMS has no Main_gp")
local MAIN_ENTRY = assert(SYMS.Main_entry, "MML_RAMHASH_SYMS has no Main_entry")
local CD_FINISH = assert(SYMS.Cd_request_finish, "MML_RAMHASH_SYMS has no Cd_request_finish")

local WINDOW_ADDR, TITLE_WORD = 0x80100000, 0x14
local PAGES = 512
local DUMP_EVERY = 300

MML_RAMHASH = { handles = {}, vsync = nil, cps = {}, nfinish = 0, got_main = false, title_n = nil, errors = {}, nerrors = 0, final = false }
local P = MML_RAMHASH

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local mem32 = ffi.cast("uint32_t*", mem)
local R = PCSX.getRegisters()

local function note_error(text)
    P.nerrors = P.nerrors + 1
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
end

local function done()
    if MAX > 0 then return #P.cps >= MAX + 1 end
    return P.title_n ~= nil and P.nfinish >= P.title_n + MARGIN
end

local function snapshot(kind)
    local win = mem32[bit.band(WINDOW_ADDR, 0x1FFFFF) / 4]
    local gs = mem[bit.band(GAME_STAGE, 0x1FFFFF)]
    if gs >= 128 then gs = gs - 256 end
    local cp = { n = #P.cps, kind = kind, frame = SMOKE.frame, state = SMOKE.state, window = win, stage = gs,
                 pages = FNV.page_hashes(mem32, 0, PAGES), lines = LINES_PATH and FNV.line_hashes(mem32, 0, PAGES) or nil }
    P.cps[#P.cps + 1] = cp
    return cp
end

local function on_main()
    if R.GPR.n.gp ~= MAIN_GP or P.got_main or done() then return end
    P.got_main = true
    snapshot("main")
end

local function on_finish_request()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main or done() then return end
    P.nfinish = P.nfinish + 1
    local cp = snapshot("cd_finish")
    if cp.window == TITLE_WORD and not P.title_n then P.title_n = P.nfinish end
end

local function make(f)
    return function()
        local ok, err = pcall(f)
        if not ok then note_error(tostring(err)) end
        return true
    end
end

for _, spec in ipairs({ { MAIN_ENTRY, on_main }, { CD_FINISH, on_finish_request } }) do
    local ok, h = pcall(PCSX.addBreakpoint, spec[1], "Exec", 4, "ramhash", make(spec[2]))
    if ok and h then
        P.handles[#P.handles + 1] = h
    else
        note_error(string.format("breakpoint 0x%08x not set: %s", spec[1], tostring(h)))
    end
end

-- Returns true when the file was written and closed (as fncov_probe.lua's dump).
local function dump(final)
    local f, why = io.open(LOG_PATH, "w")
    if not f then
        note_error("cannot open the log: " .. tostring(why))
        return false
    end
    local ok, err = pcall(function()
        f:write("ramhash 1\n", string.format("hash fnv1a32-words page=4096 pages=%d\n", PAGES))
        for _, cp in ipairs(P.cps) do
            local hs = {}
            for i, h in ipairs(cp.pages) do hs[i] = string.format("%08x", h) end
            f:write(string.format("cp n=%d kind=%s frame=%d state=%s window=0x%08x stage=%d pages=%s\n", cp.n, cp.kind, cp.frame,
                                  cp.state, cp.window, cp.stage, table.concat(hs, ",")))
        end
        for i, text in ipairs(P.errors) do f:write(string.format("error %d %s\n", i, (text:gsub("[\r\n]", " ")))) end
        if final then f:write(string.format("end errors=%d checkpoints=%d\n", P.nerrors, #P.cps)) end
    end)
    local closed = f:close()
    if not ok then
        note_error("log write failed: " .. tostring(err))
        return false
    end
    return closed and true or false
end

-- The line hashes (final dump only): returns true when the file was written and closed.
local function dump_lines()
    local f, why = io.open(LINES_PATH, "w")
    if not f then
        note_error("cannot open the lines log: " .. tostring(why))
        return false
    end
    local ok, err = pcall(function()
        f:write("lines 1\n", string.format("hash fnv1a32-words line=64 lines=64 pages=%d\n", PAGES))
        for _, cp in ipairs(P.cps) do
            local groups = {}
            for pg = 0, PAGES - 1 do
                local hs = {}
                for l = 1, 64 do hs[l] = string.format("%08x", cp.lines[pg * 64 + l]) end
                groups[pg + 1] = table.concat(hs)
            end
            f:write(string.format("cl n=%d pages=%s\n", cp.n, table.concat(groups, ",")))
        end
        f:write(string.format("end checkpoints=%d\n", #P.cps))
    end)
    local closed = f:close()
    if not ok then
        note_error("lines log write failed: " .. tostring(err))
        return false
    end
    return closed and true or false
end

P.vsync = PCSX.Events.createEventListener("GPU::Vsync", function()
    if P.final then return end
    pcall(function() if SMOKE.frame % DUMP_EVERY == 0 then dump(false) end end)
end)

-- boot_smoke.lua's finish() calls this just before PCSX.quit: the one place the final, marked dump is written.
SMOKE.on_finish = function()
    P.final = true
    local ok, err = pcall(function() if LINES_PATH then dump_lines() end end)
    if not ok then print("ramhash_probe: lines dump failed: " .. tostring(err)) end
    ok, err = pcall(dump, true)
    if not ok then print("ramhash_probe: final dump failed: " .. tostring(err)) end
end

print(string.format("ramhash_probe: %d breakpoints set, max=%d margin=%d", #P.handles, MAX, MARGIN))
