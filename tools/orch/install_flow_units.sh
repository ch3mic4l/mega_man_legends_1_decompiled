#!/usr/bin/env bash
# Install (or remove) the flow report and daily retro timers as systemd USER units. The user runs this; no agent does.
#   tools/orch/install_flow_units.sh [--uninstall] [--dry-run]
# Install: copy tools/orch/systemd/mml-{flowreport,retro}.{service,timer} to ~/.config/systemd/user/, daemon-reload, enable --now the two timers.
# --uninstall: disable --now the timers, remove the four files, daemon-reload. --dry-run: print every step, change nothing.
# MML_UNIT_DIR replaces ~/.config/systemd/user (for a check against a scratch directory).
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
src="$here/systemd"
dest="${MML_UNIT_DIR:-$HOME/.config/systemd/user}"
units=(mml-flowreport.service mml-flowreport.timer mml-retro.service mml-retro.timer)
timers=(mml-flowreport.timer mml-retro.timer)
dry=0
uninstall=0
for a in "$@"; do
  case "$a" in
    --dry-run) dry=1 ;;
    --uninstall) uninstall=1 ;;
    -h|--help) sed -n '2,6p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "install_flow_units: unknown argument: $a" >&2; exit 2 ;;
  esac
done

run() {
  if [ "$dry" = 1 ]; then echo "would run: $*"; else "$@"; fi
}

for u in "${units[@]}"; do
  [ -f "$src/$u" ] || { echo "install_flow_units: missing $src/$u" >&2; exit 2; }
done

if [ "$uninstall" = 1 ]; then
  for t in "${timers[@]}"; do run systemctl --user disable --now "$t" || echo "install_flow_units: $t was not enabled" >&2; done
  for u in "${units[@]}"; do run rm -f "$dest/$u"; done
  run systemctl --user daemon-reload
else
  run mkdir -p "$dest"
  for u in "${units[@]}"; do run install -m 644 "$src/$u" "$dest/$u"; done
  run systemctl --user daemon-reload
  for t in "${timers[@]}"; do run systemctl --user enable --now "$t"; done
fi
[ "$dry" = 1 ] && echo "install_flow_units: dry run, nothing changed"
exit 0
