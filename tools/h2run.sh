#!/bin/bash
# h2run.sh MISSION|all|ce|both [fast|real] [pc|vita]: the campaign auto-run harness (Halo 2 and Halo CE).
# Plays each mission unattended (headless on PC; on the dev Vita through
# ~/halo-test-out/devvita) with "@h2run fast|real" (source/main/main.c) and the
# event log of port/linux/game/h2_run.c (HALO_H2_RUN=1), then writes per mission
#   $OUT/<mission>[-real]/run.log       the game's log
#   $OUT/<mission>/timeline.txt  the events, timed (game seconds and wall seconds)
#   $OUT/<mission>/shots/        a screenshot at each major beat (+ one a minute)
#   $OUT/<mission>/divergence.txt  the run against tools/h2run/expected/<mission>.txt
# and the table $OUT/SUMMARY.md (tools/h2run/report.py).
#   MISSION  01b, 01b_spacestation, ... or "all" (Halo 2's 15 missions in order); a10 ... d40 (Halo CE's,
#            from CE_MAPS: the Xbox maps by default), "ce" (Halo CE's 10), "both" (all 25)
#   fast     cinematics skipped, a step to the next trigger every 15 s, waited-on encounters killed
#   real     cinematics watched, no step unless no beat came for 45 s (an "assist", in the timeline)
# Environment:
#   OUT=~/halo-test-out/h2run  where the runs go     BIN=<tree>/build/linux/halo
#   LIMIT=seconds              the game time a mission gets (fast 2700, real 3600)
#   SPEED=240                  the frame cap on a fixed tick (8x real time at 240)
#   CMDS="L600:@shot x;..."    more test commands (tick:command, see main.c)
#   CE_MCC=1                   Halo CE levels from the MCC content folder (mods\\mcc_a10 ...)
#   MCC=... CE_MAPS=...        MCC's halo2 maps folder; a folder of Halo CE maps
#   ENVX="A=1 B=2"             more environment for the game
#   DIFFICULTY=0..3            the level's difficulty (default the profile's: Normal; a10 Heroic - its tutorial)
#   JOBS=1                     missions run at once with "all" (at most 2)
#   SHOTS=1                    a screenshot at every beat and step (HALO_H2_RUN_SHOTS), made into a contact
#                              sheet <mission>/index.html + $OUT/index.html (tools/h2run/sheet.py); 0: the old
#                              shots (major beats, one a minute). KEEP_BMP=1 keeps the BMPs (JPGs otherwise)
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
mission=${1:?usage: h2run.sh MISSION\|all [fast\|real] [pc\|vita]}
mode=${2:-fast}
platform=${3:-pc}
OUT=${OUT:-$HOME/halo-test-out/h2run}
BIN=${BIN:-$root/build/linux/halo}
MCC=${MCC:-$HOME/.local/share/Steam/steamapps/common/Halo The Master Chief Collection/halo2/h2_maps_win64_dx11}
CE_MAPS=${CE_MAPS:-$HOME/github/vitaprojects/halo-ce/triage/menus/data/maps}
SDL3_LIB=${SDL3_LIB:-$HOME/github/vitaprojects/halo-ce/sdl3-i686/lib}
SPEED=${SPEED:-240}
JOBS=${JOBS:-1}
SHOTS=${SHOTS:-1}
case $mode in fast) LIMIT=${LIMIT:-2700};; real) LIMIT=${LIMIT:-3600};; *) echo "mode: fast or real"; exit 2;; esac
missions="00a_introduction 01a_tutorial 01b_spacestation 03a_oldmombasa 03b_newmombasa 04a_gasgiant 04b_floodlab
05a_deltaapproach 05b_deltatowers 06a_sentinelwalls 06b_floodzone 07a_highcharity 07b_forerunnership 08a_deltacliffs 08b_deltacontrol"
ce_missions="a10 a30 a50 b30 b40 c10 c20 c40 d20 d40"
full() { for m in $missions $ce_missions; do case $m in $1|$1_*) echo $m; return;; esac; done; echo "no mission $1" >&2; exit 2; }
next() { local found=; for m in $missions; do [ -n "$found" ] && { echo $m; return; }; [ $m = $1 ] && found=1; done; echo mainmenu; }
is_ce() { case " $ce_missions " in *" $1 "*) return 0;; esac; return 1; }

run_pc() {
	local m=$1 dir=$OUT/$1$suffix nx
	nx=$(next $m)
	rm -rf "$dir"; mkdir -p "$dir/data/maps" "$dir/shots" "$dir/save"
	for f in "$CE_MAPS"/*.map; do ln -sf "$f" "$dir/data/maps/"; done
	local load="scenarios\\solo\\$m\\$m"
	if is_ce $m; then
		# (a Halo CE level: the CE maps folder's own files only - its .dat
		# resource files too - and Halo CE's path; the next level is in it)
		for f in "$CE_MAPS"/*.dat; do [ -f "$f" ] && ln -sf "$f" "$dir/data/maps/"; done
		load="levels\\$m\\$m"
		# CE_MCC=1: the player's MCC (Halo content folder) level, "mods\\mcc_<m>"; CE_MAPS stays the Xbox
		# folder (its ui.map); the game finds MCC by itself
		[ -n "${CE_MCC:-}" ] && load="mods\\mcc_$m"
	else
		for f in $m $nx shared single_player_shared mainmenu; do [ -f "$MCC/$f.map" ] && ln -sf "$MCC/$f.map" "$dir/data/maps/"; done
		for f in textures.dat sounds_neutral.dat sounds_en.dat; do ln -sf "$MCC/$f" "$dir/data/maps/"; done
	fi
	# (every command but the level's load counts from the level's start: "L")
	# (DIFFICULTY=0..3 the level's; a10 on Heroic by default: its tutorial -
	# look at five panels, follow the tech - runs only on Easy/Normal, its
	# own script's choice, and the harness cannot play it)
	local diff=${DIFFICULTY:-}; [ -z "$diff" ] && [ $m = a10 ] && diff=2
	local cmds="${diff:+20:@difficulty $diff;}30:map_name $load;L1:@h2run $mode $LIMIT${CMDS:+;$CMDS}"
	echo "$cmds" > "$dir/commands.txt"
	local wall=$(( LIMIT + 900 ))  # (the PC shared: 03b took 975 s of the old 1050)
	echo "$(date +%T) $m $mode: started (limit $LIMIT s game, $wall s wall)"
	(cd "$dir" && env -u DISPLAY LD_LIBRARY_PATH="$SDL3_LIB" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy \
		HALO_DATA_ROOT="$dir/data" HALO_SAVE_ROOT="$dir/save" HALO_NO_VSYNC=1 HALO_FIXED_TICK=1 HALO_FRAME_CAP=$SPEED \
		HALO_EXIT_AFTER=$wall HALO_FULLSCREEN=0 HALO_HIDDEN_WINDOW=1 HALO_NO_AUDIO=1 HALO_LOCAL_SOLO=1 \
		HALO_DEBUG_SCREEN_SIZE=960x540 HALO_UPDATE_AUTO=false HALO_NET_ONLINE=false HALO_PROFILE_DUMMY=1 \
		HALO_MENUS_FOLDER="$root/port/vita/app0/menus/" HALO_H2_RUN=1 HALO_H2_SCRIPT_DUMP_FILE="$dir/scripts.tsv" HALO_H2_RUN_SHOTS=$SHOTS ${ENVX:-} \
		HALO_SCREENSHOT_DIR="$dir/shots" HALO_TEST_COMMANDS="$cmds" \
		timeout -k 5 $((wall + 120)) "$BIN" > "$dir/run.log" 2>&1)
	echo "exit $?" >> "$dir/run.log"
	finish $m "$dir"
}

run_vita() {
	# (the dev Vita, ~/halo-test-out/devvita - its README: `vita run` takes the
	# rig's LOCK (queues behind other lanes), deploys the test VPK (VPK=, an
	# insider-variant test build, not --release), writes this env.txt, starts
	# the game, follows halo.log over FTP until the run's end line, restores the
	# env file it found; shots are pulled after the game ended. Never written
	# to while the game runs.)
	local m=$1 dir=$OUT/$1-vita$suffix
	local dv=${DEVVITA:-$HOME/halo-test-out/devvita}
	local vpk=${VPK:-$root/build/vita/halo.vpk} elf=${ELF:-$root/build/vita/halo.elf}
	local data=${VITA_DATA:-ux0:data/project-ark-insider}
	rm -rf "$dir"; mkdir -p "$dir/shots"
	local cmds="M30:map_name scenarios\\solo\\$m\\$m;L1:@h2run $mode $LIMIT${CMDS:+;$CMDS}"
	printf '%s\n' HALO_NO_MOVIES=1 HALO_H2_RUN=1 HALO_FRAME_TIMING=300 "HALO_SCREENSHOT_DIR=$data/shots/h2run-$m" \
		"HALO_TEST_COMMANDS=$cmds" ${VENVX:-} > "$dir/env.txt"
	local before=$(ls "$dv/results" | sort | tail -1)
	echo "$(date +%T) $m $mode (vita): waiting for the rig, then up to $(( LIMIT * 2 + 600 )) s"
	(cd "$dv" && ./vita run "$vpk" "$dir/env.txt" --elf "$elf" --timeout $(( LIMIT * 2 + 600 )) --hang 300 --no-shot \
		--done "h2run .* harness end: ") > "$dir/vita-run.txt" 2>&1
	local res=$(ls "$dv/results" | sort | tail -1)
	if [ "$res" != "$before" ]; then
		cp "$dv/results/$res/run.log" "$dir/run.log" 2>/dev/null
		cp "$dv/results/$res/summary.txt" "$dir/vita-summary.txt" 2>/dev/null
		echo "devvita result: $dv/results/$res" >> "$dir/vita-run.txt"
		(cd "$dv" && ./vita pull "$data/shots/h2run-$m" "$dir/shots") >> "$dir/vita-run.txt" 2>&1
	fi
	[ -f "$dir/run.log" ] || { echo "no log from the Vita: $dir/vita-run.txt"; return; }
	finish $m "$dir"
}

finish() {
	local m=$1 dir=$2
	python3 "$root/tools/h2run/timeline.py" "$dir/run.log" "$dir" "$root/tools/h2run/expected/$m.txt" $mode
	[ "$SHOTS" != 0 ] && python3 "$root/tools/h2run/sheet.py" "$dir" $m $mode ${KEEP_BMP:+--keep-bmp}
	python3 "$root/tools/h2run/report.py" "$OUT"
	[ "$SHOTS" != 0 ] && python3 "$root/tools/h2run/sheet.py" --index "$OUT"
	# (the checkpoint files: ~300 MB a run, of no use after it)
	[ -z "${KEEP_SAVE:-}" ] && rm -rf "$dir/save"
	echo "$(date +%T) $m $mode: $(head -1 "$dir/result.txt" 2>/dev/null)"
}

# (fast runs in <mission>/, real-time ones in <mission>-real/)
suffix=; [ $mode = real ] && suffix=-real
list=$mission
case $mission in all|h2) list=$missions;; ce) list=$ce_missions;; both) list="$missions $ce_missions";; esac
pids=()
for m in $list; do
	m=$(full $m) || exit 2
	if [ "$platform" = vita ]; then run_vita $m; continue; fi
	run_pc $m &
	pids+=($!)
	while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do wait -n; done
done
wait
