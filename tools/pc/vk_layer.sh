#!/usr/bin/env bash
# Unpacks the Khronos validation layer into the folder $1 (made; one for each run, under build/): Ubuntu's own package, by its
# checksum. The same file as tools/pc/vk_speed.sh's validate(). Needs the network; for a job, not for a player's build.
set -euo pipefail
[[ $# == 1 && ! -e $1 ]] || { echo "usage: $0 NEW-FOLDER" >&2; exit 2; }
mkdir -p "$1"
deb=vulkan-validationlayers_1.3.275.0-1_amd64.deb
.venv/bin/python -c 'import sys, urllib.request; urllib.request.urlretrieve("https://archive.ubuntu.com/ubuntu/pool/universe/v/vulkan-validationlayers/" + sys.argv[1], sys.argv[2])' "$deb" "$1/layer.deb"
echo "3f5e9b53fbaabe32d770d3608912c04a33b8683385df9a5472fe062c16850746  $1/layer.deb" | sha256sum -c - >&2
dpkg-deb -x "$1/layer.deb" "$1"
