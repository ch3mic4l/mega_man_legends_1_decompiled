# Sourced by the merge worker and every pytest part under set -e.
flags=()
[[ $force != 1 ]] || flags+=(--force-splat)
step configure .venv/bin/python configure.py --version us "${flags[@]}"
step ninja ninja "-j$MJS_CPUS"
step 'ninja expected' ninja "-j$MJS_CPUS" expected
step 'make check' make check
step 'make pc-check' make pc-check
step 'make pc' make pc
