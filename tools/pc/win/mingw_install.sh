#!/bin/sh
# Install the MinGW-w64 x86_64 cross toolchain (GCC 13.2, POSIX threads) into PREFIX without root (docs/pc-windows.md).
#
#     tools/pc/win/mingw_install.sh PREFIX        # e.g. /farm/home/chris/tools/mingw-w64 (in a farm job) or bin/mingw-w64
#
# Downloads Ubuntu noble's seven packages from archive.ubuntu.com, checks each against the sha256 pinned here and unpacks
# them with `dpkg-deb -x` (no apt, no root). Then adds the unsuffixed tool names (x86_64-w64-mingw32-gcc, ...) that
# Debian's alternatives would make, pointing at the -posix compilers. Idempotent: a PREFIX whose `.installed` stamp names
# this package set is left alone (exit 0 at once). The host needs libgmp10, libmpfr6, libmpc3, libisl23, libzstd1 and
# zlib1g (Ubuntu 24.04 and 26.04 have them). Exit 0 installed or already there; 1 a download, checksum or unpack failure.
set -eu
[ $# -eq 1 ] || { echo "usage: $0 PREFIX" >&2; exit 2; }
PREFIX=$1
MIRROR=${MINGW_MIRROR:-http://archive.ubuntu.com/ubuntu}
STAMP_ID="noble gcc-13.2.0-6ubuntu1+26.1 binutils-2.41.90.20240122-1ubuntu1+11.4 crt-11.0.1-3build1"

if [ -f "$PREFIX/.installed" ] && [ "$(cat "$PREFIX/.installed")" = "$STAMP_ID" ]; then
    echo "mingw_install: $PREFIX already installed ($STAMP_ID)"
    exit 0
fi
command -v dpkg-deb >/dev/null || { echo "mingw_install: dpkg-deb is missing" >&2; exit 1; }

PKGS='
pool/universe/b/binutils-mingw-w64/binutils-mingw-w64-x86-64_2.41.90.20240122-1ubuntu1+11.4_amd64.deb 28bfabbf64a68813a56360bca056072af9ff71ef4090a4b8a8a085afcda3e4dd
pool/universe/g/gcc-mingw-w64/g++-mingw-w64-x86-64-posix_13.2.0-6ubuntu1+26.1_amd64.deb 52c3613f386e462ae71105d1a0b2a48d866ccb048ad253acff629c5a2291252d
pool/universe/g/gcc-mingw-w64/gcc-mingw-w64-base_13.2.0-6ubuntu1+26.1_amd64.deb a30c07e807e9874ea93909448c5d6d37f9569ebe60ad32de8e490aad198538a3
pool/universe/g/gcc-mingw-w64/gcc-mingw-w64-x86-64-posix_13.2.0-6ubuntu1+26.1_amd64.deb 0855fa1d4a618550faac3a3e4352aa3226833b28184ad3c3b496a68a22c4eda2
pool/universe/g/gcc-mingw-w64/gcc-mingw-w64-x86-64-posix-runtime_13.2.0-6ubuntu1+26.1_amd64.deb aca6b438e0b55b11cedcf1170a1ee26e7979e34192e34f6e6389e560908a5bfc
pool/universe/m/mingw-w64/mingw-w64-common_11.0.1-3build1_all.deb 4a42fd30fbc3838c58c929d8a4882682fc12408bb7a0e6cafa913c0f0a57c187
pool/universe/m/mingw-w64/mingw-w64-x86-64-dev_11.0.1-3build1_all.deb 018480a62907fcca19c6bf2975ae01f5c92c23dee8c3cf7a8355c10bf7d42c6f
'

STAGE="$PREFIX.stage.$$"
rm -rf "$STAGE"
mkdir -p "$STAGE/debs"
trap 'rm -rf "$STAGE"' EXIT
echo "$PKGS" | while read -r path sum; do
    [ -n "$path" ] || continue
    deb="$STAGE/debs/$(basename "$path")"
    curl -fsS --retry 3 -o "$deb" "$MIRROR/$path"
    echo "$sum  $deb" | sha256sum -c --quiet - || { echo "mingw_install: checksum mismatch: $path" >&2; exit 1; }
    dpkg-deb -x "$deb" "$STAGE/root"
done
rm -rf "$STAGE/debs"
bin="$STAGE/root/usr/bin"
for tool in gcc g++ cpp gcc-ar gcc-nm gcc-ranlib; do
    [ -e "$bin/x86_64-w64-mingw32-$tool-posix" ] && ln -sf "x86_64-w64-mingw32-$tool-posix" "$bin/x86_64-w64-mingw32-$tool"
done
"$bin/x86_64-w64-mingw32-gcc" --version >/dev/null
echo "$STAMP_ID" > "$STAGE/root/.installed"
rm -rf "$PREFIX"
mkdir -p "$(dirname "$PREFIX")"
mv "$STAGE/root" "$PREFIX"
echo "mingw_install: installed into $PREFIX ($(du -sm "$PREFIX" | cut -f1) MB)"
