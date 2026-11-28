-- Read-only diagnostic of the retail allocator, discovered from the user's EXE.
-- Numerical fields only. No RAM dumps, game code, or changes to emulated state.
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
return function(space, frame, guarded)
    local handles, request = {}, 0
    local function u8(a) return tonumber(space:readU8At(a)) end
    local function u16(a) return tonumber(space:readU16At(a)) end
    -- The retail flush passes these 24-bit masks to SpuSetKey (own EXE).
    local function mask(a) return tonumber(space:readU32At(a)) % 16777216 end
    handles[3] = PCSX.addBreakpoint(0x80072d44, 'Exec', 4, 'R4 actual ENVX load', guarded(function()
        if frame() < 0 or frame() > 120 then return end
        local r = PCSX.getRegisters().GPR.n
        local v = (r.a0 - tonumber(space:readU32At(0x800908d0))) / 16
        if v == 6 or v == 8 then
            print(string.format('alloc-read: frame=%d voice=%d env=%d cycle=%d', frame(), v, r.v0, PCSX.getCPUCycles()))
        end
    end))
    handles[1] = PCSX.addBreakpoint(0x800738f8, 'Exec', 4, 'R4 allocator input', guarded(function()
        if frame() < 0 or frame() > 120 then return end
        request = request+1
        local ps = phases()
        print(string.format('alloc-request: id=%d frame=%d cycle=%d priority=%d',
            request, frame(), PCSX.getCPUCycles(), u8(0x800c0bef)))
        for v=0,14 do
            local b, p = 0x800a33e0+54*v, ps[v]
            print(string.format('alloc-candidate: id=%d frame=%d voice=%d state=%d priority=%d env=%d age=%d queued_on=%d queued_off=%d same_tick=%d phase=%d mixenv=%d on=%d stop=%d',
                request, frame(), v, u8(b+29), u16(b+26), u16(b+6), u16(b+2),
                bit.band(bit.rshift(mask(0x8009ae40),v),1),
                bit.band(bit.rshift(mask(0x800c5680),v),1), u16(b+2)==0 and 1 or 0,
                p.phase, p.mixenv, p.on, p.stop))
        end
    end))
    handles[2] = PCSX.addBreakpoint(0x80073b78, 'Exec', 4, 'R4 allocator result', guarded(function()
        if frame() < 0 or frame() > 120 then return end
        print(string.format('alloc-result: id=%d frame=%d voice=%d', request, frame(), PCSX.getRegisters().GPR.n.v0))
    end))
    return handles
end
