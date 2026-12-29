## Build and test

```
make            # first: the PC build reads the matching build's unit settings and symbol table
make tools      # first time: also unpacks the pinned SDL3 source to bin/sdl3-src (tools/tools.lock, `sdl3-src`)
make pc         # configure_pc.py -> build/pc/build.ninja, then `nice -n 19 ninja -j16` (SDL3 first time: minutes)
make pc-test    # make pc, then build/pc/pc_selftest, pc_gputest, pc_gpusoft, pc_gtetest and pc_cdtest (one summary line each: `pc-selftest: PASS (N checks; ...)`,
                # `pc-gputest: PASS (N checks; ...)`, `pc-gpusoft: PASS (N checks)` after a `pc-gpusoft: scene VRAM hash 0x...` line, `pc-gtetest: ...`,
                # `pc-cdtest: PASS (N checks; ...)`; exit 0/1); since task 10 also `pc_xatest`, `pc_xaplay --dummy`, `pc_padtest` and `pc_padinput` ("Clock and pad"), and since task 11 `pc_datatest` (`pc-datatest: PASS (N checks)`; `docs/pc-data-model.md`, "The C walk and the chunk-load test"), since M7 `pc_threadtest` (`pc-threadtest: PASS (N checks; ...)`; "Kernel and events") and `pc_libgtetest` (`pc-libgtetest: PASS (N checks)`; "libgte set-up and libsys") and `pc_sndtest` (`pc-sndtest: PASS (N checks)`; "libsnd/libspu stubs") and `pc_sputest` (`pc-sputest: PASS (N checks)`; "Software SPU (D9)") and `pc_videotest` (`pc-videotest: PASS (N checks; ...)`; "Video") and `pc_functest` (`pc-functest: PASS (N checks, M function(s))`; "FUNCTIONAL equivalence tests")
make pc-game DUMP="300 600"  # also writes the display area at those vblanks as build/pc/frames/vblank<N>.png ("Video"); `pc_game --window` (by hand) opens the SDL3 window
make pc-cd      # M6 exit test 3 (needs make extract and make): ROCK_NEO.EXE through the CD HLE ("CD layer"); last line `pc-cd: PASS (...)`
make pc-data    # M6 exit test 6 (needs make extract and make): archives read from the disc image, chunks loaded into ps1ram, C walks equal datawalk.py (`docs/pc-data-model.md`, "The C walk and the chunk-load test"); last line `pc-data: PASS (...)`
make pc-libsnd  # needs build/pc/libsnd/libsnd.json (tools/pc/redux_libsnd.py, make redux): the libsnd/libspu stubs against the original's recorded returns ("libsnd/libspu stubs"); last line `pc-libsnd: PASS (...)`
make pc-gtelib  # needs make extract and make: rsin/rcos with ROCK_NEO.EXE's text in ps1ram against a reference read from the extracted EXE's table ("libgte set-up and libsys"); last line `pc-gtelib: PASS (...)`
make pc-san     # the same build with ASan+UBSan in build/pc-san/ (`configure_pc.py --sanitize`; "Sanitizers"; SDL3 shared with build/pc)
make pc-san-test # make pc-san, then tools/pc/san_test.py: negative controls, every make pc-test program, the GTE replay, pc-cd/pc-xa/pc-data on the sanitized programs; last line `pc-san: PASS (...)`
make pc-check   # the separate host-compile + lint check of the game sources (docs/PLAN.md §2.7)
```

None of `pc`, `pc-test`, `pc-san`, `pc-san-test` or the SDL3 build runs from `make`, `make check`, `make tools` or the default
`tools/ci_local.sh` (`make tools` only downloads and unpacks the source tarball). **Reproducibility run:** `tools/ci_local.sh --pc`
(opt-in; the default stays the matching build's proof) adds, in the fresh worktree after `make hygiene` and before the clean-tree
step: `make pc-check`, `make pc-test`, `make pc-san-test`, `make pc-cd`, `make pc-xa`, `make pc-data`, `make pc-gtelib`. They need nothing the
worktree does not have: SDL3's source comes from `make tools`, the four disc-image checks use the worktree's own `make extract` and the
image `make check` rebuilt, and no PC step writes outside `build/` (the clean-tree step proves it). `make pc-gte`, `make pc-vram` and the
libgpu/libcd/otmap probes are left out: they need `make redux` (30-60 min of build). The cost is the first SDL3 build (minutes, 16 jobs). Parallelism is capped at 16 jobs (`tools/pc/jobs.py`) under `nice -n 19` on
purpose: a big parallel build once froze this machine (31 GiB of RAM then, so the cap was 3; 12 from 62 GiB, 2026-10-09; 16 since 2026-10-22, the new 16-core CPU, one job per physical core). `ninja -f build/pc/build.ninja libs` builds the archives and the
symbol file without SDL3 (and without a self-test program). `rm -rf build/pc` starts over (SDL3 included: rebuilding it
is slow, so remove `build/pc/obj` and the archives instead to keep it).

Tests that need neither SDL3 nor a built tree: `tests/test_gen_syms.py`, `tests/test_configure_pc.py`,
`tests/test_pc_runtime.py`, `tests/test_pc_gpu.py`, `tests/test_pc_gpusoft.py`, `tests/test_cd_check.py`, `tests/test_san_test.py` and `tests/test_data_check.py` (the last compares the C walks with the Python on synthetic archives and needs `pc_datatest`/`pc_datacheck` built, else skips those; host gcc only; the last two build the GPU
test and the software-GPU test from the sources, also under ASan/UBSan; `test_pc_gpu.py` checks the macro bodies as
preprocessed text).

