-- redux/jev_probe.lua
-- Pad recorder, press-script replayer and external-player hook for PCSX-Redux (docs/emulator.md, "Input recording and the Jev player";
-- tools/pc/jev_play.py runs it). Loaded by redux/boot_smoke.lua through MML_SMOKE_PROBE with MML_SMOKE_NO_INPUT=1, like
-- redux/frame_probe.lua, whose game-event clock and press semantics it copies (it does not load that file):
--   pass:P    the P-th arrival at the top of the game's frame loop, counted from 1 since the first entry of `main`
--   cd:N+K    the K-th arrival at that loop top after the N-th entry of Cd_request_finish
-- A press goes down at the top of its moment and comes up HOLD tops later; the pad calls are made at the next GPU::Vsync; presses may
-- overlap and the pad gets the union of the buttons of the presses that are down. So a script recorded or played here replays with
-- frame_probe.lua / pc_game --press unchanged.
--
-- MML_JEV_MODE:
--   replay   plays MML_JEV_PRESS (`MOMENT|BUTTON[+BUTTON...]|HOLD;...`) and nothing else.
--   record   as replay (the presses are optional), plus a pad recorder: at the first vsync after each loop top it reads the pad
--            (pad.getButton for each button, i.e. what the pad shows the game: the scripted override or the keyboard of a Redux window)
--            and logs `pad <pass> 0x<mask>` when the mask changed (1 = down, bit = PCSX.CONSTS.PAD.BUTTON). MML_JEV_SYNTH
--            (`PASS|BUTTON[+BUTTON...]|HOLD;...`) is a synthetic pad source for a headless run: it sets/clears the overrides itself at the
--            first vsync after the top of PASS / PASS+HOLD, before the recorder reads. Changes inside a pass (a second vsync of one pass
--            differing from the first) are counted in `midpass=` of the end line, not recorded: the script has the resolution of a pass.
--   live     as replay, plus an external player: from pass MML_JEV_FROM, at every MML_JEV_STEP-th top, the probe writes one state line to
--            the pipe MML_JEV_STATE_FIFO and *waits* (Redux does not run on) for one line on MML_JEV_ACTION_FIFO:
--                A <BUTTON[+BUTTON...]|-> <hold>   press that chord now for <hold> passes (`-` = nothing)
--                Q <text>                          end the run
--            No answer within MML_JEV_WAIT_S seconds (default 120) or a closed pipe ends the run with an error.
-- Every mode logs the state line at the same schedule (from MML_JEV_FROM, every MML_JEV_STEP tops) so a replay's trajectory can be
-- compared with the live run's, line by line. A state line is `S pass=<P> key=<number> ...`: numbers read from RAM (see state_pairs;
-- nothing else ever leaves Redux through the pipe: no memory contents, no text).
-- The run ends at the top of MML_JEV_END_PASS (optional in live and record) with the end line, a screenshot of the display area
-- (<MML_JEV_OUT>/end.raw, as frame_probe.lua writes its raw files) and MML_SMOKE.finish.
--
-- Environment: MML_JEV_LOG (log, required), MML_JEV_OUT (existing directory), MML_JEV_SYMS (a Lua chunk returning { Game_stage, Main_gp,
-- Main_entry, Loop_top, Cd_request_finish, Rand }), MML_JEV_MODE, MML_JEV_PRESS, MML_JEV_SYNTH, MML_JEV_END_PASS, MML_JEV_FROM, MML_JEV_STEP,
-- MML_JEV_STATE_FIFO / MML_JEV_ACTION_FIFO / MML_JEV_WAIT_S (live), MML_JEV_WATCH (`ADDR:LEN[,ADDR:LEN...]`), MML_JEV_WATCH_OUT,
-- MML_JEV_WATCH_EVERY, MML_JEV_WATCH_FROM (diagnostics: raw RAM ranges to a local file, never sent anywhere), MML_JEV_WWATCH / _OUT / _FROM / _MAX /
-- _LIB (diagnostics: the stores that change a byte range, with the old and the new bytes of each store; _LIB is redux/jev_wwatch.lua).
--
-- Log lines:
--   jev 1 mode=<mode>
--   S pass=.. cd=.. ...               the state line, also sent to the player in live mode
--   act pass=<P> buttons=<chord|-> hold=<H>      an action received (live)
--   press <k> <spec> <chord> down|up pass=<P> cd=<N> since=<K> frame=<smoke frame>
--   pad <pass> 0x<mask>               the pad changed (record)
--   error <text>                      at most 5
--   end pass=<P> errors=<n> midpass=<n> reason=<text> <state pairs>        last line
--
-- Redux rules this file follows (docs/emulator.md, "Boot smoke"): every listener lives in a global; every handler runs under pcall;
-- every breakpoint handler returns true.

local ffi = require("ffi")

local function env(name, default)
    local v = os.getenv(name)
    if v == nil or v == "" then return default end
    return v
end

local LOG_PATH = assert(os.getenv("MML_JEV_LOG"), "MML_JEV_LOG not set")
local OUT_DIR = assert(os.getenv("MML_JEV_OUT"), "MML_JEV_OUT not set")
local SYMS = assert(dofile(assert(os.getenv("MML_JEV_SYMS"), "MML_JEV_SYMS not set")), "MML_JEV_SYMS returned nothing")
local MODE = env("MML_JEV_MODE", "replay")
assert(MODE == "replay" or MODE == "record" or MODE == "live", "MML_JEV_MODE: replay, record or live")
local SMOKE = assert(MML_SMOKE, "jev_probe.lua is loaded by boot_smoke.lua (MML_SMOKE_PROBE)")
local GAME_STAGE = assert(SYMS.Game_stage)
local MAIN_GP = assert(SYMS.Main_gp)
local MAIN_ENTRY = assert(SYMS.Main_entry)
local LOOP_TOP = assert(SYMS.Loop_top)
local CD_FINISH = assert(SYMS.Cd_request_finish)
local RAND = assert(SYMS.Rand)

local END_PASS = tonumber(env("MML_JEV_END_PASS", "0")) or 0
local FROM = tonumber(env("MML_JEV_FROM", "0")) or 0
local STEP = tonumber(env("MML_JEV_STEP", "6")) or 6
local WAIT_S = tonumber(env("MML_JEV_WAIT_S", "120")) or 120
-- m7-segroute62: the shortest hold, 4 passes unless MML_JEV_MIN_HOLD (1..4, `jev_play.py replay --min-hold`) says less. The pad
-- override is set at the first vsync after the press's top and cleared at the first vsync after its release top, so a hold of H
-- passes is shown to the pad for every vsync of those H passes (a pass is at least one vsync, two in the game's 30 fps loop); the
-- BIOS reads the pad at each vblank (InitPAD/StartPAD, game.c), so a 1-pass hold is read too. 4 was this probe's own floor.
local MIN_HOLD = tonumber(env("MML_JEV_MIN_HOLD", "4")) or 4
assert(MIN_HOLD >= 1 and MIN_HOLD <= 4, "MML_JEV_MIN_HOLD: 1..4")
local WINDOW_ADDR = 0x80100000
local PAD_BUTTONS = { "SELECT", "START", "UP", "RIGHT", "DOWN", "LEFT", "L1", "L2", "R1", "R2", "TRIANGLE", "CIRCLE", "CROSS", "SQUARE" }

MML_JEV = { handles = {}, presses = {}, press_log = {}, want = {}, applied = {}, errors = {}, nerrors = 0, got_main = false, pass = 0, cd = 0,
            since = 0, rand_calls = 0, want_end = false, ended = false, end_reason = nil, midpass = 0, synth = {} }
local P = MML_JEV

local mem = ffi.cast("uint8_t*", PCSX.getMemPtr())
local mem32 = ffi.cast("uint32_t*", mem)
local mem16 = ffi.cast("uint16_t*", mem)
local R = PCSX.getRegisters()
local BUTTON = PCSX.CONSTS.PAD.BUTTON

local function note_error(text)
    P.nerrors = P.nerrors + 1
    if #P.errors < 5 then P.errors[#P.errors + 1] = text end
end

-- the log: appended line by line and flushed, so a run that is killed (or a window that is closed) leaves what it recorded
local LOG = assert(io.open(LOG_PATH, "w"))
local function log(line)
    LOG:write(line, "\n")
    LOG:flush()
end

-- --- RAM ------------------------------------------------------------------------------------------------------------
local function off(vaddr) return bit.band(vaddr, 0x1FFFFF) end
local function u32(v) return mem32[off(v) / 4] end
local function u16(v) return mem16[off(v) / 2] end
local function s16(v) local x = u16(v); return x >= 0x8000 and x - 0x10000 or x end
local function s8(v) local x = mem[off(v)]; return x >= 128 and x - 256 or x end

-- The fields of the state record. Where each address comes from (docs/emulator.md, "Input recording and the Jev player"):
--   stage  Game_stage, the signed byte Game_work+0x50 (docs/naming.md)
--   win    the stage overlay's id word at 0x80100000 (0x13 first stage, 0x14 title/menu; CLAUDE.md, redux/boot_smoke.lua)
--   x,y,z  the three halfwords of the player record at Player_work+0x14 (include/playerpos.h, D_800B51C4/C6/C8); measured on the play
--          path: UP changes z, RIGHT/LEFT change x, y is the height (-1 on the ground), so (x, z) is the ground plane
--   yaw    the player's yaw halfword D_800B5206 (src/pc/functest/Camera_reset_to_player.c: camera yaw = yaw + 0x800), 4096 units a turn
--   hp     the halfword Player_life = Player_work+0x6E: "when Player_life is not negative" is Stage_trigger_test's alive test
--          (src/pc/functest/Stage_trigger_test.c); measured on the play path: 70, 60, 40, 20, 0 and -10 at the death, one step per hit
--   gmode  the byte Game_work+0 (0x800C1B10): GUESS. Measured on the play path only: it is 3 until the death and 9 from the pass the
--          death starts (the game-over countdown at Game_work+8 runs then); it is a probe of "game over", not a known enum
--   mode   the signed byte D_800B5320: GUESS (the player mode of src/main; what its values mean is not known; it stayed 0 on the play path)
--   msg    a bit mask of the five message-window slots (MojiSlot, include/mojislot.h, at Moji_work, 0xC4 bytes each) whose flags word has
--          bit 31 set. Measured on the play path: slot 0's flags are 0xAC000000..0xA7040000 / 0x87xxxxxx while a text window is open
--          and 0x00508000 / 0x28100000 / 0 once it is gone, so bit 31 = "shown" (GUESS beyond that)
--   ask    the same mask for flag bit 0x800 (a yes/no question waiting for an answer). Measured on the play path's first tutorial window
--          (pass 4526 on; watched every 2 passes, docs/emulator.md "First real run"): the slot's flags are 0x...8000 for text and
--          0x87008800 in the 13x3 "Read instructions again?" window, where RIGHT changed the byte at +0x71 from 0 to 1 and CROSS then closed
--          the window; with the byte at 0 CROSS restarted the text. One question only: GUESS beyond it
--   sel    the signed byte at +0x71 of the first question slot (0 = the first answer selected, 1 = the second; 0 without a question).
--          It is also what Moji_run_windows ors into Moji_window_answers (the answer word)
--   txt    the RAM offset of the parse position (+0x6C) of the first open slot: it moves while the text is typed, stops while the window
--          waits, and jumps back when the text restarts
--   stun   1 when the low halfword of the word at Player_work+0x168 (0x800B5318) is not 0: the player's hit reaction (knocked down). Measured
--          on the first fight (docs/emulator.md "The first fight"): it is 0x0101 from the pass a hit lands for ~26 passes (and for one knock-
--          down that took no health), and the game takes no pad input then: in the real-3 run all 42 sampled passes with R2+SQUARE held lay
--          inside such a window and the fire bit below never came on. GUESS beyond that: what the word is called
--   lock   bit 1 (0x02) of the byte at Player_work+0x174 (0x800B5324), fire: bit 7 (0x80) of it. Measured with R2+SQUARE held at the
--          first enemies: 0x782 (both) while shots left, 0x780 (fire only) or 0x700 (neither) while no target was in front; SQUARE alone
--          gives 0x780. GUESS: fire = "the shot button is accepted", lock = "a target is locked"; both are logged, only `stun` is used
--   rand_calls  how many times the game has called `rand` (main's BIOS A(2Fh) wrapper, SYMS.Rand) since the run began: the entries of that one
--          function, which main and the overlays all call; at a loop top it equals the returns. A draw order difference between the two backends
--          (the PC's CD-finish lag shifts the draws by whole passes of actor updates, m7-jevdiv) shows here before it shows anywhere else
local PLAYER = 0x800B51B0
local MOJI = 0x800BB6B8
local function state_pairs()
    local msg, ask, sel, txt = 0, 0, 0, 0
    for i = 0, 4 do
        local slot = MOJI + i * 0xC4
        local flags = u32(slot)
        if bit.band(flags, 0x80000000) ~= 0 then
            if msg == 0 then txt = off(u32(slot + 0x6C)) end
            msg = bit.bor(msg, bit.lshift(1, i))
            if bit.band(flags, 0x800) ~= 0 then
                if ask == 0 then sel = s8(slot + 0x71) end
                ask = bit.bor(ask, bit.lshift(1, i))
            end
        end
    end
    return {
        { "stage", s8(GAME_STAGE) }, { "win", u32(WINDOW_ADDR) }, { "x", s16(0x800B51C4) }, { "y", s16(0x800B51C6) },
        { "z", s16(0x800B51C8) }, { "yaw", s16(0x800B5206) }, { "hp", s16(0x800B521E) }, { "gmode", mem[off(0x800C1B10)] },
        { "mode", s8(0x800B5320) }, { "msg", msg }, { "ask", ask }, { "sel", sel }, { "txt", txt },
        { "stun", u16(0x800B5318) ~= 0 and 1 or 0 }, { "lock", bit.band(mem[off(0x800B5324)], 0x02) ~= 0 and 1 or 0 },
        { "fire", bit.band(mem[off(0x800B5324)], 0x80) ~= 0 and 1 or 0 },
        { "rand_calls", P.rand_calls },
        { "chapter", mem[off(0x800C1B62)] }, { "pending_chapter", mem[off(0x800C1B63)] },
    }
end

local function pairs_text(pairs_)
    local t = {}
    for _, kv in ipairs(pairs_) do t[#t + 1] = string.format("%s=%d", kv[1], kv[2]) end
    return table.concat(t, " ")
end

local function state_line()
    return string.format("S pass=%d cd=%d %s", P.pass, P.cd, pairs_text(state_pairs()))
end

-- --- the pipes (live) -----------------------------------------------------------------------------------------------
-- LuaJIT's io cannot wait with a timeout, so the pipes are used through the C library: poll() with the reply deadline.
ffi.cdef [[
typedef struct { int fd; short events; short revents; } mml_pollfd;
int mml_open(const char *path, int flags) __asm__("open");
long mml_read(int fd, void *buf, unsigned long n) __asm__("read");
long mml_write(int fd, const void *buf, unsigned long n) __asm__("write");
int mml_poll(mml_pollfd *fds, unsigned long nfds, int timeout) __asm__("poll");
]]
local C = ffi.C
local O_RDWR = 2
local state_fd, action_fd
local inbuf = ""

local function send_line(text)
    local line = text .. "\n"
    local n = C.mml_write(state_fd, line, #line)
    if n ~= #line then error("the state pipe write failed (" .. tostring(tonumber(n)) .. ")") end
end

-- Returns the next line from the action pipe, or nil and why (timeout, closed pipe).
local function read_line()
    local deadline = os.time() + WAIT_S
    local pfd = ffi.new("mml_pollfd[1]")
    local buf = ffi.new("char[512]")
    while true do
        local nl = inbuf:find("\n", 1, true)
        if nl then
            local line = inbuf:sub(1, nl - 1)
            inbuf = inbuf:sub(nl + 1)
            return line
        end
        local left = deadline - os.time()
        if left <= 0 then return nil, "no answer within " .. WAIT_S .. " s" end
        pfd[0].fd, pfd[0].events, pfd[0].revents = action_fd, 1, 0       -- POLLIN
        local rc = C.mml_poll(pfd, 1, math.min(left, 5) * 1000)
        if rc < 0 then return nil, "poll failed" end
        if rc > 0 then
            local n = tonumber(C.mml_read(action_fd, buf, 511))
            if n <= 0 then return nil, "the action pipe closed" end
            inbuf = inbuf .. ffi.string(buf, n)
            if #inbuf > 4096 then return nil, "reply too long" end
        end
    end
end

if MODE == "live" then
    local sp = assert(os.getenv("MML_JEV_STATE_FIFO"), "MML_JEV_STATE_FIFO not set")
    local ap = assert(os.getenv("MML_JEV_ACTION_FIFO"), "MML_JEV_ACTION_FIFO not set")
    state_fd = C.mml_open(sp, O_RDWR)
    action_fd = C.mml_open(ap, O_RDWR)
    assert(state_fd >= 0 and action_fd >= 0, "cannot open the pipes")
end

-- --- presses (the semantics of frame_probe.lua) -----------------------------------------------------------------------
local function parse_moment(spec)
    local p = string.match(spec, "^pass:(%d+)$")
    local n, k = string.match(spec, "^cd:(%d+)%+(%d+)$")
    if p and tonumber(p) >= 1 then return { after_cd = false, pass = tonumber(p) } end
    if n and tonumber(n) >= 1 and tonumber(k) >= 1 then return { after_cd = true, cd = tonumber(n), since = tonumber(k) } end
    error("not pass:P or cd:N+K: " .. spec)
end

local function add_press(spec, buttons_text, hold)
    local m = parse_moment(spec)
    assert(hold >= MIN_HOLD, "hold < " .. MIN_HOLD .. " passes: " .. spec)
    local pr = { spec = spec, buttons_text = buttons_text, hold = hold, buttons = {}, fired = false, released = false,
                 after_cd = m.after_cd, pass = m.pass, cd = m.cd, since = m.since }
    for name in string.gmatch(buttons_text, "[^+]+") do
        local b = BUTTON[name]
        assert(b ~= nil, "not a pad button: " .. name)
        pr.buttons[#pr.buttons + 1] = b
    end
    P.presses[#P.presses + 1] = pr
    return #P.presses
end

local PRESS_TEXT = env("MML_JEV_PRESS", nil)
-- m7-pcplay44: MML_JEV_PRESS_FILE names a file with the same text (jev_run.py writes one into its scratch directory), so a press list
-- longer than one environment string can hold (Linux caps one at 131,072 bytes: about 4,200 presses) still reaches the probe
local PRESS_FILE = env("MML_JEV_PRESS_FILE", nil)
if PRESS_FILE then
    assert(PRESS_TEXT == nil, "MML_JEV_PRESS and MML_JEV_PRESS_FILE are both set")
    local f = assert(io.open(PRESS_FILE, "rb"), "MML_JEV_PRESS_FILE: cannot open " .. PRESS_FILE)
    PRESS_TEXT = f:read("*a")
    f:close()
    PRESS_TEXT = string.gsub(PRESS_TEXT, "%s+$", "")
    if PRESS_TEXT == "" then PRESS_TEXT = nil end
end
if PRESS_TEXT then
    for item in string.gmatch(PRESS_TEXT, "[^;]+") do
        local spec, buttons, hold = string.match(item, "^([^|]+)|([^|]+)|(%d+)$")
        assert(spec, "MML_JEV_PRESS: not MOMENT|BUTTON[+BUTTON...]|HOLD: " .. item)
        add_press(spec, buttons, tonumber(hold))
    end
end

local SYNTH_TEXT = env("MML_JEV_SYNTH", nil)
if SYNTH_TEXT then
    assert(MODE == "record", "MML_JEV_SYNTH needs MML_JEV_MODE=record")
    for item in string.gmatch(SYNTH_TEXT, "[^;]+") do
        local at, buttons, hold = string.match(item, "^(%d+)|([^|]+)|(%d+)$")
        assert(at, "MML_JEV_SYNTH: not PASS|BUTTON[+BUTTON...]|HOLD: " .. item)
        local s = { at = tonumber(at), hold = tonumber(hold), buttons = {}, on = false, off = false }
        for name in string.gmatch(buttons, "[^+]+") do
            assert(BUTTON[name] ~= nil, "MML_JEV_SYNTH: not a pad button: " .. name)
            s.buttons[#s.buttons + 1] = BUTTON[name]
        end
        P.synth[#P.synth + 1] = s
    end
end

local function press_line(k, pr, what)
    P.press_log[#P.press_log + 1] = true
    log(string.format("press %d %s %s %s pass=%d cd=%d since=%d frame=%d", k, pr.spec, pr.buttons_text, what, P.pass, P.cd, P.since, SMOKE.frame))
end

local function press_tops()
    for k, pr in ipairs(P.presses) do
        if not pr.fired then
            if (pr.after_cd and (P.cd == pr.cd and P.since == pr.since)) or (not pr.after_cd and P.pass == pr.pass) then
                pr.fired, pr.release_pass = true, P.pass + pr.hold
                press_line(k, pr, "down")
            end
        elseif not pr.released and P.pass >= pr.release_pass then
            pr.released = true
            press_line(k, pr, "up")
        end
    end
    local want = {}
    for _, pr in ipairs(P.presses) do
        if pr.fired and not pr.released then
            for _, b in ipairs(pr.buttons) do want[b] = true end
        end
    end
    P.want = want
end

local function want_differs()
    for b in pairs(P.want) do if not P.applied[b] then return true end end
    for b in pairs(P.applied) do if not P.want[b] then return true end end
    return false
end

local function apply_wanted()
    local pad = PCSX.SIO0.slots[1].pads[1]
    for b in pairs(P.want) do
        if not P.applied[b] then pad.setOverride(b) end
    end
    for b in pairs(P.applied) do
        if not P.want[b] then pad.clearOverride(b) end
    end
    local applied = {}
    for b in pairs(P.want) do applied[b] = true end
    P.applied = applied
end

-- --- the synthetic pad source and the recorder (record mode), both at the vsync -----------------------------------------
local synth_down = {}
local function synth_vsync()
    local pad = PCSX.SIO0.slots[1].pads[1]
    for _, s in ipairs(P.synth) do
        if not s.on and P.pass >= s.at then
            s.on = true
            for _, b in ipairs(s.buttons) do synth_down[b] = (synth_down[b] or 0) + 1; pad.setOverride(b) end
        elseif s.on and not s.off and P.pass >= s.at + s.hold then
            s.off = true
            for _, b in ipairs(s.buttons) do
                synth_down[b] = synth_down[b] - 1
                if synth_down[b] == 0 then pad.clearOverride(b) end
            end
        end
    end
end

local last_mask, last_pass_sampled, first_mask_of_pass = 0, 0, 0
local function pad_mask()
    local pad = PCSX.SIO0.slots[1].pads[1]
    local m = 0
    for _, name in ipairs(PAD_BUTTONS) do
        if pad.getButton(BUTTON[name]) then m = bit.bor(m, bit.lshift(1, BUTTON[name])) end
    end
    return m
end

local function record_vsync()
    if not P.got_main or P.pass < 1 then return end
    local m = pad_mask()
    if P.pass > last_pass_sampled then
        last_pass_sampled, first_mask_of_pass = P.pass, m
        if m ~= last_mask then
            log(string.format("pad %d 0x%04x", P.pass, m))
            last_mask = m
        end
    elseif m ~= first_mask_of_pass then
        P.midpass = P.midpass + 1
        first_mask_of_pass = m
    end
end

-- --- diagnostics: raw RAM ranges (local file) -----------------------------------------------------------------------------
local WATCH = env("MML_JEV_WATCH", nil)
local WATCH_EVERY = tonumber(env("MML_JEV_WATCH_EVERY", "6")) or 6
local WATCH_FROM = tonumber(env("MML_JEV_WATCH_FROM", "0")) or 0
local WATCH_FILE = nil
local WATCH_RANGES = {}
if WATCH then
    WATCH_FILE = assert(io.open(assert(os.getenv("MML_JEV_WATCH_OUT"), "MML_JEV_WATCH_OUT not set"), "w"))
    for a, l in string.gmatch(WATCH, "(0x%x+):(0x%x+)") do WATCH_RANGES[#WATCH_RANGES + 1] = { tonumber(a), tonumber(l) } end
end
local function watch_dump()
    if not WATCH_FILE or P.pass < WATCH_FROM or P.pass % WATCH_EVERY ~= 0 then return end
    for _, r in ipairs(WATCH_RANGES) do
        WATCH_FILE:write(string.format("w %d 0x%08x ", P.pass, r[1]), ffi.string(mem + off(r[1]), r[2]):gsub(".", function(c)
            return string.format("%02x", c:byte())
        end), "\n")
    end
    WATCH_FILE:flush()
end

-- diagnostics: MML_JEV_WWATCH=`0xADDR:0xLEN[,...]` logs the writes (CPU or DMA) that change a byte range, one line each, to MML_JEV_WWATCH_OUT, with
-- the old and the new bytes of the same store (redux/jev_wwatch.lua, MML_JEV_WWATCH_LIB: the breakpoint runs before the store, so the new bytes
-- are read once the store has executed, and the last store of a run when the run ends); from pass MML_JEV_WWATCH_FROM, at most MML_JEV_WWATCH_MAX
-- lines (default 20000). Local file.
local WWATCH = env("MML_JEV_WWATCH", nil)
if WWATCH then
    local wfile = assert(io.open(assert(os.getenv("MML_JEV_WWATCH_OUT"), "MML_JEV_WWATCH_OUT not set"), "w"))
    local ranges = {}
    for a, l in string.gmatch(WWATCH, "(0x%x+):(0x%x+)") do ranges[#ranges + 1] = { tonumber(a), tonumber(l) } end
    local W = assert(dofile(assert(os.getenv("MML_JEV_WWATCH_LIB"), "MML_JEV_WWATCH_LIB not set")), "MML_JEV_WWATCH_LIB returned nothing")
    P.wfile = wfile
    P.wsink = W.new({
        ranges = ranges,
        from = tonumber(env("MML_JEV_WWATCH_FROM", "0")) or 0,
        max = tonumber(env("MML_JEV_WWATCH_MAX", "20000")) or 20000,
        read = function(addr, n) return ffi.string(mem + off(addr), n) end,
        emit = function(line) wfile:write(line, "\n") wfile:flush() end,
    })
    for _, r in ipairs(ranges) do
        local ok, h = pcall(PCSX.addBreakpoint, r[1], "Write", r[2], "jev-wwatch", function(address, width, cause)
            local pok, err = pcall(function() P.wsink.store(P.pass, address, width, R.pc, R.GPR.n.ra, tostring(cause)) end)
            if not pok then note_error("wwatch: " .. tostring(err)) end
            return true
        end)
        if ok and h then P.handles[#P.handles + 1] = h else note_error(string.format("write watch 0x%08x not set: %s", r[1], tostring(h))) end
    end
end

-- --- the loop top -----------------------------------------------------------------------------------------------------------
local function at_step()
    return P.pass >= FROM and (P.pass - FROM) % STEP == 0
end

local function finish_run(reason)
    if P.want_end then return end
    P.want_end, P.end_reason = true, reason
    P.end_state = P.end_state or pairs_text(state_pairs())
    P.end_at = P.pass
end

local function take_shot(name)
    local ss = PCSX.GPU.takeScreenShot()
    local w, h, bpp = tonumber(ss.width), tonumber(ss.height), tonumber(ss.bpp)
    if bpp == 0 then bpp = 16 elseif bpp == 1 then bpp = 24 end
    local data = tostring(ss.data)
    local f = assert(io.open(OUT_DIR .. "/" .. name, "wb"))
    f:write(data)
    assert(f:close())
    return string.format("w=%d h=%d bpp=%d bytes=%d", w, h, bpp, #data)
end

local function take_end()
    P.end_shot = take_shot("end.raw")
end

-- diagnostics: MML_JEV_SHOTS=`P,P,...` takes the display area at the top of those passes (<MML_JEV_OUT>/shot<P>.raw; local files)
local SHOTS = {}
for p in string.gmatch(env("MML_JEV_SHOTS", ""), "%d+") do SHOTS[tonumber(p)] = true end
local function shot_dump()
    if SHOTS[P.pass] then take_shot(string.format("shot%d.raw", P.pass)) end
end

local function decide()
    local line = state_line()
    log(line)
    send_line(line)
    local reply, why = read_line()
    if not reply then
        note_error("player: " .. tostring(why))
        return finish_run("player: " .. tostring(why))
    end
    local kind = reply:sub(1, 1)
    if kind == "Q" then return finish_run("player quit: " .. reply:sub(3, 80)) end
    local buttons, hold = string.match(reply, "^A (%S+) (%d+)$")
    if not buttons then
        note_error("bad reply: " .. reply:sub(1, 60))
        return finish_run("bad reply")
    end
    hold = tonumber(hold)
    log(string.format("act pass=%d buttons=%s hold=%d", P.pass, buttons, hold))
    if buttons ~= "-" then add_press(string.format("pass:%d", P.pass), buttons, hold) end
end

local function on_top()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main then return end
    P.pass = P.pass + 1
    P.since = P.since + 1
    if P.wsink then pcall(P.wsink.settle) end
    if P.ended or P.want_end then return end
    if END_PASS > 0 and P.pass >= END_PASS then
        if at_step() then log(state_line()) end
        P.end_state = pairs_text(state_pairs())
        take_end()
        press_tops()
        return finish_run("end pass")
    end
    if at_step() then
        if MODE == "live" then decide() else log(state_line()) end
        if P.want_end then return end
    end
    watch_dump()
    shot_dump()
    press_tops()
end

local function on_main()
    if R.GPR.n.gp ~= MAIN_GP or P.got_main then return end
    P.got_main = true
end

local function on_finish_request()
    if R.GPR.n.gp ~= MAIN_GP or not P.got_main then return end
    P.cd = P.cd + 1
    P.since = 0
end

local function make(f)
    return function()
        local ok, err = pcall(f)
        if not ok then note_error(tostring(err)) end
        return true
    end
end

local function on_rand() P.rand_calls = P.rand_calls + 1 end
for _, spec in ipairs({ { MAIN_ENTRY, on_main }, { LOOP_TOP, on_top }, { CD_FINISH, on_finish_request }, { RAND, on_rand } }) do
    local ok, h = pcall(PCSX.addBreakpoint, spec[1], "Exec", 4, "jev", make(spec[2]))
    if ok and h then P.handles[#P.handles + 1] = h else note_error(string.format("breakpoint 0x%08x not set: %s", spec[1], tostring(h))) end
end

local function dump_end()
    local state = P.end_state or pairs_text(state_pairs())
    log(string.format("end pass=%d errors=%d midpass=%d reason=%s %s %s", P.end_at or P.pass, P.nerrors, P.midpass, (P.end_reason or "run ended"):gsub("%s", "_"),
                      state, P.end_shot or ""))
    for i, text in ipairs(P.errors) do log(string.format("error %d %s", i, (text:gsub("[\r\n]", " ")))) end
end

SMOKE.vsync_listener(function()
    if MODE == "record" then pcall(synth_vsync) end
    if want_differs() then
        local ok, err = pcall(apply_wanted)
        if not ok then note_error("pad: " .. tostring(err)) end
    end
    if MODE == "record" then pcall(record_vsync) end        -- after the pad calls: a press that went down at the top shows at this vsync
    if P.want_end and not P.ended then
        P.ended = true
        pcall(function()
            SMOKE.finish(P.nerrors == 0, string.format("%s jev-probe pass=%d reason=%s", P.nerrors == 0 and "PASS" or "FAIL", P.pass, P.end_reason or "?"))
        end)
    end
end)

SMOKE.on_finish = function()
    if P.wsink then pcall(P.wsink.finish) end
    local ok, err = pcall(dump_end)
    if not ok then print("jev_probe: final dump failed: " .. tostring(err)) end
    pcall(function() LOG:close() end)
end

log("jev 1 mode=" .. MODE)
print(string.format("jev_probe: mode=%s, %d presses", MODE, #P.presses))
