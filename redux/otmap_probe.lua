-- redux/otmap_probe.lua
-- Passive probe of the game's ordering tables and primitive buffers inside PCSX-Redux (docs/pc-ordering.md, "Game ordering
-- tables and primitive buffers"; tools/pc/redux_otmap.py runs it). It does not drive the game: redux/boot_smoke.lua does
-- (title -> New Game menu -> first stage -> N live frames) and loads this file at its end when MML_SMOKE_PROBE names it.
-- It records facts only (addresses, sizes, counts, never memory contents) in the file named by MML_OTMAP_LOG, rewritten after
-- every vsync in which a frame was drawn, so a run stopped from outside leaves its last state behind.
--
-- Exec breakpoints on the library entry points (names from the ELF, MML_OTMAP_SYMS = a Lua chunk returning {Name = addr}):
--   ClearOTag, ClearOTagR, PutDrawEnv, PutDispEnv, DrawOTag   one line per distinct argument tuple, with a count
--   AddPrim                                                    count, min/max of a0 (the OT entry) and a1 (the primitive)
-- and at every DrawOTag entry (a frame's list is complete there: the main loop draws the list it built the frame before)
--   the chain: the list the GPU DMA would walk from a0 (24-bit links through RAM, the end link 0xFFFFFF), tag by tag: a tag
--   with length 0 is an OT entry, any other a primitive; per kind the 4 KiB pages touched with the lowest and highest byte
--   touched in each (a primitive counts (len + 1) words from its tag), and per frame the tags, primitives and primitive bytes;
--   the eight links of the display state's own 8-entry OT (Db_ptr + 0x70), each classified by what it points at,
--   the scratchpad words the game keeps its buffers in (the prim write pointer at 0x1F800070 as it stands at the end of the
--   frame, the OT base at 0x1F80003C, the double-buffer index at 0x1F800000), the pointer to the current display state
--   (Db_ptr) and the buffer mode word (Buf_mode), and the (mode, index) -> prim buffer base table in main's data (Buf_table).
--
-- Output lines (a phase is `<smoke state>/win=0x<word at 0x80100000>/gs=<Game_stage>`):
--   otmap 1
--   phase <p> frames=<N drawn>
--   call <p> <fn> a0=<hex> a1=<hex|-> n=<count>
--   addprim <p> n=<count> a0=<min>..<max> (<distinct>) a1=<min>..<max>
--   chain <p> tags_max=<n> ot_tags_max=<n> prims_max=<n> prim_bytes_max=<n> unterminated=<n> outside_ram=<n>
--   range <p> <ot|prim> <lo>-<hi> tags=<count>      per 4 KiB page: lowest and highest byte touched
--   static <p> <addr> words=<n> n=<count>   a primitive linked into the chain from below the overlay window (main's own data and
--                                           bss: physical address < 0x100000): its address, its length word, how often it was met
--   slot <p> <i> ot4096=<n> prim=<n> small=<n> end=<n> other=<n>   what link i of the 8-entry OT pointed at, per frame
--   buffer <p> mode=<n> idx=<n> base=<hex> end_min=<hex> end_max=<hex> n=<count> ot=<hex>
--   error <k> <text>                      a handler error or a failed log write, recorded for good (at most 5 texts)
--   end errors=<n> frames=<n>             last line, written only by the final dump (boot_smoke.lua's finish() calls
--                                         MML_SMOKE.on_finish before it quits); a log without it is incomplete and so is a
--                                         log with errors > 0: tools/pc/redux_otmap.py exits 1 for both
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in the global MML_OTMAP; every handler
-- runs under pcall; every breakpoint handler returns true (a false deletes the breakpoint).

local ffi = require("ffi")

local LOG_PATH = assert(os.getenv("MML_OTMAP_LOG"), "MML_OTMAP_LOG not set")
local SYMS = assert(dofile(assert(os.getenv("MML_OTMAP_SYMS"), "MML_OTMAP_SYMS not set")), "MML_OTMAP_SYMS returned nothing")
local SMOKE = assert(MML_SMOKE, "otmap_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")

MML_OTMAP = { handles = {}, phases = {}, order = {}, dirty = false, errors = {}, nerrors = 0 }
local P = MML_OTMAP

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local R = PCSX.getRegisters()
local RAM_SIZE = 0x200000
local SCRATCH_IDX, SCRATCH_OT, SCRATCH_PRIM = 0x1F800000, 0x1F80003C, 0x1F800070
local PAGE_SHIFT = 12
local WALK_LIMIT = 1048576
local STATIC_LIMIT = 0x100000    -- physical addresses below the overlay window: main's own .data and .bss

local function u32(a) return ffi.cast("uint32_t*", mem + bit.band(a, 0x1FFFFF))[0] end
local hard = ffi.cast("uint8_t*", PCSX.getScratchPtr())    -- the hardware window, 0x1F800000 on: scratchpad first
local function scratch_u32(a) return ffi.cast("uint32_t*", hard + (a - 0x1F800000))[0] end
local function scratch_u8(a) return hard[a - 0x1F800000] end
local function hex(v) return string.format("0x%08x", v) end
local function sym(name) return assert(SYMS[name], "MML_OTMAP_SYMS has no " .. name) end

local function phase_key()
    local win = u32(0x80100000)
    local gs = mem[bit.band(sym("Game_stage"), 0x1FFFFF)]    -- a signed byte
    if gs >= 128 then gs = gs - 256 end
    return string.format("%s/win=0x%x/gs=%d", SMOKE.state, win, gs)
end

local function phase()
    local k = phase_key()
    local ph = P.phases[k]
    if not ph then
        ph = { key = k, frames = 0, calls = {}, call_order = {}, addprim = { n = 0, a0 = {}, a0lo = nil, a0hi = nil, a1lo = nil, a1hi = nil },
               chain = { tags = 0, ot_tags = 0, prims = 0, bytes = 0, unterminated = 0, outside = 0 },
               ranges = { ot = {}, prim = {} }, statics = {}, buffers = {}, buffer_order = {}, slots = {} }
        P.phases[k] = ph
        P.order[#P.order + 1] = k
    end
    return ph
end

local function count_call(fn, a0, a1)
    local ph = phase()
    local key = fn .. " a0=" .. hex(a0) .. " a1=" .. (a1 and hex(a1) or "-")
    local c = ph.calls[key]
    if not c then
        c = { fn = fn, text = "call " .. ph.key .. " " .. key, n = 0 }
        ph.calls[key] = c
        ph.call_order[#ph.call_order + 1] = key
    end
    c.n = c.n + 1
    P.dirty = true
end

local function on_addprim()
    local ph = phase()
    local ap = ph.addprim
    local a0, a1 = R.GPR.n.a0, R.GPR.n.a1
    ap.n = ap.n + 1
    ap.a0[a0] = true
    if not ap.a0lo or a0 < ap.a0lo then ap.a0lo = a0 end
    if not ap.a0hi or a0 > ap.a0hi then ap.a0hi = a0 end
    if not ap.a1lo or a1 < ap.a1lo then ap.a1lo = a1 end
    if not ap.a1hi or a1 > ap.a1hi then ap.a1hi = a1 end
    P.dirty = true
end

local function touch(ph, kind, lo, hi)
    -- lo, hi: first and last byte (RAM offsets) of one tag (OT entry) or primitive
    local t = ph.ranges[kind]
    local page = bit.rshift(lo, PAGE_SHIFT)
    local e = t[page]
    if not e then
        e = { lo = lo, hi = hi, n = 0 }
        t[page] = e
    end
    if lo < e.lo then e.lo = lo end
    if hi > e.hi then e.hi = hi end
    e.n = e.n + 1
    -- a primitive may run into the next page
    local last = bit.rshift(hi, PAGE_SHIFT)
    if last ~= page then
        local e2 = t[last]
        if not e2 then
            e2 = { lo = bit.lshift(last, PAGE_SHIFT), hi = hi, n = 0 }
            t[last] = e2
        end
        if hi > e2.hi then e2.hi = hi end
    end
end

local function on_drawot()
    local ph = phase()
    local ot = R.GPR.n.a0
    count_call("DrawOTag", ot, nil)
    ph.frames = ph.frames + 1
    -- the list the DMA would walk
    local addr = bit.band(ot, 0xFFFFFF)
    local tags, ot_tags, prims, bytes, steps = 0, 0, 0, 0, 0
    local ended = false
    while steps < WALK_LIMIT do
        if addr >= RAM_SIZE then
            ph.chain.outside = ph.chain.outside + 1
            ended = true
            break
        end
        local hdr = u32(addr)
        local len = bit.rshift(hdr, 24)
        tags = tags + 1
        if len == 0 then
            ot_tags = ot_tags + 1
            touch(ph, "ot", addr, addr + 3)
        else
            prims = prims + 1
            bytes = bytes + 4 * (len + 1)
            touch(ph, "prim", addr, addr + 4 * (len + 1) - 1)
            if addr < STATIC_LIMIT then
                local st = ph.statics[addr]
                if not st then
                    st = { words = len, n = 0 }
                    ph.statics[addr] = st
                end
                st.n = st.n + 1
            end
        end
        local nxt = bit.band(hdr, 0xFFFFFF)
        if nxt == 0xFFFFFF then ended = true break end
        addr = nxt
        steps = steps + 1
    end
    local c = ph.chain
    if not ended then c.unterminated = c.unterminated + 1 end
    c.tags = math.max(c.tags, tags)
    c.ot_tags = math.max(c.ot_tags, ot_tags)
    c.prims = math.max(c.prims, prims)
    c.bytes = math.max(c.bytes, bytes)
    -- the display state's own 8-entry OT: what each of its links points at
    local db = u32(sym("Db_ptr"))
    local otb = scratch_u32(SCRATCH_OT)
    for i = 0, 7 do
        local link = bit.band(u32(db + 0x70 + 4 * i), 0xFFFFFF)
        local s = ph.slots[i]
        if not s then
            s = { ot4096 = 0, prim = 0, small = 0, ["end"] = 0, other = 0 }
            ph.slots[i] = s
        end
        local cls = "other"
        if link == 0xFFFFFF then cls = "end"
        elseif bit.band(otb, 0xFFFFFF) <= link and link < bit.band(otb, 0xFFFFFF) + 0x4000 then cls = "ot4096"
        elseif bit.band(db, 0xFFFFFF) <= link and link < bit.band(db, 0xFFFFFF) + 0x90 then cls = "small"
        elseif link >= 0x1B8000 and link < 0x1F8000 then cls = "prim" end
        s[cls] = s[cls] + 1
    end
    -- the buffers the game keeps in the scratchpad and main's data
    local idx = scratch_u8(SCRATCH_IDX)
    local mode = u32(sym("Buf_mode"))
    local base = u32(sym("Buf_table") + 8 * mode + 4 * idx)
    local pend = scratch_u32(SCRATCH_PRIM)
    local otbase = scratch_u32(SCRATCH_OT)
    local key = string.format("mode=%d idx=%d base=%s ot=%s", mode, idx, hex(base), hex(otbase))
    local b = ph.buffers[key]
    if not b then
        b = { key = key, n = 0, lo = pend, hi = pend }
        ph.buffers[key] = b
        ph.buffer_order[#ph.buffer_order + 1] = key
    end
    b.n = b.n + 1
    b.lo = math.min(b.lo, pend)
    b.hi = math.max(b.hi, pend)
    P.dirty = true
end

local function note_error(what)
    P.nerrors = P.nerrors + 1
    local text = tostring(what):gsub("[^%w%.:=/_ %-%(%)]", "?"):sub(1, 120)
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
    print("otmap_probe: " .. text)
end

-- The whole log as a table of lines; `final` adds the error lines and the end marker.
local function render(final)
    local out = { "otmap 1\n" }
    local function w(...) out[#out + 1] = string.format(...) end
    local frames = 0
    for _, k in ipairs(P.order) do
        local ph = P.phases[k]
        frames = frames + ph.frames
        w("phase %s frames=%d\n", k, ph.frames)
        for _, ck in ipairs(ph.call_order) do
            local c = ph.calls[ck]
            w("%s n=%d\n", c.text, c.n)
        end
        local ap = ph.addprim
        if ap.n > 0 then
            local distinct = 0
            for _ in pairs(ap.a0) do distinct = distinct + 1 end
            w("addprim %s n=%d a0=%s..%s (%d) a1=%s..%s\n", k, ap.n, hex(ap.a0lo), hex(ap.a0hi), distinct, hex(ap.a1lo), hex(ap.a1hi))
        end
        local c = ph.chain
        if ph.frames > 0 then
            w("chain %s tags_max=%d ot_tags_max=%d prims_max=%d prim_bytes_max=%d unterminated=%d outside_ram=%d\n",
              k, c.tags, c.ot_tags, c.prims, c.bytes, c.unterminated, c.outside)
        end
        for _, kind in ipairs({ "ot", "prim" }) do
            local pages = {}
            for pg in pairs(ph.ranges[kind]) do pages[#pages + 1] = pg end
            table.sort(pages)
            for _, pg in ipairs(pages) do
                local e = ph.ranges[kind][pg]
                w("range %s %s %s-%s tags=%d\n", k, kind, hex(0x80000000 + e.lo), hex(0x80000000 + e.hi), e.n)
            end
        end
        local sts = {}
        for a in pairs(ph.statics) do sts[#sts + 1] = a end
        table.sort(sts)
        for _, a in ipairs(sts) do
            w("static %s %s words=%d n=%d\n", k, hex(0x80000000 + a), ph.statics[a].words, ph.statics[a].n)
        end
        for i = 0, 7 do
            local sl = ph.slots[i]
            if sl then
                w("slot %s %d ot4096=%d prim=%d small=%d end=%d other=%d\n", k, i, sl.ot4096, sl.prim, sl.small, sl["end"], sl.other)
            end
        end
        for _, bk in ipairs(ph.buffer_order) do
            local b = ph.buffers[bk]
            w("buffer %s %s end_min=%s end_max=%s n=%d\n", k, b.key, hex(b.lo), hex(b.hi), b.n)
        end
    end
    if final then
        for i, text in ipairs(P.errors) do w("error %d %s\n", i, text) end
        w("end errors=%d frames=%d\n", P.nerrors, frames)
    end
    return table.concat(out)
end

-- Returns true when the file was written and closed. A failure is recorded (and reaches the final dump, if that one gets
-- written); a final dump that cannot be written leaves no `end` line behind, which the runner treats as a failed run.
local function dump(final)
    local ok, err = pcall(function()
        local f, why = io.open(LOG_PATH, "w")
        if not f then error("cannot open the log: " .. tostring(why), 0) end
        local w1, why1 = f:write(render(final))
        local c1, why2 = f:close()
        if not w1 or not c1 then error("cannot write the log: " .. tostring(why1 or why2), 0) end
    end)
    if not ok then note_error(err) end
    return ok
end

local function guarded(fn)
    return function()
        local ok, err = pcall(fn)
        if not ok then note_error("handler error: " .. tostring(err)) end
        return true
    end
end

local function keep(h) P.handles[#P.handles + 1] = h end

for _, name in ipairs({ "ClearOTag", "ClearOTagR", "PutDrawEnv", "PutDispEnv" }) do
    keep(PCSX.addBreakpoint(sym(name), "Exec", 4, "otmap " .. name, guarded(function()
        count_call(name, R.GPR.n.a0, name:sub(1, 7) == "ClearOT" and R.GPR.n.a1 or nil)
    end)))
end
keep(PCSX.addBreakpoint(sym("AddPrim"), "Exec", 4, "otmap AddPrim", guarded(on_addprim)))
keep(PCSX.addBreakpoint(sym("DrawOTag"), "Exec", 4, "otmap DrawOTag", guarded(on_drawot)))

keep(PCSX.Events.createEventListener("GPU::Vsync", guarded(function()
    if P.dirty and not P.finished then
        P.dirty = false
        dump(false)
    end
end)))

-- boot_smoke.lua's finish() calls this just before PCSX.quit (PASS or FAIL): the one place the final, marked dump is written.
-- PCSX.quit takes effect a little later, so the intermediate dumps stop here: one more would overwrite the marked log.
SMOKE.on_finish = function()
    P.finished = true
    local ok, err = pcall(dump, true)
    if not ok then print("otmap_probe: final dump failed: " .. tostring(err)) end
end

print("otmap_probe: started, log " .. LOG_PATH)
