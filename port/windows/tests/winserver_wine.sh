#!/bin/bash
# The Windows dedicated server (build/windows/halo-server.exe, ninja windows-server) under Wine, headless
# (no display, no window), started as run_netns_online_test.sh starts the Linux one: the -path folder becomes
# a Windows path (Z:\...). Used as HALO_TEST_SERVER with a Linux PC build for the joiners
# (configure.py --linux-net-vita), see DEDICATED_SERVER.md, "On Windows", "Testing":
#   HALO_TEST_SERVER=$PWD/port/windows/tests/winserver_wine.sh HALO_TEST_DATA=DIR_WITH_maps \
#     HALO_TEST_JOINERS=2 HALO_TEST_REJOIN=0 port/vita/tests/run_netns_online_test.sh dedicated
# WINEPREFIX (default ~/.cache/halo-winserver-prefix) and WIN_SERVER_EXE can be given
export WINEPREFIX=${WINEPREFIX:-$HOME/.cache/halo-winserver-prefix} WINEDEBUG=${WINEDEBUG:--all} WINEDLLOVERRIDES="mscoree,mshtml="
unset DISPLAY WAYLAND_DISPLAY
args=()
while [ $# -gt 0 ]; do
	if [ "$1" = -path ] && [ -n "$2" ]; then args+=(-path "$(winepath -w "$2" 2>/dev/null)"); shift 2; else args+=("$1"); shift; fi
done
exec wine ${WIN_SERVER_EXE:-$(dirname "$0")/../../../build/windows/halo-server.exe} "${args[@]}"
