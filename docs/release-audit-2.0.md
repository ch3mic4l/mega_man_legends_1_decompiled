# 2.0 release audit

At `56664824f003e59c07b9d06074b405aa0844b32c` (26 December), **a new save can still strand a player**. Downtown is protected here. Woods and Uptown gained guards later (baa3d62d26). City Hall still needs a refusal (m7-savelocks20b) and recovery for existing cards (m7-saverescue20b). Neither 60 FPS nor temporal upscaling is selectable here.

Read down by player impact. F numbers follow the feature list, Q numbers the December plan §§5a–b, with later answers taking precedence. Defaults assume a fresh interactive install with Vulkan compiled in. Developer runs can start with features off (src/pc/game/pc_main.c:1747, option_table.c:197). Paths below are under src/pc/features unless qualified. O = options/option_table.c, L = src/pc/launcher/launcher.cpp, T = tests. First value shown is the default. O219–229 hides unbuilt settings. Task stems mean mml-m7-…-r1 unless marked. Options pages are **Game**, **Controls** and **Graphics**. Changes apply immediately unless stated.

| Decision | What the player gets and evidence | Verdict |
|---|---|---|
| F13 / SAVE6 ordinary entry, resume at entrance | Game → Save anywhere on, after closing Options. START → Save uses captured entrance. start_menu_save.c:78,128,306 | as decided |
| SAVE7 refuse unsafe saves with reason | Dimmed with e.g. “No safe entrance”, “Battle in progress”. Downtown attack blocked, Woods, Uptown and City Hall still allow stranded Continue. start_menu_save.c:89–117,288,332. City Hall needs m7-savelocks20b for new saves and m7-saverescue20b for old cards | differs |
| Recover saves made during those missions in test5/5.1 | Refusal cannot fix existing cards. No recovery in the entrance restore path (start_menu_save.c:128, T/test_start_menu_save.py:114). Downtown saverescue20afix1, Woods, Uptown and City Hall m7-saverescue20b (City Hall refusal separately in m7-savelocks20b) | in work |
| SAVE8 preserve save point position | Only menu saves repack the position. start_menu_save.c:128–156 | as decided |
| F15 / SAVE1 separate cards even with Save off | Missing active slots seed their own -2.0.mcd. Old files stay untouched. src/pc/card/card_host.c:1005–1065,1156, src/pc/cardtest/host_test.c:2009 | as decided |
| SAVE5 import time and mark both views | Old passes × 1000/30 ms, “(imported)” on list and finish. play_timer.c:44, timer_display.c:42–59, T/pc_timer_display.c:115,140 | as decided |
| Keep settings across upgrades | config-2.0.ini wins over config.ini. Seed only if absent. Parser and paths unchanged since test5. src/pc/game/user_paths.c:55, settings/settings_import.c:53–112, T/test_beside10.py:345–438 | as decided |
| F14 / SAVE2 both times at finish | Game → Play timer on. “Real time” HH:MM:SS beside original at finish and in START, “Play time” on save/load, hidden in play. O129, timer_display.c:42–62 | as decided |
| SAVE3 roll back on death/quit | Saved value restored on quit or Continue. play_timer.c:55–90 | as decided |
| SAVE4 + skip Q2 count menu and actual skip time, exclude loading | Elapsed clock, CD and file masks overlap safely. No menu stop or write to original counter. play_timer.c:27,65–76 | as decided |
| F25 pause on lost focus | Switching windows clears input without pausing. src/pc/sdl/video.c:344. focuspause20afix1 | in work |
| F08 keep both schemes | Controls → Control scheme defaults to “2.0 (mouse and stick aim)”, also “1.0 (original)”, on leaving Options. O26,73 | as decided |
| F05 / CTL1 manual aim, held lock | Mouse crosshair hits nearer enemy, hold RMB to face target, controller lock starts level, mouse retains manual aim. aim/aim.c:86–168, T/test_crosshair_foes.py:895, T/test_turn_aim.py:114 | as decided |
| F05 free mouse on title | Captured in play only with scheme 2.0. T/test_title_mouse.py:195,377 | as decided |
| LOCKUP first enemy with controller | Lock shot height corrected since test5. 9ff5b8b884, T/test_lock_aim.py:54,88. Extra boss coverage in bosses20afix1 | as decided |
| CTL2 keep follow camera | Turn the player, no free orbit. aim/aim.c:86–140 | as decided |
| CTL4 vertical aim only | Y changes pitch, no free walking look. aim/aim.c:86–140 | as decided |
| F06 stick aim and tuning | Controls → Mouse sensitivity and Stick sensitivity both 5/10, Invert right stick off, in 2.0. O75–79, input/input.c:137–180 | as decided |
| CROSSPAD mark while aiming on stick | Mouse gate at aim/aim.c:164 excludes stick. padcross20afix1 | in work |
| CROSSHAIR-OPTS adjustable sight | Controls → Crosshair color White, Crosshair size 4/10, Crosshair opacity 100%, in 2.0. O53–70,81–85 | as decided |
| F07 / CTL5 reassign even left click | Fire in play, OK/mash in menus and talk. Controls → Key bindings covers keys, mouse and pad. O89, T/test_bindings_page.py:575,638,706 | as decided |
| F09 / CTL3 mobile buster in either scheme | Game → Run and shoot on after closing Options. Specials still stop movement. O122, run_shoot.c:64 | as decided |
| F10 / CTL6 own art and bound names | Controls → Button pictures Auto, YBAX, XABY, △○×□. Full key names replace tiny caps. O28,87, glyphs.c:79,135,220, design-2.0/glyphs.md:241 | as decided |
| Glyph wording | Start, Select and directional wording retained as agreed. design-2.0/glyphs.md:249. No complete affected tutorial list established | as decided |
| F23 Escape backs out, confirm quit | START → Quit game, title Escape/Select asks too. Window close still exits. T/test_options_live.py:274,313,369 | as decided |
| F03 game-style pages, both menus | Title and START → Options, L2/R2 pages. Display, Scaling, Filter shared with launcher. T/test_options_live.py:101, src/pc/game/pc_main.c:434 | as decided |
| OPTBACK darker interior even on exit | T/test_options_live.py:418 checks each pass | as decided |
| F11 / Q3 prompt before skip | Game → Skip cutscenes on. Start alone skips the New Game opening. In other skippable scenes press Start then hold OK three seconds. Shops excluded. Fast path mutes and fades back (docs/pc-skip.md:28). O131, skip/skip.c:165–209 | as decided |
| Q6 visible hold progress | Lower right ring and bound button, avoids overlap. skip/skip_prompt.c:100–145 | as decided |
| Q7 stop for choice then resume | skip/skip.c:247–314, T/test_pc_skip.py:336 | as decided |
| Q1/Q1b prove both routes, allow counter/RNG differences only | Fast unseen and muted on first view. Seen bit alone enables native skip except 06/13. No positive replay list. m7-skipseen20a. skip/skip.c:125, skip/skip_scenes.c:5, design-2.0/scene-census.md:6–11. Unknown coverage ≠ observed loss | differs |
| F12 / Q8 finish then advance ordinary text everywhere | Game → Mash through text on, including shops and talk, excludes choices, names and numbers. O134, mash_text.c:7–38 | as decided |
| Q4 interrupt voice | Mash cuts line, no extra toggle. mash_text.c:7–38, docs/pc-skip.md:28 | as decided |
| Q5 four faces and bound OK only | Rising presses, no Start/directions/shoulders by default. mash_text.c:7–38 | as decided |
| F21 shorten waits | Game → Fast loading on from next load. O124, fast_loading.c:17 | as decided |
| F24 double drop lifetime | Game → Drops last longer on. Shards and life cubes get twice the resting and blinking time, can yield early under pool pressure. O137, long_drops.c:3–25 | as decided |
| F20 / FLICKER on for all new players | Graphics → Fix flicker follows renderer, **off** on Original. m7-flickdef20a. O110, fix_flicker/fix_flicker.c:8–25. Dec 25 supersedes GPU3 and the feature list | differs |
| Door and post-boss flashes | Switch fixes off-screen wrap in both scenes. Other shade changes unclassified. T/test_fix_flicker_screen.py, design-2.0/flicker.md:159–175 | as decided |
| F16 optional GPU | Graphics → Renderer Original, High resolution on restart, fallback with reason. O95, renderer_opt.c, T/test_options_menu.py:177 | as decided |
| F17 switch display live | Graphics → Display Windowed / Full screen, F11. Launcher Fullscreen, Window scale 2, Monitor 0 primary. O93, L677–713 | as decided |
| F17 render at chosen size | Graphics → Resolution Original (320x240), 2/3/4/6/8× or Display on High. O33–37,98, render_scale.c:27 | as decided |
| F16 keep speed at 3–4× | Slow cases remain at BASE. speed4x20a-r2, design-2.0/scale-play.md:148–155. No blanket 8× speed claim | in work |
| GPU2 keep 2D sharp | Text and menus composed after enlargement (129f7ee5b1). Verify again with each new temporal path | as decided |
| F03 share Scaling | Graphics → Scaling 4:3, Whole multiples, Stretch match launcher Fit 4:3, Integer scale, Stretch. O47,117, L703 | as decided |
| F03 share Filter | Graphics → Filter Sharp / Smooth match Nearest / Linear. O50,119, L677–713. FSR can override | as decided |
| F22 optional smoothing | Graphics → Smooth edges off, High through 4×, compatible with FSR 1. O100, smooth_edges.c:34, T/test_options_menu.py:242 | as decided |
| Reduce model jitter | Graphics → Steady models off, High at 2× or above or at Original resolution with Smooth edges on (scale × shrink ≥ 2). O114, steady_models.c:147–152, T/test_pc_steady.py | as decided |
| F18 spatial scaler | Graphics → Upscaler Off / FSR 1 on either renderer when enlarging both axes. O38–41,103, design-2.0/scale-play.md:150 | as decided |
| GPU1 real GPU trial | SDK 3.1.6 synthetic 320×240 → 640×480 on 5080. design-2.0/upscalers-plan.md:239,301 | as decided |
| F18b FSR 2.3, grey unsupported with reason | Hidden even with High. fsroption20afix2 and motionvec20afix1 cover selection and motion only. O41,105, upscale/upscale.cpp | in work |
| F18c FSR 3.1 | Hidden too. Same tasks. SDK and depth alone cannot upscale play. O42, design-2.0/upscalers-plan.md:233–251 | in work |
| One selector and quality in game and launcher | Upscaler quality hidden, no launcher choice. O105, L677–713. fsroption20afix2 | in work |
| GPU4 exclude DLSS and FSR 4 | Neither listed. O38–42 | as decided |
| F19 / GPU5 interpolate drawing only | 30 logic passes/s. Between pictures and sky exist, even delivery pending. interp/between.c, backdrop.c, T/test_interp_pace.py:151, pace60x20afix1 | in work |
| GPU5b explain 30 logic, offer 30/60 | Frame rate hidden. “30 FPS (original)” / “60 FPS” placeholder says only “The game keeps its speed.” O46,107 | missing |
| F01 / FOUND1,3 integrate once then freeze | 1.0.1 brought across (9997f8d6fb). Separately approved Windows crash fix 0fc211e26b for 1.0.3. Hooks stay on development branch | as decided |
| FOUND4 abandon global 1.0 switch and replay | Individual options only, no all-off guarantee. T/test_option_table.py:27–54 | as decided |
| F04 / FOUND7 census before approved typing | design-2.0/record-census.md. No general rewrite required | as decided |
| FOUND2 / MERGECAP green before publication | All tests per merge since 92fb0a5e2e. Push only green, never force. No push inferred from a local build | as decided |
| TESTCUT retire only audited set | Retired runners and 432 tests removed (bb1e8e1ad8) | as decided |
| Test5 instead of Beta, then REL103 / REL51 | Separate 1.0.3 and lock-fix test5.1 downloads. BASE still identifies as 2.0-test5 (config/pc_version.yaml:7) | as decided |
| TEST52 last preview before final | Require Downtown, Woods and Uptown guards plus City Hall refusal (m7-savelocks20b), Downtown recovery and Woods, Uptown and City Hall recovery (m7-saverescue20b). Set 2.0-test5.2, restore clean Windows Vulkan packaging (m7-relprep52b) and pass tests on both platforms | missing |

## Must be done before 2.0

1. **More** — Protect Downtown, Woods, Uptown and City Hall and recover affected test5 and test5.1 saves. Prove each mission can finish after Continue, including saves either side of the refusal window. Test Woods before and after the kill (flag 0x604 survives Continue), and walk from Uptown 25.0 to 25.1 to trigger scene 41.

   At City Hall (6.2), START allows Save for 31 passes after the last machine dies, with 0x626 set and 0x640 clear. If all three small machines were shot and the hall burnt, Continue can strand the player. The test used probe-set flags for the three kills (place61520a). Check the refusal (m7-savelocks20b) and old cards (m7-saverescue20b), including a winnable control. Complete TEST52 above before final release.

   **A day** — Prove native skips on seen routes or restrict them to proven cases (m7-skipseen20a). Compare both methods through the next playable state for flags, items, money, chapter and stage request (tools/pc/skip_compare.py, including choices and sound restart).
2. **A day** — Finish focus pause and stick crosshair. Check high-resolution pause redraw, resume, held inputs with pause off, stick sight on the map and special shots. Verify boss hits with vertical aim before and during lock and on reacquisition (bosses20afix1, including Juno and Clozer). **Small** — Default Fix flicker on even after renderer fallback, respecting saved Off (m7-flickdef20a).
3. **More** — Finish 60 FPS selection, pacing, 3–4× speed and both temporal scalers. Check launcher and game agree on support, keep help visible and show the reason once even with an unsupported saved version (fsroption20afix2). Draw a replacement picture on failure. Check history after scale changes and loader lifetime with two devices. Check motion, disocclusion, cuts, HUD and real frame times with actual Linux and Windows GPUs, including 960×720. Check fades and the outdoor HUD over sky, moving pixels in scripted scenes and intermediate frames with each weapon. Test Original fallback.
4. **Small** — Give final builds a release identity. Quote `'2.0'` in config/pc_version.yaml, remove preview wording from version/version.h:10 (launcher, game, startup), tools/pc/dist.py:159,243 (both README-FIRST files, “so far” and placeholder advice too). Update tests/test_version20.py:114, tools/pc/beside10.py:84 and tools/pc/win/player20.ps1:91 which expect “test build”.
5. **Small** — Correct both readmes and generated features. Drop “plays as 1.0” and “once, on its first start” (later activation of card 2). Correct the promise of restoring pre-lock pitch for gamepads (aim/aim.c:86–94 levels it). Keep the saved Lock-On warning (docs/playing.md:289) and explain that losing a target while holding controller lock levels the shot. Correct graphics.steady_models in config/pc_version.yaml to include Original resolution with Smooth edges on under High resolution. Explain save refusals, actual flicker default and installed features only. Qualify mouse OK for rebound 1.0 inputs (input/input.c:66–76). Say drops *can* last twice as long after landing, Steady models *reduces* wobble (clipping remains), and distinguish launcher Advanced → Renderer (SDL driver, auto) from Graphics → Renderer. Keep the two scheme names and timing hints.

   Checked O25–137 including per-choice help and hidden rows against T/test_option_table.py:379. No prohibited brand names or unbuilt choices offered there. Launcher Disc/Browse, Audio latency 0 (backend) and volume 100%, Controls capture/reset, Memory cards including optional second, Skip launcher off and display labels agree with L578,677–713,773,809,857–890 and src/pc/game/user_config.c:96. No temporal feature promised by the current README list.
6. **More** — Repeat the [tag checklist](building-from-your-disc.md#release-checklist) at each clean candidate SHA. Two independent fresh Linux clones, pinned tools/submodules, own disc, provenance and history review. Run check, pc-check, hygiene, range lints, tool tests, full pc-test and pc-san-test through MJS. Automated release-check includes launcher, ImGui notice and charged milestone replays. Keep timed JSON and logs, investigate warnings. Also check interactive defaults outside the tree, launcher to ruin, controls, pictures, sound/listening, save, restart, Continue and window close. Listen through a voiced skip and a fast door load for stale audio or clicks on return. Dummy replays cannot judge these.

   **Wait for m7-pairsdist20a** before 2.0. Require the new defaults and option pairs including the new renderer. Record which routes actually ran with it. A door run alone says nothing about other routes with those settings.
7. **A day** — Repeat [packaging and proof](release-audit-1.0.md#release-procedure) with 2.0 tags. [dist-linux and dist-windows](commands/release.md) automate map relink, version, path, ELF/glibc and SDL dependencies or PE checks, exact four members, licence texts and SHA sidecars. Review both lists against link maps and [legal](legal.md). Only the release executable, LICENSE, README-FIRST and THIRD_PARTY_NOTICES. No disc data, SDK, DLL or build paths.

   Compared all four checksum-verified 1.0.3 and test5.1 downloads (MJS 261226-125145-ac155e). Both preview notices add FSR 1 and Vulkan-Headers (MIT each). The system Vulkan loader is opened at runtime. Neither ships the loader, shader compiler or Mesa. Both retain SDL3, ImGui, libchdr, lzma, miniz, zstd, GCC runtime and platform notices (glibc or MinGW). Neither lists FidelityFX SDK or its additional miniz 3.0.2. Both MIT notices become required when linking that kit. Check both package builds enable MML_VK=1 and, for temporal support, MML_FSR=1. Use only its MIT-listed subset. tools/pc/notices.py:424–433,477–537 generates sections and dist.py:117–140 checks markers and hashes. Final archives still need inspection.
8. **Small** — Repair the clean Windows build before test5.2 (m7-relprep52b). At BASE, make dist-windows with MML_VK=1 fails on missing depth_prim_vert.spv.h. Generate both depth shaders with -DDEPTH_PICTURE in the Windows build (tools/pc/win/configure_win.py:182–185). Repeat packaging and startup without copied Linux headers. The separate rehearsal at ed3ebadce7 built both archives. Verify the exact candidate again.
9. **A day** — Windows half done on test5.2 (m7-winpack20a, [results](pc-windows.md)); after `make win` and before packaging the final candidate, run `.venv/bin/python tools/pc/win/player20_run.py --dir 'C:\MML1\mml-release' --exe build/win/release/pc_game.exe` with the disc and require `player20: PASS (74 checks, 0 failed)`. Then repeat the separate package check with `tools/pc/win/player20_run.py --package` ([commands](commands/release.md)). Unpack outside checkout with clean homes. Run README two-frame smoke and Linux boot-title, native Windows MJS zip proof (300-pass hash against Linux) and Windows route replay. Exercise beside10 and player20 with 1.0.3, Unicode paths, populated import and preserved preview choices. In test5.1 Options select High resolution, 3×, scheme 2.0, a sensitivity and a binding. Start each new package in the same profile and verify rendering and controls in play. An unchanged INI alone cannot show that the game applied them. State the required glibc version on the download page (2.38 in the rehearsal). Publish notes with revision, requirements, limitations and hashes only after approval. Download again and check both sums.

## Can wait

- **Small** — Clarify the wheel abbreviations Whup and Whdn and check shop button pictures with a controller. Check Escape in item and parts lists, number entry and questions without Cancel. No failed player action established in these cases.
- **A day** — Capture a resting drop at 1×, 2× and 4×. The joined walk missed its picture. Recheck stacked translucent edges if visible in play.
- **More** — Investigate remaining shade, flight and wall changes, console wrap evidence, clipped edges and perspective texturing. Avoid promising every flicker or wobble is gone.
- **A day** — Check tutorial wording that names directions literally after rebinding.
- **More** — Additional record typing on demand with approval, late mouse sampling and shader variants if measurements justify them. No global 1.0 mode or DLSS work.

## Question for the user

- **Small** — After test5.2 and the checks above, may the orchestrator publish the exact Linux and Windows 2.0 candidates? Recommend waiting for the save recovery and graphics evidence before asking for that approval.
