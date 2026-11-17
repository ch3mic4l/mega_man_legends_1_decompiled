# Auto-merge (orchestrator, 2026-11-11): .team/orch/pending-merges.txt holds "LANE SHA JOB MESSAGE..." lines for lane tips whose
# reviews all APPROVE; when JOB (the lane-tip farm test of SHA) passes, merge with mergetip.sh. Exits after the first event (a merge,
# a failed test, a failed merge) so the orchestrator wakes; restart it afterwards. Polls servbot every 120 s (no model tokens).
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
P=.team/orch/pending-merges.txt; touch $P
while true; do
  while read -r lane sha job msg; do
    [ -n "$job" ] || continue
    r=$(servbot job show $job 2>/dev/null | awk '/^result /{$1=""; print}')
    st=$(servbot job show $job 2>/dev/null | awk '/^state /{print $2}')
    [ "$st" = done ] || continue
    grep -v "^$lane $sha $job " $P > $P.new; mv $P.new $P
    if echo "$r" | grep -q ': PASS'; then
      if bash tools/orch/mergetip.sh "$lane" "$sha" "$msg"; then echo "AUTOMERGE merged $lane $sha"; else echo "AUTOMERGE merge FAILED $lane $sha"; fi
    else
      echo "AUTOMERGE tip test FAILED $lane $sha $job: $r"
    fi
    echo "$(date +%H:%M) automerge: $lane $sha $job -> see output" >> .team/orch/followups.txt
    exit 0
  done < $P
  sleep 120
done
