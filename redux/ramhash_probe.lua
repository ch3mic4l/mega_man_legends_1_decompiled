-- redux/ramhash_probe.lua
-- Passive RAM-hash probe inside PCSX-Redux for the boot-rung comparison with the PC build (docs/pc-port/boot-rung-ram-comparison.md, "Boot-rung RAM
-- comparison"; tools/pc/redux_ramhash.py runs it). It does not drive the game: redux/boot_smoke.lua does (title -> New Game menu ->
-- first stage -> N live frames) and loads this file at its end when MML_SMOKE_PROBE names it. It writes nothing to RAM.
--
-- Checkpoints (both sides use the same logical events, numbered from the program's start):
--   0   kind=main        the first entry of `main` (Game_run_frame_loop, the first game function; MML_RAMHASH_SYMS Main_entry) while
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
-- Word masks: when MML_RAMHASH_MASK names a file (tools/pc/ramhash_mask.py's, the one `pc_game --rammask` reads), every checkpoint's
-- hashes are made over a scratch copy of the RAM in which the listed words are ANDed with their `keep` bits (redux/ramhash_fnv.lua,
-- apply_mask); the RAM itself is never written. The log then has `mask sha1=<40 hex> runs=N words=W` after the hash line (`mask none`
-- without a file) and `masked=<words> viol=<guard violations>` on every cp line: for a guarded run (loader-leftover) a masked bit must
-- still be what it was at checkpoint 0 (the unmasked copy kept from there); a violation is the comparer's difference.
--
-- Ownership of the guarded words (loader-leftover; docs/pc-port/word-masks.md, "Word masks"): a guarded word is masked only while it still holds
-- what was there at checkpoint 0. From checkpoint 0 on the probe watches the guarded ranges with Write breakpoints (CPU stores and DMA both
-- reach them: boot_smoke runs Redux with the debugger on, which routes DMA writes through the breakpoint check), merged into as few ranges
-- as the mask's guarded runs allow, and marks every word written (the access's own address and width, normalised to RAM) in a bitmap. At
-- each checkpoint the guarded words a load has written so far -- a byte written that overlaps the bits the run masks; a load that wrote
-- only the kept half of a word (the MDT chunk's two last bytes) leaves the masked half leftover -- are owned: apply_mask leaves them as
-- they are (compared, not masked) and the log gets, after the cp line, `own n=<k> words=<W> hits=<H> ctl=<C>/<D> dctl=<C>/<D> runs=<0x<addr>:<nwords>,...|-> writers=<...>` (ctl, dctl: the two control watches below, each with its hits and how many of them were DMA): the
-- cumulative owned words, the handler's calls so far, the runs (sorted, merged), and the writers since the previous checkpoint
-- (`<pc>/<cpu|dma>:<words>`, PC as the debugger reports it when the breakpoint fires: the instruction after the store, and addresses only).
-- Redux's run owns the record; tools/pc/redux_ramhash.py turns it into `ramowned.txt` for the PC (pc_game --ramowned). The breakpoints are
-- disabled once the last checkpoint is taken.
--
-- Environment: MML_RAMHASH_LOG (the log), MML_RAMHASH_LINES (optional), MML_RAMHASH_MASK (optional), MML_RAMHASH_SYMS (a Lua chunk returning { Game_stage, Main_gp, Main_entry,
-- Cd_request_finish }, written by the runner from the ELF), MML_RAMHASH_FNV (redux/ramhash_fnv.lua), MML_RAMHASH_MAX,
-- MML_RAMHASH_MARGIN.
--
-- Output lines (rewritten every 300 vsyncs and at the end, so a run stopped from outside leaves its last state):
--   ramhash 1
--   hash fnv1a32-words page=4096 pages=512
--   mask none | mask sha1=<40 hex> runs=<N> words=<W>
--   cp n=<k> kind=<main|cd_finish> frame=<f> state=<STATE> window=0x<word> stage=<Game_stage> masked=<M> viol=<V> owned=<O> pages=<512 hashes, 8 hex digits, comma separated>
--   own n=<k> words=<W> hits=<H> ctl=<hits>/<DMA> dctl=<hits>/<DMA> runs=<runs|-> writers=<list|->   (with a mask that has guarded runs; one per cp line)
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
local MASK_PATH = os.getenv("MML_RAMHASH_MASK")
if MASK_PATH == "" then MASK_PATH = nil end
local MAX = tonumber(os.getenv("MML_RAMHASH_MAX") or "0") or 0
local MARGIN = tonumber(os.getenv("MML_RAMHASH_MARGIN") or "1") or 1
local GAME_STAGE = assert(SYMS.Game_stage, "MML_RAMHASH_SYMS has no Game_stage")
local MAIN_GP = assert(SYMS.Main_gp, "MML_RAMHASH_SYMS has no Main_gp")
local MAIN_ENTRY = assert(SYMS.Main_entry, "MML_RAMHASH_SYMS has no Main_entry")
local CD_FINISH = assert(SYMS.Cd_request_finish, "MML_RAMHASH_SYMS has no Cd_request_finish")

local WINDOW_ADDR, TITLE_WORD = 0x80100000, 0x14
local PAGES = 512
local DUMP_EVERY = 300

MML_RAMHASH = { handles = {}, own_handles = {}, writers = {}, nwriters = 0, hits = 0, vsync = nil, cps = {}, nfinish = 0, got_main = false, title_n = nil, errors = {}, nerrors = 0, final = false }
local P = MML_RAMHASH

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local mem32 = ffi.cast("uint32_t*", mem)
local R = PCSX.getRegisters()

local MASK, SCRATCH, BASE = nil, nil, nil
local OWN, GUARDB, GUARD_RANGES = nil, nil, {}   -- OWN: one byte per RAM word, bit j = byte j written since checkpoint 0; GUARDB: the bytes
                                                    -- of a guarded word that its run masks (0 = not a guarded word)
if MASK_PATH then
    local mf, why = io.open(MASK_PATH, "r")
    assert(mf, "cannot open the mask file: " .. tostring(why))
    local text = mf:read("*a")
    mf:close()
    local parsed, msg = FNV.parse_mask(text)
    assert(parsed, "bad mask file: " .. tostring(msg))
    MASK = parsed
    SCRATCH = ffi.new("uint32_t[?]", FNV.RAM_WORDS)
    BASE = ffi.new("uint32_t[?]", FNV.RAM_WORDS)
    local g = {}
    for _, r in ipairs(MASK.runs) do
        if r.guard then g[#g + 1] = { r.addr, r.addr + 4 * r.nwords } end
    end
    table.sort(g, function(a, b) return a[1] < b[1] end)
    for _, r in ipairs(g) do
        local last = GUARD_RANGES[#GUARD_RANGES]
        if last and r[1] <= last[2] then
            if r[2] > last[2] then last[2] = r[2] end
        else
            GUARD_RANGES[#GUARD_RANGES + 1] = { r[1], r[2] }
        end
    end
    if #GUARD_RANGES > 0 then
        OWN = ffi.new("uint8_t[?]", FNV.RAM_WORDS)
        GUARDB = ffi.new("uint8_t[?]", FNV.RAM_WORDS)
        for _, r in ipairs(MASK.runs) do
            if r.guard then
                for i = (r.addr - 0x80000000) / 4, (r.addr - 0x80000000) / 4 + r.nwords - 1 do GUARDB[i] = r.dropbytes end
            end
        end
    end
end

local function note_error(text)
    P.nerrors = P.nerrors + 1
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
end

local function done()
    if MAX > 0 then return #P.cps >= MAX + 1 end
    return P.title_n ~= nil and P.nfinish >= P.title_n + MARGIN
end

-- The ownership record at this moment: the owned words inside the guarded ranges as merged runs, their count, the handler's calls and
-- the writers (pc/kind -> words) since the last record.
local function own_record()
    local runs, total, cur_a, cur_n = {}, 0, nil, 0
    for _, r in ipairs(GUARD_RANGES) do
        for i = (r[1] - 0x80000000) / 4, (r[2] - 0x80000000) / 4 - 1 do
            if bit.band(OWN[i], GUARDB[i]) ~= 0 then
                total = total + 1
                if cur_a and cur_a + cur_n == i then
                    cur_n = cur_n + 1
                else
                    if cur_a then runs[#runs + 1] = { 0x80000000 + 4 * cur_a, cur_n } end
                    cur_a, cur_n = i, 1
                end
            end
        end
    end
    if cur_a then runs[#runs + 1] = { 0x80000000 + 4 * cur_a, cur_n } end
    local list = {}
    for k, w in pairs(P.writers) do list[#list + 1] = { k, w } end
    table.sort(list, function(a, b) if a[2] ~= b[2] then return a[2] > b[2] end return a[1] < b[1] end)
    P.writers, P.nwriters = {}, 0
    return { runs = runs, words = total, hits = P.hits, writers = list, ctl = P.ctl[1], ctl_dma = P.ctl[2], dctl = P.dctl[1], dctl_dma = P.dctl[2] }
end

local function snapshot(kind)
    local win = mem32[bit.band(WINDOW_ADDR, 0x1FFFFF) / 4]
    local gs = mem[bit.band(GAME_STAGE, 0x1FFFFF)]
    if gs >= 128 then gs = gs - 256 end
    local src, masked, viol, owned = mem32, 0, 0, 0
    if MASK then
        if #P.cps == 0 then                                                     -- the guard's reference: the unmasked RAM at checkpoint 0
            ffi.copy(BASE, mem32, 4 * FNV.RAM_WORDS)
            for _, h in ipairs(P.own_handles) do h:enable() end                 -- ownership is counted from here
        end
        masked, viol, owned = FNV.apply_mask(mem32, SCRATCH, MASK.runs, win, BASE, OWN)
        src = SCRATCH
    end
    local own = OWN and own_record() or nil
    local cp = { n = #P.cps, kind = kind, frame = SMOKE.frame, state = SMOKE.state, window = win, stage = gs,
                 masked = masked, viol = viol, owned = owned, own = own,
                 pages = FNV.page_hashes(src, 0, PAGES), lines = LINES_PATH and FNV.line_hashes(src, 0, PAGES) or nil }
    P.cps[#P.cps + 1] = cp
    return cp
end

local function disable_own_if_done()      -- no checkpoint follows: the write watch has nothing left to say
    if done() then for _, h in ipairs(P.own_handles) do h:disable() end end
end

local function on_main()
    if R.GPR.n.gp ~= MAIN_GP or P.got_main or done() then return end
    P.got_main = true
    snapshot("main")
    disable_own_if_done()
end

local function on_finish_request()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main or done() then return end
    P.nfinish = P.nfinish + 1
    local cp = snapshot("cd_finish")
    if cp.window == TITLE_WORD and not P.title_n then P.title_n = P.nfinish end
    disable_own_if_done()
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

-- The write watch over the guarded ranges, created disabled and enabled at checkpoint 0. The handler is told the access's own address and
-- width (a CPU store, or a DMA transfer's start and byte length): every RAM word it touches is marked owned. The tree finds any overlap
-- with the range, so one breakpoint covers a whole range.
local MAX_WRITERS = 4096
local function on_write(address, width, cause)
    local a = bit.band(address, 0x1FFFFF)
    local first = math.floor(a / 4)
    local last = math.min(math.floor((a + width - 1) / 4), FNV.RAM_WORDS - 1)
    for i = first, last do
        local lo, hi = math.max(a, 4 * i) - 4 * i, math.min(a + width - 1, 4 * i + 3) - 4 * i      -- the bytes of word i the access covers
        local bits = 0
        for j = lo, hi do bits = bits + 2 ^ j end
        OWN[i] = bit.bor(OWN[i], bits)
    end
    P.hits = P.hits + 1
    local key = string.format("0x%08x/%s", R.pc, cause:find("DMA", 1, true) and "dma" or "cpu")
    if P.writers[key] or P.nwriters < MAX_WRITERS then
        if not P.writers[key] then P.nwriters = P.nwriters + 1 end
        P.writers[key] = (P.writers[key] or 0) + (last - first + 1)
    end
end

-- Two controls (the write watch must not be silently blind):
--   ctl   the first 256 bytes of the overlay window, which only a load writes (here CPU stores of libcd's sector copy): must have fired by
--         the checkpoint at which the title overlay is in (window word 0x14);
--   dctl  the two small-OT display states (0x800C0C48-0x800C0DD7, docs/pc-ordering.md "Game ordering tables"): the frame loop clears the small
--         OT with ClearOTagR, a DMA channel 6 transfer, so a hit whose cause is DMA proves DMA writes reach the breakpoints.
-- Each log line carries `<hits>/<of them DMA>`; tools/pc/redux_ramhash.py requires both.
P.ctl, P.dctl = { 0, 0 }, { 0, 0 }
local function control(addr, bytes, counter, label)
    if not OWN then return end
    local ok, h = pcall(PCSX.addBreakpoint, addr, "Write", bytes, "ramhash-control", function(address, width, cause)
        counter[1] = counter[1] + 1
        if cause:find("DMA", 1, true) then counter[2] = counter[2] + 1 end
        return true
    end)
    if ok and h then
        h:disable()
        P.own_handles[#P.own_handles + 1] = h
    else
        note_error(label .. " control watch not set: " .. tostring(h))
    end
end
control(0x80100000, 0x100, P.ctl, "window")
control(0x800C0C48, 0x190, P.dctl, "small-OT")

for _, r in ipairs(GUARD_RANGES) do
    local ok, h = pcall(PCSX.addBreakpoint, r[1], "Write", r[2] - r[1], "ramhash-own", function(address, width, cause)
        local pok, err = pcall(on_write, address, width, cause)
        if not pok then note_error(tostring(err)) end
        return true
    end)
    if ok and h then
        h:disable()
        P.own_handles[#P.own_handles + 1] = h
    else
        note_error(string.format("write watch 0x%08x not set: %s", r[1], tostring(h)))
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
        if MASK then
            f:write(string.format("mask sha1=%s runs=%d words=%d\n", MASK.sha1, MASK.nruns, MASK.nwords))
        else
            f:write("mask none\n")
        end
        for _, cp in ipairs(P.cps) do
            local hs = {}
            for i, h in ipairs(cp.pages) do hs[i] = string.format("%08x", h) end
            f:write(string.format("cp n=%d kind=%s frame=%d state=%s window=0x%08x stage=%d masked=%d viol=%d owned=%d pages=%s\n", cp.n,
                                  cp.kind, cp.frame, cp.state, cp.window, cp.stage, cp.masked, cp.viol, cp.owned, table.concat(hs, ",")))
            if cp.own then
                local runs, ws = {}, {}
                for i, r in ipairs(cp.own.runs) do runs[i] = string.format("0x%08x:%d", r[1], r[2]) end
                for i, w in ipairs(cp.own.writers) do ws[i] = string.format("%s:%d", w[1], w[2]) end
                for i = #ws, 65, -1 do ws[i] = nil end        -- the 64 largest writers
                f:write(string.format("own n=%d words=%d hits=%d ctl=%d/%d dctl=%d/%d runs=%s writers=%s\n", cp.n, cp.own.words,
                                      cp.own.hits, cp.own.ctl, cp.own.ctl_dma, cp.own.dctl, cp.own.dctl_dma, #runs > 0 and table.concat(runs, ",") or "-", #ws > 0 and table.concat(ws, ",") or "-"))
            end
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

print(string.format("ramhash_probe: %d breakpoints set, %d write watches, max=%d margin=%d", #P.handles, #P.own_handles, MAX, MARGIN))
