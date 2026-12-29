# Command card

Run project Python with `.venv/bin/python`. Full options: [commands](commands.md); job details: [MJS](mjs.md).
Every computation runs in MJS at a committed revision. Named pane exception list (SESSLOG-Q1, CLAIMEDIT-Q1): **`tools/reportlint.py`** and **`tools/claimslint.py --add`/`--release`** only.
Git (including hooks), reads/edits and Servbot/MJS clients run in the pane. Never call `farm`, choose a host, or use a local fallback.

| Need | Form |
|---|---|
| Brief/report | Use the absolute paths in the dispatch. Unbound tasks: `/home/chris/MML1/.team/m7-NAME-rN-{task,report}.md`; lane-bound tasks may put the report in that lane's `.team/`. Never guess the checkout from the report directory. |
| Add task (**orchestrator only**) | `servbot add mml-m7-NAME-r1 --model MODEL --role code --priority N --brief ABS_BRIEF --report ABS_REPORT` (unbound); add `--lane L --worktree ABS_WT` only when bound. Review: `--role review --of TASK --after TASK`, cross-provider `--model`, own brief/report. |
| Add tip (**orchestrator only**) | `servbot tip add --lane L --rev FULL_SHA --task TASK --test --title 'TEXT'`; repeat `--task` for contained work and `--fixes TASK` for repaired tasks. |
| Read queue | `servbot show TASK` / `servbot ls`; workers follow their dispatch's verb allowlist. |
| Submit check | Commit first, then `.venv/bin/python tools/mjs/gate.py --task TASK --kind commit` (per commit: submit and keep working; code-only unless the commit touches a packer input: GATECODE-Q1 (b)) or `--kind tip --base BASE` (tip gate; full `make check`; verdict `gate.py --verdict PLAN` with the plan file it prints) ([MJS, Gate jobs](mjs.md#gate-jobs)). By hand: `.venv/bin/python tools/mjs/run.py FULL_SHA -d -c 4 -m 8G -t 1h -n mml-NAME-check --key mml-NAME-check-FULL_SHA -- bash -ec 'make check'`. Generic entry adds `--game-data` and verifies the published disc and extract; audited portable kinds use plain `--portable` with their documented inputs. Size honestly; lints usually need 1 CPU. |
| Check job / logs | **`mjs status ID`**, then `mjs logs ID \| tail -60`. No `mjs show`, `logs --tail`, polling loops or duplicate submissions after a timeout. |
| Wait (Codex) | `servbot job launch --kind local --task TASK -- python3 /home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py MJS_ID`, then `servbot park TASK --job jN` and end the turn. Only the waiter runs locally. |
| Record inside job | `.venv/bin/python tools/checksummary.py run --task TASK --check NAME --label tip -- COMMAND ...`; labels are **`base` or `tip` only**, never `c1`, `tip2` or a SHA. Use the canonical check name, e.g. `make check`. |
| Collect on host | `.venv/bin/python tools/checksummary.py record --task TASK --check NAME --mjs-job ID --rev FULL_SHA --label tip`; `summary --task TASK --brief ABS_BRIEF --tree ABS_WT` prints retained results. These are MJS client/evidence collection calls. |
| Claim / release | In the pane ([C1a], CLAIMEDIT-Q1): `.venv/bin/python tools/claimslint.py --add 'SCOPE' --task TASK [--lane L]`; `--release TASK [--lane L]`. Edits only `docs/claims.md`: commit the live row before edits and release in the last commit; no automatic staging/archive. Every other claimslint mode is an MJS job. |
| Write paired briefs | `.venv/bin/python tools/orch/mkbrief.py TRUSTED_SPEC.py [--team-dir DIR] [--obligations FILE]`; spec calls `brief(name, lane, title, body, checks, review_focus, codex)` (a brief naming a `tools/` path gets the contract matrix). See [helper details](commands/orch.md#reusable-brief-and-rebuild-helpers). |
| Fix / rebuild (**orchestrator only**) | `bash tools/orch/fixround{,-sol}.sh --help`; `.venv/bin/python tools/orch/lanerebuild.py --help`. Run computing helpers in MJS; never run them from a worker to manage tasks or rewrite a lane. |
| Finish | Required checks at the named tip; reportlint last: `.venv/bin/python tools/reportlint.py ABS_REPORT --brief ABS_BRIEF --tree ABS_WT`. Write the exact terminal line only when every result is available; use the dispatch's completion protocol. |

External proposals (not applied here): name this card in pickup and the dispatch prompt; ask the MJS Orchestrator for `show` as a `status` alias.

### Vulkan drawing checks

Use an MJS `--gpu` job with the pinned SDK (`make pc-vk-sdk`). Run
`make pc-vk-present-test`, `pc-vk-scaleplay-test`, `pc-vk-smoothedges-test`,
`pc-vk-select-test` and `pc-vk-steady-test` without a driver override.
They start `tools/pc/gpu_run.py` on a hidden screen, as do the layer,
graphics rows, smooth edges, scale play, shadow and skip targets.
For the multi-command comparison use
`.venv/bin/python tools/pc/gpu_run.py -- make pc-vk-test`.
After `make all` in separate disposable game-data jobs use
`bash tools/pc/depth_play.sh ruin`, `bash tools/pc/velocity_play.sh BASE boss`
or `bash tools/pc/vk_scale.sh`. Each starts its own card wrapper.
Require the card name and a nonempty `gpu-run: PASS`. Without a card
reservation the launchers exit 2. Older `VK_SWDRIVER=1` examples now take
the card path. Only `VK_SWDRIVER=cpu` requests a CPU diagnostic outside a card
job, which provides no proof of drawing on the card.
The kit's quality check `make pc-fsr-test` also uses the card after
`make pc-fsr-sdk`. The old `FSR_SWDRIVER=1` no longer selects software.
`FSR_ARGS=--list` lists devices without drawing.

For skip comparisons use `make pc-vk-skip SKIP_ARGS="--unseen --scene boss-kattelox:00/02"`.
The separate `--endings` fault suite intentionally loses the renderer and
`--times` measures timing. Both refuse the card proof wrapper, so they run
only outside a card job, with `VK_SWDRIVER=cpu`, and prove nothing of a card.
