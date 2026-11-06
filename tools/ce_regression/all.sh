#!/bin/bash
# all.sh LABEL TREE: every scenario of the Halo CE regression pass on one tree's Linux build
# (run it for two trees - say v112 and v120 - one after the other, then: cmp.py v112 v120)
#   campaign a10 a30 b30 c10: the start, game_save at 600, game_revert at 900 (its checkpoint's tick in the log)
#   multiplayer with 3 bots: Blood Gulch CTF, Hang 'Em High Slayer, Sidewinder CTF and Slayer
#   Forge on Blood Gulch (the settings panel's Forge, HALO_SYSTEM_LINK_TEST=forge:9)
#   the main menu in each Menu style (the game hub skipped: HALO_HUB_START=last)
#   level changes: a10 -> a30, a10 -> a30 -> a10 and (H2=1, MCC's 03a) a10 -> 03a -> a10; the last two
#   frames compared with each other say whether a Halo 2 level left anything behind
L=$1 T=$2; here=$(cd "$(dirname "$0")" && pwd)
camp() { $here/ce.sh $T $L-$1 75 "30:map_name levels\\$1\\$1;L150:@shot a150;L450:@shot a450;L600:game_save;L700:@shot a700;L900:game_revert;L1000:@shot a1000;L1500:@shot a1500"; }
for m in a10 a30 b30 c10; do camp $m; done
$here/ce.sh $T $L-bg-ctf 70 "L300:@shot a300;L900:@shot a900;L1500:@shot a1500" local:bloodgulch:ctf
$here/ce.sh $T $L-hang-slayer 70 "L300:@shot a300;L900:@shot a900;L1500:@shot a1500" local:hangemhigh:slayer
$here/ce.sh $T $L-side-ctf 70 "L300:@shot a300;L900:@shot a900;L1500:@shot a1500" local:sidewinder:ctf
$here/ce.sh $T $L-side-slayer 50 "L300:@shot a300;L900:@shot a900" local:sidewinder:slayer
ENVX="HALO_SYSTEM_LINK_TEST=forge:9 HALO_MENU_STYLE=classic HALO_TEST_FORGE_PACKS=none" $here/ce.sh $T $L-forge 60 "L300:@shot a300;L900:@shot a900"
ENVX="HALO_MENU_STYLE=original HALO_HUB_START=last" $here/ce.sh $T $L-menu-orig 25 "200:@shot m200;500:@shot m500"
ENVX="HALO_MENU_STYLE=classic HALO_HUB_START=last" $here/ce.sh $T $L-menu-cplus 25 "200:@shot m200;500:@shot m500"
ENVX="HALO_HUB_START=last" $here/ce.sh $T $L-menu-h3 25 "200:@shot m200;500:@shot m500"
$here/ce.sh $T $L-chg-ce 85 "30:map_name levels\\a10\\a10;L300:@shot a300;L450:map_name levels\\a30\\a30;L600:@shot b600;L1200:@shot b1200"
$here/ce.sh $T $L-cec 110 "30:map_name levels\\a10\\a10;L450:map_name levels\\a30\\a30;L600:map_name levels\\a10\\a10;L1300:@shot c1300"
[ -n "$H2" ] && $here/ce.sh $T $L-chg-h2 140 "30:map_name levels\\a10\\a10;L450:map_name scenarios\\solo\\03a_oldmombasa\\03a_oldmombasa;L900:map_name levels\\a10\\a10;L1300:@shot c1300"
# frame cost: b30 and a30 twice each, without shots (cmp.py's tick and render columns)
for r in 1 2; do for m in b30 a30; do $here/ce.sh $T $L-perf$r-$m 60 "30:map_name levels\\$m\\$m"; done; done
