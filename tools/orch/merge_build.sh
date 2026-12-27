# Sourced by the merge worker and every pytest part under set -e.
# A part sets products_only=1: make check and pc-check are verdicts the build job already gave on this commit. A part still
# builds the files make check asks ninja for (the disc image, the -G64 probe objects), so every manifest path exists.
flags=()
[[ $force != 1 ]] || flags+=(--force-splat)
step configure .venv/bin/python configure.py --version us "${flags[@]}"
step ninja ninja "-j$MJS_CPUS"
step 'ninja expected' ninja "-j$MJS_CPUS" expected
if [[ ${products_only:-0} == 1 ]]; then
  step 'ninja disc gprobe' ninja "-j$MJS_CPUS" disc gprobe
else
  step 'make check' make check
  step 'make pc-check' make pc-check
fi
step 'make pc' make pc
