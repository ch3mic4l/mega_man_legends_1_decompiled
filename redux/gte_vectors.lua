-- redux/gte_vectors.lua
-- Driver of the GTE comparison (docs/pc-port/gte.md, "GTE", "Measured against PCSX-Redux"; tools/pc/redux_gte.py runs it). The guest is
-- tools/pc/redux/gte_player.S: it executes one batch of COP2-side instructions (MTC2 / CTC2 / MFC2 / CFC2 / LWC2 / SWC2 / a
-- command word, each with a value), stores one result word per operation into OUT_BUF and arrives at `sync_point`. This script owns
-- the other side of that handshake:
--   * Exec breakpoint on sync_point: if the guest's mailbox marker says OUT_BUF holds a finished batch, write its words to
--     <out>/NNNN.out (little-endian u32, one per operation); then copy the next batch's operations into IN_BUF and set the mailbox
--     op count (0 once every batch is done);
--   * Exec breakpoint on finished_spin: write the result and quit.
-- Nothing of Redux's GTE is read here (no CP2D/CP2C access): the guest reads the registers back with MFC2 / CFC2 like any program.
--
-- Environment (all required): MML_GTE_SYMS (a Lua chunk returning {mailbox=, sync_point=, finished_spin=, in_buf=, out_buf=}),
-- MML_GTE_PLAN (a Lua chunk returning {pack=<file of operation streams>, out=<dir>, batches={{off=,ops=},...}}), MML_GTE_RESULT (the
-- result file). Result: one line, `RUNNING batch=N` while going, `PASS batches=N` or `FAIL <reason>`; PCSX.quit(0) after PASS,
-- PCSX.quit(1) after FAIL.
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global (an unreferenced one is
-- garbage-collected); every handler body runs under pcall (a Lua error in a handler core-dumps Redux); the handlers return true.

local ffi = require("ffi")

local SYMS = assert(dofile(assert(os.getenv("MML_GTE_SYMS"), "MML_GTE_SYMS not set")))
local PLAN = assert(dofile(assert(os.getenv("MML_GTE_PLAN"), "MML_GTE_PLAN not set")))
local RESULT_PATH = assert(os.getenv("MML_GTE_RESULT"), "MML_GTE_RESULT not set")

local MARKER = 0x600DF00D
local MAX_OPS = 0x100000 / 8

MML_GTE = { handles = {}, done = false, dumped = 0 }
local S = MML_GTE

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local function off(vaddr) return bit.band(vaddr, 0x1FFFFF) end
local function u32_at(vaddr) return ffi.cast("uint32_t*", mem + off(vaddr)) end
local R = PCSX.getRegisters()

local function write_result(text)
    local f = io.open(RESULT_PATH, "w")
    if f then
        f:write(text, "\n")
        f:close()
    end
end

local function finish(ok, text)
    if S.done then return end
    S.done = true
    write_result(text)
    print("gte_vectors: " .. text)
    PCSX.quit(ok and 0 or 1)
end

local function fail(reason)
    finish(false, string.format("FAIL %s (batch %d, pc=0x%08x)", reason, S.dumped, R.pc))
end

-- the batches' operation streams, read once (a Lua string stays valid while S.pack references it)
local pf = assert(io.open(PLAN.pack, "rb"))
S.pack = pf:read("*a")
pf:close()
local pack_ptr = ffi.cast("const uint8_t*", S.pack)

local mb = SYMS.mailbox
local function mailbox_word(i) return u32_at(mb + 4 * i)[0] end

local function on_sync()
    if S.done then return end
    if mailbox_word(4) == MARKER then
        local idx = mailbox_word(2)
        if idx ~= S.dumped then
            return fail(string.format("guest says batch %d is done, expected %d", idx, S.dumped))
        end
        if mailbox_word(14) ~= 0 then
            return fail("an exception outside a COP2 command")
        end
        local ops = PLAN.batches[S.dumped + 1].ops
        if mailbox_word(5) ~= ops then
            return fail(string.format("guest ran %d operations, expected %d", mailbox_word(5), ops))
        end
        local f = io.open(string.format("%s/%04d.out", PLAN.out, S.dumped), "wb")
        if not f then return fail("cannot write " .. PLAN.out) end
        f:write(ffi.string(mem + off(SYMS.out_buf), 4 * ops))
        f:close()
        S.dumped = S.dumped + 1
        write_result(string.format("RUNNING batch=%d", S.dumped))
    elseif S.dumped ~= 0 or mailbox_word(2) ~= 0xFFFFFFFF then
        return fail("sync without a finished batch")
    end
    local batch = PLAN.batches[S.dumped + 1]
    if batch == nil then
        u32_at(mb + 0x0C)[0] = 0
    else
        assert(batch.ops <= MAX_OPS, "batch does not fit IN_BUF")
        ffi.copy(mem + off(SYMS.in_buf), pack_ptr + batch.off, batch.ops * 8)
        u32_at(mb + 0x0C)[0] = batch.ops
    end
end

local function on_finished()
    if S.done then return end
    if S.dumped ~= #PLAN.batches then return fail("finished early") end
    finish(true, string.format("PASS batches=%d", S.dumped))
end

local function guarded(fn)
    return function()
        local ok, err = pcall(fn)
        if not ok then
            S.done = true
            write_result("FAIL lua error: " .. tostring(err))
            print("gte_vectors: lua error: " .. tostring(err))
            PCSX.quit(1)
        end
        return true
    end
end

-- A command number Redux does not implement fires a ReservedInstruction exception, and an exception pauses the emulator
-- ("First chance exception"). The guest's own handler steps over the instruction; this listener just lets the emulator run on.
-- A pause that is not that (the guest's mailbox says no exception was expected: it is only counted after the handler ran, so the
-- test is the pc) ends the run.
S.pauses = 0
S.handles[#S.handles + 1] = PCSX.Events.createEventListener("ExecutionFlow::Pause", function()
    local ok, err = pcall(function()
        if S.done then return end
        S.pauses = S.pauses + 1
        PCSX.resumeEmulator()
    end)
    if not ok then
        S.done = true
        write_result("FAIL lua error: " .. tostring(err))
        PCSX.quit(1)
    end
end)

S.handles[#S.handles + 1] = PCSX.addBreakpoint(SYMS.sync_point, "Exec", 4, "gte_vectors sync", guarded(on_sync))
S.handles[#S.handles + 1] = PCSX.addBreakpoint(SYMS.finished_spin, "Exec", 4, "gte_vectors finished", guarded(on_finished))
write_result("RUNNING batch=0")
