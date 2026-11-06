#!/bin/bash
# ce.sh TREE NAME SECONDS COMMANDS [GAME]  - run TREE's linux build headless on Halo CE content
# (the A/B harness of the 1.2.0 Halo CE regression pass: two trees, the same scenarios, cmp.py A B compares
# their logs, frame timing and screenshots; CE_MAPS, RUNS (default .), SDL3_LIB, H2=1 adds MCC Halo 2 maps)
# GAME: "" = main menu start (campaign via map_name in COMMANDS), or a HALO_NETWORK_TEST value
tree=${1:?} name=${2:?} seconds=${3:?} commands=${4:-} game=${5:-}
CE_MAPS=${CE_MAPS:?a folder of Halo CE maps}
MCC=${MCC:-$HOME/.local/share/Steam/steamapps/common/Halo The Master Chief Collection/halo2/h2_maps_win64_dx11}
dir=${RUNS:-$PWD}/$name
rm -rf "$dir"; mkdir -p "$dir/data/maps" "$dir/shots" "$dir/save"
for f in "$CE_MAPS"/*.map "$CE_MAPS"/*.dat; do ln -sf "$f" "$dir/data/maps/"; done
if [ -n "$H2" ]; then for f in 03a_oldmombasa shared single_player_shared mainmenu; do ln -sf "$MCC/$f.map" "$dir/data/maps/"; done
  for f in textures.dat sounds_neutral.dat sounds_en.dat; do ln -sf "$MCC/$f" "$dir/data/maps/"; done; fi
g=""; [ -n "$game" ] && g="HALO_NETWORK_TEST=$game HALO_BOTS=${BOTS:-3}"
cd "$dir" && env -u DISPLAY ${SDL3_LIB:+LD_LIBRARY_PATH=$SDL3_LIB} SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
  HALO_DATA_ROOT="$dir/data" HALO_SAVE_ROOT="$dir/save" HALO_NO_VSYNC=1 HALO_FRAME_CAP=30 HALO_EXIT_AFTER="$seconds" \
  HALO_FULLSCREEN=0 HALO_HIDDEN_WINDOW=1 HALO_NO_AUDIO=1 HALO_LOCAL_SOLO=1 \
  HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false HALO_MENUS_FOLDER="$tree/port/vita/app0/menus/" HALO_PROFILE_DUMMY=1 \
  HALO_FRAME_TIMING=150 HALO_BOT_SEED=1 SDL_HINT_EGL_DEVICE=1 $g $ENVX HALO_SCREENSHOT_DIR="$dir/shots" HALO_TEST_COMMANDS="$commands" \
  timeout -k 5 $((seconds + 240)) unshare -rn sh -c 'ip link set lo up 2> /dev/null; exec "$@"' sh "$tree/build/linux/halo" > "$dir/run.log" 2>&1
echo "$name: exit $? asserts $(grep -ci assert "$dir/run.log") exc $(grep -c EXCEPTION "$dir/run.log") shots $(ls $dir/shots | wc -l)"
