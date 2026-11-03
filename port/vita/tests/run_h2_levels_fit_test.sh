#!/bin/bash
# Every Halo 2 level fits the Vita, with margin: a cheap guard at merge time.
# Each level is made from the player's own MCC map on the gxm-null harness
# (configure.py --linux-d3d gxm-null: the Vita tier, its tag cache relocated
# as on the Vita) with the Vita's memory room, then loaded and played for a
# while. Each level's line reports what it has left of each room; a merge
# that leaves a level less than the margin fails here, naming the level and
# the room, before the owner's Vita finds it.
#
# For each level:
# - made (h2_level.c's "made" line), loaded and played: ticks logged, no
#   assertion, halt or crash;
# - tag cache: its tags and biggest structure BSP within the large tag
#   cache (TAG_CACHE_LARGE_MAXIMUM_SIZE, source/cache/physical_memory_map.h,
#   read from there) with HALO_TEST_MARGIN_KB (2048) to spare;
# - a multiplayer level's file within the Vita tier's multiplayer cache slot
#   (HALO_PORT_MULTIPLAYER_CACHE_FILE_SIZE, port/linux/include/
#   halo_port_capacity.h, read from there) with the margin to spare;
# - its build within HALO_TEST_BUILD_HEAP_MB (52: the Vita's 56 MB of build
#   room - its free user RAM, 64 MB with a level loaded, less 8 - less 4 MB
#   of margin) of the builder's own heap (h2_build_heap.c), the memory
#   window's 27000 KB, and at most HALO_TEST_C_HEAP_KB (8192) of the C heap.
# Each level's made files are deleted once measured (they are 40-210 MB).
#
# Needs the harness build (build/linux/halo, gxm-null), the player's MCC Halo 2
# maps (H2_MCC_MAPS) and a Halo CE maps folder (CE_MAPS) for the menus.
# HALO_TEST_MCC_KIT=1: the player with MCC alone (no Xbox bloodgulch.map): the
# Halo 2 kit is made from MCC's own halo1 bloodgulch.map (H2_MCC_HALO1).
# HALO_TEST_LEVELS: the levels (default: every Halo 2 map in H2_MCC_MAPS but
# mainmenu, shared, single_player_shared); HALO_TEST_SECONDS (75) each,
# HALO_TEST_JOBS (4) at once. Skipped (exit 0) without the build or the maps.
set -u
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
out=${TMPDIR:-/tmp}/h2_levels_fit_test.$$
. "$here/test_out.sh"
mcc=${H2_MCC_MAPS:-$HOME/.local/share/Steam/steamapps/common/Halo The Master Chief Collection/halo2/h2_maps_win64_dx11}
mcc1=${H2_MCC_HALO1:-$mcc/../../halo1}
ce=${CE_MAPS:-$root/../triage/menus/data/maps}
binary=$root/build/linux/halo
sdl=${SDL3_LIB:-$root/../sdl3-i686/lib}
if [ ! -x "$binary" ] || [ ! -e "$mcc/shared.map" ] || [ ! -e "$ce/ui.map" ]; then
	echo "h2 levels fit test: skipped (no harness binary, MCC maps or CE maps)"
	exit 0
fi
grep -q "HALO_RELOCATABLE_TAG_CACHE" "$root/build.ninja" 2>/dev/null ||
	echo "note: build.ninja has no HALO_RELOCATABLE_TAG_CACHE: not the gxm-null harness (configure.py --linux-d3d gxm-null)?"
levels=${HALO_TEST_LEVELS:-}
if [ -z "$levels" ]; then
	for f in "$mcc"/*.map; do
		n=$(basename "$f" .map)
		case $n in mainmenu|shared|single_player_shared) ;; *) levels="$levels $n" ;; esac
	done
fi
seconds=${HALO_TEST_SECONDS:-75}
margin_kb=${HALO_TEST_MARGIN_KB:-2048}
tag_cache=$(sed -nE '/HALO_RELOCATABLE_TAG_CACHE/,/#else/s/^#define TAG_CACHE_LARGE_MAXIMUM_SIZE (0x[0-9A-Fa-f]+).*/\1/p' "$root/source/cache/physical_memory_map.h" | head -1)
slot=$(sed -nE '/HALO_VITA\) \|\| defined\(HALO_GXM_NULL/,/#define HALO_PORT_MULTIPLAYER_CACHE_FILE_SIZE/s/^#define HALO_PORT_MULTIPLAYER_CACHE_FILE_SIZE (0x[0-9A-Fa-f]+).*/\1/p' "$root/port/linux/include/halo_port_capacity.h" | head -1)
if [ -z "$tag_cache" ] || [ -z "$slot" ]; then
	echo "h2 levels fit test: FAIL (the large tag cache's or the multiplayer slot's size not found in the headers)"
	exit 1
fi
tag_room_kb=$((tag_cache / 1024))
slot_room_kb=$((slot / 1024))
echo "rooms: tag cache $tag_room_kb KB, multiplayer slot $slot_room_kb KB, build heap ${HALO_TEST_BUILD_HEAP_MB:-52} MB; margin $margin_kb KB"
c_heap_kb=${HALO_TEST_C_HEAP_KB:-8192}
test_out_begin "$out"
mkdir -p "$out"

one() { # one LEVEL: its line in $out/LEVEL.result
	local level=$1 dir=$out/$1 log
	mkdir -p "$dir/data/maps" "$dir/save"
	for f in "$ce"/*.map; do
		# (the MCC kit's way: no Xbox bloodgulch.map, the kit from MCC's own)
		[ "${HALO_TEST_MCC_KIT:-0}" = 1 ] && [ "$(basename "$f")" = bloodgulch.map ] && continue
		ln -s "$f" "$dir/data/maps/" 2>/dev/null
	done
	if [ "${HALO_TEST_MCC_KIT:-0}" = 1 ]; then
		mkdir -p "$dir/data/mcc/halo1"
		for f in maps sound; do [ -e "$mcc1/$f" ] && ln -sfn "$mcc1/$f" "$dir/data/mcc/halo1/$f"; done
	fi
	for f in "$level" shared single_player_shared; do [ -e "$mcc/$f.map" ] && ln -sf "$mcc/$f.map" "$dir/data/maps/"; done
	for f in textures.dat sounds_neutral.dat sounds_en.dat; do [ -e "$mcc/$f" ] && ln -sf "$mcc/$f" "$dir/data/maps/"; done
	(cd "$dir" && env LD_LIBRARY_PATH="$sdl" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
		HALO_DATA_ROOT="$dir/data" HALO_SAVE_ROOT="$dir/save" HALO_NO_VSYNC=1 HALO_FRAME_CAP=30 \
		HALO_EXIT_AFTER="$seconds" HALO_FULLSCREEN=0 HALO_HIDDEN_WINDOW=1 HALO_MENUS_FOLDER="$root/port/vita/app0/menus/" \
		HALO_NO_AUDIO=1 HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false HALO_CUSTOM_EDITION=1 HALO_LOCAL_SOLO=1 \
		HALO_NETWORK_TEST="local:$level:slayer" HALO_BOTS=0 \
		HALO_WINDOW_FLOOR_KB=22528 HALO_H2_WINDOW_LIMIT_KB=27000 HALO_H2_BUILD_HEAP_MB=${HALO_TEST_BUILD_HEAP_MB:-52} \
		unshare -rn sh -c 'ip link set lo up 2>/dev/null; exec "$@"' sh timeout -k 5 $((seconds + 240)) "$binary" \
		> "$dir/run.log" 2>&1)
	log=$dir/run.log
	local made tags bsp file pool cheap refused ticks bad why=""
	made=0; grep -q "h2 level: $level made" "$log" && made=1
	tags=$(grep -m1 -oE "h2 level: $level made in .*" "$log" | sed -nE 's/.*BSP ([0-9]+) KB, tags ([0-9]+) KB.*/\2/p')
	bsp=$(grep -m1 -oE "h2 level: $level made in .*" "$log" | sed -nE 's/.*BSP ([0-9]+) KB, tags.*/\1/p')
	# (the level's file is in one of the memory card's cache slots, z:\cache00n.map:
	# the size its header (at 8) says, the slot's fixed length being the room)
	file=$(python3 -c '
import struct, sys, glob
size = 0
for p in glob.glob(sys.argv[1] + "/z/cache00*.map"):
    h = open(p, "rb").read(12)
    if len(h) == 12 and h[:4] == b"daeh" and struct.unpack("<I", h[4:8])[0] == 5:
        size = max(size, struct.unpack("<I", h[8:12])[0])
print(size)' "$dir/save" 2>/dev/null || echo 0)
	file=$((file / 1024))
	pool=$(grep -m1 "build's own heap" "$log" | sed -nE 's/.*: ([0-9]+) KB at most in ([0-9]+) KB of blocks.*/\2/p')
	refused=$(grep -m1 "build's own heap" "$log" | sed -nE 's/.* ([0-9]+) allocations it had no room for.*/\1/p')
	cheap=$(grep -m1 "h2 level: memory" "$log" | sed -nE 's/.*heap peak about ([0-9]+) KB.*/\1/p')
	ticks=$(grep -cE "network test: tick [0-9]+ player 0" "$log")
	bad=$(grep -av "assertion skipped" "$log" | grep -aciE "assert|halt_and_catch_fire|segmentation")
	tags=${tags:-0} bsp=${bsp:-0} pool=${pool:-0} cheap=${cheap:-0} refused=${refused:-0}
	local tag_left=$((tag_room_kb - tags - bsp)) slot_left=-
	[ "$made" = 1 ] || why="$why not made ($(grep -m1 -oE "h2 level: $level not made.*" "$log" | sed 's/.*: //' | cut -c1-120));"
	[ "$made" = 1 ] && [ $tag_left -lt "$margin_kb" ] && why="$why tag cache: $tag_left KB left, under $margin_kb;"
	case $level in
	[0-9][0-9][a-z]_*) ;;
	*)
		slot_left=$((slot_room_kb - file))
		[ "$made" = 1 ] && [ $slot_left -lt "$margin_kb" ] && why="$why multiplayer slot: $slot_left KB left, under $margin_kb;"
		;;
	esac
	[ "$cheap" -le "$c_heap_kb" ] || why="$why C heap +$cheap KB over $c_heap_kb;"
	[ "$ticks" -gt 0 ] || why="$why never played;"
	[ "$bad" = 0 ] || why="$why $bad assertion/halt/crash lines;"
	printf "%-18s tags %5d + BSP %5d KB, %6s KB left | file %6d KB, %6s KB left | build heap %5s KB, %s refused | C heap +%s KB | ticks %3d | %s\n" \
		"$level" "$tags" "$bsp" "$tag_left" "$file" "$slot_left" "$pool" "$refused" "$cheap" "$ticks" "${why:-ok}" > "$out/$level.result"
	rm -rf "$dir/save/z" "$dir/save/t"
}

for level in $levels; do
	one "$level" &
	while [ "$(jobs -r | wc -l)" -ge "${HALO_TEST_JOBS:-4}" ]; do sleep 2; done
done
wait
status=0
for level in $levels; do
	cat "$out/$level.result" 2>/dev/null || { echo "$level: no result"; status=1; }
	grep -q "| ok$" "$out/$level.result" 2>/dev/null || status=1
done
[ $status = 0 ] && echo "h2 levels fit test: every level fits" || echo "h2 levels fit test: FAIL"
test_out_done $status
exit $status
