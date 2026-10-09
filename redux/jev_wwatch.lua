-- redux/jev_wwatch.lua
-- The write log of redux/jev_probe.lua (MML_JEV_WWATCH), kept apart from the probe so that tests/test_jev_play.py runs it under LuaJIT on a
-- synthetic memory. No PCSX table is used here: the probe hands in `read(addr, n)` (the bytes at a RAM address, as a Lua string) and
-- `emit(line)`.
--
-- Redux calls a Write breakpoint BEFORE the store executes (measured: docs/emulator.md "What leaves the first area", the money counter: the
-- pre-store samples of the r1 log trailed the game's values by one store). So a callback sees the old bytes of its own store; the new bytes
-- are the memory at the next moment nothing else has changed them: the next callback (every store, CPU or DMA, that touches a watched byte
-- calls back before it executes, so between two callbacks only the one store before the later callback can have changed a watched byte), the
-- top of the next frame-loop pass (`settle`) or the end of the run (`finish`). Each store is therefore kept pending with its pre-store bytes
-- and logged once its post-store bytes have been read, when it changed them: `old` and `new` are those of the same store, whatever the
-- stores before and after it did. Only the bytes of the store that lie inside a watched range are observed (a store reaching beyond it is
-- logged with `n<bytes observed>`); a write that bypasses the breakpoints (a DMA the emulator does not report) would be attributed to the
-- last store of the range.
--
-- Line: `wr <pass> 0x<addr> w<width>[ n<observed>] pc=0x<pc> ra=0x<ra> old=0x<bytes, highest address first, two digits each> new=0x... <cause>`; the stores that
-- left the bytes as they were are counted, not logged; the summary line `wsum stores=<n> changed=<n> unchanged=<n> capped=<n>` ends the file.

local M = {}

local function inside(ranges, a)
    for _, r in ipairs(ranges) do
        if a >= r[1] and a < r[1] + r[2] then return true end
    end
    return false
end

-- the bytes as the hex digits of a little-endian number (highest address first), byte by byte: no numeric conversion, so any width keeps
-- every byte (a double holds 53 bits)
local function hex_of(bytes)
    local t = {}
    for i = #bytes, 1, -1 do t[#t + 1] = string.format("%02x", bytes:byte(i)) end
    return "0x" .. table.concat(t)
end

-- opts: ranges = { { lo, len }, ... }, from (first pass logged), max (lines), read(addr, n) -> string, emit(line)
function M.new(opts)
    local self = { pending = nil, stores = 0, changed = 0, unchanged = 0, capped = 0, lines = 0 }
    local ranges, from, max = opts.ranges, opts.from or 0, opts.max or 20000

    -- the observed bytes of a store: its width clipped to the watched ranges, as (first address, length)
    local function observed(address, width)
        local first, last
        for a = address, address + width - 1 do
            if inside(ranges, a) then
                first = first or a
                last = a
            end
        end
        if not first then return nil end
        return first, last - first + 1
    end

    function self.settle()
        local p = self.pending
        if not p then return end
        self.pending = nil
        local new = opts.read(p.first, p.n)
        if new == p.old then
            self.unchanged = self.unchanged + 1
            return
        end
        self.changed = self.changed + 1
        if self.lines >= max then
            self.capped = self.capped + 1
            return
        end
        self.lines = self.lines + 1
        opts.emit(string.format("wr %d 0x%08x w%d%s pc=0x%08x ra=0x%08x old=%s new=%s %s",
                                p.pass, p.address, p.width, p.n ~= p.width and (" n" .. p.n) or "", p.pc, p.ra, hex_of(p.old), hex_of(new),
                                p.cause))
    end

    -- a store is about to execute (a Write breakpoint's callback)
    function self.store(pass, address, width, pc, ra, cause)
        self.settle()                       -- the previous store has executed by now: its post-store bytes
        if pass < from then return end
        local first, n = observed(address, width)
        if not first then return end
        self.stores = self.stores + 1
        self.pending = { pass = pass, address = address, width = width, pc = pc, ra = ra, cause = cause, first = first, n = n,
                         old = opts.read(first, n) }
    end

    -- the top of a pass, or the end of the run: whatever is pending has executed
    function self.finish()
        self.settle()
        opts.emit(string.format("wsum stores=%d changed=%d unchanged=%d capped=%d", self.stores, self.changed, self.unchanged, self.capped))
    end

    return self
end

return M
