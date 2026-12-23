#!/bin/bash
# NOFARM=1 drops the san-test check (docs/config-only rounds: avoids reportlint F1, namepass11fix3 review 11-30).
# fixround.sh NAME LANE WT PANE BRANCH REVIEWFILE PRIO WORKFILE [AFTER] (never the CHANGES review itself: Servbot holds a dependant of a CHANGES review; omit AFTER when that review is done) : write a fix-round brief + queue task and codex review
set -euo pipefail
if [[ "${1:-}" == --help || "${1:-}" == -h ]]; then
    echo "Usage: $0 NAME LANE WT PANE BRANCH REVIEWFILE PRIO WORKFILE [AFTER]"
    echo "Orchestrator only: writes briefs and queues a fix and cross-provider review."
    echo "MML_REPO defaults to this script's repository; NOFARM=1 omits the suite item."
    exit 0
fi
if (( $# < 8 || $# > 9 )); then
    echo "Expected 8 or 9 arguments; use --help" >&2
    exit 2
fi
REPO=${MML_REPO:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)}
EVTOOL=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)/evidenceonly.py
INT=$(python3 "$(dirname -- "$EVTOOL")/branches.py" integration)   # the integration branch; a bad setting stops here (set -e)
cd "$REPO"
# .team/orch/mkreview.sh (outside the repository) names its file by $1 itself, so a name over the limit is refused, not cut
python3 "$(dirname -- "$EVTOOL")/filenames.py" check "m7-$1-r1-review-task.md" || exit 2
N=$1; LANE=$2; WT=$3; PANE=$4; BR=$5; REV=$6; PRIO=$7; WORK=$8; AFTER=${9:-}
FARMNOTE=""; [ -n "${NOFARM:-}" ] && FARMNOTE=" NO FULL SAN-TEST in this round (orchestrator: the lane tip test runs it): drop that check; the Tested: line names make check + make pc-check (+ the focused functests the work section asks for)."
P(){ servbot "$@" 2>&1 | tail -1; }
if servbot show mml-m7-$N-r1 >/dev/null 2>&1 || ls .team/m7-$N-r1* >/dev/null 2>&1; then echo "NAME TAKEN $N"; exit 1; fi
# Evidence-only round (sesslog 12-07 item 2): no finding cites a source file (tools/evidenceonly.py --source-files is empty).
case $REV in /*) RP=$REV ;; *) RP=$REPO/$REV ;; esac
EVONLY=""
if grep -q 'class=' "$RP" 2>/dev/null && SRC=$(python3 "$EVTOOL" "$RP" --source-files 2>/dev/null) && [ -z "$SRC" ]; then EVONLY=1; fi
{
echo "# Task m7-$N (attempt r1): fix round ($LANE, about 1.5 h)"
echo
echo "Report path: \`$WT/.team/m7-$N-r1-report.md\` (last line exactly \`STATUS: DONE\` or \`STATUS: BLOCKED\`; a reason goes on the line above). Write \`STATUS:\` only when everything is committed and the report names the real tip."
echo
echo "You are **$PANE**, fresh session, in \`$WT\` on branch \`$BR\`. Never push, never touch \`~/MML1\`'s tree. New commits only (no amend, reset or rebase). Lean. Background commands get \`< /dev/null\`. After parking on a job, end your turn (never poll \`servbot show\`). Scratch under \`~/.cache/mml-tmp/$N\`, deleted when done. Write the report with a quoted heredoc."
echo "**Step 0:** \`git merge --no-edit $INT\` (finish and commit it before any other edit); BASE = that merge."
echo
if [ -n "$EVONLY" ]; then
    echo "## Work (evidence-only round: no finding cites a source file)"
    echo "Answer the findings of the review \`$RP\` in the report and in the documents they cite. Change no source file: no code, no rename, no revert. A finding that asks for no change but the report or \`docs/claims.md\` is evidence-only (\`docs/lane-rules.md\` [C34], SESSLOG-Q2): its check is run by \`tools/evidenceonly.py\`, not by you; copy the MJS IDs and results it recorded."
    cat "$WORK"
    echo "Checks (MJS, one batched job at the committed tip): \`git diff --check\`, \`make hygiene\`, \`tools/claimslint.py\`; then \`tools/reportlint.py\` (0, run last). A documents-only range needs no \`make check\` of its own (RETRO-Q1); the tip's stays the orchestrator's. No san-test."
else
    echo "## Work"
    echo "Fix the findings of the review \`$REPO/$REV\`. **When in doubt: restore the reviewed change to BASE; never demote a MATCHING or FAKEMATCH function unless this brief names it**, one commit per function or family with its declarations, callers, symbols, PC entries and fixtures. Stale-claim rule (orchestrator 2026-11-22 10:40): a claim counts as released only when its task is \`done\` in Servbot (read-only \`servbot show\`), its bare task name appears as a whole word in a commit subject on $INT (mml1-1.0 and the old master are in its history) (merge titles count), and no fix round of it is open; cite all three per row group; any other unreleased claim a change reaches means revert it."
    echo "$(sed -n '5,$p' "$REPO/.team/orch/stale-claim-rule.md")"
    cat "$WORK"
    echo "Checks: \`make check\` per commit; at the end \`make pc-check\`, \`tools/namepreflight.py BASE..<tip>\` (paste the table, result line and skipped-file owners), \`tools/formlint.py --range BASE\`, \`tools/devicelint.py --range BASE\`, extentlint, \`make mergetests-range BASE=<BASE>\` (MJS) whenever the range touches \`config/\` or \`tests/\` ([C7]; the lane-tip test does NOT run that selection), \`git diff --check\`, \`make hygiene\`, \`tools/claimslint.py\`, \`tools/reportlint.py\` (0, run last), one \`make pc-san-test\` on the committed fix tip IN MJS (user 2026-12-01 22:11: no local heavy jobs; \`tools/mjs/run.py\` + park on a mjswake.py servbot job, as the dispatch prompt says; \`Tested: <full sha> (MJS ID: pc-san-test PASS ...)\`).$FARMNOTE"
fi
echo "## Report"
echo "Per finding: fixed (commits) or reverted (why); review range \`BASE..<tip>\`; \`Tested:\` line. Last line exactly \`STATUS: DONE\`."
} > .team/m7-$N-r1-task.md
A=(); [ -n "$AFTER" ] && A=(--after "$AFTER")
P add mml-m7-$N-r1 --model ${MODEL:-opus} --lane $LANE --worktree $WT --priority $PRIO --brief $REPO/.team/m7-$N-r1-task.md --report $WT/.team/m7-$N-r1-report.md "${A[@]}"
bash .team/orch/mkreview.sh $N $WT >/dev/null
sed -i "1a\\
\\
**Scope (orchestrator):** ${EVONLY:+evidence-only }fix round for $REPO/$REV. Restoring the reviewed change to BASE is an accepted fix; demotion needs an explicitly named function. Stale-claim rule (orchestrator 2026-11-22 10:40): released = task done in servbot + the bare task name in a commit subject on $INT (merge titles count) + no open fix round; verify the cited evidence; the full rule with the 12:22 clarifications: $REPO/.team/orch/stale-claim-rule.md." .team/m7-$N-r1-review-task.md
P add mml-m7-$N-r1-review --model codex --role review --priority $PRIO --of mml-m7-$N-r1 --after mml-m7-$N-r1 --brief $REPO/.team/m7-$N-r1-review-task.md --report $REPO/.team/m7-$N-r1-review.md
