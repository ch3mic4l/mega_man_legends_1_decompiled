## GPU input capture

Measured for M7 task r9cloud-r1 ("is the cloud-edge difference at `cd:12+1100` gpu_soft's R9 residual?"). The tool is `.venv/bin/python tools/pc/redux_gpucap.py` (a row in `docs/commands.md`);
nothing it writes leaves `build/pc/gpucap/` (captures, scenes, VRAM images and pictures are game output, never committed).

**Method.** (1) `pc_game --dump-gpu-at MOMENT FILE [--gpu-lead N]` (default lead 3 passes; `src/pc/gpu/gpucap.c`) records every GP0/GP1 word `gpu_soft` receives from the first pass of the lead to the
moment, behind a 14-chunk prefix that rebuilds the state at the start of that stretch (GP1 reset, fills, one upload of the whole VRAM, the six E-words, the display GP1), as a `GPUSCN02` scene
(the format of `make pc-vram`; chunk = `kind<<24 | n` + n words; kinds 0 GP0 command, 1 GP1, 2 GP0 image data, 3 GPUREAD, 4 capture metadata: not GPU input, no player feeds it to a GPU; `GPUSCN01`, which has no kind 4, is refused by name). (2) `pc_gpusoft --play-scenes` (`src/pc/gpusoft/playscenes.c`) plays the scene
through `gpu_soft`: (a); its VRAM hash must equal the game run's, which proves the capture exact. (3) The existing player (`tools/pc/redux/gpu_player.S`, a `BIG_INPUT` variant with a larger input
buffer) plays the same scene through Redux's GPU: (b). (4) `--redux-words` boots the game in Redux (`redux/gpuwords_probe.lua`, passive: it walks the OT chain at every `DrawOTag` of the lead window,
logs each packet with its OT slot, takes the screenshot at the moment, writes the log, pauses, and the runner reads the whole VRAM through Redux's web server, `GET /api/v1/gpu/vram/raw`; Lua has no
VRAM accessor) on a private copy of the disc image. The runner prints (a) vs (b) on the same words, (b) vs Redux's in-game picture, (a) vs the PC's picture, each by pixel count, bbox, channel steps and
the primitives (kind and count) whose bounding boxes hold the differing pixels, the whole-VRAM differences by 64x64 block, and the first OT command at which the two GP0 streams differ (slot, kind, size and decoded vertex coordinates; **never packet words**: those stay in the scene file and the optional words log under `build/`).
Exit 0 measured, 1 not exact or a run failed, 2 setup.

**What the command comparison covers (OT input only, partial).** Redux's probe sees only the ordering-table chain at `DrawOTag`; the PC's capture also holds what libgpu sends directly (`PutDrawEnv`,
`LoadImage`, `ClearImage`; `PutDrawEnv` can send a direct `60h` tile), the upload data and every GP1 word. Comparing the two lists whole made the first "difference" a direct PC command. So both sides are
restricted to OT input: `gpu_soft_sink` (the `DrawOTag` path) announces each OT packet to the tap (`GPU_SOFT_TAP_OT_PACKET`) and the capture records, before that packet's words, a **metadata chunk**
(kind 4, one word: the packet's word count). The GP0/GP1 words in the scene are exactly the words `gpu_soft` received (an upload whose header and data come in two packets stays intact, and a game's own
NOP, direct or in a packet, is a command like any other); `pc_gpusoft`'s player skips kind 4 (`playscenes.c`) and `redux_vram.make_pack` leaves it out of the guest's input, so no GPU ever sees it. The
reader (`pc_commands`) takes the next `count` words of command and image chunks as the packet's (a command recorded when it completes may take words of two announced packets) and treats the rest as direct;
counts that do not frame the commands are an error. The report is headed "command comparison, OT input only (partial)", counts the direct commands by command byte as not compared, and never claims all GPU
input equal or different. Chosen over capturing Redux's direct writes (breakpoints on the GP0/GP1 ports for the whole lead: heavy and slow) and over an in-band marker word (a NOP the game itself sends cannot be told
from it, and it shifts an upload that continues across packets: the r2 review). The packet's address is not recorded (the PC side has no PS1 address for it; Redux's side has one). Equal OT lists plus a
direct PC command are reported as equal OT input.

**Output confinement.** `pc_gpusoft --play-scenes FILE DIR` is confined by the C command itself (`playscenes.c`, `outpath.h`, `framedump.h`): DIR must be an existing plain directory under the repository's
real `build/` (it no longer creates it), every `DIR/NNNN.vram` is preflighted before anything is created (no symbolic link, no hard-linked file, no truncated path, not FILE itself), and each is
published through a temporary file and a rename. `redux_gpucap.py` rejects, before any write, a collision between an input (the cue and the BINs it lists, the capture program `build/pc/pc_game`, the image `game_run.py` opens by default, ELF, EXE, scripts, exporter, Redux, the reference picture) and an output or between two outputs (resolved path and file identity), and loads
`--redux-picture` before anything is created.

**Redux's web server.** The pinned build (6a5223a1) binds `0.0.0.0` (`WebServer::startServer`, a literal; there is no option; measured: `/proc/net/tcp` shows the listener on `00000000`) and the API
has no authentication. `tools/redux-patches/0002-webserver-loopback.patch` makes it `127.0.0.1`; `make redux` applies it. `redux_gpucap.py --redux-words` therefore refuses (exit 2, before any
subprocess) unless the Redux binary is the one `make redux` built with the current patch set: `tools/build_redux.sh --check-stamp pcsx-redux-build` (read-only; its `BUILD_ID` covers `tools/redux-patches/*.patch`)
exits 0, and `--redux` is that binary (`bin/pcsx-redux/pcsx-redux`). `--allow-open-webserver` runs anyway with a warning line that the API listens on every interface for the minutes of the run. There is no listener
watcher and no signal sent to any process.

**Result at `cd:12+1100`** (display 320x240; PC pass 5559, Redux pass 5556).
- (a) PC picture = gpu_soft's replay (hash 0x558e66d1 = the game's). The capture is exact.
- (a) vs (b), the same 2,022 words: **30 px** (29 px on 15 textured quads `2Ch`, 1 px on one `2Eh`), bbox (2,3)-(312,237), max channel difference 189. That is the whole renderer difference.
- (b) vs Redux's in-game picture: 3,452 px (2,917 on 13 `2Eh` quads, 261 on 19 `24h` triangles, 226 on 23 `2Ch`, 48 on one `26h`), all above row 140, bbox (0,19)-(286,127): Redux's GPU does not reproduce
  Redux's own frame from the PC's words, so the difference is above the GPU. It is **not R9**.
- Redux's screenshot is exactly its VRAM at display start (0,256); the PC's captured display start is (0,0). The PC's buffer 0 equals Redux's buffer 0 to 89 px; the whole-VRAM difference of 3,628 px
  lies in buffer 256 (the blocks (0..320, 256..383)). Redux's frame displayed at `+1100` differs from its own frame at `+1101` by 3,549 px, while the PC's frames at `+1100` and `+1101` differ by 60.
- The command streams (r1's comparison mixed the PC's whole input with Redux's OT packets only; read it as **OT input only, partial**: it does not cover upload data or GP1, and the direct commands were not seen on Redux's side): of Redux's 2,009 commands in the 3 passes, 1,909 equal the PC's word for word; the displayed frame's (last pass) are identical. What differs is outside the OT: the direct GP0 words
  (`PutDrawEnv`, the 256x16 `LoadImage` at (0,240) around the cache-clear `01h`) and, in the first of the 3 passes only, the 32x32 sky tile rectangles (`64h`): the PC has 80 at x = 0..288, Redux 88 at
  x = -1..319, a one-pixel scroll phase.
- **`cd:12+1101`** (PC pass 5560, display start (0,256)): (b) vs Redux's picture **MATCH**; (a) vs Redux's picture **29 px**, the same textured-quad residual as (a) vs (b) (28 px on `2Ch`, 1 px on `2Eh`).

**Verdict.** At `+1101` the PC and Redux agree to the 29 px the renderers differ by on the same words (the tie residual of R9 on textured quads, already acknowledged scene by scene in `config/pc_vram_acknowledged.yaml`).
The 3,4xx px at `+1100` are not gpu_soft: the two runs display different frames of the cutscene at that moment (Redux shows a frame of buffer 256 that is neither of the PC's two), a one-pass / sub-pass timing
or animation phase (the sky scroll differs by one pixel; the CD event 12 arrives at pass offset 3, not the constant 2 of the other moments). Cause above the GPU is not isolated further. Proposal (not applied): in
`config/pc_frame_acknowledged.yaml`, `cd:12+1100`, class `timing`, ~3,482 px, "the PC and Redux display different frames at this pass (frame phase, 1-px sky scroll); the GPUs agree to 29 px on the same words
(`make pc-gpucap`-style capture at +1101)". No synthetic `pc-vram` scene is needed: (a) vs (b) already runs on 98 scenes and the 30 px are the known textured-quad ties.

Tests: `tests/test_redux_gpucap.py` (parsers, the OT-only comparison and its framing, no packet words on stdout, collisions (the cue's BIN and the capture program included), the web-server rule and `build_redux.sh --check-stamp`, a whole mocked run, the `pc_game` argument refusals), `tests/test_pc_gpusoft.py` (the recorder and the player in `pc_gpusoft`, and the `--play-scenes` refusals).

