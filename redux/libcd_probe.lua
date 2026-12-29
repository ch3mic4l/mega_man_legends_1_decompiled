-- redux/libcd_probe.lua
-- Active probe of the original libcd inside PCSX-Redux (docs/pc-port/cd-layer.md, "CD layer", "Measured record"; tools/pc/redux_libcd.py
-- runs it). Redux boots a game EXE with -exe and the disc image in the drive with -iso (LOGO.EXE or ROCK_NEO.EXE: its own crt0
-- runs, so gp, sp and the BSS are the game's). At the EXE's `main` (an Exec breakpoint) this script copies the stub
-- tools/pc/redux/libcd_stub.S into RAM and points pc at it; from then on the stub calls one library function per step with the
-- arguments this script puts in its mailbox, and this script records what happened, as facts, one line each, into the file named by
-- MML_LIBCD_LOG. Times are the CPU cycle counter (PCSX.getCPUCycles), 33,868,800 per second.
--
--   case <name>                          a group of steps (printed when the name changes)
--   step <tag> fn=<hex> args=<hex,..> repeat=<n> gap=<n> delay=<n>   the step about to start
--   call <n> t=<cyc>                     the n-th call of the step is made
--   ret <n> <hex> cycles=<cyc> at=<cyc>  its return value (v0), the cycles between the call and the return, and the counter at the return
--   pw <off> idx=<i> <val> pc=<hex> t=<cyc>   a CPU store to the CD controller port 0x1F801800+off (off 0..3); idx = the index last
--                                        written to 0x1F801800 ('?' before the first write), val = the byte stored
--   pr <off> idx=<i> <val|?> pc=<hex> t=<cyc> a CPU load from port 1..3 (1800 reads are only counted: `st0` below); val = the byte
--                                        the load returned, read from its register two instructions on ('?': not recovered)
--   st0 <n>                              (before `idle`) the number of CPU reads of 0x1F801800 in the step
--   cbsync <intr> <8 result bytes> t=<cyc> / cbready <intr> <8 result bytes> t=<cyc>   a callback the library made: a0, and the eight
--                                        bytes at a1 (the interrupt number and the result bytes the library passed)
--   cbend sync|ready t=<cyc>             the callback is about to return to the library
--   ccsync <hex> t=<cyc>                 the CdSync(1) a callback made before its own call returned this (v0)
--   ccall <sync|ready> fn=<hex> cmd=<hex> t=<cyc> / cret <hex> cycles=<cyc> t=<cyc>   the library call a callback makes (a step's `cbctl`):
--                                        before it, and its return value with the cycles it took
--   take <k> words=<n> t=<cyc> found=<lba-delta>@<byte offset>/<match length> touched=<n>   after the ready callback's CdGetSector:
--                                        where the bytes that landed at the destination lie in the raw image (sector LBA delta from the
--                                        step's first sector, byte offset in the raw 2352-byte sector, length of the leading match) and
--                                        how many bytes of the destination the call wrote (a filler byte marks the untouched ones)
--   take-hdr <k> <MM:SS:FF> mode=<n> sub=<file,channel,submode,coding>   the same for a step flagged `hdr`: the first 4 bytes of the
--                                        buffer as a BCD MSF and the next four as a subheader (positions and ids, nothing else)
--   mem <tag> <addr> <hex bytes>         memory the step asked to see, at the end of the step
--   idle t=<cyc>                         the step is over (its calls, its delay)
--   done                                 the plan is finished (written last, by the same code that writes the result file)
--
-- How the byte values are obtained. A Write breakpoint's invoker is called just before the store and is not told the value, so the
-- script decodes the instruction at pc (RAM, or the BIOS ROM through PCSX.getRomPtr), checks it is a store whose address (rs + imm)
-- is the breakpoint's, and reads the source register. A load is handled the other way round: the invoker is called before the load
-- executes, so the script notes the load's destination register and reads it when execution reaches the instruction two words
-- further (a one-shot Exec breakpoint per distinct address; the delay slot is in between). A load whose value was not recovered
-- before the next port access is logged with `?`.
--
-- Environment: MML_LIBCD_PLAN (a Lua chunk returning {stub=<flat stub image>, load=<its address>, start=, mailbox=, sync_point=,
-- call_point=, ret_point=, idle_point=, finished_spin=, cb_sync=, cb_ready=, take_done=, hook=<the EXE's main>, log=<output file>,
-- image=<the BIN, read-only>, cb_sync_exit=, cb_ready_exit=, cc_call=, cc_ret=, cc_sync=, cdsync=<CdSync's address>,
-- steps={{case=,tag=,fn=,args={..},delay=,repeat=,gap=,stop=,pre={{addr=,hex=}..},
-- look={{tag=,addr=,len=}..}, take={dst=,words=,advance=,words2=,end_=} | false, window={lo,hi}, hdr=, fill={{addr=,len=}..},
-- cbctl={mask=,fn=,cmd=,param=,result=,skip=,presync=}}..}});
-- MML_LIBCD_RESULT (a file for the final line `PASS steps=N` or `FAIL <reason>`).
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global; every handler runs under
-- pcall; every handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local PLAN = assert(dofile(assert(os.getenv("MML_LIBCD_PLAN"), "MML_LIBCD_PLAN not set")))
local RESULT_PATH = assert(os.getenv("MML_LIBCD_RESULT"), "MML_LIBCD_RESULT not set")

MML_LIBCD = { handles = {}, step = 0, done = false, in_step = false, case = nil, index = nil, st0 = 0, pending = nil, exec_at = {},
              calls = 0, rets = 0, call_t = 0, take_n = 0, window = nil, hdr = false, step_t0 = 0, cc_n = 0, cc_t = 0, cc_kind = "?" }
local S = MML_LIBCD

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
local LOADS = { [0x20] = true, [0x24] = true, [0x21] = true, [0x25] = true, [0x23] = true }    -- lb lbu lh lhu lw

-- (pc, rt) of the instruction at R.pc or R.pc - 4 whose address (rs + imm) is `addr` and whose opcode is in `set`, or nil
local function find_access(addr, set)
    for _, pc in ipairs({ R.pc, R.pc - 4 }) do
        local w = fetch(pc)
        local op = bit.rshift(w, 26)
        if set[op] then
            local rs, rt = bit.band(bit.rshift(w, 21), 31), bit.band(bit.rshift(w, 16), 31)
            local imm = bit.band(w, 0xFFFF)
            if imm >= 0x8000 then imm = imm - 0x10000 end
            if bit.band(R.GPR.r[rs] + imm, 0xFFFFFFFF) == bit.band(addr, 0xFFFFFFFF) then
                return pc, rt, op
            end
        end
    end
    return nil
end

local function idx_text() return S.index and tostring(S.index) or "?" end

-- the pending load: log it now with `?` if its value was never recovered
local function flush_pending()
    local p = S.pending
    if p then
        S.pending = nil
        emit(string.format("pr %d idx=%s ? pc=%s t=%d", p.off, p.idx, hex32(p.pc), p.t))
    end
end

local function on_port_write(off)
    if not S.in_step then return end
    local addr = 0x1F801800 + off
    local pc, rt, op = find_access(addr, STORES)
    local v = pc and bit.band(R.GPR.r[rt], STORES[op]) or nil
    if off == 0 and v then S.index = bit.band(v, 3) end
    flush_pending()
    emit(string.format("pw %d idx=%s %s pc=%s t=%d", off, idx_text(), v and hex8(v) or "?", hex32(R.pc), PCSX.getCPUCycles()))
end

local function capture(addr)
    local p = S.pending
    if p and p.target == addr then
        S.pending = nil
        emit(string.format("pr %d idx=%s %s pc=%s t=%d", p.off, p.idx, hex8(R.GPR.r[p.rt]), hex32(p.pc), p.t))
    end
end

local function on_port_read(off)
    if not S.in_step then return end
    if off == 0 then
        S.st0 = S.st0 + 1
        return
    end
    flush_pending()
    local addr = 0x1F801800 + off
    local pc, rt = find_access(addr, LOADS)
    local t = PCSX.getCPUCycles()
    if not pc then
        emit(string.format("pr %d idx=%s ? pc=%s t=%d", off, idx_text(), hex32(R.pc), t))
        return
    end
    local target = pc + 8
    S.pending = { off = off, idx = idx_text(), pc = pc, rt = rt, t = t, target = target }
    if not S.exec_at[target] then
        S.exec_at[target] = PCSX.addBreakpoint(target, "Exec", 4, "libcd load value", guarded(function() capture(target) end))
    end
end

local function hexdump(addr, len)
    return ffi.string(mem + ram_off(addr), len):gsub(".", function(c) return string.format("%02x", c:byte()) end)
end

local function in_ram(addr, len)
    local a = bit.band(addr, 0x1FFFFFFF)
    return a + len <= 0x200000
end

local function result_text(addr)
    if in_ram(addr, 8) then return hexdump(addr, 8) end
    return "--------------"
end

local FILL = 0xA5

local function on_cb(name)
    if not S.in_step then return end
    flush_pending()
    local a0, a1 = R.GPR.n.a0, R.GPR.n.a1
    emit(string.format("%s %d %s t=%d", name, bit.band(a0, 0xFF), result_text(a1), PCSX.getCPUCycles()))
    if name == "cbready" and ram_u32(PLAN.mailbox + 0x30)[0] ~= 0 then
        -- the destination of this take, filled with a marker, so what the take wrote can be told from what was there before
        local mb = PLAN.mailbox
        local dst, len = ram_u32(mb + 0x38)[0], (ram_u32(mb + 0x3C)[0] + ram_u32(mb + 0x50)[0]) * 4
        if in_ram(dst, len) then ffi.fill(mem + ram_off(dst), len, FILL) end
    end
    S.cc_kind = name == "cbsync" and "sync" or "ready"
end

local function on_cb_end(kind)
    if not S.in_step then return end
    flush_pending()
    emit(string.format("cbend %s t=%d", kind, PCSX.getCPUCycles()))
end

local function on_cc_sync()
    if not S.in_step then return end
    flush_pending()
    emit(string.format("ccsync %s t=%d", hex32(R.GPR.n.v0), PCSX.getCPUCycles()))
end

local function on_cc_call()
    if not S.in_step then return end
    flush_pending()
    S.cc_n = S.cc_n + 1
    S.cc_t = PCSX.getCPUCycles()
    emit(string.format("ccall %s fn=%s cmd=%02x t=%d", S.cc_kind, hex32(R.GPR.n.t9), bit.band(R.GPR.n.a0, 0xFF), S.cc_t))
end

local function on_cc_ret()
    if not S.in_step then return end
    flush_pending()
    local now = PCSX.getCPUCycles()
    emit(string.format("cret %s cycles=%d t=%d", hex32(R.GPR.n.v0), now - S.cc_t, now))
    S.cc_rets = (S.cc_rets or 0) + 1
end

-- --- the image: sector reads for `take` ---------------------------------------------------------------------------------------
local image = nil
local function sector(lba)
    if not image then image = assert(io.open(PLAN.image, "rb")) end
    image:seek("set", lba * 2352)
    return image:read(2352)
end

local function on_take_done()
    if not S.in_step then return end
    local mb = PLAN.mailbox
    local dst, words = ram_u32(mb + 0x38)[0], ram_u32(mb + 0x3C)[0] + ram_u32(mb + 0x50)[0]
    S.take_n = S.take_n + 1
    local len = words * 4
    if not in_ram(dst, len) then
        emit(string.format("take %d words=%d t=%d found=outside-ram touched=0", S.take_n, words, PCSX.getCPUCycles()))
        return
    end
    local buf = ffi.string(mem + ram_off(dst), len)
    local touched = len
    while touched > 0 and buf:byte(touched) == FILL do touched = touched - 1 end
    local found = "none"
    local needle = buf:sub(1, math.min(48, len))
    if S.window and #needle >= 16 and needle ~= string.rep("\0", #needle) then
        for lba = S.window[1], S.window[2] do
            local sec = sector(lba)
            if sec then
                local at = sec:find(needle, 1, true)
                if at then
                    local off = at - 1
                    local n = 0
                    while n < len and off + n < #sec and sec:byte(off + n + 1) == buf:byte(n + 1) do n = n + 1 end
                    found = string.format("%d@%d/%d", lba - S.window[1], off, n)
                    break
                end
            end
        end
    elseif S.window then
        found = "ambiguous"
    end
    emit(string.format("take %d words=%d t=%d found=%s touched=%d", S.take_n, words, PCSX.getCPUCycles(), found, touched))
    if S.hdr and len >= 12 then
        local b = { buf:byte(1, 12) }
        emit(string.format("take-hdr %d %02x:%02x:%02x mode=%d sub=%d,%d,%d,%d", S.take_n, b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]))
    end
end

-- --- steps ---------------------------------------------------------------------------------------------------------------------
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
    for i = 1, 4 do ram_u32(mb + 0x0C + 4 * (i - 1))[0] = (st.args or {})[i] or 0 end
    ram_u32(mb + 0x20)[0] = st.delay or 0
    ram_u32(mb + 0x24)[0] = st.repeat_n or 0
    ram_u32(mb + 0x28)[0] = st.gap or 0
    ram_u32(mb + 0x2C)[0] = st.stop and 1 or 0
    if st.take ~= nil then
        if st.take then
            ram_u32(mb + 0x30)[0] = 1
            ram_u32(mb + 0x34)[0] = PLAN.take_fn
            ram_u32(mb + 0x38)[0] = st.take.dst
            ram_u32(mb + 0x3C)[0] = st.take.words
            ram_u32(mb + 0x50)[0] = st.take.words2 or 0
            ram_u32(mb + 0x40)[0] = st.take.advance and 1 or 0
            ram_u32(mb + 0x80)[0] = st.take.dst                    -- the buffer the destination wraps in:
            ram_u32(mb + 0x84)[0] = st.take.end_ or (st.take.dst + 0x10000)    -- [dst, end_)
        else
            ram_u32(mb + 0x30)[0] = 0
        end
        S.take_n = 0
    end
    local cc = st.cbctl
    if cc then
        ram_u32(mb + 0x54)[0] = cc.mask
        ram_u32(mb + 0x58)[0] = cc.fn
        ram_u32(mb + 0x5C)[0] = cc.cmd
        ram_u32(mb + 0x60)[0] = cc.param or 0
        ram_u32(mb + 0x64)[0] = cc.result or 0
        ram_u32(mb + 0x68)[0] = cc.skip or 0
        ram_u32(mb + 0x74)[0] = cc.presync and 1 or 0
        ram_u32(mb + 0x78)[0] = PLAN.cdsync
    else
        ram_u32(mb + 0x54)[0] = 0
    end
    ram_u32(mb + 0x6C)[0] = 0
    if st.window ~= nil then S.window = st.window or nil end
    if st.hdr ~= nil then S.hdr = st.hdr end
    local a = {}
    for i = 1, 4 do a[i] = hex32((st.args or {})[i] or 0) end
    emit(string.format("step %s fn=%s args=%s repeat=%d gap=%d delay=%d", st.tag, hex32(st.fn), table.concat(a, ","), st.repeat_n or 1, st.gap or 0, st.delay or 0))
    S.calls, S.rets, S.st0, S.cc_n, S.cc_rets = 0, 0, 0, 0, 0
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
    flush_pending()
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
end

local function on_idle()
    local st = PLAN.steps[S.step]
    if not S.in_step or not st then return end
    flush_pending()
    for _, l in ipairs(st.look or {}) do
        emit(string.format("mem %s %s %s", l.tag, hex32(l.addr), hexdump(l.addr, l.len)))
    end
    local made = ram_u32(PLAN.mailbox + 0x4C)[0]
    local cc_made = ram_u32(PLAN.mailbox + 0x70)[0]
    emit(string.format("st0 %d", S.st0))
    emit(string.format("idle t=%d", PCSX.getCPUCycles()))
    S.in_step = false
    ram_u32(PLAN.mailbox + 0x54)[0] = 0    -- a callback call that was never made does not leak into the next step
    if made ~= S.calls then
        return finish(false, string.format("FAIL case %s step %s: the stub made %d calls, the probe saw %d", st.case, st.tag, made, S.calls))
    end
    if S.rets ~= S.calls then
        return finish(false, string.format("FAIL case %s step %s: %d calls but %d returns seen", st.case, st.tag, S.calls, S.rets))
    end
    if (S.cc_rets or 0) ~= S.cc_n then
        return finish(false, string.format("FAIL case %s step %s: %d callback calls but %d returns seen", st.case, st.tag, S.cc_n, S.cc_rets or 0))
    end
    S.cc_total = (S.cc_total or 0) + S.cc_n
    if cc_made ~= S.cc_total then
        return finish(false, string.format("FAIL case %s step %s: the stub counted %d callback calls, the probe %d", st.case, st.tag, cc_made, S.cc_total))
    end
end

local function on_finished()
    if S.step - 1 ~= #PLAN.steps then
        return finish(false, string.format("FAIL finished after %d of %d steps", S.step - 1, #PLAN.steps))
    end
    finish(true, string.format("PASS steps=%d", #PLAN.steps))
end

local function keep(h) S.handles[#S.handles + 1] = h end
keep(PCSX.addBreakpoint(PLAN.hook, "Exec", 4, "libcd hook", guarded(on_hook)))
keep(PCSX.addBreakpoint(PLAN.sync_point, "Exec", 4, "libcd sync", guarded(on_sync)))
keep(PCSX.addBreakpoint(PLAN.call_point, "Exec", 4, "libcd call", guarded(on_call)))
keep(PCSX.addBreakpoint(PLAN.ret_point, "Exec", 4, "libcd ret", guarded(on_ret)))
keep(PCSX.addBreakpoint(PLAN.idle_point, "Exec", 4, "libcd idle", guarded(on_idle)))
keep(PCSX.addBreakpoint(PLAN.finished_spin, "Exec", 4, "libcd finished", guarded(on_finished)))
keep(PCSX.addBreakpoint(PLAN.cb_sync, "Exec", 4, "libcd cbsync", guarded(function() on_cb("cbsync") end)))
keep(PCSX.addBreakpoint(PLAN.cb_ready, "Exec", 4, "libcd cbready", guarded(function() on_cb("cbready") end)))
keep(PCSX.addBreakpoint(PLAN.take_done, "Exec", 4, "libcd take", guarded(on_take_done)))
keep(PCSX.addBreakpoint(PLAN.cb_sync_exit, "Exec", 4, "libcd cbsync end", guarded(function() on_cb_end("sync") end)))
keep(PCSX.addBreakpoint(PLAN.cb_ready_exit, "Exec", 4, "libcd cbready end", guarded(function() on_cb_end("ready") end)))
keep(PCSX.addBreakpoint(PLAN.cc_sync, "Exec", 4, "libcd callback sync", guarded(on_cc_sync)))
keep(PCSX.addBreakpoint(PLAN.cc_call, "Exec", 4, "libcd callback call", guarded(on_cc_call)))
keep(PCSX.addBreakpoint(PLAN.cc_ret, "Exec", 4, "libcd callback return", guarded(on_cc_ret)))
for off = 0, 3 do
    keep(PCSX.addBreakpoint(0x1F801800 + off, "Write", 1, "libcd port write", guarded(function() on_port_write(off) end)))
    keep(PCSX.addBreakpoint(0x1F801800 + off, "Read", 1, "libcd port read", guarded(function() on_port_read(off) end)))
end
write_result("RUNNING")
