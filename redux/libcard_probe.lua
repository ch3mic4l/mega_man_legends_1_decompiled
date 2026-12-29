-- redux/libcard_probe.lua
-- Active probe of the original memory-card library (libcard, the BIOS card and file calls) inside PCSX-Redux (docs/pc-port/memory-card.md,
-- "Memory card", "Measured record"; tools/pc/redux_libcard.py runs it). Redux boots ROCK_NEO.EXE with -exe (its own crt0 runs, so gp,
-- sp and the BSS are the game's) and fresh memory-card files of the run's own (-memcard1/-memcard2, under build/). At the EXE's `main`
-- (an Exec breakpoint) this script copies the stub tools/pc/redux/libcard_stub.S into RAM and points pc at it; from then on the stub
-- calls one function per step with the arguments this script puts in its mailbox, and this script records what happened, as facts, one
-- line each, into the file named by `log` in the plan (MML_LIBCARD_PLAN). Times are the CPU cycle counter (PCSX.getCPUCycles), 33,868,800 per second.
--
--   case <name>                          a group of steps (printed when the name changes)
--   step <tag> fn=<hex> args=<hex,..> delay=<n>   the step about to start
--   call 1 t=<cyc>                       the call is made
--   ret 1 <hex> cycles=<cyc> at=<cyc>    its return value (v0), the cycles between the call and the return, and the counter at the return
--   vs t=<cyc>                           a vertical blank inside the step (the GPU::Vsync event)
--   evcbtab base=<hex> size=<hex>        (setup step) the kernel's event table: the words at 0x120 and 0x124
--   evcb <i> handle=<hex> class=<hex> status=<hex> spec=<hex> mode=<hex>   (setup step) event i's control block as the kernel holds it
--                                        right after the opens and enables (what the control: the kernel's copy of what we passed)
--   evw <i> status=<hex|?> pc=<hex> t=<cyc>   a CPU store to the status word of event i's control block (value stored, from the store at pc)
--   pollhit <i> t=<cyc>                  a TestEvent of ours returned nonzero for event i
--   evs <call|idle> <s0,..,s7>           the 8 status words read straight from the control blocks (not through a breakpoint): at the start
--                                        of a step (after its `step` line; not in the setup step or before it) and at its end (before
--                                        `idle`; not before the setup step is over); the replay of the `evw` lines must lead from one to
--                                        the other
--   evn r=<n,..> b=<n,..> o=<n,..>       (with `evs idle`) the probe's own count per event of the stores it saw in the step: of 0x4000
--                                        (r), of 0x2000 (b), of anything else or not decoded (o); the `evw` lines must add up to it
--   kb <fn> a0=<hex> a1=<hex> a2=<hex> t=<cyc>   a call of the B-function <fn> (7 DeliverEvent, 0x20 UnDeliverEvent) through the kernel's
--                                        B vector (a call from the game's library; the BIOS's own internal calls do not pass there)
--   vsn n=<n>                            (every step, before `idle`) the probe's own count of the vertical blanks it saw in the step; the
--                                        `vs` lines must add up to it
--   kbn d=<n> u=<n>                      (every step, before `idle`) the probe's own count of the DeliverEvent (d) and UnDeliverEvent (u)
--                                        calls it saw through the B vector in the step; the `kb` lines must add up to it
--   wait mask=<hex> hits=<n> rounds=<n> seen=<i,i,..>   (a `wait` step) what r_wait_all returned and left in the mailbox
--   sio txw=<n> rxr=<n> ctlw=<n>         (before `idle`) the CPU stores to the serial port's data register 0x1F801040, the loads from it,
--                                        and the stores to its control register 0x1F80104A, in the step; counts only
--   card <tag> slot=<n> len=<n> fnv=<hex>  (a step that asks for it, before `evs idle`) the card file of slot n (0 or 1) as Redux has it on
--                                        disk at the end of the step (Redux writes the whole file back after every sector it changes):
--                                        its length and 32-bit FNV-1a; the bytes are copied to <snapdir>/<tag>.mcd for the tool to read
--                                        back (the tool prints structure, never bytes, and removes the copies with the scratch directory)
--   mem <tag> <addr> <hex bytes>         memory the step asked to see, at the end of the step
--   hash <tag> <addr> <len> <hex>        a 32-bit FNV-1a of a memory range at the end of the step
--   idle t=<cyc>                         the step is over (its call, its delay)
--   done                                 the plan is finished (written last, by the same code that writes the result file)
--
-- How a store's value is obtained. A Write breakpoint's invoker is called just before the store and is not told the value, so the
-- script decodes the instruction at pc (RAM, or the BIOS ROM through PCSX.getRomPtr), checks it is a store whose address (rs + imm) is
-- the breakpoint's, and reads the source register ('?' if it cannot).
--
-- Environment: MML_LIBCARD_PLAN (a Lua chunk returning {stub=<flat stub image>, load=<its address>, start=, mailbox=, sync_point=,
-- call_point=, ret_point=, idle_point=, finished_spin=, setup_done=, poll_hit=, hook=<the EXE's main>, log=<output file>,
-- kernel={open=,enable=,test=,enter=,exit=}, cardfiles={<slot 0 file>, <slot 1 file>}, snapdir=<directory for the card copies>,
-- steps={{case=,tag=,fn=,args={..},delay=,setup=,wait=,open=,openkey=,fd=,fdkey=,pre={{addr=,hex=}..}, fill={{addr=,len=}..},
-- look={{tag=,addr=,len=}..}, hash={{tag=,addr=,len=}..}, cards={{tag=,slot=}..}}..}});
-- (`open`: the step is an `open`, its return is remembered as the last descriptor and under `openkey` if there is one; `fd` is the position
-- of an argument that takes the descriptor the last `open` returned, or the one `fdkey` names.)
-- MML_LIBCARD_RESULT (a file for the final line `PASS steps=N` or `FAIL <reason>`).
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global; every handler runs under pcall;
-- every handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local PLAN = assert(dofile(assert(os.getenv("MML_LIBCARD_PLAN"), "MML_LIBCARD_PLAN not set")))
local RESULT_PATH = assert(os.getenv("MML_LIBCARD_RESULT"), "MML_LIBCARD_RESULT not set")

MML_LIBCARD = { opened = {}, handles = {}, step = 0, done = false, in_step = false, case = nil, calls = 0, rets = 0, call_t = 0, ev = {}, txw = 0,
                rxr = 0, ctlw = 0, listeners = {} }
local S = MML_LIBCARD

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local rom = ffi.cast("uint8_t*", PCSX.getRomPtr())
local R = PCSX.getRegisters()
local function ram_off(vaddr) return bit.band(vaddr, 0x1FFFFF) end
local function ram_u32(vaddr) return ffi.cast("uint32_t*", mem + ram_off(vaddr)) end
local function hex32(v) return bit.tohex(v) end
local function hex8(v) return bit.tohex(bit.band(v, 0xFF), 2) end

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

local function fetch(pc)
    local phys = bit.band(pc, 0x1FFFFFFF)
    if phys >= 0x1FC00000 then
        return ffi.cast("uint32_t*", rom + bit.band(phys - 0x1FC00000, 0x7FFFF))[0]
    end
    return ffi.cast("uint32_t*", mem + bit.band(phys, 0x1FFFFF))[0]
end

local STORES = { [0x28] = 0xFF, [0x29] = 0xFFFF, [0x2B] = 0xFFFFFFFF }    -- sb sh sw: the mask of the stored value

-- (pc, rt, op) of the instruction at R.pc or R.pc - 4 whose address (rs + imm) is within [addr, addr + width) and whose opcode is a store
local function find_store(addr, width)
    for _, pc in ipairs({ R.pc, R.pc - 4 }) do
        local w = fetch(pc)
        local op = bit.rshift(w, 26)
        if STORES[op] then
            local rs, rt = bit.band(bit.rshift(w, 21), 31), bit.band(bit.rshift(w, 16), 31)
            local imm = bit.band(w, 0xFFFF)
            if imm >= 0x8000 then imm = imm - 0x10000 end
            local ea = bit.band(R.GPR.r[rs] + imm, 0x1FFFFFFF)    -- physical: the kernel may address its table through KUSEG
            local lo = bit.band(addr, 0x1FFFFFFF)
            if ea >= lo - 3 and ea < lo + width then
                return pc, rt, op, ea
            end
        end
    end
    return nil
end

local function hexdump(addr, len)
    return ffi.string(mem + ram_off(addr), len):gsub(".", function(c) return string.format("%02x", c:byte()) end)
end

local function fnv1a(addr, len)
    local h = 0x811C9DC5
    local base = ram_off(addr)
    for i = 0, len - 1 do
        h = bit.bxor(h, mem[base + i]) % 4294967296
        h = ((bit.lshift(h, 24) % 4294967296) + h * 0x193) % 4294967296
    end
    return h
end

-- --- steps ---------------------------------------------------------------------------------------------------------------------
local FILL = 0xA5

local function prepare_step(st)
    if st.case ~= S.case then
        S.case = st.case
        emit("case " .. st.case)
    end
    for _, w in ipairs(st.pre or {}) do
        local bytes = w.hex:gsub("..", function(h) return string.char(tonumber(h, 16)) end)
        ffi.copy(mem + ram_off(w.addr), bytes, #bytes)
    end
    for _, f in ipairs(st.fill or {}) do
        ffi.fill(mem + ram_off(f.addr), f.len, FILL)
    end
    local mb = PLAN.mailbox
    ram_u32(mb + 0x08)[0] = st.fn
    local args = {}
    for i = 1, 4 do args[i] = (st.args or {})[i] or 0 end
    if st.fd then    -- a file descriptor argument is what the last `open` (or the one `fdkey` names) returned
        args[st.fd] = (st.fdkey and S.opened[st.fdkey]) or (not st.fdkey and S.last_open) or 0xFFFFFFFF
    end
    for i = 1, 4 do ram_u32(mb + 0x0C + 4 * (i - 1))[0] = args[i] end
    S.cur_args = args
    ram_u32(mb + 0x20)[0] = st.delay or 0
    local a = {}
    for i = 1, 4 do a[i] = hex32(args[i]) end
    emit(string.format("step %s fn=%s args=%s delay=%d", st.tag, hex32(st.fn), table.concat(a, ","), st.delay or 0))
    S.calls, S.rets, S.txw, S.rxr, S.ctlw = 0, 0, 0, 0, 0
    S.evr, S.evb, S.evo = { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }, { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }, { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }
    S.kd, S.ku, S.vsn = 0, 0, 0
end

-- the 8 status words as the control blocks hold them now (a plain read of RAM), or nil before the table is known
local function ev_snapshot()
    if not S.ev[7] then return nil end
    local t = {}
    for i = 0, 7 do t[#t + 1] = hex32(ram_u32(S.ev[i])[0]) end
    return table.concat(t, ",")
end

local function counts(t)
    local o = {}
    for i = 0, 7 do o[#o + 1] = tostring(t[i]) end
    return table.concat(o, ",")
end

local function on_hook()
    if S.started then return end
    S.started = true
    local f = assert(io.open(PLAN.stub, "rb"))
    local blob = f:read("*a")
    f:close()
    ffi.copy(mem + ram_off(PLAN.load), blob, #blob)
    local k = PLAN.kernel
    local mb = PLAN.mailbox
    ram_u32(mb + 0x30)[0] = k.open
    ram_u32(mb + 0x34)[0] = k.enable
    ram_u32(mb + 0x38)[0] = k.test
    ram_u32(mb + 0x3C)[0] = k.enter
    ram_u32(mb + 0x40)[0] = k.exit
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
    local snap = ev_snapshot()
    if snap then emit("evs call " .. snap) end
end

local function on_call()
    if not S.in_step then return end
    S.calls = S.calls + 1
    S.call_t = PCSX.getCPUCycles()
    emit(string.format("call %d t=%d", S.calls, S.call_t))
end

local function on_ret()
    if not S.in_step then return end
    local now = PCSX.getCPUCycles()
    S.rets = S.rets + 1
    emit(string.format("ret %d %s cycles=%d at=%d", S.calls, hex32(R.GPR.n.v0), now - S.call_t, now))
    local st = PLAN.steps[S.step]
    if st and st.open then
        S.last_open = bit.band(R.GPR.n.v0, 0xFFFFFFFF)
        if st.openkey then S.opened[st.openkey] = S.last_open end
    end
end

-- the kernel's copy of the 8 events: its table base and size words (0x120, 0x124), each entry's class / status / spec / mode, and a
-- Write breakpoint on each status word
local function on_setup_done()
    if not S.in_step then return end
    local mb = PLAN.mailbox
    local base, size = ram_u32(0x120)[0], ram_u32(0x124)[0]
    emit(string.format("evcbtab base=%s size=%s", hex32(base), hex32(size)))
    -- the word holds the table's address in whatever segment the BIOS wrote it (KUSEG, KSEG0 or, in the retail BIOS, KSEG1: 0xA000E028)
    if bit.band(base, 0x1FFFFFFF) >= 0x200000 or bit.rshift(base, 29) == 3 or bit.rshift(base, 29) == 7 then return end
    base = 0x80000000 + bit.band(base, 0x1FFFFFFF)
    for i = 0, 7 do
        local h = ram_u32(mb + 0x50 + 4 * i)[0]
        local idx = bit.band(h, 0xFFFF)
        local e = base + idx * 0x1C
        if (h >= 0xF1000000 and h < 0xF1010000) and bit.band(e, 0x1FFFFFFF) + 0x1C <= 0x200000 then
            local w = ram_u32(e)
            emit(string.format("evcb %d handle=%s class=%s status=%s spec=%s mode=%s", i, hex32(h), hex32(w[0]), hex32(w[1]), hex32(w[2]),
                hex32(w[3])))
            S.ev[i] = e + 4
            S.listeners[#S.listeners + 1] = PCSX.addBreakpoint(e + 4, "Write", 4, "libcard evcb status " .. i,
                guarded(function()
                    if not S.in_step then return end
                    local pc, rt, op = find_store(e + 4, 4)
                    local v = "?"
                    local raw
                    if pc then
                        raw = bit.band(R.GPR.r[rt], STORES[op])
                        v = hex32(raw)
                    end
                    if raw == 0x4000 then S.evr[i] = S.evr[i] + 1
                    elseif raw == 0x2000 then S.evb[i] = S.evb[i] + 1
                    else S.evo[i] = S.evo[i] + 1 end
                    emit(string.format("evw %d status=%s pc=%s t=%d", i, v, hex32(R.pc), PCSX.getCPUCycles()))
                end))
        else
            emit(string.format("evcb %d handle=%s class=? status=? spec=? mode=?", i, hex32(h)))
        end
    end
end

local function on_poll_hit()
    if not S.in_step then return end
    emit(string.format("pollhit %d t=%d", R.GPR.n.s6, PCSX.getCPUCycles()))
end

local function on_idle()
    local st = PLAN.steps[S.step]
    if not S.in_step or not st then return end
    local mb = PLAN.mailbox
    if st.wait then
        local seen = {}
        local n = ram_u32(mb + 0x48)[0]
        for i = 0, math.min(n, 16) - 1 do seen[#seen + 1] = tostring(mem[ram_off(mb + 0x70 + i)]) end
        emit(string.format("wait mask=%s hits=%d rounds=%d seen=%s", hex32(ram_u32(mb + 0x44)[0]), n, ram_u32(mb + 0x4C)[0],
            table.concat(seen, ",")))
    end
    for _, l in ipairs(st.look or {}) do
        emit(string.format("mem %s %s %s", l.tag, hex32(l.addr), hexdump(l.addr, l.len)))
    end
    for _, l in ipairs(st.hash or {}) do
        emit(string.format("hash %s %s %d %s", l.tag, hex32(l.addr), l.len, hex32(fnv1a(l.addr, l.len))))
    end
    for _, c in ipairs(st.cards or {}) do
        local f = io.open(PLAN.cardfiles[c.slot + 1], "rb")
        local data = f and f:read("*a")
        if f then f:close() end
        if not data then
            return finish(false, string.format("FAIL case %s step %s: card file of slot %d unreadable", st.case, st.tag, c.slot))
        end
        local h = 0x811C9DC5
        for i = 1, #data do
            h = bit.bxor(h, data:byte(i)) % 4294967296
            h = ((bit.lshift(h, 24) % 4294967296) + h * 0x193) % 4294967296
        end
        local o = io.open(PLAN.snapdir .. "/" .. c.tag .. ".mcd", "wb")
        if not o then
            return finish(false, string.format("FAIL case %s step %s: cannot write the copy of %s", st.case, st.tag, c.tag))
        end
        o:write(data)
        o:close()
        emit(string.format("card %s slot=%d len=%d fnv=%s", c.tag, c.slot, #data, hex32(h)))
    end
    local snap = ev_snapshot()
    if snap then
        emit("evs idle " .. snap)
        emit(string.format("evn r=%s b=%s o=%s", counts(S.evr), counts(S.evb), counts(S.evo)))
    end
    emit(string.format("kbn d=%d u=%d", S.kd, S.ku))
    emit(string.format("vsn n=%d", S.vsn))
    emit(string.format("sio txw=%d rxr=%d ctlw=%d", S.txw, S.rxr, S.ctlw))
    emit(string.format("idle t=%d", PCSX.getCPUCycles()))
    S.in_step = false
    if S.rets ~= S.calls or S.calls ~= 1 then
        return finish(false, string.format("FAIL case %s step %s: %d calls and %d returns seen", st.case, st.tag, S.calls, S.rets))
    end
end

local function on_finished()
    if S.step - 1 ~= #PLAN.steps then
        return finish(false, string.format("FAIL finished after %d of %d steps", S.step - 1, #PLAN.steps))
    end
    finish(true, string.format("PASS steps=%d", #PLAN.steps))
end

local function on_b_call()
    if not S.in_step then return end
    local fn = bit.band(R.GPR.n.t1, 0xFF)
    if fn == 0x07 or fn == 0x20 then
        if fn == 0x07 then S.kd = S.kd + 1 else S.ku = S.ku + 1 end
        emit(string.format("kb %d a0=%s a1=%s a2=%s t=%d", fn, hex32(R.GPR.n.a0), hex32(R.GPR.n.a1), hex32(R.GPR.n.a2),
            PCSX.getCPUCycles()))
    end
end

local function keep(h) S.handles[#S.handles + 1] = h end
keep(PCSX.addBreakpoint(PLAN.hook, "Exec", 4, "libcard hook", guarded(on_hook)))
keep(PCSX.addBreakpoint(PLAN.sync_point, "Exec", 4, "libcard sync", guarded(on_sync)))
keep(PCSX.addBreakpoint(PLAN.call_point, "Exec", 4, "libcard call", guarded(on_call)))
keep(PCSX.addBreakpoint(PLAN.ret_point, "Exec", 4, "libcard ret", guarded(on_ret)))
keep(PCSX.addBreakpoint(PLAN.idle_point, "Exec", 4, "libcard idle", guarded(on_idle)))
keep(PCSX.addBreakpoint(PLAN.finished_spin, "Exec", 4, "libcard finished", guarded(on_finished)))
keep(PCSX.addBreakpoint(PLAN.setup_done, "Exec", 4, "libcard setup", guarded(on_setup_done)))
keep(PCSX.addBreakpoint(PLAN.poll_hit, "Exec", 4, "libcard poll hit", guarded(on_poll_hit)))
keep(PCSX.addBreakpoint(0x800000B0, "Exec", 4, "libcard B vector", guarded(on_b_call)))
keep(PCSX.addBreakpoint(0x1F801040, "Write", 1, "libcard sio tx", guarded(function() if S.in_step then S.txw = S.txw + 1 end end)))
keep(PCSX.addBreakpoint(0x1F801040, "Read", 1, "libcard sio rx", guarded(function() if S.in_step then S.rxr = S.rxr + 1 end end)))
keep(PCSX.addBreakpoint(0x1F80104A, "Write", 2, "libcard sio ctrl", guarded(function() if S.in_step then S.ctlw = S.ctlw + 1 end end)))
keep(PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        if S.in_step then
            S.vsn = S.vsn + 1
            emit(string.format("vs t=%d", PCSX.getCPUCycles()))
        end
    end)
    if not ok then
        S.done = true
        write_result("FAIL lua error: " .. tostring(err))
        PCSX.quit(1)
    end
end))
write_result("RUNNING")
