-- redux/gtemat_probe.lua
-- Active probe of the original libgte matrix and light calls inside PCSX-Redux (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys";
-- tools/pc/redux_gtemat.py runs it). Redux boots a game EXE with -exe (ROCK_NEO.EXE: its own crt0 runs, so gp, sp and the BSS are the
-- game's). At the EXE's `main` (an Exec breakpoint) this script copies the stub tools/pc/redux/gtemat_stub.S into RAM and points pc at
-- it; from then on the stub calls one library function per step with the arguments and GTE register values this script puts in its
-- mailbox, and this script records, as facts, one line each, into the file named by the plan:
--
--   case <name>                          a group of steps (printed when the name changes)
--   step <tag> fn=<hex> args=<a0>,<a1>,<a2>,<a3>
--   pre <64 words>                       the register values the stub loaded (data 0..31, then control 0..31), hex
--   rb <64 words>                        the registers as the stub read them back after the load (what MFC2 / CFC2 return)
--   ret <v0> <v1>                        the return registers after the call
--   post <64 words>                      the registers after the call
--   mem <tag> <addr> <hex bytes>         memory the step asked to see, after the call
--   ramdiff <n> <addr:len,...>           (only for a step with `ramdiff`) the ranges of RAM outside the step's own look areas, the stub and
--                                        its stack that the call changed (n ranges; at most 32 listed)
--   scratch <n> <off:old>:<new>,...>     the scratchpad words the call changed (at most 16 listed)
--   idle                                 the step is over
--   done                                 the plan is finished
--
-- Environment: MML_GTEMAT_PLAN (a Lua chunk returning {stub=<flat stub image>, load=<its address>, start=, mailbox=, sync_point=, ret_point=,
-- idle_point=, finished_spin=, hook=<the EXE's main>, log=<output file>, steps={{case=, tag=, fn=, args={a0..a3}, pre={[index]=value},
-- mem={{addr=, hex=}..}, look={{tag=, addr=, len=}..}, ramdiff=bool}..}}); a register without an entry of `pre` is loaded with
-- fingerprint(index), below. MML_GTEMAT_RESULT: a file for the final line `PASS steps=N` or `FAIL <reason>`.
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global; every handler runs under pcall; every
-- handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")
ffi.cdef("int memcmp(const void *a, const void *b, size_t n);")

local PLAN = assert(dofile(assert(os.getenv("MML_GTEMAT_PLAN"), "MML_GTEMAT_PLAN not set")))
local RESULT_PATH = assert(os.getenv("MML_GTEMAT_RESULT"), "MML_GTEMAT_RESULT not set")

MML_GTEMAT = { handles = {}, step = 0, done = false, in_step = false, case = nil }
local S = MML_GTEMAT

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local hard = ffi.cast("uint8_t*", PCSX.getScratchPtr())
local R = PCSX.getRegisters()
local RAM = 0x200000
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

-- the register values a step without an override loads: index i -> a fixed pseudo-random word (the PC replay uses the same formula)
local function fingerprint(i)
    return bit.band(i * 0x9E3779B1 + 0x7F4A7C15, 0xFFFFFFFF)
end

local function hexdump(addr, len)
    return (ffi.string(mem + ram_off(addr), len):gsub(".", function(c) return string.format("%02x", c:byte()) end))
end

local function words64(base)
    local out = {}
    for i = 0, 63 do out[#out + 1] = hex32(ram_u32(base + 4 * i)[0]) end
    return table.concat(out, " ")
end

local snap = ffi.new("uint8_t[?]", RAM)
local snap_scratch = ffi.new("uint8_t[?]", 0x400)
local KEEP_BELOW_SP = 0x1000

local function prepare_step(st)
    if st.case ~= S.case then
        S.case = st.case
        emit("case " .. st.case)
    end
    for _, w in ipairs(st.mem or {}) do
        local bytes = w.hex:gsub("..", function(h) return string.char(tonumber(h, 16)) end)
        ffi.copy(mem + ram_off(w.addr), bytes, #bytes)
    end
    local mb = PLAN.mailbox
    ram_u32(mb + 0x08)[0] = st.fn
    for i = 1, 4 do ram_u32(mb + 0x0C + 4 * (i - 1))[0] = (st.args or {})[i] or 0 end
    local pre = st.pre or {}
    for i = 0, 63 do
        local v = pre[i]
        if v == nil then v = fingerprint(i) end
        ram_u32(mb + 0x40 + 4 * i)[0] = v
    end
    local a = {}
    for i = 1, 4 do a[i] = hex32((st.args or {})[i] or 0) end
    emit(string.format("step %s fn=%s args=%s", st.tag, hex32(st.fn), table.concat(a, ",")))
    emit("pre " .. words64(mb + 0x40))
    if st.ramdiff then
        ffi.copy(snap, mem, RAM)
        ffi.copy(snap_scratch, hard, 0x400)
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
    S.step = S.step + 1
    local st = PLAN.steps[S.step]
    if not st then
        ram_u32(PLAN.mailbox + 0x08)[0] = 0
        return
    end
    prepare_step(st)
    S.in_step = true
end

local function covered(off, areas)
    for _, a in ipairs(areas) do
        if off >= a[1] and off < a[2] then return true end
    end
    return false
end

local function ramdiff(st)
    local skip = { { ram_off(PLAN.load), ram_off(PLAN.load) + 0x1000 },
                   { ram_off(R.GPR.n.sp) - KEEP_BELOW_SP, ram_off(R.GPR.n.sp) + 0x200 } }
    for _, l in ipairs(st.look or {}) do skip[#skip + 1] = { ram_off(l.addr), ram_off(l.addr) + l.len } end
    local ranges, n = {}, 0
    for page = 0, RAM - 1, 0x1000 do
        if ffi.C.memcmp(snap + page, mem + page, 0x1000) ~= 0 then
            local cur
            for o = page, page + 0xFFF, 4 do
                local diff = ffi.cast("uint32_t*", snap + o)[0] ~= ffi.cast("uint32_t*", mem + o)[0] and not covered(o, skip)
                if diff then
                    if cur and cur[1] + cur[2] == o then cur[2] = cur[2] + 4 else cur = { o, 4 }; n = n + 1; ranges[#ranges + 1] = cur end
                end
            end
        end
    end
    local parts = {}
    for i = 1, math.min(#ranges, 32) do parts[i] = string.format("%08x:%d", 0x80000000 + ranges[i][1], ranges[i][2]) end
    emit(string.format("ramdiff %d %s", n, table.concat(parts, ",")))
    local sc, m = {}, 0
    for o = 0, 0x3FC, 4 do
        local old, new = ffi.cast("uint32_t*", snap_scratch + o)[0], ffi.cast("uint32_t*", hard + o)[0]
        if old ~= new then
            m = m + 1
            if m <= 16 then sc[#sc + 1] = string.format("%03x:%s:%s", o, hex32(old), hex32(new)) end
        end
    end
    emit(string.format("scratch %d %s", m, table.concat(sc, ",")))
end

local function on_ret()
    if not S.in_step then return end
    local mb = PLAN.mailbox
    -- the stub stores v0 / v1 and the registers right after this point; they are logged at idle
    S.ret_seen = true
end

local function on_idle()
    local st = PLAN.steps[S.step]
    if not S.in_step or not st then return end
    local mb = PLAN.mailbox
    emit("rb " .. words64(mb + 0x140))
    emit(string.format("ret %s %s", hex32(ram_u32(mb + 0x1C)[0]), hex32(ram_u32(mb + 0x20)[0])))
    emit("post " .. words64(mb + 0x240))
    for _, l in ipairs(st.look or {}) do
        emit(string.format("mem %s %s %s", l.tag, hex32(l.addr), hexdump(l.addr, l.len)))
    end
    if st.ramdiff then ramdiff(st) end
    emit("idle")
    S.in_step = false
end

local function on_finished()
    if S.step - 1 ~= #PLAN.steps then
        return finish(false, string.format("FAIL finished after %d of %d steps", S.step - 1, #PLAN.steps))
    end
    finish(true, string.format("PASS steps=%d", #PLAN.steps))
end

local function keep(h) S.handles[#S.handles + 1] = h end
keep(PCSX.addBreakpoint(PLAN.hook, "Exec", 4, "gtemat hook", guarded(on_hook)))
keep(PCSX.addBreakpoint(PLAN.sync_point, "Exec", 4, "gtemat sync", guarded(on_sync)))
keep(PCSX.addBreakpoint(PLAN.ret_point, "Exec", 4, "gtemat ret", guarded(on_ret)))
keep(PCSX.addBreakpoint(PLAN.idle_point, "Exec", 4, "gtemat idle", guarded(on_idle)))
keep(PCSX.addBreakpoint(PLAN.finished_spin, "Exec", 4, "gtemat finished", guarded(on_finished)))
write_result("RUNNING")
