# Auto-merge (orchestrator, 2026-11-11): .team/orch/pending-merges.txt holds "LANE SHA JOB MESSAGE..." lines for lane tips whose
# reviews all APPROVE; when JOB (the lane-tip farm test of SHA) passes, merge with mergetip.sh. Exits after the first event (a merge,
# a failed test, a failed merge) so the orchestrator wakes; restart it afterwards. Polls servbot every 120 s (no model tokens).
# A failed merge or tip test is never dropped silently (m7-mergeguard1, 2026-11-27): its line moves to
# .team/orch/pending-merges-failed.txt (with the time and what failed), and the event goes to .team/orch/am-MMDD-HHMM.log as well,
# which tools/orch_wake.py's AUTOMERGE wake reports. mergetip.sh's exit 3 (a gate, another mergetip.sh or an open merge: nothing
# touched) is "not now": the line stays and the next poll tries it again. AUTOMERGE_POLL overrides the 120 s (tests).
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
P=.team/orch/pending-merges.txt; F=.team/orch/pending-merges-failed.txt; mkdir -p .team/orch; touch $P
# event LINE PENDING-LINE: record it and exit (the wake reads the am log; a failed one also keeps its pending line in $F)
event() {
  echo "$1"
  [ -n "$2" ] && echo "$(date '+%F %T') $2 # $1" >> $F
  echo "$1" > .team/orch/am-$(date +%m%d-%H%M).log
  echo "$(date +%H:%M) automerge: $lane $sha $job -> see output" >> .team/orch/followups.txt
  exit 0
}
while true; do
  while read -r lane sha job msg; do
    [ -n "$job" ] || continue
    r=$(servbot job show $job 2>/dev/null | awk '/^result /{$1=""; print}')
    st=$(servbot job show $job 2>/dev/null | awk '/^state /{print $2}')
    [ "$st" = done ] || continue
    line="$lane $sha $job $msg"
    if echo "$r" | grep -q ': PASS'; then
      out=$(bash tools/orch/mergetip.sh "$lane" "$sha" "$msg" < /dev/null 2>&1); rc=$?
      [ -n "$out" ] && echo "$out"
      [ "$rc" = 3 ] && continue                 # not now: nothing touched, the line stays for the next poll
      grep -v "^$lane $sha $job " $P > $P.new; mv $P.new $P
      if [ "$rc" = 0 ]; then event "AUTOMERGE merged $lane $sha"; fi
      event "AUTOMERGE merge FAILED $lane $sha (exit $rc): $(printf '%s\n' "$out" | grep . | tail -n 1 | cut -c1-200)" "$line"
    else
      grep -v "^$lane $sha $job " $P > $P.new; mv $P.new $P
      event "AUTOMERGE tip test FAILED $lane $sha $job: $r" "$line"
    fi
  done < $P
  sleep ${AUTOMERGE_POLL:-120}
done
