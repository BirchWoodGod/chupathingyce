#!/bin/bash
# Halo 2 level build under a short C heap (the Vita's 48 MB shared with the
# system): with HALO_HEAP_LIMIT_KB too small for the build, the level must be
# refused - "zanzibar not made" and "Couldn't load" in the log - with no
# crash (the engine retries the load: a failed build must neither crash on
# the retry nor leak: at most 256 KB a failed attempt, the menus' own), and with a limit the build fits in it must be made.
#
# Needs the desktop harness (ninja linux; build/linux/halo linked) and the
# player's own MCC Halo 2 files: H2_MCC_MAPS=<.../halo2/h2_maps_win64_dx11>
# (zanzibar.map, shared.map, textures.dat, sounds_neutral.dat) and a Halo CE
# maps folder with bloodgulch.map: CE_MAPS=<folder>. Skipped (exit 0) when
# they are not there. Runs in its own network namespace (unshare -rn).
# HALO_TEST_LIMITS: the refused limits in KB (default "35000 39000 41000");
# HALO_TEST_FITS: one that fits (default 49152, the Vita's whole heap).
set -u
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
out=${TMPDIR:-/tmp}/h2_level_heap_test.$$
. "$here/test_out.sh"
mcc=${H2_MCC_MAPS:-$HOME/.local/share/Steam/steamapps/common/Halo The Master Chief Collection/halo2/h2_maps_win64_dx11}
ce=${CE_MAPS:-$root/../triage/menus/data/maps}
binary=$root/build/linux/halo
sdl=${SDL3_LIB:-$root/../sdl3-i686/lib}
if [ ! -x "$binary" ] || [ ! -e "$mcc/zanzibar.map" ] || [ ! -e "$ce/bloodgulch.map" ]; then
	echo "h2 level heap test: skipped (no harness binary, MCC maps or CE maps)"
	exit 0
fi
test_out_begin "$out"
status=0
run() { # name limit_kb seconds
	local name=$1 limit=$2 seconds=$3 dir=$out/$1
	mkdir -p "$dir/data/maps" "$dir/save"
	for f in "$ce"/*.map; do ln -s "$f" "$dir/data/maps/"; done
	for f in zanzibar shared; do ln -sf "$mcc/$f.map" "$dir/data/maps/"; done
	for f in textures.dat sounds_neutral.dat sounds_en.dat; do [ -e "$mcc/$f" ] && ln -s "$mcc/$f" "$dir/data/maps/"; done
	(cd "$dir" && env LD_LIBRARY_PATH="$sdl" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
		HALO_DATA_ROOT="$dir/data" HALO_SAVE_ROOT="$dir/save" HALO_NO_VSYNC=1 HALO_FRAME_CAP=30 \
		HALO_EXIT_AFTER="$seconds" HALO_FULLSCREEN=0 HALO_HIDDEN_WINDOW=1 HALO_MENUS_FOLDER="$root/port/vita/app0/menus/" \
		HALO_NO_AUDIO=1 HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false HALO_NETWORK_TEST=local:zanzibar:slayer HALO_BOTS=1 \
		HALO_HEAP_LIMIT_KB="$limit" HALO_H2_WINDOW_LIMIT_KB=26624 \
		unshare -rn sh -c 'ip link set lo up 2>/dev/null; exec "$@"' sh timeout -k 5 $((seconds + 120)) "$binary" \
		> "$dir/run.log" 2>&1)
	echo $?
}
for limit in ${HALO_TEST_LIMITS:-35000 39000 41000}; do
	rc=$(run "short_$limit" "$limit" 45)
	log=$out/short_$limit/run.log
	bases=$(grep -o "less the [0-9]* KB before" "$log" | grep -o "[0-9]*")
	first=$(echo "$bases" | head -1); last=$(echo "$bases" | tail -1)
	if [ "$rc" != 0 ] || grep -q "Segmentation fault\|segmentation fault at\|Pointer has been disposed" "$log"; then
		echo "FAIL: limit $limit KB: crashed (exit $rc)"; status=1
	elif ! grep -q "h2 level: zanzibar not made" "$log" && ! grep -q "h2 level: zanzibar made" "$log"; then
		echo "FAIL: limit $limit KB: no build ran"; status=1
	elif grep -q "h2 level: zanzibar made" "$log"; then
		echo "note: limit $limit KB: the level fits (made)"
	elif ! grep -q "Couldn't load zanzibar\|could not be precached" "$log"; then
		echo "FAIL: limit $limit KB: not made, but not refused either"; status=1
	elif [ -n "$first" ] && [ $(( (last - first) / $(echo "$bases" | wc -l) )) -gt 256 ]; then
		echo "FAIL: limit $limit KB: refused, but the heap grew $((last - first)) KB over $(echo "$bases" | wc -l) attempts (a failed build leaks)"; status=1
	else
		echo "ok: limit $limit KB: refused, no crash ($(echo "$bases" | wc -l) attempts, heap $first -> $last KB before them)"
	fi
done
fits=${HALO_TEST_FITS:-49152}
rc=$(run fits "$fits" 45)
if [ "$rc" = 0 ] && grep -q "h2 level: zanzibar made" "$out/fits/run.log"; then
	echo "ok: limit $fits KB: made ($(grep -o "heap peak about [0-9]* KB" "$out/fits/run.log" | head -1))"
else
	echo "FAIL: limit $fits KB: not made (exit $rc)"; status=1
fi
test_out_done $status
exit $status
