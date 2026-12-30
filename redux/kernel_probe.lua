-- redux/kernel_probe.lua
-- Passive probe of the BIOS kernel calls the game makes on its way to the title, the New Game menu and the first stage inside
-- PCSX-Redux (docs/pc-port/kernel-and-events.md, "Kernel and events"; tools/pc/redux_kernel.py runs it). It does not drive the game:
-- redux/boot_smoke.lua does (title -> New Game menu -> first stage -> N live frames) and loads this file at its end when
-- MML_SMOKE_PROBE names it. It records facts only (addresses, arguments, return values, register values, counts; never other memory
-- contents) in the file named by MML_KERNEL_LOG, appended as the run goes and flushed every vsync, so a run stopped from outside
-- leaves what it saw (without the `end` line, which the runner treats as an incomplete run). It writes nothing to the guest, except
-- under MML_KERNEL_POISON (below).
--
-- MML_KERNEL_SYMS is a Lua chunk written by the runner from the ELF and objdump:
--   { Game_stage = addr, Main_gp = value, Main_lo = addr, Main_hi = addr (main's text, hi exclusive),
--     Funcs = { Name = addr, ... },                       the kernel-call functions watched (entry breakpoints)
--     Sites = { { addr = <return address>, fn = Name }, ... },   one per `jal` to a watched function in main.elf, addr = jal + 8
--     Lib = { { lo, hi }, ... },                          main.elf's library text (sorted, merged, hi exclusive): not game code
--     Noreturn = { Name, ... },                           watched functions that never return to their caller
--     Init_geom = Name, Main_fn = Name (the `__main` stub) }
-- MML_KERNEL_FNV is redux/ramhash_fnv.lua (the page hash of the RAM comparison).
-- MML_KERNEL_POISON=1 (opt-in, tools/pc/redux_kernel.py --poison-geom) makes the probe active at one place: at InitGeom's entry it
-- first logs the registers it found (`geom-natural`), then writes POISON_VALUES into the control registers 24..30 (OFX, OFY, H, DQA,
-- DQB, ZSF3, ZSF4: what the HLE's InitGeom writes) and logs the registers again (`geom-before`), so the call starts from a state
-- no earlier library call can have left at the library's own values. The header line then says `poison=1`. The default run writes
-- nothing to the guest.
--
-- What it logs (a phase is `<smoke state>/win=0x<word at 0x80100000>/gs=<Game_stage>`; only while gp is ROCK_NEO's: LOGO.EXE has
-- its own gp and its own library; `th` is the index of the running thread: the TCB the PCB's first word names, minus the TCB
-- table's base (the word at KUSEG 0x110), over 0xC0):
--   kernel 1 poison=<0|1>
--   call <seq> <phase> th=<n> <fn> a0=<hex> a1=<hex> a2=<hex> a3=<hex> ra=<hex> from=<game|lib|ovl> watch=<0|1>
--                                            at every entry (from: where ra lies: library text, the rest of main's text, or outside
--                                            main, i.e. an overlay; watch=1 when a return is expected: ra is in main's text, where
--                                            every `jal` has its return-site breakpoint, and the function comes back)
--   ret <seq> th=<n> v0=<hex>                at the return address of a watched call (matched to the pending call of that thread by ra)
--   clear <seq> th=<n> n=<count>             at an OpenTh's return: the calls still pending on the thread slot it took are abandoned
--                                            (a closed thread never resumes: the restart pattern leaves a ChangeTh behind)
--   cp2c <label> seq=<n> sr=<hex> r0=<hex> ... r31=<hex>   the 32 GTE control registers (and CP0 Status) at `main` (the entry of
--                                            `__main`, before any ROCK_NEO code ran), `geom-natural` (poison mode only: what InitGeom's
--                                            entry found), `geom-before` (the entry of InitGeom, after the poison if any) and
--                                            `geom-after` (its return site); seq is the InitGeom call's number, 0 at `main`
--   main entry|ret instr=<n> stores=<n> pcs=<n> ...   `__main`: the instructions executed from its entry on (the entry instruction
--                                            included), the stores made to RAM and the distinct program counters seen up to its
--                                            return (the instruction at the return address is not counted: it has not run),
--                                            then `main pages differ=<n> [<page>,...]` (the 4 KiB pages of the 2 MiB whose hash
--                                            changed between the two) and `main pc <hex> n=<count>` per distinct pc
--   main control stores=<n> pages=<n>        the control: the same stores count and page hash from `__main`'s return to the next watched
--                                            call (both must be above 0: the code after `__main` stores)
--   phase <phase> frames=<n>                 vsyncs seen in the phase
--   error <k> <text>                         a handler error or a failed log write (at most 5 texts)
--   end errors=<n> calls=<n> rets=<n> cleared=<n> pending=<n> unwatched=<n>   last line, written only by the final dump
--                                            (boot_smoke.lua's finish() calls MML_SMOKE.on_finish before it quits)
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in the global MML_KERNEL; every handler
-- runs under pcall; every breakpoint handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_KERNEL_LOG"), "MML_KERNEL_LOG not set")
local SYMS = assert(dofile(assert(os.getenv("MML_KERNEL_SYMS"), "MML_KERNEL_SYMS not set")), "MML_KERNEL_SYMS returned nothing")
local FNV = assert(dofile(assert(os.getenv("MML_KERNEL_FNV"), "MML_KERNEL_FNV not set")), "MML_KERNEL_FNV returned nothing")
local POISON = os.getenv("MML_KERNEL_POISON") == "1"      -- opt-in: write garbage into the seven registers InitGeom sets (see below)
local SMOKE = assert(MML_SMOKE, "kernel_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")

MML_KERNEL = { handles = {}, errors = {}, nerrors = 0, seq = 0, rets = 0, cleared = 0, unwatched = 0, pending = {},
               frames = {}, frame_order = {}, main_done = false }
local P = MML_KERNEL

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local words = ffi.cast("uint32_t*", mem)
local R = PCSX.getRegisters()
local RAM_MASK = 0x1FFFFF
local MAIN_GP = assert(SYMS.Main_gp, "MML_KERNEL_SYMS has no Main_gp")
local GAME_STAGE = assert(SYMS.Game_stage, "MML_KERNEL_SYMS has no Game_stage")
local LIB = assert(SYMS.Lib, "MML_KERNEL_SYMS has no Lib")
local MAIN_LO, MAIN_HI = assert(SYMS.Main_lo), assert(SYMS.Main_hi)
local PCB_PTR, TCB_PTR, TCB_SIZE = 0x108, 0x110, 0xC0       -- the kernel's own words (docs/pc-port/kernel-and-events.md, "Kernel and events")
local PENDING_CAP = 64
local POISON_VALUES = {}      -- 0x5A5A0000 + register number: no value InitGeom could leave by accident
for i = 24, 30 do POISON_VALUES[i] = 0x5A5A0000 + i end
local NORETURN = {}
for _, n in ipairs(SYMS.Noreturn or {}) do NORETURN[n] = true end
local OPENTH = "OpenTh"

local function u32(a) return words[bit.rshift(bit.band(a, RAM_MASK), 2)] end
local function hex(v) return string.format("0x%08x", v) end

local f, f_why = io.open(LOG_PATH, "w")
assert(f, "cannot open the log: " .. tostring(f_why))

local function note_error(what)
    P.nerrors = P.nerrors + 1
    local text = tostring(what):gsub("[^%w%.:=/_ %-%(%)]", "?"):sub(1, 120)
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
    print("kernel_probe: " .. text)
end

local function w(...)
    local ok, why = f:write(string.format(...))
    if not ok then note_error("cannot write the log: " .. tostring(why)) end
end

local function in_lib(a)
    a = bit.band(a, 0x1FFFFFFF) + 0x80000000      -- KSEG0 form
    local lo, hi = 1, #LIB
    while lo <= hi do
        local mid = math.floor((lo + hi) / 2)
        local r = LIB[mid]
        if a < r[1] then hi = mid - 1 elseif a >= r[2] then lo = mid + 1 else return true end
    end
    return false
end

local function side(ra)
    local a = bit.band(ra, 0x1FFFFFFF) + 0x80000000
    if a < MAIN_LO or a >= MAIN_HI then return "ovl" end
    return in_lib(a) and "lib" or "game"
end

local function phase_key()
    local win = u32(0x80100000)
    local gs = mem[bit.band(GAME_STAGE, RAM_MASK)]    -- a signed byte
    if gs >= 128 then gs = gs - 256 end
    return string.format("%s/win=0x%x/gs=%d", SMOKE.state, win, gs)
end

-- the running thread's index: PCB (word at 0x108) -> its first word is the running TCB; the TCB table's base is the word at 0x110
local function thread_index()
    local pcb, base = u32(PCB_PTR), u32(TCB_PTR)
    if pcb == 0 or base == 0 then return -1 end
    local cur = u32(pcb)
    local d = bit.band(cur, 0x1FFFFFFF) - bit.band(base, 0x1FFFFFFF)
    if d < 0 or d % TCB_SIZE ~= 0 or d / TCB_SIZE > 15 then return -1 end
    return math.floor(d / TCB_SIZE)
end

local function guarded(fn)
    return function(...)
        local ok, err = pcall(fn, ...)
        if not ok then note_error("handler error: " .. tostring(err)) end
        return true
    end
end

-- --- the GTE control registers ---------------------------------------------------------------------------------------------
local function log_cp2c(label, seq)
    local c = R.CP2C.r
    local parts = {}
    for i = 0, 31 do parts[#parts + 1] = string.format("r%d=0x%08x", i, c[i]) end
    w("cp2c %s seq=%d sr=0x%08x %s\n", label, seq, R.CP0.r[12], table.concat(parts, " "))
end

-- --- `__main` --------------------------------------------------------------------------------------------------------------
local MAIN = { active = false, instr = 0, stores = 0, pcs = {}, pc_order = {}, hashes = nil, ret_bp = nil, ra = nil }

local function ram_hashes()
    return FNV.page_hashes(words, 0, 512)
end

local function main_entry()
    if MAIN.active or P.main_done then return end
    MAIN.active, MAIN.ra = true, R.GPR.n.ra
    log_cp2c("main", 0)
    MAIN.hashes = ram_hashes()
    MAIN.instr = 1                                -- the entry instruction, which the breakpoint stopped at and has not run yet
    MAIN.pcs[R.pc], MAIN.pc_order[1] = 1, R.pc
    w("main entry ra=%s\n", hex(MAIN.ra))
    f:flush()
    -- the return site and, until it is reached, the range breakpoints: every instruction run from main's text (`jr ra` and its
    -- delay slot, if `__main` is what it looks like) and every store to RAM; the entry instruction itself has already run
    MAIN.ret_bp = PCSX.addBreakpoint(MAIN.ra, "Exec", 4, "kernel __main return", guarded(function() P.main_return() end))
    MAIN.exec_bp = PCSX.addBreakpoint(MAIN_LO, "Exec", MAIN_HI - MAIN_LO, "kernel __main instructions", guarded(function()
        local pc = R.pc
        if not MAIN.active or pc == MAIN.ra then return end
        MAIN.instr = MAIN.instr + 1
        if not MAIN.pcs[pc] then
            MAIN.pcs[pc] = 0
            MAIN.pc_order[#MAIN.pc_order + 1] = pc
        end
        MAIN.pcs[pc] = MAIN.pcs[pc] + 1
    end))
    MAIN.write_bp = PCSX.addBreakpoint(0x80000000, "Write", 0x200000, "kernel __main stores", guarded(function()
        if MAIN.active then MAIN.stores = MAIN.stores + 1 end
    end))
end

function P.main_return()
    if not MAIN.active then return end
    MAIN.active = false
    P.main_done = true
    for _, k in ipairs({ "ret_bp", "exec_bp", "write_bp" }) do
        if MAIN[k] then
            MAIN[k]:remove()
            MAIN[k] = nil
        end
    end
    local now = ram_hashes()
    local differ = {}
    for i = 1, 512 do
        if now[i] ~= MAIN.hashes[i] then differ[#differ + 1] = i - 1 end
    end
    -- the control: the same Write breakpoint and the same hash, from here to the next watched call (the code after `__main` in
    -- `main` makes stores for sure): a count of 0 there would mean the measurement cannot see stores
    MAIN.control = { stores = 0, hashes = now }
    MAIN.control_bp = PCSX.addBreakpoint(0x80000000, "Write", 0x200000, "kernel __main control", guarded(function()
        if MAIN.control then MAIN.control.stores = MAIN.control.stores + 1 end
    end))
    w("main ret instr=%d stores=%d pcs=%d\n", MAIN.instr, MAIN.stores, #MAIN.pc_order)
    w("main pages differ=%d%s\n", #differ, #differ > 0 and (" " .. table.concat(differ, ",", 1, math.min(#differ, 16))) or "")
    for _, pc in ipairs(MAIN.pc_order) do w("main pc %s n=%d\n", hex(pc), MAIN.pcs[pc]) end
end

local function control_done()
    local c = MAIN.control
    if not c then return end
    MAIN.control = nil
    MAIN.control_bp:remove()
    MAIN.control_bp = nil
    local now, differ = ram_hashes(), 0
    for i = 1, 512 do
        if now[i] ~= c.hashes[i] then differ = differ + 1 end
    end
    w("main control stores=%d pages=%d\n", c.stores, differ)
end

-- --- entries and returns -------------------------------------------------------------------------------------------------
local function on_entry(name)
    if R.GPR.n.gp ~= MAIN_GP then return end
    local ra = R.GPR.n.ra
    if name == SYMS.Main_fn then
        main_entry()
        return
    end
    control_done()
    P.seq = P.seq + 1
    local seq, th, from = P.seq, thread_index(), side(ra)
    -- a call whose return is not expected: from an overlay (no return site is watched there), or one that does not come back to its
    -- caller (ReturnFromException ends the exception handler: SYMS.Noreturn)
    local watch = (from ~= "ovl" and not NORETURN[name]) and 1 or 0
    w("call %d %s th=%d %s a0=%s a1=%s a2=%s a3=%s ra=%s from=%s watch=%d\n", seq, phase_key(), th, name, hex(R.GPR.n.a0),
      hex(R.GPR.n.a1), hex(R.GPR.n.a2), hex(R.GPR.n.a3), hex(ra), from, watch)
    if name == SYMS.Init_geom then
        if POISON then
            log_cp2c("geom-natural", seq)
            for i = 24, 30 do R.CP2C.r[i] = POISON_VALUES[i] end
        end
        log_cp2c("geom-before", seq)
    end
    if watch == 0 then
        P.unwatched = P.unwatched + 1
        return
    end
    local stack = P.pending[th]
    if not stack then
        stack = {}
        P.pending[th] = stack
    end
    stack[#stack + 1] = { seq = seq, ra = ra, name = name }
    if #stack > PENDING_CAP then
        local dropped = table.remove(stack, 1)
        note_error(string.format("pending calls on thread %d exceed %d: the return of call %d (%s) was never seen", th, PENDING_CAP,
                                 dropped.seq, dropped.name))
    end
end

local function on_return(address)
    if R.GPR.n.gp ~= MAIN_GP then return end
    local th = thread_index()
    local stack = P.pending[th]
    if not stack then return end
    for i = #stack, 1, -1 do
        local e = stack[i]
        if e.ra == address then
            table.remove(stack, i)
            P.rets = P.rets + 1
            w("ret %d th=%d v0=%s\n", e.seq, th, hex(R.GPR.n.v0))
            if e.name == SYMS.Init_geom then log_cp2c("geom-after", e.seq) end
            if e.name == OPENTH then
                -- the thread slot OpenTh took (the handle's low bits) is not the caller's: whatever is still pending there belongs to
                -- the thread that was closed, which never resumes
                local slot = bit.band(R.GPR.n.v0, 0xFFFF)
                local old = P.pending[slot]
                local n = old and #old or 0
                if n > 0 then
                    P.pending[slot] = {}
                    P.cleared = P.cleared + n
                end
                w("clear %d th=%d n=%d\n", e.seq, slot, n)
            end
            return
        end
    end
end

for name, addr in pairs(SYMS.Funcs) do
    P.handles[#P.handles + 1] = PCSX.addBreakpoint(addr, "Exec", 4, "kernel " .. name, guarded(function() on_entry(name) end))
end
local sites = {}
for _, s in ipairs(SYMS.Sites) do sites[s.addr] = true end
for addr in pairs(sites) do
    P.handles[#P.handles + 1] = PCSX.addBreakpoint(addr, "Exec", 4, "kernel return", guarded(function() on_return(addr) end))
end

P.handles[#P.handles + 1] = PCSX.Events.createEventListener("GPU::Vsync", guarded(function()
    if P.finished then return end
    local k = phase_key()
    if not P.frames[k] then
        P.frames[k] = 0
        P.frame_order[#P.frame_order + 1] = k
    end
    P.frames[k] = P.frames[k] + 1
    f:flush()
end))

-- boot_smoke.lua's finish() calls this just before PCSX.quit (PASS or FAIL): the one place the final, marked dump is written.
SMOKE.on_finish = function()
    P.finished = true
    local ok, err = pcall(function()
        for _, k in ipairs(P.frame_order) do w("phase %s frames=%d\n", k, P.frames[k]) end
        for i, text in ipairs(P.errors) do w("error %d %s\n", i, text) end
        local pending = 0
        for _, stack in pairs(P.pending) do pending = pending + #stack end
        w("end errors=%d calls=%d rets=%d cleared=%d pending=%d unwatched=%d\n", P.nerrors, P.seq, P.rets, P.cleared, pending,
          P.unwatched)
        local c1, why = f:close()
        if not c1 then error("cannot close the log: " .. tostring(why), 0) end
    end)
    if not ok then print("kernel_probe: final dump failed: " .. tostring(err)) end
end

w("kernel 1 poison=%d\n", POISON and 1 or 0)
f:flush()
print("kernel_probe: started, log " .. LOG_PATH)
