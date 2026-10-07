-- redux/gpu_vram.lua
-- Driver of the VRAM comparison (docs/pc-redux.md, "Comparing with PCSX-Redux"; tools/pc/redux_vram.py runs it). The guest is
-- tools/pc/redux/gpu_player.S: it plays one scene's GP0/GP1 words into Redux's GPU, reads all of VRAM back with GP0(C0h)
-- into VRAM_BUF and arrives at `sync_point`. This script owns the other side of that handshake:
--   * Exec breakpoint on sync_point: if the guest's mailbox marker says VRAM_BUF holds a finished scene, write the 1 MiB to
--     <out>/NNNN.vram (little-endian halfwords, row-major, bit 15 = mask bit), the words the scene's GPUREAD chunks read to
--     <out>/NNNN.reads (little-endian words) and, if the guest gave up on a GPUSTAT wait, the mailbox error code to
--     <out>/NNNN.err (decimal); then copy the next scene's chunk stream into
--     IN_BUF and set the mailbox word count (0 once every scene is done);
--   * Exec breakpoint on finished_spin: write the result and quit.
-- Redux has no documented Lua VRAM accessor (PCSX.GPU has takeScreenShot, the display area only), so the guest reads VRAM
-- back through the GPU's own C0h transfer: what the game would see, and independent of the renderer.
--
-- Environment (all required): MML_VRAM_SYMS (a Lua chunk returning {mailbox=, sync_point=, finished_spin=, in_buf=, vram_buf=, log_buf=}),
-- MML_VRAM_PLAN (a Lua chunk returning {pack=<file of chunk streams>, out=<dir>, scenes={{off=,len=},...}}),
-- MML_VRAM_RESULT (the result file). `in_size` in the symbols (optional, default 0xA0000) is the input buffer's size: the big-input player
-- of the GPU capture has more. Result: one line, `RUNNING scene=N` while going, `PASS scenes=N` or `FAIL <reason>`;
-- PCSX.quit(0) after PASS, PCSX.quit(1) after FAIL.
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global (an unreferenced one is
-- garbage-collected); every handler body runs under pcall (a Lua error in a handler core-dumps Redux); the handlers
-- return true.

local ffi = require("ffi")

local SYMS = assert(dofile(assert(os.getenv("MML_VRAM_SYMS"), "MML_VRAM_SYMS not set")))
local PLAN = assert(dofile(assert(os.getenv("MML_VRAM_PLAN"), "MML_VRAM_PLAN not set")))
local RESULT_PATH = assert(os.getenv("MML_VRAM_RESULT"), "MML_VRAM_RESULT not set")

local MARKER = 0x600DF00D
local VRAM_BYTES = 1024 * 512 * 2
local MAX_LOG_WORDS = 0x30000 / 4

MML_VRAM = { handles = {}, done = false, dumped = 0 }
local S = MML_VRAM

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
    print("gpu_vram: " .. text)
    PCSX.quit(ok and 0 or 1)
end

local function fail(reason)
    finish(false, string.format("FAIL %s (scene %d, pc=0x%08x)", reason, S.dumped, R.pc))
end

-- the scenes' chunk streams, read once (a Lua string stays valid while S.pack references it)
local pf = assert(io.open(PLAN.pack, "rb"))
S.pack = pf:read("*a")
pf:close()
local pack_ptr = ffi.cast("const uint8_t*", S.pack)

local mb = SYMS.mailbox
local function mailbox_word(i) return u32_at(mb + 4 * i)[0] end

local function on_sync()
    if S.done then return end
    if mailbox_word(4) == MARKER then
        -- the finished scene's VRAM
        local idx = mailbox_word(2)
        if idx ~= S.dumped then
            return fail(string.format("guest says scene %d is done, expected %d", idx, S.dumped))
        end
        local f = io.open(string.format("%s/%04d.vram", PLAN.out, S.dumped), "wb")
        if not f then return fail("cannot write " .. PLAN.out) end
        f:write(ffi.string(mem + off(SYMS.vram_buf), VRAM_BYTES))
        f:close()
        local nread, err = mailbox_word(6), mailbox_word(7)
        if nread > MAX_LOG_WORDS then return fail("read log count " .. nread) end
        f = io.open(string.format("%s/%04d.reads", PLAN.out, S.dumped), "wb")
        if not f then return fail("cannot write " .. PLAN.out) end
        f:write(ffi.string(mem + off(SYMS.log_buf), 4 * nread))
        f:close()
        if err ~= 0 then
            f = io.open(string.format("%s/%04d.err", PLAN.out, S.dumped), "w")
            if not f then return fail("cannot write " .. PLAN.out) end
            f:write(tostring(err), "\n")
            f:close()
        end
        S.dumped = S.dumped + 1
        write_result(string.format("RUNNING scene=%d", S.dumped))
    elseif S.dumped ~= 0 or mailbox_word(2) ~= 0xFFFFFFFF then
        return fail("sync without a finished scene")
    end
    local scene = PLAN.scenes[S.dumped + 1]
    if scene == nil then
        u32_at(mb + 0x0C)[0] = 0
    else
        assert(scene.len % 4 == 0 and scene.len <= (SYMS.in_size or 0xA0000), "scene does not fit IN_BUF")
        ffi.copy(mem + off(SYMS.in_buf), pack_ptr + scene.off, scene.len)
        u32_at(mb + 0x0C)[0] = scene.len / 4
    end
end

local function on_finished()
    if S.done then return end
    if S.dumped ~= #PLAN.scenes then return fail("finished early") end
    finish(true, string.format("PASS scenes=%d", S.dumped))
end

local function guarded(fn)
    return function()
        local ok, err = pcall(fn)
        if not ok then
            S.done = true
            write_result("FAIL lua error: " .. tostring(err))
            print("gpu_vram: lua error: " .. tostring(err))
            PCSX.quit(1)
        end
        return true
    end
end

S.handles[#S.handles + 1] = PCSX.addBreakpoint(SYMS.sync_point, "Exec", 4, "gpu_vram sync", guarded(on_sync))
S.handles[#S.handles + 1] = PCSX.addBreakpoint(SYMS.finished_spin, "Exec", 4, "gpu_vram finished", guarded(on_finished))
write_result("RUNNING scene=0")
