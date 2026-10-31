#!/bin/sh
# h3_spartan.c's reader against tampered bitmaps (h3_spartan_bounds_test.c), on
# the desktop, under AddressSanitizer and UndefinedBehaviorSanitizer. Its cache
# file is stood in for: no Halo 3 data.
#   SAN_CC    the compiler (default clang)
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
out=${TMPDIR:-/tmp}/h3_spartan_bounds_test.$$
mkdir -p "$out"
trap 'rm -rf "$out"' EXIT
san_cc=${SAN_CC:-clang}
$san_cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -Wno-multichar \
	-I"$root/port/linux/game" -I"$root/source/cseries" "$here/h3_spartan_bounds_test.c" -lm -o "$out/test"
"$out/test"
