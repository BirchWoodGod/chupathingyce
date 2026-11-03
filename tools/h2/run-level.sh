#!/bin/bash
# run-level.sh NAME SECONDS [COMMANDS]: run this tree's Linux build on one Halo 2 level, headless,
# with screenshots and a log under runs/NAME/ (the folder this is run from).
#   MAP=zanzibar      the MCC Halo 2 map's file name (zanzibar, 03a_oldmombasa, mainmenu, ...)
#   BOTS=3            bots in a multiplayer map (0 for campaign levels: CAMPAIGN=1)
#   CAMPAIGN=1        play MAP as a campaign level instead of a local Slayer game
#   MCC=...           MCC's halo2 maps folder (default: Steam's on Linux)
#   CE_MAPS=...       a folder of Halo CE maps (ui.map, bloodgulch.map, bitmaps.map, ...)
#   SDL3_LIB=...      folder of the 32-bit libSDL3.so.0, if the system has none
#   ENVX="A=1 B=2"    extra environment for the game (e.g. HALO_H2_MENU=1)
#   LAYOUT=old|new|split  where Halo 2's maps and .dat files go (below)
#                     (a machine with two GPUs: SDL's offscreen driver renders on EGL device 0 - the
#                     owner's PC's 512 MB integrated GPU, which several headless games at once run out of,
#                     crashing in the driver -; ENVX="SDL_HINT_EGL_DEVICE=1" picks the second, the RX 7900)
# COMMANDS are test commands, "L<tick>:@shot name;L<tick>:@orbit 0 3 180 -12;..." (the "@" commands are listed in source/main/main.c; plain ones are Halo console commands).
name=${1:?name} seconds=${2:?seconds} commands=${3:-}
root=$(cd "$(dirname "$0")/../.." && pwd)
MCC=${MCC:-$HOME/.local/share/Steam/steamapps/common/Halo The Master Chief Collection/halo2/h2_maps_win64_dx11}
CE_MAPS=${CE_MAPS:?set CE_MAPS to a folder of Halo CE maps}
dir=$PWD/runs/$name
rm -rf "$dir"; mkdir -p "$dir/data/maps" "$dir/shots" "$dir/save"
for f in "$CE_MAPS"/*.map; do ln -sf "$f" "$dir/data/maps/"; done
# (a Halo CE map, bloodgulch: from CE_MAPS, already linked)
# (LAYOUT: old - Halo 2's maps and .dat files in maps\ (the default, a card
# set up before Halo 2's own folder); new - both in halo2\maps; split - the
# maps in maps\, the .dat files in halo2\maps, as a play script had them)
h2maps=$dir/data/maps; h2dats=$dir/data/maps
case ${LAYOUT:-old} in
	new) h2maps=$dir/data/halo2/maps; h2dats=$h2maps;;
	split) h2dats=$dir/data/halo2/maps;;
esac
mkdir -p "$h2maps" "$h2dats"
for f in ${MAP:-zanzibar} shared single_player_shared mainmenu; do [ -f "$MCC/$f.map" ] && ln -sf "$MCC/$f.map" "$h2maps/"; done
for f in textures.dat sounds_neutral.dat sounds_en.dat; do ln -sf "$MCC/$f" "$h2dats/"; done
if [ -n "$CAMPAIGN" ]; then
	# (a campaign level: loaded by its scenario path from the main menu's first ticks; later commands count from that load, L<tick>)
	game="HALO_PROFILE_DUMMY=1"; commands="30:map_name scenarios\\solo\\${MAP}\\${MAP};$commands"
else game="HALO_NETWORK_TEST=local:${MAP:-zanzibar}:slayer HALO_BOTS=${BOTS:-3}"; fi
cd "$dir" && env ${SDL3_LIB:+LD_LIBRARY_PATH=$SDL3_LIB} SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
	HALO_DATA_ROOT="$dir/data" HALO_SAVE_ROOT="$dir/save" HALO_NO_VSYNC=1 HALO_FRAME_CAP=30 HALO_EXIT_AFTER="$seconds" \
	HALO_FULLSCREEN=0 HALO_HIDDEN_WINDOW=1 HALO_NO_AUDIO=1 HALO_LOCAL_SOLO=1 HALO_DEBUG_SCREEN_SIZE=1280x720 \
	HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false HALO_MENUS_FOLDER="$root/port/vita/app0/menus/" \
	$game $ENVX HALO_SCREENSHOT_DIR="$dir/shots" HALO_TEST_COMMANDS="$commands" \
	timeout -k 5 $((seconds + 300)) "$root/build/linux/halo" > "$dir/run.log" 2>&1
echo "exit $? - asserts: $(grep -ci assert "$dir/run.log") - log: $dir/run.log"
