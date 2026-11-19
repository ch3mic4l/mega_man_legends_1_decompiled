-- Release-leg observations, at the same loop top as pc_jev_top.
-- The field map follows src/pc/game/jev_link.c and redux/jev_probe.lua.
local ffi = require("ffi")
local bit = require("bit")
if os.getenv("MML_FRAME_ROUTE_UNLIMITED") == "1" then
    PCSX.settings.spu.Speed = 0 -- disable wall-clock pacing, as in r4_play.lua
end
local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local half = ffi.cast("int16_t*", mem)
local word = ffi.cast("int32_t*", mem)
local function off(address) return bit.band(address, 0x1FFFFF) end
local function u8(address) return mem[off(address)] end
local function s8(address)
    local value = u8(address)
    return value >= 128 and value - 256 or value
end
local function s16(address) return half[off(address) / 2] end
local function s32(address) return word[off(address) / 4] end

local samples = {}
for pass in assert(os.getenv("MML_FRAME_ROUTE_SAMPLES")):gmatch("%d+") do
    samples[tonumber(pass)] = true
end

local player, game, moji, flags = 0x800B51B0, 0x800C1B10, 0x800BB6B8, 0x800BE378
local flag_ids = {
    0x21, 0x44, 0x49, 0x53, 0x68, 0x521, 0x523, 0x534, 0x535, 0x536, 0x537, 0x538, 0x539, 0x53D,
    0x605, 0x606, 0x607, 0x608, 0x609, 0x618, 0x7E1,
}

return function(p, trace, stage_addr)
    local stage = s8(stage_addr)
    local window = tonumber(ffi.cast("uint32_t", s32(0x80100000)))
    trace(string.format("T %d cd=%d since=%d stage=%d win=%u", p.pass, p.cd, p.cd == 0 and 0 or p.since, stage, window))
    if not samples[p.pass] then return end
    local msg = 0
    for i = 0, 4 do
        if s32(moji + i * 0xC4) < 0 then msg = msg + 2^i end
    end
    local mode = s8(player + 0x170)
    local energy = mode > 0 and mode < 16 and s16(player + 0x4F4 + 8 * mode + 6) or 0
    local values = {
        stage=stage, win=window, area=u8(game + 0x51), x=s16(player + 0x14), y=s16(player + 0x16), z=s16(player + 0x18),
        yaw=s16(player + 0x56), hp=s16(player + 0x6E), hp_max=s16(player + 0xB0), zenny_raw=s32(game + 0x1C),
        chapter=u8(game + 0x52), pending_chapter=u8(game + 0x53), gmode=u8(game), msg=msg, mode=mode,
        wsel=u8(player + 0x172), sp_energy=energy, boat_hp=s16(game + 0x5C), boat_max=s16(game + 0x5E) % 65536,
        buster_attack=u8(player + 0x4FC), buster_energy=u8(player + 0x4FD), buster_range=u8(player + 0x4FE),
        buster_rapid=u8(player + 0x4FF), part0=u8(player + 0x450), part1=u8(player + 0x451), part2=u8(player + 0x452),
        canteen=u8(game + 0x7C), canteen_max=u8(game + 0x7D),
    }
    for _, id in ipairs(flag_ids) do
        local mask = bit.rshift(0x80, id % 8)
        values[string.format("flag%x", id)] = bit.band(u8(flags + math.floor(id / 8)), mask) ~= 0 and 1 or 0
    end
    local row = {string.format("S pass=%d", p.pass)}
    local fields = {}
    for field in pairs(values) do fields[#fields + 1] = field end
    table.sort(fields)
    for _, field in ipairs(fields) do
        row[#row + 1] = string.format("%s=%d", field, values[field])
    end
    trace(table.concat(row, " "))
end
