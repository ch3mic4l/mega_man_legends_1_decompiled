-- Read-only diagnostic of the retail allocator, discovered from the user's EXE.
-- Prints numerical fields only; saves an ignored state and optionally reloads it.
-- Mixer phase numbers: 0 attack, 1 decay, 2 sustain, 3 release, 4 stopped.
local ffi = require('ffi')
local function fields(p, lo, hi)
    local result, i = {}, lo
    local function varint()
        local n, mul = 0, 1
        repeat
            assert(i < hi, 'truncated allocator snapshot')
            local b = p[i]; i = i + 1
            n = n + bit.band(b, 127) * mul
            if b < 128 then return n end
            mul = mul * 128
        until mul > 2^63
        error('invalid snapshot varint')
    end
    while i < hi do
        local key = varint()
        local f, wire = math.floor(key / 8), key % 8
        local value
        if wire == 0 then value = varint()
        elseif wire == 2 then
            local n = varint(); value = {i, i+n}; i = i+n
            assert(i <= hi, 'truncated snapshot message')
        elseif wire == 1 then i = i+8
        elseif wire == 5 then i = i+4
        else error('invalid snapshot wire') end
        result[f] = result[f] or {}; table.insert(result[f], value)
    end
    return result
end
local function phases()
    local slice = PCSX.createSaveState()
    local p = ffi.cast('const uint8_t*', slice.data)
    local top = fields(p, 0, slice.size)
    local spu = fields(p, unpack(assert(top[6][1])))
    assert(#spu[6] == 24, 'unexpected SPU voice count')
    local out = {}
    for v, bounds in ipairs(spu[6]) do
        local voice = fields(p, unpack(bounds))
        local adsr = fields(p, unpack(assert(voice[3][1])))
        local flags = fields(p, unpack(assert(voice[1][1])))
        out[v-1] = {phase=(adsr[1] or {0})[1], mixenv=(adsr[11] or {0})[1],
            on=(flags[10] or {0})[1], stop=(flags[11] or {0})[1]}
    end
    return out
end
-- Opt-in observer, appended to a private copy of libsnd_probe.lua.
-- Save schema fields and own-EXE addresses only; no emulator source or game
-- payload is read. The ENVX CPU-load result includes the MIPS load delay.
return function(SMOKE, P, guarded)
    local space = PCSX.getMemoryAsFile()
    local function snapshot(tag)
        local ps = phases()
        for _, v in ipairs({6, 8}) do
            local b, p = 0x800a33e0 + 54*v, ps[v]
            print(string.format('origin: tag=%s frame=%d voice=%d cached=%d age=%d owner=%d phase=%d mixenv=%d on=%d stop=%d cycle=%d',
                tag, P.vsync, v, space:readU16At(b+6), space:readU16At(b+2), space:readU8At(b+29),
                p.phase, p.mixenv, p.on, p.stop, PCSX.getCPUCycles()))
        end
    end
    P.handles[#P.handles+1] = PCSX.addBreakpoint(0x80072d44, 'Exec', 4, 'R4 live ENVX load', guarded(function()
        if P.vsync < 13000 or P.vsync > 14700 then return end
        local r = PCSX.getRegisters().GPR.n
        local v = (r.a0 - tonumber(space:readU32At(0x800908d0))) / 16
        if v == 6 or v == 8 then
            print(string.format('origin-read: frame=%d voice=%d env=%d cycle=%d', P.vsync, v, r.v0, PCSX.getCPUCycles()))
        end
    end))
    SMOKE.vsync_listener(guarded(function()
        if P.vsync >= 13000 and P.vsync <= 14700 and (P.vsync % 6 == 0 or math.abs(P.vsync-14580) <= 2) then
            snapshot('live')
        end
        if P.vsync ~= 14580 then return end
        snapshot('before-save')
        local slice = PCSX.createSaveState()
        local path = assert(os.getenv('MML_R4_ORIGIN_STATE'))
        local out = assert(io.open(path, 'wb'))
        assert(out:write(ffi.string(slice.data, slice.size))); assert(out:close())
        snapshot('after-save')
        if os.getenv('MML_R4_ORIGIN_RELOAD') == '1' then
            PCSX.loadSaveState(Support.File.open(path))
            snapshot('after-load')
        else snapshot('control') end
    end))
end
