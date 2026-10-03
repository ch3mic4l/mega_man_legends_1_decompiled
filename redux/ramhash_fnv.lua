-- redux/ramhash_fnv.lua
-- The page hash of the boot-rung RAM comparison (docs/pc-port.md, "Boot-rung RAM comparison"): 32-bit FNV-1a over the 32-bit
-- little-endian words of a 4 KiB page,
--     h = 0x811C9DC5;  for each word w: h = ((h xor w) * 0x01000193) mod 2^32
-- Integer-exact in LuaJIT, whose numbers are doubles: 0x01000193 = 2^24 + 403, so (x * 0x01000193) mod 2^32 is
-- (x * 403 + (x << 24)) mod 2^32; x * 403 < 2^41 and the shift goes through bit.lshift, so every intermediate value is exactly
-- representable (a plain x * 16777619 reaches 2^56 and loses low bits: the trap of the first version of the study's probe).
-- tools/pc/redux_ramhash.py's `fnv1a_words` is the Python reference; tests/test_redux_ramhash.py runs this file under libluajit
-- against it.
--
-- Returns a table { OFFSET, PAGE_WORDS, hash_words(p, first, count), page_hashes(p, first_page, npages) }; `p` is a zero-based
-- uint32_t* (an ffi cast of the RAM or of any buffer), indexes are in words.

local bit = require("bit")

local M = { OFFSET = 2166136261, PAGE_WORDS = 1024 }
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

return M
