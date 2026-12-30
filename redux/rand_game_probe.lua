-- redux/rand_game_probe.lua
-- Passive probe: the values the game's own rand() calls (BIOS A(2Fh)) return on its way through the boot smoke (docs/pc-port/bios-random-generator.md, "BIOS random
-- generator"; tools/pc/redux_rand.py --game runs it). Loaded by redux/boot_smoke.lua through MML_SMOKE_PROBE. It does not drive the game and writes
-- nothing to the guest. An Exec breakpoint on `rand` (main's 16-byte BIOS call wrapper) logs each call's caller, and an Exec breakpoint on every
-- return site (`jal rand` + 8, in main and the overlays: a list the runner builds from the ELFs) logs v0. Facts only: addresses and values.
--
-- Environment: MML_RAND_GAME_LOG (the log, written as it goes), MML_RAND_GAME_SYMS (a Lua chunk: { rand = addr, sites = { addr, ... } }).
-- Log lines: `call <n> ra=0x<hex> state=<smoke state> win=0x<hex>`, `ret <n> ra=0x<hex> v0=0x<hex>`, `end calls=<n> rets=<n> errors=<n>`
-- (the last only from the final dump: boot_smoke.lua's finish() calls MML_SMOKE.on_finish).
-- Rules (docs/emulator.md, "Boot smoke"): listeners live in a global; handlers run under pcall and return true.

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_RAND_GAME_LOG"), "MML_RAND_GAME_LOG not set")
local SYMS = assert(dofile(assert(os.getenv("MML_RAND_GAME_SYMS"), "MML_RAND_GAME_SYMS not set")))
local SMOKE = assert(MML_SMOKE, "rand_game_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")

MML_RANDGAME = { handles = {}, calls = 0, rets = 0, errors = 0, pending = nil }
local P = MML_RANDGAME

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local words = ffi.cast("uint32_t*", mem)
local R = PCSX.getRegisters()
local function u32(a) return words[bit.rshift(bit.band(a, 0x1FFFFF), 2)] end

local f = assert(io.open(LOG_PATH, "w"))
local function w(...) f:write(string.format(...)) f:flush() end

local function guarded(fn)
    return function(...)
        local ok, err = pcall(fn, ...)
        if not ok then
            P.errors = P.errors + 1
            if P.errors <= 5 then print("rand_game_probe: " .. tostring(err)) end
        end
        return true
    end
end

local function on_call()
    P.calls = P.calls + 1
    P.pending = { n = P.calls, ra = R.GPR.n.ra }
    w("call %d ra=0x%08x state=%s win=0x%x\n", P.calls, R.GPR.n.ra, SMOKE.state, u32(0x80100000))
end

local function on_ret()
    local p = P.pending
    if p and p.ra == R.pc then
        P.rets = P.rets + 1
        w("ret %d ra=0x%08x v0=0x%08x\n", p.n, p.ra, R.GPR.n.v0)
        P.pending = nil
    end
end

SMOKE.on_finish = function()
    w("end calls=%d rets=%d errors=%d\n", P.calls, P.rets, P.errors)
    f:close()
end

P.handles[#P.handles + 1] = PCSX.addBreakpoint(SYMS.rand, "Exec", 4, "rand call", guarded(on_call))
for _, a in ipairs(SYMS.sites) do
    P.handles[#P.handles + 1] = PCSX.addBreakpoint(a, "Exec", 4, "rand ret", guarded(on_ret))
end
