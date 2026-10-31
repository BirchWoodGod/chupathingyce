#!/bin/sh
# What a game holds for players' looks (player_look_limits.c,
# player_look_limits_test.c), on the desktop, built 32-bit as the game is, then with
# AddressSanitizer and UndefinedBehaviorSanitizer.
#   CC        the 32-bit build's compiler (default gcc)
#   SAN_CC    the sanitized build's (default clang)
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
out=${TMPDIR:-/tmp}/player_look_limits_test.$$
mkdir -p "$out"
trap 'rm -rf "$out"' EXIT
cc=${CC:-gcc}
san_cc=${SAN_CC:-clang}
sources="$here/player_look_limits_test.c $root/port/linux/game/player_look_limits.c"
$cc -m32 -g -O1 -Wall -Wextra -Werror -I"$root/port/linux/game" $sources -o "$out/test"
"$out/test"
$san_cc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -I"$root/port/linux/game" $sources -o "$out/test_san"
"$out/test_san"
