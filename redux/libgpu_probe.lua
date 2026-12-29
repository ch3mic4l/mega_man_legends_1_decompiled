-- redux/libgpu_probe.lua
-- Active probe of the original libgpu inside PCSX-Redux (docs/pc-port/libgpu-hle.md, "libgpu HLE"; tools/pc/redux_libgpu.py runs it).
-- Redux boots a game EXE with -exe (LOGO.EXE or ROCK_NEO.EXE: its own crt0 runs, so gp, sp and the BSS are the game's).
-- At the EXE's `main` (an Exec breakpoint) this script copies the stub tools/pc/redux/libgpu_stub.S into RAM and points pc at it;
-- from then on the stub calls one library function per step with the arguments this script puts in its mailbox, and this script
-- records what the library did, as facts, one line each, into the file named by MML_LIBGPU_LOG:
--
--   case <name>                         a group of steps (printed when the name changes)
--   step <tag> fn=<hex> args=<hex,..>   the call about to be made
--   gp0 <word> pc=<hex>   gp1 <word> pc=<hex>   a CPU store to the GP0 / GP1 port (the value is the store's source register; pc is
--                                       where the CPU was: the library, or BIOS code, 0xBFC.. / the kernel at 0x80000000..0x8000FFFF)
--   dmareg <ch> <reg> <word> pc=<hex> t=<n>   a CPU store to DMA channel 2 or 6's MADR / BCR / CHCR (reg = madr, bcr, chcr); t = the
--                                       CPU cycle counter (PCSX.getCPUCycles) at the store
--   list <ch> <madr> <n> <words..>      at a start of channel 2 in linked-list mode: the packets the list holds, each as
--                                       "<hdr>:<w0>,<w1>,.." in walk order (hdr = the tag word as it lies in RAM)
--   block <ch> <madr> <bcr> <words..>   at a start in block/slice mode: the first words at MADR (at most 8)
--   memw <addr> <word|?> pc=<hex>      a CPU store to one of the addresses the step asked to watch (`watch`)
--   entry <ch2chcr> <ch6chcr> t=<n>     DMA2 and DMA6 CHCR as the CPU read them just before the call (the stub reads them), t = cycle counter
--   ret <hex> cycles=<n> at=<n>         the function's return value (v0), at the instruction after the call, the CPU cycles
--                                       (PCSX.getCPUCycles) between the call instruction and its return, and the counter at the return
--   mem <tag> <addr> <hex bytes>        memory the step asked to see, at the end of the step
--   chcr ret=<ch2>,<ch6> poll1=<ch2> polls=<n> reads=<a>,<b> t=<n>   (before `idle`) DMA2 and DMA6 CHCR as the stub read them just after the
--                                       return; the wait loop's reads: how many it made (polls), DMA2 CHCR at its first one, and the number
--                                       of CPU reads of 0x1F8010A8 / 0x1F8010E8 made by the stub's own code that this script counted
--                                       (a Read breakpoint on each; = 2 + polls, entry and return reads included: the check that the
--                                       stub reads the controller's CHCR); t = the counter when the step went idle
--   idle gave_up=<0|1>                  the step is over (its delay and the wait for DMA 2/6 are done); 1 = a channel stayed busy
--                                       (the probe then ends with FAIL: a wait that expires means the next steps start on a busy DMA)
--   done                                the plan is finished
-- Lines between `step` and `ret` happened inside the call; between `ret` and `idle`, after it returned (a library that queues
-- work shows it there).
--
-- How the stored values are obtained: a Write breakpoint's invoker (`PCSX.addBreakpoint(addr, "Write", 4, cause, invoker)`) is
-- called just before the store and is not told the value, so the script decodes the instruction at pc (RAM, or the BIOS ROM
-- through PCSX.getRomPtr: some stores are made by BIOS code), checks that it is a store whose address (rs + imm) is the
-- breakpoint's, and reads the source register. A store it cannot decode this way is logged with the value `?`.
--
-- Environment: MML_LIBGPU_PLAN (a Lua chunk returning {stub=<flat stub image>, load=<its address>, start=, mailbox=, sync_point=,
-- ret_point=, idle_point=, finished_spin=, hook=<the EXE's main>, log=<output file>, steps={{case=,tag=,fn=,args={..},delay=, nowait=,
-- pre={{addr=,hex=}..}, watch={addr..}, look={{tag=,addr=,len=,indirect=}..}}..}}); a look with indirect=true reads the word at addr and dumps
-- len bytes at the KSEG0 address its low 24 bits name; MML_LIBGPU_RESULT (a file for the final line `PASS steps=N` or `FAIL <reason>`).
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global; every handler runs under
-- pcall; every handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local PLAN = assert(dofile(assert(os.getenv("MML_LIBGPU_PLAN"), "MML_LIBGPU_PLAN not set")))
local RESULT_PATH = assert(os.getenv("MML_LIBGPU_RESULT"), "MML_LIBGPU_RESULT not set")

MML_LIBGPU = { handles = {}, reads = { [0x1F8010A8] = 0, [0x1F8010E8] = 0 }, step = 0, done = false, in_step = false, case = nil, shadow = {}, watchers = {}, watch_active = {} }
local S = MML_LIBGPU

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local rom = ffi.cast("uint8_t*", PCSX.getRomPtr())
local R = PCSX.getRegisters()
local function ram_off(vaddr) return bit.band(vaddr, 0x1FFFFF) end
local function ram_u32(vaddr) return ffi.cast("uint32_t*", mem + ram_off(vaddr)) end
local function hex32(v) return bit.tohex(v) end

local logf = assert(io.open(PLAN.log, "w"))
local function emit(line)
    logf:write(line, "\n")
    logf:flush()
end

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
    emit("done")
    write_result(text)
    logf:close()
    PCSX.quit(ok and 0 or 1)
end

local function guarded(fn)
    return function(...)
        local args = { ... }
        local ok, err = pcall(function() fn(unpack(args)) end)
        if not ok then
            S.done = true
            write_result("FAIL lua error: " .. tostring(err))
            PCSX.quit(1)
        end
        return true
    end
end

-- instruction word at a guest address: RAM (KSEG0/KSEG1/KUSEG alike) or the BIOS ROM (0x1FC00000 and its mirrors)
local function fetch(pc)
    local phys = bit.band(pc, 0x1FFFFFFF)
    if phys >= 0x1FC00000 then
        return ffi.cast("uint32_t*", rom + bit.band(phys - 0x1FC00000, 0x7FFFF))[0]
    end
    return ffi.cast("uint32_t*", mem + bit.band(phys, 0x1FFFFF))[0]
end

-- the value of the store at `pc` to `addr`, or nil
local function stored_value(addr)
    for _, pc in ipairs({ R.pc, R.pc - 4 }) do
        local w = fetch(pc)
        local op = bit.rshift(w, 26)
        if op == 0x2B then    -- sw rt, imm(rs)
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

local function word_text(v) return v and hex32(v) or "?" end

-- walk a GPU linked list in RAM starting at the physical address `madr`
local function walk_list(madr)
    local out, n = {}, 0
    local addr = bit.band(madr, 0xFFFFFF)
    while n < 4096 do
        if addr >= 0x200000 then
            out[#out + 1] = string.format("@%06x:outside-ram", addr)
            break
        end
        local hdr = ram_u32(addr)[0]
        local len = bit.rshift(hdr, 24)
        local words = {}
        for i = 1, len do words[i] = hex32(ram_u32(addr + 4 * i)[0]) end
        out[#out + 1] = hex32(hdr) .. ":" .. table.concat(words, ",")
        n = n + 1
        local nxt = bit.band(hdr, 0xFFFFFF)
        if nxt == 0xFFFFFF then break end
        addr = nxt
    end
    if n >= 4096 then out[#out + 1] = "truncated" end
    return n, out
end

local DMA = { [0x1F8010A0] = { 2, "madr" }, [0x1F8010A4] = { 2, "bcr" }, [0x1F8010A8] = { 2, "chcr" },
              [0x1F8010E0] = { 6, "madr" }, [0x1F8010E4] = { 6, "bcr" }, [0x1F8010E8] = { 6, "chcr" } }

local function on_dma_store(addr)
    if not S.in_step then return end
    local v = stored_value(addr)
    local ch, reg = DMA[addr][1], DMA[addr][2]
    emit(string.format("dmareg %d %s %s pc=%s t=%d", ch, reg, word_text(v), hex32(R.pc), PCSX.getCPUCycles()))
    if v == nil then return end
    S.shadow[ch .. reg] = v
    if reg == "chcr" and bit.band(v, 0x01000000) ~= 0 then
        local madr, bcr = S.shadow[ch .. "madr"], S.shadow[ch .. "bcr"]
        local sync = bit.band(bit.rshift(v, 9), 3)
        if ch == 2 and sync == 2 and madr then
            local n, pk = walk_list(madr)
            emit(string.format("list %d %s %d %s", ch, hex32(madr), n, table.concat(pk, " ")))
        elseif madr and bcr and ch == 2 then
            local w = {}
            for i = 0, 7 do
                local a = bit.band(madr, 0x1FFFFC) + 4 * i
                if a < 0x200000 then w[#w + 1] = hex32(ram_u32(a)[0]) end
            end
            emit(string.format("block %d %s %s %s", ch, hex32(madr), hex32(bcr), table.concat(w, " ")))
        end
    end
end

local function on_port_store(name, addr)
    if not S.in_step then return end
    emit(string.format("%s %s pc=%s", name, word_text(stored_value(addr)), hex32(R.pc)))
end

local function hexdump(addr, len)
    return ffi.string(mem + ram_off(addr), len):gsub(".", function(c) return string.format("%02x", c:byte()) end)
end

local function prepare_step(st)
    if st.case ~= S.case then
        S.case = st.case
        emit("case " .. st.case)
    end
    for _, w in ipairs(st.pre or {}) do
        local bytes = w.hex:gsub("..", function(h) return string.char(tonumber(h, 16)) end)
        ffi.copy(mem + ram_off(w.addr), bytes, #bytes)
    end
    local mb = PLAN.mailbox
    ram_u32(mb + 0x08)[0] = st.fn
    for i = 1, 4 do ram_u32(mb + 0x0C + 4 * (i - 1))[0] = (st.args or {})[i] or 0 end
    ram_u32(mb + 0x1C)[0] = (st.args or {})[5] or 0
    ram_u32(mb + 0x2C)[0] = (st.args or {})[6] or 0
    ram_u32(mb + 0x24)[0] = st.delay or 0
    ram_u32(mb + 0x30)[0] = st.nowait and 1 or 0
    local a = {}
    for i = 1, 6 do a[i] = hex32((st.args or {})[i] or 0) end
    emit(string.format("step %s fn=%s args=%s", st.tag, hex32(st.fn), table.concat(a, ",")))
    S.watch_active = {}
    for _, addr in ipairs(st.watch or {}) do
        S.watch_active[addr] = true
        if not S.watchers[addr] then    -- one breakpoint per address for the whole run; it only reports while the step watches it
            S.watchers[addr] = PCSX.addBreakpoint(addr, "Write", 4, "libgpu watch", guarded(function()
                if S.in_step and S.watch_active[addr] then
                    emit(string.format("memw %s %s pc=%s", hex32(addr), word_text(stored_value(addr)), hex32(R.pc)))
                end
            end))
        end
    end
end

local function on_hook()
    if S.started then return end
    S.started = true
    local f = assert(io.open(PLAN.stub, "rb"))
    local blob = f:read("*a")
    f:close()
    ffi.copy(mem + ram_off(PLAN.load), blob, #blob)
    R.pc = PLAN.start
end

local function on_sync()
    if S.done then return end
    S.in_step = false
    S.reads = { [0x1F8010A8] = 0, [0x1F8010E8] = 0 }
    S.step = S.step + 1
    local st = PLAN.steps[S.step]
    if not st then
        ram_u32(PLAN.mailbox + 0x08)[0] = 0
        return
    end
    prepare_step(st)
    S.in_step = true
end

local function on_call()
    S.call_cycles = PCSX.getCPUCycles()
    if not S.in_step then return end
    emit(string.format("entry %s %s t=%d", hex32(ram_u32(PLAN.mailbox + 0x34)[0]), hex32(ram_u32(PLAN.mailbox + 0x38)[0]), S.call_cycles))
end

local function on_ret()
    if not S.in_step then return end
    local now = PCSX.getCPUCycles()
    emit(string.format("ret %s cycles=%d at=%d", hex32(R.GPR.n.v0), now - (S.call_cycles or 0), now))
end

local function on_idle()
    local st = PLAN.steps[S.step]
    if not S.in_step or not st then return end
    for _, l in ipairs(st.look or {}) do
        local addr = l.addr
        if l.indirect then addr = 0x80000000 + bit.band(ram_u32(l.addr)[0], 0xFFFFFF) end
        emit(string.format("mem %s %s %s", l.tag, hex32(addr), hexdump(addr, l.len)))
    end
    S.watch_active = {}
    local mb = PLAN.mailbox
    local polls, gave_up = ram_u32(mb + 0x44)[0], ram_u32(mb + 0x28)[0]
    emit(string.format("chcr ret=%s,%s poll1=%s polls=%d reads=%d,%d t=%d", hex32(ram_u32(mb + 0x3C)[0]), hex32(ram_u32(mb + 0x40)[0]),
                       hex32(ram_u32(mb + 0x48)[0]), polls, S.reads[0x1F8010A8], S.reads[0x1F8010E8], PCSX.getCPUCycles()))
    emit("idle gave_up=" .. gave_up)
    S.in_step = false
    -- the stub's own reads of the two CHCR addresses: entry + return + one per poll, each address (the breakpoints see the CPU's
    -- reads, so this is what makes the wait loop's address checkable)
    local want = 2 + polls
    if S.reads[0x1F8010A8] ~= want or S.reads[0x1F8010E8] ~= want then
        return finish(false, string.format("FAIL case %s step %s: the stub made %d / %d reads of DMA2 / DMA6 CHCR, expected %d each",
                                           st.case, st.tag, S.reads[0x1F8010A8], S.reads[0x1F8010E8], want))
    end
    if gave_up ~= 0 then
        return finish(false, string.format("FAIL case %s step %s: the wait for DMA 2/6 expired (a channel was still busy after %d polls)",
                                           st.case, st.tag, polls))
    end
end

local function on_finished()
    if S.step - 1 ~= #PLAN.steps then
        return finish(false, string.format("FAIL finished after %d of %d steps", S.step - 1, #PLAN.steps))
    end
    finish(true, string.format("PASS steps=%d", #PLAN.steps))
end

local function keep(h) S.handles[#S.handles + 1] = h end
keep(PCSX.addBreakpoint(PLAN.hook, "Exec", 4, "libgpu hook", guarded(on_hook)))
keep(PCSX.addBreakpoint(PLAN.sync_point, "Exec", 4, "libgpu sync", guarded(on_sync)))
keep(PCSX.addBreakpoint(PLAN.call_point, "Exec", 4, "libgpu call", guarded(on_call)))
keep(PCSX.addBreakpoint(PLAN.ret_point, "Exec", 4, "libgpu ret", guarded(on_ret)))
keep(PCSX.addBreakpoint(PLAN.idle_point, "Exec", 4, "libgpu idle", guarded(on_idle)))
keep(PCSX.addBreakpoint(PLAN.finished_spin, "Exec", 4, "libgpu finished", guarded(on_finished)))
keep(PCSX.addBreakpoint(0x1F801810, "Write", 4, "libgpu gp0", guarded(function() on_port_store("gp0", 0x1F801810) end)))
keep(PCSX.addBreakpoint(0x1F801814, "Write", 4, "libgpu gp1", guarded(function() on_port_store("gp1", 0x1F801814) end)))
for addr in pairs(DMA) do
    keep(PCSX.addBreakpoint(addr, "Write", 4, "libgpu dma", guarded(function() on_dma_store(addr) end)))
end
-- the stub's own CPU reads of DMA2 / DMA6 CHCR (pc inside the stub image): a Read breakpoint sees what the CPU reads, the stub counts
-- what it meant to read; on_idle compares the two
for _, addr in ipairs({ 0x1F8010A8, 0x1F8010E8 }) do
    keep(PCSX.addBreakpoint(addr, "Read", 4, "libgpu chcr read", guarded(function()
        if S.in_step and R.pc >= PLAN.load and R.pc <= PLAN.finished_spin + 8 then S.reads[addr] = S.reads[addr] + 1 end
    end)))
end
write_result("RUNNING")
