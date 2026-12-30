-- redux/ramhash_fnv.lua
-- The page hash of the boot-rung RAM comparison (docs/pc-port/boot-rung-ram-comparison.md, "Boot-rung RAM comparison"): 32-bit FNV-1a over the 32-bit
-- little-endian words of a 4 KiB page,
--     h = 0x811C9DC5;  for each word w: h = ((h xor w) * 0x01000193) mod 2^32
-- Integer-exact in LuaJIT, whose numbers are doubles: 0x01000193 = 2^24 + 403, so (x * 0x01000193) mod 2^32 is
-- (x * 403 + (x << 24)) mod 2^32; x * 403 < 2^41 and the shift goes through bit.lshift, so every intermediate value is exactly
-- representable (a plain x * 16777619 reaches 2^56 and loses low bits: the trap of the first version of the study's probe).
-- tools/pc/redux_ramhash.py's `fnv1a_words` is the Python reference; tests/test_redux_ramhash.py runs this file under libluajit
-- against it.
--
-- Returns a table { OFFSET, PAGE_WORDS, LINE_WORDS, RAM_WORDS, hash_words(p, first, count), page_hashes(p, first_page, npages),
-- line_hashes(p, first_page, npages), parse_mask(text), apply_mask(src, dst, runs, window, base, owned) }; `p` is a zero-based uint32_t*
-- (an ffi cast of the RAM or of any buffer), indexes are in words.
-- line_hashes is the line mode's: the same hash over every 64-byte line (16 words), 64 per page, page after page, as one flat list.
--
-- The word masks (docs/pc-port/word-masks.md, "Word masks"; tools/pc/ramhash_mask.py writes the file): parse_mask reads the mask file
--     rammask 1 / sha1 <40 hex> / runs <N> words <W> / run 0x<addr> <nwords> 0x<keep> <*|0x<window word>> <0|1 guard> ... / end
-- into { sha1, nruns, nwords, runs = { { addr, nwords, keep, when (nil = always), guard } ... } } (or nil and a message). apply_mask
-- copies the 2 MiB `src` into `dst` and ANDs the words of the runs that apply while the stage window word is `window` with `keep`
-- (so the RAM `src` is never written); the page and line hashes are then taken from `dst`. It returns the number of words masked and the
-- guard violations: for a guard run, the bits that are masked (not in `keep`) must still hold the leftover: with `base` (the
-- checkpoint-0 RAM, a uint32_t*) the same bits as there, without it (the PC's rule) zero. `owned`, when given, is a uint8_t* with one
-- byte per RAM word (index = word number): a word of a guard run whose byte is nonzero has been written by a load since checkpoint 0
-- (the probe's Write breakpoints), so it is left as it is (neither masked, nor guarded) and counted as the third result, `left`
-- (the words that are masked = the words that apply minus `left`). The byte of `owned[i]` is a written-bytes mask (bit j = byte j of
-- the word was written): a word counts as owned when a written byte overlaps the bits the run masks (`run.dropbytes`); a load that wrote
-- only the kept half of a word leaves the masked half leftover, still masked and still guarded.

local bit = require("bit")
local ffi = require("ffi")

local M = { OFFSET = 2166136261, PAGE_WORDS = 1024, LINE_WORDS = 16, RAM_WORDS = 524288 }
local MOD = 4294967296

function M.hash_words(p, first, count)
    local h = M.OFFSET
    local bxor, lshift = bit.bxor, bit.lshift
    for i = first, first + count - 1 do
        local x = bxor(h, p[i]) % MOD          -- bxor gives a signed 32-bit value; % MOD makes it 0 .. 2^32-1
        h = (x * 403 + lshift(x, 24) % MOD) % MOD
    end
    return h
end

function M.page_hashes(p, first_page, npages)
    local out = {}
    for pg = first_page, first_page + npages - 1 do
        out[#out + 1] = M.hash_words(p, pg * M.PAGE_WORDS, M.PAGE_WORDS)
    end
    return out
end

function M.line_hashes(p, first_page, npages)
    local out = {}
    for ln = first_page * (M.PAGE_WORDS / M.LINE_WORDS), (first_page + npages) * (M.PAGE_WORDS / M.LINE_WORDS) - 1 do
        out[#out + 1] = M.hash_words(p, ln * M.LINE_WORDS, M.LINE_WORDS)
    end
    return out
end

-- The bytes of a word that the bits NOT in `keep` touch, as a 4-bit mask (bit j = byte j, little-endian): the bytes of a guarded word whose
-- write by a load means the leftover there is gone.
function M.drop_bytes(keep)
    local drop, out = bit.bnot(keep), 0
    for j = 0, 3 do
        if bit.band(drop, bit.lshift(0xFF, 8 * j)) ~= 0 then out = out + 2 ^ j end
    end
    return out
end

function M.parse_mask(text)
    local lines = {}
    for l in text:gmatch("[^\r\n]+") do lines[#lines + 1] = l end
    if lines[1] ~= "rammask 1" then return nil, "not a rammask 1 file" end
    local sha1 = (lines[2] or ""):match("^sha1 (%x+)$")
    local nruns, nwords = (lines[3] or ""):match("^runs (%d+) words (%d+)$")
    if not sha1 or #sha1 ~= 40 or not nruns then return nil, "bad header lines" end
    local runs, total = {}, 0
    for i = 4, #lines - 1 do
        local a, n, k, w, g = lines[i]:match("^run 0x(%x+) (%d+) 0x(%x+) (%S+) ([01])$")
        if not a then return nil, "bad run line " .. i .. ": " .. lines[i]:sub(1, 80) end
        local addr, count = tonumber(a, 16), tonumber(n)
        if addr < 0x80000000 or addr % 4 ~= 0 or count < 1 or addr + 4 * count > 0x80200000 then
            return nil, "run line " .. i .. " is outside the RAM or misaligned"
        end
        local when = nil
        if w ~= "*" then
            when = tonumber(w)
            if not when then return nil, "bad window word in run line " .. i end
        end
        local keep = tonumber(k, 16)
        runs[#runs + 1] = { addr = addr, nwords = count, keep = keep, when = when, guard = g == "1", dropbytes = M.drop_bytes(keep) }
        total = total + count
    end
    if lines[#lines] ~= "end" then return nil, "no end line" end
    if #runs ~= tonumber(nruns) or total ~= tonumber(nwords) then return nil, "the header counts do not match the run lines" end
    return { sha1 = sha1, nruns = #runs, nwords = total, runs = runs }
end

function M.apply_mask(src, dst, runs, window, base, owned)
    ffi.copy(dst, src, 4 * M.RAM_WORDS)
    local masked, violations, left = 0, 0, 0
    local band, bnot = bit.band, bit.bnot
    for _, r in ipairs(runs) do
        if r.when == nil or r.when == window then
            local first = (r.addr - 0x80000000) / 4
            local keep = r.keep
            local drop = bnot(keep)
            for i = first, first + r.nwords - 1 do
                if r.guard and owned and band(owned[i], r.dropbytes) ~= 0 then
                    left = left + 1                     -- a load wrote a byte of the masked bits since checkpoint 0: compared as it is
                else
                    if r.guard then
                        local ref = base and band(base[i], drop) or 0
                        if band(src[i], drop) ~= ref then violations = violations + 1 end
                    end
                    dst[i] = band(src[i], keep)
                    masked = masked + 1
                end
            end
        end
    end
    return masked, violations, left
end

return M
