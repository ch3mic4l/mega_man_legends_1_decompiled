-- redux/rand_probe.lua
-- Driver of the BIOS random-generator measurement (docs/pc-port/bios-random-generator.md, "BIOS random generator"; tools/pc/redux_rand.py runs it). The guest is
-- tools/pc/redux/rand_player.S: it runs a plan of BIOS A(2Fh) rand() / A(30h) srand(seed) calls and stores each call's v0.
--   * Exec breakpoint on sync_point (the guest has just started, before its first BIOS call): copy the plan (pairs of words op, arg) to
--     PLAN_BUF and set the mailbox step count;
--   * Exec breakpoint on finished_spin: write the results (one word per step) to the result file and quit.
-- Passive otherwise: nothing but the plan goes into the guest, and no BIOS code is read.
--
-- Environment (all required): MML_RAND_SYMS (a Lua chunk returning {mailbox=, sync_point=, finished_spin=, plan_buf=, res_buf=}),
-- MML_RAND_PLAN (the plan file: little-endian word pairs), MML_RAND_RESULT (the result file: the words as the guest stored them),
-- MML_RAND_STATUS (one line: `PASS steps=N` or `FAIL <reason>`).
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global; every handler runs under pcall;
-- the handlers return true.

local ffi = require("ffi")

local SYMS = assert(dofile(assert(os.getenv("MML_RAND_SYMS"), "MML_RAND_SYMS not set")))
local PLAN_PATH = assert(os.getenv("MML_RAND_PLAN"), "MML_RAND_PLAN not set")
local RESULT_PATH = assert(os.getenv("MML_RAND_RESULT"), "MML_RAND_RESULT not set")
local STATUS_PATH = assert(os.getenv("MML_RAND_STATUS"), "MML_RAND_STATUS not set")

MML_RAND = { handles = {}, done = false, steps = 0 }
local S = MML_RAND

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local function off(vaddr) return bit.band(vaddr, 0x1FFFFF) end
local function u32_at(vaddr) return ffi.cast("uint32_t*", mem + off(vaddr)) end
local R = PCSX.getRegisters()

local function write_file(path, data)
    local f = io.open(path, "wb")
    if f then
        f:write(data)
        f:close()
    end
end

local function finish(ok, text)
    if S.done then return end
    S.done = true
    write_file(STATUS_PATH, text .. "\n")
    print("rand_probe: " .. text)
    PCSX.quit(ok and 0 or 1)
end

local function on_sync()
    if S.done then return end
    local f = assert(io.open(PLAN_PATH, "rb"))
    S.plan = f:read("*a")
    f:close()
    assert(#S.plan % 8 == 0 and #S.plan > 0, "bad plan")
    S.steps = #S.plan / 8
    ffi.copy(mem + off(SYMS.plan_buf), S.plan, #S.plan)
    u32_at(SYMS.mailbox + 8)[0] = S.steps
end

local function on_finished()
    if S.done then return end
    if u32_at(SYMS.mailbox + 4)[0] ~= 3 then
        return finish(false, string.format("FAIL guest state %d at the end (pc=0x%08x)", u32_at(SYMS.mailbox + 4)[0], R.pc))
    end
    write_file(RESULT_PATH, ffi.string(mem + off(SYMS.res_buf), 4 * S.steps))
    finish(true, string.format("PASS steps=%d", S.steps))
end

local function guarded(fn)
    return function()
        local ok, err = pcall(fn)
        if not ok then
            S.done = true
            write_file(STATUS_PATH, "FAIL lua error: " .. tostring(err) .. "\n")
            print("rand_probe: lua error: " .. tostring(err))
            PCSX.quit(1)
        end
        return true
    end
end

S.handles[#S.handles + 1] = PCSX.addBreakpoint(SYMS.sync_point, "Exec", 4, "rand sync", guarded(on_sync))
S.handles[#S.handles + 1] = PCSX.addBreakpoint(SYMS.finished_spin, "Exec", 4, "rand finished", guarded(on_finished))
write_file(STATUS_PATH, "RUNNING\n")
