# Which tests can go?

| What could go | Why and what we would lose | Tests | Test lines | Worker seconds per run |
| --- | --- | ---: | ---: | ---: |
| Old function batch runner | MJS now runs the batches. Lose simulated remote waits and fallback. | 113 | 1,063 | 521.442 |
| Old permuter runner | MJS collects the results. Lose the old upload and cleanup protocol. | 111 | 1,060 | 288.298 |
| Old PC build runner | MJS builds the game. Lose the old packing and host recovery checks. | 110 | 1,443 | 36.374 |
| Old pytest runner | The gate uses the new client. Lose old remote setup and cleanup checks. | 14 | 159 | 20.481 |
| Automated decompilation, walk and node setup commands | Retired commands. Lose patch delivery, walk recovery and restart checks. | 78 | 1,274 | 90.302 |
| Remote release runner | Local replay inside MJS replaces it. Lose old capture transfer, build script and cleanup checks. | 5 | 72 | 0.556 |
| One repeated Psy-Q check | Another test already covers touching slots. Lose the shorter second slot example. | 1 | 6 | 0.004 |
| **Total if the old tools go too** | **Keep the shared checks below.** | **432** | **5,077** | **957.457** |

**Read 47 distinct comparisons** covering 44 of 2,506 same-line groups and 46 of 195 similar-body groups. The other 2,462 and 149 respectively had no full review in this pass. Coverage of every file does not establish that all other tests are necessary.

Only **one** cut stands on its own. The other 431 depend on removing obsolete code and moving shared checks first. This leaves 11,584 of 12,016 definitions across 406 files if moves stay in existing files. Nothing is deleted here. Times are the old tests' traced worker cost, about 16.0 worker minutes in total. Totals add displayed rows rounded to milliseconds. No wall-clock saving was measured. Lines count whole deleted files and otherwise decorators through the last statement of each deleted test. Shared fixtures, replacement work and possible further cleanup in mixed files receive no credit.

## What to keep before removing the old runners

MJS 261225-174402-ad744b (whole-suite timing recount) and 261225-171220-3a8170 reused the cases and times from 261225-164508-c9f2dc. Group parameter cases by file and definition, union their project hits and sum all their phases. Of 308 definitions observed inside legacy_main, move nine and retire **299** (3,101 lines, 840.044 seconds). Another 49 cover old helpers, scripts or child processes without a recorded entry hit, including test_functest_farm:1098 which starts legacy_main in a child. Together that gives **348** across the five suites (3,725 lines, 866.595 seconds). No extrapolation from a missing trace.

| Suite | Entered old runner | Retire from those | Retire outside them | Keep or move from entire file | Old tool definition lines |
| --- | ---: | ---: | ---: | ---: | ---: |
| functest_farm | 103 | 100 | 13 | 14 | 1,129 |
| permute_farm | 92 | 87 | 17 | 6 | 948 |
| permute_sweep_matrix | 7 | 7 | 0 | 9 | included above |
| pc_farm_build | 92 | 92 | 18 | 1 | 1,145 |
| gate_pytest_farm | 14 | 13 | 1 | 26 | 350 |

Tool lines count the named definitions reachable only from the old entry in each module, including methods. The count holds back the Remote chain used by the sweep adapter, mem_bytes and FarmError, and excludes job_started referenced across modules. Remove the adapter first. This is a source estimate, excluding module constants, imports and standalone scripts.

These are the **complete retention sets** in the five files by definition line. Retire the complement. Keep the assertions when moving a test, replace old transport with direct helper inputs or a fake MJS result, and strip obsolete assertions. The nine entering the old runner are named explicitly.

* **test_functest_farm**. Move test_completed_rerun_sample_survives_on_a_lower_first_cap (548), test_raising_first_cap_excludes_legacy_and_tagged_timeouts (571) and test_cap_times_let_a_slow_function_pass_that_the_plain_timeout_kills (1235). Feed load_farm_samples and load_farm_estimates completed, timed-out, mixed and missing data. Exercise caps_for via --cap-times. Keep 533 for a poisoned numeric estimate, 787 and 791 as default deadline and missing timing controls using current defaults, 1193 and 1208 for plan balance and limits, 1228 for floor, scaling and ceiling, 1246 for mem_bytes units, 1390,1425,2004 for build provenance and ignored Ninja locks, and 1879 for sanitizer verdict parsing. Drop the old rerun and window policy expectations.
* **test_permute_farm**. Move test_hit_lands_in_the_prepared_folder (239), test_no_output_and_out_dir (254), test_collect_out_dir_and_a_clash_is_labelled_not_overwritten (988), test_a_local_write_failure_keeps_both_remote_run_folders (1300) and test_out_naming_a_file_keeps_the_run_folder_and_exits_2 (1319). Preserve best_of, write_results and write_results_safely, including changed bytes, empty output and write errors. Keep 550 for mjs_parse rejecting a zero duration under the new CLI. permute_sweep.py:1015 uses the shared parse_time helper.
* **test_permute_sweep_matrix**. Retire only fenv tests 102, 117, 127, 146, 185, 196 and 355 (12 cases, 96 lines, 21.595 seconds). These lose submit recovery and terminal cleanup checks in the old client. Keep eight senv tests and the narrowed CITED check.
* **test_pc_farm_build**. Move 1882 to build_rev for environment versus checkout provenance. No shared local helper between the two runners. Keep test_mjs_wire:675,696,739 onward for real worker selection, revision and hash checks.
* **test_gate_pytest_farm**. Move test_pass_fetches_every_shard_and_deletes_the_folder (227) to a normal timing file through load_times and plan. Keep 332 and all definitions starting at or after 438 except 636,648,659,678. Those four test legacy cleanup and exceptions. Keep test_mjs_wire:549,570 for worker and aggregation evidence.

Across the recorded suite only test_permute_farm:988 owns a line of a shared helper alone among the four client suites. It covers the label on conflict in write_results. Outside them, test_mjs_wire.py:534 test_gate_mjs_unavailable_reports_gap_without_starting_work uniquely covers a load_times path. Keep both. Other paths have multiple witnesses, which can still all disappear together. Preserve the retention sets above and the separate portable and MJS wire suites. Old Remote and FarmView also have unique witnesses at test_functest_farm:445,1913,1926. They go only with that code.

### Paid play

KEEP test_jev_play. livewalk.py:886, doorroute.py:744 and lake_damage.py:17 rely on script or press conversion (load_script_file and presses_from_acts). The former jevloop worktree is not evidence of use. Of 224 definitions, **57** (738 lines, 9.580 worker seconds) specifically test the paid client side of play, including key handling, network transport, billing, request logs and shutdown. No paid requests are needed. Keep them while that capability exists because a faulty retry can spend money or expose credentials.

The 57 start at lines 86–137, 180–401, 1181, 1212, 1259, 1310–1437, 1454–1514, 1587, 1735, 1900–2099, 2292 and 2306. The remaining 167 include shared agent decisions and caps, dry runs, mixed isolation (1196), request content from a scripted agent (1133), recording, replay, input cards and backend comparison. They would still have work to do without network play.

## What stays and what can be disconnected

The four clients start in main. Searching tracked files for legacy_main found definitions and synthetic calls, no ordinary caller. The following lists use top-level definitions, with classes including all their methods. They describe one coordinated removal. Deleting these names piecemeal would break other retired runners that import them.

* **Function batches.** RETIRE legacy_main, Cancelled, FarmFull, FarmView, Node, NodeError, Remote, Run, Signals, binary_rev, bump_mem, check_farm_wait, check_tag, env_file, gc, gc_dir, job_active, job_seconds, judge, load_estimates, make_tar, parse, pause, probe_farm, probe_node, q, read_results, rerun_caps, rerun_seconds, rq, run_local, run_prefix, servbot_tag, sha256_file, tag_room, tagged_key, timeout_evidence, wait_queued, window and with_reason. Remove job_started with the old build path. First replace the explicit custom --client fake SSH adapter in permute_sweep.py:188,1031–1037 with the existing MJS interface. It still needs Remote, q and FarmError. KEEP sweep ledger, retry and cancellation tests. Keep FarmError and mem_bytes with SIZE_RE for live error handling and resource validation in other clients.
* **Permuter.** RETIRE legacy_main, Collector, Run, _farm_cpp_line, add_ref_cmd, collect_line, collect_main, farm_compile_sh, fetch_pkg, parse, prune_cmd, read_package, ref_path, refs_dir, sha1_file and toolchain_manifest. Leave caller_missing outside this count. Keep prepared inputs, actual workers, collection and score selection.
* **PC builds.** RETIRE legacy_main, Build, BuildFailed, NoVerdict, _gitlink_blobs, _vcs, expected_members, failed_block, find_zstd, gcc_line, inventory_member, job_script, local_build, local_gcc, major_minor, make_pack, matches_checkout, no_verdict, ok_record, pack_list, pack_matches_head, say, scale_time, snapshot_prov and splat_inputs_at. Release still uses Build and packing until removed below. Keep MJS build provenance, hash verification and explicit backend.
* **Gate.** RETIRE legacy_main, NoVerdict, Run, fast, say and shard_lists. KEEP gate_pytest.sh including its optional MML_FARM=1 classification, plans, retries, revision and result checks. It invokes the current Python entry even in that mode. mjs_checks.sh:106 normally selects 0. Keep the option tests until that separate coordinator policy changes.
* **Whole commands.** RETIRE autodecomp_farm.py and autodecomp_job.py, walk_farm.py and farm_node_setup.sh (1,758 lines together). The first two launchers require opt-in at 783 and 582, setup at 12. No supported direct dispatch needs their patch transport, walk runner or service restart. Remove release_farm.py (196 lines) with them. Its run guard at 118 precedes the call to walk_farm.cue_text at 150. Remove release_check.py's --farm branch at 602–627 including remote --keep-captures and --callmap. Preserve refusals before setup, local capture and call-map tools, charged overlays, canonical census and local replay. In test_release_check remove only 756,790,1043,1055,1118. Rewrite 526 (keep uses_equipment),1150,3010,3031,3117,3181 to use independent YAML or local argv assertions and keep 805 and 1067 as refusal cases. Retain the integer player keys and custom versus canonical distinction even when the serializer goes.

### Transition

Use the definition lines at da3565e097. Remove tools/permute_farm_toolchain.sh (RETIRE) with its only caller, test_toolchain_upload_archive_ships_the_absolute_extern_wrapper. No extra test savings. The other script specific to a removed launcher, tools/autodecomp_job.py, already goes with it.

| File that stays | Edit at removal |
| --- | --- |
| tests/test_permute_sweep_matrix.py | CUT DOWN. Drop the tpf load, pf/ff bindings, fenv and its helpers, update the description. Drop CITED lines 51, 53, 58–60 with test_permute_farm definitions 1536, 1561, 1600, 1629 and 1652. Keep all 13 sweep rows and their existence check. |
| tests/test_unit_stems.py | Drop import 17 and just the ITEM_RE side of pattern equality (41), GOOD matches (46) and BAD refusals (51). Keep pkgcheck.ITEM, both boundary lengths and all five shell comparisons (famverify, permfarm, privelf, payloadcheck, swarm). Six validators remain. |
| tests/test_gitrec_guard.py | Drop both stale allowances, read_receipt in Build (30, one split) and test_main_writes_the_table_and_the_nearmisses (35, three). Keep strict counts everywhere else. |
| tests/test_farm_gate.py | At 41–42, 69 and 81–84 assert absence of the removed launchers, setup script and release module. Keep offline markers and every remaining entry refusal. |
| tests/test_functest_farm.py | Strip fake SSH and Remote machinery. Drop load_estimates and job_seconds checks at 533, rerun assertions at 791 and job_seconds at 1228. Replace bump_mem at 1246. Keep the sanitizer caller check at 1879. |
| tests/test_permute_farm.py | Remove Env, fake upload, cross-test helper import and stale autodecomp comment. Use direct result inputs and mjs_parse as above. |
| tests/test_pc_farm_build.py | Remove fake remote setup including import-time find_zstd and Remote subclass. Keep git_tree for 1882. |
| tests/test_gate_pytest_farm.py | Remove fake Remote subclass and protocol fixtures. Keep shell fakes and classification checks. |
| tests/test_release_check.py | Drop release_farm import, script and serializer references, captures_tail, captures_fixture and archived. Use the six migrations above. |
| tests/test_permute_sweep.py | Keep custom client tests. Feed synthetic status, list and cancel replies through a fixture adapter without Remote. |
| tests/test_permute_sweep_retry.py | Keep retry coverage on the same fixture. |
| tests/test_conftest_env.py | Remove obsolete pfjob fake example at 17. Keep child environment isolation. |
| tests/conftest.py | Remove the three deleted suites from fake opt-in at 17–19. |
| config/gate_pytest.tsv | Drop rows for test_autodecomp_farm, test_farm_node_setup and test_walk_farm. |
| tools/orch/parpy_accept.py | Drop test_autodecomp_farm from the list at 49. |
| tools/families.py | Remove autodecomp_farm from the piece-mode examples at 24. |
| tools/mjs/inventory.py | Keep the historical retirement notice at 80. It launches nothing. |
| tools/permute_sweep.py | Replace Remote at 188 and q at 232 together. Keep ordinary MJS dispatch and isolate the fake client interface. |
| tools/pc/release_check.py | Remove the copy comment at 182 and remote execution above. Refuse --farm even with opt-in. |
| tools/pc/functest_farm.py | Remove the function batch list above and obsolete protocol comments after moving sweep and build users. |
| tools/permute_farm.py | Remove the permuter list and obsolete upload description including toolchain_manifest. |
| tools/pc/pc_farm_build.py | Remove the build list and legacy_main description. |
| tools/orch/gate_pytest_farm.py | Remove the gate list and legacy_main and Remote comments. |
| tests/test_mjs_wire.py | Keep current main entry checks. |
| tests/test_mjs_submit.py | Keep current submission and retry checks. |
| tests/test_functest_portable.py | Keep current main entry checks. |
| tests/test_permute_portable.py | Keep current main entry checks. |
| docs/commands.md | Remove obsolete rows at 214, 254–255 and 272. |
| docs/commands/route.md | Remove walk_farm instructions and test pointer at 22. |
| docs/commands/functions.md | Remove upload and automated decompilation recipes and test pointers at 48–49. |
| docs/commands/orch.md | Remove node setup instructions and test pointer at 36. |
| docs/test-audit.md | Keep this dated decision record including removed names. |
| docs/claims.md | Keep prior claim history. |
| docs/claims-archive.md | Keep archived claims. |
| docs/naming-log/st13.md | Keep the historical walk test reference. |
| docs/hard/hard-m7-farmwalk1.md | Keep historical evidence. |
| docs/hard/hard-m7-sweep83.md | Keep historical evidence. |
| docs/hard/hard-m7-sweep84.md | Keep historical evidence. |
| docs/hard/hard-m7-sweep86.md | Keep historical evidence. |
| docs/hard/hard-m7-sweep87.md | Keep historical evidence. |
| docs/hard/hard-m7-walkstops1.md | Keep historical evidence. |
| docs/hard/hard-m7-cgen1b.md | Keep historical evidence. |
| docs/hard/hard-m7-q35abs1.md | Keep historical evidence. |
| docs/hard/hard-m7-regperm3.md | Keep historical evidence. |

### Other switches and command references

The search included tracked MML_FARM, farm_gate, their imports and the retirement wording in docs/commands.md and its split pages. Keep these separate switches and all their tests for this removal. Any later retirement needs its own caller migration and review. No savings counted.

| Entry | Decision |
| --- | --- |
| Makefile 22–24,578–601, ci_local.sh:122, servbot_farmtest.sh:19 | Consider later retirement of the executable pc-test-farm, pc-test-quick-farm, pc-san-test-farm, pc-farm-build step and old *-farm aliases. Keep rejection before prerequisites, ordinary CI steps and MJS replacements. The old names do not make legacy_main live. |
| san_test.py:543 | Consider later retirement of --functest-farm and associated --functest-local-in-window dispatch. Keep sanitizer MJS/local verdicts and their integration tests. |
| swarm/permfarm.sh:65 | Consider later retirement of FARM_REMOTE, cluster-* and remote-wipe execution with remote-only mocks. Preserve refusal, local settings safety and ledger readers. |
| ci_remote.sh, ci_remote_run.sh, runner_setup.sh | Consider later retirement of direct remote execution together with the configured launch at config/servbot.yaml:144 if removing the runner. Keep verdict recovery and fake-host failure tests until that caller is migrated. The configuration still names the launcher. |
| checksummary.py:352, reportlint.py:4029,4561, mjs/reportlint_entry.py | KEEP historical evidence parsing, opt-in job verification and environment isolation. Old reports still use those names. |
| win/run_remote.py:171, placement, SSH and node-copy switches in MJS clients | KEEP refusals, including the Windows --farm error. Keep inert --local-in-window compatibility while callers pass it. Keep local_window and localslot controls for nonremote use. |
| Other retirement matches | KEEP team layout and exclusion of retired panes, forge-history lint and release manifest checks. The old coder4, mml-automater, discarded route entries and .retired marker describe history or data, not additional dispatchers. |

## The 47 comparisons

Numbers identify lines in same.txt and near.txt, then definition lines in tests/test_NAME.py at the snapshot. KEEP means preserve both assertions and inputs, even if fixtures can be shared. A repeat across parameter cases is listed once.

| Same / near | Name and lines | Decision and difference |
| --- | --- | --- |
| 34 / 43 | release_check 2140,2158,2212 | KEEP separate area 5, area 9 and guidance Flutter facts. |
| 34 / 44 | release_check 2230,2194,2176 | KEEP active Flutter, generator and key 535 records. |
| 34 / 45 | release_check 2320,2248,2266 | KEEP first air, key 534 and roof checkpoints. |
| 34 / 170 | release_check 2086,2122 | KEEP gate and takeoff cards. Either manifest can drift alone. |
| 34 / 171 | release_check 2284,2302 | KEEP boss and console milestones. |
| 182 / 81 | dupes 135,142 | KEEP addiu versus load after lui. |
| 564 / 82 | dupes 223,217 | KEEP gp arithmetic and load opcodes without a high half. |
| 614 / 178 | reportlint_redcheck 134,162 | KEEP clean evidence and failure followed by another result. |
| 651 / 119 | namepreflight 489,544 | KEEP malformed payload and incomplete task/tip schema. |
| 677 / 12 | progress 170,175,180 | KEEP define, undef and octal evaluation. |
| 780 / 88 | farm_node_setup 81,89 | RETIRE with script. Busy and unknown state are different restart hazards. |
| 803 / 104 | keepname 56,60 | KEEP changed type with stable name and unchanged file. |
| 837 / 125 | pc_card_host 411,420 | KEEP save entry and position switch forwarding. |
| 869 / 8 | functest_names 191,115 | KEEP multiline registry attribution and missing body. |
| 927 / 120 | next 556,548 | KEEP closing fence suffix and delimiter length. |
| 940 / 21 | reportlint 3835,3769 | KEEP farm versus sanitizer waiver scope. |
| 950 / 46 | reportlint_tipgates 348,256 | KEEP shell-local setting and explicit bash option or safe command. |
| 1040 / 179 | reportlint_tipfail 99,104 | KEEP ruling without step and step without ruling. |
| 1053 / 48 | trace_report 474,485 | KEEP lowercase hex and escaped control characters. |
| 1074 / 14 | psyq 727,674,685 | KEEP destination change and both addiu and ori call targets. |
| 1211 / 35 | pc_libdecor 62, pc_libusb 34,29 | KEEP each missing package and combined diagnostic. |
| 1254 / 56 | closure 1226,1171 | KEEP host rand binding and separate colliding symbol. |
| 1281 / 73 | devicelint 1746,1751 | KEEP A2 offset and nearby A1 control. |
| 1348 / 101 | inventory 263,256 | KEEP SHL and stage address ranges. |
| 1364 / 61 | compiler_matrix 446,439 | KEEP LOGO fixed G and overlay deduplication. |
| 1447 / 99 | gpscan 260,248 | KEEP swl byte at word start and unaligned span. |
| 1448 / 100 | gpscan 303,314 | KEEP addiu and ori destination propagation. |
| 1500 / 84 | exeinfo 180,173 | KEEP double stride and zero stride. |
| 1546 / 90 | formlint 191,215 | KEEP ordinary and PS1 macro store spellings. |
| 1635 / 57 | commitgate 1233,1220 | KEEP byte-only change and omitted change. |
| 1636 / 24 | compiler_matrix 102,107 | KEEP alignment and bounds failures. |
| 1638 / 58 | compiler_matrix 263,258 | KEEP signed and unsigned compiler switches. |
| 1693 / 108 | lint_baseline 537,529 | KEEP distinct rename allowlists for frenb1fix1 and nameglob2. |
| 1797 / 55 | claimslint_range 458,477 | KEEP parenthetical mention and trailing tag with another task. |
| 1863 / 181 | retro_queue 655,665 | KEEP malformed versus removed classes line. |
| 1897 / 186 | subreclint 228,235 | KEEP opposite signedness with and without a proving load. |
| 2028 / 195 | xdeclcheck 417,426 | KEEP globals and foreign overlay function address. |
| 2054 / 172 | release_check 2720,2710 | KEEP life 64 and door card victory runs. |
| 2157 / 13 | protectlint 103,122 | KEEP named data and whole function scope. |
| 2158 / 13 | protectlint 216,228 | KEEP split delimiter statement and function scope. |
| 2164 / 38 | psyq 67,56 | KEEP zero and nonzero generated offsets. |
| 2165 / 145 | psyq 250,258 | CUT 258. Both test equality at the same interval boundary. |
| 2166 / 146 | psyq 291,283 | KEEP five-byte gap and ordinary fifty-byte span against a size floor. |
| 2172 / 148 | psyq 872,883 | KEEP address formed by addiu and ori for loads. |
| 2450 / 124 | orch_renamemerge 423,415 | KEEP occupied destination and two sources converging. |
| 2478 / 134 | pc_libdecor 139, pc_libusb 68 | KEEP both desktop dependencies and Windows exemptions. |
| 2479,2480 / 135 | pc_libdecor 153, pc_libusb 82 | KEEP independent library requirements across headless and release summaries. |

## The standalone duplicate

In tests/test_psyq.py keep test_resolve_overlaps_accepts_non_overlapping_slots at 250. It passes B before A. Both slots are length ten. At 258 the input is A then B and B has length five. In tools/psyq_detect.py:125–136 both sort to A then B and compare B's start of ten with A's exclusive end of ten. Neither compares against a third interval. The shorter B changes no boundary under test.

In MJS 261225-171738-cc3165 the extracted test and resolver definitions passed unchanged in both orders. Both tests failed in both orders on **each** of five separate faults. Treat touching as overlap, extend the stored end by one, reverse the returned order, drop the last accepted slot, or return accepted slots as rejections. This establishes the tested comparison, not equivalence for arbitrary future policies.

## The earlier fallback recommendation

In tests/test_functest_farm.py retire **both** test_forced_wait_inside_the_window_runs_locally (1632) and test_the_local_fallback_keeps_the_local_timeout_policy (1650) with the old runner. They are already counted. The earlier comparison below explains which one would cover more if the runner stayed. Both force the same wait, run the same arguments and check the result, reason and cleanup. The second also records the timeout while delegating to the real runner.

MJS 261225-164435-2a3dcb ran the two pytest nodes in alternating orders. Both passed before the changes. Each trial changed one statement in `tools/pc/functest_farm.py:run_local` in an isolated checkout.

| Fault | Short test | Kept test |
| --- | --- | --- |
| Replace the stderr reason with unknown | Failed | Failed |
| Omit the reason from the final verdict | Failed | Failed |
| Return 2 despite successful execution | Failed | Failed |
| Label the local result REMOTE | Failed | Failed |
| Pass the batch timeout instead of the local timeout | Passed | Failed, observed 300 instead of 1800 |

The other strict statement subset found by MJS 261225-164333-bc67a0 is unsafe. In test_mjs_datapath.py the longer test creates a corrupt home copy. The shorter one needs the home copy absent. An early return on a missing directory would break only the latter.

## Where the time goes

Keep all ten large suites below, trimming only the retired release cases. The first four rely on the running game. Repeated setup is a better target for separate profiling than removing their input cases.

| File stem | Worker seconds | Coverage to preserve |
| --- | ---: | --- |
| test_menu_keys_live | 26224 | Menu and text input in both control schemes |
| test_pc_skip_prompt | 10371 | On-screen cutscene prompt |
| test_fix_flicker_screen | 6533 | Access to the flicker setting |
| test_bindings_page | 5256 | Editing bindings in the game |
| test_pc_bindings | 3953 | Binding model through the input layer |
| test_release_check | 3670 | Release manifest, replay failures and isolation |
| test_fakematch | 3574 | Marker and revision history enforcement |
| test_options_screen | 3494 | Options pages during play |
| test_team_sh | 2675 | Session startup and recovery |
| test_redux_libcard | 2450 | Memory card probe variants |

## What repeated checks actually protect

* Four Redux launchers look interchangeable on paper. In a disposable checkout, 25 selected cases passed. Making one launcher at a time return success and pass through the ambient no-input switch turned 5 fncov, 6 kernel, 7 libsnd and 7 otmap cases red respectively. Every other module stayed green each time. Sharing fixture code might be worthwhile, but each launcher needs its own invocation.
* In test_closure, the argument and abort-mode cases both run the successful game_run path and check a log. One reads argv and the other reads the environment. Losing either channel would leave the other green.
* In test_compiler_matrix the unrelated-word case protects a word with no relocation. The multiple-relocation case checks two different masks. Identical lines in the masking loop give different guarantees.
* In test_commitorder, master and scratch both bypass the lane gate. A change to the list of recognized branch names can affect just one. In test_gpscan, skipping the first hole would spare the real layout (its first hole ends at the envelope boundary) but break the single interior hole.
* Two names hide earlier definitions. In test_redux_libcd.py the conditional real-log test at line 1045 is repeated at 1272. Removing dead text would save no runtime. In test_shift.py line 2178 hides line 606. Give the first function a distinct name in a separate change to restore three size and tail checks. The later test covers changes to section and input layout.

## How to read the inventory

The snapshot is commit `331befa1beae31ed2a60e215e40fe8a8676fddda`. Each row names a file under tests/. Tests counts Python definitions, including shadowed definitions. A line search for def test_ gives 12,039 because it also sees text inside fixtures. Parameter expansion and skips affect run counts separately. Seconds sum setup, call and teardown on eight pytest workers with tracing enabled. Parallel work overlaps and tracing adds overhead. These figures rank investigation targets and cannot be added to predict elapsed time.

Last command seen gives the most recent successful MJS command match for the named tool in the retained sample. Read YYMMDD-HHMMSS as the job timestamp. A dash means unknown. The 30-day query returned 8,362 records starting December 6. Earlier history, interactive use, indirect invocations and commands inside a job are not reliably dated. A command match alone cannot establish that every step ran. Treat dates as evidence of use subject to these limits. The caller notes below distinguish documented manual entry points from automatic launches.

For each pytest node we recorded project Python paths and line numbers during its run, including Python children that inherited the probe and current test ID. We compared nonempty sets for successful cases with matching assertion kinds (operators and assertion methods, including multiplicity). We also compared function syntax after replacing the test name, simple identifiers, arguments and literal values while retaining literal types, attributes and decorators. Both searches span files. Neither proves equivalence. Native programs, shell commands, isolated interpreters and children that lose the probe can escape tracing. Empty traces never establish a duplicate. No recommendation removes byte identity, function equivalence, game-data safeguards or unique player regression coverage.

MJS 261225-164508-c9f2dc matched all 26,113 collected cases to phase records. Of those, 21,792 produced project Python hits. The 4,321 without hits remain unclassified by line coverage. There were 2,506 repeated line-and-expectation groups (9,072 cases, 2,499 groups within files and 14 crossing files) and 195 normalized syntax groups (480 definitions, 153 within files and 47 crossing files). A group can count in both columns. See the job's work/out/same.txt and near.txt for the candidate lists. The measurement includes one failed call in test_callsitelint.py and 797 skips across setup and call. It is a cost sample, not a green suite. Raw per-node hits and times are in the audit and rest directories of MJS 261225-115142-b5c685 and 261225-140150-fc1071 respectively. Use the first run only for the 158 matching complete files in the second run's collected records.

## Which older tools still have callers?

A launcher tells us how a tool can run. A successful job that names the command gives us a date. Running a test against a fake remote establishes neither recent use nor permission to contact that remote.

| Suite or family | Caller evidence at the audited revision and decision |
| --- | --- |
| team_sh | KEEP. The SessionStart hook in `.claude/settings.json:11` starts `tools/team.sh --background`. A scheduler search misses that path. The tests simulate pane recovery, including the risk of closing another worker’s pane. |
| jev_play | KEEP. See the paid play split and script callers above. |
| Four MJS clients and retired remote tools | See the retirement and migration lists above. |
| farm_gate, farm_placement | KEEP. The Makefile and guarded commands still rely on refusal before preparation. Placement scans the actual tools tree for forbidden host selection. Neither needs a working legacy farm. |
| permute_sweep and its matrix and retry tests | KEEP sweep and retry. CUT DOWN the matrix as above. The documented MJS sweep in `docs/commands/mjs.md:31` resumes from a ledger. Dropping the retry cases risks silently losing failed targets. |
| protonames | KEEP for the manual naming pass in `docs/commands.md:242`. The refusal cases protect against changing the meaning of a declaration. |
| reccensus, elemcensus, interp_census | KEEP for separate record, queued element and camera inventories. See `docs/design-2.0/record-census.md`, `docs/commands/pc.md:50` and `docs/design-2.0/interpolation.md:511`. The merge selector also names the element tests for source changes in `tools/orch/mergetests.py:108`. |
| vk_fbcensus | KEEP for the renderer investigation in `docs/commands/pc.md:115`. Losing a framebuffer dependency can invalidate a rendering decision. |
| r4_* | KEEP for sound reproduction. The manual recipes in `docs/commands.md:188–197,286` cover capture cards, playback, attribution, dry and wet signals, key timing, allocation, echo history, send and origin. The standalone envelope and subtick runs appear in `docs/sound-d9-reverb.md:1756,2324`. Each measures a different part of the audio path. |
| xa_drift_study, lake_damage | KEEP as manual investigations with reproduction commands in `docs/commands.md:172,205`. One protects timing tolerances, the other interprets damage observations from a particular route. |

## Inventory

KEEP outside the reviewed groups is a conservative default. RETIRE requires removing its tool as well. CUT DOWN refers to the exact definition lists above.

| File | What it checks | Tool or part | Tests | Lines | Seconds | Last command seen | Verdict |
| --- | --- | --- | ---: | ---: | ---: | --- | --- |
| test_absrefs.py | Checks abs symbol relocations by type. | tools/absrefs.py | 73 | 1478 | 26.321 | - | KEEP |
| test_actor_pose_matrix.py | The native pose builders must not copy host stack residue to actor RAM. | actor pose matrix | 1 | 61 | 0.564 | - | KEEP |
| test_aim_wiring.py | Check the real tree independently of the synthetic configure_pc fixture. | tools/pc/configure_pc.py | 1 | 16 | 0.37 | 261225-092429-d55141 | KEEP |
| test_autodecomp_farm.py | Checks claims, family selection and patch application for automated decompilation. | tools/autodecomp_farm.py | 44 | 679 | 27.987 | - | RETIRE |
| test_beside10.py | 2.0's settings beside an installed 1.0.1 (m7-testbuild20a): the config readers and writers of 1.0.1, compiled from its commit, and 2.0's run on the same folder, both ways. | tools/pc/beside10.py | 17 | 381 | 7.215 | 261221-220839-372b31 | KEEP |
| test_bindings_page.py | The Key bindings page of the Options screen, played in the running game (docs/pc-options-pages.md, "Key bindings"). | Options screen | 36 | 1646 | 5255.942 | - | KEEP |
| test_bootflow.py | Tests for tools/bootflow.py, built entirely on synthetic fixtures -- no game bytes, no real EXE or overlay data (docs/legal.md). | tools/bootflow.py | 50 | 872 | 0.503 | 261223-032539-228101 | KEEP |
| test_branchclash.py | tools/branchclash.py: the section-level skip rule check, on a throwaway repository. | tools/branchclash.py | 7 | 97 | 0.976 | 261225-105259-ca5a31 | KEEP |
| test_branches.py | Synthetic branch cutover controls: no game data, real Git histories. | tools/branches.py | 13 | 222 | 55.103 | - | KEEP |
| test_branches_servbot.py | Servbot's literal git.base follows config/branches.yaml (m7-cutprep1): the check, the sync and the real tree. | tools/branches.py | 6 | 84 | 0.454 | - | KEEP |
| test_build_arc.py | tools/build_arc.py on synthetic archives (no game data), plus the real archive set's shape. | tools/build_arc.py | 22 | 276 | 2.599 | - | KEEP |
| test_build_redux_patches.py | Checks sourcing the script does not run main. | tools/build_redux.sh | 17 | 546 | 8.327 | - | KEEP |
| test_buildpath.py | Checks the helper judges the spelling. | tools/pc/buildpath.py | 29 | 696 | 60.215 | - | KEEP |
| test_callmap.py | tools/pc/callmap.py on a tiny fixture: two legs, a fake symbol table, one source file (m7-callmap1). | tools/pc/callmap.py | 8 | 322 | 0.851 | - | KEEP |
| test_callsitelint.py | Tests for tools/callsitelint.py. | tools/callsitelint.py | 17 | 605 | 5.108 | - | KEEP |
| test_camera_stores.py | The reviewed TSV is a fixed inventory, never refreshed by the test. | tools/pc/camera_stores.py | 5 | 191 | 24.635 | 261222-232551-398fab | KEEP |
| test_card_image_check.py | Checks expected names sizes and hashes. | tools/pc/card_image_check.py | 38 | 493 | 4.481 | - | KEEP |
| test_cd_check.py | Pure-Python parts of tools/pc/cd_check.py (M6 exit test 3). | tools/pc/cd_check.py | 23 | 303 | 0.602 | - | KEEP |
| test_cfgoverlay.py | tools/cfgoverlay.py (m7-cfgsplit1): a tracked config with an untracked overlay of per-day choices. | tools/cfgoverlay.py | 6 | 96 | 5.169 | 261222-081115-e2867e | KEEP |
| test_chain_table.py | tools/pc/chain_table.py: the release-chain table generated from the manifest (m7-chaintable1). | tools/pc/chain_table.py | 10 | 188 | 22.436 | - | KEEP |
| test_chd_input.py | CHD decoding through the production sector interface, using only generated disc bytes. | tools/pc/build_libchdr.py | 9 | 156 | 59.992 | - | KEEP |
| test_check_hygiene.py | Synthetic Git trees: old hard-log locations fail staged and whole-tree hygiene. | tools/check_hygiene.py | 15 | 266 | 21.08 | 261223-001327-728ad2 | KEEP |
| test_checksummary.py | Checks required checks from the brief. | tools/checksummary.py | 53 | 844 | 19.978 | 261223-210408-d4c6d7 | KEEP |
| test_ci_prune.py | Tests for tools/ci_prune.sh and its call from tools/servbot_farmtest.sh (task m7-ciprune1). | tools/ci_prune.sh | 28 | 758 | 68.382 | - | KEEP |
| test_ci_remote.py | Checks real hosts file is valid. | tools/ci_remote.sh | 38 | 777 | 56.142 | - | KEEP |
| test_ci_slot.py | Exercise the real CI step loop with an open slot fd and no build commands. | tools/ci_local.sh | 3 | 69 | 0.431 | - | KEEP |
| test_claimslint.py | Checks clean table with text after. | tools/claimslint.py | 50 | 713 | 33.562 | 261225-105259-ca5a31 | KEEP |
| test_claimslint_edit.py | Task-local claim edits preserve table boundaries and other lanes' claims. | tools/claimslint.py | 8 | 103 | 1.025 | 261225-105259-ca5a31 | KEEP |
| test_claimslint_range.py | Checks unnamed commit inside own claim is clean. | tools/claimslint.py | 33 | 485 | 26.87 | 261225-105259-ca5a31 | KEEP |
| test_closure.py | Checks archive keeps members with the same name and resolves long names. | tools/pc/closure.py | 78 | 1466 | 25.78 | 261224-212349-78f967 | KEEP |
| test_codesnap.py | Snapshot boundaries and routing, using invented code and a fake scheduler only. | tools/mjs/codesnap.py | 41 | 676 | 2.225 | - | KEEP |
| test_commitgate.py | Verifies that each code commit has a timely successful gate at its own revision. | tools/commitgate.py | 68 | 1474 | 37.663 | 261224-095001-ed8997 | KEEP |
| test_commitorder.py | tools/commitorder.py, the pre-commit check order gate (m7-retrotool25), and tools/mjs/run.py's submission record. | tools/commitorder.py | 45 | 630 | 16.534 | - | KEEP |
| test_compiler_matrix.py | Tests for tools/compiler_matrix.py's masking, object-file extraction and manifest parsing. | tools/compiler_matrix.py | 45 | 614 | 9.396 | - | KEEP |
| test_compilers_config.py | config/compilers.yaml must agree with the gate D1 decision (docs/compiler.md) and with the constants the M2 harness (tools/compiler_matrix.py) used to reach it. | tools/compiler_matrix.py | 33 | 347 | 4.929 | - | KEEP |
| test_configure.py | configure.py: linker-script parsing, pipeline command construction, and config consistency. | tools/mergedeps.py | 109 | 1502 | 352.478 | - | KEEP |
| test_configure_pc.py | tools/pc/configure_pc.py (the PC build's ninja file) and tools/pc/build_sdl3.py (the SDL3 command lines), on scratch trees: no SDL3 build, no network, no matching build. | tools/pc/configure_pc.py | 74 | 1332 | 135.585 | 261225-092429-d55141 | KEEP |
| test_configure_win.py | tools/pc/win/configure_win.py, the Windows build's ninja file (m7-wincfg1): standalone (its own generator edges on its COFF objects, no Linux PC build), and the setup errors. | tools/pc/win/configure_win.py | 7 | 112 | 3.337 | - | KEEP |
| test_conftest_env.py | tests/conftest.py's environment isolation (m7-retrotool16, retro 2026-12-02 #2): a pytest run inside an MJS (or farm) job inherits MJS_* and FARM_* variables. | conftest env | 4 | 47 | 1.904 | - | KEEP |
| test_crosshair_foes.py | The verdict of tools/pc/crosshair_foes.py on small logs written by hand: the game's sphere walk, the shots' tracks, broken logs. | tools/pc/crosshair_foes.py | 75 | 905 | 79.843 | 261223-195251-7d68e2 | KEEP |
| test_crosshair_join.py | The judge of tools/pc/crosshair_join.py on logs made up here: what it must accept, and each fault it must refuse. | tools/pc/crosshair_join.py | 37 | 409 | 3.145 | 261223-152955-65e1be | KEEP |
| test_cutover.py | Checks dry run changes nothing. | tools/orch/cutover.py | 15 | 256 | 12.254 | - | KEEP |
| test_data_check.py | tools/pc/data_check.py (M6 exit test 6) and the C chunk loader and walks against tools/pc/datawalk.py. | tools/pc/data_check.py | 15 | 219 | 0.16 | - | KEEP |
| test_dataclash.py | Synthetic ELF symbol tables only. | tools/dataclash.py | 4 | 75 | 21.707 | - | KEEP |
| test_datawalk.py | Checks fnv1a32 vectors. | tools/pc/datawalk.py | 50 | 783 | 2.761 | - | KEEP |
| test_decompile.py | Locates assembly placeholders and checks decompiler output insertion. | tools/decompile.py | 63 | 928 | 81.466 | - | KEEP |
| test_demotecheck.py | tools/demotecheck.py (m7-demtrip1, m7-demtrip1fix): the demotion tripwire. | tools/demotecheck.py | 29 | 466 | 11.884 | - | KEEP |
| test_devicelint.py | Checks f1 and f2 need their own marker. | tools/devicelint.py | 271 | 2844 | 370.451 | 261225-111544-8ef0ae | KEEP |
| test_diff.py | tools/diff.py: finding the unit of a function, cutting one function out of an object, the verdict and exit codes. | tools/diff.py | 44 | 541 | 45.596 | 261222-085342-0b51bf | KEEP |
| test_diff_jtbl.py | tools/diff.py and tools/reloc_resolve.py: relocations compared by the place they point at. | tools/diff.py | 43 | 567 | 23.462 | 261222-085342-0b51bf | KEEP |
| test_disc.py | tools/disc/cdsector.py (EDC/ECC), patch_image.py and verify.py on synthetic images (no game data), plus a round trip over sectors of the user's image when it is present. | tools/disc/cdsector.py | 37 | 584 | 51.407 | - | KEEP |
| test_doorroute.py | Checks door table decoding and route generation. | tools/pc/doorroute.py | 43 | 517 | 1.443 | 261222-081639-d1e3fd | KEEP |
| test_dualentry.py | Tests for tools/dualentry.py, the lint of rule [M42] (dual entries, PS1_ENTRY_ALIAS). | tools/dualentry.py | 45 | 556 | 31.104 | - | KEEP |
| test_dupes.py | Tests for tools/dupes.py, built entirely on synthetic fixtures -- no game bytes, no real EXE or overlay data (docs/legal.md). | tools/dupes.py | 43 | 629 | 2.829 | - | KEEP |
| test_elemcensus.py | tools/pc/elemcensus.py: the table of every place that queues a shadow, a sprite or a line, and its checks. | tools/pc/elemcensus.py | 9 | 203 | 142.37 | 261224-180451-7e1640 | KEEP |
| test_entryalias.py | Tests for include/entryalias.h, PS1_ENTRY_ALIAS ([M42], docs/dualentry-survey.md): a scratch translation unit through each arm. | tools/maspsx/maspsx.py | 7 | 167 | 3.423 | - | KEEP |
| test_evidence.py | tools/evidence.py: explicit `Evidence:` lines checked against a small probe log (synthetic rows shaped like the jev replay's). | tools/evidence.py | 10 | 145 | 0.951 | - | KEEP |
| test_evidenceonly.py | tools/evidenceonly.py: evidence-only dispositions (SESSLOG-Q2). | tools/evidenceonly.py | 24 | 495 | 6.582 | - | KEEP |
| test_exeinfo.py | Tests for tools/exeinfo.py's header parser, built entirely on a synthetic header (no game data). | tools/exeinfo.py | 16 | 260 | 0.474 | - | KEEP |
| test_expected.py | tools/expected.py and the objdiff side of configure.py: scratch splat configs, target paths, objdiff.json. | tools/expected.py | 13 | 217 | 8.426 | - | KEEP |
| test_extentlint.py | Checks player work byte accessor. | tools/extentlint.py | 87 | 1277 | 546.259 | 261225-111544-8ef0ae | KEEP |
| test_extern_absolute.py | Checks rewrite zeroes only the listed symbols. | tools/extern_absolute.py | 4 | 59 | 0.537 | - | KEEP |
| test_extract_ovl.py | tools/extract_ovl.py on a synthetic archive (no game data), plus the inventory's shape. | tools/extract_ovl.py | 8 | 137 | 0.709 | - | KEEP |
| test_fakematch.py | tools/fakematch.py: the FAKEMATCH marker (user ruling 2026-11-16). | tools/fakematch.py | 174 | 3274 | 3574.489 | 261222-010625-31766b | KEEP |
| test_fakematch_expansion.py | tools/fakematch.py: the macro expansion swap proof (DE2ACC-Q1 (a), user 2026-12-07. | tools/fakematch.py | 9 | 211 | 31.495 | 261222-010625-31766b | KEEP |
| test_fakematch_speed.py | tools/fakematch.py's per-process source-tree cache (m7-fmspeed1): cpp_tree extracts a (commit, source directory) tree once and hands the same tree to later read-only callers. | tools/fakematch.py | 12 | 162 | 2.263 | 261222-010625-31766b | KEEP |
| test_families.py | Tests for tools/families.py on synthetic fixtures: C sources and asm text written here, dupes.Func pieces built by hand. | tools/families.py | 15 | 295 | 32.368 | - | KEEP |
| test_family_apply.py | Checks find definition takes the comment above. | tools/family_apply.py | 21 | 232 | 0.958 | - | KEEP |
| test_farm_gate.py | Retirement controls use synthetic commands only. | tools/farm_gate.py | 10 | 148 | 8.039 | - | KEEP |
| test_farm_node_setup.py | Checks an idle node gets data root and a restart. | tools/farm_node_setup.sh | 4 | 104 | 1.065 | - | RETIRE |
| test_farm_placement.py | Keep farm job placement with the scheduler. | farm placement | 1 | 22 | 0.564 | - | KEEP |
| test_fetch.py | Tests for tools/fetch.py's strip_top_dir archive extraction, built entirely on synthetic in-memory tar archives (no real tool downloads, no game data). | tools/fetch.py | 10 | 212 | 0.681 | - | KEEP |
| test_fieldmacros.py | tools/fieldmacros.py (field-list macros for the lexical struct readers) and tools/recviews.py (the record-view census), m7-rectype1. | tools/fieldmacros.py | 6 | 90 | 0.145 | - | KEEP |
| test_filecut.py | tools/filecut.py: a file cut out of another keeps its moved functions' lint identity in extentlint and xdeclcheck ranges. | tools/filecut.py | 7 | 100 | 16.654 | - | KEEP |
| test_filenames.py | tools/filenames.py: generated names stay within 180 bytes, an input MJS could not copy is refused at submit (m7-toolfix20a). | tools/filenames.py | 67 | 1093 | 50.526 | - | KEEP |
| test_fix_flicker_screen.py | Checks the Fix flicker option in the running game. | Options screen | 9 | 365 | 6533.275 | - | KEEP |
| test_flowreport.py | Checks review ready threshold and disabled. | tools/flowreport.py | 238 | 3761 | 73.83 | - | KEEP |
| test_fnlcensus.py | Checks scan rows come from include asm. | tools/fnlcensus.py | 28 | 561 | 398.349 | - | KEEP |
| test_fnlcensus_job.py | Git-only census submission: guarded inputs, pinned refs and an isolated entry. | tools/mjs/fnlcensus_job.py | 12 | 325 | 752.892 | - | KEEP |
| test_foreign_syntax.py | The shared foreign-syntax corpus run over the tools' number, duration, timestamp and revision parsers (m7-parsercorpus1). | tools/flowreport.py | 18 | 285 | 15.668 | - | KEEP |
| test_forge_census.py | tools/pc/forge_census.py: the forge census's loader listing (m7-pcplay56). | tools/pc/forge_census.py | 6 | 75 | 0.076 | - | KEEP |
| test_formlint.py | Checks narrow local signed one widening. | tools/formlint.py | 83 | 1195 | 380.921 | 261222-012918-d18f35 | KEEP |
| test_frametrace.py | Checks a whole trace validates. | tools/pc/frametrace_pc.py | 24 | 519 | 10.422 | - | KEEP |
| test_fsr1.py | Checks the filter gives what the original shader gives. | fsr1 | 6 | 158 | 32.917 | - | KEEP |
| test_fsr_link.py | The optional game link. | tools/pc/fsr_link.py | 7 | 170 | 1.541 | - | KEEP |
| test_fsr_play.py | Negative controls for the game replay reader. | tools/pc/fsr_play.py | 1 | 53 | 0.202 | 261224-041852-4a4860 | KEEP |
| test_fsr_sdk.py | Checks lock pins the fsr entries and fetch py skips them. | tools/pc/fsr_sdk.py | 69 | 1366 | 652.114 | 261223-095350-9fcd6e | KEEP |
| test_functest_cov.py | tools/pc/functest_cov.py: the command plan (which commands rerun, and where their files go). | tools/pc/functest_cov.py | 6 | 66 | 0.247 | - | KEEP |
| test_functest_farm.py | Exercises batch verdicts, fallback, timeouts, retries and cleanup. | tools/pc/functest_farm.py | 127 | 2024 | 546.26 | - | CUT DOWN |
| test_functest_names.py | tools/pc/functest_names.py: the names pc_functest links by are live functions of the unit they name (m7-renamelint1). | tools/pc/functest_names.py | 16 | 213 | 2.132 | - | KEEP |
| test_functest_par.py | Checks all pass sums checks and functions. | tools/pc/functest_par.py | 59 | 929 | 77.246 | - | KEEP |
| test_functest_portable.py | Synthetic boundaries for binary-only MJS function-test batches. | tools/mjs/portable_code_entry.py | 45 | 1060 | 10.251 | - | KEEP |
| test_functest_select.py | Checks a changed test selects itself and only itself. | tools/pc/functest_select.py | 21 | 311 | 1.234 | - | KEEP |
| test_functest_shrink.py | Checks stage splits debug strips and compresses content named. | tools/pc/functest_mjs.py | 8 | 235 | 7.872 | - | KEEP |
| test_functriage.py | tools/functriage.py: the FUNCTIONAL census, on a throwaway tree. | tools/functriage.py | 20 | 384 | 5.796 | - | KEEP |
| test_game_data.py | F79 producer and entry controls, invented inputs only. | tools/mjs/game_data.py | 7 | 134 | 1.027 | - | KEEP |
| test_gate_portable.py | m7-gatefarm2: a gate's code half (tip/final and the commit gate's code-only job) is a real `--portable` MJS job. | tools/check_hygiene.py | 40 | 987 | 13.519 | 261223-001327-728ad2 | KEEP |
| test_gate_pytest_farm.py | tools/orch/gate_pytest_farm.py against a fake Remote (no network, no farm, no pytest run there): remote shell commands run with `bash -c` here in a temporary runs folder. | tools/orch/gate_pytest_farm.py | 40 | 705 | 104.388 | - | CUT DOWN |
| test_gateasync.py | Synthetic scheduler controls for gate preparation retries and resumable submissions. | tools/mjs/gate.py | 5 | 159 | 0.424 | - | KEEP |
| test_gatecode.py | m7-gatecode1: gate routing onto the code-only route and reusable split snapshots, with invented trees and no MJS job. | tools/mjs/code_entry.py | 69 | 1010 | 104.779 | - | KEEP |
| test_gaterecords.py | Checks green gate verdict records each section pass. | tools/mjs/gate.py | 8 | 277 | 6.934 | - | KEEP |
| test_gatesize2.py | Exercise gate bootstrap and multiprocessing choices without a mirror or game files. | tools/mjs/portable_code.py | 2 | 64 | 0.159 | - | KEEP |
| test_gatesteps.py | Checks a gate red only by accepted steps names them. | tools/gateresult.py | 30 | 595 | 100.98 | - | KEEP |
| test_gatewarn.py | Gate policy through the real bash wrapper, Git histories and retained log readers. | tools/reportlint.py | 9 | 167 | 44.246 | - | KEEP |
| test_gen_overlay_windows.py | Tests for tools/gen_overlay_windows.py -- keeps tools/trace/overlay_windows.lua (the generated, checked-in snapshot Lua reads at runtime) honest against config/overlays.us.yaml. | tools/gen_overlay_windows.py | 3 | 32 | 2.099 | - | KEEP |
| test_gen_ovl_yaml.py | tools/gen_ovl_yaml.py: layout analysis on synthetic payloads, and the committed overlay configs. | tools/gen_ovl_yaml.py | 32 | 452 | 150.232 | 261221-115345-ad1470 | KEEP |
| test_gen_syms.py | tools/pc/gen_syms.py on tiny ELF objects built here with the host assembler (symbol tables only). | tools/pc/gen_syms.py | 18 | 291 | 6.415 | - | KEEP |
| test_gen_syms_scratch.py | Checks the listing response file is managed scratch and removed. | symbol generation | 4 | 95 | 0.087 | 261225-090524-f618f8 | KEEP |
| test_gfx_rows.py | Checks nothing chosen asks no driver. | gfx rows | 21 | 327 | 14.691 | - | KEEP |
| test_gfx_rows_live.py | Checks a player turns it on from a fresh settings file. | Options screen | 18 | 421 | 0.098 | - | KEEP |
| test_gitrec.py | tools/gitrec.py against real git children, and its failing ones (m7-toolfix20a). | tools/gitrec.py | 14 | 162 | 2.251 | - | KEEP |
| test_gitrec_guard.py | No new hand-written tab split of git output in tools/ or tests/ (m7-toolfix20a). | tools/gitrec.py | 7 | 133 | 46.32 | - | KEEP |
| test_glyph_census.py | Invented message tables and tiles only. | tools/glyph_census.py | 5 | 50 | 0.202 | 261223-035032-b34990 | KEEP |
| test_gprobe.py | tools/gprobe.py, the -G tripwire: the compare logic (an identical pair passes). | tools/gprobe.py | 28 | 415 | 42.378 | - | KEEP |
| test_gpscan.py | Tests for tools/gpscan.py, built entirely on synthetic hand-encoded MIPS o32 words (no game bytes) -- same convention as tests/test_exeinfo.py. | tools/gpscan.py | 42 | 548 | 0.67 | - | KEEP |
| test_gpu_run.py | tools/pc/gpu_run.py: which runs of the game count as drawn and shown on the graphics card (made-up logs and programs). | tools/pc/gpu_run.py | 23 | 393 | 20.105 | 261225-104855-2c28cd | KEEP |
| test_group_run.py | Checks a normal exit returns the output and stops a leftover descendant. | tools/pc/group_run.py | 6 | 155 | 8.561 | - | KEEP |
| test_gte_identity.py | The PS1 forms of include/gte.h (docs/pc-port/gte.md, "GTE"). | include/gte.h | 6 | 331 | 5.389 | - | KEEP |
| test_gtelib_check.py | tools/pc/gtelib_check.py (the real-table check of rsin/rcos, `make pc-gtelib`) and the C side it drives, on a synthetic EXE. | tools/pc/gtelib_check.py | 10 | 125 | 3.201 | - | KEEP |
| test_handasm.py | The "hand-written assembly" tier (FM8-R R4, restored by TAIL-Q2 (a) + TAIL-Q2b, user 2026-12-15. | tools/handasm.py | 6 | 137 | 10.098 | - | KEEP |
| test_interp_census.py | Checks camera interpolation inventory against independent fixtures. | tools/pc/interp_census.py | 34 | 744 | 40.391 | - | KEEP |
| test_interp_elements.py | N9 element keys: the synthetic store test, its planted faults, the hook lines and the audit's judgement. | interp elements | 12 | 368 | 14.669 | - | KEEP |
| test_interp_eligible.py | Pure interpolation decisions, with no renderer or game linked. | interp eligible | 2 | 30 | 0.383 | - | KEEP |
| test_interp_history.py | Two draw passes, transform changes and exhaustion of each table. | interp history | 2 | 35 | 1.505 | - | KEEP |
| test_interp_keys.py | Synthetic N8 boundaries and the success paths of the actual pool allocators. | tools/pc/release_check.py | 16 | 508 | 127.506 | - | KEEP |
| test_interp_pace.py | Checks interpolation pacing. | interp pace | 10 | 333 | 17.895 | - | KEEP |
| test_interp_resolve.py | Forward-only twin for the resolver. | interp resolve | 3 | 249 | 51.208 | - | KEEP |
| test_inventory.py | Tests for tools/inventory.py, built entirely on synthetic archives (no game data). | tools/inventory.py | 40 | 507 | 7.402 | - | KEEP |
| test_jev_play.py | Checks play session settings, input recording and error handling. | tools/pc/jev_play.py | 224 | 4284 | 282.874 | - | KEEP |
| test_jev_ramdump.py | pc_game --jev-ramdump (m7-replaydiv1): the raw ps1ram at listed loop tops, for RAM bisections against Redux (docs/hard/hard-m7-replaydiv1.md). | jev ramdump | 4 | 89 | 0.129 | - | KEEP |
| test_keep_invariant.py | The keep invariant (m7-segroute114fix4). | tools/pc/livewalk.py | 11 | 409 | 12.838 | - | KEEP |
| test_keepname.py | tools/keepname.py (m7-retrotool32, retro 2026-12-14 #3): an existing local or parameter renamed outside a [sym] commit. | tools/keepname.py | 24 | 380 | 45.738 | - | KEEP |
| test_lake_damage.py | Synthetic checks for the native-PC Lake observation summary. | tools/pc/lake_damage.py | 3 | 39 | 0.039 | - | KEEP |
| test_ld_rebase.py | tools/ld_rebase.py: splat linker scripts moved to another build tree. | tools/ld_rebase.py | 9 | 94 | 0.618 | - | KEEP |
| test_libcard_check.py | Checks an async calls deliveries reach its wait. | tools/pc/libcard_check.py | 39 | 610 | 116.177 | - | KEEP |
| test_libcard_compare.py | Checks identical sets have no difference. | tools/pc/libcard_compare.py | 8 | 152 | 3.37 | - | KEEP |
| test_libsnd_bgm.py | Checks no recording is a clean skip. | tools/pc/libsnd_bgm.py | 6 | 77 | 0.114 | - | KEEP |
| test_libsnd_check.py | Checks signed takes the low bits as two complement. | tools/pc/libsnd_check.py | 59 | 863 | 9.203 | - | KEEP |
| test_libsnd_live.py | Checks a complete comparison passes and names the counts. | tools/pc/libsnd_live.py | 26 | 538 | 2.963 | - | KEEP |
| test_lint_accepted.py | tools/lint_accepted.py: the exact accepted-findings list of devicelint and fakematch (m7-linttool1fix2, orchestrator 2026-11-22 11:50). | tools/lint_accepted.py | 39 | 996 | 478.148 | 261220-235051-161b3f | KEEP |
| test_lint_accepted_expansion.py | The lint baseline and fakematch's macro expansion swap proof (DE2ACC-Q1 (a), user 2026-12-07. | tools/lint_accepted.py | 6 | 152 | 26.942 | 261220-235051-161b3f | KEEP |
| test_lint_baseline.py | The lint baseline (user 2026-11-26 "Baseline them"). | tools/lint_accepted.py | 69 | 1517 | 213.24 | 261220-235051-161b3f | KEEP |
| test_lintrename.py | Checks devicelint inherits a base finding over a proved rename. | tools/lint_accepted.py | 46 | 785 | 94.92 | 261220-235051-161b3f | KEEP |
| test_livewalk.py | Checks walking replay input and recorded movement. | tools/pc/livewalk.py | 49 | 732 | 2.069 | - | KEEP |
| test_loader_lua_retains_breakpoints.py | Checks every addbreakpoint call is wrapped in keep. | loader lua retains breakpoints | 4 | 64 | 0.149 | - | KEEP |
| test_loader_lua_runtime.py | Checks real script survives gc after setup returns and hooks still fire. | tools/pc/jev_run.py | 48 | 1795 | 0.768 | - | KEEP |
| test_local_window.py | tools/local_window.py: the always-open local window (user 2026-12-01) in which a function-test suite may run on this host. | tools/local_window.py | 5 | 53 | 6.251 | - | KEEP |
| test_lock_aim.py | The judge of tools/pc/lock_aim.py on logs made up here: what it must accept, and each fault it must refuse. | tools/pc/lock_aim.py | 15 | 199 | 0.962 | 261225-052019-7c6b00 | KEEP |
| test_long_drops.py | 2.0 "Drops last longer" (src/pc/features/long_drops.c): the game's own drop handlers run with the option off and on. | tools/pc/drop_trace.py | 5 | 447 | 37.698 | 261225-094639-19e9d9 | KEEP |
| test_maspsx_extern.py | Checks patch is applied. | tools/maspsx/maspsx.py | 16 | 314 | 30.415 | - | KEEP |
| test_maspsx_hilo_load.py | Checks reproducer gets the hilo nop. | tools/maspsx/maspsx.py | 10 | 156 | 61.784 | - | KEEP |
| test_maspsx_old_aspsx.py | Tests for our second patch to the pinned maspsx (tools/maspsx-patches/0002-old-aspsx-negative-offset.patch): a load or store with a numeric offset below -32768 is `li $at. | tools/maspsx/maspsx.py | 4 | 44 | 9.741 | - | KEEP |
| test_mcd_inspect.py | tools/pc/mcd_inspect.py: the card images built from a formula (what the libcard probe's variants start with) and the structural read-back of an image. | tools/pc/mcd_inspect.py | 22 | 343 | 17.791 | - | KEEP |
| test_mcd_ref.py | tools/pc/mcd_ref.py, the reference memory-card image rules (M7 task 19, T2), and the C image core (src/pc/card/mcd.c) against it. | tools/pc/mcd_ref.py | 15 | 706 | 277.742 | - | KEEP |
| test_menu_keys_live.py | A click and the four arrow keys in every menu and text box of the running game, in both control schemes (docs/playing.md). | menu input | 10 | 450 | 26223.983 | - | KEEP |
| test_merge_parts.py | Adversarial merge controller tests. | tools/orch/merge_parts.py | 15 | 317 | 6.586 | - | KEEP |
| test_mergedeps.py | tools/mergedeps.py: combines cpp and gas depfiles into one for ninja. | tools/mergedeps.py | 4 | 34 | 0.049 | - | KEEP |
| test_mergeharden.py | Synthetic regression controls for the four mergeharden1 carried findings. | tools/orch/docunion.py | 7 | 163 | 13.675 | - | KEEP |
| test_mergeloss.py | tools/mergeloss.py: lines a merge dropped, on throwaway repositories whose merge results are written tree by tree. | tools/mergeloss.py | 69 | 732 | 33.768 | 261225-111544-8ef0ae | KEEP |
| test_mergepreflight.py | tools/mergepreflight.py: the route lint over the whole merge range and the release evidence of the tested tip, on a temp git tree. | tools/mergepreflight.py | 19 | 408 | 32.814 | 261224-064020-720301 | KEEP |
| test_mergetests_base.py | Checks a failure the tip adds fails. | tools/orch/mergetip.sh | 51 | 819 | 123.421 | - | KEEP |
| test_mergetests_range.py | `make mergetests-range BASE=<rev>` (m7-harden8 r1, t303): a lane runs the pytest selection tools/orch/mergetests.py makes at the merge on its own tree before STATUS. | tools/orch/mergetests.py | 5 | 97 | 4.378 | 261224-094122-78ea7c | KEEP |
| test_mirrorpush.py | Checks 70 branches are one push and one ref. | tools/mjs/mirrorpush.py | 34 | 608 | 21.729 | - | KEEP |
| test_mjs_contract.py | m7-mjscontract1 (retro 2026-12-13 proposal 1): one fake-MJS contract test for the farm preparation route. | tools/mjs/run.py | 20 | 758 | 6.759 | - | KEEP |
| test_mjs_datapath.py | Checks verified game data selection, fallback and refusal. | tools/mjs/game_data.py | 19 | 236 | 0.335 | - | KEEP |
| test_mjs_entryhang.py | m7-entryhang1: the game entry returns right after its `mjs-entry: exit=` line, whatever the command left behind. | tools/mjs/entry.sh | 15 | 265 | 20.281 | - | KEEP |
| test_mjs_farmfirst.py | The farm-first guard of tools/mjs/run.py (m7-mjsfarmfirst1). | tools/mjs/run.py | 22 | 214 | 0.346 | - | KEEP |
| test_mjs_farmtail.py | m7-farmtail1: the game entry builds on a local filesystem when MJS's scratch is NFS (farm nodes). | tools/mjs/entry.sh | 14 | 140 | 0.332 | - | KEEP |
| test_mjs_gate.py | tools/mjs/gate.py (m7-slmjs1 r1). | tools/mjs/gate.py | 70 | 817 | 4.853 | - | KEEP |
| test_mjs_gpu.py | `tools/mjs/run.py --gpu` (m7-gpujobs20a): the job on the home graphics card. | tools/mjs/run.py | 9 | 114 | 0.423 | - | KEEP |
| test_mjs_homeonly.py | Home-data routing controls: synthetic inputs and fake submission only, no MJS calls. | tools/mjs/run.py | 16 | 260 | 0.49 | - | KEEP |
| test_mjs_layers.py | m7-toollayers1: stable content-addressed tool layers and submodule layers for portable MJS jobs. | tools/mjs/layers.py | 14 | 359 | 1.081 | - | KEEP |
| test_mjs_portable.py | Portable boundary and submission tests, using invented archives and fake MJS only. | tools/mjs/run.py | 16 | 302 | 3.645 | - | KEEP |
| test_mjs_rerunfail.py | m7-rerunfail1: MJS F75 `--rerun-failed` through run.py (every route) and gate.py (every half), synthetic only. | tools/mjs/run.py | 25 | 497 | 0.536 | - | KEEP |
| test_mjs_submit.py | Keyed submission, mirror publication and concurrent helpers on a temporary share. | tools/mjs/run.py | 35 | 786 | 15.943 | - | KEEP |
| test_mjs_verdicts.py | Checks publish names exactly the listed files by hash. | tools/mjs/verdicts.py | 9 | 149 | 0.17 | - | KEEP |
| test_mjs_win.py | tools/pc/win/mjs_win.py: the reused-key message and the script-folder prune (carried row 214 #1/#2). | tools/pc/win/mjs_win.py | 10 | 194 | 0.087 | - | KEEP |
| test_mjs_wire.py | MJS command adapter protocol, synthetic inputs only. | tools/mjs/run.py | 49 | 1005 | 10.882 | - | KEEP |
| test_mjsdefprio.py | m7-mjsdefprio1: every MML MJS submit path carries a non-zero default priority (synthetic only, no MJS job). | tools/mjs/run.py | 13 | 235 | 0.272 | - | KEEP |
| test_mjslog.py | tools/mjslog.py (m7-mirrorpush1 item 5): an ended job's log comes from the share's file (no ssh). | tools/mjslog.py | 7 | 99 | 0.163 | - | KEEP |
| test_mkbrief.py | tools/orch/mkbrief.py brief text (m7-slmjs1 r1). | tools/orch/mkbrief.py | 38 | 676 | 21.769 | - | KEEP |
| test_mml_temp.py | Managed temp directories, with only fake roots and subprocesses. | tools/mml_temp.py | 9 | 207 | 1.554 | 261225-090524-f618f8 | KEEP |
| test_mmlarc.py | Tests for tools/mmlarc.py, built entirely on synthetic archives (no game data). | tools/mmlarc.py | 49 | 574 | 0.88 | - | KEEP |
| test_msmerge.py | tools/orch/msmerge.py: the release manifest merged entry by entry, on small fixture texts and in a temp git tree. | tools/orch/msmerge.py | 12 | 183 | 0.483 | - | KEEP |
| test_namepreflight.py | tools/namepreflight.py: renames against docs/claims.md rows, on throwaway repositories (no game data). | tools/namepreflight.py | 38 | 615 | 12.636 | 261223-043825-21f840 | KEEP |
| test_namepreflight_evidence.py | tools/namepreflight.py --evidence: the stale-claim rule's verdicts on throwaway repositories with a fake Servbot (no game data). | tools/namepreflight.py | 113 | 1812 | 83.734 | 261223-043825-21f840 | KEEP |
| test_namepreflight_job.py | tools/mjs/namepreflight_job.py: namepreflight --evidence as an MJS job (m7-retrotool21), on throwaway repositories and a throwaway share (no game data, no MJS, no Servbot). | tools/mjs/namepreflight_job.py | 15 | 323 | 9.47 | - | KEEP |
| test_namepreflight_manifest.py | Checks manifest lists address names callers fixtures and registry. | tools/namepreflight.py | 65 | 1228 | 50.024 | 261223-043825-21f840 | KEEP |
| test_naming_evidence.py | tools/naming_evidence.py stream walks on synthetic images (m7-namepass44fix2 r1). | tools/naming_evidence.py | 9 | 130 | 0.049 | - | KEEP |
| test_namingsplit.py | Checks split names rows go to their unit under their heading. | tools/namingsplit.py | 34 | 732 | 31.382 | 261222-070758-1a6f07 | KEEP |
| test_native_sound_probe.py | Fail-closed instrumentation anchors and compiled original-mixer capture. | tools/pc/native_sound_probe.py | 2 | 79 | 0.364 | - | KEEP |
| test_next.py | tools/next.py: reading a function's .s, blocking rules, scoring and ranking, the roadmap config, the segment filter and the dupes cache. | tools/next.py | 63 | 773 | 479.864 | - | KEEP |
| test_nullslot.py | Checks which call sites can encounter a null slot. | tools/pc/nullslot.py | 4 | 71 | 0.223 | - | KEEP |
| test_option_table.py | The 2.0 option table (src/pc/features/options/), its config section, --option, and fast loading, the first row in use. | Options screen | 31 | 477 | 13.567 | - | KEEP |
| test_options_live.py | The options of the 2.0 pages, switched in the game's own menus by a player at the keyboard, and what each then does (docs/pc-options-pages.md). | tools/pc/game_run.py | 13 | 413 | 1188.837 | 261224-212349-78f967 | KEEP |
| test_options_menu.py | The options pages' model and drawing (src/pc/features/options/options_menu.c). | options menu | 20 | 307 | 6.942 | - | KEEP |
| test_options_screen.py | The options pages in the running game (src/pc/features/options/options_screen.c). | Options screen | 20 | 558 | 3494.309 | - | KEEP |
| test_orch_answer.py | tools/orch/answer.py: a user answer is saved at once (task m7-sluser1, session-log review 2026-12-07 item 8). | tools/orch/answer.py | 7 | 113 | 1.582 | - | KEEP |
| test_orch_automerge.py | Checks the oldest ready tip is merged and closed. | tools/orch_automerge.py | 53 | 928 | 0.86 | - | KEEP |
| test_orch_batchmerge.py | Checks a batch of three all green lands all each at its own merge commit. | tools/orch_automerge.py | 26 | 454 | 31.442 | - | KEEP |
| test_orch_claimsunion.py | Synthetic claims-union merges: drop exact copied rows, then require claimslint. | tools/branches.py | 8 | 240 | 19.193 | - | KEEP |
| test_orch_docunion.py | Checks two sides appending different sections pass. | tools/orch/docunion.py | 49 | 828 | 37.159 | - | KEEP |
| test_orch_gate_rev.py | Checks gate green names the revision it started on and passes it to the pytest part. | tools/mjs/gate.py | 16 | 310 | 29.57 | - | KEEP |
| test_orch_gatelock.py | The gate lock (m7-gatelock1): tools/orch/gate.sh holds .team/orch/gate.lock and refuses a second gate. | tools/orch_gatelock.py | 4 | 86 | 2.686 | - | KEEP |
| test_orch_helpers.py | Reusable orchestration helpers: synthetic files/repos, no live queue calls. | tools/branches.py | 9 | 241 | 9.075 | - | KEEP |
| test_orch_mergefail.py | m7-mergefail1 (orchestrator 2026-11-27 12:34: git refused decomp's merge, `Your local changes to the following files would be overwritten by merge ..). | tools/orch/mergetip.sh | 5 | 175 | 8.755 | - | KEEP |
| test_orch_mergeguard.py | Checks an open merge is refused and left as it is. | tools/orch/mergetip.sh | 7 | 196 | 10.316 | - | KEEP |
| test_orch_mergetests.py | tools/orch/mergetests.py and its mergetip.sh step (m7-mergetests1, m7-mergetests1fix): the pytest files a merge touches run after `make pc`. | tools/orch/mergetests.py | 85 | 1613 | 225.01 | 261224-094122-78ea7c | KEEP |
| test_orch_mjs.py | Integration checks at the public shell entry points using a synthetic, isolated MJS worker. | tools/orch/mjs_job.py | 15 | 425 | 47.208 | - | KEEP |
| test_orch_regcheck.py | tools/orch/regcheck.py and its step in tools/orch/mergetip.sh (m7-sceneal1): the merged functest registry must hold both sides' registered tests, read from preprocessed text. | tools/orch/regcheck.py | 9 | 181 | 11.183 | - | KEEP |
| test_orch_renamemerge.py | tools/orch/renamemerge.py and its mergetip.sh step (m7-renamemerge1): a conflict that is only the two sides' renames is merged on renamed texts. | tools/orch/renamemerge.py | 42 | 712 | 30.995 | - | KEEP |
| test_orch_status.py | tools/orch/status.py: the orchestrator's one-call digest, on synthetic fixtures (no live Servbot, Herdr or MJS). | tools/orch/status.py | 4 | 74 | 1.32 | - | KEEP |
| test_orch_submodule.py | Exercise the merge and gate entry points with local, synthetic gitlinks. | tools/branches.py | 10 | 357 | 52.219 | - | KEEP |
| test_orch_tipguard.py | tools/orch/tipguard.py (m7-tipguard20a): the command that finds work nobody approved in a tip. | tools/orch/tipguard.py | 47 | 587 | 49.051 | 261223-070348-c713fe | KEEP |
| test_orch_tippick.py | tools/orch/tippick.py (m7-tippick1): build a tip by picking one task's commits onto the base. | tools/orch/tippick.py | 25 | 434 | 18.891 | - | KEEP |
| test_orch_wake.py | tools/orch_wake.py: the orchestrator's zero-token wait, which handles a passed lane-tip test and a tipped APPROVE itself. | tools/orch_wake.py | 50 | 748 | 1.652 | - | KEEP |
| test_orch_wakeloop.py | tools/orch/wakeloop.py: the loop the systemd user units run (task m7-loopfix1), against a fake herdr and fake watcher commands. | tools/orch/wakeloop.py | 14 | 262 | 10.177 | - | KEEP |
| test_orchwatch.py | tools/orch/orchwatch.py, the wake watchdog for a stalled orchestrator (m7-retrotool24): injected clock, fake herdr runner, a tmp orch directory. | tools/orch/orchwatch.py | 11 | 147 | 0.189 | - | KEEP |
| test_overlay_draw_sites.py | Detects projection sites in overlay drawing code. | tools/pc/overlay_draw_sites.py | 1 | 23 | 0.022 | 261223-075350-074638 | KEEP |
| test_ovl_link.py | Checks the defined symbols and the references to the overlay s own functions are prefixed. | tools/pc/ovl_link.py | 10 | 197 | 1.413 | - | KEEP |
| test_ovl_segment_names.py | config/ovl_segment_names.yaml and how tools/gen_ovl_yaml.py applies it (no disc needed). | tools/gen_ovl_yaml.py | 18 | 255 | 25.236 | 261221-115345-ad1470 | KEEP |
| test_ovl_symbols.py | tools/ovl_symbols.py: exporting main.elf's symbols and filtering splat's undefined-symbol scripts. | tools/ovl_symbols.py | 17 | 232 | 0.46 | - | KEEP |
| test_pad_phase_cli.py | CLI tests for `pc_game --pad-phase-trace FILE` (malformed trace and usage errors). | pad phase cli | 5 | 63 | 0.086 | - | KEEP |
| test_pc_app_icon.py | The desktop icon (m7-rel10icon2): white MML1 on a cyan rounded square with transparent corners, drawn by pc_desktop_icon_pixels (src/pc/sdl/app_identity.c). | pc app icon | 3 | 143 | 1.851 | - | KEEP |
| test_pc_bindings.py | The key bindings page's model (src/pc/features/options/bindings.c) through the real input layer: tests/pc_bindings.c has the definition. | pc bindings | 24 | 949 | 3953.081 | - | KEEP |
| test_pc_card_host.py | The memory cards' host side from the outside (M7 task 19, T4). | tools/pc/game_run.py | 39 | 810 | 57.572 | 261224-212349-78f967 | KEEP |
| test_pc_check.py | Checks same named typedef keeps the struct pointer. | tools/pc/pc_check.py | 54 | 682 | 139.51 | - | KEEP |
| test_pc_desktop.py | The launcher's desktop entry (src/pc/launcher/desktop_install.cpp) and its installers: pc_game --install-desktop and tools/pc/install_desktop.py. | tools/pc/install_desktop.py | 13 | 237 | 2.487 | - | KEEP |
| test_pc_dist.py | tools/pc/dist.py (the release archive's allow-list check, its determinism) and tools/pc/notices.py (the link-map classification, the notice cutting) on synthetic inputs. | tools/pc/dist.py | 72 | 1243 | 52.586 | 261225-084655-d64ba2 | KEEP |
| test_pc_farm_build.py | tools/pc/pc_farm_build.py against a fake Remote (no network, no farm, no build): the remote shell commands run with `bash -c` on this machine in a temporary runs folder. | tools/pc/pc_farm_build.py | 111 | 2257 | 36.474 | - | CUT DOWN |
| test_pc_fast_loading.py | Exercise the load boundary and presentation policy with synthetic drive and audio events. | tools/pc/fast_loading.py | 1 | 83 | 0.112 | 261224-093055-6ab522 | KEEP |
| test_pc_flickcap.py | The flicker capture (src/pc/features/flickcap/, pc_game --flicker-log, tools/pc/flicker_report.py). | tools/pc/flicker_report.py | 18 | 340 | 105.562 | 261221-171312-85a7e5 | KEEP |
| test_pc_frame.py | Checks frame capture arguments and process failures. | tools/pc/redux_frame.py | 164 | 2438 | 46.157 | - | KEEP |
| test_pc_framelist.py | The kept frame lists (src/pc/gpu/vk/framelist.c, fed by src/pc/gpu/gpu_select.c). | pc framelist | 9 | 187 | 0.627 | - | KEEP |
| test_pc_glyphs.py | Hardware-free GP0 / input integration. | tools/mmlarc.py | 1 | 114 | 10.441 | - | KEEP |
| test_pc_gpu.py | Checks the gpu test program passes. | pc gpu | 5 | 82 | 12.561 | - | KEEP |
| test_pc_gpuselect.py | Checks the rule of what a skip leaves out is needed as it is. | pc gpuselect | 44 | 800 | 10.368 | - | KEEP |
| test_pc_gpusoft.py | Checks the software gpu test program passes. | pc gpusoft | 14 | 216 | 84.881 | - | KEEP |
| test_pc_libdecor.py | Checks sonames are read from every fdo note. | tools/pc/dist.py | 9 | 170 | 0.134 | 261225-084655-d64ba2 | KEEP |
| test_pc_libusb.py | Checks libusb is required. | tools/pc/dist.py | 8 | 99 | 0.122 | 261225-084655-d64ba2 | KEEP |
| test_pc_loading.py | The start-up "Loading..." text on the real boot (src/pc/gpu/loading.c): pc_game relinked with a probe in place of the window's present. | pc loading | 1 | 135 | 44.441 | - | KEEP |
| test_pc_overlay.py | The 2.0 overlay layer (src/pc/features/overlay/, src/pc/sdl/overlay_sdl.c). | pc overlay | 11 | 690 | 325.23 | - | KEEP |
| test_pc_pacing.py | Exercise the actual SDL pacing code with a synthetic clock and display cost. | pc pacing | 1 | 35 | 2.626 | - | KEEP |
| test_pc_perf.py | Performance CSV accounting and the built game's opt-in output contract. | tools/pc/perf_report.py | 7 | 122 | 1.547 | - | KEEP |
| test_pc_precise.py | The lookup of the exact corners (src/pc/features/precise/lookup.c, told its polygons by src/pc/gpu/gpu_select.c). | tools/pc/precise_check.py | 14 | 271 | 89.498 | 261224-033047-5b9307 | KEEP |
| test_pc_ramhash.py | Checks the sample file holds the python references page hashes. | tools/pc/redux_ramhash.py | 33 | 832 | 2.043 | - | KEEP |
| test_pc_runtime.py | Checks ram views translate to the same byte. | pc runtime | 9 | 188 | 8.752 | - | KEEP |
| test_pc_scaleplay.py | Checks the window shows the scaled image. | tools/pc/gpu_run.py | 19 | 467 | 1.382 | 261225-104855-2c28cd | KEEP |
| test_pc_shutdown.py | Real frontend/audio shutdown with dummy SDL drivers and synthetic frames. | pc shutdown | 3 | 181 | 18.304 | - | KEEP |
| test_pc_skip.py | Skip cutscene (src/pc/features/skip/). | tools/pc/skip_compare.py | 30 | 684 | 240.312 | 261223-113637-472ee0 | KEEP |
| test_pc_skip_prompt.py | The Skip Cutscene prompt on screen (src/pc/features/skip/skip_prompt.c). | tools/pc/skip_prompt_shots.py | 20 | 409 | 10371.145 | 261224-121757-565263 | KEEP |
| test_pc_skip_shop.py | Checks a pass or a prompt that differs is a finding. | tools/pc/skip_shop.py | 6 | 113 | 834.435 | - | KEEP |
| test_pc_smoothedges.py | Checks flat pictures are exact. | tools/pc/smooth_edges.py | 12 | 230 | 0.174 | 261224-051812-8989ab | KEEP |
| test_pc_soak.py | Exercise soak input provenance and release verdict failures without a long run. | tools/pc/soak.py | 13 | 227 | 0.95 | - | KEEP |
| test_pc_steady.py | "Steady models" (src/pc/features/steady_models.c). | tools/pc/steady_check.py | 13 | 302 | 5.325 | 261224-113043-210555 | KEEP |
| test_pc_user.py | Player config/path tests use temporary homes and synthetic text, never a disc. | pc user | 43 | 933 | 24.754 | - | KEEP |
| test_pc_video.py | The PNG writer and the frame output of the video layer (src/pc/gpu/png.c, framedump.c): `build/pc/pc_videotest WORKDIR` writes four files from synthetic pixels (no game data). | pc video | 7 | 144 | 1.648 | - | KEEP |
| test_pc_video_fallback.py | Verify startup retry order and exhaustion against SDL's headless dummy backend. | pc video fallback | 1 | 39 | 0.841 | - | KEEP |
| test_pc_vkpresent.py | The Vulkan presenter (src/pc/gpu/vk/present.c, src/pc/sdl/video_vk.c) through the game's window code on SDL's offscreen driver. | tools/pc/gpu_run.py | 15 | 308 | 0.939 | 261225-104855-2c28cd | KEEP |
| test_permute.py | Checks default jobs is low and an explicit j wins. | tools/permute.py | 75 | 1223 | 125.807 | - | KEEP |
| test_permute_farm.py | Checks permuter result collection, job errors and cleanup. | tools/permute_farm.py | 110 | 1678 | 282.072 | - | CUT DOWN |
| test_permute_portable.py | Portable permuter boundaries: invented objects/packages and fake MJS only. | tools/mjs/run.py | 32 | 679 | 0.811 | - | KEEP |
| test_permute_sweep.py | Checks target pools and sweep execution. | tools/permute_sweep.py | 32 | 900 | 15.629 | - | KEEP |
| test_permute_sweep_matrix.py | Checks cited review cases keep their tests. | tools/permute_sweep.py | 16 | 400 | 23.449 | - | CUT DOWN |
| test_permute_sweep_retry.py | The permuter sweep's failed-job contract (m7-sweepretry1). | tools/permute_sweep.py | 17 | 281 | 14.587 | - | KEEP |
| test_player20_run.py | tools/pc/win/player20_run.py: what it stages for the Windows step and how it judges the step's log (MJS faked). | tools/pc/win/player20_run.py | 6 | 91 | 0.701 | - | KEEP |
| test_player_start_game.py | tests/player_start_game.py plays in a job of its own. | player start game | 3 | 37 | 0.038 | - | KEEP |
| test_playthrough_split.py | Exercise the splitter's merge CLI with synthetic revisions and working trees. | tools/playthrough_split.py | 2 | 155 | 4.004 | - | KEEP |
| test_portable_code_thin.py | m7-thinbundle1: the portable code half's repo bundle is THIN over a content-named base folder (MJS F73). | tools/mjs/layers.py | 16 | 708 | 5.942 | - | KEEP |
| test_portable_pytest_prune.py | tools/mjs/portable_pytest.py: stage receipts, the terminal-state prune and the caller's exits (m7-carrysweep4). | tools/mjs/portable_pytest.py | 31 | 381 | 0.447 | - | KEEP |
| test_portable_scratch.py | m7-scratchwork1: portable entries keep their work tree in MJS's scratch folder ($MJS_SCRATCH, never copied back), not in the job folder MJS copies back. | tools/mjs/portable_entry.sh | 2 | 100 | 0.251 | - | KEEP |
| test_portable_workbase.py | Checks every portable bundle ships the one rule. | tools/mjs/entry.sh | 11 | 296 | 0.835 | - | KEEP |
| test_precise_check.py | tools/pc/precise_check.py: what it reads from a log and when it refuses to judge (its docstring's last paragraph: one test per way a run can leave something out). | tools/pc/precise_check.py | 29 | 349 | 0.696 | 261224-033047-5b9307 | KEEP |
| test_progress.py | tools/progress.py: reading C files for tiers, the function universe, the CSV row. | tools/progress.py | 53 | 614 | 193.781 | - | KEEP |
| test_promotion_forms.py | Synthetic reductions of the fnlstage2, fnlstage3 and fnlstage7 review findings. | tools/devicelint.py | 6 | 104 | 12.966 | 261225-111544-8ef0ae | KEEP |
| test_protectlint.py | tools/protectlint.py and reportlint [X3] (m7-retrotool23 r1, retro 2026-12-06 #3) on a synthetic git repo. | tools/protectlint.py | 15 | 231 | 1.615 | - | KEEP |
| test_protonames.py | tools/protonames.py: prototype parameter names from the definitions (a made-up tree in tmp_path, not the repository). | tools/protonames.py | 61 | 604 | 3.172 | 261220-165728-b46c58 | KEEP |
| test_ps1_macro_identity.py | cc1 identity of the portable forms (docs/PLAN.md section 2.7, conventions C1 and C6). | tools/diff.py | 11 | 842 | 6.881 | 261222-085342-0b51bf | KEEP |
| test_ps1exact.py | Checks the marker in the else arm beside the clean c is accepted. | tools/fakematch.py | 15 | 224 | 4.688 | 261222-010625-31766b | KEEP |
| test_ps1ops_pc.py | Checks pc expansions store the ps1 bytes. | ps1ops pc | 6 | 352 | 0.874 | - | KEEP |
| test_psxexe.py | tools/psxexe.py: header layout, sector padding, ELF input and the CLI. | tools/psxexe.py | 13 | 138 | 0.067 | - | KEEP |
| test_psyq.py | Tests for tools/psyq_sigs.py and tools/psyq_detect.py, built entirely on synthetic fixtures -- no game bytes, no real lab313ru/psx_psyq_signatures data (docs/legal.md). | tools/psyq_sigs.py | 109 | 1413 | 0.466 | - | CUT DOWN |
| test_r4_alloc_input.py | Invented allocator controls. | tools/pc/r4_alloc_input.py | 4 | 89 | 0.111 | - | KEEP |
| test_r4_attrib.py | Known component reconstruction and conservative attribution, without game data. | tools/pc/r4_attrib.py | 4 | 54 | 0.029 | - | KEEP |
| test_r4_dry.py | Diagnostic integrity: exact voice sums and signed, unfitted correlation. | tools/pc/r4_dry.py | 5 | 66 | 0.023 | - | KEEP |
| test_r4_envx_card.py | R-Q3 failure code and decoder tests using invented cards and saves. | tools/pc/r4_envx_card.py | 11 | 279 | 0.135 | - | KEEP |
| test_r4_envx_end.py | Synthetic coverage for the standalone ENVX runner. | tools/pc/r4_envx_end.py | 2 | 66 | 0.021 | - | KEEP |
| test_r4_eon_history.py | Invented controls for the scratch recorder. | tools/pc/r4_eon_history.py | 3 | 72 | 0.13 | - | KEEP |
| test_r4_kon_gap.py | Synthetic clocks only: boundary crossing, half-register routing and refusal controls. | tools/pc/r4_kon_gap.py | 9 | 131 | 0.187 | - | KEEP |
| test_r4_origin.py | Invented observer records. | tools/pc/r4_origin.py | 8 | 97 | 0.072 | - | KEEP |
| test_r4_play.py | R4 runner: isolated playback, protected inputs, and completion evidence. | tools/pc/r4_play.py | 19 | 272 | 0.621 | - | KEEP |
| test_r4_send.py | tools/pc/r4_send.py: the two reverb-send models, the capture's final-mix rebuild and the native replays (m7-r4ref1, m7-r4latch1fix: the production mixer path). | tools/pc/r4_send.py | 8 | 151 | 6.035 | - | KEEP |
| test_r4_subtick_fit.py | Derived group timings only, with no captured logs, RAM, or audio. | tools/pc/r4_subtick_fit.py | 2 | 51 | 0.025 | - | KEEP |
| test_r4_wet.py | Wet diagnostics: omitted EON voices, history indices, and native state replay. | tools/pc/r4_wet.py | 4 | 86 | 0.897 | - | KEEP |
| test_ramhash_compare.py | Checks the shipped exclusion list loads and covers the certain classes. | tools/pc/ramhash_compare.py | 61 | 923 | 42.319 | - | KEEP |
| test_ramhash_mask.py | Checks a malformed entry is a mask error. | tools/pc/ramhash_mask.py | 45 | 845 | 42.662 | - | KEEP |
| test_ramhash_scenario.py | The two ownership scenario controls of the word-mask comparison (ramexcl r3, item 3), composed end to end. | tools/pc/ramhash_compare.py | 6 | 316 | 0.018 | - | KEEP |
| test_rangebase.py | Synthetic lane history for report and gate range selection. | tools/rangebase.py | 6 | 176 | 4.462 | 261225-100141-ec436a | KEEP |
| test_ready_clock.py | Checks a child slower to start than the timeout is still timed from its first word. | tools/pc/frametrace_pc.py | 22 | 359 | 38.068 | - | KEEP |
| test_reccensus.py | Synthetic dispatch, C spellings and fail-closed controls for F04. | tools/reccensus.py | 33 | 504 | 0.477 | 261221-151129-8bf8a8 | KEEP |
| test_recipelint.py | tools/recipelint.py (m7-recipelint1): the 19 cases and the controls of docs/recipelint-spec.md (lane4 3991f91531). | tools/recipelint.py | 37 | 518 | 5.463 | - | KEEP |
| test_redux_chain.py | Release-leg comparison with a fake PC runner and a fake Redux runner. | tools/pc/redux_chain.py | 5 | 165 | 0.114 | - | KEEP |
| test_redux_fncov.py | Checks parse log reads every line kind. | tools/pc/redux_fncov.py | 50 | 604 | 56.934 | - | KEEP |
| test_redux_frame_probe.py | Checks route observes signed state and stops at the requested top. | redux frame probe | 13 | 249 | 0.054 | - | KEEP |
| test_redux_gpucap.py | Checks vram hash is fnv1a. | tools/pc/redux_gpucap.py | 43 | 726 | 106.121 | - | KEEP |
| test_redux_gte.py | Checks instruction encodings are the mips ones. | tools/pc/redux_gte.py | 70 | 1217 | 203.321 | - | KEEP |
| test_redux_gtemat.py | Checks fingerprint matches the lua formula. | tools/pc/redux_gtemat.py | 42 | 659 | 31.71 | - | KEEP |
| test_redux_kernel.py | Checks the sample log parses and is clean. | tools/pc/redux_kernel.py | 59 | 785 | 0.778 | - | KEEP |
| test_redux_libcard.py | Checks memory card probe variants and their output. | tools/pc/redux_libcard.py | 93 | 1531 | 2449.58 | - | KEEP |
| test_redux_libcd.py | Checks parse log steps and events. | tools/pc/redux_libcd.py | 73 | 1326 | 337.211 | - | KEEP |
| test_redux_libgpu.py | Checks parse log steps and events. | tools/pc/redux_libgpu.py | 49 | 567 | 9.695 | - | KEEP |
| test_redux_libsnd.py | Checks parse log calls returns vabs reads and frames. | tools/pc/redux_libsnd.py | 110 | 1537 | 2.981 | - | KEEP |
| test_redux_libsnd_fixtures.py | Checks parse a clean log. | tools/pc/redux_libsnd_fixtures.py | 36 | 583 | 5.648 | - | KEEP |
| test_redux_otmap.py | Checks parse log phases and lines. | tools/pc/redux_otmap.py | 52 | 568 | 1.55 | - | KEEP |
| test_redux_ramhash.py | Checks the python hash is fnv1a over words. | tools/pc/redux_ramhash.py | 75 | 1164 | 24.587 | - | KEEP |
| test_redux_rand.py | Checks step is the formula and the ansi sample for seed 1. | tools/pc/redux_rand.py | 38 | 584 | 144.27 | - | KEEP |
| test_redux_spu_tap.py | Execute the patched Redux writer/mixer on known frames without Redux or game data. | redux spu tap | 7 | 239 | 2.352 | - | KEEP |
| test_redux_vram.py | tools/pc/redux_vram.py and the guest it drives (tools/pc/redux/gpu_player.S): the scene pack, the EXE, the comparison and the images, with no Redux. | tools/pc/redux_vram.py | 43 | 1112 | 170.139 | - | KEEP |
| test_redux_vsync_rotate.py | redux/vsync_rotate.lua, run for real under libluajit with a mocked event bus that leaks the way Redux's does (m7-jevtools, item 4). | redux vsync rotate | 4 | 135 | 0.018 | - | KEEP |
| test_release_check.py | Release manifest/press agreement, false-PASS mutations, isolation, timeout and farm cleanup. | tools/pc/release_check.py | 154 | 3224 | 3669.921 | 261224-215334-3fcade | CUT DOWN |
| test_release_replay.py | Manifest subsets, capture provenance and ownership of the native replay timeout. | tools/pc/win/release_replay.py | 7 | 132 | 79.726 | 261223-143733-a05bfc | KEEP |
| test_relmerge.py | Exercise the automatic manifest resolvers in temporary Git merges. | tools/orch/relmerge.py | 5 | 191 | 10.655 | - | KEEP |
| test_rename.py | tools/rename.py: function / global / file renames through every consumer (a made-up tree in tmp_path, not the repository). | tools/rename.py | 98 | 1355 | 284.982 | 261219-011817-d543c1 | KEEP |
| test_rename_field_skip.py | Checks which field renames must be skipped. | tools/rename.py | 4 | 189 | 1.624 | 261219-011817-d543c1 | KEEP |
| test_rename_proof_matrix.py | Checks rename proof matrix. | tools/fakematch.py | 3 | 294 | 126.45 | 261222-010625-31766b | KEEP |
| test_renamedocs.py | tools/renamedocs.py: references to renamed files in docs/, rewritten once per range (m7-renametool20a). | tools/renamedocs.py | 17 | 255 | 9.736 | 261221-182718-5e9912 | KEEP |
| test_renamescope.py | tools/renamescope.py: a commit of a `Scope: rename-only` task holds identifiers and paths only (m7-renametool20a). | tools/renamescope.py | 26 | 434 | 80.268 | - | KEEP |
| test_renderall.py | The merged Vulkan renderer. | renderall | 2 | 70 | 0.029 | - | KEEP |
| test_report_tree.py | Exercise the review dispatcher boundary with independent Git and argv fixtures. | tools/orch/report_tree.py | 10 | 240 | 13.727 | - | KEEP |
| test_reportfill.py | tools/reportfill.py (m7-reportfill1, user 2026-11-26 item 9.5): a report's mechanical parts from git and the retained runs, in a temp git tree. | tools/reportfill.py | 19 | 270 | 8.528 | 261221-182957-a56695 | KEEP |
| test_reportlint.py | tools/reportlint.py: a report's status line, tested revision, release evidence, the brief's checks and DONE against undone items, in a temp git tree. | tools/reportlint.py | 284 | 4840 | 248.936 | - | KEEP |
| test_reportlint_howto.py | tools/reportlint.py prints one "how to clear" line per finding code (m7-slpre1, sesslog 2026-12-07 item 3). | tools/reportlint.py | 12 | 160 | 1.496 | - | KEEP |
| test_reportlint_inputs.py | reportlint --list-inputs (m7-reportmjs1): the files outside git a lint reads, against the files a real run opens. | tools/mjs/reportlint_job.py | 51 | 1331 | 36.354 | - | KEEP |
| test_reportlint_packet.py | Exercise review-packet preflight and structured retry evidence through reportlint. | tools/reportlint.py | 20 | 374 | 51.456 | - | KEEP |
| test_reportlint_pane.py | tools/reportlint.py [H10] pane exceptions (m7-slmjs1 r1). | tools/reportlint.py | 3 | 73 | 2.533 | - | KEEP |
| test_reportlint_redcheck.py | Checks red or unfinished required check is h11. | tools/reportlint.py | 16 | 221 | 12.155 | - | KEEP |
| test_reportlint_subrec.py | Synthetic [X4] evidence and negative controls. | tools/subreclint.py | 13 | 199 | 4.317 | - | KEEP |
| test_reportlint_tipfail.py | Checks a fail step in the tip gate is a finding. | tools/reportlint.py | 39 | 623 | 16.415 | - | KEEP |
| test_reportlint_tipgates.py | Checks h7 range touching tests or config needs mergetests at tip. | tools/reportlint.py | 34 | 435 | 27.55 | - | KEEP |
| test_retro_log.py | Checks add writes one row with every field. | tools/orch/retro_log.py | 41 | 595 | 2.286 | - | KEEP |
| test_retro_queue.py | Checks adds one task with the exact command. | tools/orch/retro_queue.py | 80 | 1090 | 5.74 | - | KEEP |
| test_reverb_area.py | tools/pc/reverb_area.py (D9 S20) on synthetic work areas made by tools/pc/spu_reverb_ref.py: no game data. | tools/pc/reverb_area.py | 3 | 83 | 12.295 | - | KEEP |
| test_reverb_input.py | Invented capture-format controls. | tools/pc/reverb_input.py | 3 | 55 | 0.31 | - | KEEP |
| test_reverb_parity.py | Synthetic trace format/error controls. | tools/pc/reverb_parity.py | 14 | 200 | 0.945 | - | KEEP |
| test_revlint_job.py | tools/mjs/revlint_job.py: the reviewer range-lint batch, one MJS job per review, collected into a file (m7-revlintbatch1). | tools/mjs/revlint_job.py | 47 | 611 | 6.689 | - | KEEP |
| test_routelint.py | tools/routelint.py: the inherited-forge header line, the end check and the frames bound of route entries, on a small manifest in a temp git tree. | tools/routelint.py | 18 | 384 | 2.249 | 261225-111544-8ef0ae | KEEP |
| test_routesearch.py | tools/pc/routesearch.py: the shared route search (sweep, climb, beam, score, hits, cut, splice), against a toy game in place of pc_game. | tools/pc/routesearch.py | 18 | 318 | 5.158 | - | KEEP |
| test_rowproof.py | Synthetic evidence only. | tools/rowproof.py | 35 | 527 | 1.451 | - | KEEP |
| test_run_remote.py | Windows routing and returned artifacts with an in-memory scheduler. | tools/pc/win/run_remote.py | 13 | 334 | 0.28 | - | KEEP |
| test_run_shoot.py | Run the shared action and attack steps with synthetic pad samples and map parts. | run shoot | 1 | 64 | 8.761 | - | KEEP |
| test_runprune.py | Only synthetic cache trees and scheduler records. | tools/mjs/runprune.py | 12 | 265 | 0.133 | - | KEEP |
| test_san_test.py | tools/pc/san_test.py (the ASan+UBSan run): the pure parts and the setup errors, no sanitizer build needed. | tools/pc/san_test.py | 40 | 775 | 23.746 | - | KEEP |
| test_savesum_check.py | tools/pc/savesum_check.py (docs/pc-card-t9.md, "T9l"): the save image's checksums read off a card image by a model that shares no code with the game. | tools/pc/savesum_check.py | 7 | 145 | 40.323 | - | KEEP |
| test_scale_play.py | tools/pc/scale_play.py: the reading of a run's pass trace (no game, no Vulkan). | tools/pc/scale_play.py | 20 | 311 | 4.47 | - | KEEP |
| test_scene_census.py | Synthetic scene tables and replay endpoints only. | tools/pc/scene_census.py | 6 | 109 | 0.068 | 261223-032539-228101 | KEEP |
| test_seq_build.py | tools/pc/seq_build.py: the synthetic SEQ builder (m7-sndprobe2) round-trips and refuses malformed input. | tools/pc/seq_build.py | 15 | 181 | 0.138 | - | KEEP |
| test_servbot_config.py | Checks the config loads and names only workers. | tools/servbot_ci_remote_check.sh | 46 | 966 | 4.273 | - | KEEP |
| test_session_cycle.py | Tests for tools/session_cycle.py: the orchestrator's end-of-session cycle (/clear, wait, /pickup). | tools/session_cycle.py | 183 | 2533 | 102.125 | - | KEEP |
| test_shift.py | tools/shift.py ld: the shifted link script of main, the trimmed bss source and the manifest. | tools/shift.py | 240 | 3257 | 18.947 | - | KEEP |
| test_signidx.py | tools/pc/signidx.py, the report of signed terms converted into a u32 array index (the P-S6.2 class), on scratch files written here (host gcc, `-Iinclude` only). | tools/pc/signidx.py | 4 | 67 | 0.087 | - | KEEP |
| test_sink_wiring.py | The real tree after a merge: every feature of the renderer package and of 2.0 beside it is still built and still reached. | tools/pc/vk_shadow.py | 26 | 597 | 3.659 | 261223-104451-dbd1ad | KEEP |
| test_smoke.py | tools/smoke.py and redux/boot_smoke.lua: everything that needs no Redux (made-up ELF, fake child processes). | tools/smoke.py | 54 | 755 | 7.046 | - | KEEP |
| test_smooth_edges.py | tools/pc/smooth_edges.py's rules on pictures made here: each rule with the case it must refuse. | tools/pc/smooth_edges.py | 35 | 393 | 1.613 | 261224-051812-8989ab | KEEP |
| test_sound_census.py | Checks sound hook inventory. | tools/sound_census.py | 8 | 87 | 0.062 | - | KEEP |
| test_split_asm.py | Generated asm ownership and pruning, using invented split outputs. | tools/split_asm.py | 1 | 44 | 0.063 | - | KEEP |
| test_split_matrix.py | The ps1-split checker regression matrix (m7-checkhard1, retro 2026-11-20 proposal 1). | tools/fakematch.py | 6 | 671 | 291.008 | 261222-010625-31766b | KEEP |
| test_split_ovl_text.py | tools/split_ovl_text.py: cutting an overlay's text.c along its splat yaml, on invented C (no game code). | tools/split_ovl_text.py | 14 | 282 | 1.786 | - | KEEP |
| test_spu_reverb_ref.py | tools/pc/spu_reverb_ref.py: the committed vector table is its output, and a change to the reference reaches the table. | tools/pc/spu_reverb_ref.py | 3 | 26 | 18.205 | - | KEEP |
| test_ssweep.py | Checks failed generation stops the sweep. | tools/pc/ssweep.sh | 5 | 133 | 1.232 | - | KEEP |
| test_stage_collision.py | Synthetic loaded geometry: aliases, branch selection, wrapping and bounds. | tools/pc/stage_collision.py | 2 | 45 | 0.007 | - | KEEP |
| test_stage_spawns.py | Checks spawn entries doors order and duplicates. | tools/pc/stage_spawns.py | 17 | 347 | 27.098 | 261223-032539-228101 | KEEP |
| test_stagecover.py | Installed-overlay trace folding and stage-coverage provenance. | tools/pc/stagecover.py | 4 | 95 | 4.751 | - | KEEP |
| test_stagedlint.py | tools/stagedlint.py, the pre-commit source lints on staged C (m7-hooklint20a). | tools/stagedlint.py | 49 | 662 | 280.024 | 261222-103031-c3de4f | KEEP |
| test_staleset.py | Tests for tools/orch/staleset.py: the record of what servbot-dispatch loaded, and today's settings against it. | tools/orch/staleset.py | 25 | 542 | 82.491 | - | KEEP |
| test_start_menu_save.py | Exercise the shared menu and save handlers against synthetic PS1 memory. | tools/pc/game_run.py | 1 | 522 | 8.195 | 261224-212349-78f967 | KEEP |
| test_statecmp.py | tools/statecmp.py: state, checkpoint and line summaries of two synthetic captures (no game data). | tools/statecmp.py | 21 | 372 | 1.4 | 261222-051604-6ca8d6 | KEEP |
| test_steady_check.py | Checks the division written out here is the games own. | tools/pc/steady_check.py | 30 | 852 | 1.301 | 261224-113043-210555 | KEEP |
| test_story_card.py | Survey saves: synthetic card bytes, save-layout boundaries and flag side effects. | tools/pc/story_card.py | 19 | 271 | 1.715 | 261223-041112-ef0222 | KEEP |
| test_subreclint.py | tools/subreclint.py: the sub-record typing lint, on a throwaway repository with synthetic C and synthetic opcodes (no game bytes). | tools/subreclint.py | 95 | 1239 | 28.029 | - | KEEP |
| test_symfile.py | tools/symfile.py: splat symbol files as the tools read them (made-up names and addresses, files in tmp_path). | tools/symfile.py | 6 | 64 | 0.646 | - | KEEP |
| test_symmerge.py | Checks both appended is resolved. | tools/orch/symmerge.py | 20 | 343 | 6.051 | - | KEEP |
| test_tablecheck.py | tools/tablecheck.py on invented units: a little-endian MIPS ELF written here (a function, a table, a few instructions) and a C source in a scratch tree. | tools/tablecheck.py | 72 | 1250 | 14.146 | 261225-111544-8ef0ae | KEEP |
| test_tablesum.py | Checks a total row that sums passes and one that does not is named. | tools/tablesum.py | 15 | 224 | 0.389 | - | KEEP |
| test_team_profile.py | tools/team_profile.py: a spec's extra_flags reach Claude panes too (m7-tokstartu1, user 2026-11-26 token savings 9.1). | tools/team_profile.py | 7 | 106 | 1.148 | - | KEEP |
| test_team_sh.py | Checks team startup, reviewer retries and pane recovery. | tools/team.sh | 319 | 5079 | 2674.504 | - | KEEP |
| test_tip_test_check.py | m7-tipverdict1: tools/mjs/tip_test.py check mode exit codes and Servbot result line. | tools/mjs/tip_test.py | 15 | 465 | 0.206 | - | KEEP |
| test_tipprio.py | Synthetic MJS argv and scheduler time, including t918's long build queue. | tools/mjs/suite.py | 4 | 101 | 0.068 | - | KEEP |
| test_tipsplit.py | Checks launch cli forwards queue wait cap. | tools/mjs/tip_test.py | 19 | 227 | 0.223 | - | KEEP |
| test_tool_symbols.py | Verify that game symbols looked up by tools exist in the tree's symbol files and linker script (no disc, seconds only). | tools/pc/stage_spawns.py | 21 | 774 | 17.767 | 261223-032539-228101 | KEEP |
| test_trace_report.py | Tests for tools/trace_report.py, built entirely on synthetic logs and fixtures -- no game data, no real extract/us/disc.xml or config/overlays.us.yaml (docs/legal.md). | tools/trace_report.py | 48 | 929 | 0.458 | - | KEEP |
| test_turn_aim.py | The judge of tools/pc/turn_aim.py on logs made up here: what it must accept, and each fault it must refuse. | tools/pc/turn_aim.py | 17 | 215 | 0.637 | 261224-234642-d82aa1 | KEEP |
| test_unit_stems.py | The overlay-unit validators of the farm and swarm tools accept a descriptive stem, lower_snake, at most 64 characters (m7-filenames1fix1, review finding 2 of m7-filenames1 r1). | tools/swarm/famverify.sh | 5 | 74 | 0.33 | - | KEEP |
| test_untested_functional.py | tools/pc/untested_functional.py: FUNCTIONAL functions and the functional test that covers each (synthetic trees, no game data). | tools/pc/untested_functional.py | 75 | 1217 | 52.858 | - | KEEP |
| test_version20.py | config/pc_version.yaml and tools/pc/version20.py: what the 2.0 build is called and the list of what it holds. | tools/pc/version20.py | 7 | 106 | 0.266 | - | KEEP |
| test_vk_fbcensus.py | Checks the synthetic stream holds each case. | tools/pc/vk_fbcensus.py | 70 | 1071 | 326.548 | 261222-133244-0e7711 | KEEP |
| test_vk_run.py | tools/pc/win/vk_run.py: what it stages for the Windows steps and how it judges their logs (MJS faked), and its PowerShell scripts' text. | tools/pc/win/vk_run.py | 14 | 168 | 0.658 | - | KEEP |
| test_vk_sdk.py | Checks lock pins the vulkan entries and fetch py skips them. | tools/pc/vk_sdk.py | 11 | 257 | 0.503 | 261225-104930-9af670 | KEEP |
| test_vk_shadow.py | tools/pc/vk_shadow.py (the game on the Vulkan renderer and in shadow mode): its judgements on made-up logs, chains and pictures. | tools/pc/vk_shadow.py | 8 | 96 | 0.063 | 261223-104451-dbd1ad | KEEP |
| test_walk_farm.py | Checks walk job reports and recovery of results. | tools/pc/walk_farm.py | 30 | 491 | 61.25 | - | RETIRE |
| test_walkgen.py | Checks reproducible generation of walking inputs. | tools/pc/walkgen.py | 6 | 56 | 0.486 | - | KEEP |
| test_wet_compare.py | tools/pc/wet_compare.py (D9 S20, R4's comparison) on synthetic WAVs: no recording. | tools/pc/wet_compare.py | 27 | 400 | 541.368 | - | KEEP |
| test_win_check.py | tools/pc/win/win_check.sh: the folder on the PC (WIN_DIR) becomes the programs' root with its drive (m7-win20a). | tools/pc/win/win_check.sh | 18 | 202 | 2.697 | - | KEEP |
| test_win_window.py | Desktop jobs own the game and stop only their own launcher child. | tools/pc/win/win_window.py | 1 | 31 | 0.006 | - | KEEP |
| test_windows_lint.py | Synthetic-only controls for the Windows source audit. | tools/pc/windows_lint.py | 5 | 63 | 0.039 | - | KEEP |
| test_wrappers.py | Recognizes single-call wrappers and their callees. | tools/wrappers.py | 18 | 307 | 0.267 | - | KEEP |
| test_xa_check.py | Pure-Python parts of tools/pc/xa_check.py (M6 exit test 4). | tools/pc/xa_check.py | 23 | 408 | 1.055 | - | KEEP |
| test_xa_drift_study.py | Synthetic controls for the S22 clock compensation and unchanged tolerances. | tools/pc/xa_drift_study.py | 4 | 48 | 2.019 | - | KEEP |
| test_xa_ref.py | tools/pc/xa_ref.py on hand-built vectors: no game data (M6 exit test 4). | tools/pc/xa_ref.py | 23 | 365 | 0.665 | - | KEEP |
| test_xdeclcheck.py | Checks cross-file declaration compatibility. | tools/xdeclcheck.py | 69 | 883 | 39.934 | 261225-111544-8ef0ae | KEEP |
