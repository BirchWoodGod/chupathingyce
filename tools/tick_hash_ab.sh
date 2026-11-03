#!/bin/bash
# tick_hash_ab.sh OUT MAP SECONDS "SWITCHES": the multi-core work's proof.
#
# Runs one Halo 2 multiplayer game twice on a gxm-null build (configure.py
# --linux-d3d gxm-null, compiled with -ftrivial-auto-var-init=zero: tick_hash.c)
# with HALO_TICK_HASH and HALO_FIXED_TICK=1 (every frame one tick, the bots'
# path searches in the tick): first single-threaded, then with SWITCHES (the
# step's switch, e.g. "HALO_MT_SOUND_OBSTRUCTION=1"), and compares the two
# tick by tick (tools/tick_hash_compare.py). "IDENTICAL" proves the step leaves
# the simulation exactly as it was, so it may play with other machines.
#
# Environment: CAMPAIGN and LEVELS (above), ROOT (the build's tree: build/linux/halo; default this one),
# COMMON (settings both runs get, e.g. "HALO_TICK_THREAD=1"),
# MCC (Halo 2's h2_maps_win64_dx11), CE_MAPS (Halo CE's maps), BOTS (15),
# SDL (the 32-bit SDL3's lib folder), NS (a wrapper the game runs in: a
# private network namespace), RUNS (a folder for the run data:
# OUT/a and OUT/b, deleted when the two agree unless KEEP=1).
set -u
out=${1:?OUT}; map=${2:?MAP}; seconds=${3:?SECONDS}; switches=${4:-}
root=${ROOT:-$(cd "$(dirname "$0")/.." && pwd)}
mcc=${MCC:?MCC: Halo 2s maps folder}
ce=${CE_MAPS:?CE_MAPS: Halo CEs maps folder}
sdl=${SDL:-}
mkdir -p "$out"
# (CAMPAIGN=1: the map a mission, its level made beforehand in LEVELS - a
# multiplayer game's network test is not one run to the next: its machines'
# messages keep real time)
if [ -n "${CAMPAIGN:-}" ]; then
	game=(HALO_PROFILE_DUMMY=1 "HALO_TEST_COMMANDS=30:map_name scenarios\\solo\\$map\\$map")
else
	game=(HALO_NETWORK_TEST=local:$map:slayer HALO_BOTS=${BOTS:-15})
fi
run() {
	local name=$1 extra=$2 dir="$out/$1"
	rm -rf "$dir"; mkdir -p "$dir/data/maps" "$dir/save" "$dir/data/halo2/levels"
	[ -n "${LEVELS:-}" ] && for f in "$LEVELS"/*; do ln -s "$f" "$dir/data/halo2/levels/"; done
	for f in "$ce"/*.map; do ln -s "$f" "$dir/data/maps/"; done
	for f in "$map" shared single_player_shared; do [ -e "$mcc/$f.map" ] && ln -sf "$mcc/$f.map" "$dir/data/maps/"; done
	for f in textures.dat sounds_neutral.dat sounds_en.dat; do ln -sf "$mcc/$f" "$dir/data/maps/"; done
	(cd "$dir" && env -u DISPLAY ${sdl:+LD_LIBRARY_PATH=$sdl} SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
		HALO_DATA_ROOT="$dir/data" HALO_SAVE_ROOT="$dir/save" HALO_NO_VSYNC=1 HALO_FRAME_CAP=30 HALO_EXIT_AFTER="$seconds" \
		HALO_FULLSCREEN=0 HALO_HIDDEN_WINDOW=1 HALO_MENUS_FOLDER="$root/port/vita/app0/menus/" HALO_NO_AUDIO=1 \
		HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false HALO_CUSTOM_EDITION=1 HALO_LOCAL_SOLO=1 \
		HALO_WINDOW_FLOOR_KB=22528 HALO_H2_WINDOW_LIMIT_KB=27000 HALO_H2_BUILD_HEAP_MB=52 \
		"${game[@]}" \
		HALO_FIXED_TICK=1 HALO_TICK_HASH="$dir/hash" HALO_TICK_HASH_MASK=${MASK:-1} HALO_TICK_HASH_MASK_FREE=1 \
		HALO_TICK_HASH_MASK_FRAMES=${MASKF:-2} HALO_NO_MOUTH=1 ${COMMON:-} $extra \
		${NS:-} timeout -k 5 $((seconds + 300)) "$root/build/linux/halo" > "$dir/run.log" 2>&1)
}
# (one after the other: two at once under load part at the first particles -
# tick_hash.c's MASK_FRAMES note; PARALLEL=1 runs them together)
if [ -n "${PARALLEL:-}" ]; then
	run a "" &
	run b "$switches"
	wait
else
	run a ""
	run b "$switches"
fi
# (IGNORE: allocations left out of the verdict, with commas - what two runs
# with nothing switched already differ in, named in the report)
ignore=()
for name in $(echo "${IGNORE:-}" | tr ',' ' '); do ignore+=(--ignore "$name"); done
python3 "$root/tools/tick_hash_compare.py" "${ignore[@]}" "$out/a/hash" "$out/b/hash" | tee "$out/compare.txt"
if grep -q IDENTICAL "$out/compare.txt" && [ -z "${KEEP:-}" ]; then
	rm -rf "$out/a" "$out/b"
fi
