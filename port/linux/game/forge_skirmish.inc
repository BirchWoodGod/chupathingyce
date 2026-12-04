/*
FORGE_SKIRMISH.INC

(Included by forge.c, for its statics.) Skirmish: a battle of two AI armies
on a multiplayer map, the player's marines against the Covenant, played in
first person as the Spartan and commanded from above. "forge skirmish start
<map>" (the console's, the tests') starts it.

A Skirmish game is a Forge game of a layout played (forge_globals.playing:
no monitor, no editing) with no layout: as the map's load is done and Forge
has brought the characters in from the campaign maps (forge_ai_tags.c), the
armies are placed at the two teams' bases (the map's CTF flags; their
spawn points round them), each squad a few Forge AI characters
(forge_place), the player's on the player's side and the enemy's on the
Covenant's, active wherever they are (a layout played otherwise leaves its
characters asleep out of the players' sight).

Squads move by Forge's AI movement (forge_ai_move.inc): every character a
mover, its goals the squad's order's (forge_skirmish_goal, asked first by
forge_ai_goal_choose):
- HOLD: where the squad was when the order was given (at the start: where
  it was placed);
- MOVE: to a point, then holding there;
- ATTACK: to a point, going for any enemy it knows of near its way or the
  point, then holding there;
- FOLLOW: after the player's Spartan.
Each member's goal is the point plus its place in a small ring round it.
The enemy's squads are ordered by the enemy commander
(forge_skirmish_enemy_think): every few seconds a squad holding at its base
is sent to ATTACK the player's nearest squad, or the player's base.

The commander view (the monitor's key, controls.forge_monitor, or Back and
the right stick's click; "forge skirmish view"): the camera leaves the
Spartan, who stands where he was, and looks down on the battle from above
(the flying camera, moved each frame: forge_skirmish_camera_input). The
Forge menu's commander screen (forge_menu.c) takes the first player's
keyboard, controller and the menus' pointer while it is up: the movement
keys or the d-pad pan, Q and E (the bumpers) turn, Page Up and Page Down
(the triggers) and the wheel zoom, the pointer at the screen's edge pans; a
left click selects the squad of the unit under it (on nothing: none), a drag
selects every squad of the player's with a unit in its box, a right click
sends the squads selected to ATTACK the point under it (or the enemy unit
under it); Tab (Y) selects the next squad, Enter (A) every squad, Escape (B)
none, and M (X) returns to the Spartan. What the input asks is done before
the next tick (forge_skirmish_update).

TAKE OVER (the commander's button, Start) drops the player into a
character of the selected squad, in first person (forge_skirmish_possess);
the monitor's key gives it back to its AI and returns to the commander view.

CONTROL POINTS (the map's Skirmish layout's, else spots found between the
bases): held by the side whose units alone stand in one for a while, each
gives its side a reinforcement every few seconds; the enemy commander sends
every other squad after them (forge_skirmish_points_*).

CAMPAIGN MISSIONS: a mission with a Skirmish layout (built in,
skirmish_builtin_layouts, or the player's saved one with both bases) is
played as a multiplayer map is: Forge leaves the mission out (its scripts,
encounters and cinematics: forge_mission_off), its scenery and vehicles
stay; the layout gives the bases a mission hasn't (no teams' flags or spawn
points), its points and blockers, and the part of the level the squads' map
covers ("bounds": an island in a sea). The roster's characters a mission
hasn't are taken of the same kind from its own (a Marine for a Marine).

Local only, as Forge is: nothing of it is sent.

SPDX-FileCopyrightText: 2026 BirchWoodGod
SPDX-License-Identifier: GPL-3.0-or-later
*/

/* ---------- constants */

#define SKIRMISH_MAXIMUM_SQUADS 16
#define SKIRMISH_MAXIMUM_MEMBERS 6
/* squads a side at the start, at most */
#define SKIRMISH_DEFAULT_SQUADS 3
/* a member's place round its squad's point (world units) */
#define SKIRMISH_FORMATION_RADIUS 1.6f
/* a goal farther than this is walked to in legs this long: the engine's
path search reaches so far over a map's ground (its table of surfaces),
not across a whole map */
#define SKIRMISH_LEG 16.f
/* the squads' map of the level's open ground (forge_skirmish_grid_*): its
cells at most this many a side, this small at least (world units), the
step up or down a cell's side that is still walked, the waypoints of a way
found this far apart (cells) */
#define SKIRMISH_GRID_SIDE 256
#define SKIRMISH_GRID_CELL 1.5f
#define SKIRMISH_GRID_STEP 0.9f
#define SKIRMISH_ROUTE_SPACING 6
#define SKIRMISH_ROUTE_POINTS 64
/* ATTACK: how far from its way or its point an enemy known of is gone for */
#define SKIRMISH_ATTACK_LEASH 14.f
/* the enemy commander thinks this often (ticks), and leaves its squads at
the base this long at the start */
/* (by difficulty: easy, normal, heroic, legendary) */
static short const skirmish_enemy_think_seconds[NUMBER_OF_FORGE_SKIRMISH_DIFFICULTIES] = { 6, 4, 3, 2 };
static short const skirmish_enemy_first_seconds[NUMBER_OF_FORGE_SKIRMISH_DIFFICULTIES] = { 25, 12, 8, 5 };
/* the commander's camera: its distance from the point it looks at (zoomed
in to out), its pitch down at either end (radians), its pan and turn rates
(per second; the pan's a share of the distance), the screen's edge that pans
(the menus' units) */
#define SKIRMISH_CAMERA_NEAR 14.f
#define SKIRMISH_CAMERA_FAR 95.f
#define SKIRMISH_CAMERA_PITCH_NEAR 0.72f
#define SKIRMISH_CAMERA_PITCH_FAR 1.18f
#define SKIRMISH_CAMERA_PAN 0.6f
#define SKIRMISH_CAMERA_TURN 1.6f
#define SKIRMISH_CAMERA_EDGE 6
/* a click picks the nearest unit this near the pointer (menu units) */
#define SKIRMISH_PICK_RADIUS 16.f
/* the units whose screen places are kept from the frame drawn */
#define SKIRMISH_MAXIMUM_SHOWN (SKIRMISH_MAXIMUM_SQUADS * SKIRMISH_MAXIMUM_MEMBERS)
/* CONTROL POINTS: a point is held by the side whose units alone stand
within its radius (height: within its reach up or down) for
SKIRMISH_CAPTURE_SECONDS (more units, sooner); a held point gives its side
one reinforcement every SKIRMISH_INCOME_SECONDS, up to SKIRMISH_MAXIMUM_TICKETS.
Points are kept this far apart, and this far from either base */
#define SKIRMISH_POINT_RADIUS 6.f
#define SKIRMISH_POINT_REACH 4.f
#define SKIRMISH_CAPTURE_SECONDS 10
#define SKIRMISH_INCOME_SECONDS 10
#define SKIRMISH_MAXIMUM_TICKETS 199
#define SKIRMISH_POINT_SPACING 18.f
#define SKIRMISH_POINT_BASE_CLEARANCE 22.f
/* a point's ground: within this of its middle's height all round */
#define SKIRMISH_POINT_FLAT 1.8f
/* the maps' built-in Skirmish layouts (skirmish_builtin_layouts), the
layout file's lines (see forge_skirmish_layout_load) */
#define SKIRMISH_BUILTIN_LAYOUTS \
	/* Blood Gulch: five points. A in the middle of the field, as far from \
	both homes; D (the open grass of the west side) and E (the foot of the \
	east ridge, by the side cave) on the middle line too, a flank each; B and \
	C a mirrored pair, each army's near point, 22 from its home: B east of \
	the player's way to the middle, C west of the enemy's (the map is turned \
	half round its middle). Bases at the flags, rally points in front of \
	them toward the middle. \
	Cover (the "object" lines): in each point's ring two logs across the way \
	between the homes, a rock either side and two small pieces inside; large \
	boulders either side of the middle lane, a nest of Covenant crates a side \
	overlooking A, rocks on the flanks' ways - every piece off a point with \
	its twin through the middle */ \
	{ "bloodgulch", \
		"point A 65.200 -120.500 0.395 6.0\n" \
		"point B 95.200 -129.500 1.235 6.0\n" \
		"point C 41.200 -108.500 1.419 6.0\n" \
		"point D 45.700 -137.000 1.134 6.0\n" \
		"point E 84.700 -105.500 1.626 6.0\n" \
		"base player 95.700 -159.400 -0.100 124.6\n" \
		"base enemy 40.200 -79.100 -0.100 -55.4\n" \
		"rally player 84.500 -143.000 0.955 0.0\n" \
		"rally enemy 51.000 -95.500 0.318 0.0\n" \
		"object 63.090 -117.460 0.971 -145.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 61.990 -122.720 0.330 154.7 0.0 -0.0 scen scenery\\rocks\\a50_rock_large\\a50_rock_large\n" \
		"object 63.230 -120.140 0.255 169.7 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 67.310 -123.540 0.747 -145.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 68.410 -118.280 0.236 -25.3 0.0 -0.0 scen scenery\\rocks\\a50_rock_large\\a50_rock_large\n" \
		"object 67.170 -120.860 0.136 -10.3 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 93.090 -126.460 1.574 -145.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 91.990 -131.720 0.884 154.7 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 93.230 -129.140 0.984 169.7 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object 97.310 -132.540 0.609 -145.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 98.410 -127.280 1.778 -25.3 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 97.170 -129.860 1.033 -10.3 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object 43.310 -111.540 1.144 34.7 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 44.410 -106.280 0.643 -25.3 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 43.170 -108.860 1.056 -10.3 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object 39.090 -105.460 0.959 34.7 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 37.990 -110.720 2.245 154.7 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 39.230 -108.140 1.395 169.7 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object 43.590 -133.960 0.950 -145.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 42.490 -139.220 1.727 154.7 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 43.730 -136.640 1.200 169.7 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object 47.810 -140.040 1.163 -145.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 48.910 -134.780 0.847 -25.3 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 47.670 -137.360 0.812 -10.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object 86.810 -108.540 1.367 34.7 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 87.910 -103.280 1.648 -25.3 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 86.670 -105.860 1.499 -10.3 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object 82.590 -102.460 1.965 34.7 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 81.490 -107.720 1.632 154.7 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 82.730 -105.140 1.755 169.7 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object 53.020 -114.330 0.763 20.0 0.0 -0.0 scen scenery\\rocks\\boulder_large_grey\\boulder_large_grey\n" \
		"object 77.380 -126.670 0.632 -160.0 0.0 -0.0 scen scenery\\rocks\\boulder_large_grey\\boulder_large_grey\n" \
		"object 63.710 -106.930 2.000 70.0 0.0 -0.0 scen scenery\\rocks\\boulder_large_grey\\boulder_large_grey\n" \
		"object 66.690 -134.070 1.702 -110.0 0.0 -0.0 scen scenery\\rocks\\boulder_large_grey\\boulder_large_grey\n" \
		"object 48.570 -105.260 0.057 40.0 0.0 -0.0 scen scenery\\rocks\\a50_rock_large\\a50_rock_large\n" \
		"object 81.830 -135.740 0.877 -140.0 0.0 -0.0 scen scenery\\rocks\\a50_rock_large\\a50_rock_large\n" \
		"object 55.240 -98.210 -0.024 10.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 75.160 -142.790 1.606 -170.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 46.320 -95.870 1.652 100.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 84.080 -145.130 0.131 -80.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 66.910 -138.780 1.673 -145.3 0.0 -0.0 scen scenery\\c_storage_large\\c_storage_large\n" \
		"object 69.150 -138.320 1.314 99.7 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 65.700 -140.710 1.760 149.7 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 63.490 -102.220 1.326 34.7 0.0 -0.0 scen scenery\\c_storage_large\\c_storage_large\n" \
		"object 61.250 -102.680 1.106 -80.3 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 64.700 -100.290 1.365 -30.3 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 87.890 -118.920 1.521 15.0 0.0 -0.0 scen scenery\\rocks\\a50_rock_large\\a50_rock_large\n" \
		"object 87.670 -114.210 1.930 60.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 45.510 -121.330 0.573 -165.0 0.0 -0.0 scen scenery\\rocks\\a50_rock_large\\a50_rock_large\n" \
		"object 45.730 -126.040 0.107 -120.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 55.450 -128.750 0.991 30.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 74.950 -113.000 1.186 -150.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" }, \
	/* Sidewinder: the automatic search's three kept (A at the bottom of the \
	U, B and C a mirrored pair halfway along the arms), and D and E, a \
	mirrored pair in the U's corners under the tunnel mouths' ledges: a chain \
	of five round the U. Bases at the flags, rally points up the arms. The \
	blocker closes the top of the ridge between the arms, which the squads' \
	map joined to the ice at its tip (a Warthog sent from B to C went up it \
	and stuck): the way between the arms goes round the tip. Cover: the \
	same ring of logs, snow rocks and small pieces at every point, snow rocks \
	beside the ways up the arms and round the bottom, a nest of crates a side \
	up its arm - mirrored left to right; B's and C's six pieces stand on \
	the ring's outer half, the inner half a clear lane (the arm's way runs \
	through the point, and Warthogs wove round a full ring) */ \
	{ "sidewinder", \
		"point A -0.900 37.800 -3.672 6.0\n" \
		"point B -21.900 9.300 -3.672 6.0\n" \
		"point C 21.600 9.300 -3.507 6.0\n" \
		"point D -21.900 31.800 -3.672 6.0\n" \
		"point E 21.600 31.800 -3.579 6.0\n" \
		"base player -32.000 -42.100 -3.700 90.0\n" \
		"base enemy 30.400 -46.100 -3.700 90.0\n" \
		"blocker -0.150 11.000 0.000 90.0 14.00 11.00 8.00\n" \
		"rally player -21.500 -27.000 -3.672 0.0\n" \
		"rally enemy 24.000 -27.000 -3.537 0.0\n" \
		"object 2.800 37.800 -3.842 90.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -0.900 41.700 -3.512 30.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 0.510 39.210 -3.702 45.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object -4.600 37.800 -3.762 90.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -0.900 33.900 -3.842 -150.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -2.310 36.390 -3.842 -135.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object -24.900 13.000 -4.024 -180.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -25.200 11.200 -3.764 135.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object -24.900 5.600 -3.842 -180.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -25.200 7.400 -3.842 -45.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object -26.500 9.300 -3.842 -60.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -23.800 9.300 -3.842 120.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -19.280 34.420 -3.842 135.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -24.660 34.560 -3.762 75.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -21.900 33.800 -3.842 90.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object -24.520 29.180 -3.762 135.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -19.140 29.040 -3.776 -105.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -21.900 29.800 -3.764 -90.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object 24.600 13.000 -3.699 0.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 24.900 11.200 -3.722 45.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object 24.600 5.600 -2.962 0.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 24.900 7.400 -3.759 -135.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object 26.200 9.300 -3.753 -120.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 23.500 9.300 -3.718 60.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 18.980 34.420 -3.529 45.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 24.360 34.560 -3.437 105.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 21.600 33.800 -3.666 90.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object 24.220 29.180 -3.842 45.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 18.840 29.040 -3.762 -75.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 21.600 29.800 -3.842 -90.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object -29.000 -10.000 -3.762 20.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 28.700 -10.000 -3.762 160.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -27.000 -2.500 -3.710 70.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 26.700 -2.500 -3.762 110.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -27.500 20.500 -3.795 110.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 27.200 20.500 -3.831 70.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -29.000 25.000 -3.762 0.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object 28.700 25.000 -3.774 -180.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocksmall\\snowrocksmall\n" \
		"object -11.500 42.500 -3.762 45.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object 11.200 42.500 -3.762 135.0 0.0 -0.0 scen scenery\\rocks\\b40_snowrocks\\snowrock\n" \
		"object -11.000 30.500 -3.683 0.0 0.0 -0.0 scen scenery\\c_storage_large\\c_storage_large\n" \
		"object 10.700 30.500 -3.842 -180.0 0.0 -0.0 scen scenery\\c_storage_large\\c_storage_large\n" \
		"object -30.000 -18.000 -3.701 -180.0 0.0 -0.0 scen scenery\\c_storage_large\\c_storage_large\n" \
		"object -27.900 -18.900 -3.482 65.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object -32.100 -18.900 -3.753 115.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 29.700 -18.000 -3.666 -180.0 0.0 -0.0 scen scenery\\c_storage_large\\c_storage_large\n" \
		"object 31.800 -18.900 -3.727 65.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 27.600 -18.900 -3.579 115.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" }, \
	/* The Silent Cartographer: the whole island. The beach is a ring (under \
	the pier south of the landing and through the east shore's cave: the \
	bounds' "under"), the player's base on the landing beach, the enemy's on \
	the far side, the east-south-east beach, as far by the north shore as by \
	the south (some 230). A on the north-east beach, as far from both; B and \
	C each army's near point along the north shore, D and E along the south, \
	two mirrored pairs. The blockers close the Forerunner buildings (the \
	pier's inside, the north beach's, the canyon's, the valley's round one), \
	the hill's doors and the shore's dead-end caves (found with "forge \
	skirmish layout grid": the floors under a roof beside the open ground), \
	and the cliff's foot beside the south-east ramp (squads sent down it to \
	E stood under the overhang there). Cover: a ring of logs, boulders and \
	small pieces at every point (the same at both of a mirrored pair), \
	boulders beside the squads' ways round the beach (pairs as far from each \
	home), a nest a side on the north shore */ \
	{ "b30", \
		"bounds -100.0 -110.0 130.0 100.0 -0.3 0.90 1\n" \
		"point A 23.800 73.800 0.408 6.0\n" \
		"point B -37.800 55.800 0.451 6.0\n" \
		"point C 68.800 30.200 1.427 6.0\n" \
		"point D -66.200 -65.800 0.446 6.0\n" \
		"point E 4.200 -53.800 3.149 6.0\n" \
		"base player -62.000 22.000 1.000 0.0\n" \
		"base enemy 76.000 -22.000 0.500 -180.0\n" \
		"blocker -53.500 -13.000 1.500 0.0 9.50 7.00 6.00\n" \
		"blocker 31.000 -19.500 3.000 0.0 5.50 7.00 6.00\n" \
		"blocker 27.000 17.000 16.500 0.0 9.00 2.50 5.00\n" \
		"blocker -2.500 49.500 -0.500 0.0 5.00 7.50 6.00\n" \
		"blocker -17.000 40.000 1.000 0.0 6.00 7.00 6.00\n" \
		"blocker -31.800 35.000 1.000 0.0 3.00 3.50 6.00\n" \
		"blocker 5.000 42.000 0.500 0.0 7.00 5.00 6.00\n" \
		"blocker 33.500 65.000 -0.500 0.0 4.50 4.50 6.00\n" \
		"blocker 36.000 49.000 5.500 0.0 3.00 3.00 6.00\n" \
		"blocker 30.000 38.000 12.500 0.0 3.00 3.00 6.00\n" \
		"blocker 27.000 50.000 9.500 0.0 3.00 3.00 6.00\n" \
		"blocker -6.000 13.000 14.500 0.0 3.00 4.50 6.00\n" \
		"blocker 27.000 17.500 16.500 0.0 6.50 3.00 6.00\n" \
		"blocker 25.500 8.500 18.500 0.0 3.50 3.00 6.00\n" \
		"blocker -17.500 16.000 13.000 0.0 3.00 3.00 6.00\n" \
		"blocker -21.000 21.000 12.000 0.0 3.00 3.00 6.00\n" \
		"blocker 16.500 -59.500 4.000 0.0 2.25 5.00 5.00\n" \
		"rally player -50.600 22.000 3.292 0.0\n" \
		"rally enemy 62.000 -20.000 0.711 0.0\n" \
		"object 27.440 74.440 0.225 100.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 23.120 77.640 -0.099 40.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 24.950 75.440 0.120 55.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 20.160 73.160 0.189 100.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 24.480 69.960 0.651 -140.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 22.650 72.160 0.358 -125.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object -34.600 57.650 0.147 120.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -39.750 59.180 0.020 60.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -37.280 57.730 0.158 75.0 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object -41.000 53.950 0.329 120.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -35.850 52.420 0.354 -120.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -38.320 53.870 0.289 -105.0 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object 70.070 26.720 1.453 20.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 72.460 31.530 0.855 -40.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 70.610 29.350 1.257 -25.0 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object 67.530 33.680 0.970 20.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 65.140 28.870 1.434 140.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 66.990 31.050 1.270 155.0 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object -62.500 -65.800 0.292 90.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -66.200 -61.900 0.291 30.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -64.790 -64.390 0.293 45.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object -69.900 -65.800 0.022 90.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object -66.200 -69.700 -0.100 -150.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -67.610 -67.210 0.048 -135.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object 7.400 -51.950 3.524 120.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 2.250 -50.420 3.041 60.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 4.720 -51.870 3.191 75.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object 1.000 -55.650 2.545 120.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_fallentrunk\\tree_leafy_fallentrunk\n" \
		"object 6.150 -57.180 3.439 -120.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 3.680 -55.730 2.945 -105.0 0.0 -0.0 scen scenery\\trees\\tree_leafy_stump_crouch\\tree_leafy_stump_crouch\n" \
		"object -58.860 43.370 0.766 50.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 63.260 2.510 2.527 120.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -17.800 61.340 0.172 70.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 62.860 53.770 0.921 10.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object -1.110 63.860 0.214 90.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 40.430 65.440 1.232 80.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 7.200 69.800 -0.001 120.0 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object 47.970 57.370 2.370 95.0 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object -62.200 -31.200 1.875 70.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object 41.970 -40.370 3.746 -135.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -62.200 -40.200 1.409 110.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 28.800 -64.660 9.557 -110.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object -39.200 -60.200 1.770 -120.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -21.200 -60.200 1.645 -100.0 0.0 -0.0 scen scenery\\rocks\\boulder\\boulder\n" \
		"object -30.200 -60.200 1.913 -80.0 0.0 -0.0 scen scenery\\rocks\\boulder_crouch\\boulder_crouch\n" \
		"object -28.800 58.500 0.032 20.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object -28.930 56.220 0.161 -5.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object -30.360 60.170 -0.071 45.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 63.500 42.000 1.248 110.0 0.0 -0.0 scen scenery\\rocks\\boulder_doublewide\\boulder_doublewide\n" \
		"object 65.780 41.870 1.183 85.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 61.830 40.440 1.388 135.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" }, \
	/* Halo (a30), its second structure bsp: the hub meadow with its river, \
	the west arm and the south-east meadow under the waterfall. The player's \
	base in the west arm at the tunnel's mouth, the enemy's at the far end of \
	the south-east meadow, 162 apart on foot. A in the fork of the river, D \
	and E on the middle line south and north of it, B and C each army's near \
	point, a mirrored pair. The blockers close the gorge south of the mesa (a \
	second, shorter way), the canyon to the rockslide, the tunnel, the path \
	to the south-west site, the exit building, and three clusters of rocks in \
	the river's bed where Warthogs wedged. Cover: the mission's own granite \
	boulders, pines and a crashed lifepod - a ring at each point with a lane \
	left clear, a gigantic boulder beside each army's way, a nest a side; a \
	Warthog parked at each base */ \
	{ "a30", \
		"bsp 1\n" \
		"bounds -575.0 22.0 -388.0 150.0 -40.0 0.90 0\n" \
		"point A -470.800 102.500 65.051 6.0\n" \
		"point B -505.000 108.000 62.925 6.0\n" \
		"point C -447.500 72.500 60.758 6.0\n" \
		"point D -478.500 84.500 62.816 6.0\n" \
		"point E -463.500 124.500 62.759 6.0\n" \
		"base player -556.000 119.000 60.000 0.0\n" \
		"base enemy -400.000 46.000 45.000 180.0\n" \
		"blocker -470.000 36.000 66.000 0.0 5.00 7.00 6.00\n" \
		"blocker -441.000 143.000 63.000 0.0 3.00 10.00 6.00\n" \
		"blocker -569.000 124.000 58.000 0.0 6.00 3.00 6.00\n" \
		"blocker -532.000 100.000 65.000 0.0 3.00 6.00 6.00\n" \
		"blocker -388.500 42.000 46.000 90.0 2.00 8.00 6.00\n" \
		"blocker -466.700 79.000 61.000 0.0 3.00 3.00 5.00\n" \
		"blocker -475.000 111.500 62.500 0.0 3.00 3.00 5.00\n" \
		"blocker -446.500 55.500 53.500 0.0 2.50 2.50 5.00\n" \
		"rally player -540.000 118.000 62.031 0.0\n" \
		"rally enemy -416.000 48.000 46.399 0.0\n" \
		"object -466.180 103.650 65.172 64.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -472.880 106.790 64.512 64.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -468.680 107.030 64.954 14.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -472.380 97.720 65.109 174.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -468.270 105.070 64.946 19.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -475.340 99.880 64.345 109.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -500.900 110.430 62.134 81.6 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -508.220 111.510 61.891 81.6 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -504.270 112.950 62.699 31.6 0.0 -0.0 scen scenery\\trees\\tree_pine\\tree_pine\n" \
		"object -505.130 102.970 62.016 -168.4 0.0 -0.0 scen scenery\\trees\\tree_pine\\tree_pine\n" \
		"object -503.320 111.190 62.151 36.6 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -508.590 104.180 62.334 126.6 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -452.210 71.780 60.581 -120.3 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -445.820 68.040 60.333 -120.3 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -450.020 68.180 60.775 -170.3 0.0 -0.0 scen scenery\\trees\\tree_pine\\tree_pine\n" \
		"object -445.490 77.120 60.695 -10.3 0.0 -0.0 scen scenery\\trees\\tree_pine\\tree_pine\n" \
		"object -450.250 70.170 60.743 -165.3 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -442.740 74.700 60.340 -75.3 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -473.880 85.650 61.378 64.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -480.580 88.790 62.963 64.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -476.380 89.030 61.412 14.9 0.0 -0.0 scen scenery\\trees\\tree_pine_tall\\tree_pine_tall\n" \
		"object -480.080 79.720 62.601 174.9 0.0 -0.0 scen scenery\\trees\\tree_pine_tall\\tree_pine_tall\n" \
		"object -475.970 87.070 61.447 19.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -483.040 81.880 62.838 109.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -461.420 120.210 64.801 64.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -468.120 123.350 88.124 64.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -465.620 119.970 64.686 14.9 0.0 -0.0 scen scenery\\trees\\tree_pine_tall\\tree_pine_tall\n" \
		"object -460.840 128.770 87.477 174.9 0.0 -0.0 scen scenery\\trees\\tree_pine_tall\\tree_pine_tall\n" \
		"object -463.850 120.910 64.142 19.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -464.390 129.670 88.791 109.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_small\\boulder_granite_small\n" \
		"object -523.960 118.370 62.295 20.0 0.0 -0.0 scen scenery\\rocks\\boulder_granite_gigantic\\boulder_granite_gigantic\n" \
		"object -425.410 68.270 53.423 -160.0 0.0 -0.0 scen scenery\\rocks\\boulder_granite_gigantic\\boulder_granite_gigantic\n" \
		"object -495.020 115.510 64.711 80.9 0.0 -0.0 scen scenery\\vehicles\\lifepod_crashed\\lifepod_crashed\n" \
		"object -496.420 113.100 63.580 55.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -495.600 118.240 65.115 105.9 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -446.220 85.520 65.028 -142.2 0.0 -0.0 scen scenery\\vehicles\\lifepod_crashed\\lifepod_crashed\n" \
		"object -443.550 86.330 69.512 -167.2 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -447.660 83.140 62.125 -117.2 0.0 -0.0 scen scenery\\rocks\\boulder_granite_large\\boulder_granite_large\n" \
		"object -557.560 126.110 60.156 -3.6 0.0 -0.0 vehi vehicles\\warthog\\warthog\n" \
		"object -398.880 38.810 46.568 172.9 0.0 -0.0 vehi vehicles\\warthog\\warthog\n" }, \
	/* Assault on the Control Room (b40), its first structure bsp's east \
	half: the middle lobe and the south-east valley, joined under the rock \
	arch. The pass to the west valley is not in play: a snow bank runs across \
	it, some 1.4 high, which the squads drop down going east and nothing \
	climbs going west. The player's base at the lobe's north-west, the \
	enemy's in the valley; A just past the arch, B and C the near points, D \
	and E the forward ones, two pairs mirrored along the one way (radius 5: \
	the lobe is small). The blockers close the south tunnel, the Forerunner \
	door, the ice path's dead end, the rock shelf south of the arch and an \
	overhang. Cover: snow boulders and Covenant crates on one half of each \
	ring, the other half a lane; none at A, whose ring is the arch's mouth, \
	two cells wide (a piece there cut the map in two). A Scorpion and a Ghost \
	parked at each base */ \
	{ "b40", \
		"bsp 0\n" \
		"bounds 112.0 -172.0 192.0 -15.0 -6.0 0.90 1\n" \
		"point A 163.000 -82.400 -3.000 5.0\n" \
		"point B 147.000 -58.000 0.000 5.0\n" \
		"point C 151.000 -107.800 0.000 5.0\n" \
		"point D 141.200 -72.200 0.000 5.0\n" \
		"point E 168.200 -105.200 0.000 5.0\n" \
		"base player 125.000 -33.000 -0.500 -60.0\n" \
		"base enemy 150.000 -140.000 -2.000 -180.0\n" \
		"blocker 161.000 -169.000 -8.000 0.0 5.00 6.00 8.00\n" \
		"blocker 171.600 -77.600 -2.000 0.0 3.00 3.25 6.00\n" \
		"blocker 131.500 -108.000 0.000 0.0 4.00 5.00 6.00\n" \
		"blocker 152.000 -93.200 -0.500 0.0 10.75 5.00 6.00\n" \
		"blocker 187.000 -85.500 -0.500 0.0 5.50 1.75 6.00\n" \
		"rally player 131.000 -47.000 0.000 0.0\n" \
		"rally enemy 147.000 -127.000 1.198 0.0\n" \
		"object 150.800 -57.900 -0.360 56.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 151.500 -56.800 -0.620 -34.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 149.900 -56.500 -0.910 132.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 145.700 -54.500 -0.730 56.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 146.400 -53.300 -0.710 -34.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 147.300 -54.800 -0.910 159.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 149.200 -54.800 -0.910 -4.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 147.800 -56.800 -0.910 86.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 142.500 -75.700 -0.840 55.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 141.700 -76.900 -0.850 -35.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 140.800 -75.400 -0.910 131.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 137.400 -72.200 -0.910 55.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 136.600 -73.400 -0.910 -35.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 138.300 -73.600 -0.910 158.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 139.000 -75.400 -0.910 -5.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 140.300 -73.400 -0.910 85.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 169.200 -108.800 0.170 -20.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 170.500 -109.300 0.760 -110.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 170.300 -107.600 0.540 56.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 171.300 -103.100 0.130 -20.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 172.600 -103.500 0.810 -110.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 171.400 -104.700 0.610 83.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 171.900 -106.500 1.040 -80.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 169.600 -105.700 -0.090 10.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 148.300 -110.400 0.130 -10.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 147.000 -110.200 0.170 -100.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 148.000 -108.800 0.110 66.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 149.400 -104.400 -0.090 -10.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 148.000 -104.200 -0.040 -100.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 148.500 -105.800 -0.010 93.5 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 147.200 -107.100 0.080 -70.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 149.500 -107.500 -0.010 20.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 136.800 -48.200 -0.390 40.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 150.000 -121.000 2.910 -140.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 133.500 -55.500 -0.490 70.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 157.000 -123.500 -1.480 -110.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 148.500 -41.500 -0.910 15.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_gigantic\\boulder_snow_gigantic\n" \
		"object 133.000 -63.000 -0.910 30.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 131.100 -63.400 -0.910 -85.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 134.300 -61.500 -0.910 -35.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 176.000 -90.000 -1.100 -120.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 177.500 -88.700 -0.850 125.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 175.600 -91.900 -1.100 175.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 121.000 -26.500 -0.487 -60.0 -0.0 -0.0 vehi vehicles\\scorpion\\scorpion\n" \
		"object 117.500 -30.500 -0.696 -60.0 2.9 0.0 vehi vehicles\\ghost\\ghost\n" \
		"object 146.000 -149.500 2.760 95.0 0.0 -0.0 vehi vehicles\\scorpion\\scorpion\n" \
		"object 156.500 -147.500 0.373 95.0 0.0 -0.0 vehi vehicles\\ghost\\ghost\n" }, \
	/* Two Betrayals (c40), its second structure bsp's north-west valley: \
	a horseshoe round the central hill (the south-east valley is past the \
	twin bridges, whose far side the squads' map does not join). The \
	player's base under the north cave's mouth, the enemy's at the south \
	end; A in the east lane, B and C the near points in the west pockets, D \
	and E where the east lane opens into each end. The blockers close the \
	corridor, the two doors, the passage under the hill's structure, the \
	arch down to the spiral, and the west lane's choke (two channels a \
	Ghost stuck in). Cover: Covenant crates and snow boulders on one half of \
	each ring; a Banshee and a Ghost parked at each base. The mission has no \
	marines: the armies are its Covenant and its Flood \
	(forge_skirmish_armies_here) */ \
	{ "c40", \
		"bsp 1\n" \
		"bounds 126.0 -512.0 206.0 -398.0 -30.0 0.90 1\n" \
		"point A 185.500 -451.000 22.400 5.0\n" \
		"point B 149.200 -430.200 22.200 6.0\n" \
		"point C 149.500 -477.500 22.200 6.0\n" \
		"point D 179.000 -428.200 22.200 6.0\n" \
		"point E 172.200 -465.200 22.200 6.0\n" \
		"base player 152.000 -405.000 22.300 -90.0\n" \
		"base enemy 155.000 -502.000 22.300 90.0\n" \
		"rally player 153.500 -420.000 22.000 0.0\n" \
		"rally enemy 157.000 -486.000 22.300 0.0\n" \
		"blocker 157.000 -394.500 16.000 0.0 3.50 14.00 10.00\n" \
		"blocker 133.500 -446.000 20.000 0.0 12.50 3.50 6.00\n" \
		"blocker 192.500 -450.000 20.000 0.0 4.50 2.50 6.00\n" \
		"blocker 166.000 -450.500 20.000 0.0 3.50 12.50 6.00\n" \
		"blocker 181.000 -504.000 18.000 0.0 8.00 17.00 10.00\n" \
		"blocker 143.500 -451.500 20.000 0.0 5.50 7.50 8.00\n" \
		"object 146.200 -426.500 22.520 0.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 145.900 -428.300 22.600 45.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 146.200 -433.900 22.610 0.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 145.900 -432.100 22.630 -45.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 144.600 -430.200 22.520 120.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 147.300 -430.200 22.770 -60.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 146.500 -473.800 22.380 0.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 146.200 -475.600 22.380 45.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 146.500 -481.200 22.380 0.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 146.200 -479.400 22.380 -45.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 144.900 -477.500 22.380 120.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 147.600 -477.500 22.380 -60.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 182.000 -424.500 22.540 0.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 182.300 -426.300 22.200 45.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 182.000 -431.900 22.050 0.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 182.300 -430.100 22.050 -45.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 183.600 -428.200 22.100 120.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 180.900 -428.200 22.050 -60.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 173.360 -460.580 22.810 37.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 171.740 -461.420 22.710 82.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 167.440 -465.020 22.150 37.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 168.700 -463.700 22.310 -8.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 169.440 -461.520 22.730 157.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 171.060 -463.680 22.360 -23.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_large\\boulder_snow_large\n" \
		"object 181.900 -453.500 22.890 90.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 188.200 -452.200 23.030 -150.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 189.600 -464.000 23.050 90.0 0.0 -0.0 scen scenery\\c_storage\\c_storage\n" \
		"object 183.000 -467.500 22.560 30.0 0.0 -0.0 scen scenery\\rocks\\boulder_snow_small\\boulder_snow_small\n" \
		"object 147.379 -404.288 22.497 -80.8 11.1 20.4 vehi vehicles\\banshee\\banshee\n" \
		"object 165.000 -405.000 22.062 -90.0 0.0 -0.0 vehi vehicles\\ghost\\ghost\n" \
		"object 140.500 -499.000 22.971 90.0 0.0 -0.0 vehi vehicles\\banshee\\banshee\n" \
		"object 160.000 -500.000 22.732 90.0 0.0 -0.0 vehi vehicles\\ghost\\ghost\n" },
/* a side's near point: this share of the shortest way from its home */
#define SKIRMISH_POINT_FORWARD 0.3f
/* a point's ring drawn in this many pieces, each end on the ground */
#define SKIRMISH_POINT_RING_SIDES 32
/* (the tests') console commands waiting their time ("forge skirmish after") */
#define SKIRMISH_MAXIMUM_AFTER 200

enum
{
	_skirmish_side_player = 0,
	_skirmish_side_enemy,
	NUMBER_OF_SKIRMISH_SIDES
};

enum
{
	_skirmish_order_hold = 0,
	_skirmish_order_move,
	_skirmish_order_attack,
	_skirmish_order_follow,
	NUMBER_OF_SKIRMISH_ORDERS
};

static char const *const skirmish_order_names[NUMBER_OF_SKIRMISH_ORDERS] = { "HOLD", "MOVE", "ATTACK", "FOLLOW" };
static char const *const skirmish_side_names[NUMBER_OF_SKIRMISH_SIDES] = { "player", "enemy" };
static char const *const skirmish_squad_names[] =
{
	"Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot", "Golf", "Hotel",
};

/* a faction's squad, by its characters' Forge names (forge_palette_find):
the first leads; its words; the AI team its army is on when it is the
enemy's (the player's is always the player's) */
#define SKIRMISH_ROSTER_SIZE 4
static struct
{
	char const *name;
	char const *roster[SKIRMISH_ROSTER_SIZE];
	unsigned char enemy_team;
	/* the vehicle its riding squads have (the campaign's first, then the
	map's own; NULL: none), and its words */
	char const *vehicle;
	char const *vehicle_name;
} const skirmish_factions[NUMBER_OF_FORGE_SKIRMISH_FACTIONS] =
{
	{ "MARINES", { "Marine Armored Assault Rifle Major", "Marine Assault Rifle", "Marine Armored Assault Rifle",
		"Marine Assault Rifle" }, FORGE_AI_TEAM_COVENANT, "warthog", "WARTHOG" },
	{ "COVENANT", { "Elite Minor Plasma Rifle", "Grunt Minor Plasma Pistol", "Jackal Minor Plasma Pistol",
		"Grunt Minor Needler" }, FORGE_AI_TEAM_COVENANT, "ghost", "GHOST" },
	{ "FLOOD", { "Floodcombat Elite Plasma Rifle", "Floodcombat Human Assault Rifle", "Floodcombat Human Shotgun",
		"Floodcombat Human Assault Rifle" }, FORGE_AI_TEAM_FLOOD, "warthog", "WARTHOG" },
	{ "SENTINELS", { "Sentinel Major", "Sentinel", "Sentinel", "Sentinel" }, FORGE_AI_TEAM_SENTINEL, NULL, "" },
};
/* REINFORCEMENTS: the characters a side brings back, in a wave every
SKIRMISH_WAVE_SECONDS at its base, its squads filled up again */
static short const skirmish_tickets[FORGE_SKIRMISH_REINFORCEMENT_CHOICES] = { 0, 24, 48, 96 };
static char const *const skirmish_tickets_names[FORGE_SKIRMISH_REINFORCEMENT_CHOICES] = { "NONE", "24 A SIDE", "48 A SIDE",
	"96 A SIDE" };
#define SKIRMISH_WAVE_SECONDS 30
static char const *const skirmish_difficulty_names[NUMBER_OF_FORGE_SKIRMISH_DIFFICULTIES] =
{
	"EASY", "NORMAL", "HEROIC", "LEGENDARY",
};

/* ---------- structures */

struct skirmish_squad
{
	short side;
	char name[16];
	short member_count;
	/* the members: their Forge placed ids (forge_placed's id) */
	long member_ids[SKIRMISH_MAXIMUM_MEMBERS];
	short order;
	real_point3d order_point;
	long order_tick;
	boolean selected;
	/* where it was placed, and its faction's roster (reinforcements come
there, of it) */
	real_point3d home;
	short faction;
	/* (a riding squad) its vehicle's placed id, NONE */
	long vehicle_id;
	/* where it was put (the tests' "reach" puts it back there) */
	real_point3d vehicle_home;
	real_vector3d vehicle_forward;
	/* the way to its order's point on the squads' map, found as the order
	was given (from where the squad stood): its waypoints */
	short route_count;
	real_point3d route[SKIRMISH_ROUTE_POINTS];
	/* each member's cover (forge_skirmish_cover_spot): its cover and spot
	(their number plus one; 0 none), where, and when it was chosen */
	long cover_code[SKIRMISH_MAXIMUM_MEMBERS];
	real_point3d cover_spot[SKIRMISH_MAXIMUM_MEMBERS];
	long cover_tick[SKIRMISH_MAXIMUM_MEMBERS];
	/* under fire on the march (forge_skirmish_member_cover): when a member
	was last fired on, when the squad halted for cover (0: marching) and
	where, and until when it pushes on after a halt */
	long fire_tick;
	long halt_tick;
	real_point3d halt_point;
	long push_until;
	/* (the enemy commander's) the control point it is parked on, plus one
	(0: none): forge_skirmish_enemy_think */
	short garrison;
};

/* a control point: where, its hold (-1 the enemy's to 1 the player's), its
holder (NONE, or a side), and the units of each side in it at the last look */
struct skirmish_point
{
	real_point3d position;
	/* its radius (world units: SKIRMISH_POINT_RADIUS, or its marker's in the
	map's Skirmish layout) */
	real radius;
	real control;
	short owner;
	short present[NUMBER_OF_SKIRMISH_SIDES];
	/* the ground's height round its edge (its ring follows the ground) */
	real ring_z[SKIRMISH_POINT_RING_SIDES];
};

/* a unit drawn last frame, where it was on the screen (the menus' units) */
struct skirmish_shown
{
	long object_index;
	short squad_index;
	real x, y;
};

/* a press of the pointer's on the HUD (a card, the minimap, a button): what
it does is done before the next tick */
enum
{
	_skirmish_hud_none = 0,
	_skirmish_hud_card,
	_skirmish_hud_minimap,
	_skirmish_hud_button,
	/* the map overlay (MAP) */
	_skirmish_hud_overlay,
};

/* ---------- globals */

static struct
{
	/* a Skirmish game asked for, and this map's: its armies placed */
	boolean requested;
	boolean active;
	boolean placed;
	long start_tick;
	struct forge_skirmish_setup setup;
	short squad_count;
	struct skirmish_squad squads[SKIRMISH_MAXIMUM_SQUADS];
	real_point3d bases[NUMBER_OF_SKIRMISH_SIDES];
	long enemy_think_tick;
	/* reinforcements left a side, the next wave's tick; the end: 0 on, 1
	the player's side won, 2 lost */
	short tickets[NUMBER_OF_SKIRMISH_SIDES];
	long wave_tick;
	short result;
	long place_tried_tick;
	/* the control points, when they were last looked at, the next income */
	short point_count;
	struct skirmish_point points[FORGE_SKIRMISH_MAXIMUM_POINTS];
	long point_tick;
	long income_tick;
	/* (the tests' "reach") each side's first squad sent from its home to each
	point in turn, given a time to get there: the job under way, when it
	started, the time given (ticks), the arrivals */
	boolean reach_active;
	short reach_job;
	short reach_job_count;
	long reach_tick;
	long reach_limit;
	short reach_arrived;
	struct
	{
		short squad_index;
		short point_index;
	} reach_jobs[NUMBER_OF_SKIRMISH_SIDES * FORGE_SKIRMISH_MAXIMUM_POINTS];
	/* the commander view */
	boolean commander;
	boolean toggle_was_down;
	real_point3d focus;
	real yaw;
	real distance;
	/* the distance it is at, nearer than distance where the level is in the
	way */
	real pulled;
	/* the flying camera as last set (its deltas are taken from it) */
	real_point3d camera_position;
	real camera_yaw;
	real camera_pitch;
	/* the commander screen's input (forge_menu.c's): what is held, and the
	pointer */
	unsigned int held;
	unsigned int held_before;
	boolean pointer_valid;
	short pointer_x, pointer_y;
	signed char wheel;
	boolean left_was_down;
	boolean dragging;
	short drag_x0, drag_y0;
	/* asked by the input, done before the next tick */
	boolean select_pending;
	short select_x0, select_y0, select_x1, select_y1;
	boolean select_add;
	boolean order_pending;
	/* the map overlay is up (MAP, pad Back) */
	boolean map_overlay;
	short order_x, order_y;
	boolean view_toggle_pending;
	/* the frame drawn: its camera, and the units' places on the screen */
	boolean view_valid;
	struct render_camera view_camera;
	struct render_frustum view_frustum;
	short shown_count;
	struct skirmish_shown shown[SKIRMISH_MAXIMUM_SHOWN];
	/* a line for the HUD, until when (system_milliseconds) */
	char notice[96];
	unsigned long notice_until;
	/* the log's: orders given */
	long orders_given;
	/* what a right click orders (ATTACK or MOVE: the order buttons) */
	short right_order;
	/* a press on the HUD and where it is done */
	short hud_press;
	short hud_pending;
	short hud_x, hud_y;
	/* possession: the player drives one of his squads' characters (its
	placed id, its actor's variant to give back, its squad), the Spartan
	waiting where he stood; the unit a click picked last; a possession
	asked (the TAKE OVER button, Start) */
	boolean possessing;
	long possessed_id;
	long possessed_variant;
	short possessed_squad;
	long spartan_unit;
	long picked_object;
	boolean possess_pending;
	/* (first person) the quick order's key, and when it was last pressed */
	boolean quick_was_down;
	long quick_tick;
	/* (the tests') console commands run this many ticks after the armies
	are placed, in turn */
	short after_count;
	short after_next;
	struct
	{
		long tick;
		char text[120];
	} after[SKIRMISH_MAXIMUM_AFTER];
} forge_skirmish;

/* the Skirmish layout tools (a Forge game of the map, the monitor placing
the SKIRMISH LAYOUT markers): when the session started (the tests' timed
commands), the squads' map and the walks from each home made for the
layout as it was last (its bases' and blockers' places: hash), the homes */
static struct
{
	boolean started;
	long start_tick;
	long check_tick;
	boolean ready;
	unsigned long hash;
	boolean has_home[NUMBER_OF_SKIRMISH_SIDES];
	real_point3d homes[NUMBER_OF_SKIRMISH_SIDES];
	/* a control point's ring on the ground, kept while it stands still */
	struct
	{
		long id;
		real_point3d position;
		real radius;
		real ring_z[SKIRMISH_POINT_RING_SIDES];
	} rings[FORGE_SKIRMISH_MAXIMUM_POINTS];
} forge_skirmish_editor;

/* ---------- private code */

/* ---- the map's Skirmish layout: Forge's SKIRMISH LAYOUT markers (control
points, each army's base and rally point, blockers) in the session's marker
table, read from the map's layout file as a Forge game or a Skirmish game of
the map loads (forge_skirmish_layout_load) */

/* how many of a kind (NONE: of every kind) */
static short forge_skirmish_layout_count(
	short kind)
{
	short index, count = 0;

	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];

		if (forge_spawn_is_skirmish(spawn) && (kind == NONE || spawn->kind == kind))
			count++;
	}
	return count;
}

/* a side's base or rally point (NULL: none) */
static struct forge_spawn const *forge_skirmish_layout_side(
	short kind,
	short side)
{
	short index;

	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		if (forge_globals.spawns[index].kind == kind && forge_globals.spawns[index].channel == side)
			return &forge_globals.spawns[index];
	}
	return NULL;
}

static real forge_skirmish_layout_radius(
	struct forge_spawn const *spawn)
{
	return skirmish_layout_radii[PIN(spawn->option, 0, SKIRMISH_LAYOUT_RADII - 1)];
}

/* where a marker is (the one held: where it is held) */
static void forge_skirmish_layout_position(
	struct forge_spawn const *spawn,
	real_point3d *position)
{
	*position = spawn->id == forge_globals.held_marker_id ? forge_globals.held_marker_position : spawn->home.position;
}

/* the ground under a point of the map, looking down from high
over it; FALSE for none */
static boolean forge_skirmish_ground(real x, real y, real above, real_point3d *ground);
static short forge_skirmish_objects_place(void);
static short forge_skirmish_hud_at(short x, short y, short *which);
static boolean forge_skirmish_map_point(short x, short y, real_point3d *point);
static void forge_skirmish_point_ring_heights(real_point3d const *position, real radius, real *ring_z);


static boolean forge_skirmish_active(
	void)
{
	return forge_skirmish.active;
}

static void forge_skirmish_notice(
	char const *format,
	...)
{
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(forge_skirmish.notice, sizeof(forge_skirmish.notice), format, arguments);
	va_end(arguments);
	forge_skirmish.notice_until = system_milliseconds() + 3000;
	platform_log("skirmish: %s", forge_skirmish.notice);
}

static struct forge_placed *forge_skirmish_placed_of_id(
	long id)
{
	short index;

	for (index = 0; index < forge_globals.placed_count && index < FORGE_MAXIMUM_OBJECTS; index++)
	{
		if (forge_globals.placed[index].id == id)
			return &forge_globals.placed[index];
	}
	return NULL;
}

/* a member's unit, alive; NONE when it is dead or gone */
static long forge_skirmish_member_unit(
	long id)
{
	struct forge_placed *placed = forge_skirmish_placed_of_id(id);
	struct object_datum *object;

	if (!placed || !forge_object_alive(placed->object_index))
		return NONE;
	object = object_get(placed->object_index);
	if (TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		return NONE;
	return placed->object_index;
}

static short forge_skirmish_squad_alive(
	struct skirmish_squad const *squad)
{
	short index, alive = 0;

	for (index = 0; index < squad->member_count; index++)
	{
		if (forge_skirmish_member_unit(squad->member_ids[index]) != NONE)
			alive++;
	}
	return alive;
}

/* where a squad stands: its living members' middle (FALSE: none alive) */
static boolean forge_skirmish_squad_center(
	struct skirmish_squad const *squad,
	real_point3d *center)
{
	short index, alive = 0;

	center->x = center->y = center->z = 0.f;
	for (index = 0; index < squad->member_count; index++)
	{
		long unit_index = forge_skirmish_member_unit(squad->member_ids[index]);
		real_point3d origin;

		if (unit_index == NONE)
			continue;
		object_get_origin(unit_index, &origin);
		center->x += origin.x;
		center->y += origin.y;
		center->z += origin.z;
		alive++;
	}
	if (!alive)
		return FALSE;
	center->x /= (real)alive;
	center->y /= (real)alive;
	center->z /= (real)alive;
	return TRUE;
}

/* the squad and place of a Forge character (by its placed id); NONE */
static short forge_skirmish_squad_of_id(
	long id,
	short *member)
{
	short squad_index, index;

	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];

		for (index = 0; index < squad->member_count; index++)
		{
			if (squad->member_ids[index] == id)
			{
				if (member)
					*member = index;
				return squad_index;
			}
		}
	}
	return NONE;
}

/* a member's own place in its squad's ring round a point */
static void forge_skirmish_formation_point(
	struct skirmish_squad const *squad,
	short member,
	real_point3d const *point,
	real_point3d *result)
{
	*result = *point;
	if (squad->member_count > 1)
	{
		real angle = (real)member * (real)(2.0 * 3.14159265358979) / (real)squad->member_count + 0.4f;

		result->x += cosine(angle) * SKIRMISH_FORMATION_RADIUS;
		result->y += sine(angle) * SKIRMISH_FORMATION_RADIUS;
	}
}

/* the player's unit (the Spartan), NONE */
static long forge_skirmish_player_unit(
	void)
{
	long player_index = local_player_get_player_index(forge_globals.local_player_index);

	return player_index != NONE ? player_get(player_index)->unit_index : NONE;
}

/* ---- the squads' map: the level's open ground as a grid of cells, each
the height of the ground there seen from above (NONE: none, or too
steep), two cells beside each other joined when the step between them is
walked. A way across the map is searched on it (the engine's own path
search reaches a few dozen units: a squad walks the waypoints, and the
engine's search finds the way between two of them) */

static struct
{
	boolean built;
	real x0, y0, cell;
	short width, height;
	float heights[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
	/* the search's */
	float cost[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
	long parent[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
	unsigned char state[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
	long heap[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
	long heap_count;
	long searches;
	long walkable;
	/* each cell's piece of ground (the cells joined to it), and each
piece's size: a squad's way starts and ends on a large one */
	unsigned short piece[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
	long piece_sizes[1024];
	short piece_count;
	/* the walkable cells' bounds (the minimap's) */
	real walk_x0, walk_y0, walk_x1, walk_y1;
} forge_skirmish_grid;

#define SKIRMISH_GRID_NONE (-100000.f)

/* the part of the level the squads' map covers, when the map's Skirmish
layout says ("bounds x0 y0 x1 y1 [floor [step]]"): a campaign mission's level
is an island in a sea some 2000 units across, its cells too coarse to walk
on otherwise; ground under the floor (the sea's bottom) is not walked; the
step up or down a cell's side walked (SKIRMISH_GRID_STEP: a mission's hills
are steeper than a multiplayer map's, and its slopes walked) */
static struct
{
	boolean set;
	real x0, y0, x1, y1;
	real floor;
	real step;
	/* the ground under what stands over it walked too (forge_skirmish_grid_under) */
	boolean under;
	/* (a mission of several structure bsps) the one its Skirmish is played
	in, plus one (0: the one the mission's start is in): the layout's "bsp N"
	line. The player spawns at the layout's player's base in it
	(forge_skirmish_spawn_location) */
	short bsp_plus_one;
} forge_skirmish_bounds;

static real forge_skirmish_grid_step(
	void)
{
	return forge_skirmish_bounds.set && forge_skirmish_bounds.step > 0.f ? forge_skirmish_bounds.step : SKIRMISH_GRID_STEP;
}
/* a piece of ground this small is a ledge, a platform or a roof: no way
starts or ends on one */
#define SKIRMISH_GRID_SMALL_PIECE 60

static short const skirmish_grid_steps[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };

/* the cell beside a cell in a direction (the first four straight, the rest
diagonal) when the two are joined: walkable, the step between them walked
(a diagonal's: both cells beside it walkable); NONE */
static long forge_skirmish_grid_joined(
	long cell,
	short direction)
{
	long x = cell % SKIRMISH_GRID_SIDE, y = cell / SKIRMISH_GRID_SIDE;
	long nx = x + skirmish_grid_steps[direction][0], ny = y + skirmish_grid_steps[direction][1];
	long next = ny * SKIRMISH_GRID_SIDE + nx;
	float here = forge_skirmish_grid.heights[cell], height;

	if (nx < 0 || ny < 0 || nx >= forge_skirmish_grid.width || ny >= forge_skirmish_grid.height)
		return NONE;
	height = forge_skirmish_grid.heights[next];
	if (height == SKIRMISH_GRID_NONE || (real)fabs(height - here) > forge_skirmish_grid_step() * (direction < 4 ? 1.f : 1.4142f))
		return NONE;
	if (direction >= 4 && (forge_skirmish_grid.heights[y * SKIRMISH_GRID_SIDE + nx] == SKIRMISH_GRID_NONE ||
		forge_skirmish_grid.heights[ny * SKIRMISH_GRID_SIDE + x] == SKIRMISH_GRID_NONE))
	{
		return NONE;
	}
	return next;
}

/* the ground under the ground seen from above (the layout's bounds' "under"):
a cell's floors below its top surface with a character's headroom, the
highest first. The squads' map has one height a cell, and from above an
island's ring of beach is cut wherever something stands over it (a pier, a
rock arch, a cliff's overhang): the halves of The Silent Cartographer's
island were two pieces of ground. With these, the open ground is grown
under what stands over it (forge_skirmish_grid_grow): a cell takes a floor
under its top when that joins it to the open ground beside it and its top
doesn't. The floors of a building's inside are grown into the same way:
the layout's blockers close its doors */
#define SKIRMISH_GRID_UNDER 3
#define SKIRMISH_GRID_HEADROOM 2.f
static float skirmish_grid_under[SKIRMISH_GRID_UNDER][SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
/* the cells whose height is a floor under their top (the tests' "layout grid") */
static unsigned char skirmish_grid_grown[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
/* every cell's top surface as seen from above, walked or not (NONE: none):
the commander's camera keeps over it - a cell's height may be a floor under
it, or none where a blocker closes it */
static float skirmish_grid_tops[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
/* the cells one of the layout's objects closes (forge_skirmish_cover_build):
not walked through, but open ground to a control point's check - cover in
its ring is what the ring is for */
static unsigned char skirmish_grid_covered[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];
/* (their ground's height: the walks from the homes - forge_skirmish_grid_flood,
the layout's readout - are the ground's, measured as if the objects were
not there, so a rock beside a way doesn't make a mirrored pair of points
"not balanced" by a cell or two) */
static float skirmish_grid_covered_heights[SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];

/* a Skirmish blocker's cells closed on the squads' map: those whose middle
is in its box (half a cell round it, a squad's width), the ground there
within its height; how many */
static long forge_skirmish_grid_block(
	struct forge_spawn const *spawn)
{
	real_vector3d forward = spawn->home.forward;
	real margin = forge_skirmish_grid.cell * 0.5f + 0.3f;
	real half_width = spawn->volume_size[0] * FORGE_FILE_VOLUME_SIZE_UNIT + margin;
	real half_length = spawn->volume_size[1] * FORGE_FILE_VOLUME_SIZE_UNIT + margin;
	real height = spawn->volume_size[2] * FORGE_FILE_VOLUME_SIZE_UNIT;
	real reach = square_root(half_width * half_width + half_length * half_length);
	long x0, y0, x1, y1, x, y, closed = 0;

	forward.k = 0.f;
	if (normalize3d(&forward) < 0.0001f)
		forward = *global_forward3d;
	x0 = MAX(0, (long)((spawn->home.position.x - reach - forge_skirmish_grid.x0) / forge_skirmish_grid.cell));
	y0 = MAX(0, (long)((spawn->home.position.y - reach - forge_skirmish_grid.y0) / forge_skirmish_grid.cell));
	x1 = MIN((long)forge_skirmish_grid.width - 1, (long)((spawn->home.position.x + reach - forge_skirmish_grid.x0) /
		forge_skirmish_grid.cell));
	y1 = MIN((long)forge_skirmish_grid.height - 1, (long)((spawn->home.position.y + reach - forge_skirmish_grid.y0) /
		forge_skirmish_grid.cell));
	for (y = y0; y <= y1; y++)
	{
		for (x = x0; x <= x1; x++)
		{
			float *cell_height = &forge_skirmish_grid.heights[y * SKIRMISH_GRID_SIDE + x];
			real dx = forge_skirmish_grid.x0 + ((real)x + 0.5f) * forge_skirmish_grid.cell - spawn->home.position.x;
			real dy = forge_skirmish_grid.y0 + ((real)y + 0.5f) * forge_skirmish_grid.cell - spawn->home.position.y;
			real along = dx * forward.i + dy * forward.j;
			real across = dy * forward.i - dx * forward.j;

			short layer;

			if ((real)fabs(along) > half_length || (real)fabs(across) > half_width)
				continue;
			/* (and its floors under, forge_skirmish_grid_under) */
			for (layer = 0; layer < SKIRMISH_GRID_UNDER; layer++)
			{
				float *under = &skirmish_grid_under[layer][y * SKIRMISH_GRID_SIDE + x];

				if (*under != SKIRMISH_GRID_NONE && *under >= spawn->home.position.z - 2.f &&
					*under <= spawn->home.position.z + height + 0.5f)
				{
					*under = SKIRMISH_GRID_NONE;
				}
			}
			if (*cell_height == SKIRMISH_GRID_NONE || *cell_height < spawn->home.position.z - 2.f ||
				*cell_height > spawn->home.position.z + height + 0.5f)
			{
				continue;
			}
			*cell_height = SKIRMISH_GRID_NONE;
			closed++;
		}
	}
	return closed;
}

/* a cell's floors under its top surface (at top_z), into the table */
static void forge_skirmish_grid_under_sample(
	struct structure_bsp const *bsp,
	long cell,
	real x,
	real y,
	real top_z)
{
	real ceiling = top_z;
	short found = 0, tries;

	for (tries = 0; tries < 8 && found < SKIRMISH_GRID_UNDER; tries++)
	{
		struct collision_result collision;
		real_point3d from;
		real_vector3d down;

		from.x = x;
		from.y = y;
		from.z = ceiling - 0.05f;
		down.i = down.j = 0.f;
		down.k = bsp->world_bounds.z0 - from.z;
		if (down.k >= -0.1f || !collision_test_vector(FLAG(_collision_test_structure_bit) |
			FLAG(_collision_test_front_facing_surfaces_bit), &from, &down, NONE, &collision))
		{
			break;
		}
		if (collision.plane.n.k > 0.7f && ceiling - collision.point.z >= SKIRMISH_GRID_HEADROOM &&
			collision.point.z >= forge_skirmish_bounds.floor)
		{
			skirmish_grid_under[found++][cell] = (float)collision.point.z;
		}
		/* (what is under that floor: the next ceiling) */
		from.z = collision.point.z - 0.05f;
		down.k = bsp->world_bounds.z0 - from.z;
		if (down.k >= -0.1f || !collision_test_vector(FLAG(_collision_test_structure_bit), &from, &down, NONE, &collision))
			break;
		ceiling = MIN(collision.point.z, from.z - 0.05f);
	}
}

/* the open ground grown under what stands over it: from every cell of the
largest piece of ground (the level's open ground), a cell beside it that
its height doesn't join (none there, a step too high, or another piece: a
pier's top, a roof, the cliff top a cave runs under) takes its floor under
that does; how many took one */
static long forge_skirmish_grid_grow(
	void)
{
	long grown = 0, count = 0, at = 0, cell;
	long *queue = forge_skirmish_grid.heap;
	short largest = 0, piece;

	for (piece = 1; piece <= forge_skirmish_grid.piece_count; piece++)
	{
		if (!largest || forge_skirmish_grid.piece_sizes[piece] > forge_skirmish_grid.piece_sizes[largest])
			largest = piece;
	}
	for (cell = 0; cell < SKIRMISH_GRID_SIDE * forge_skirmish_grid.height; cell++)
	{
		if (forge_skirmish_grid.heights[cell] != SKIRMISH_GRID_NONE && forge_skirmish_grid.piece[cell] == largest)
			queue[count++] = cell;
	}
	while (at < count)
	{
		long x, y;
		short direction;
		float here;

		cell = queue[at++];
		x = cell % SKIRMISH_GRID_SIDE;
		y = cell / SKIRMISH_GRID_SIDE;
		here = forge_skirmish_grid.heights[cell];
		for (direction = 0; direction < 4; direction++)
		{
			long nx = x + skirmish_grid_steps[direction][0], ny = y + skirmish_grid_steps[direction][1];
			long next = ny * SKIRMISH_GRID_SIDE + nx;
			short layer;

			if (nx < 0 || ny < 0 || nx >= forge_skirmish_grid.width || ny >= forge_skirmish_grid.height || skirmish_grid_grown[next])
				continue;
			if (forge_skirmish_grid.heights[next] != SKIRMISH_GRID_NONE &&
				((real)fabs(forge_skirmish_grid.heights[next] - here) <= forge_skirmish_grid_step() ||
				forge_skirmish_grid.piece[next] == largest))
			{
				continue;
			}
			for (layer = 0; layer < SKIRMISH_GRID_UNDER; layer++)
			{
				float under = skirmish_grid_under[layer][next];

				if (under != SKIRMISH_GRID_NONE && (real)fabs(under - here) <= forge_skirmish_grid_step())
				{
					forge_skirmish_grid.heights[next] = under;
					skirmish_grid_grown[next] = 1;
					queue[count++] = next;
					grown++;
					break;
				}
			}
		}
	}
	return grown;
}

/* ---- the layout's objects and the squads' cover. A Skirmish layout places
objects of the Forge palette (its file's "object" lines: boulders, crates,
barricades, wreckage - cover round the control points and along the lanes
between them), put down as the map loads as any Forge object is (forge_place):
a Skirmish game's scenery, a Forge game's objects to move, turn, delete and
add to, saved back with the layout.

The engine's own AI knows them as it knows any object in its way: its path
following steers round them (path_obstacles.c's discs). It does not take
cover behind them: a campaign encounter's characters fight from the firing
positions its designer placed, and Forge's characters are free actors, with
none. So Skirmish gives its squads cover itself: each object that stands
over the ground is measured (its footprint and height, by lines cast down
on it: forge_skirmish_cover_build), its cells closed on the squads' map (a
squad's way, and its vehicle's, goes round it), and the spots round it kept;
a squad at its order's point takes them, each member the spot that puts the
object between it and the enemy it knows of (or the enemy's side of the
map), from which it still has a line to fire - over a low object, round the
edge of a tall one (forge_skirmish_cover_spot) */

#define SKIRMISH_LAYOUT_OBJECTS 128
#define SKIRMISH_LAYOUT_PATH_SIZE 112
/* the spots round an object (directions), how far from its edge one is,
how near a squad's point an object is its cover, how near its point a
member takes cover (farther, it marches), the height a character standing
fires over, its eyes' height, how often a member chooses again (ticks) */
#define SKIRMISH_COVER_SPOTS 12
#define SKIRMISH_COVER_STAND 0.6f
#define SKIRMISH_COVER_REACH 10.f
#define SKIRMISH_COVER_ARRIVED 9.f
#define SKIRMISH_COVER_LOW 0.5f
#define SKIRMISH_COVER_EYES 0.6f
#define SKIRMISH_COVER_TICKS 120
/* an object's footprint is looked for this far from its middle at most */
#define SKIRMISH_COVER_FOOTPRINT 5.f
/* the cover in all: the layout's objects and the map's own scenery (its
rocks, trees, crates: forge_skirmish_cover_map) */
#define SKIRMISH_COVER_MOST 640
/* a squad on the march is under fire while a member was hurt, or saw an
enemy this near, within these ticks; it halts in cover this long at most
(ATTACK; MOVE), then pushes on for a while before it may halt again; its
cover is looked for round where it halted, by members this near it */
#define SKIRMISH_FIRE_CLOSE 18.f
#define SKIRMISH_FIRE_KNOWN 35.f
#define SKIRMISH_FIRE_TICKS (4 * TICKS_PER_SECOND)
#define SKIRMISH_HALT_ATTACK_TICKS (15 * TICKS_PER_SECOND)
#define SKIRMISH_HALT_MOVE_TICKS (8 * TICKS_PER_SECOND)
#define SKIRMISH_PUSH_TICKS (8 * TICKS_PER_SECOND)
#define SKIRMISH_HALT_NEAR 14.f

struct skirmish_layout_object
{
	unsigned long group_tag;
	char path[SKIRMISH_LAYOUT_PATH_SIZE];
	real_point3d position;
	/* yaw, pitch, roll (radians: forge_facing_from_angles) */
	float angles[3];
};

static struct
{
	/* the layout file's objects as read; to be placed (the map's tags in) */
	short count;
	boolean pending;
	/* (a Forge game) the session's objects are the layout's: placed from it,
	and written back by its save (a session of a named layout keeps its own
	objects, and the file's object lines are kept as they were) */
	boolean session;
	struct skirmish_layout_object objects[SKIRMISH_LAYOUT_OBJECTS];
} forge_skirmish_objects;

struct skirmish_cover
{
	long object_index;
	/* its footprint's middle on the ground, its height over it, how far its
	edge is from the middle in each direction */
	real_point3d center;
	real height;
	real radius;
	real reach[SKIRMISH_COVER_SPOTS];
	/* the map's own (a rock, a tree of the level), not the layout's */
	boolean map_own;
};

static struct
{
	short count;
	struct skirmish_cover covers[SKIRMISH_COVER_MOST];
	/* how many are the map's own, and the cells those close */
	short map_count;
	long map_closed;
	/* (the log's) spots taken, and members seen standing at theirs; halts
	of squads under fire on the march */
	long chosen;
	long halts;
} forge_skirmish_cover;

/* whether a placed entry is an object of the layout that may be cover:
scenery or a machine, there */
static boolean forge_skirmish_cover_object(
	struct forge_placed const *placed)
{
	short type;

	if (placed->ai || placed->object_index == NONE || !object_try_and_get(placed->object_index))
		return FALSE;
	type = object_get_type(placed->object_index);
	return type == _object_type_scenery || type == _object_type_machine;
}

/* the top of an object under a point over it: a line cast down on it from
`above`; FALSE when the line meets something else first, or nothing */
static boolean forge_skirmish_cover_top(
	long object_index,
	real x,
	real y,
	real above,
	real depth,
	real *top)
{
	struct collision_result collision;
	real_point3d from;
	real_vector3d down;

	from.x = x;
	from.y = y;
	from.z = above;
	down.i = down.j = 0.f;
	down.k = -depth;
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_machines_bit),
		&from, &down, NONE, &collision))
	{
		return FALSE;
	}
	if (collision.type != _collision_result_object || collision.object_index != object_index)
		return FALSE;
	*top = collision.point.z;
	return TRUE;
}

/* where a line meets an object (its sides: a level line toward it); FALSE
when it meets nothing, or something else first */
static boolean forge_skirmish_cover_side(
	long object_index,
	real_point3d const *from,
	real_point3d const *to,
	real_point3d *hit)
{
	struct collision_result collision;
	real_vector3d line;

	line.i = to->x - from->x;
	line.j = to->y - from->y;
	line.k = to->z - from->z;
	if (!collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_objects_bit) |
		FLAG(_collision_test_objects_scenery_bit), from, &line, NONE, &collision) ||
		collision.type != _collision_result_object || collision.object_index != object_index)
	{
		return FALSE;
	}
	*hit = collision.point;
	return TRUE;
}

/* (forge_skirmish_cover_build) the map's own scenery measured: a rock, a
tree, a crate of the level that stands on the squads' map's ground is cover
as the layout's objects are. Measured from its sides - level lines toward
it at a knee's height from twelve directions, from well outside it (a
boulder's bounding radius is no guide: Assault on the Control Room's large
snow boulders are twice theirs), give its edge (a tree is its
trunk, not its crown: a line down would meet the leaves), and the same at
a chest's height say whether a character fires over it or round it. The
cells whose middle is in it are closed on the squads' map (a boulder; a
trunk closes none) */
static void forge_skirmish_cover_map(
	void)
{
	struct object_iterator iterator;
	long seen = 0;

	forge_skirmish_cover.map_count = 0;
	forge_skirmish_cover.map_closed = 0;
	if (forge_skirmish_grid.cell <= 0.f)
		return;
	object_iterator_new(&iterator, _object_mask_scenery, 0);
	while (object_iterator_next(&iterator))
	{
		long object_index = iterator.index;
		struct skirmish_cover *cover;
		real_point3d origin, ground, center, from, to, hit;
		real radius, sum_x = 0.f, sum_y = 0.f;
		real size = forge_skirmish_grid.cell;
		long cx, cy, hits = 0;
		short spot;
		boolean tall = FALSE, on_ground = FALSE;

		if (forge_skirmish_cover.count >= SKIRMISH_COVER_MOST)
			break;
		if (forge_placed_of_object(object_index) || object_get(object_index)->object.parent_object_index != NONE)
			continue;
		seen++;
		object_get_origin(object_index, &origin);
		radius = object_definition_get(object_get(object_index)->definition_index)->object.bounding_radius;
		radius = PIN(radius, 0.4f, SKIRMISH_COVER_FOOTPRINT);
		cx = (long)((origin.x - forge_skirmish_grid.x0) / size);
		cy = (long)((origin.y - forge_skirmish_grid.y0) / size);
		if (origin.x < forge_skirmish_grid.x0 || origin.y < forge_skirmish_grid.y0 || cx >= forge_skirmish_grid.width ||
			cy >= forge_skirmish_grid.height || !forge_skirmish_ground(origin.x, origin.y, origin.z + radius - 12.f, &ground) ||
			(real)fabs(ground.z - origin.z) > radius + 1.f)
		{
			continue;
		}
		/* (on the squads' map's ground, or beside it) */
		{
			long nx, ny;

			for (ny = MAX(0, cy - 1); ny <= MIN((long)forge_skirmish_grid.height - 1, cy + 1) && !on_ground; ny++)
			{
				for (nx = MAX(0, cx - 1); nx <= MIN((long)forge_skirmish_grid.width - 1, cx + 1) && !on_ground; nx++)
				{
					float cell_height = forge_skirmish_grid.heights[ny * SKIRMISH_GRID_SIDE + nx];

					if (cell_height == SKIRMISH_GRID_NONE && skirmish_grid_covered[ny * SKIRMISH_GRID_SIDE + nx])
						cell_height = skirmish_grid_covered_heights[ny * SKIRMISH_GRID_SIDE + nx];
					on_ground = cell_height != SKIRMISH_GRID_NONE && (real)fabs(cell_height - ground.z) < 2.f;
				}
			}
		}
		if (!on_ground)
			continue;
		/* (the ground it stands on: the lowest walked round it - under its
		middle the level often has a mound it sits on, and a knee's height
		over that is near its top) */
		{
			long nx, ny;

			for (ny = MAX(0, cy - 2); ny <= MIN((long)forge_skirmish_grid.height - 1, cy + 2); ny++)
			{
				for (nx = MAX(0, cx - 2); nx <= MIN((long)forge_skirmish_grid.width - 1, cx + 2); nx++)
				{
					float cell_height = forge_skirmish_grid.heights[ny * SKIRMISH_GRID_SIDE + nx];

					if (cell_height != SKIRMISH_GRID_NONE && (real)fabs(cell_height - ground.z) < 3.f && cell_height < ground.z)
						ground.z = cell_height;
				}
			}
		}
		/* (its edge at a knee's height, from outside in; then at a chest's) */
		for (spot = 0; spot < SKIRMISH_COVER_SPOTS; spot++)
		{
			real angle = (real)spot * (real)(2.0 * 3.14159265358979) / (real)SKIRMISH_COVER_SPOTS;

			real_point3d outer = origin;
			real most = -1.f;
			short level;

			/* (at a knee's, a chest's and a head's height over that ground:
			a boulder on a mound is met by the higher ones alone) */
			for (level = 0; level < 3; level++)
			{
				to = origin;
				to.z = ground.z + 0.35f + 0.6f * (real)level;
				from = to;
				from.x += cosine(angle) * (SKIRMISH_COVER_FOOTPRINT + 1.5f);
				from.y += sine(angle) * (SKIRMISH_COVER_FOOTPRINT + 1.5f);
				if (forge_skirmish_cover_side(object_index, &from, &to, &hit))
				{
					tall = tall || level > 0;
					if (forge_ai_distance2d(&hit, &origin) > most)
					{
						most = forge_ai_distance2d(&hit, &origin);
						outer = hit;
					}
				}
			}
			if (most >= 0.f)
			{
				sum_x += outer.x;
				sum_y += outer.y;
				hits++;
			}
		}
		if (hits < 5)
			continue;
		center.x = sum_x / (real)hits;
		center.y = sum_y / (real)hits;
		center.z = ground.z;
		cover = &forge_skirmish_cover.covers[forge_skirmish_cover.count];
		cover->radius = 0.f;
		hits = 0;
		for (spot = 0; spot < SKIRMISH_COVER_SPOTS; spot++)
		{
			real angle = (real)spot * (real)(2.0 * 3.14159265358979) / (real)SKIRMISH_COVER_SPOTS;

			short level;

			cover->reach[spot] = -1.f;
			for (level = 0; level < 3; level++)
			{
				to = center;
				to.z = ground.z + 0.35f + 0.6f * (real)level;
				from = to;
				from.x += cosine(angle) * (SKIRMISH_COVER_FOOTPRINT + 1.5f);
				from.y += sine(angle) * (SKIRMISH_COVER_FOOTPRINT + 1.5f);
				if (forge_skirmish_cover_side(object_index, &from, &to, &hit))
					cover->reach[spot] = MAX(cover->reach[spot], forge_ai_distance2d(&hit, &center));
			}
			if (cover->reach[spot] >= 0.f)
			{
				cover->radius = MAX(cover->radius, cover->reach[spot]);
				hits++;
			}
		}
		/* (a pole, or something a squad does not stand behind - a cliff's
		piece, a wreck) */
		if (hits < 5 || cover->radius < 0.2f || cover->radius > SKIRMISH_COVER_FOOTPRINT)
			continue;
		for (spot = 0; spot < SKIRMISH_COVER_SPOTS; spot++)
		{
			if (cover->reach[spot] < 0.f)
				cover->reach[spot] = cover->radius;
		}
		cover->object_index = object_index;
		cover->center = center;
		cover->height = tall ? 1.5f : 0.45f;
		cover->map_own = TRUE;
		forge_skirmish_cover.count++;
		forge_skirmish_cover.map_count++;
		/* (the cells whose middle is in it) */
		{
			long x0 = MAX(0, (long)((center.x - cover->radius - forge_skirmish_grid.x0) / size));
			long y0 = MAX(0, (long)((center.y - cover->radius - forge_skirmish_grid.y0) / size));
			long x1 = MIN((long)forge_skirmish_grid.width - 1, (long)((center.x + cover->radius - forge_skirmish_grid.x0) / size));
			long y1 = MIN((long)forge_skirmish_grid.height - 1, (long)((center.y + cover->radius - forge_skirmish_grid.y0) / size));

			for (cy = y0; cy <= y1; cy++)
			{
				for (cx = x0; cx <= x1; cx++)
				{
					float *cell_height = &forge_skirmish_grid.heights[cy * SKIRMISH_GRID_SIDE + cx];
					real dx = forge_skirmish_grid.x0 + ((real)cx + 0.5f) * size - center.x;
					real dy = forge_skirmish_grid.y0 + ((real)cy + 0.5f) * size - center.y;
					real angle = arctangent(dy, dx);
					short toward;

					if (angle < 0.f)
						angle += (real)(2.0 * 3.14159265358979);
					toward = (short)(angle * (real)SKIRMISH_COVER_SPOTS / (real)(2.0 * 3.14159265358979) + 0.5f) % SKIRMISH_COVER_SPOTS;
					if (*cell_height == SKIRMISH_GRID_NONE || (real)fabs(*cell_height - ground.z) > 3.f ||
						square_root(dx * dx + dy * dy) > cover->reach[toward] - 0.2f)
					{
						continue;
					}
					skirmish_grid_covered[cy * SKIRMISH_GRID_SIDE + cx] = 1;
					skirmish_grid_covered_heights[cy * SKIRMISH_GRID_SIDE + cx] = *cell_height;
					*cell_height = SKIRMISH_GRID_NONE;
					forge_skirmish_cover.map_closed++;
				}
			}
		}
	}
	if (seen)
	{
		platform_log("skirmish: the squads' map: %d of the map's own %ld scenery objects are cover, they close %ld cells",
			(int)forge_skirmish_cover.map_count, seen, forge_skirmish_cover.map_closed);
	}
}

/* (forge_skirmish_grid_build) the layout's objects measured: each one that
stands over the ground is cover (its footprint, height and spots), and its
cells are closed on the squads' map; how many cells */
static long forge_skirmish_cover_build(
	void)
{
	long closed = 0;
	short index;

	forge_skirmish_cover.count = 0;
	for (index = 0; index < forge_globals.placed_count && index < FORGE_MAXIMUM_OBJECTS; index++)
	{
		struct forge_placed const *placed = &forge_globals.placed[index];
		struct skirmish_cover *cover;
		real_point3d origin, ground;
		real radius, above, depth, top, sum_x = 0.f, sum_y = 0.f, height = 0.f, x, y;
		long hits = 0;
		short spot;

		if (!forge_skirmish_cover_object(placed) || forge_skirmish_cover.count >= SKIRMISH_COVER_MOST)
			continue;
		object_get_origin(placed->object_index, &origin);
		radius = object_definition_get(object_get(placed->object_index)->definition_index)->object.bounding_radius;
		radius = PIN(radius, 0.3f, SKIRMISH_COVER_FOOTPRINT);
		if (!forge_skirmish_ground(origin.x, origin.y, origin.z - 10.5f, &ground))
			ground = origin;
		above = MAX(origin.z, ground.z) + radius + 1.f;
		depth = above - ground.z + 0.5f;
		/* (its footprint: where a line down meets it, a hand over the ground) */
		for (y = -radius; y <= radius; y += 0.25f)
		{
			for (x = -radius; x <= radius; x += 0.25f)
			{
				if (forge_skirmish_cover_top(placed->object_index, origin.x + x, origin.y + y, above, depth, &top) &&
					top - ground.z > 0.2f)
				{
					sum_x += origin.x + x;
					sum_y += origin.y + y;
					height = MAX(height, top - ground.z);
					hits++;
				}
			}
		}
		/* (nothing of it over the ground, or too low to hide a Grunt: no cover) */
		if (hits < 4 || height < 0.3f)
		{
			char name[FORGE_NAME_SIZE];

			forge_object_name(placed->object_index, name, sizeof(name));
			platform_log("skirmish: the squads' map: %s at %.1f %.1f %.1f is no cover (%ld lines down meet it, %.2f over the ground at %.2f)",
				name, origin.x, origin.y, origin.z, hits, height, ground.z);
			continue;
		}
		cover = &forge_skirmish_cover.covers[forge_skirmish_cover.count++];
		cover->object_index = placed->object_index;
		cover->center.x = sum_x / (real)hits;
		cover->center.y = sum_y / (real)hits;
		cover->center.z = ground.z;
		cover->height = height;
		cover->radius = 0.f;
		cover->map_own = FALSE;
		for (spot = 0; spot < SKIRMISH_COVER_SPOTS; spot++)
		{
			real angle = (real)spot * (real)(2.0 * 3.14159265358979) / (real)SKIRMISH_COVER_SPOTS;
			real out;

			cover->reach[spot] = 0.f;
			for (out = 0.f; out <= radius * 2.f; out += 0.2f)
			{
				if (forge_skirmish_cover_top(placed->object_index, cover->center.x + cosine(angle) * out,
					cover->center.y + sine(angle) * out, above, depth, &top) && top - ground.z > 0.2f)
				{
					cover->reach[spot] = out;
				}
			}
			cover->radius = MAX(cover->radius, cover->reach[spot]);
		}
		/* (its cells: any of nine lines down a cell meets it) */
		if (forge_skirmish_grid.cell > 0.f)
		{
			real size = forge_skirmish_grid.cell;
			long x0 = MAX(0, (long)((origin.x - radius - forge_skirmish_grid.x0) / size));
			long y0 = MAX(0, (long)((origin.y - radius - forge_skirmish_grid.y0) / size));
			long x1 = MIN((long)forge_skirmish_grid.width - 1, (long)((origin.x + radius - forge_skirmish_grid.x0) / size));
			long y1 = MIN((long)forge_skirmish_grid.height - 1, (long)((origin.y + radius - forge_skirmish_grid.y0) / size));
			long cx, cy;

			for (cy = y0; cy <= y1; cy++)
			{
				for (cx = x0; cx <= x1; cx++)
				{
					float *cell_height = &forge_skirmish_grid.heights[cy * SKIRMISH_GRID_SIDE + cx];
					boolean met = FALSE;
					short sample;

					if (*cell_height == SKIRMISH_GRID_NONE || (real)fabs(*cell_height - ground.z) > 3.f)
						continue;
					for (sample = 0; sample < 9 && !met; sample++)
					{
						met = forge_skirmish_cover_top(placed->object_index,
							forge_skirmish_grid.x0 + ((real)cx + 0.5f + (real)(sample % 3 - 1) * 0.33f) * size,
							forge_skirmish_grid.y0 + ((real)cy + 0.5f + (real)(sample / 3 - 1) * 0.33f) * size, above, depth, &top) &&
							top - *cell_height > 0.3f;
					}
					if (met)
					{
						skirmish_grid_covered[cy * SKIRMISH_GRID_SIDE + cx] = 1;
						skirmish_grid_covered_heights[cy * SKIRMISH_GRID_SIDE + cx] = *cell_height;
						*cell_height = SKIRMISH_GRID_NONE;
						closed++;
					}
				}
			}
		}
	}
	forge_skirmish_cover_map();
	return closed + forge_skirmish_cover.map_closed;
}

/* the spot of a cover in a direction */
static void forge_skirmish_cover_point(
	struct skirmish_cover const *cover,
	short spot,
	real_point3d *point)
{
	real angle = (real)spot * (real)(2.0 * 3.14159265358979) / (real)SKIRMISH_COVER_SPOTS;
	real out = cover->reach[spot] + SKIRMISH_COVER_STAND;

	point->x = cover->center.x + cosine(angle) * out;
	point->y = cover->center.y + sine(angle) * out;
	point->z = cover->center.z;
}

static void forge_skirmish_grid_pieces(void);

static void forge_skirmish_grid_build(
	void)
{
	struct structure_bsp *bsp = global_structure_bsp_get();
	real span;
	short x, y;
	unsigned long started = system_milliseconds();

	forge_skirmish_grid.built = FALSE;
	forge_skirmish_grid.walkable = 0;
	if (!bsp)
		return;
	{
		real x0 = bsp->world_bounds.x0, y0 = bsp->world_bounds.y0, x1 = bsp->world_bounds.x1, y1 = bsp->world_bounds.y1;

		/* (the layout's bounds, within the level's) */
		if (forge_skirmish_bounds.set)
		{
			x0 = MAX(x0, forge_skirmish_bounds.x0);
			y0 = MAX(y0, forge_skirmish_bounds.y0);
			x1 = MIN(x1, forge_skirmish_bounds.x1);
			y1 = MIN(y1, forge_skirmish_bounds.y1);
			if (x1 - x0 < 10.f || y1 - y0 < 10.f)
			{
				x0 = bsp->world_bounds.x0;
				y0 = bsp->world_bounds.y0;
				x1 = bsp->world_bounds.x1;
				y1 = bsp->world_bounds.y1;
			}
		}
		span = MAX(x1 - x0, y1 - y0);
		forge_skirmish_grid.cell = MAX(SKIRMISH_GRID_CELL, span / (real)SKIRMISH_GRID_SIDE);
		forge_skirmish_grid.x0 = x0;
		forge_skirmish_grid.y0 = y0;
		forge_skirmish_grid.width = (short)MIN(SKIRMISH_GRID_SIDE, (long)((x1 - x0) / forge_skirmish_grid.cell) + 1);
		forge_skirmish_grid.height = (short)MIN(SKIRMISH_GRID_SIDE, (long)((y1 - y0) / forge_skirmish_grid.cell) + 1);
	}
	for (y = 0; y < forge_skirmish_grid.height; y++)
	{
		for (x = 0; x < forge_skirmish_grid.width; x++)
		{
			struct collision_result collision;
			real_point3d from;
			real_vector3d down;
			float height = SKIRMISH_GRID_NONE;
			short layer;

			for (layer = 0; layer < SKIRMISH_GRID_UNDER; layer++)
				skirmish_grid_under[layer][y * SKIRMISH_GRID_SIDE + x] = SKIRMISH_GRID_NONE;
			skirmish_grid_grown[y * SKIRMISH_GRID_SIDE + x] = 0;
			skirmish_grid_covered[y * SKIRMISH_GRID_SIDE + x] = 0;
			from.x = forge_skirmish_grid.x0 + ((real)x + 0.5f) * forge_skirmish_grid.cell;
			from.y = forge_skirmish_grid.y0 + ((real)y + 0.5f) * forge_skirmish_grid.cell;
			from.z = bsp->world_bounds.z1 - 0.1f;
			down.i = 0.f;
			down.j = 0.f;
			down.k = bsp->world_bounds.z0 - bsp->world_bounds.z1;
			/* (the ground seen from above, no steeper than a biped walks) */
			skirmish_grid_tops[y * SKIRMISH_GRID_SIDE + x] = SKIRMISH_GRID_NONE;
			if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
				&from, &down, NONE, &collision))
			{
				forge_skirmish_grid.heights[y * SKIRMISH_GRID_SIDE + x] = height;
				continue;
			}
			skirmish_grid_tops[y * SKIRMISH_GRID_SIDE + x] = (float)collision.point.z;
			if (forge_skirmish_bounds.set && forge_skirmish_bounds.under)
				forge_skirmish_grid_under_sample(bsp, y * SKIRMISH_GRID_SIDE + x, from.x, from.y, collision.point.z);
			if (collision.plane.n.k > 0.7f && (!forge_skirmish_bounds.set || collision.point.z >= forge_skirmish_bounds.floor))
			{
				height = (float)collision.point.z;
				if (!forge_skirmish_grid.walkable++)
				{
					forge_skirmish_grid.walk_x0 = forge_skirmish_grid.walk_x1 = from.x;
					forge_skirmish_grid.walk_y0 = forge_skirmish_grid.walk_y1 = from.y;
				}
				forge_skirmish_grid.walk_x0 = MIN(forge_skirmish_grid.walk_x0, from.x);
				forge_skirmish_grid.walk_x1 = MAX(forge_skirmish_grid.walk_x1, from.x);
				forge_skirmish_grid.walk_y0 = MIN(forge_skirmish_grid.walk_y0, from.y);
				forge_skirmish_grid.walk_y1 = MAX(forge_skirmish_grid.walk_y1, from.y);
			}
			forge_skirmish_grid.heights[y * SKIRMISH_GRID_SIDE + x] = height;
		}
	}
	/* (the Skirmish layout's blockers: their cells closed, the ways round
	them) */
	{
		short index;
		long closed = 0, blockers = 0;

		for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
		{
			if (forge_spawn_is_blocker(&forge_globals.spawns[index]))
			{
				closed += forge_skirmish_grid_block(&forge_globals.spawns[index]);
				blockers++;
			}
		}
		if (blockers)
		{
			forge_skirmish_grid.walkable -= closed;
			platform_log("skirmish: the squads' map: %ld blockers close %ld cells", blockers, closed);
		}
	}
	/* (the layout's objects: cover, their cells closed) */
	{
		long closed = forge_skirmish_cover_build();

		if (forge_skirmish_cover.count)
		{
			platform_log("skirmish: the squads' map: %d objects are cover (%d the layout's, %d the map's own), they close %ld cells",
				(int)forge_skirmish_cover.count, (int)(forge_skirmish_cover.count - forge_skirmish_cover.map_count),
				(int)forge_skirmish_cover.map_count, closed);
		}
	}
	forge_skirmish_grid_pieces();
	if (forge_skirmish_bounds.set && forge_skirmish_bounds.under)
	{
		long grown = forge_skirmish_grid_grow();

		if (grown)
		{
			forge_skirmish_grid_pieces();
			platform_log("skirmish: the squads' map: %ld cells of ground under what stands over it", grown);
		}
	}
	forge_skirmish_grid.walkable = 0;
	for (y = 0; y < forge_skirmish_grid.height; y++)
	{
		for (x = 0; x < forge_skirmish_grid.width; x++)
			forge_skirmish_grid.walkable += forge_skirmish_grid.heights[y * SKIRMISH_GRID_SIDE + x] != SKIRMISH_GRID_NONE;
	}
	forge_skirmish_grid.built = TRUE;
	platform_log("skirmish: the squads' map: %dx%d cells of %.2f world units, %ld walkable in %d pieces, made in %lu ms",
		(int)forge_skirmish_grid.width, (int)forge_skirmish_grid.height, forge_skirmish_grid.cell, forge_skirmish_grid.walkable,
		(int)forge_skirmish_grid.piece_count, system_milliseconds() - started);
}

/* the pieces of ground: a flood of the joined cells from each one not
reached yet; past the table's room, the rest are one piece */
static void forge_skirmish_grid_pieces(
	void)
{
	short x, y;

	csmemset(forge_skirmish_grid.piece, 0, sizeof(forge_skirmish_grid.piece));
	forge_skirmish_grid.piece_count = 0;
	for (y = 0; y < forge_skirmish_grid.height; y++)
	{
		for (x = 0; x < forge_skirmish_grid.width; x++)
		{
			long first = y * SKIRMISH_GRID_SIDE + x;
			short piece;

			if (forge_skirmish_grid.heights[first] == SKIRMISH_GRID_NONE || forge_skirmish_grid.piece[first])
				continue;
			piece = (short)MIN(forge_skirmish_grid.piece_count + 1, (short)NUMBEROF(forge_skirmish_grid.piece_sizes) - 1);
			if (forge_skirmish_grid.piece_count < piece)
			{
				forge_skirmish_grid.piece_count = piece;
				forge_skirmish_grid.piece_sizes[piece] = 0;
			}
			forge_skirmish_grid.heap_count = 0;
			forge_skirmish_grid.heap[forge_skirmish_grid.heap_count++] = first;
			forge_skirmish_grid.piece[first] = (unsigned short)piece;
			while (forge_skirmish_grid.heap_count > 0)
			{
				long cell = forge_skirmish_grid.heap[--forge_skirmish_grid.heap_count];
				short direction;

				forge_skirmish_grid.piece_sizes[piece]++;
				for (direction = 0; direction < 8; direction++)
				{
					long next = forge_skirmish_grid_joined(cell, direction);

					if (next != NONE && !forge_skirmish_grid.piece[next])
					{
						forge_skirmish_grid.piece[next] = (unsigned short)piece;
						forge_skirmish_grid.heap[forge_skirmish_grid.heap_count++] = next;
					}
				}
			}
		}
	}
}

/* the cell of a point (NONE: off the map), the walkable one nearest it
within a few cells when it isn't */
static long forge_skirmish_grid_cell(
	real_point3d const *point)
{
	long cx = (long)((point->x - forge_skirmish_grid.x0) / forge_skirmish_grid.cell);
	long cy = (long)((point->y - forge_skirmish_grid.y0) / forge_skirmish_grid.cell);
	long best = NONE;
	real best_distance = REAL_MAX;
	long ring, dx, dy;

	for (ring = 0; ring <= 8 && best == NONE; ring++)
	{
		for (dy = -ring; dy <= ring; dy++)
		{
			for (dx = -ring; dx <= ring; dx++)
			{
				long x = cx + dx, y = cy + dy;
				float height;
				real distance;

				if ((ABS(dx) != ring && ABS(dy) != ring) || x < 0 || y < 0 || x >= forge_skirmish_grid.width ||
					y >= forge_skirmish_grid.height)
				{
					continue;
				}
				height = forge_skirmish_grid.heights[y * SKIRMISH_GRID_SIDE + x];
				/* (the open ground near the point's height: not a roof over it, a
				base's, whose floor the map has not) */
				if (height == SKIRMISH_GRID_NONE || (real)fabs((real)height - point->z) > 2.5f ||
					(forge_skirmish_grid.built && forge_skirmish_grid.piece_sizes[forge_skirmish_grid.piece[y * SKIRMISH_GRID_SIDE + x]] <
						SKIRMISH_GRID_SMALL_PIECE))
				{
					continue;
				}
				distance = (real)fabs((real)height - point->z) + (real)(dx * dx + dy * dy);
				if (distance < best_distance)
				{
					best_distance = distance;
					best = y * SKIRMISH_GRID_SIDE + x;
				}
			}
		}
	}
	return best;
}

static void forge_skirmish_heap_push(
	long cell)
{
	long at = forge_skirmish_grid.heap_count++;

	while (at > 0)
	{
		long up = (at - 1) / 2;

		if (forge_skirmish_grid.cost[forge_skirmish_grid.heap[up]] <= forge_skirmish_grid.cost[cell])
			break;
		forge_skirmish_grid.heap[at] = forge_skirmish_grid.heap[up];
		at = up;
	}
	forge_skirmish_grid.heap[at] = cell;
}

static long forge_skirmish_heap_pop(
	void)
{
	long top = forge_skirmish_grid.heap[0];
	long last = forge_skirmish_grid.heap[--forge_skirmish_grid.heap_count];
	long at = 0;

	for (;;)
	{
		long child = at * 2 + 1;

		if (child >= forge_skirmish_grid.heap_count)
			break;
		if (child + 1 < forge_skirmish_grid.heap_count &&
			forge_skirmish_grid.cost[forge_skirmish_grid.heap[child + 1]] < forge_skirmish_grid.cost[forge_skirmish_grid.heap[child]])
		{
			child++;
		}
		if (forge_skirmish_grid.cost[last] <= forge_skirmish_grid.cost[forge_skirmish_grid.heap[child]])
			break;
		forge_skirmish_grid.heap[at] = forge_skirmish_grid.heap[child];
		at = child;
	}
	if (forge_skirmish_grid.heap_count > 0)
		forge_skirmish_grid.heap[at] = last;
	return top;
}

/* a squad's way from a point to its order's point on the squads' map (a
Dijkstra search, the cells' heights its steps): its waypoints, a few cells
apart, the last the point itself. None (the squad walks straight, in legs)
when the map has no way */
/* (forge_skirmish_route) what a step onto a cell costs more for the room
round it: a cell beside ground not walked - a wall, a rock, a piece of
cover, a blocker - or one cell from some. The squads' ways keep off the
walls where there is room, so a Warthog is not led along a cliff's foot or
through the gap between a boulder and a wall (Assault on the Control Room's
pass, going west: nothing got through the cell-wide gap the shortest way
took) */
static float forge_skirmish_route_room(
	long cell)
{
	long cx = cell % SKIRMISH_GRID_SIDE, cy = cell / SKIRMISH_GRID_SIDE;
	long dx, dy;
	float cost = 0.f;

	for (dy = -2; dy <= 2; dy++)
	{
		for (dx = -2; dx <= 2; dx++)
		{
			long nx = cx + dx, ny = cy + dy;
			boolean near_cell = dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1;

			if ((dx || dy) && (nx < 0 || ny < 0 || nx >= forge_skirmish_grid.width || ny >= forge_skirmish_grid.height ||
				forge_skirmish_grid.heights[ny * SKIRMISH_GRID_SIDE + nx] == SKIRMISH_GRID_NONE))
			{
				if (near_cell)
					return 2.5f;
				cost = 0.8f;
			}
		}
	}
	return cost;
}

static void forge_skirmish_route(
	struct skirmish_squad *squad,
	real_point3d const *from)
{
	long start, goal, cell, count = 0;
	long cells[SKIRMISH_GRID_SIDE * 4];
	long path_length = 0;

	squad->route_count = 0;
	if (!forge_skirmish_grid.built)
		return;
	start = forge_skirmish_grid_cell(from);
	goal = forge_skirmish_grid_cell(&squad->order_point);
	if (start == NONE || goal == NONE)
		return;
	csmemset(forge_skirmish_grid.state, 0, sizeof(forge_skirmish_grid.state));
	forge_skirmish_grid.heap_count = 0;
	forge_skirmish_grid.cost[start] = 0.f;
	forge_skirmish_grid.parent[start] = NONE;
	forge_skirmish_grid.state[start] = 1;
	forge_skirmish_heap_push(start);
	forge_skirmish_grid.searches++;
	while (forge_skirmish_grid.heap_count > 0)
	{
		short direction;

		cell = forge_skirmish_heap_pop();
		if (forge_skirmish_grid.state[cell] == 2)
			continue;
		forge_skirmish_grid.state[cell] = 2;
		count++;
		if (cell == goal)
			break;
		for (direction = 0; direction < 8; direction++)
		{
			long next = forge_skirmish_grid_joined(cell, direction);
			float length = direction < 4 ? 1.f : 1.4142f;
			float cost;

			if (next == NONE || forge_skirmish_grid.state[next] == 2)
				continue;
			cost = forge_skirmish_grid.cost[cell] + length * (1.f + forge_skirmish_route_room(next)) +
				(float)fabs(forge_skirmish_grid.heights[next] - forge_skirmish_grid.heights[cell]) * 0.5f;
			if (forge_skirmish_grid.state[next] == 1 && forge_skirmish_grid.cost[next] <= cost)
				continue;
			forge_skirmish_grid.cost[next] = cost;
			forge_skirmish_grid.parent[next] = cell;
			forge_skirmish_grid.state[next] = 1;
			forge_skirmish_heap_push(next);
		}
	}
	/* (the goal not on the start's piece of ground: the cell of it nearest
	the goal, the way's end, the leg walked from there to it) */
	if (forge_skirmish_grid.state[goal] != 2)
	{
		long gx = goal % SKIRMISH_GRID_SIDE, gy = goal / SKIRMISH_GRID_SIDE, nearest = NONE;
		real best = REAL_MAX;

		for (cell = 0; cell < SKIRMISH_GRID_SIDE * forge_skirmish_grid.height; cell++)
		{
			real dx, dy, dz, distance;

			if (forge_skirmish_grid.state[cell] != 2)
				continue;
			dx = (real)(cell % SKIRMISH_GRID_SIDE - gx);
			dy = (real)(cell / SKIRMISH_GRID_SIDE - gy);
			dz = ((real)forge_skirmish_grid.heights[cell] - squad->order_point.z) / forge_skirmish_grid.cell;
			distance = dx * dx + dy * dy + dz * dz * 4.f;
			if (distance < best)
			{
				best = distance;
				nearest = cell;
			}
		}
		if (nearest == NONE || nearest == start)
		{
			platform_log("skirmish: %s: no way on the squads' map to %.1f %.1f %.1f (%ld cells searched)", squad->name,
				squad->order_point.x, squad->order_point.y, squad->order_point.z, count);
			return;
		}
		platform_log("skirmish: %s: the way ends %.1f world units short of %.1f %.1f %.1f", squad->name,
			(real)sqrt(best) * forge_skirmish_grid.cell, squad->order_point.x, squad->order_point.y, squad->order_point.z);
		goal = nearest;
	}
	for (cell = goal; cell != NONE && path_length < (long)NUMBEROF(cells); cell = forge_skirmish_grid.parent[cell])
		cells[path_length++] = cell;
	/* (start to goal, a waypoint every few cells, the order's point last) */
	{
		long index;

		for (index = path_length - 1 - SKIRMISH_ROUTE_SPACING; index > 0 && squad->route_count < SKIRMISH_ROUTE_POINTS - 1;
			index -= SKIRMISH_ROUTE_SPACING)
		{
			real_point3d *point = &squad->route[squad->route_count++];

			point->x = forge_skirmish_grid.x0 + ((real)(cells[index] % SKIRMISH_GRID_SIDE) + 0.5f) * forge_skirmish_grid.cell;
			point->y = forge_skirmish_grid.y0 + ((real)(cells[index] / SKIRMISH_GRID_SIDE) + 0.5f) * forge_skirmish_grid.cell;
			point->z = forge_skirmish_grid.heights[cells[index]];
		}
		squad->route[squad->route_count++] = squad->order_point;
	}
	platform_log("skirmish: %s: a way of %d waypoints (%ld cells long, %ld searched)", squad->name, (int)squad->route_count,
		path_length, count);
}

/* the point a member walks to next on its squad's way: the waypoint after
the one nearest it (the next while it is near that one); NULL with no way */
static real_point3d const *forge_skirmish_route_next(
	struct skirmish_squad const *squad,
	real_point3d const *from)
{
	short index, nearest = NONE;
	real best = REAL_MAX;

	for (index = 0; index < squad->route_count; index++)
	{
		real distance = distance_squared3d(&squad->route[index], from);

		if (distance < best)
		{
			best = distance;
			nearest = index;
		}
	}
	if (nearest == NONE)
		return NULL;
	/* (the one after it, unless that is out of a leg's reach: the nearest
	first, as a member starting off the way does - b30's enemy home, whose
	straight leg toward the next ran onto a rock) */
	if (nearest + 1 < squad->route_count &&
		forge_ai_distance2d(from, &squad->route[nearest + 1]) <= SKIRMISH_LEG * 1.5f)
	{
		nearest++;
	}
	return &squad->route[nearest];
}

/* a mover's goal set to a point: when it is far, the next leg of the way
to it (a route's step: reached, the next is chosen), else the point itself
as the kind given */
static void forge_skirmish_goal_set(
	struct forge_ai_mover *mover,
	short kind,
	real_point3d const *point)
{
	real_point3d from = actor_get(mover->actor_index)->input.position.body_position;
	real distance = forge_ai_distance2d(&from, point);
	real_point3d const *off_navigation = NULL;

	/* (its squad's way across the map, while the point is far) */
	if (distance > SKIRMISH_LEG && kind == _forge_ai_goal_home)
	{
		short squad_index = forge_skirmish_squad_of_id(mover->placed_id, NULL);
		real_point3d const *next = squad_index != NONE ? forge_skirmish_route_next(&forge_skirmish.squads[squad_index], &from) : NULL;

		if (next && forge_ai_distance2d(&from, next) <= SKIRMISH_LEG * 1.5f)
		{
			mover->goal_surface_index = forge_ai_ground(next, &mover->goal);
			if (mover->goal_surface_index != NONE)
			{
				mover->goal_kind = _forge_ai_goal_route;
				return;
			}
			off_navigation = next;
		}
	}
	if (distance > SKIRMISH_LEG)
	{
		real share;

		/* (the leg's end shortened until it is on walkable ground) */
		for (share = SKIRMISH_LEG / distance; share > 0.2f * SKIRMISH_LEG / distance; share *= 0.75f)
		{
			real_point3d leg, ground;

			leg.x = from.x + (point->x - from.x) * share;
			leg.y = from.y + (point->y - from.y) * share;
			leg.z = from.z + (point->z - from.z) * share;
			if (!forge_skirmish_ground(leg.x, leg.y, MAX(leg.z, from.z), &ground))
				continue;
			mover->goal_surface_index = forge_ai_ground(&ground, &mover->goal);
			if (mover->goal_surface_index != NONE)
			{
				mover->goal_kind = _forge_ai_goal_route;
				return;
			}
		}
	}
	/* (its waypoint on ground the navigation leaves out, and no leg found:
	walked straight at, forge_ai_walk_straight) */
	if (off_navigation)
	{
		mover->goal = *off_navigation;
		mover->goal_surface_index = NONE;
		mover->goal_kind = _forge_ai_goal_route;
		return;
	}
	mover->goal_kind = kind;
	mover->goal_surface_index = forge_ai_ground(point, &mover->goal);
	/* (no navigation under it - a mission's valley has such patches, and a
	Ghost the engine drives goes nowhere without one: Two Betrayals' point
	B -: the nearest spot round it that has some) */
	if (mover->goal_surface_index == NONE)
	{
		short ring, step;

		for (ring = 1; ring <= 3 && mover->goal_surface_index == NONE; ring++)
		{
			for (step = 0; step < 8 && mover->goal_surface_index == NONE; step++)
			{
				real_point3d near_point = *point;
				real angle = (real)step * (real)(3.14159265358979 / 4.0);

				near_point.x += cosine(angle) * 1.5f * (real)ring;
				near_point.y += sine(angle) * 1.5f * (real)ring;
				mover->goal_surface_index = forge_ai_ground(&near_point, &mover->goal);
				if (mover->goal_surface_index != NONE && (real)fabs(mover->goal.z - point->z) > 2.f)
					mover->goal_surface_index = NONE;
			}
		}
	}
	if (mover->goal_surface_index == NONE)
		mover->goal = *point;
}

/* ---- cover taken (the layout's objects measured: forge_skirmish_cover_build) */

/* what a member takes cover from: the nearest enemy it knows of (its props,
within 45 world units: known), else the nearest squad of the other side,
else the other side's base */
static boolean forge_skirmish_cover_threat(
	struct forge_ai_mover const *mover,
	struct skirmish_squad const *squad,
	real_point3d *threat)
{
	real_point3d const *position = &actor_get(mover->actor_index)->input.position.body_position;
	real best = REAL_MAX;
	short index;

	if (forge_ai_enemy_goal(mover->actor_index, FALSE, 45.f, position, threat))
		return TRUE;
	*threat = forge_skirmish.bases[!squad->side];
	for (index = 0; index < forge_skirmish.squad_count; index++)
	{
		real_point3d center;

		if (forge_skirmish.squads[index].side != squad->side && forge_skirmish_squad_center(&forge_skirmish.squads[index], &center) &&
			forge_ai_distance2d(&center, position) < best)
		{
			best = forge_ai_distance2d(&center, position);
			*threat = center;
		}
	}
	return FALSE;
}

/* a member's cover near its squad's point (anchor): the spot round one of
the layout's objects that puts the object between it and the threat, with a
line to fire (over a low object; past the edge of a tall one), nobody
else's, and - the point a control point's - within its ring; kept a few seconds, then chosen again. FALSE for none */
static boolean forge_skirmish_cover_spot(
	struct forge_ai_mover const *mover,
	short squad_index,
	short member,
	real_point3d const *anchor,
	real_point3d const *threat,
	boolean in_ring,
	real_point3d *result)
{
	struct skirmish_squad *squad = &forge_skirmish.squads[squad_index];
	real_point3d const *position = &actor_get(mover->actor_index)->input.position.body_position;
	long now = game_time_get();
	long current = squad->cover_code[member] - 1;
	long best_code = NONE;
	real best = -REAL_MAX;
	real_point3d best_point = *anchor;
	struct skirmish_point const *ring = NULL;
	short index, spot;

	if (!forge_skirmish_cover.count)
		return FALSE;
	for (index = 0; in_ring && index < forge_skirmish.point_count; index++)
	{
		if (forge_ai_distance2d(anchor, &forge_skirmish.points[index].position) < forge_skirmish.points[index].radius)
			ring = &forge_skirmish.points[index];
	}
	if (current != NONE && now - squad->cover_tick[member] < SKIRMISH_COVER_TICKS && now >= squad->cover_tick[member])
	{
		*result = squad->cover_spot[member];
		return TRUE;
	}
	for (index = 0; index < forge_skirmish_cover.count; index++)
	{
		struct skirmish_cover const *cover = &forge_skirmish_cover.covers[index];

		if (forge_ai_distance2d(&cover->center, anchor) > SKIRMISH_COVER_REACH + cover->radius ||
			(real)fabs(cover->center.z - anchor->z) > 3.f || !object_try_and_get(cover->object_index))
		{
			continue;
		}
		for (spot = 0; spot < SKIRMISH_COVER_SPOTS; spot++)
		{
			long code = (long)index * SKIRMISH_COVER_SPOTS + spot;
			real_point3d point, ground;
			real_vector3d to_cover, to_threat;
			real score, range;
			short other, other_member;
			boolean taken = FALSE;

			forge_skirmish_cover_point(cover, spot, &point);
			to_cover.i = cover->center.x - point.x;
			to_cover.j = cover->center.y - point.y;
			to_cover.k = 0.f;
			to_threat.i = threat->x - point.x;
			to_threat.j = threat->y - point.y;
			to_threat.k = 0.f;
			range = normalize3d(&to_threat);
			if (normalize3d(&to_cover) < 0.01f || range < 3.f ||
				(ring && forge_ai_distance2d(&point, &ring->position) > ring->radius - 0.4f))
			{
				continue;
			}
			score = dot_product3d(&to_cover, &to_threat);
			if (score < 0.25f)
				continue;
			score = score * 3.f - forge_ai_distance2d(&point, anchor) * 0.12f - forge_ai_distance2d(&point, position) * 0.06f +
				(code == current ? 1.f : 0.f);
			if (score <= best)
				continue;
			/* (a tall object: a line to fire past it) */
			if (cover->height > SKIRMISH_COVER_LOW)
			{
				struct collision_result collision;
				real_point3d eyes = point;
				real_vector3d line;
				real length = MIN(range, cover->radius * 2.f + 3.f);

				eyes.z += SKIRMISH_COVER_EYES;
				line.i = to_threat.i * length;
				line.j = to_threat.j * length;
				line.k = 0.f;
				if (collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_objects_bit) |
					FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_machines_bit), &eyes, &line, NONE,
					&collision))
				{
					continue;
				}
			}
			/* (another's) */
			for (other = 0; other < forge_skirmish.squad_count && !taken; other++)
			{
				struct skirmish_squad const *others = &forge_skirmish.squads[other];

				for (other_member = 0; other_member < others->member_count && !taken; other_member++)
				{
					if ((other != squad_index || other_member != member) && others->cover_code[other_member] != 0 &&
						now - others->cover_tick[other_member] < 2 * SKIRMISH_COVER_TICKS &&
						forge_skirmish_member_unit(others->member_ids[other_member]) != NONE &&
						forge_ai_distance2d(&others->cover_spot[other_member], &point) < 0.9f)
					{
						taken = TRUE;
					}
				}
			}
			/* (ground a character stands on) */
			if (taken || forge_ai_ground(&point, &ground) == NONE || (real)fabs(ground.z - cover->center.z) > 1.5f)
				continue;
			best = score;
			best_code = code;
			best_point = ground;
		}
	}
	squad->cover_code[member] = best_code + 1;
	squad->cover_tick[member] = now;
	if (best_code == NONE)
		return FALSE;
	if (best_code != current)
		forge_skirmish_cover.chosen++;
	squad->cover_spot[member] = best_point;
	*result = best_point;
	return TRUE;
}

/* (the log's) the cover and who is in it */
static void forge_skirmish_cover_log(
	boolean each)
{
	long now = game_time_get();
	short squad_index, member, alive = 0, have = 0, at = 0, sides[NUMBER_OF_SKIRMISH_SIDES] = { 0, 0 };
	short halted = 0, marching = 0, own = 0;

	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];

		for (member = 0; member < squad->member_count; member++)
		{
			long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);
			real_point3d origin;

			if (unit_index == NONE)
				continue;
			alive++;
			if (!squad->cover_code[member] || squad->cover_code[member] > (long)forge_skirmish_cover.count * SKIRMISH_COVER_SPOTS || now - squad->cover_tick[member] > 2 * SKIRMISH_COVER_TICKS)
				continue;
			have++;
			marching += squad->halt_tick != 0;
			own += forge_skirmish_cover.covers[(squad->cover_code[member] - 1) / SKIRMISH_COVER_SPOTS].map_own;
			object_get_origin(unit_index, &origin);
			if (forge_ai_distance2d(&origin, &squad->cover_spot[member]) < 1.6f)
			{
				at++;
				sides[squad->side]++;
			}
			if (each)
			{
				struct skirmish_cover const *cover = &forge_skirmish_cover.covers[(squad->cover_code[member] - 1) / SKIRMISH_COVER_SPOTS];
				char name[FORGE_NAME_SIZE];

				forge_object_name(cover->object_index, name, sizeof(name));
				platform_log("skirmish: cover: %s %s #%ld: %s at %.1f %.1f (spot %.1f %.1f, %.1f away)", skirmish_side_names[squad->side],
					squad->name, squad->member_ids[member], name, cover->center.x, cover->center.y, squad->cover_spot[member].x,
					squad->cover_spot[member].y, forge_ai_distance2d(&origin, &squad->cover_spot[member]));
			}
		}
	}
	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
		halted += forge_skirmish.squads[squad_index].halt_tick != 0;
	platform_log("skirmish: cover: %d objects are cover; %d of %d fighters have a cover spot, %d stand at theirs (%d player's, %d enemy's); %ld spots taken so far",
		(int)forge_skirmish_cover.count, (int)have, (int)alive, (int)at, (int)sides[0], (int)sides[1], forge_skirmish_cover.chosen);
	platform_log("skirmish: cover: %d of the spots are behind the map's own scenery (%d of the cover is the map's own); on the march: %d squads halted under fire now, %d of the spots theirs, %ld halts so far",
		(int)own, (int)forge_skirmish_cover.map_count, (int)halted, (int)marching, forge_skirmish_cover.halts);
}

static boolean forge_skirmish_member_cover(struct forge_ai_mover const *mover, short squad_index, short member, real_point3d *cover);

/* (forge_ai_goal_choose asks first) a Skirmish character's goal: its
squad's order's. FALSE for a character of no squad (Forge's own goals) */
static boolean forge_skirmish_goal(
	struct forge_ai_mover *mover)
{
	struct skirmish_squad const *squad;
	short member = 0;
	short squad_index;
	real_point3d point, target, cover;

	if (!forge_skirmish.active || (squad_index = forge_skirmish_squad_of_id(mover->placed_id, &member)) == NONE)
		return FALSE;
	squad = &forge_skirmish.squads[squad_index];
	mover->goal_tick = game_time_get();
	point = squad->order_point;
	/* (cover by its order's point, once it is there) */
	if (forge_skirmish_member_cover(mover, squad_index, member, &cover))
	{
		forge_skirmish_goal_set(mover, _forge_ai_goal_home, &cover);
		return TRUE;
	}
	if (squad->order == _skirmish_order_follow)
	{
		long unit_index = forge_skirmish_player_unit();

		if (unit_index != NONE && object_try_and_get(unit_index))
			object_get_origin(unit_index, &point);
	}
	/* (ATTACK: an enemy it knows of near it on its way, or near the point) */
	if (squad->order == _skirmish_order_attack && game_time_get() >= mover->blocked_until &&
		(forge_ai_enemy_goal(mover->actor_index, FALSE, SKIRMISH_ATTACK_LEASH, &actor_get(mover->actor_index)->input.position.body_position,
			&target) ||
		forge_ai_enemy_goal(mover->actor_index, FALSE, SKIRMISH_ATTACK_LEASH, &squad->order_point, &target)))
	{
		forge_skirmish_goal_set(mover, _forge_ai_goal_enemy, &target);
		return TRUE;
	}
	forge_skirmish_formation_point(squad, member, &point, &target);
	/* (a point it holds once it is there: its "home" goal) */
	forge_skirmish_goal_set(mover, _forge_ai_goal_home, &target);
	return TRUE;
}

/* a member's cover now (forge_skirmish_goal's): at its order's point - not
following, not riding -, cover near the point, if the layout has some
there; in a control point, cover within its ring alone - a point is taken,
and kept, by standing in it. Not while its goal is left for want of
headway: its place in the squad's ring then, as without cover, and cover
again from there. FALSE for none */
static boolean forge_skirmish_member_cover(
	struct forge_ai_mover const *mover,
	short squad_index,
	short member,
	real_point3d *cover)
{
	struct skirmish_squad *squad = &forge_skirmish.squads[squad_index];
	struct actor_datum const *actor = actor_get(mover->actor_index);
	real_point3d const *position = &actor->input.position.body_position;
	long now = game_time_get();
	real_point3d threat;

	if (squad->order == _skirmish_order_follow || actor->input.vehicle_index != NONE || now < mover->blocked_until)
		return FALSE;
	/* (a riding squad's member on foot while its vehicle is there boards
	it, not a cover spot: with the map's own rocks cover too there is some
	by every home, and a Warthog's crew walked off to it - Assault on the
	Control Room's enemy home -, the Warthog left with a gunner and no driver) */
	if (squad->vehicle_id != NONE)
	{
		struct forge_placed const *vehicle = forge_skirmish_placed_of_id(squad->vehicle_id);

		if (vehicle && vehicle->object_index != NONE && object_try_and_get(vehicle->object_index))
			return FALSE;
	}
	if (forge_ai_distance2d(position, &squad->order_point) < SKIRMISH_COVER_ARRIVED)
	{
		forge_skirmish_cover_threat(mover, squad, &threat);
		return forge_skirmish_cover_spot(mover, squad_index, member, &squad->order_point, &threat, TRUE, cover);
	}
	/* (on the march, under fire: the squad halts and takes what cover there
	is where it is - the layout's or the map's own -, fights from it, and
	goes on when the fire stops; an ATTACK pushes on after a while anyway, a
	MOVE sooner. No cover near: on, as before) */
	if ((squad->order != _skirmish_order_move && squad->order != _skirmish_order_attack) || forge_skirmish.reach_active ||
		!forge_skirmish_cover.count)
	{
		return FALSE;
	}
	if (forge_ai_enemy_goal(mover->actor_index, FALSE, SKIRMISH_FIRE_KNOWN, position, &threat))
	{
		boolean fired_on = actor->input.recent_body_damage > 0.f || actor->input.recent_shield_damage > 0.f;

		if (!fired_on && actor->target.target_prop_index != NONE)
		{
			struct prop_datum const *prop = prop_get(actor->target.target_prop_index);

			fired_on = prop->enemy && !prop->dead && now - prop->last_visible_time < TICKS_PER_SECOND &&
				distance3d(&prop->last_perceived_body_position, position) < SKIRMISH_FIRE_CLOSE;
		}
		if (fired_on)
		{
			squad->fire_tick = now;
			if (!squad->halt_tick && now >= squad->push_until)
			{
				squad->halt_tick = now;
				squad->halt_point = *position;
				forge_skirmish_cover.halts++;
				platform_log("skirmish: %s %s under fire on the march at %.1f %.1f: it halts for cover (the fire from %.1f %.1f)",
					skirmish_side_names[squad->side], squad->name, position->x, position->y, threat.x, threat.y);
			}
		}
	}
	if (!squad->halt_tick)
		return FALSE;
	if (now - squad->fire_tick > SKIRMISH_FIRE_TICKS || now < squad->fire_tick)
	{
		platform_log("skirmish: %s %s: the fire has stopped, it marches on", skirmish_side_names[squad->side], squad->name);
		squad->halt_tick = 0;
		return FALSE;
	}
	if (now - squad->halt_tick > (squad->order == _skirmish_order_attack ? SKIRMISH_HALT_ATTACK_TICKS : SKIRMISH_HALT_MOVE_TICKS))
	{
		platform_log("skirmish: %s %s: halted long enough, it pushes on", skirmish_side_names[squad->side], squad->name);
		squad->halt_tick = 0;
		squad->push_until = now + SKIRMISH_PUSH_TICKS;
		return FALSE;
	}
	if (forge_ai_distance2d(position, &squad->halt_point) > SKIRMISH_HALT_NEAR)
		return FALSE;
	forge_skirmish_cover_threat(mover, squad, &threat);
	return forge_skirmish_cover_spot(mover, squad_index, member, &squad->halt_point, &threat, FALSE, cover);
}

/* (forge_ai_move_actor_output) whether a Skirmish squad's driver waits: one
of its own side on foot is right in front of its vehicle. A Warthog set off
through the squad standing beside it otherwise (b30's landing: four of the
player's marines were run over at the start of every game) */
static boolean forge_skirmish_drive_yields(
	struct forge_ai_mover const *mover,
	long vehicle_index)
{
	short squad_index, other, member;
	real_point3d at;
	real_vector3d const *forward;
	long player_unit;

	if (!forge_skirmish.active || (squad_index = forge_skirmish_squad_of_id(mover->placed_id, NULL)) == NONE ||
		!object_try_and_get(vehicle_index))
	{
		return FALSE;
	}
	object_get_origin(vehicle_index, &at);
	forward = &object_get(vehicle_index)->object.forward;
	player_unit = forge_skirmish.squads[squad_index].side == _skirmish_side_player ? forge_skirmish_player_unit() : NONE;
	for (other = 0; other <= forge_skirmish.squad_count; other++)
	{
		struct skirmish_squad const *squad = other < forge_skirmish.squad_count ? &forge_skirmish.squads[other] : NULL;
		short count = squad ? squad->member_count : 1;

		if (squad && squad->side != forge_skirmish.squads[squad_index].side)
			continue;
		for (member = 0; member < count; member++)
		{
			long unit_index = squad ? forge_skirmish_member_unit(squad->member_ids[member]) : player_unit;
			real_point3d origin;
			real along, across;

			if (unit_index == NONE || !object_try_and_get(unit_index) || object_get(unit_index)->object.parent_object_index != NONE)
				continue;
			object_get_origin(unit_index, &origin);
			along = (origin.x - at.x) * forward->i + (origin.y - at.y) * forward->j;
			across = (origin.y - at.y) * forward->i - (origin.x - at.x) * forward->j;
			if (along > 1.0f && along < 5.5f && (real)fabs(across) < 1.7f && (real)fabs(origin.z - at.z) < 2.5f)
				return TRUE;
		}
	}
	return FALSE;
}

/* (forge_ai_move_actor_control, a character with an enemy in sight near it,
which is otherwise left to the engine's fighting where it stands) whether a
Skirmish character has cover to go to first: a spot of its own it is not
at yet */
static boolean forge_skirmish_to_cover(
	struct forge_ai_mover *mover)
{
	short member = 0;
	short squad_index;
	real_point3d cover;

	if (!forge_skirmish.active || (squad_index = forge_skirmish_squad_of_id(mover->placed_id, &member)) == NONE ||
		!forge_skirmish_member_cover(mover, squad_index, member, &cover))
	{
		return FALSE;
	}
	return forge_ai_distance2d(&actor_get(mover->actor_index)->input.position.body_position, &cover) > 1.2f;
}

/* (forge_ai_move_actor_control, a tick its character walks to its goal) a
Skirmish character marching to its order runs, as in a fight: the engine's
alert walk is a stroll across a map */
static void forge_skirmish_moving(
	struct forge_ai_mover *mover)
{
	if (forge_skirmish.active && forge_skirmish_squad_of_id(mover->placed_id, NULL) != NONE)
		actor_get(mover->actor_index)->orders.move.override_movement_type = _actor_movement_type_combat;
}

/* (forge_ai_drive_plan) whether a character is a Skirmish squad's: its
vehicle is driven straight at its squad's next waypoint when the
navigation finds no way there (a campaign level's is long in the making) */
static boolean forge_skirmish_member(
	struct forge_ai_mover const *mover)
{
	return forge_skirmish.active && forge_skirmish_squad_of_id(mover->placed_id, NULL) != NONE;
}

/* (forge_ai_board_update) whether a character may board a vehicle: a
Skirmish squad's, its squad's own alone. Left to the nearest free seat, a
Marine of a riding squad sat down in the map's own Warthog beside its base
(Sidewinder, Blood Gulch) and stayed there, its squad gone without it */
static boolean forge_skirmish_boards(
	struct forge_ai_mover const *mover,
	long vehicle_index)
{
	short squad_index;
	struct forge_placed const *placed;

	if (!forge_skirmish.active || (squad_index = forge_skirmish_squad_of_id(mover->placed_id, NULL)) == NONE)
		return TRUE;
	placed = forge_skirmish.squads[squad_index].vehicle_id != NONE ?
		forge_skirmish_placed_of_id(forge_skirmish.squads[squad_index].vehicle_id) : NULL;
	return placed && placed->object_index == vehicle_index;
}

/* a squad's members' goals chosen again at their next tick (an order given) */
static void forge_skirmish_squad_replan(
	struct skirmish_squad const *squad)
{
	short index, member;

	for (index = 0; index < forge_ai_move.mover_count; index++)
	{
		struct forge_ai_mover *mover = &forge_ai_move.movers[index];

		for (member = 0; member < squad->member_count; member++)
		{
			if (mover->placed_id == squad->member_ids[member])
			{
				mover->goal_kind = _forge_ai_goal_none;
				mover->wait_until = 0;
				mover->blocked_until = 0;
				mover->headway_tick = game_time_get();
				break;
			}
		}
	}
}

static boolean skirmish_reach_alone;

/* ---- the squads' voices: a squad of the player's answers when it is
selected or ordered, in its characters' own words. One of its members
speaks a line of its unit's dialogue (the engine's vocalizations, as its AI
picks them: unit_test_speech finds the line of the kind in the character's
dialogue, by the kind's own fallbacks) - an "advance re" for MOVE, an
"advance" for ATTACK, "cover" for HOLD... (skirmish_voice_lines). In first
person the character says it where it stands (unit_speak, the AI's own way:
its mouth moves, the sound is the unit's); in the commander view it is
heard as a radio line is, not placed in the world (the engine's
unspatialized sound, as a conversation's radio participant). One voice an
order, however many squads or members: the next waits SKIRMISH_VOICE_GAP,
a selection's longer, and the members take turns. SQUAD VOICES (the
lobby's, "forge skirmish voices on|off") turns them off */

enum
{
	_skirmish_voice_select = 0,
	_skirmish_voice_move,
	_skirmish_voice_attack,
	_skirmish_voice_hold,
	_skirmish_voice_follow,
	_skirmish_voice_take_over,
	NUMBER_OF_SKIRMISH_VOICES
};

#define SKIRMISH_VOICE_LINES 3
static char const *const skirmish_voice_names[NUMBER_OF_SKIRMISH_VOICES] = { "SELECT", "MOVE", "ATTACK", "HOLD", "FOLLOW", "TAKE OVER" };
/* (dialogue_definitions.c's names, tried in turn) */
static char const *const skirmish_voice_lines[NUMBER_OF_SKIRMISH_VOICES][SKIRMISH_VOICE_LINES] =
{
	{ "sighted friend player", "alert friend re", NULL },
	{ "advance re", "alert friend re", "advance" },
	{ "advance", "new combat group re", "advance re" },
	{ "cover", "alert friend re", "advance re" },
	{ "advance re", "alert friend re", "sighted friend player" },
	{ "sighted friend player", "advance re", NULL },
};
/* ticks between two voices; after a selection's, an order's may come
sooner; between two selections' */
#define SKIRMISH_VOICE_GAP (TICKS_PER_SECOND * 3 / 2)
#define SKIRMISH_VOICE_AFTER_SELECT (TICKS_PER_SECOND / 2)
#define SKIRMISH_VOICE_SELECT_GAP (TICKS_PER_SECOND * 4)

static struct
{
	long tick;
	short kind;
	short turn;
	/* the squads selected when last looked at (a bit each) */
	unsigned long selected;
	/* (the log's) */
	long played;
	long quiet;
} forge_skirmish_voice_state;

static void forge_skirmish_voice(
	short squad_index,
	short kind)
{
	struct skirmish_squad const *squad;
	long now = game_time_get();
	long since = now - forge_skirmish_voice_state.tick;
	short try_index, line;

	if (!forge_skirmish.active || forge_skirmish.setup.voices_off || squad_index < 0 || squad_index >= forge_skirmish.squad_count ||
		skirmish_reach_alone)
	{
		return;
	}
	squad = &forge_skirmish.squads[squad_index];
	if (squad->side != _skirmish_side_player)
		return;
	/* (not on top of the last one) */
	if (forge_skirmish_voice_state.played && since >= 0 &&
		since < (kind == _skirmish_voice_select ? SKIRMISH_VOICE_SELECT_GAP :
			forge_skirmish_voice_state.kind == _skirmish_voice_select ? SKIRMISH_VOICE_AFTER_SELECT : SKIRMISH_VOICE_GAP))
	{
		forge_skirmish_voice_state.quiet++;
		return;
	}
	for (try_index = 0; try_index < squad->member_count; try_index++)
	{
		short member = (short)((forge_skirmish_voice_state.turn + try_index) % squad->member_count);
		long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);

		if (unit_index == NONE || unit_get(unit_index)->unit.dialogue_index == NONE ||
			TEST_FLAG(object_get(unit_index)->object.damage_flags, _object_dead_bit))
		{
			continue;
		}
		for (line = 0; line < SKIRMISH_VOICE_LINES && skirmish_voice_lines[kind][line]; line++)
		{
			short vocalization_type = dialogue_get_vocalization_type_by_name(skirmish_voice_lines[kind][line]);
			long sound_definition_index = NONE;
			short play_type;

			if (vocalization_type == NONE)
				continue;
			play_type = unit_test_speech(unit_index, _unit_speech_communicate, TRUE, FALSE, NULL, &vocalization_type,
				&sound_definition_index);
			if (play_type <= 0 || sound_definition_index == NONE)
				continue;
			if (forge_skirmish.commander)
			{
				unspatialized_impulse_sound_new(sound_definition_index, 1.f);
			}
			else
			{
				struct unit_speech_item speech_item;

				csmemset(&speech_item, 0, sizeof(speech_item));
				speech_item.vocalization_type = vocalization_type;
				speech_item.sound_definition_index = sound_definition_index;
				speech_item.priority = _unit_speech_communicate;
				ai_communication_packet_new(&speech_item.ai);
				unit_speak(unit_index, play_type, &speech_item);
			}
			forge_skirmish_voice_state.tick = now;
			forge_skirmish_voice_state.kind = kind;
			forge_skirmish_voice_state.turn = (short)(member + 1);
			forge_skirmish_voice_state.played++;
			platform_log("skirmish: voice: %s #%ld answers %s with \"%s\" (%s): %s, %s", squad->name, squad->member_ids[member],
				skirmish_voice_names[kind], skirmish_voice_lines[kind][line], dialogue_get_vocalization_name(vocalization_type, FALSE),
				tag_get_name(sound_definition_index) ? tag_get_name(sound_definition_index) : "?",
				forge_skirmish.commander ? "heard as a radio line (commander view)" : "said by the character");
			return;
		}
	}
	forge_skirmish_voice_state.quiet++;
	platform_log("skirmish: voice: %s has no line for %s now (its members busy speaking, or none in their dialogue)", squad->name,
		skirmish_voice_names[kind]);
}

/* (forge_ai_tags.c, a multiplayer map's campaign characters brought in:
their dialogue is left out but for these) whether a vocalization is one of
the squads' answers (NONE: whether any is wanted: a Skirmish game with its
voices on) */
boolean forge_ai_tags_dialogue_line(
	short vocalization_type)
{
	short kind, line;

	if ((!forge_skirmish.requested && !forge_skirmish.active) || forge_skirmish.setup.voices_off)
		return FALSE;
	if (vocalization_type == NONE)
		return TRUE;
	for (kind = 0; kind < NUMBER_OF_SKIRMISH_VOICES; kind++)
	{
		for (line = 0; line < SKIRMISH_VOICE_LINES && skirmish_voice_lines[kind][line]; line++)
		{
			if (dialogue_get_vocalization_type_by_name(skirmish_voice_lines[kind][line]) == vocalization_type)
				return TRUE;
		}
	}
	return FALSE;
}

/* (forge_skirmish_update) a squad newly selected answers */
static void forge_skirmish_voice_selection(
	void)
{
	unsigned long selected = 0;
	short index, newly = NONE;

	for (index = 0; index < forge_skirmish.squad_count && index < 32; index++)
	{
		if (forge_skirmish.squads[index].selected && forge_skirmish.squads[index].side == _skirmish_side_player)
		{
			selected |= 1UL << index;
			if (newly == NONE && !(forge_skirmish_voice_state.selected & (1UL << index)))
				newly = index;
		}
	}
	forge_skirmish_voice_state.selected = selected;
	if (newly != NONE)
		forge_skirmish_voice(newly, _skirmish_voice_select);
}

static void forge_skirmish_order(
	short squad_index,
	short order,
	real_point3d const *point)
{
	struct skirmish_squad *squad = &forge_skirmish.squads[squad_index];

	squad->order = order;
	squad->order_tick = game_time_get();
	squad->halt_tick = 0;
	if (point)
		squad->order_point = *point;
	else if (!forge_skirmish_squad_center(squad, &squad->order_point))
		return;
	squad->route_count = 0;
	{
		real_point3d center;

		if ((order == _skirmish_order_move || order == _skirmish_order_attack) && forge_skirmish_squad_center(squad, &center) &&
			distance3d(&center, &squad->order_point) > SKIRMISH_LEG)
		{
			forge_skirmish_route(squad, &center);
		}
	}
	forge_skirmish_squad_replan(squad);
	forge_skirmish_voice(squad_index, order == _skirmish_order_move ? _skirmish_voice_move : order == _skirmish_order_attack ?
		_skirmish_voice_attack : order == _skirmish_order_follow ? _skirmish_voice_follow : _skirmish_voice_hold);
	forge_skirmish.orders_given++;
	platform_log("skirmish: %s %s: %s at %.1f %.1f %.1f (%d alive)", skirmish_side_names[squad->side], squad->name,
		skirmish_order_names[order], squad->order_point.x, squad->order_point.y, squad->order_point.z,
		(int)forge_skirmish_squad_alive(squad));
}

/* a team's base: its CTF flag, else the middle of its spawn points; FALSE
for none */
static boolean forge_skirmish_team_base(
	short team,
	real_point3d *base)
{
	struct scenario *scenario = global_scenario_get();
	struct forge_spawn const *marker = forge_skirmish_layout_side(_forge_spawn_skirmish_base, team);
	long index, count = 0;

	/* (the map's Skirmish layout's base, when it has one) */
	if (marker)
	{
		*base = marker->home.position;
		return TRUE;
	}
	for (index = 0; index < scenario->netgame_flags.count; index++)
	{
		struct scenario_netgame_flag const *flag = TAG_BLOCK_GET_ELEMENT(&scenario->netgame_flags, index,
			struct scenario_netgame_flag);

		if (flag->type == _netgame_flag_ctf_flag && flag->team_index == team)
		{
			*base = flag->position;
			return TRUE;
		}
	}
	base->x = base->y = base->z = 0.f;
	for (index = 0; index < scenario->players.count; index++)
	{
		struct player_starting_location const *location = TAG_BLOCK_GET_ELEMENT(&scenario->players, index,
			struct player_starting_location);

		if (location->team_index != team)
			continue;
		base->x += location->position.x;
		base->y += location->position.y;
		base->z += location->position.z;
		count++;
	}
	if (!count)
		return FALSE;
	base->x /= (real)count;
	base->y /= (real)count;
	base->z /= (real)count;
	return TRUE;
}

/* where a side's squads stand at the start: on the open ground round its
base (a flag inside a base, spawn points on its roof: out of the way), on
the navigation's walkable surfaces, the nearest the enemy first, apart;
up to count */
static short forge_skirmish_team_spots(
	real_point3d const *base,
	real_point3d const *enemy,
	real_point3d *spots,
	short count)
{
	static real const radii[] = { 12.f, 15.f, 18.f, 22.f, 9.f };
	real facing = arctangent(enemy->y - base->y, enemy->x - base->x);
	short found = 0, ring, step;

	for (ring = 0; ring < (short)NUMBEROF(radii) && found < count; ring++)
	{
		for (step = 0; step < 24 && found < count; step++)
		{
			/* (0, +15, -15, +30, -30 ... degrees from the enemy's way) */
			real turn = (real)((step + 1) / 2) * (real)(15.0 * 3.14159265358979 / 180.0) * ((step & 1) ? 1.f : -1.f);
			real_point3d ground, walkable;
			short other;

			if (!forge_skirmish_ground(base->x + cosine(facing + turn) * radii[ring], base->y + sine(facing + turn) * radii[ring],
				base->z, &ground) ||
				(real)fabs(ground.z - base->z) > 2.5f || forge_ai_ground(&ground, &walkable) == NONE ||
				(real)fabs(walkable.z - ground.z) > 0.6f)
			{
				continue;
			}
			for (other = 0; other < found && distance3d(&spots[other], &walkable) >= 5.5f; other++)
				;
			if (other < found)
				continue;
			spots[found++] = walkable;
		}
	}
	return found;
}

/* a character of the roster placed at a spot, on a side: its placed id, or
NONE */
static long forge_skirmish_place_member(
	char const *name,
	real_point3d const *spot,
	real facing,
	short side)
{
	short entry = forge_palette_find(name);
	real_point3d position = *spot;
	real_vector3d forward, up;
	struct forge_placed *placed;
	long object_index;
	short refusal;

	if (entry == NONE || forge_globals.palette[entry].category != _forge_category_ai)
	{
		/* (a mission's own characters are named by its own variants: the
		first of the same kind, its name's first word - "Marine", "Grunt") */
		char kind[24];
		short index;
		size_t length = strcspn(name, " ");

		entry = NONE;
		snprintf(kind, sizeof(kind), "%.*s", (int)MIN(length, sizeof(kind) - 1), name);
		for (index = 0; index < forge_globals.palette_count && entry == NONE; index++)
		{
			if (forge_globals.palette[index].category == _forge_category_ai &&
				!_strnicmp(forge_globals.palette[index].name, kind, strlen(kind)))
			{
				entry = index;
			}
		}
		if (entry != NONE)
			platform_log("skirmish: no character \"%s\" here: %s instead", name, forge_globals.palette[entry].name);
		if (entry == NONE)
		{
			platform_log("skirmish: no character \"%s\" (the campaign maps it comes from are missing?)", name);
			return NONE;
		}
	}
	forward.i = cosine(facing);
	forward.j = sine(facing);
	forward.k = 0.f;
	up = *global_up3d;
	position.z += 0.3f;
	object_index = forge_place(forge_globals.palette[entry].tag_index, &position, &forward, &up, TRUE, &refusal);
	if (object_index == NONE || (placed = forge_placed_of_object(object_index)) == NULL)
	{
		platform_log("skirmish: %s not placed at %.1f %.1f %.1f (%d)", name, position.x, position.y, position.z, (int)refusal);
		return NONE;
	}
	placed->ai_team = side == _skirmish_side_player ? FORGE_AI_TEAM_PLAYER :
		skirmish_factions[PIN(forge_skirmish.setup.enemy, 0, NUMBER_OF_FORGE_SKIRMISH_FACTIONS - 1)].enemy_team;
	/* (a mover: forge_ai_move_update moves the characters that do not hold;
	its goals are its squad's, forge_skirmish_goal) */
	placed->move.behavior = FORGE_FILE_AI_PATROL;
	placed->move.route = 0;
	placed->move.options = 0;
	/* (awake wherever it is: a unit far from every player is otherwise put
	to sleep, and walks nowhere) */
	object_set_automatic_deactivation(object_index, FALSE);
	object_activate(object_index);
	forge_ai_apply(placed);
	return placed->id;
}

/* (VEHICLES) a riding squad's vehicle placed beside it, toward the enemy,
and its members set to board it (Forge's VEHICLES: they board a free one
near them, and drive it, or gun it, to their goals) */
static void forge_skirmish_squad_vehicle(
	struct skirmish_squad *squad,
	real_point3d const *spot,
	real facing)
{
	char const *word = skirmish_factions[squad->faction].vehicle;
	short entry = NONE, index;
	real_point3d at, ground;
	real_vector3d forward, up;
	struct forge_placed *placed;
	long object_index;
	short refusal;

	if (!word)
		return;
	/* (the campaign's, whose seats the AI's bodies have animations for,
	before the map's own) */
	for (index = 0; index < forge_globals.palette_count && entry == NONE; index++)
	{
		if (forge_globals.palette[index].category == _forge_category_campaign_vehicles &&
			strstr(tag_get_name(forge_globals.palette[index].tag_index), word))
		{
			entry = index;
		}
	}
	for (index = 0; index < forge_globals.palette_count && entry == NONE; index++)
	{
		if (forge_globals.palette[index].category == _forge_category_vehicles &&
			strstr(tag_get_name(forge_globals.palette[index].tag_index), word))
		{
			entry = index;
		}
	}
	if (entry == NONE)
	{
		platform_log("skirmish: no %s on this map or in the campaign maps", word);
		return;
	}
	/* (ahead of the squad; a rock or a bank there: to one side, then
	behind - put on the squad's own spot, among its members, a Warthog was
	boarded by one of them and never driven: Assault on the Control Room's
	enemy home) */
	{
		static short const turns[] = { 0, 45, -45, 90, -90, 135, -135, 180 };
		boolean found = FALSE;

		for (index = 0; index < (short)NUMBEROF(turns) && !found; index++)
		{
			real turned = facing + (real)turns[index] * (real)(3.14159265358979 / 180.0);
			long cx, cy;

			at = *spot;
			at.x += cosine(turned) * 5.f;
			at.y += sine(turned) * 5.f;
			found = forge_skirmish_ground(at.x, at.y, spot->z - 10.f, &ground) && (real)fabs(ground.z - spot->z) < 1.5f;
			/* (on the squads' map's open ground) */
			if (found && forge_skirmish_grid.built && forge_skirmish_grid.cell > 0.f)
			{
				cx = (long)((at.x - forge_skirmish_grid.x0) / forge_skirmish_grid.cell);
				cy = (long)((at.y - forge_skirmish_grid.y0) / forge_skirmish_grid.cell);
				found = cx >= 0 && cy >= 0 && cx < forge_skirmish_grid.width && cy < forge_skirmish_grid.height &&
					forge_skirmish_grid.heights[cy * SKIRMISH_GRID_SIDE + cx] != SKIRMISH_GRID_NONE &&
					(real)fabs(forge_skirmish_grid.heights[cy * SKIRMISH_GRID_SIDE + cx] - ground.z) < 1.5f;
			}
		}
		at = found ? ground : *spot;
	}
	at.z += 0.8f;
	forward.i = cosine(facing);
	forward.j = sine(facing);
	forward.k = 0.f;
	up = *global_up3d;
	object_index = forge_place(forge_globals.palette[entry].tag_index, &at, &forward, &up, TRUE, &refusal);
	if (object_index == NONE || (placed = forge_placed_of_object(object_index)) == NULL)
	{
		platform_log("skirmish: %s's %s not placed (%d)", squad->name, word, (int)refusal);
		return;
	}
	object_set_automatic_deactivation(object_index, FALSE);
	squad->vehicle_id = placed->id;
	squad->vehicle_home = at;
	squad->vehicle_forward = forward;
	for (index = 0; index < squad->member_count; index++)
	{
		struct forge_placed *member = forge_skirmish_placed_of_id(squad->member_ids[index]);

		if (member)
			member->move.options |= FORGE_FILE_AI_OPTION_VEHICLES;
	}
	platform_log("skirmish: %s rides a %s", squad->name, forge_tag_leaf(placed->tag_index));
}

/* whether a faction has characters on this map: one of the palette's whose
name begins as its leader's does ("Marine", "Elite", "Floodcombat") */
static boolean forge_skirmish_faction_here(
	short faction)
{
	char const *leader = skirmish_factions[faction].roster[0];
	size_t length = strcspn(leader, " ");
	short index;

	for (index = 0; index < forge_globals.palette_count; index++)
	{
		if (forge_globals.palette[index].category == _forge_category_ai && !_strnicmp(forge_globals.palette[index].name, leader, length))
			return TRUE;
	}
	return FALSE;
}

/* (forge_skirmish_place_armies) the armies this map can field: a mission
has its own characters only (a multiplayer map gets every faction's from
the campaign maps; bringing them into a mission crashed the renderer on
Two Betrayals), so a side whose faction is not here takes the first that
is - Two Betrayals has no marines: the player's army is its Covenant there
- and the enemy another one than the player's when there is one (its
Flood) */
static void forge_skirmish_armies_here(
	void)
{
	short ally = (short)PIN(forge_skirmish.setup.ally, 0, NUMBER_OF_FORGE_SKIRMISH_FACTIONS - 1);
	short enemy = (short)PIN(forge_skirmish.setup.enemy, 0, NUMBER_OF_FORGE_SKIRMISH_FACTIONS - 1);
	short faction;

	if (!forge_skirmish_faction_here(ally))
	{
		for (faction = 0; faction < NUMBER_OF_FORGE_SKIRMISH_FACTIONS; faction++)
		{
			if (forge_skirmish_faction_here(faction))
			{
				platform_log("skirmish: no %s on this map: the player's army is its %s", skirmish_factions[ally].name,
					skirmish_factions[faction].name);
				forge_skirmish_notice("No %s on this map: your army is %s", skirmish_factions[ally].name, skirmish_factions[faction].name);
				if (faction == enemy)
					enemy = NONE;
				ally = faction;
				break;
			}
		}
	}
	if (enemy == NONE || !forge_skirmish_faction_here(enemy))
	{
		short found = NONE;

		for (faction = 0; faction < NUMBER_OF_FORGE_SKIRMISH_FACTIONS; faction++)
		{
			if (forge_skirmish_faction_here(faction) && (found == NONE || (found == ally && faction != ally)))
				found = faction;
		}
		if (found != NONE)
		{
			platform_log("skirmish: the enemy's army on this map is its %s", skirmish_factions[found].name);
			enemy = found;
		}
		else
		{
			enemy = (short)PIN(forge_skirmish.setup.enemy, 0, NUMBER_OF_FORGE_SKIRMISH_FACTIONS - 1);
		}
	}
	forge_skirmish.setup.ally = ally;
	forge_skirmish.setup.enemy = enemy;
}

/* the two armies placed: squads_per_side squads a side at its base */
static boolean forge_skirmish_place_armies(
	void)
{
	short side;

	forge_skirmish.squad_count = 0;
	forge_skirmish_armies_here();
	if (!forge_skirmish_team_base(0, &forge_skirmish.bases[_skirmish_side_player]) ||
		!forge_skirmish_team_base(1, &forge_skirmish.bases[_skirmish_side_enemy]))
	{
		platform_log("skirmish: the map has no two teams' bases (CTF flags or team spawns)");
		return FALSE;
	}
	platform_log("skirmish: the bases: the player's at %.1f %.1f %.1f, the enemy's at %.1f %.1f %.1f",
		forge_skirmish.bases[0].x, forge_skirmish.bases[0].y, forge_skirmish.bases[0].z, forge_skirmish.bases[1].x,
		forge_skirmish.bases[1].y, forge_skirmish.bases[1].z);
	for (side = 0; side < NUMBER_OF_SKIRMISH_SIDES; side++)
	{
		real_point3d spots[SKIRMISH_MAXIMUM_SQUADS];
		real_point3d const *base = &forge_skirmish.bases[side];
		real_point3d const *other = &forge_skirmish.bases[!side];
		char const *const *roster = skirmish_factions[PIN(side == _skirmish_side_player ? forge_skirmish.setup.ally :
			forge_skirmish.setup.enemy, 0, NUMBER_OF_FORGE_SKIRMISH_FACTIONS - 1)].roster;
		short roster_count = SKIRMISH_ROSTER_SIZE;
		short spot_count = forge_skirmish_team_spots(base, other, spots, forge_skirmish.setup.squads);
		real facing = arctangent(other->y - base->y, other->x - base->x);
		struct forge_spawn const *rally = forge_skirmish_layout_side(_forge_spawn_skirmish_rally, side);
		short squad_number;

		/* (the layout's rally point, in front of the base toward the fight:
		the army and its vehicles face that way, not the other base through a
		wall - Sidewinder's arms, whose bases face each other across the ridge:
		a Warthog put nose to the wall there never left) */
		if (rally && forge_ai_distance2d(&rally->home.position, base) > 3.f)
			facing = arctangent(rally->home.position.y - base->y, rally->home.position.x - base->x);

		if (!spot_count)
		{
			spots[0] = *base;
			spot_count = 1;
		}
		for (squad_number = 0; squad_number < forge_skirmish.setup.squads &&
			forge_skirmish.squad_count < SKIRMISH_MAXIMUM_SQUADS; squad_number++)
		{
			struct skirmish_squad *squad = &forge_skirmish.squads[forge_skirmish.squad_count];
			real_point3d const *spot = &spots[squad_number % spot_count];
			short member;

			csmemset(squad, 0, sizeof(*squad));
			squad->side = side;
			squad->faction = (short)PIN(side == _skirmish_side_player ? forge_skirmish.setup.ally : forge_skirmish.setup.enemy, 0,
				NUMBER_OF_FORGE_SKIRMISH_FACTIONS - 1);
			snprintf(squad->name, sizeof(squad->name), "%s", skirmish_squad_names[squad_number % NUMBEROF(skirmish_squad_names)]);
			for (member = 0; member < roster_count && member < SKIRMISH_MAXIMUM_MEMBERS; member++)
			{
				struct skirmish_squad ring;
				real_point3d at;
				long id;

				ring.member_count = roster_count;
				forge_skirmish_formation_point(&ring, member, spot, &at);
				/* (on the ground there: a spot at a ledge's edge has its ring
				partly below, and a character placed in the air falls) */
				{
					real_point3d ground;

					if (forge_skirmish_ground(at.x, at.y, spot->z - 10.f, &ground) && ground.z > spot->z - 1.5f &&
						ground.z < spot->z + 1.5f)
					{
						at = ground;
					}
					else
					{
						at = *spot;
					}
				}
				id = forge_skirmish_place_member(roster[member], &at, facing, side);
				if (id != NONE)
					squad->member_ids[squad->member_count++] = id;
			}
			if (!squad->member_count)
				continue;
			squad->vehicle_id = NONE;
			if (squad_number < forge_skirmish.setup.vehicles)
				forge_skirmish_squad_vehicle(squad, spot, facing);
			squad->order = _skirmish_order_hold;
			squad->order_point = *spot;
			squad->order_tick = game_time_get();
			squad->home = *spot;
			forge_skirmish.squad_count++;
			platform_log("skirmish: %s squad %s: %d at %.1f %.1f %.1f", skirmish_side_names[side], squad->name,
				(int)squad->member_count, spot->x, spot->y, spot->z);
		}
	}
	return forge_skirmish.squad_count > 0;
}

/* a wave of reinforcements: each squad's dead filled again at its home,
while its side has reinforcements left; they go where its order says */
static void forge_skirmish_wave(
	void)
{
	short squad_index, brought[NUMBER_OF_SKIRMISH_SIDES] = { 0, 0 };
	real facing;

	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad *squad = &forge_skirmish.squads[squad_index];
		real_point3d const *other = &forge_skirmish.bases[!squad->side];
		/* (they come at the side's rally point, the layout's, else at the
		squad's home) */
		struct forge_spawn const *rally = forge_skirmish_layout_side(_forge_spawn_skirmish_rally, squad->side);
		real_point3d const *from = rally ? &rally->home.position : &squad->home;
		short member, filled = 0;

		facing = arctangent(other->y - from->y, other->x - from->x);
		for (member = 0; member < squad->member_count && forge_skirmish.tickets[squad->side] > 0; member++)
		{
			real_point3d at, ground;
			long id;

			if (forge_skirmish_member_unit(squad->member_ids[member]) != NONE)
				continue;
			forge_skirmish_formation_point(squad, member, from, &at);
			if (forge_skirmish_ground(at.x, at.y, from->z - 10.f, &ground) && (real)fabs(ground.z - from->z) < 1.5f)
				at = ground;
			else
				at = *from;
			id = forge_skirmish_place_member(skirmish_factions[squad->faction].roster[member % SKIRMISH_ROSTER_SIZE], &at,
				facing, squad->side);
			if (id == NONE)
				continue;
			squad->member_ids[member] = id;
			if (squad->vehicle_id != NONE && forge_skirmish_placed_of_id(id))
				forge_skirmish_placed_of_id(id)->move.options |= FORGE_FILE_AI_OPTION_VEHICLES;
			forge_skirmish.tickets[squad->side]--;
			brought[squad->side]++;
			filled++;
		}
		/* (the way to its order again, from home or the rally point: the new
		members' way) */
		if (filled && (squad->order == _skirmish_order_move || squad->order == _skirmish_order_attack ||
			(rally && squad->order == _skirmish_order_hold)) && distance3d(from, &squad->order_point) > SKIRMISH_LEG)
		{
			forge_skirmish_route(squad, from);
		}
	}
	if (brought[0] || brought[1])
	{
		platform_log("skirmish: reinforcements%s: %d for the player (%d left), %d for the enemy (%d left)",
			forge_skirmish_layout_count(_forge_spawn_skirmish_rally) ? " (at the layout's rally points)" : "", (int)brought[0],
			(int)forge_skirmish.tickets[0], (int)brought[1], (int)forge_skirmish.tickets[1]);
		if (brought[0])
			forge_skirmish_notice("Reinforcements: %d", (int)brought[0]);
	}
}

/* the end: a side with nobody alive and no reinforcements left has lost */
static void forge_skirmish_result_update(
	void)
{
	short alive[NUMBER_OF_SKIRMISH_SIDES] = { 0, 0 };
	short squad_index;

	if (forge_skirmish.result)
		return;
	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
		alive[forge_skirmish.squads[squad_index].side] += forge_skirmish_squad_alive(&forge_skirmish.squads[squad_index]);
	if (!alive[_skirmish_side_enemy] && !forge_skirmish.tickets[_skirmish_side_enemy])
		forge_skirmish.result = 1;
	else if (!alive[_skirmish_side_player] && !forge_skirmish.tickets[_skirmish_side_player])
		forge_skirmish.result = 2;
	if (forge_skirmish.result)
	{
		platform_log("skirmish: the game is over: %s after %ld s (%d of the player's alive, %d of the enemy's)",
			forge_skirmish.result == 1 ? "won" : "lost", (game_time_get() - forge_skirmish.start_tick) / TICKS_PER_SECOND,
			(int)alive[0], (int)alive[1]);
		forge_skirmish_notice("%s", forge_skirmish.result == 1 ? "Victory: the enemy army is destroyed" :
			"Defeat: your army is destroyed");
	}
}

/* ---- control points: where they are. The map's Skirmish layout's (the
one saved from Forge, else the map's built-in one: spots picked by hand,
open, flat ground the fight goes through, as far from either home or in
mirrored pairs, reached by the squads and their vehicles: tried with "forge
skirmish reach"); on a map with neither, spots found on the squads' map:
the middle of the way between the bases, then the most even spots either
side of it, each checked there (both homes reach it, open and flat) */

/* the squads' map's way lengths (world units) from each side's home, every
cell's (REAL_MAX: none) */
static float skirmish_grid_reach[NUMBER_OF_SKIRMISH_SIDES][SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE];

/* the way lengths from a cell to every cell, into lengths */
static void forge_skirmish_grid_flood(
	long start,
	float *lengths)
{
	long cell;

	for (cell = 0; cell < SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE; cell++)
		lengths[cell] = (float)REAL_MAX;
	if (start == NONE)
		return;
	/* (the ground under the layout's objects walked, for this: see
	skirmish_grid_covered_heights) */
	for (cell = 0; cell < SKIRMISH_GRID_SIDE * (long)forge_skirmish_grid.height; cell++)
	{
		if (skirmish_grid_covered[cell])
			forge_skirmish_grid.heights[cell] = skirmish_grid_covered_heights[cell];
	}
	csmemset(forge_skirmish_grid.state, 0, sizeof(forge_skirmish_grid.state));
	forge_skirmish_grid.heap_count = 0;
	forge_skirmish_grid.cost[start] = 0.f;
	forge_skirmish_grid.state[start] = 1;
	forge_skirmish_heap_push(start);
	while (forge_skirmish_grid.heap_count > 0)
	{
		short direction;

		cell = forge_skirmish_heap_pop();
		if (forge_skirmish_grid.state[cell] == 2)
			continue;
		forge_skirmish_grid.state[cell] = 2;
		lengths[cell] = forge_skirmish_grid.cost[cell] * (float)forge_skirmish_grid.cell;
		for (direction = 0; direction < 8; direction++)
		{
			long next = forge_skirmish_grid_joined(cell, direction);
			float cost;

			if (next == NONE || forge_skirmish_grid.state[next] == 2)
				continue;
			cost = forge_skirmish_grid.cost[cell] + (direction < 4 ? 1.f : 1.4142f);
			if (forge_skirmish_grid.state[next] == 1 && forge_skirmish_grid.cost[next] <= cost)
				continue;
			forge_skirmish_grid.cost[next] = cost;
			forge_skirmish_grid.state[next] = 1;
			forge_skirmish_heap_push(next);
		}
	}
	for (cell = 0; cell < SKIRMISH_GRID_SIDE * (long)forge_skirmish_grid.height; cell++)
	{
		if (skirmish_grid_covered[cell])
			forge_skirmish_grid.heights[cell] = SKIRMISH_GRID_NONE;
	}
}

/* a cell's middle on the ground */
static void forge_skirmish_grid_point(
	long cell,
	real_point3d *point)
{
	point->x = forge_skirmish_grid.x0 + ((real)(cell % SKIRMISH_GRID_SIDE) + 0.5f) * forge_skirmish_grid.cell;
	point->y = forge_skirmish_grid.y0 + ((real)(cell / SKIRMISH_GRID_SIDE) + 0.5f) * forge_skirmish_grid.cell;
	point->z = (real)forge_skirmish_grid.heights[cell];
}

/* what keeps a cell from being a point's spot (none: it fits): a home that
doesn't reach it, the ground round it (the point's radius) not open and
flat, a base too near */
enum
{
	_skirmish_misfit_player_way = 1 << 0,
	_skirmish_misfit_enemy_way = 1 << 1,
	_skirmish_misfit_ground = 1 << 2,
	_skirmish_misfit_base = 1 << 3,
};

static long forge_skirmish_point_cell_check(
	long cell,
	real radius)
{
	long cx = cell % SKIRMISH_GRID_SIDE, cy = cell / SKIRMISH_GRID_SIDE;
	long reach = (long)(radius / forge_skirmish_grid.cell + 0.5f);
	float here = forge_skirmish_grid.heights[cell];
	real_point3d point;
	long dx, dy, misfit = 0;
	short side;

	if (here == SKIRMISH_GRID_NONE)
		return _skirmish_misfit_ground | _skirmish_misfit_player_way | _skirmish_misfit_enemy_way;
	if (skirmish_grid_reach[0][cell] >= (float)REAL_MAX)
		misfit |= _skirmish_misfit_player_way;
	if (skirmish_grid_reach[1][cell] >= (float)REAL_MAX)
		misfit |= _skirmish_misfit_enemy_way;
	forge_skirmish_grid_point(cell, &point);
	for (side = 0; side < NUMBER_OF_SKIRMISH_SIDES; side++)
	{
		if (forge_ai_distance2d(&point, &forge_skirmish.bases[side]) < SKIRMISH_POINT_BASE_CLEARANCE)
			misfit |= _skirmish_misfit_base;
	}
	for (dy = -reach; dy <= reach && !(misfit & _skirmish_misfit_ground); dy++)
	{
		for (dx = -reach; dx <= reach; dx++)
		{
			long x = cx + dx, y = cy + dy;
			float height;

			if (dx * dx + dy * dy > reach * reach)
				continue;
			if (x < 0 || y < 0 || x >= forge_skirmish_grid.width || y >= forge_skirmish_grid.height)
			{
				misfit |= _skirmish_misfit_ground;
				break;
			}
			height = forge_skirmish_grid.heights[y * SKIRMISH_GRID_SIDE + x];
			/* (a cell under one of the layout's objects: cover, open ground) */
			if (height == SKIRMISH_GRID_NONE && skirmish_grid_covered[y * SKIRMISH_GRID_SIDE + x])
				continue;
			/* (open: walked, and reached; flat: within a step of the middle) */
			if (height == SKIRMISH_GRID_NONE || (real)fabs(height - here) > SKIRMISH_POINT_FLAT ||
				(!(misfit & _skirmish_misfit_player_way) && skirmish_grid_reach[0][y * SKIRMISH_GRID_SIDE + x] >= (float)REAL_MAX))
			{
				misfit |= _skirmish_misfit_ground;
				break;
			}
		}
	}
	return misfit;
}

/* whether a cell is a point's spot (a point of the usual radius) */
static boolean forge_skirmish_point_cell_fits(
	long cell)
{
	return !forge_skirmish_point_cell_check(cell, SKIRMISH_POINT_RADIUS);
}

/* a point placed at a cell, on the navigation's ground */
static void forge_skirmish_point_add(
	long cell,
	char const *how)
{
	real_point3d point, walkable;

	forge_skirmish_grid_point(cell, &point);
	if (forge_ai_ground(&point, &walkable) != NONE && (real)fabs(walkable.z - point.z) < 1.f)
		point = walkable;
	forge_skirmish.points[forge_skirmish.point_count].radius = SKIRMISH_POINT_RADIUS;
	forge_skirmish.points[forge_skirmish.point_count++].position = point;
	platform_log("skirmish: control point %c at %.1f %.1f %.1f (%s): %.0f world units from the player's home, %.0f from the enemy's",
		(char)('A' + forge_skirmish.point_count - 1), point.x, point.y, point.z, how, skirmish_grid_reach[0][cell],
		skirmish_grid_reach[1][cell]);
}

/* spots found on the squads' map, as a front line: A in the middle of the
way between the homes (as far from either, on the way or near it), B on the
player's half and C on the enemy's, each SKIRMISH_POINT_FORWARD of the way
from its own home: the side's near point, mirrored so either side's is as far
from its home as the other's. A side's near point is easier to keep, the
middle is fought over, and taking the other side's near point pushes the
front to its base. B and C keep near the way (not much longer) */
static void forge_skirmish_points_find(
	short wanted)
{
	real_point3d const *a = &forge_skirmish.bases[0], *b = &forge_skirmish.bases[1];
	real dx = b->x - a->x, dy = b->y - a->y;
	real length = (real)sqrt(dx * dx + dy * dy);
	float shortest = (float)REAL_MAX;
	float b_near = 0.f, b_far = 0.f;
	long cell;
	short pass;

	for (cell = 0; cell < SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE; cell++)
	{
		if (skirmish_grid_reach[0][cell] < (float)REAL_MAX && skirmish_grid_reach[1][cell] < (float)REAL_MAX)
			shortest = MIN(shortest, skirmish_grid_reach[0][cell] + skirmish_grid_reach[1][cell]);
	}
	if (shortest >= (float)REAL_MAX || length < 1.f)
		return;
	/* (pass 0: the middle; 1: the player's near point; 2: the enemy's,
	mirroring it; one point wanted: the middle only; two: the near points) */
	for (pass = wanted == 2 ? 1 : 0; pass < 3 && forge_skirmish.point_count < wanted; pass++)
	{
		long best = NONE;
		real best_score = REAL_MAX;

		for (cell = 0; cell < SKIRMISH_GRID_SIDE * forge_skirmish_grid.height; cell++)
		{
			float to0 = skirmish_grid_reach[0][cell], to1 = skirmish_grid_reach[1][cell];
			float own, detour;
			real_point3d point;
			real score;
			short other;

			if (cell % SKIRMISH_GRID_SIDE >= forge_skirmish_grid.width || to0 >= (float)REAL_MAX || to1 >= (float)REAL_MAX)
				continue;
			detour = to0 + to1 - shortest;
			if (detour > shortest * (pass ? 0.3f : 0.15f))
				continue;
			forge_skirmish_grid_point(cell, &point);
			if (pass == 0)
			{
				score = (real)fabs(to0 - to1) + detour * 0.25f;
			}
			else
			{
				own = pass == 1 ? to0 : to1;
				if (pass == 1)
				{
					/* (as near the wanted share of the way as can be, near the way) */
					score = (real)fabs(own - SKIRMISH_POINT_FORWARD * shortest) + detour * 0.2f;
				}
				else
				{
					/* (the player's near point mirrored: as far from either home
					as it is from the other; on a map turned about its middle
					(Blood Gulch) or mirrored across it (Sidewinder) alike) */
					score = (real)fabs(own - b_near) * 2.f + (real)fabs(to0 - b_far) * 2.f + detour * 0.2f;
				}
			}
			if (score >= best_score)
				continue;
			for (other = 0; other < forge_skirmish.point_count &&
				forge_ai_distance2d(&point, &forge_skirmish.points[other].position) >= SKIRMISH_POINT_SPACING; other++)
				;
			if (other < forge_skirmish.point_count || !forge_skirmish_point_cell_fits(cell))
				continue;
			best_score = score;
			best = cell;
		}
		if (best == NONE)
			continue;
		if (pass == 1)
		{
			b_near = skirmish_grid_reach[0][best];
			b_far = skirmish_grid_reach[1][best];
		}
		forge_skirmish_point_add(best, pass == 0 ? "found: the middle" : pass == 1 ? "found: the player's near point" :
			"found: the enemy's near point");
	}
}

/* the control points placed (the map's Skirmish layout's - saved, else
built in -, else found), as many as the setup asks */
static void forge_skirmish_points_place(
	void)
{
	short wanted = (short)PIN(forge_skirmish.setup.points, 0, FORGE_SKIRMISH_MAXIMUM_POINTS);
	short index;

	/* (AUTO: the map's Skirmish layout's, else 3) */
	if (forge_skirmish.setup.points == FORGE_SKIRMISH_POINTS_AUTO)
	{
		wanted = forge_skirmish_auto_points(forge_map_of_level(forge_globals.game_map));
		platform_log("skirmish: control points AUTO: %d", (int)wanted);
	}
	forge_skirmish.point_count = 0;
	if (!wanted || !forge_skirmish_grid.built || !forge_skirmish.squad_count)
		return;
	/* (the homes: each side's first squad's, out on the open ground) */
	for (index = 0; index < NUMBER_OF_SKIRMISH_SIDES; index++)
	{
		short squad_index;

		for (squad_index = 0; squad_index < forge_skirmish.squad_count && forge_skirmish.squads[squad_index].side != index;
			squad_index++)
			;
		forge_skirmish_grid_flood(squad_index < forge_skirmish.squad_count ?
			forge_skirmish_grid_cell(&forge_skirmish.squads[squad_index].home) : NONE, skirmish_grid_reach[index]);
	}
	if (forge_skirmish_layout_count(_forge_spawn_skirmish_point) > 0)
	{
		/* (the map's Skirmish layout's, as they were placed - by letter -,
		each with its radius; one that doesn't fit is said, never moved) */
		short letter;

		for (letter = 0; letter < FORGE_SKIRMISH_MAXIMUM_POINTS; letter++)
		{
			for (index = 0; index < forge_globals.spawn_count && forge_skirmish.point_count < wanted; index++)
			{
				struct forge_spawn const *marker = &forge_globals.spawns[index];
				struct skirmish_point *point = &forge_skirmish.points[forge_skirmish.point_count];
				long cell, misfit;

				if (marker->kind != _forge_spawn_skirmish_point || marker->channel != letter)
					continue;
				point->position = marker->home.position;
				point->position.z -= FORGE_MARKER_CLEARANCE;
				point->radius = forge_skirmish_layout_radius(marker);
				cell = forge_skirmish_grid_cell(&point->position);
				misfit = cell != NONE ? forge_skirmish_point_cell_check(cell, point->radius) : _skirmish_misfit_ground;
				forge_skirmish.point_count++;
				platform_log("skirmish: control point %c at %.1f %.1f %.1f (the Skirmish layout's, radius %.0f): %.0f world units from "
					"the player's home, %.0f from the enemy's%s", (char)('A' + forge_skirmish.point_count - 1), point->position.x,
					point->position.y, point->position.z, point->radius, cell != NONE ? skirmish_grid_reach[0][cell] : -1.f,
					cell != NONE ? skirmish_grid_reach[1][cell] : -1.f, !misfit ? "" : (misfit & _skirmish_misfit_ground) ?
					" (doesn't fit, its ground not open and flat all round: kept where it was placed)" : (misfit & _skirmish_misfit_base) ?
					" (doesn't fit, near a base: kept where it was placed)" : " (doesn't fit, not walked to: kept where it was placed)");
			}
		}
	}
	else
	{
		forge_skirmish_points_find(wanted);
	}
	/* (none: a small or roofed map (Derelict, Longest, Hang 'Em High...),
	whose squads' map has no open ground both homes reach; their King of the
	Hill hills were tried, 2026-12-03, and the squads didn't get to them, or
	stood in them from the start: no points rather than unfair ones) */
	for (index = 0; index < forge_skirmish.point_count; index++)
	{
		struct skirmish_point *point = &forge_skirmish.points[index];

		point->control = 0.f;
		point->owner = NONE;
		point->present[0] = point->present[1] = 0;
		forge_skirmish_point_ring_heights(&point->position, point->radius, point->ring_z);
	}
	if (forge_skirmish.point_count < wanted && !forge_skirmish_layout_count(_forge_spawn_skirmish_point))
		platform_log("skirmish: %d control points asked for, room for %d", (int)wanted, (int)forge_skirmish.point_count);
}

/* whether a unit stands in a point */
static boolean forge_skirmish_in_point(
	long unit_index,
	struct skirmish_point const *point)
{
	real_point3d origin;

	object_get_origin(unit_index, &origin);
	return forge_ai_distance2d(&origin, &point->position) <= point->radius &&
		(real)fabs(origin.z - point->position.z) <= SKIRMISH_POINT_REACH;
}

/* (every half second) who stands in each point, the holds moved, the
points taken and lost; (every SKIRMISH_INCOME_SECONDS) each side's income */
static void forge_skirmish_points_update(
	void)
{
	long now = game_time_get();
	short index;

	if (!forge_skirmish.point_count)
		return;
	if (now >= forge_skirmish.point_tick)
	{
		long player_unit = forge_skirmish_player_unit();

		forge_skirmish.point_tick = now + TICKS_PER_SECOND / 2;
		for (index = 0; index < forge_skirmish.point_count; index++)
		{
			struct skirmish_point *point = &forge_skirmish.points[index];
			short squad_index, member, holder;
			real step;

			point->present[0] = point->present[1] = 0;
			for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
			{
				struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];

				for (member = 0; member < squad->member_count; member++)
				{
					long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);

					if (unit_index != NONE && forge_skirmish_in_point(unit_index, point))
						point->present[squad->side]++;
				}
			}
			/* (the Spartan, when the player is him: a body possessed is a
			squad's) */
			if (!forge_skirmish.possessing && player_unit != NONE && object_try_and_get(player_unit) &&
				!TEST_FLAG(object_get(player_unit)->object.damage_flags, _object_dead_bit) &&
				forge_skirmish_in_point(player_unit, point))
			{
				point->present[_skirmish_side_player]++;
			}
			if (!point->present[0] == !point->present[1])
				continue;
			/* (alone in it: the hold toward that side, sooner with more) */
			step = 0.5f / (real)SKIRMISH_CAPTURE_SECONDS * MIN(1.f + 0.25f * (real)(point->present[0] + point->present[1] - 1), 2.f);
			point->control = PIN(point->control + (point->present[0] ? step : -step), -1.f, 1.f);
			holder = point->owner;
			if (point->control >= 1.f)
				holder = _skirmish_side_player;
			else if (point->control <= -1.f)
				holder = _skirmish_side_enemy;
			else if ((point->owner == _skirmish_side_player && point->control <= 0.f) ||
				(point->owner == _skirmish_side_enemy && point->control >= 0.f))
			{
				holder = NONE;
			}
			if (holder != point->owner)
			{
				short lost = point->owner;

				point->owner = holder;
				platform_log("skirmish: control point %c: %s (%d of the player's in it, %d of the enemy's)", (char)('A' + index),
					holder == NONE ? "neutral" : skirmish_side_names[holder], (int)point->present[0], (int)point->present[1]);
				if (holder == _skirmish_side_player)
					forge_skirmish_notice("Point %c taken", (char)('A' + index));
				else if (holder == _skirmish_side_enemy)
					forge_skirmish_notice("Point %c taken by the enemy", (char)('A' + index));
				else if (lost == _skirmish_side_player)
					forge_skirmish_notice("Point %c lost", (char)('A' + index));
			}
		}
	}
	if (now >= forge_skirmish.income_tick)
	{
		short income[NUMBER_OF_SKIRMISH_SIDES] = { 0, 0 };

		forge_skirmish.income_tick = now + SKIRMISH_INCOME_SECONDS * TICKS_PER_SECOND;
		for (index = 0; index < forge_skirmish.point_count; index++)
		{
			if (forge_skirmish.points[index].owner != NONE)
				income[forge_skirmish.points[index].owner]++;
		}
		for (index = 0; index < NUMBER_OF_SKIRMISH_SIDES; index++)
			forge_skirmish.tickets[index] = (short)MIN(forge_skirmish.tickets[index] + income[index], SKIRMISH_MAXIMUM_TICKETS);
		if (income[0] || income[1])
		{
			platform_log("skirmish: control points' income: %d for the player (%d), %d for the enemy (%d)", (int)income[0],
				(int)forge_skirmish.tickets[0], (int)income[1], (int)forge_skirmish.tickets[1]);
		}
	}
}

/* (the tests' "reach <seconds> player|enemy") one side's squad tried alone:
everything else of both armies taken away, so no fight is in its way, and
the game not ended for it */
static boolean skirmish_reach_alone;

/* (the tests' "reach") a squad put back at its home, holding there; its
vehicle put back where it was placed, those in it with it (the others
board it again from their home). TRUE when it rides */
static boolean forge_skirmish_reach_home(
	struct skirmish_squad *squad)
{
	long vehicle_index = squad->vehicle_id != NONE ? forge_skirmish_member_unit(squad->vehicle_id) : NONE;
	boolean riding = FALSE;
	short member;

	if (vehicle_index != NONE)
	{
		object_set_position(vehicle_index, &squad->vehicle_home, &squad->vehicle_forward, global_up3d);
		riding = TRUE;
	}
	for (member = 0; member < squad->member_count; member++)
	{
		long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);
		real_point3d at;

		if (unit_index == NONE || object_get(unit_index)->object.parent_object_index != NONE)
			continue;
		forge_skirmish_formation_point(squad, member, &squad->home, &at);
		at.z += 0.5f;
		object_set_position(unit_index, &at, NULL, NULL);
	}
	forge_skirmish_order((short)(squad - forge_skirmish.squads), _skirmish_order_hold, &squad->home);
	return riding;
}

/* (the tests' "reach") a job started: its squad back at its home (unless it
rides), then sent to its point */
static void forge_skirmish_reach_start(
	void)
{
	struct skirmish_squad *squad = &forge_skirmish.squads[forge_skirmish.reach_jobs[forge_skirmish.reach_job].squad_index];
	struct skirmish_point const *point = &forge_skirmish.points[forge_skirmish.reach_jobs[forge_skirmish.reach_job].point_index];
	boolean riding = forge_skirmish_reach_home(squad);

	forge_skirmish_order((short)(squad - forge_skirmish.squads), _skirmish_order_move, &point->position);
	forge_skirmish.reach_tick = game_time_get();
	platform_log("skirmish: reach: %s %s (%s%s) sent to point %c", skirmish_side_names[squad->side], squad->name,
		skirmish_factions[squad->faction].name, riding ? ", riding" : "",
		(char)('A' + forge_skirmish.reach_jobs[forge_skirmish.reach_job].point_index));
}

/* (the tests' "reach", each tick) the job's squad there (its middle in the
point), or out of time: logged, the next one */
static void forge_skirmish_reach_update(
	void)
{
	struct skirmish_squad const *squad;
	struct skirmish_point const *point;
	real_point3d center;
	real seconds;
	boolean there;

	if (!forge_skirmish.reach_active)
		return;
	squad = &forge_skirmish.squads[forge_skirmish.reach_jobs[forge_skirmish.reach_job].squad_index];
	point = &forge_skirmish.points[forge_skirmish.reach_jobs[forge_skirmish.reach_job].point_index];
	seconds = (real)(game_time_get() - forge_skirmish.reach_tick) / (real)TICKS_PER_SECOND;
	if (!forge_skirmish_squad_center(squad, &center))
	{
		platform_log("skirmish: reach: FAILED: %s %s to point %c: all dead after %.1f s", skirmish_side_names[squad->side],
			squad->name, (char)('A' + forge_skirmish.reach_jobs[forge_skirmish.reach_job].point_index), seconds);
		there = FALSE;
	}
	else
	{
		/* (a squad riding is there when its vehicle is, driven: the way is
		the vehicle's; one of its crew left behind on foot - the driver doesn't
		wait - would keep the squad's middle out of the point) */
		long vehicle_index = squad->vehicle_id != NONE ? forge_skirmish_member_unit(squad->vehicle_id) : NONE;

		if (vehicle_index != NONE)
		{
			short member;

			for (member = 0; member < squad->member_count; member++)
			{
				long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);

				if (unit_index != NONE && object_get(unit_index)->object.parent_object_index == vehicle_index)
				{
					object_get_origin(vehicle_index, &center);
					break;
				}
			}
		}
		there = forge_ai_distance2d(&center, &point->position) <= point->radius &&
			(real)fabs(center.z - point->position.z) <= SKIRMISH_POINT_REACH;
		if (!there && game_time_get() - forge_skirmish.reach_tick < forge_skirmish.reach_limit)
			return;
		if (there)
			forge_skirmish.reach_arrived++;
		platform_log("skirmish: reach: %s: %s %s (%s) to point %c in %.1f s%s", there ? "arrived" : "FAILED",
			skirmish_side_names[squad->side], squad->name, skirmish_factions[squad->faction].name,
			(char)('A' + forge_skirmish.reach_jobs[forge_skirmish.reach_job].point_index), seconds,
			there ? "" : " (out of time)");
		if (!there)
		{
			platform_log("skirmish: reach: ... it stands at %.1f %.1f %.1f, %.1f world units from the point", center.x, center.y,
				center.z, forge_ai_distance2d(&center, &point->position));
		}
	}
	/* (home again: out of the next one's way) */
	forge_skirmish_reach_home(&forge_skirmish.squads[forge_skirmish.reach_jobs[forge_skirmish.reach_job].squad_index]);
	if (++forge_skirmish.reach_job < forge_skirmish.reach_job_count)
	{
		forge_skirmish_reach_start();
		return;
	}
	forge_skirmish.reach_active = FALSE;
	platform_log("skirmish: reach: done: %d of %d arrived", (int)forge_skirmish.reach_arrived, (int)forge_skirmish.reach_job_count);
}

/* the enemy commander: every few seconds, a squad of its holding sent to
ATTACK the player's squad nearest it (else the player's base) */
static void forge_skirmish_enemy_think(
	void)
{
	long now = game_time_get();
	short squad_index, enemy_number = 0, enemy_squads = 0, parked = 0, most;

	short difficulty = (short)PIN(forge_skirmish.setup.difficulty, 0, NUMBER_OF_FORGE_SKIRMISH_DIFFICULTIES - 1);

	if (now - forge_skirmish.start_tick < skirmish_enemy_first_seconds[difficulty] * TICKS_PER_SECOND ||
		now < forge_skirmish.enemy_think_tick)
	{
		return;
	}
	forge_skirmish.enemy_think_tick = now + skirmish_enemy_think_seconds[difficulty] * TICKS_PER_SECOND;
	/* (the points it owns are held: a squad standing on a point that is
	wholly its own is parked there - a MOVE to the point, so its members take
	the cover in the ring and fight from it - while the rest go on. Half its
	squads at most, the points nearest the player's base first; a squad is
	let go when its point is lost or contested down, and attacks again) */
	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad *squad = &forge_skirmish.squads[squad_index];

		if (squad->side != _skirmish_side_enemy)
			continue;
		if (!forge_skirmish_squad_alive(squad))
		{
			squad->garrison = 0;
			continue;
		}
		enemy_squads++;
	}
	most = enemy_squads / 2;
	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad *squad = &forge_skirmish.squads[squad_index];

		if (squad->side != _skirmish_side_enemy || !squad->garrison)
			continue;
		if (squad->garrison > forge_skirmish.point_count || parked >= most ||
			forge_skirmish.points[squad->garrison - 1].owner != _skirmish_side_enemy ||
			squad->order != _skirmish_order_move)
		{
			if (squad->garrison <= forge_skirmish.point_count)
			{
				platform_log("skirmish: the enemy commander: %s leaves point %c (%s)", squad->name, 'A' + squad->garrison - 1,
					forge_skirmish.points[squad->garrison - 1].owner != _skirmish_side_enemy ? "lost" : "needed elsewhere");
			}
			squad->garrison = 0;
			continue;
		}
		parked++;
	}
	while (parked < most)
	{
		short point_index, best_point = NONE, best_squad = NONE;
		real best = REAL_MAX;

		for (point_index = 0; point_index < forge_skirmish.point_count; point_index++)
		{
			struct skirmish_point const *point = &forge_skirmish.points[point_index];
			real front = distance3d(&point->position, &forge_skirmish.bases[_skirmish_side_player]);
			short nearest = NONE;
			real nearest_distance = point->radius + 8.f;

			if (point->owner != _skirmish_side_enemy || point->control > -1.f || front >= best)
				continue;
			for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
			{
				struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];
				real_point3d center;

				if (squad->side == _skirmish_side_enemy && squad->garrison == point_index + 1)
					break;
				if (squad->side != _skirmish_side_enemy || squad->garrison || squad->vehicle_id != NONE ||
					!forge_skirmish_squad_center(squad, &center) || distance3d(&center, &point->position) >= nearest_distance)
				{
					continue;
				}
				nearest_distance = distance3d(&center, &point->position);
				nearest = squad_index;
			}
			/* (held already, or nobody on it) */
			if (squad_index < forge_skirmish.squad_count || nearest == NONE)
				continue;
			best = front;
			best_point = point_index;
			best_squad = nearest;
		}
		if (best_point == NONE)
			break;
		forge_skirmish.squads[best_squad].garrison = best_point + 1;
		platform_log("skirmish: the enemy commander: %s holds point %c (its own): parked in its cover", forge_skirmish.squads[best_squad].name,
			'A' + best_point);
		forge_skirmish_order(best_squad, _skirmish_order_move, &forge_skirmish.points[best_point].position);
		parked++;
	}
	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];
		real_point3d from, target = forge_skirmish.bases[_skirmish_side_player];
		real best = REAL_MAX;
		short other;

		if (squad->side != _skirmish_side_enemy || squad->garrison || !forge_skirmish_squad_center(squad, &from))
			continue;
		/* (every other squad after the nearest control point it doesn't
		hold, while there is one) */
		if (forge_skirmish.point_count && (enemy_number++ & 1) == 0)
		{
			short point_index, nearest = NONE;

			for (point_index = 0; point_index < forge_skirmish.point_count; point_index++)
			{
				struct skirmish_point const *point = &forge_skirmish.points[point_index];

				if (point->owner == _skirmish_side_enemy && point->control <= -1.f)
					continue;
				if (distance3d(&point->position, &from) < best)
				{
					best = distance3d(&point->position, &from);
					nearest = point_index;
				}
			}
			if (nearest != NONE)
			{
				target = forge_skirmish.points[nearest].position;
				if (squad->order != _skirmish_order_attack || distance3d(&squad->order_point, &target) > 3.f)
					forge_skirmish_order(squad_index, _skirmish_order_attack, &target);
				continue;
			}
			best = REAL_MAX;
		}
		for (other = 0; other < forge_skirmish.squad_count; other++)
		{
			real_point3d center;

			if (forge_skirmish.squads[other].side != _skirmish_side_player ||
				!forge_skirmish_squad_center(&forge_skirmish.squads[other], &center))
			{
				continue;
			}
			if (distance3d(&center, &from) < best)
			{
				best = distance3d(&center, &from);
				target = center;
			}
		}
		/* (a new order when it holds, or its target moved on) */
		if (squad->order != _skirmish_order_attack || distance3d(&squad->order_point, &target) > 10.f)
			forge_skirmish_order(squad_index, _skirmish_order_attack, &target);
	}
}

/* the ground under a point of the map, looking down from high over it; FALSE
for none */
static boolean forge_skirmish_ground(
	real x,
	real y,
	real above,
	real_point3d *ground)
{
	struct collision_result collision;
	real_point3d from;
	real_vector3d down;

	from.x = x;
	from.y = y;
	from.z = above + 12.f;
	down.i = 0.f;
	down.j = 0.f;
	down.k = -80.f;
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &from, &down,
		NONE, &collision))
	{
		return FALSE;
	}
	*ground = collision.point;
	return TRUE;
}

/* the squads' map's walked ground at a point: its cell's height (a cell an
object closes: the ground under it), else the nearest walked cell's within
`reach` cells; FALSE for none, or no map yet. Where a line down from the
level's top meets a cliff's top or nothing (a mission's canyon) */
static boolean forge_skirmish_walked_height(
	real x,
	real y,
	short reach,
	real *height)
{
	long cx, cy, nx, ny;
	real best = REAL_MAX;

	if (!forge_skirmish_grid.built || forge_skirmish_grid.cell <= 0.f)
		return FALSE;
	cx = (long)((x - forge_skirmish_grid.x0) / forge_skirmish_grid.cell);
	cy = (long)((y - forge_skirmish_grid.y0) / forge_skirmish_grid.cell);
	for (ny = MAX(0, cy - reach); ny <= MIN((long)forge_skirmish_grid.height - 1, cy + reach); ny++)
	{
		for (nx = MAX(0, cx - reach); nx <= MIN((long)forge_skirmish_grid.width - 1, cx + reach); nx++)
		{
			float cell = forge_skirmish_grid.heights[ny * SKIRMISH_GRID_SIDE + nx];
			real away = (real)((nx - cx) * (nx - cx) + (ny - cy) * (ny - cy));

			if (cell == SKIRMISH_GRID_NONE && skirmish_grid_covered[ny * SKIRMISH_GRID_SIDE + nx])
				cell = skirmish_grid_covered_heights[ny * SKIRMISH_GRID_SIDE + nx];
			if (cell != SKIRMISH_GRID_NONE && away < best)
			{
				best = away;
				*height = cell;
			}
		}
	}
	return best < REAL_MAX;
}

/* the commander's camera where it is set to be: its position and its yaw
and pitch (looking down) */
static void forge_skirmish_camera_goal(
	real_point3d *position,
	real *yaw,
	real *pitch)
{
	real zoom = (forge_skirmish.distance - SKIRMISH_CAMERA_NEAR) / (SKIRMISH_CAMERA_FAR - SKIRMISH_CAMERA_NEAR);
	real down = SKIRMISH_CAMERA_PITCH_NEAR + (SKIRMISH_CAMERA_PITCH_FAR - SKIRMISH_CAMERA_PITCH_NEAR) * PIN(zoom, 0.f, 1.f);

	real_vector3d back;
	real_point3d from = forge_skirmish.focus;
	real distance = forge_skirmish.distance;
	struct collision_result collision;

	*yaw = forge_skirmish.yaw;
	*pitch = -down;
	back.i = -cosine(forge_skirmish.yaw) * cosine(down);
	back.j = -sine(forge_skirmish.yaw) * cosine(down);
	back.k = sine(down);
	/* (kept inside the level: a map's walls, cliffs and closed sky are its
	structure's, and outside it nothing of the level is drawn; the camera
	comes nearer at once and goes back out slowly) */
	from.z += 0.5f;
	{
		real_vector3d reach;

		scale_vector3d(&back, distance, &reach);
		if (collision_test_vector(FLAG(_collision_test_structure_bit), &from, &reach, NONE, &collision))
			distance = MAX(3.f, distance * collision.t - 1.5f);
	}
	if (distance < forge_skirmish.pulled || forge_skirmish.pulled <= 0.f)
		forge_skirmish.pulled = distance;
	else
		forge_skirmish.pulled += (distance - forge_skirmish.pulled) * 0.08f;
	position->x = from.x + back.i * forge_skirmish.pulled;
	position->y = from.y + back.j * forge_skirmish.pulled;
	position->z = from.z + back.k * forge_skirmish.pulled;
}

static void forge_skirmish_view_set(
	boolean commander)
{
	long unit_index = forge_skirmish_player_unit();

	if (commander == forge_skirmish.commander)
		return;
	if (commander)
	{
		real_point3d position;
		real_vector3d forward;
		real yaw, pitch;

		/* (above where the Spartan stands, looking his way) */
		if (unit_index != NONE && object_try_and_get(unit_index))
			object_get_origin(unit_index, &forge_skirmish.focus);
		else
			forge_skirmish.focus = forge_skirmish.bases[_skirmish_side_player];
		/* (looking toward the enemy's base, the first time; after, the way
		it looked when the view was left) */
		if (forge_skirmish.distance <= 0.f)
		{
			real_point3d const *from = &forge_skirmish.bases[_skirmish_side_player];
			real_point3d const *to = &forge_skirmish.bases[_skirmish_side_enemy];

			forge_skirmish.yaw = arctangent(to->y - from->y, to->x - from->x);
			forge_skirmish.distance = 50.f;
		}
		(void)forward;
		forge_skirmish_camera_goal(&position, &yaw, &pitch);
		forward.i = cosine(pitch) * cosine(yaw);
		forward.j = cosine(pitch) * sine(yaw);
		forward.k = sine(pitch);
		director_forge_camera(forge_globals.local_player_index, TRUE, &position, &forward);
		forge_skirmish.camera_position = position;
		forge_skirmish.camera_yaw = yaw;
		forge_skirmish.camera_pitch = pitch;
		forge_skirmish.commander = TRUE;
		forge_skirmish.dragging = FALSE;
		forge_skirmish.held = forge_skirmish.held_before = 0xFFFFFFFF;
		players_unzoom_all();
		forge_menu_command_open();
		platform_log("skirmish: the commander view, over %.1f %.1f %.1f", forge_skirmish.focus.x, forge_skirmish.focus.y,
			forge_skirmish.focus.z);
	}
	else
	{
		forge_skirmish.commander = FALSE;
		forge_skirmish.dragging = FALSE;
		forge_menu_command_close();
		director_forge_camera(forge_globals.local_player_index, FALSE, NULL, NULL);
		platform_log("skirmish: first person");
	}
}

/* ---- possession: the player drives one of his squads' characters in first
person, its actor set aside (as Stubbs's possession does, stubbs_possession.c)
and its squad following it; the Spartan waits where he stood. Back to the
commander view, or the character's death, gives the character an actor of
its variant again (ai_attach_free's) and the player the Spartan */

/* the character a possession takes: the one a click picked last, while its
squad is selected, else the selected squad's living member nearest the
camera's spot; NONE (and its squad) */
static long forge_skirmish_possess_target(
	short *squad_out)
{
	real best_distance = REAL_MAX;
	long best = NONE;
	short squad_index, member;

	*squad_out = NONE;
	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];

		if (!squad->selected || squad->side != _skirmish_side_player)
			continue;
		for (member = 0; member < squad->member_count; member++)
		{
			long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);
			real_point3d origin;
			real distance;

			if (unit_index == NONE || forge_ai_actor(unit_index) == NONE)
				continue;
			if (unit_index == forge_skirmish.picked_object)
			{
				*squad_out = squad_index;
				return unit_index;
			}
			object_get_origin(unit_index, &origin);
			distance = forge_ai_distance2d(&origin, &forge_skirmish.focus);
			if (distance < best_distance)
			{
				best_distance = distance;
				best = unit_index;
				*squad_out = squad_index;
			}
		}
	}
	return best;
}

/* the player takes one of his squads' characters; FALSE (and why, a
notice) when it can't be */
static boolean forge_skirmish_possess(
	long unit_index,
	short squad_index)
{
	long spartan = forge_skirmish_player_unit();
	struct forge_placed *placed = unit_index != NONE ? forge_placed_of_object(unit_index) : NULL;
	long actor_index = unit_index != NONE ? forge_ai_actor(unit_index) : NONE;
	struct skirmish_squad *squad = squad_index != NONE ? &forge_skirmish.squads[squad_index] : NULL;
	struct unit_datum *unit;
	short team;

	if (forge_skirmish.possessing || forge_skirmish.result || spartan == NONE || !placed || !squad ||
		squad->side != _skirmish_side_player || actor_index == NONE || unit_index == spartan ||
		unit_get(unit_index)->unit.actor_index != actor_index)
	{
		forge_skirmish_notice("%s", forge_skirmish.possessing ? "Already in a body" : "Select a squad to take over");
		return FALSE;
	}
	unit = unit_get(unit_index);
	forge_skirmish_voice(squad_index, _skirmish_voice_take_over);
	/* (its mind set aside: kept to give back) */
	forge_skirmish.possessed_variant = actor_get(actor_index)->meta.variant_definition_index;
	actor_delete(actor_index, FALSE);
	if (forge_skirmish.commander)
		forge_skirmish_view_set(FALSE);
	/* (the player drives it; it keeps its team) */
	team = unit->object.owner_team_index;
	players_set_local_player_unit(forge_globals.local_player_index, unit_index);
	unit->object.owner_team_index = team;
	forge_skirmish.possessing = TRUE;
	forge_skirmish.possessed_id = placed->id;
	forge_skirmish.possessed_squad = squad_index;
	forge_skirmish.spartan_unit = spartan;
	forge_skirmish.picked_object = NONE;
	/* (its squad after it: FOLLOW follows the player's unit) */
	forge_skirmish_order(squad_index, _skirmish_order_follow, NULL);
	forge_skirmish_notice("You are %s's %s. M: back to command", squad->name, forge_tag_leaf(placed->tag_index));
	return TRUE;
}

/* the possessed character given back to its AI (dead: nothing to give),
the player the Spartan again (dead: none, he respawns at the base) */
static void forge_skirmish_release(
	char const *why)
{
	struct forge_placed *placed;
	long unit_index, player_unit, spartan = forge_skirmish.spartan_unit;
	boolean spartan_alive;

	if (!forge_skirmish.possessing)
		return;
	forge_skirmish.possessing = FALSE;
	placed = forge_skirmish_placed_of_id(forge_skirmish.possessed_id);
	unit_index = forge_skirmish_member_unit(forge_skirmish.possessed_id);
	player_unit = forge_skirmish_player_unit();
	spartan_alive = spartan != NONE && forge_object_alive(spartan) &&
		!TEST_FLAG(object_get(spartan)->object.damage_flags, _object_dead_bit);
	/* (the player back in the Spartan: from the body he drove, or from no
	body, the one he drove dead) */
	if (player_unit == NONE || (placed && player_unit == placed->object_index))
	{
		if (spartan_alive)
			players_set_local_player_unit(forge_globals.local_player_index, spartan);
		else if (player_unit != NONE && unit_index != NONE)
			players_set_local_player_unit(forge_globals.local_player_index, NONE);
	}
	if (unit_index != NONE && placed && unit_get(unit_index)->unit.actor_index == NONE &&
		forge_skirmish.possessed_variant != NONE)
	{
		ai_scripting_attach_free(unit_index, forge_skirmish.possessed_variant);
		forge_ai_apply(placed);
	}
	platform_log("skirmish: possession over (%s): the character %s, the Spartan %s", why,
		unit_index != NONE ? "has its AI back" : "is dead", spartan_alive ? "is the player's again" : "is dead");
	forge_skirmish_notice("%s", why);
}

/* a point of the screen (the menus' units) as a ray into the frame drawn */
static boolean forge_skirmish_screen_ray(
	real x,
	real y,
	real_point3d *origin,
	real_vector3d *direction)
{
	struct render_camera const *camera = &forge_skirmish.view_camera;
	real width = (real)(camera->viewport_bounds.x1 - camera->viewport_bounds.x0);
	real height = (real)(camera->viewport_bounds.y1 - camera->viewport_bounds.y0);
	real half_width;
	real_point2d screen;

	if (!forge_skirmish.view_valid || width <= 0.f || height <= 0.f)
		return FALSE;
	/* (the menus' 480 lines fill the picture's height, their 640 columns
	in its middle) */
	half_width = 240.f * width / height;
	screen.x = (x - 320.f) / half_width;
	screen.y = (y - 240.f) / 240.f;
	render_camera_screen_to_world(camera, &forge_skirmish.view_frustum, &screen, origin, direction);
	return normalize3d(direction) > 0.f;
}

/* a world point on the screen (the menus' units); FALSE when off it */
static boolean forge_skirmish_world_to_menu(
	real_point3d const *point,
	real *x,
	real *y)
{
	struct render_camera const *camera = &render.camera;
	real width = (real)(camera->viewport_bounds.x1 - camera->viewport_bounds.x0);
	real height = (real)(camera->viewport_bounds.y1 - camera->viewport_bounds.y0);
	real_point2d screen;

	if (width <= 0.f || height <= 0.f || !render_camera_world_to_screen(camera, &render.frustum, point, &screen))
		return FALSE;
	screen.x -= (real)camera->viewport_bounds.x0;
	screen.y -= (real)camera->viewport_bounds.y0;
	*x = 320.f + (screen.x / width * 2.f - 1.f) * 240.f * width / height;
	*y = screen.y / height * 480.f;
	return TRUE;
}

/* where the pointer is on the ground; FALSE for nowhere */
static boolean forge_skirmish_pointer_point(
	short x,
	short y,
	real_point3d *point)
{
	real_point3d origin;
	real_vector3d direction;
	struct collision_result collision;

	if (!forge_skirmish_screen_ray((real)x, (real)y, &origin, &direction))
		return FALSE;
	scale_vector3d(&direction, 800.f, &direction);
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &origin,
		&direction, NONE, &collision))
	{
		return FALSE;
	}
	*point = collision.point;
	return TRUE;
}

/* the unit drawn nearest a point of the screen, within the pick's reach */
static struct skirmish_shown const *forge_skirmish_shown_at(
	real x,
	real y)
{
	struct skirmish_shown const *best = NULL;
	real best_distance = SKIRMISH_PICK_RADIUS * SKIRMISH_PICK_RADIUS;
	short index;

	for (index = 0; index < forge_skirmish.shown_count; index++)
	{
		struct skirmish_shown const *shown = &forge_skirmish.shown[index];
		real dx = shown->x - x, dy = shown->y - y;

		if (dx * dx + dy * dy < best_distance)
		{
			best_distance = dx * dx + dy * dy;
			best = shown;
		}
	}
	return best;
}

static short forge_skirmish_selected_count(
	void)
{
	short index, count = 0;

	for (index = 0; index < forge_skirmish.squad_count; index++)
		count += forge_skirmish.squads[index].selected ? 1 : 0;
	return count;
}

static void forge_skirmish_select_none(
	void)
{
	short index;

	for (index = 0; index < forge_skirmish.squad_count; index++)
		forge_skirmish.squads[index].selected = FALSE;
}

/* the player's squads selected: one more, all, or the next after the last */
static void forge_skirmish_select_squad(
	short squad_index,
	boolean add)
{
	if (!add)
		forge_skirmish_select_none();
	if (squad_index != NONE && forge_skirmish.squads[squad_index].side == _skirmish_side_player)
		forge_skirmish.squads[squad_index].selected = TRUE;
}

static void forge_skirmish_select_all(
	void)
{
	short index;

	for (index = 0; index < forge_skirmish.squad_count; index++)
	{
		forge_skirmish.squads[index].selected = forge_skirmish.squads[index].side == _skirmish_side_player &&
			forge_skirmish_squad_alive(&forge_skirmish.squads[index]) > 0;
	}
}

static void forge_skirmish_select_next(
	void)
{
	short last = NONE, index, step;

	for (index = 0; index < forge_skirmish.squad_count; index++)
	{
		if (forge_skirmish.squads[index].selected)
			last = index;
	}
	for (step = 1; step <= forge_skirmish.squad_count; step++)
	{
		index = (short)((last + step + forge_skirmish.squad_count) % forge_skirmish.squad_count);
		if (forge_skirmish.squads[index].side == _skirmish_side_player && forge_skirmish_squad_alive(&forge_skirmish.squads[index]))
		{
			forge_skirmish_select_squad(index, FALSE);
			return;
		}
	}
}

/* (asked by a click or a drag) the squads with a unit in the box selected;
a click's, the squad of the unit under it */
static void forge_skirmish_select_box(
	short x0,
	short y0,
	short x1,
	short y1,
	boolean add)
{
	short index;

	if (ABS(x1 - x0) < 4 && ABS(y1 - y0) < 4)
	{
		struct skirmish_shown const *shown = forge_skirmish_shown_at((real)x1, (real)y1);

		forge_skirmish.picked_object = shown ? shown->object_index : NONE;
		if (shown && forge_skirmish.squads[shown->squad_index].side == _skirmish_side_player)
			forge_skirmish_select_squad(shown->squad_index, add);
		else if (!add)
			forge_skirmish_select_none();
		return;
	}
	if (!add)
		forge_skirmish_select_none();
	for (index = 0; index < forge_skirmish.shown_count; index++)
	{
		struct skirmish_shown const *shown = &forge_skirmish.shown[index];

		if (shown->x >= MIN(x0, x1) && shown->x <= MAX(x0, x1) && shown->y >= MIN(y0, y1) && shown->y <= MAX(y0, y1))
			forge_skirmish_select_squad(shown->squad_index, TRUE);
	}
}

/* (asked by a right click) the squads selected sent to the point under the
pointer: ATTACK there, or at the enemy unit under it */
static void forge_skirmish_order_at(
	short x,
	short y)
{
	struct skirmish_shown const *shown = forge_skirmish_shown_at((real)x, (real)y);
	real_point3d point;
	short index, count = 0;

	if (!forge_skirmish_selected_count())
	{
		forge_skirmish_notice("No squad selected");
		return;
	}
	{
		short which, kind = forge_skirmish_hud_at(x, y, &which);

		/* (on the minimap or the map overlay: the ground there) */
		if (kind == _skirmish_hud_minimap || kind == _skirmish_hud_overlay)
		{
			if (!forge_skirmish_map_point(x, y, &point))
				return;
			shown = NULL;
		}
		else if (kind != _skirmish_hud_none)
		{
			return;
		}
		else if (!(shown && forge_skirmish.squads[shown->squad_index].side == _skirmish_side_enemy &&
			object_try_and_get(shown->object_index)) && !forge_skirmish_pointer_point(x, y, &point))
		{
			return;
		}
	}
	if (shown && forge_skirmish.squads[shown->squad_index].side == _skirmish_side_enemy && object_try_and_get(shown->object_index))
		object_get_origin(shown->object_index, &point);
	for (index = 0; index < forge_skirmish.squad_count; index++)
	{
		if (!forge_skirmish.squads[index].selected)
			continue;
		forge_skirmish_order(index, forge_skirmish.right_order == FORGE_SKIRMISH_BUTTON_MOVE ? _skirmish_order_move :
			_skirmish_order_attack, &point);
		count++;
	}
	forge_skirmish_notice("%d squad%s: %s", (int)count, count == 1 ? "" : "s",
		forge_skirmish.right_order == FORGE_SKIRMISH_BUTTON_MOVE ? "move" : "attack");
}

/* the commander's camera moved by what is held, the wheel and the
pointer's edge */
static void forge_skirmish_camera_move(
	real seconds)
{
	unsigned int held = forge_skirmish.held == 0xFFFFFFFF ? 0 : forge_skirmish.held;
	real ahead = 0.f, across = 0.f, turn = 0.f, zoom = 0.f;
	real speed;
	real_point3d ground;

	if (held & GUIDE_INPUT_UP)
		ahead += 1.f;
	if (held & GUIDE_INPUT_DOWN)
		ahead -= 1.f;
	if (held & GUIDE_INPUT_RIGHT)
		across += 1.f;
	if (held & GUIDE_INPUT_LEFT)
		across -= 1.f;
	if (held & GUIDE_INPUT_LEFT_BUMPER)
		turn += 1.f;
	if (held & GUIDE_INPUT_RIGHT_BUMPER)
		turn -= 1.f;
	if (held & GUIDE_INPUT_LEFT_TRIGGER)
		zoom -= 1.f;
	if (held & GUIDE_INPUT_RIGHT_TRIGGER)
		zoom += 1.f;
	/* (the pointer at the screen's edge) */
	if (forge_skirmish.pointer_valid && !forge_skirmish.dragging && forge_skirmish.view_valid)
	{
		struct render_camera const *camera = &forge_skirmish.view_camera;
		real width = (real)(camera->viewport_bounds.x1 - camera->viewport_bounds.x0);
		real height = (real)(camera->viewport_bounds.y1 - camera->viewport_bounds.y0);
		real left = height > 0.f ? 320.f - 240.f * width / height : 0.f;
		real right = height > 0.f ? 320.f + 240.f * width / height : 640.f;

		if (forge_skirmish.pointer_x <= left + SKIRMISH_CAMERA_EDGE)
			across -= 1.f;
		else if (forge_skirmish.pointer_x >= right - SKIRMISH_CAMERA_EDGE)
			across += 1.f;
		if (forge_skirmish.pointer_y <= SKIRMISH_CAMERA_EDGE)
			ahead += 1.f;
		else if (forge_skirmish.pointer_y >= 480 - SKIRMISH_CAMERA_EDGE)
			ahead -= 1.f;
	}
	ahead = PIN(ahead, -1.f, 1.f);
	across = PIN(across, -1.f, 1.f);
	forge_skirmish.yaw += turn * SKIRMISH_CAMERA_TURN * seconds;
	forge_skirmish.distance += zoom * forge_skirmish.distance * 1.2f * seconds - (real)forge_skirmish.wheel * 5.f;
	forge_skirmish.wheel = 0;
	forge_skirmish.distance = PIN(forge_skirmish.distance, SKIRMISH_CAMERA_NEAR, SKIRMISH_CAMERA_FAR);
	speed = forge_skirmish.distance * SKIRMISH_CAMERA_PAN * seconds;
	forge_skirmish.focus.x += (cosine(forge_skirmish.yaw) * ahead + sine(forge_skirmish.yaw) * across) * speed;
	forge_skirmish.focus.y += (sine(forge_skirmish.yaw) * ahead - cosine(forge_skirmish.yaw) * across) * speed;
	/* (kept inside the map's world, over its ground) */
	{
		struct structure_bsp *bsp = global_structure_bsp_get();

		if (bsp)
		{
			forge_skirmish.focus.x = PIN(forge_skirmish.focus.x, bsp->world_bounds.x0, bsp->world_bounds.x1);
			forge_skirmish.focus.y = PIN(forge_skirmish.focus.y, bsp->world_bounds.y0, bsp->world_bounds.y1);
		}
	}
	{
		/* (the ground looked for from over the squads' map's top there, else
		a little over the focus: a mission's hills rise more than its reach) */
		real above = forge_skirmish.focus.z;

		if (forge_skirmish_grid.built)
		{
			long x = (long)((forge_skirmish.focus.x - forge_skirmish_grid.x0) / forge_skirmish_grid.cell);
			long y = (long)((forge_skirmish.focus.y - forge_skirmish_grid.y0) / forge_skirmish_grid.cell);

			real walked;

			/* (the walked ground near it before the level's top: a canyon's
			floor, not its cliffs' tops) */
			if (forge_skirmish_walked_height(forge_skirmish.focus.x, forge_skirmish.focus.y, 8, &walked))
			{
				above = walked + 1.f - 12.f;
			}
			else if (x >= 0 && y >= 0 && x < forge_skirmish_grid.width && y < forge_skirmish_grid.height &&
				skirmish_grid_tops[y * SKIRMISH_GRID_SIDE + x] != SKIRMISH_GRID_NONE)
			{
				above = MAX(above, (real)skirmish_grid_tops[y * SKIRMISH_GRID_SIDE + x] + 1.f);
			}
		}
		if (forge_skirmish_ground(forge_skirmish.focus.x, forge_skirmish.focus.y, above, &ground))
			forge_skirmish.focus.z += (ground.z - forge_skirmish.focus.z) * PIN(seconds * 6.f, 0.f, 1.f);
	}
}

/* the minimap's square: the map's ground round its middle, turned so the
camera looks up it. A world point's place on it (0 to 1 across and down),
and back */
static boolean forge_skirmish_minimap_frame(
	real_point2d *center,
	real *half)
{
	struct structure_bsp *bsp = global_structure_bsp_get();

	/* (the walkable ground's bounds, else the level's) */
	if (forge_skirmish_grid.built && forge_skirmish_grid.walkable > 0)
	{
		center->x = (forge_skirmish_grid.walk_x0 + forge_skirmish_grid.walk_x1) * 0.5f;
		center->y = (forge_skirmish_grid.walk_y0 + forge_skirmish_grid.walk_y1) * 0.5f;
		*half = MAX(forge_skirmish_grid.walk_x1 - forge_skirmish_grid.walk_x0, forge_skirmish_grid.walk_y1 - forge_skirmish_grid.walk_y0) *
			0.5f + 4.f;
		return TRUE;
	}
	if (!bsp)
		return FALSE;
	center->x = (bsp->world_bounds.x0 + bsp->world_bounds.x1) * 0.5f;
	center->y = (bsp->world_bounds.y0 + bsp->world_bounds.y1) * 0.5f;
	*half = MAX(bsp->world_bounds.x1 - bsp->world_bounds.x0, bsp->world_bounds.y1 - bsp->world_bounds.y0) * 0.5f;
	return *half > 0.f;
}

static boolean forge_skirmish_to_minimap(
	real_point3d const *point,
	float *x,
	float *y)
{
	real_point2d center;
	real half, dx, dy, across, ahead;

	if (!forge_skirmish_minimap_frame(&center, &half))
		return FALSE;
	dx = point->x - center.x;
	dy = point->y - center.y;
	across = dx * sine(forge_skirmish.yaw) - dy * cosine(forge_skirmish.yaw);
	ahead = dx * cosine(forge_skirmish.yaw) + dy * sine(forge_skirmish.yaw);
	*x = (float)(0.5f + across / (2.f * half));
	*y = (float)(0.5f - ahead / (2.f * half));
	return TRUE;
}

static boolean forge_skirmish_from_minimap(
	float x,
	float y,
	real_point3d *point)
{
	real_point2d center;
	real half, across, ahead;

	if (!forge_skirmish_minimap_frame(&center, &half))
		return FALSE;
	across = ((real)x - 0.5f) * 2.f * half;
	ahead = (0.5f - (real)y) * 2.f * half;
	point->x = center.x + across * sine(forge_skirmish.yaw) + ahead * cosine(forge_skirmish.yaw);
	point->y = center.y - across * cosine(forge_skirmish.yaw) + ahead * sine(forge_skirmish.yaw);
	point->z = forge_skirmish.focus.z;
	return TRUE;
}

/* the ground at a point of the minimap or the map overlay (the menus'
units): the squads' map's height there, else the ground under it; FALSE when
off them */
static boolean forge_skirmish_map_point(
	short x,
	short y,
	real_point3d *point)
{
	real left = forge_skirmish.map_overlay ? FORGE_SKIRMISH_OVERLAY_X : FORGE_SKIRMISH_MINIMAP_X;
	real top = forge_skirmish.map_overlay ? FORGE_SKIRMISH_OVERLAY_Y : FORGE_SKIRMISH_MINIMAP_Y;
	real size = forge_skirmish.map_overlay ? FORGE_SKIRMISH_OVERLAY_SIZE : FORGE_SKIRMISH_MINIMAP_SIZE;
	real_point3d ground;
	long cell;

	if (!forge_skirmish_from_minimap((float)(((real)x - left) / size), (float)(((real)y - top) / size), point))
		return FALSE;
	cell = forge_skirmish_grid.built ? forge_skirmish_grid_cell(point) : NONE;
	if (cell != NONE && forge_skirmish_grid.heights[cell] != SKIRMISH_GRID_NONE)
		point->z = forge_skirmish_grid.heights[cell];
	else if (forge_skirmish_ground(point->x, point->y, point->z + 60.f, &ground))
		*point = ground;
	return TRUE;
}

/* what is on the HUD at a point of the screen: its kind, and which (a card's
squad, a button) */
static short forge_skirmish_hud_at(
	short x,
	short y,
	short *which)
{
	short index, card = 0, own = 0;
	float step, height;

	*which = NONE;
	for (index = 0; index < forge_skirmish.squad_count; index++)
		own += forge_skirmish.squads[index].side == _skirmish_side_player;
	forge_skirmish_cards_fit(own, FORGE_SKIRMISH_CARD_Y, FORGE_SKIRMISH_MINIMAP_Y - 6.0f, &step, &height);
	for (index = 0; index < forge_skirmish.squad_count; index++)
	{
		real top = FORGE_SKIRMISH_CARD_Y + step * (real)card;

		if (forge_skirmish.squads[index].side != _skirmish_side_player)
			continue;
		if (x >= FORGE_SKIRMISH_CARD_X && x < FORGE_SKIRMISH_CARD_X + FORGE_SKIRMISH_CARD_WIDTH && y >= top &&
			y < top + height)
		{
			*which = index;
			return _skirmish_hud_card;
		}
		card++;
	}
	if (forge_skirmish.map_overlay && x >= FORGE_SKIRMISH_OVERLAY_X && x < FORGE_SKIRMISH_OVERLAY_X + FORGE_SKIRMISH_OVERLAY_SIZE &&
		y >= FORGE_SKIRMISH_OVERLAY_Y && y < FORGE_SKIRMISH_OVERLAY_Y + FORGE_SKIRMISH_OVERLAY_SIZE)
	{
		return _skirmish_hud_overlay;
	}
	if (!forge_skirmish.map_overlay && x >= FORGE_SKIRMISH_MINIMAP_X && x < FORGE_SKIRMISH_MINIMAP_X + FORGE_SKIRMISH_MINIMAP_SIZE &&
		y >= FORGE_SKIRMISH_MINIMAP_Y && y < FORGE_SKIRMISH_MINIMAP_Y + FORGE_SKIRMISH_MINIMAP_SIZE)
	{
		return _skirmish_hud_minimap;
	}
	for (index = 0; index < NUMBER_OF_FORGE_SKIRMISH_BUTTONS; index++)
	{
		real left = FORGE_SKIRMISH_BUTTON_X + FORGE_SKIRMISH_BUTTON_STEP * (real)index;

		if (x >= left && x < left + FORGE_SKIRMISH_BUTTON_WIDTH && y >= FORGE_SKIRMISH_BUTTON_Y &&
			y < FORGE_SKIRMISH_BUTTON_Y + FORGE_SKIRMISH_BUTTON_HEIGHT)
		{
			*which = index;
			return _skirmish_hud_button;
		}
	}
	return _skirmish_hud_none;
}

/* the squads an order goes to: those selected, else every one of the
player's */
static short forge_skirmish_order_selected(
	short order,
	real_point3d const *point)
{
	short index, count = 0, selected = forge_skirmish_selected_count();

	for (index = 0; index < forge_skirmish.squad_count; index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[index];

		if (squad->side != _skirmish_side_player || (selected && !squad->selected) || !forge_skirmish_squad_alive(squad))
			continue;
		forge_skirmish_order(index, order, point);
		count++;
	}
	return count;
}

/* (asked by a click on the HUD) a card selects its squad (the camera goes to
it on a second click), the minimap moves the camera, a button gives its
order or sets the right click's */
static void forge_skirmish_hud_click(
	short x,
	short y)
{
	short which;
	short kind = forge_skirmish_hud_at(x, y, &which);

	switch (kind)
	{
	case _skirmish_hud_card:
	{
		real_point3d center;

		if (forge_skirmish.squads[which].selected && forge_skirmish_selected_count() == 1 &&
			forge_skirmish_squad_center(&forge_skirmish.squads[which], &center))
		{
			forge_skirmish.focus.x = center.x;
			forge_skirmish.focus.y = center.y;
		}
		forge_skirmish_select_squad(which, FALSE);
		break;
	}
	case _skirmish_hud_minimap:
	case _skirmish_hud_overlay:
	{
		real_point3d point;

		/* (the camera over it; the overlay's closes, the view there) */
		if (forge_skirmish_map_point(x, y, &point))
		{
			forge_skirmish.focus.x = point.x;
			forge_skirmish.focus.y = point.y;
		}
		if (kind == _skirmish_hud_overlay)
			forge_skirmish.map_overlay = FALSE;
		break;
	}
	case _skirmish_hud_button:
		switch (which)
		{
		case FORGE_SKIRMISH_BUTTON_ATTACK:
		case FORGE_SKIRMISH_BUTTON_MOVE:
			forge_skirmish.right_order = which;
			forge_skirmish_notice("Right click: %s", which == FORGE_SKIRMISH_BUTTON_MOVE ? "move" : "attack");
			break;
		case FORGE_SKIRMISH_BUTTON_HOLD:
			{
			short count = forge_skirmish_order_selected(_skirmish_order_hold, NULL);

			forge_skirmish_notice("%d squad%s: hold", (int)count, count == 1 ? "" : "s");
		}
			break;
		case FORGE_SKIRMISH_BUTTON_FOLLOW:
			{
			short count = forge_skirmish_order_selected(_skirmish_order_follow, NULL);

			forge_skirmish_notice("%d squad%s: follow the Spartan", (int)count, count == 1 ? "" : "s");
		}
			break;
		case FORGE_SKIRMISH_BUTTON_POSSESS:
			forge_skirmish.possess_pending = TRUE;
			break;
		case FORGE_SKIRMISH_BUTTON_MAP:
			forge_skirmish.map_overlay = !forge_skirmish.map_overlay;
			break;
		}
		break;
	}
}

/* (first person) the quick order: the squads selected (else all) sent to
ATTACK where the crosshair is; pressed twice quickly, they FOLLOW the
Spartan */
static void forge_skirmish_quick_order(
	void)
{
	long now = game_time_get();
	real_point3d position, point;
	real_vector3d forward;
	struct collision_result collision;

	if (now - forge_skirmish.quick_tick < TICKS_PER_SECOND / 2)
	{
		forge_skirmish.quick_tick = 0;
		{
			short count = forge_skirmish_order_selected(_skirmish_order_follow, NULL);

			forge_skirmish_notice("%d squad%s: follow me", (int)count, count == 1 ? "" : "s");
		}
		return;
	}
	forge_skirmish.quick_tick = now;
	if (!forge_camera_get(&position, &forward))
		return;
	scale_vector3d(&forward, 300.f, &forward);
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &position,
		&forward, NONE, &collision))
	{
		forge_skirmish_notice("No ground there");
		return;
	}
	point = collision.point;
	{
		short count = forge_skirmish_order_selected(_skirmish_order_attack, &point);

		forge_skirmish_notice("%d squad%s: attack there", (int)count, count == 1 ? "" : "s");
	}
}

/* ---------- forge.c's */

/* (forge_update, a layout played) the Skirmish game's update before the tick */
static void forge_skirmish_update(
	void)
{
	struct forge_pad pad;
	boolean toggle_pressed;
	long now;

	if (!forge_skirmish.active)
		return;
	now = game_time_get();
	/* (the armies placed once the campaign's characters are in) */
	if (!forge_skirmish.placed)
	{
		if (now - forge_skirmish.place_tried_tick < TICKS_PER_SECOND / 2 || !game_in_progress() ||
			forge_skirmish_player_unit() == NONE)
		{
			return;
		}
		/* (the map's picture from above first, if it has none: an empty map's,
		forge_topdown.inc) */
		if (!forge_topdown_waited())
		{
			return;
		}
		forge_skirmish.place_tried_tick = now;
		forge_palette_ready();
		if (!forge_globals.palette_counts[_forge_category_ai])
			return;
		forge_skirmish.placed = TRUE;
		forge_skirmish.start_tick = now;
		forge_skirmish.result = 0;
		forge_skirmish.wave_tick = now + SKIRMISH_WAVE_SECONDS * TICKS_PER_SECOND;
		forge_skirmish.tickets[0] = forge_skirmish.tickets[1] =
			skirmish_tickets[PIN(forge_skirmish.setup.reinforcements, 0, FORGE_SKIRMISH_REINFORCEMENT_CHOICES - 1)];
		/* (the layout's objects first: the squads' map closes their cells) */
		forge_skirmish_objects_place();
		forge_skirmish_grid_build();
		forge_skirmish.enemy_think_tick = 0;
		forge_skirmish.point_count = 0;
		if (!forge_skirmish_place_armies())
		{
			forge_skirmish_notice("Skirmish: no armies could be placed here");
		}
		else
		{
			/* (the Spartan with his army, behind its first squad) */
			long unit_index = forge_skirmish_player_unit();
			struct skirmish_squad const *first = &forge_skirmish.squads[0];
			real_point3d const *enemy = &forge_skirmish.bases[_skirmish_side_enemy];
			real_point3d at = first->order_point, ground;
			real_vector3d toward;

			toward.i = enemy->x - at.x;
			toward.j = enemy->y - at.y;
			toward.k = 0.f;
			if (unit_index != NONE && normalize3d(&toward) > 0.f && first->side == _skirmish_side_player)
			{
				at.x -= toward.i * 3.f;
				at.y -= toward.j * 3.f;
				if (forge_skirmish_ground(at.x, at.y, first->order_point.z - 10.f, &ground) &&
					(real)fabs(ground.z - first->order_point.z) < 1.5f)
				{
					at = ground;
				}
				else
				{
					at = first->order_point;
				}
				at.z += 0.6f;
				object_set_position(unit_index, &at, &toward, NULL);
				platform_log("skirmish: the Spartan with his army at %.1f %.1f %.1f", at.x, at.y, at.z);
			}
			forge_skirmish_points_place();
			/* (the layout played kept beside the map's picture: the lobby's
			preview, forge_topdown.inc) */
			forge_topdown_layout_keep();
			forge_skirmish.point_tick = now;
			forge_skirmish.income_tick = now + SKIRMISH_INCOME_SECONDS * TICKS_PER_SECOND;
			forge_skirmish_notice("Skirmish: %d squads a side. M: commander view", (int)forge_skirmish.setup.squads);
		}
	}
	/* (a body possessed: given back as it dies, or another took the player) */
	if (forge_skirmish.possessing)
	{
		struct forge_placed const *placed = forge_skirmish_placed_of_id(forge_skirmish.possessed_id);
		long player_unit = forge_skirmish_player_unit();

		if (forge_skirmish_member_unit(forge_skirmish.possessed_id) == NONE)
			forge_skirmish_release("Your body fell: back to the Spartan");
		else if (!placed || (player_unit != NONE && player_unit != placed->object_index))
			forge_skirmish_release("Back to the Spartan");
	}
	/* (the view: the monitor's key flips it; leaving a body possessed for
	the commander view gives it back) */
	forge_pad_get(&pad, FALSE);
	toggle_pressed = pad.toggle && !forge_skirmish.toggle_was_down;
	forge_skirmish.toggle_was_down = pad.toggle;
	if ((toggle_pressed && !forge_skirmish.commander) || forge_skirmish.view_toggle_pending)
	{
		real_point3d body;
		boolean was_possessing = forge_skirmish.possessing && !forge_skirmish.commander;

		forge_skirmish.view_toggle_pending = FALSE;
		if (was_possessing)
		{
			long body_unit = forge_skirmish_member_unit(forge_skirmish.possessed_id);

			if (body_unit != NONE)
				object_get_origin(body_unit, &body);
			else
				was_possessing = FALSE;
			forge_skirmish_release("The commander view: the character's AI has it back");
		}
		forge_skirmish_view_set(!forge_skirmish.commander);
		/* (over the body left) */
		if (was_possessing && forge_skirmish.commander)
			forge_skirmish.focus = body;
	}
	if (forge_skirmish.commander)
	{
		/* (the Guide opened over it took its screen: back when it closes) */
		if (!forge_menu_active())
			forge_menu_command_open();
		if (forge_skirmish.select_pending)
		{
			forge_skirmish.select_pending = FALSE;
			forge_skirmish_select_box(forge_skirmish.select_x0, forge_skirmish.select_y0, forge_skirmish.select_x1,
				forge_skirmish.select_y1, forge_skirmish.select_add);
		}
		if (forge_skirmish.order_pending)
		{
			forge_skirmish.order_pending = FALSE;
			forge_skirmish_order_at(forge_skirmish.order_x, forge_skirmish.order_y);
		}
		if (forge_skirmish.hud_pending)
		{
			forge_skirmish.hud_pending = FALSE;
			forge_skirmish_hud_click(forge_skirmish.hud_x, forge_skirmish.hud_y);
		}
		if (forge_skirmish.possess_pending)
		{
			short squad_index;
			long target = forge_skirmish_possess_target(&squad_index);

			forge_skirmish.possess_pending = FALSE;
			forge_skirmish_possess(target, squad_index);
		}
		forge_skirmish.quick_was_down = TRUE;
	}
	else
	{
		/* (the quick order's key: the keyboard's controls.forge_nudge, or the
		d-pad's left) */
		boolean quick_down = (halo_forge_keys() & (1UL << HALO_FORGE_KEY_NUDGE)) != 0 ||
			pad.down[_gamepad_binary_button_dpad_left];

		if (quick_down && !forge_skirmish.quick_was_down && !game_time_get_paused())
			forge_skirmish_quick_order();
		forge_skirmish.quick_was_down = quick_down;
	}
	if (!game_time_get_paused() && !forge_skirmish.result)
	{
		/* (the tests' reach: the commander quiet while it runs) */
		if (forge_skirmish.reach_active)
			forge_skirmish_reach_update();
		else
			forge_skirmish_enemy_think();
		if (now >= forge_skirmish.wave_tick)
		{
			forge_skirmish.wave_tick = now + SKIRMISH_WAVE_SECONDS * TICKS_PER_SECOND;
			forge_skirmish_wave();
		}
		forge_skirmish_points_update();
		forge_skirmish_voice_selection();
		if (!skirmish_reach_alone)
			forge_skirmish_result_update();
	}
	/* (the tests' commands, each in its time) */
	while (forge_skirmish.after_next < forge_skirmish.after_count &&
		now - forge_skirmish.start_tick >= forge_skirmish.after[forge_skirmish.after_next].tick)
	{
		char const *text = forge_skirmish.after[forge_skirmish.after_next++].text;

		platform_log("skirmish: after %.1f s: %s", (real)(now - forge_skirmish.start_tick) / (real)TICKS_PER_SECOND, text);
		hs_compile_and_evaluate(text);
	}
}

/* (the director, a frame) the commander's camera: TRUE while it is up */
static boolean forge_skirmish_camera_input(
	short local_player_index,
	real seconds,
	struct forge_camera_input *input)
{
	real_point3d position;
	real yaw, pitch;
	real_vector3d delta;

	if (!forge_skirmish.active || !forge_skirmish.commander || local_player_index != forge_globals.local_player_index)
		return FALSE;
	csmemset(input, 0, sizeof(*input));
	forge_skirmish_camera_move(seconds);
	forge_skirmish_camera_goal(&position, &yaw, &pitch);
	/* (the flying camera turns first, then moves along its new yaw:
	flying_camera_update) */
	input->facing_delta.yaw = yaw - forge_skirmish.camera_yaw;
	input->facing_delta.pitch = pitch - forge_skirmish.camera_pitch;
	delta.i = position.x - forge_skirmish.camera_position.x;
	delta.j = position.y - forge_skirmish.camera_position.y;
	delta.k = position.z - forge_skirmish.camera_position.z;
	input->translation.i = cosine(yaw) * delta.i + sine(yaw) * delta.j;
	input->translation.j = -sine(yaw) * delta.i + cosine(yaw) * delta.j;
	input->translation.k = delta.k;
	forge_skirmish.camera_position = position;
	forge_skirmish.camera_yaw = yaw;
	forge_skirmish.camera_pitch = pitch;
	return TRUE;
}

/* a control point's ring on the ground round it: radius wide, each of its
SKIRMISH_POINT_RING_SIDES ends at the ground's height there (ring_z) */
static void forge_skirmish_point_ring(
	struct forge_marker_vertex *vertices,
	long *count,
	real_point3d const *center,
	real radius,
	real const *ring_z,
	unsigned long color)
{
	short side;

	for (side = 0; side < SKIRMISH_POINT_RING_SIDES; side++)
	{
		short next = (short)((side + 1) % SKIRMISH_POINT_RING_SIDES);
		real angle0 = (real)side * (real)(2.0 * 3.14159265358979) / (real)SKIRMISH_POINT_RING_SIDES;
		real angle1 = (real)next * (real)(2.0 * 3.14159265358979) / (real)SKIRMISH_POINT_RING_SIDES;
		real inner = radius - 0.4f;
		real_point3d in0, in1, out0, out1;

		in0.x = center->x + cosine(angle0) * inner;
		in0.y = center->y + sine(angle0) * inner;
		in1.x = center->x + cosine(angle1) * inner;
		in1.y = center->y + sine(angle1) * inner;
		out0.x = center->x + cosine(angle0) * radius;
		out0.y = center->y + sine(angle0) * radius;
		out1.x = center->x + cosine(angle1) * radius;
		out1.y = center->y + sine(angle1) * radius;
		in0.z = out0.z = ring_z[side] + 0.3f;
		in1.z = out1.z = ring_z[next] + 0.3f;
		forge_marker_triangle(vertices, count, &in0, &out0, &out1, color);
		forge_marker_triangle(vertices, count, &in0, &out1, &in1, color);
	}
}

/* the ground's heights round a point (its ring's), radius out: within
SKIRMISH_POINT_REACH of its middle's, else its middle's */
static void forge_skirmish_point_ring_heights(
	real_point3d const *position,
	real radius,
	real *ring_z)
{
	short side;

	for (side = 0; side < SKIRMISH_POINT_RING_SIDES; side++)
	{
		real angle = (real)side * (real)(2.0 * 3.14159265358979) / (real)SKIRMISH_POINT_RING_SIDES;
		real_point3d ground;

		ring_z[side] = position->z;
		if (forge_skirmish_ground(position->x + cosine(angle) * radius, position->y + sine(angle) * radius, position->z + 3.f,
			&ground) && (real)fabs(ground.z - position->z) < SKIRMISH_POINT_REACH)
		{
			ring_z[side] = ground.z;
		}
	}
}

static void forge_skirmish_layout_render(void);

/* the triangles of rings drawn, blended, over the world */
static void forge_skirmish_draw_vertices(
	struct forge_marker_vertex const *vertices,
	long count)
{
	long buffer;
	void *locked;

	if (count < 3 || (buffer = rasterizer_dynamic_vertices_new(_rasterizer_vertex_type_debug, count)) == NONE)
		return;
	rasterizer_globals.current_lock_operation = _rasterizer_lock_debug;
	locked = rasterizer_dynamic_vertices_lock(buffer);
	if (locked)
	{
		csmemcpy(locked, vertices, (size_t)count * sizeof(vertices[0]));
		rasterizer_dynamic_vertices_unlock(buffer);
		rasterizer_debug_drawing_begin(FALSE);
		rasterizer_draw_dynamic_vertices(0, count / 3, buffer, 3);
		rasterizer_debug_drawing_end();
	}
	rasterizer_globals.current_lock_operation = _rasterizer_lock_none;
	rasterizer_dynamic_vertices_delete(buffer);
}

/* (render.c's hook) the frame's camera kept, and the units' rings: the
player's blue (green when selected), the enemy's red; the selected squads'
points */
static void forge_skirmish_render_world(
	void)
{
	static struct forge_marker_vertex vertices[FORGE_MARKER_TRIANGLES * 3];
	short squad_index;

	/* (the monitor of a Forge game: the Skirmish layout's control points'
	rings) */
	if (forge_markers_shown())
	{
		forge_skirmish_layout_render();
		return;
	}
	if (!forge_skirmish.active || !forge_skirmish.placed)
		return;
	forge_skirmish.view_camera = render.camera;
	forge_skirmish.view_frustum = render.frustum;
	forge_skirmish.view_valid = render.frustum.projection_valid;
	forge_skirmish.shown_count = 0;
	/* (the control points, in both views: a wide ring each, the holder's
	color; a faint disc inside, filled as far as the hold has come) */
	for (squad_index = 0; squad_index < forge_skirmish.point_count; squad_index++)
	{
		struct skirmish_point const *point = &forge_skirmish.points[squad_index];
		struct forge_marker marker;
		real_point3d center = point->position;
		long count = 0;

		csmemset(&marker, 0, sizeof(marker));
		marker.red = marker.green = marker.blue = 0.9f;
		if (point->owner == _skirmish_side_player)
		{
			marker.red = 0.3f;
			marker.green = 0.65f;
			marker.blue = 1.f;
		}
		else if (point->owner == _skirmish_side_enemy)
		{
			marker.red = 1.f;
			marker.green = 0.25f;
			marker.blue = 0.2f;
		}
		/* (its edge on the ground round it) */
		forge_skirmish_point_ring(vertices, &count, &center, point->radius, point->ring_z, forge_marker_pixel(&marker, 1.f, 0.9f));
		/* (the hold: a disc at its middle, as wide as the hold has come) */
		center.z += 0.3f;
		forge_marker_ring(vertices, &count, &center, 0.f, point->radius * 0.5f * (real)fabs(point->control),
			forge_marker_pixel(&marker, 1.f, 0.3f));
		forge_skirmish_draw_vertices(vertices, count);
	}
	if (!forge_skirmish.commander)
		return;
	for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];
		struct forge_marker marker;
		long count = 0;
		short member;

		csmemset(&marker, 0, sizeof(marker));
		if (squad->side == _skirmish_side_enemy)
		{
			marker.red = 1.f;
			marker.green = 0.25f;
			marker.blue = 0.2f;
		}
		else if (squad->selected)
		{
			marker.red = 0.35f;
			marker.green = 1.f;
			marker.blue = 0.45f;
			marker.lit = TRUE;
		}
		else
		{
			marker.red = 0.3f;
			marker.green = 0.65f;
			marker.blue = 1.f;
		}
		for (member = 0; member < squad->member_count; member++)
		{
			long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);
			real_point3d origin, center;

			if (unit_index == NONE)
				continue;
			object_get_origin(unit_index, &origin);
			center = origin;
			center.z += 0.08f;
			forge_marker_ring(vertices, &count, &center, squad->selected ? 0.55f : 0.45f, squad->selected ? 0.75f : 0.6f,
				forge_marker_pixel(&marker, 1.f, 0.85f));
			if (forge_skirmish.shown_count < SKIRMISH_MAXIMUM_SHOWN)
			{
				struct skirmish_shown *shown = &forge_skirmish.shown[forge_skirmish.shown_count];
				real_point3d middle = origin;

				middle.z += 0.5f;
				if (forge_skirmish_world_to_menu(&middle, &shown->x, &shown->y))
				{
					shown->object_index = unit_index;
					shown->squad_index = squad_index;
					forge_skirmish.shown_count++;
				}
			}
		}
		/* (a selected squad's order point: a wide ring) */
		if (squad->selected && squad->order != _skirmish_order_hold)
		{
			real_point3d point = squad->order_point;

			point.z += 0.1f;
			forge_marker_ring(vertices, &count, &point, 1.1f, 1.3f, forge_marker_pixel(&marker, 1.f, 0.6f));
		}
		forge_skirmish_draw_vertices(vertices, count);
	}
}

/* ---- the Skirmish layout tools: Forge's SKIRMISH LAYOUT category (a Forge
game of the map, the monitor): CONTROL POINT, ARMY BASE, RALLY POINT and
BLOCKER markers, placed, carried, turned, deleted and changed (PROPERTIES)
as any marker; saved in the map's own Skirmish layout file (the LAYOUTS
tab's SAVE SKIRMISH LAYOUT, and with every layout SAVE), not in a layout;
read back as a Forge game or a Skirmish game of the map loads.

The file, <save root>/forge/<map>/skirmish.txt, text, a marker a line
(world units, degrees):
	skirmish_layout 1
	map bloodgulch
	point A <x> <y> <z> <radius>
	base player|enemy <x> <y> <z> <yaw>
	rally player|enemy <x> <y> <z> <yaw>
	blocker <x> <y> <z> <yaw> <half width> <half length> <height>
	object <x> <y> <z> <yaw> <pitch> <roll> <tag group> <tag path>
	bounds <x0> <y0> <x1> <y1> [<floor> [<step> [<under>]]]
(bounds: the part of the level the squads' map covers, the ground under
floor not walked, the step up or down a cell's side walked, and - under 1 -
the ground under what stands over it walked too: forge_skirmish_bounds;
hand-edited, kept by a save. object: an object of the Forge palette - cover
and scenery -, placed as the map loads; in a Forge game started with no
layout of its own they are the session's objects, moved, deleted and added
to as any, and the save writes every object of the session - anything but
a character - back.)
A Skirmish game of the map takes its points (by letter, with their radii),
its bases (else the map's CTF flags, then its team spawns), its rally points
(reinforcements come there, else at their squads' homes) and its blockers
(closed on the squads' map; units put back out of them) first; a map without
points in it has the search's. A map with no file saved has its built-in
layout (skirmish_builtin_layouts), read the same way.

While the monitor holds (or aims at) a control point, the readout says how
far each army walks to it from its home (the squads' map, blockers and
all), whether it is balanced (as far from both, or mirrored by another
point within SKIRMISH_LAYOUT_BALANCE), and why its spot doesn't fit (not
reached, not open and flat, too near a base) */

#define SKIRMISH_LAYOUT_FILE "skirmish.txt"
#define SKIRMISH_LAYOUT_VERSION 1
/* a point is balanced when it is this near (world units of walk) as far
from both homes, or mirrors another so */
#define SKIRMISH_LAYOUT_BALANCE 2.f
/* the most lines a layout file is read for */
#define SKIRMISH_LAYOUT_MOST_LINES 256

static char const *const skirmish_layout_side_words[NUMBER_OF_SKIRMISH_SIDES] = { "player", "enemy" };

/* the maps' built-in Skirmish layouts, read as a saved one is when the map
has none saved (forge_skirmish_layout_load): what lets a campaign mission,
which has no teams' flags or spawn points, be played (its two bases), and
the points and blockers made for it. The owner refines one in Forge and
saves it; the saved file is then the map's */
static struct
{
	char const *map;
	char const *text;
} const skirmish_builtin_layouts[] =
{
	SKIRMISH_BUILTIN_LAYOUTS
};

/* a map's built-in layout's text, NULL for none */
static char const *forge_skirmish_layout_builtin(
	char const *map)
{
	short entry;

	for (entry = 0; entry < (short)NUMBEROF(skirmish_builtin_layouts); entry++)
	{
		if (!_stricmp(skirmish_builtin_layouts[entry].map, map))
			return skirmish_builtin_layouts[entry].text;
	}
	return NULL;
}

/* the session's map's short name (bloodgulch), "" for none */
static char const *forge_skirmish_layout_map(
	void)
{
	short map_index = forge_globals.game_active ? forge_map_of_level(forge_globals.game_map) : NONE;

	return map_index != NONE ? forge_map_short(map_index) : "";
}

static boolean forge_skirmish_layout_number_ok(
	float value)
{
	return value == value && value > -FORGE_FILE_MAXIMUM_COORDINATE && value < FORGE_FILE_MAXIMUM_COORDINATE;
}

/* the session's Skirmish layout markers taken away (the file is kept) */
static void forge_skirmish_layout_clear(
	void)
{
	short index;

	for (index = (short)(forge_globals.spawn_count - 1); index >= 0; index--)
	{
		if (forge_spawn_is_skirmish(&forge_globals.spawns[index]))
			forge_spawn_remove(&forge_globals.spawns[index]);
	}
	csmemset(&forge_skirmish_bounds, 0, sizeof(forge_skirmish_bounds));
	forge_skirmish_objects.count = 0;
	forge_skirmish_objects.pending = FALSE;
	forge_skirmish_editor.ready = FALSE;
}

/* a marker of the layout added where it stands (z on the ground under it
when ground), facing yaw degrees; NULL when there is no room */
static struct forge_spawn *forge_skirmish_layout_add(
	short kind,
	short channel,
	real x,
	real y,
	real z,
	real yaw_degrees,
	boolean ground)
{
	struct forge_transform home;

	home.position.x = x;
	home.position.y = y;
	home.position.z = z;
	if (ground)
	{
		struct structure_bsp *bsp = global_structure_bsp_get();
		real_point3d under;
		real above;

		/* (the first ground looking down from z, 80 units at a time, to the
		level's bottom) */
		for (above = z; bsp && above > bsp->world_bounds.z0 - 80.f; above -= 70.f)
		{
			if (forge_skirmish_ground(x, y, above, &under))
			{
				home.position = under;
				break;
			}
		}
		home.position.z += FORGE_MARKER_CLEARANCE;
	}
	home.forward.i = cosine(DEGREES_TO_RADIANS(yaw_degrees));
	home.forward.j = sine(DEGREES_TO_RADIANS(yaw_degrees));
	home.forward.k = 0.f;
	home.up = *global_up3d;
	return forge_spawn_add(0, kind, NONE, 0, channel, &home);
}

/* the map's Skirmish layout file read into the session's markers (those of
it there taken away first); how many were read (NONE: no file) */
static short forge_skirmish_layout_load(
	void)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];
	char const *map = forge_skirmish_layout_map();
	char const *next = text;
	char line[256];
	short read = 0, refused = 0, lines = 0;

	char const *source = SKIRMISH_LAYOUT_FILE;

	forge_skirmish_layout_clear();
	if (!map[0])
		return NONE;
	if (forge_store_text_read(map, SKIRMISH_LAYOUT_FILE, text, sizeof(text)) < 0)
	{
		/* (none saved: the map's built-in one, if it has one) */
		char const *builtin = forge_skirmish_layout_builtin(map);

		if (!builtin)
			return NONE;
		snprintf(text, sizeof(text), "%s", builtin);
		source = "built-in layout";
	}
	while (lines++ < SKIRMISH_LAYOUT_MOST_LINES && *next)
	{
		char word[24], which[24];
		float x, y, z, a, b, c, d;
		struct forge_spawn *spawn = NULL;
		short side;

		/* (the next line, cut to its room) */
		{
			char const *end = strchr(next, '\n');
			size_t length = end ? (size_t)(end - next) : strlen(next);

			snprintf(line, sizeof(line), "%.*s", (int)MIN(length, sizeof(line) - 1), next);
			next = end ? end + 1 : next + length;
		}
		if (sscanf(line, "%23s", word) != 1 || word[0] == '#')
			continue;
		if (!strcmp(word, "skirmish_layout"))
		{
			int version = 0;

			if (sscanf(line, "%*s %d", &version) != 1 || version < 1 || version > SKIRMISH_LAYOUT_VERSION)
			{
				platform_log("skirmish layout: %s/%s is version %d, this build reads %d: not read", map, SKIRMISH_LAYOUT_FILE,
					version, SKIRMISH_LAYOUT_VERSION);
				break;
			}
			continue;
		}
		if (!strcmp(word, "map"))
			continue;
		if (!strcmp(word, "object"))
		{
			/* (object x y z yaw pitch roll group path: the tag's path to the
			line's end, it may have spaces) */
			char group[8];
			int used = 0;

			group[0] = 0;
			if (sscanf(line, "%*s %f %f %f %f %f %f %7s %n", &x, &y, &z, &a, &b, &c, group, &used) == 7 && used > 0 &&
				strlen(group) == 4 && line[used] && strlen(line + used) < SKIRMISH_LAYOUT_PATH_SIZE &&
				forge_skirmish_objects.count < SKIRMISH_LAYOUT_OBJECTS && forge_skirmish_layout_number_ok(x) &&
				forge_skirmish_layout_number_ok(y) && forge_skirmish_layout_number_ok(z) && forge_skirmish_layout_number_ok(a) &&
				forge_skirmish_layout_number_ok(b) && forge_skirmish_layout_number_ok(c))
			{
				struct skirmish_layout_object *object = &forge_skirmish_objects.objects[forge_skirmish_objects.count++];
				size_t length;

				object->group_tag = ((unsigned long)(byte)group[0] << 24) | ((unsigned long)(byte)group[1] << 16) |
					((unsigned long)(byte)group[2] << 8) | (unsigned long)(byte)group[3];
				snprintf(object->path, sizeof(object->path), "%s", line + used);
				for (length = strlen(object->path); length && (object->path[length - 1] == ' ' || object->path[length - 1] == '\r'); length--)
					object->path[length - 1] = 0;
				object->position.x = x;
				object->position.y = y;
				object->position.z = z;
				object->angles[0] = DEGREES_TO_RADIANS(a);
				object->angles[1] = DEGREES_TO_RADIANS(b);
				object->angles[2] = DEGREES_TO_RADIANS(c);
				read++;
			}
			else
			{
				refused++;
				platform_log("skirmish layout: line %d not read: %s", lines, line);
			}
			continue;
		}
		if (!strcmp(word, "bsp"))
		{
			int bsp = -1;

			if (sscanf(line, "%*s %d", &bsp) == 1 && bsp >= 0 && bsp < MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO)
			{
				forge_skirmish_bounds.bsp_plus_one = (short)(bsp + 1);
				read++;
			}
			else
			{
				refused++;
				platform_log("skirmish layout: line %d not read: %s", lines, line);
			}
			continue;
		}
		if (!strcmp(word, "bounds"))
		{
			float floor = -(float)FORGE_FILE_MAXIMUM_COORDINATE, step = 0.f, under = 0.f;
			int words = sscanf(line, "%*s %f %f %f %f %f %f %f", &x, &y, &z, &a, &floor, &step, &under);

			if (words >= 4 && forge_skirmish_layout_number_ok(x) && forge_skirmish_layout_number_ok(y) &&
				forge_skirmish_layout_number_ok(z) && forge_skirmish_layout_number_ok(a) && z > x && a > y)
			{
				forge_skirmish_bounds.set = TRUE;
				forge_skirmish_bounds.x0 = x;
				forge_skirmish_bounds.y0 = y;
				forge_skirmish_bounds.x1 = z;
				forge_skirmish_bounds.y1 = a;
				forge_skirmish_bounds.floor = words >= 5 ? floor : -(real)FORGE_FILE_MAXIMUM_COORDINATE;
				forge_skirmish_bounds.step = words >= 6 ? PIN(step, 0.3f, 1.4f) : 0.f;
				forge_skirmish_bounds.under = words >= 7 && under >= 0.5f;
				read++;
			}
			else
			{
				refused++;
				platform_log("skirmish layout: line %d not read: %s", lines, line);
			}
			continue;
		}
		if (!strcmp(word, "point") && sscanf(line, "%*s %23s %f %f %f %f", which, &x, &y, &z, &a) == 5 &&
			which[0] >= 'A' && which[0] < 'A' + FORGE_SKIRMISH_MAXIMUM_POINTS && !which[1] &&
			forge_skirmish_layout_number_ok(x) && forge_skirmish_layout_number_ok(y) && forge_skirmish_layout_number_ok(z) &&
			a > 0.f && a < 100.f)
		{
			spawn = forge_skirmish_layout_add(_forge_spawn_skirmish_point, (short)(which[0] - 'A'), x, y, z, 0.f, FALSE);
			if (spawn)
			{
				/* (the radius's nearest choice) */
				short choice;

				spawn->option = 0;
				for (choice = 1; choice < SKIRMISH_LAYOUT_RADII; choice++)
				{
					if ((real)fabs(skirmish_layout_radii[choice] - a) < (real)fabs(skirmish_layout_radii[spawn->option] - a))
						spawn->option = choice;
				}
			}
		}
		else if ((!strcmp(word, "base") || !strcmp(word, "rally")) &&
			sscanf(line, "%*s %23s %f %f %f %f", which, &x, &y, &z, &a) == 5 &&
			forge_skirmish_layout_number_ok(x) && forge_skirmish_layout_number_ok(y) && forge_skirmish_layout_number_ok(z) &&
			forge_skirmish_layout_number_ok(a))
		{
			for (side = 0; side < NUMBER_OF_SKIRMISH_SIDES && strcmp(which, skirmish_layout_side_words[side]); side++)
				;
			if (side < NUMBER_OF_SKIRMISH_SIDES && !forge_skirmish_layout_side(!strcmp(word, "base") ?
				_forge_spawn_skirmish_base : _forge_spawn_skirmish_rally, side))
			{
				spawn = forge_skirmish_layout_add(!strcmp(word, "base") ? _forge_spawn_skirmish_base : _forge_spawn_skirmish_rally,
					side, x, y, z, a, FALSE);
			}
		}
		else if (!strcmp(word, "blocker") && sscanf(line, "%*s %f %f %f %f %f %f %f", &x, &y, &z, &a, &b, &c, &d) == 7 &&
			forge_skirmish_layout_number_ok(x) && forge_skirmish_layout_number_ok(y) && forge_skirmish_layout_number_ok(z) &&
			forge_skirmish_layout_number_ok(a) && b > 0.f && b <= 64.f && c > 0.f && c <= 64.f && d > 0.f && d <= 64.f)
		{
			spawn = forge_skirmish_layout_add(_forge_spawn_skirmish_blocker, 0, x, y, z, a, FALSE);
			if (spawn)
			{
				spawn->volume_size[0] = (unsigned char)PIN((long)(b / FORGE_FILE_VOLUME_SIZE_UNIT + 0.5f), 1, 255);
				spawn->volume_size[1] = (unsigned char)PIN((long)(c / FORGE_FILE_VOLUME_SIZE_UNIT + 0.5f), 1, 255);
				spawn->volume_size[2] = (unsigned char)PIN((long)(d / FORGE_FILE_VOLUME_SIZE_UNIT + 0.5f), 1, 255);
			}
		}
		if (spawn)
		{
			read++;
		}
		else
		{
			refused++;
			platform_log("skirmish layout: line %d not read: %s", lines, line);
		}
	}
	platform_log("skirmish layout: %s/%s read: %d control points, %d bases, %d rally points, %d blockers, %d objects (%d lines not read)", map, source,
		forge_skirmish_layout_count(_forge_spawn_skirmish_point), forge_skirmish_layout_count(_forge_spawn_skirmish_base),
		forge_skirmish_layout_count(_forge_spawn_skirmish_rally), forge_skirmish_layout_count(_forge_spawn_skirmish_blocker),
		(int)forge_skirmish_objects.count, refused);
	forge_skirmish_objects.pending = forge_skirmish_objects.count > 0;
	return read;
}

/* the layout's objects (its file's "object" lines) placed, once the map's
tags are all in: each of the palette's tag of its path, where the line says
(a Skirmish game as its armies are placed; a Forge game as its session
starts: forge_skirmish_objects_session). How many */
static short forge_skirmish_objects_place(
	void)
{
	short index, placed = 0, missing = 0, refused = 0;

	if (!forge_skirmish_objects.pending)
		return 0;
	forge_skirmish_objects.pending = FALSE;
	forge_palette_ready();
	for (index = 0; index < forge_skirmish_objects.count; index++)
	{
		struct skirmish_layout_object const *object = &forge_skirmish_objects.objects[index];
		real_vector3d forward, up;
		long tag_index = NONE;
		short entry, refusal;

		for (entry = 0; entry < forge_globals.palette_count && tag_index == NONE; entry++)
		{
			char const *name = tag_get_name(forge_globals.palette[entry].tag_index);

			if ((unsigned long)tag_get_group_tag(forge_globals.palette[entry].tag_index) == object->group_tag && name &&
				!_stricmp(name, object->path))
			{
				tag_index = forge_globals.palette[entry].tag_index;
			}
		}
		if (tag_index == NONE || tag_get_group_tag(tag_index) == ACTOR_VARIANT_DEFINITION_TAG)
		{
			if (!missing++)
				platform_log("skirmish layout: object %s is not in this map's palette (a campaign map missing?)", object->path);
			continue;
		}
		forge_facing_from_angles(object->angles, &forward, &up);
		if (forge_place(tag_index, &object->position, &forward, &up, TRUE, &refusal) == NONE)
			refused++;
		else
			placed++;
	}
	platform_log("skirmish layout: %d objects placed (%d not in the palette, %d refused)", (int)placed, (int)missing, (int)refused);
	return placed;
}

/* (forge.c, a Forge game's session started with no layout of its own) the
session's objects are the Skirmish layout's: placed from it now, written
back by its save */
static void forge_skirmish_objects_session(
	void)
{
	if (forge_globals.playing || forge_network_is_client())
		return;
	forge_skirmish_objects.session = TRUE;
	forge_skirmish_objects_place();
}

/* whether a placed entry is an object the Skirmish layout keeps (anything
but a character) */
static boolean forge_skirmish_objects_kept(
	struct forge_placed const *placed)
{
	unsigned long group_tag = placed->ai || placed->tag_index == NONE ? 0 : (unsigned long)tag_get_group_tag(placed->tag_index);

	return (group_tag == FORGE_SCENERY_DEFINITION_TAG || group_tag == MACHINE_DEFINITION_TAG || group_tag == CONTROL_DEFINITION_TAG ||
		group_tag == LIGHT_FIXTURE_DEFINITION_TAG || group_tag == VEHICLE_DEFINITION_TAG || group_tag == WEAPON_DEFINITION_TAG ||
		group_tag == EQUIPMENT_DEFINITION_TAG) && tag_get_name(placed->tag_index) && (placed->has_home || placed->object_index != NONE);
}

/* how many objects the layout's save would write */
static short forge_skirmish_objects_count(
	void)
{
	short index, count = 0;

	if (!forge_skirmish_objects.session)
		return forge_skirmish_objects.count;
	for (index = 0; index < forge_globals.placed_count && index < FORGE_MAXIMUM_OBJECTS; index++)
		count += forge_skirmish_objects_kept(&forge_globals.placed[index]) ? 1 : 0;
	return count;
}

/* the session's Skirmish layout markers written to the map's file (none:
the file deleted, the map's built-in points again); said on the HUD unless
quiet. TRUE when done */
static boolean forge_skirmish_layout_save(
	boolean quiet)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM];
	char const *map = forge_skirmish_layout_map();
	int used = 0;
	short index, letter;

#define SKIRMISH_TEXT(...) \
	do { if (used < (int)sizeof(text)) used += snprintf(text + used, sizeof(text) - (size_t)used, __VA_ARGS__); } while (0)
	if (!forge_globals.game_active || forge_globals.playing || !map[0])
	{
		if (!quiet)
			forge_menu_notice("%s", "The Skirmish layout can't be saved here.");
		return FALSE;
	}
	if (!forge_skirmish_layout_count(NONE))
	{
		forge_store_text_write(map, SKIRMISH_LAYOUT_FILE, NULL);
		platform_log("skirmish layout: none placed: %s/%s deleted (the map's built-in points again)", map, SKIRMISH_LAYOUT_FILE);
		if (!quiet)
			forge_menu_notice("%s", "Skirmish layout cleared: the map's own points again.");
		return TRUE;
	}
	SKIRMISH_TEXT("# Chupathingy Skirmish layout (Forge's SKIRMISH LAYOUT markers): world units, yaw in degrees\n");
	SKIRMISH_TEXT("skirmish_layout %d\nmap %s\n", SKIRMISH_LAYOUT_VERSION, map);
	if (forge_skirmish_bounds.bsp_plus_one)
		SKIRMISH_TEXT("bsp %d\n", (int)forge_skirmish_bounds.bsp_plus_one - 1);
	if (forge_skirmish_bounds.set)
	{
		SKIRMISH_TEXT("bounds %.1f %.1f %.1f %.1f %.1f %.2f %d\n", forge_skirmish_bounds.x0, forge_skirmish_bounds.y0,
			forge_skirmish_bounds.x1, forge_skirmish_bounds.y1, forge_skirmish_bounds.floor, forge_skirmish_grid_step(),
			forge_skirmish_bounds.under ? 1 : 0);
	}
	/* (points by letter, then the bases, rally points and blockers) */
	for (letter = 0; letter < FORGE_SKIRMISH_MAXIMUM_POINTS; letter++)
	{
		for (index = 0; index < forge_globals.spawn_count; index++)
		{
			struct forge_spawn const *spawn = &forge_globals.spawns[index];

			if (spawn->kind == _forge_spawn_skirmish_point && spawn->channel == letter)
			{
				SKIRMISH_TEXT("point %c %.3f %.3f %.3f %.1f\n", (char)('A' + letter), spawn->home.position.x, spawn->home.position.y,
					spawn->home.position.z, forge_skirmish_layout_radius(spawn));
			}
		}
	}
	for (index = 0; index < forge_globals.spawn_count; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];
		real yaw = RADIANS_TO_DEGREES(arctangent(spawn->home.forward.j, spawn->home.forward.i));

		if (spawn->kind == _forge_spawn_skirmish_base || spawn->kind == _forge_spawn_skirmish_rally)
		{
			SKIRMISH_TEXT("%s %s %.3f %.3f %.3f %.1f\n", spawn->kind == _forge_spawn_skirmish_base ? "base" : "rally",
				skirmish_layout_side_words[PIN(spawn->channel, 0, 1)], spawn->home.position.x, spawn->home.position.y,
				spawn->home.position.z, yaw);
		}
		else if (spawn->kind == _forge_spawn_skirmish_blocker)
		{
			SKIRMISH_TEXT("blocker %.3f %.3f %.3f %.1f %.2f %.2f %.2f\n", spawn->home.position.x, spawn->home.position.y,
				spawn->home.position.z, yaw, spawn->volume_size[0] * FORGE_FILE_VOLUME_SIZE_UNIT,
				spawn->volume_size[1] * FORGE_FILE_VOLUME_SIZE_UNIT, spawn->volume_size[2] * FORGE_FILE_VOLUME_SIZE_UNIT);
		}
	}
	/* (its objects: the session's when they are the layout's, else the
	file's as they were read) */
	{
		short objects = 0;

		for (index = 0; index < (forge_skirmish_objects.session ? forge_globals.placed_count : forge_skirmish_objects.count) &&
			objects < SKIRMISH_LAYOUT_OBJECTS; index++)
		{
			unsigned long group_tag;
			char const *path;
			real_point3d position;
			float angles[3];

			if (forge_skirmish_objects.session)
			{
				struct forge_placed const *placed = &forge_globals.placed[index];
				struct forge_transform home;

				if (!forge_skirmish_objects_kept(placed))
					continue;
				if (placed->has_home)
					home = placed->home;
				else
					forge_transform_get(placed->object_index, &home);
				group_tag = (unsigned long)tag_get_group_tag(placed->tag_index);
				path = tag_get_name(placed->tag_index);
				position = home.position;
				forge_angles_from_facing(&home.forward, &home.up, angles);
			}
			else
			{
				struct skirmish_layout_object const *object = &forge_skirmish_objects.objects[index];

				group_tag = object->group_tag;
				path = object->path;
				position = object->position;
				angles[0] = object->angles[0];
				angles[1] = object->angles[1];
				angles[2] = object->angles[2];
			}
			if (strlen(path) >= SKIRMISH_LAYOUT_PATH_SIZE)
				continue;
			SKIRMISH_TEXT("object %.3f %.3f %.3f %.1f %.1f %.1f %c%c%c%c %s\n", position.x, position.y, position.z,
				RADIANS_TO_DEGREES(angles[0]), RADIANS_TO_DEGREES(angles[1]), RADIANS_TO_DEGREES(angles[2]),
				(char)(group_tag >> 24), (char)(group_tag >> 16), (char)(group_tag >> 8), (char)group_tag, path);
			objects++;
		}
	}
#undef SKIRMISH_TEXT
	if (used >= (int)sizeof(text) || !forge_store_text_write(map, SKIRMISH_LAYOUT_FILE, text))
	{
		platform_log("skirmish layout: %s/%s can't be written", map, SKIRMISH_LAYOUT_FILE);
		if (!quiet)
			forge_menu_notice("%s", "The Skirmish layout can't be saved.");
		return FALSE;
	}
	platform_log("skirmish layout: saved %s/%s: %d control points, %d bases, %d rally points, %d blockers, %d objects%s", map,
		SKIRMISH_LAYOUT_FILE, forge_skirmish_layout_count(_forge_spawn_skirmish_point),
		forge_skirmish_layout_count(_forge_spawn_skirmish_base), forge_skirmish_layout_count(_forge_spawn_skirmish_rally),
		forge_skirmish_layout_count(_forge_spawn_skirmish_blocker), (int)forge_skirmish_objects_count(),
		forge_skirmish_objects.session ? "" : " (the file's, kept: this session has a layout of its own)");
	if (!quiet)
	{
		forge_menu_notice("Skirmish layout saved: %d points, %d bases, %d rally, %d blockers, %d objects",
			forge_skirmish_layout_count(_forge_spawn_skirmish_point), forge_skirmish_layout_count(_forge_spawn_skirmish_base),
			forge_skirmish_layout_count(_forge_spawn_skirmish_rally), forge_skirmish_layout_count(_forge_spawn_skirmish_blocker),
			(int)forge_skirmish_objects_count());
	}
	return TRUE;
}

/* the layout's bases' and blockers' places, what the walks depend on */
static unsigned long forge_skirmish_layout_hash(
	void)
{
	unsigned long hash = 2166136261UL;
	short index;

	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];
		long values[8];
		short value;

		if (spawn->kind != _forge_spawn_skirmish_base && spawn->kind != _forge_spawn_skirmish_blocker)
			continue;
		values[0] = spawn->kind * 4 + spawn->channel;
		values[1] = (long)(spawn->home.position.x * 8.f);
		values[2] = (long)(spawn->home.position.y * 8.f);
		values[3] = (long)(spawn->home.position.z * 8.f);
		values[4] = (long)(spawn->home.forward.i * 1000.f);
		values[5] = (long)(spawn->home.forward.j * 1000.f);
		values[6] = spawn->volume_size[0] | (spawn->volume_size[1] << 8) | (spawn->volume_size[2] << 16);
		values[7] = index;
		for (value = 0; value < 8; value++)
			hash = (hash ^ (unsigned long)values[value]) * 16777619UL;
	}
	/* (and the objects that may be cover: where they were put) */
	for (index = 0; index < forge_globals.placed_count && index < FORGE_MAXIMUM_OBJECTS; index++)
	{
		struct forge_placed const *placed = &forge_globals.placed[index];

		if (!placed->has_home || !forge_skirmish_cover_object(placed) || placed->object_index == forge_globals.held_object_index)
			continue;
		hash = (hash ^ (unsigned long)(long)(placed->home.position.x * 8.f)) * 16777619UL;
		hash = (hash ^ (unsigned long)(long)(placed->home.position.y * 8.f)) * 16777619UL;
		hash = (hash ^ (unsigned long)(long)(placed->home.forward.i * 100.f)) * 16777619UL;
		hash = (hash ^ (unsigned long)placed->id) * 16777619UL;
	}
	return hash;
}

/* the squads' map made for the layout as it is, each army's home (its
first squad's spot round its base) and the walks from them */
static void forge_skirmish_layout_prepare(
	void)
{
	short side;
	boolean bases = TRUE;

	forge_skirmish_grid_build();
	for (side = 0; side < NUMBER_OF_SKIRMISH_SIDES; side++)
		bases = forge_skirmish_team_base(side, &forge_skirmish.bases[side]) && bases;
	for (side = 0; side < NUMBER_OF_SKIRMISH_SIDES; side++)
	{
		real_point3d spot;

		forge_skirmish_editor.has_home[side] = bases && forge_skirmish_grid.built;
		if (!forge_skirmish_editor.has_home[side])
		{
			forge_skirmish_grid_flood(NONE, skirmish_grid_reach[side]);
			continue;
		}
		forge_skirmish_editor.homes[side] = forge_skirmish_team_spots(&forge_skirmish.bases[side], &forge_skirmish.bases[!side],
			&spot, 1) ? spot : forge_skirmish.bases[side];
		forge_skirmish_grid_flood(forge_skirmish_grid_cell(&forge_skirmish_editor.homes[side]), skirmish_grid_reach[side]);
	}
	forge_skirmish_editor.ready = TRUE;
	platform_log("skirmish layout: the walks made again: homes %.1f %.1f %.1f and %.1f %.1f %.1f", forge_skirmish_editor.homes[0].x,
		forge_skirmish_editor.homes[0].y, forge_skirmish_editor.homes[0].z, forge_skirmish_editor.homes[1].x,
		forge_skirmish_editor.homes[1].y, forge_skirmish_editor.homes[1].z);
}

/* (forge_update, a Forge game's frame) the tests' timed commands, and the
walks kept up with the layout (a base or blocker moved: made again) */
static void forge_skirmish_editor_update(
	void)
{
	long now = game_time_get();

	if (!forge_globals.game_active || forge_globals.playing || forge_globals.game_requested)
		return;
	if (!forge_skirmish_editor.started)
	{
		if (!forge_globals.active || !game_in_progress())
			return;
		forge_skirmish_editor.started = TRUE;
		forge_skirmish_editor.start_tick = now;
	}
	while (forge_skirmish.after_next < forge_skirmish.after_count &&
		now - forge_skirmish_editor.start_tick >= forge_skirmish.after[forge_skirmish.after_next].tick)
	{
		char const *text = forge_skirmish.after[forge_skirmish.after_next++].text;

		platform_log("skirmish: after %.1f s (Forge): %s", (real)(now - forge_skirmish_editor.start_tick) / (real)TICKS_PER_SECOND,
			text);
		hs_compile_and_evaluate(text);
	}
	if (now >= forge_skirmish_editor.check_tick && now - forge_skirmish_editor.check_tick < TICKS_PER_SECOND / 2)
		return;
	forge_skirmish_editor.check_tick = now;
	if (forge_skirmish_layout_count(NONE) > 0)
	{
		unsigned long hash = forge_skirmish_layout_hash();

		if (!forge_skirmish_editor.ready || hash != forge_skirmish_editor.hash)
		{
			forge_skirmish_editor.hash = hash;
			forge_skirmish_layout_prepare();
		}
	}
}

/* a spot's walks from each home (REAL_MAX: none) and its cell; FALSE when
the walks aren't made */
static boolean forge_skirmish_layout_walks(
	real_point3d const *position,
	long *cell,
	float *walks)
{
	if (!forge_skirmish_editor.ready || !forge_skirmish_grid.built)
		return FALSE;
	*cell = forge_skirmish_grid_cell(position);
	walks[0] = *cell != NONE ? skirmish_grid_reach[0][*cell] : (float)REAL_MAX;
	walks[1] = *cell != NONE ? skirmish_grid_reach[1][*cell] : (float)REAL_MAX;
	return TRUE;
}

/* the readout of a control point (the one held, or aimed at): its letter
and radius, the walks to it, whether it is balanced, whether its spot fits */
static void forge_skirmish_layout_readout(
	struct forge_spawn const *spawn,
	struct forge_skirmish_layout_view *view)
{
	real_point3d position;
	long cell;
	float walks[2];
	short line = 0;

#define SKIRMISH_LINE(tone, ...) \
	do { if (line < FORGE_SKIRMISH_LAYOUT_LINES) { snprintf(view->lines[line], sizeof(view->lines[0]), __VA_ARGS__); \
		view->tones[line++] = (tone); } } while (0)
	forge_skirmish_layout_position(spawn, &position);
	position.z -= FORGE_MARKER_CLEARANCE;
	if (spawn->kind == _forge_spawn_skirmish_point)
	{
		SKIRMISH_LINE(0, "CONTROL POINT %c  -  RADIUS %.0f", (char)('A' + PIN(spawn->channel, 0, FORGE_SKIRMISH_MAXIMUM_POINTS - 1)),
			forge_skirmish_layout_radius(spawn));
		if (!forge_skirmish_layout_walks(&position, &cell, walks))
		{
			SKIRMISH_LINE(2, "%s", "The walks aren't worked out yet");
		}
		else if (cell == NONE)
		{
			SKIRMISH_LINE(2, "%s", "No open ground here (off the squads' map)");
		}
		else
		{
			long misfit = forge_skirmish_point_cell_check(cell, forge_skirmish_layout_radius(spawn));
			char player[16], enemy[16];
			short index;
			struct forge_spawn const *mirror = NULL;

			snprintf(player, sizeof(player), walks[0] < (float)REAL_MAX ? "%.0f" : "no way", walks[0]);
			snprintf(enemy, sizeof(enemy), walks[1] < (float)REAL_MAX ? "%.0f" : "no way", walks[1]);
			SKIRMISH_LINE(0, "Walk from player base %s, enemy base %s", player, enemy);
			/* (balanced: as far from both, or another point mirrors it) */
			for (index = 0; index < forge_globals.spawn_count && walks[0] < (float)REAL_MAX && walks[1] < (float)REAL_MAX; index++)
			{
				struct forge_spawn const *other = &forge_globals.spawns[index];
				real_point3d at;
				long other_cell;
				float other_walks[2];

				if (other == spawn || other->kind != _forge_spawn_skirmish_point)
					continue;
				forge_skirmish_layout_position(other, &at);
				at.z -= FORGE_MARKER_CLEARANCE;
				if (forge_skirmish_layout_walks(&at, &other_cell, other_walks) && other_cell != NONE &&
					(real)fabs(other_walks[0] - walks[1]) <= SKIRMISH_LAYOUT_BALANCE &&
					(real)fabs(other_walks[1] - walks[0]) <= SKIRMISH_LAYOUT_BALANCE)
				{
					mirror = other;
					break;
				}
			}
			if (walks[0] >= (float)REAL_MAX || walks[1] >= (float)REAL_MAX)
				SKIRMISH_LINE(2, "%s", "Not balanced: an army can't walk here");
			else if ((real)fabs(walks[0] - walks[1]) <= SKIRMISH_LAYOUT_BALANCE)
				SKIRMISH_LINE(1, "Balanced: a middle point (%.1f apart)", (real)fabs(walks[0] - walks[1]));
			else if (mirror)
				SKIRMISH_LINE(1, "Balanced: mirrors point %c", (char)('A' + PIN(mirror->channel, 0, FORGE_SKIRMISH_MAXIMUM_POINTS - 1)));
			else
				SKIRMISH_LINE(2, "Not balanced: %.0f nearer the %s. Mirror it at %.0f / %.0f", (real)fabs(walks[0] - walks[1]),
					walks[0] < walks[1] ? "player" : "enemy", walks[1], walks[0]);
			if (!misfit)
				SKIRMISH_LINE(1, "%s", "Spot fits: open, flat, both armies reach it");
			else if (misfit & (_skirmish_misfit_player_way | _skirmish_misfit_enemy_way))
				SKIRMISH_LINE(2, "Warning: the %s army can't walk here", (misfit & _skirmish_misfit_player_way) ?
					((misfit & _skirmish_misfit_enemy_way) ? "player's and enemy's" : "player's") : "enemy's");
			else if (misfit & _skirmish_misfit_ground)
				SKIRMISH_LINE(2, "%s", "Warning: not open and flat over its radius");
			else
				SKIRMISH_LINE(2, "Warning: within %.0f of a base", SKIRMISH_POINT_BASE_CLEARANCE);
		}
		SKIRMISH_LINE(0, "%s", "PROPERTIES: letter, radius. Save: menu, LAYOUTS");
	}
	else if (spawn->kind == _forge_spawn_skirmish_blocker)
	{
		SKIRMISH_LINE(0, "BLOCKER  %.1f x %.1f x %.1f", 2.f * spawn->volume_size[0] * FORGE_FILE_VOLUME_SIZE_UNIT,
			2.f * spawn->volume_size[1] * FORGE_FILE_VOLUME_SIZE_UNIT, spawn->volume_size[2] * FORGE_FILE_VOLUME_SIZE_UNIT);
		SKIRMISH_LINE(0, "%s", "Squads route round it; units are kept out");
		SKIRMISH_LINE(0, "%s", "PROPERTIES: width, length, height, yaw");
	}
	else
	{
		boolean base = spawn->kind == _forge_spawn_skirmish_base;

		SKIRMISH_LINE(0, "%s %s", spawn->channel ? "ENEMY" : "PLAYER", base ? "BASE" : "RALLY POINT");
		SKIRMISH_LINE(0, "%s", base ? "Squads start round it" : "Reinforcements arrive here");
		if (forge_skirmish_layout_walks(&position, &cell, walks) && cell != NONE &&
			walks[!PIN(spawn->channel, 0, 1)] < (float)REAL_MAX)
		{
			SKIRMISH_LINE(0, "Walk from the other base: %.0f", walks[!PIN(spawn->channel, 0, 1)]);
		}
		SKIRMISH_LINE(0, "%s", "PROPERTIES: side, base or rally point");
	}
#undef SKIRMISH_LINE
	view->line_count = line;
}

/* (forge_draw, the monitor's HUD) the layout's markers' badges, and the
readout of the one held or aimed at */
static void forge_skirmish_layout_draw(
	void)
{
	struct forge_skirmish_layout_view view;
	struct forge_spawn const *target = NULL;
	short index;

	if (!forge_markers_shown() || !forge_skirmish_layout_count(NONE))
		return;
	csmemset(&view, 0, sizeof(view));
	for (index = 0; index < forge_globals.spawn_count && view.mark_count < FORGE_SKIRMISH_LAYOUT_SHOWN; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];
		struct forge_skirmish_layout_mark *mark = &view.marks[view.mark_count];
		real_point3d over;
		real x, y;

		if (!forge_spawn_is_skirmish(spawn))
			continue;
		forge_skirmish_layout_position(spawn, &over);
		over.z += spawn->kind == _forge_spawn_skirmish_blocker ? spawn->volume_size[2] * FORGE_FILE_VOLUME_SIZE_UNIT + 0.3f : 1.6f;
		if (!forge_skirmish_world_to_menu(&over, &x, &y) || x < -120.f || x > 760.f || y < 0.f || y > 480.f)
			continue;
		mark->x = (float)x;
		mark->y = (float)y;
		mark->kind = spawn->kind;
		mark->channel = spawn->channel;
		mark->held = spawn->id == forge_globals.held_marker_id;
		view.mark_count++;
	}
	if (forge_globals.held_marker_id)
	{
		target = forge_spawn_of_id(forge_globals.held_marker_id);
	}
	else
	{
		long under = forge_marker_under_crosshair(NULL);

		target = under != NONE ? forge_spawn_of_id(under) : NULL;
	}
	if (target && forge_spawn_is_skirmish(target))
		forge_skirmish_layout_readout(target, &view);
	forge_menu_skirmish_layout(&view);
}

/* (render.c's hook, the monitor's) the layout's control points' rings on the
ground, as a Skirmish game draws them (white: nobody's) */
static void forge_skirmish_layout_render(
	void)
{
	static struct forge_marker_vertex vertices[FORGE_MARKER_TRIANGLES * 3];
	short index, ring = 0;

	for (index = 0; index < forge_globals.spawn_count && ring < FORGE_SKIRMISH_MAXIMUM_POINTS; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];
		struct forge_marker marker;
		real_point3d center;
		real radius;
		long count = 0;

		if (spawn->kind != _forge_spawn_skirmish_point)
			continue;
		forge_skirmish_layout_position(spawn, &center);
		center.z -= FORGE_MARKER_CLEARANCE;
		radius = forge_skirmish_layout_radius(spawn);
		/* (its ring's heights, again only when it has moved) */
		if (forge_skirmish_editor.rings[ring].id != spawn->id || forge_skirmish_editor.rings[ring].radius != radius ||
			distance_squared3d(&forge_skirmish_editor.rings[ring].position, &center) > 0.0001f)
		{
			forge_skirmish_editor.rings[ring].id = spawn->id;
			forge_skirmish_editor.rings[ring].radius = radius;
			forge_skirmish_editor.rings[ring].position = center;
			forge_skirmish_point_ring_heights(&center, radius, forge_skirmish_editor.rings[ring].ring_z);
		}
		csmemset(&marker, 0, sizeof(marker));
		marker.red = marker.green = marker.blue = 0.9f;
		marker.lit = spawn->id == forge_globals.held_marker_id;
		forge_skirmish_point_ring(vertices, &count, &center, radius, forge_skirmish_editor.rings[ring].ring_z,
			forge_marker_pixel(&marker, 1.f, 0.9f));
		forge_skirmish_draw_vertices(vertices, count);
		ring++;
	}
}

/* (forge_spawns.inc) a Skirmish marker's property stepped: a point's LETTER
and RADIUS; a base's or rally point's SIDE (the other side's of its kind
swapped) and KIND; a blocker's WIDTH, LENGTH, HEIGHT */
static void forge_skirmish_marker_property(
	struct forge_spawn *spawn,
	short property,
	short step)
{
	if (spawn->kind == _forge_spawn_skirmish_point)
	{
		if (property == _forge_property_team)
			spawn->channel = (short)((spawn->channel + step + FORGE_SKIRMISH_MAXIMUM_POINTS) % FORGE_SKIRMISH_MAXIMUM_POINTS);
		else if (property == _forge_property_respawn)
			spawn->option = (short)((spawn->option + step + SKIRMISH_LAYOUT_RADII) % SKIRMISH_LAYOUT_RADII);
		return;
	}
	if (spawn->kind == _forge_spawn_skirmish_base || spawn->kind == _forge_spawn_skirmish_rally)
	{
		if (property == _forge_property_team)
		{
			struct forge_spawn *other = (struct forge_spawn *)forge_skirmish_layout_side(spawn->kind, !spawn->channel);

			if (other)
				other->channel = spawn->channel;
			spawn->channel = (short)!spawn->channel;
		}
		else if (property == _forge_property_place_at_start)
		{
			short kind = spawn->kind == _forge_spawn_skirmish_base ? _forge_spawn_skirmish_rally : _forge_spawn_skirmish_base;

			if (forge_skirmish_layout_side(kind, spawn->channel))
			{
				forge_notice("%s", "That side has one already: move or delete it first.");
				return;
			}
			spawn->kind = kind;
		}
		return;
	}
	/* (a blocker: a box, its size; nothing else of a volume's) */
	if (property == _forge_property_roll || property == _forge_property_reset_rotation || property == _forge_property_physics)
		forge_volume_property_apply(spawn, property, step);
}

/* (forge_menu_link.inc) a Skirmish marker's PROPERTIES rows' words */
static void forge_skirmish_property_text(
	struct forge_properties const *properties,
	short row,
	char *label,
	int label_size,
	char *value,
	int value_size)
{
	short kind = properties->spawn_kind;

	if (kind == _forge_spawn_skirmish_blocker)
	{
		switch (row)
		{
		case _forge_property_team:
			snprintf(label, (size_t)label_size, "%s", "TARGET");
			snprintf(value, (size_t)value_size, "%s", "SQUADS AND PLAYERS");
			return;
		case _forge_property_respawn:
			snprintf(label, (size_t)label_size, "%s", "TYPE");
			snprintf(value, (size_t)value_size, "%s", "BLOCKER");
			return;
		case _forge_property_place_at_start:
			snprintf(label, (size_t)label_size, "%s", "AMOUNT");
			snprintf(value, (size_t)value_size, "%s", "-");
			return;
		case _forge_property_pitch:
			snprintf(label, (size_t)label_size, "%s", "SHAPE");
			snprintf(value, (size_t)value_size, "%s", "BOX");
			return;
		}
		forge_volume_property_text(properties, row, label, label_size, value, value_size);
		return;
	}
	switch (row)
	{
	case _forge_property_team:
		snprintf(label, (size_t)label_size, "%s", kind == _forge_spawn_skirmish_point ? "LETTER" : "SIDE");
		if (kind == _forge_spawn_skirmish_point)
			snprintf(value, (size_t)value_size, "%c", (char)('A' + PIN(properties->channel, 0, FORGE_SKIRMISH_MAXIMUM_POINTS - 1)));
		else
			snprintf(value, (size_t)value_size, "%s", properties->channel ? "ENEMY" : "PLAYER");
		break;
	case _forge_property_respawn:
		snprintf(label, (size_t)label_size, "%s", kind == _forge_spawn_skirmish_point ? "RADIUS" : "-");
		if (kind == _forge_spawn_skirmish_point)
			snprintf(value, (size_t)value_size, "%.0f", skirmish_layout_radii[PIN(properties->marker_option, 0, SKIRMISH_LAYOUT_RADII - 1)]);
		break;
	case _forge_property_place_at_start:
		snprintf(label, (size_t)label_size, "%s", "KIND");
		snprintf(value, (size_t)value_size, "%s", kind == _forge_spawn_skirmish_point ? "CONTROL POINT" :
			kind == _forge_spawn_skirmish_base ? "ARMY BASE" : "RALLY POINT");
		break;
	default:
		snprintf(label, (size_t)label_size, "%s", "YAW");
		snprintf(value, (size_t)value_size, "%d", properties->yaw);
		break;
	}
}

/* "forge skirmish layout ...": the tests' and power users' (a Forge game of
the map, the monitor): save, load, clear, log, put <kind> <x> <y> [<z>]
[<letter or side> | <yaw> <half width> <half length> <height>], route <x0>
<y0> <x1> <y1> */
static boolean forge_skirmish_layout_command(
	char const *text)
{
	char word[24];

	if (!forge_word(&text, word, sizeof(word)))
		return FALSE;
	while (*text == ' ')
		text++;
	/* (the tests' "grid" in a Skirmish game too: the navigation is made there) */
	if (!forge_globals.game_active || (forge_globals.playing && strcmp(word, "grid") && strcmp(word, "probe") && strcmp(word, "cover")))
	{
		console_warning("forge skirmish layout: a Forge game of the map (forge start <map>)");
		return FALSE;
	}
	if (!strcmp(word, "save"))
		return forge_skirmish_layout_save(FALSE);
	if (!strcmp(word, "load"))
	{
		short read = forge_skirmish_layout_load();

		/* (its objects are placed with the session, not again) */
		forge_skirmish_objects.pending = FALSE;

		forge_menu_notice(read == NONE ? "No Skirmish layout saved for this map." : "Skirmish layout loaded: %d markers.", (int)read);
		return read != NONE;
	}
	if (!strcmp(word, "clear"))
	{
		forge_skirmish_layout_clear();
		return TRUE;
	}
	/* "cover": the squads' map made again, and what of the session's objects
	is cover on it */
	if (!strcmp(word, "cover"))
	{
		short index;

		if (!forge_globals.playing)
			forge_skirmish_layout_prepare();
		else
			forge_skirmish_grid_build();
		for (index = 0; index < forge_skirmish_cover.count; index++)
		{
			struct skirmish_cover const *cover = &forge_skirmish_cover.covers[index];
			char name[FORGE_NAME_SIZE];

			forge_object_name(cover->object_index, name, sizeof(name));
			short spot, longest = 0, shortest = 0;

			for (spot = 1; spot < SKIRMISH_COVER_SPOTS; spot++)
			{
				longest = cover->reach[spot] > cover->reach[longest] ? spot : longest;
				shortest = cover->reach[spot] < cover->reach[shortest] ? spot : shortest;
			}
			platform_log("skirmish layout: cover %d: %s at %.1f %.1f %.1f, %.2f high, %.2f long toward %d degrees, %.2f across", (int)index,
				name, cover->center.x, cover->center.y, cover->center.z, cover->height, cover->reach[longest] * 2.f,
				(int)longest * 360 / SKIRMISH_COVER_SPOTS, cover->reach[shortest] * 2.f);
		}
		platform_log("skirmish layout: %d of the session's %d objects are cover", (int)forge_skirmish_cover.count,
			(int)forge_skirmish_objects_count());
		return TRUE;
	}
	/* "put object x y yaw dz <name>": a palette object on the ground there
	(dz over it, or under), facing yaw degrees */
	if (!strcmp(word, "put") && !strncmp(text, "object ", 7))
	{
		float x, y, yaw, dz;
		int used = 0;
		short entry, refusal;
		real_point3d ground;
		real_vector3d forward;
		long object_index;
		boolean found;

		if (sscanf(text, "%*s %f %f %f %f %n", &x, &y, &yaw, &dz, &used) < 4 || used <= 0 || !text[used])
		{
			console_warning("forge skirmish layout put object x y yaw dz <name>");
			return FALSE;
		}
		forge_palette_ready();
		entry = forge_palette_find(text + used);
		/* (the ground: the squads' map's walked ground there when it has
		some - a canyon's floor is far under the level's top -, else from the
		level's top) */
		{
			real walked;

			found = forge_skirmish_walked_height(x, y, 1, &walked) && forge_skirmish_ground(x, y, walked + 2.f - 12.f, &ground);
		}
		if (entry == NONE || forge_globals.palette[entry].category == _forge_category_ai || (!found &&
			!forge_skirmish_ground(x, y, (global_structure_bsp_get() ? global_structure_bsp_get()->world_bounds.z1 : 100.f) - 12.f, &ground)))
		{
			platform_log("skirmish layout: object \"%s\" not placed at %.1f %.1f (%s)", text + used, x, y,
				entry == NONE ? "no such object in the palette" : "no ground there");
			return FALSE;
		}
		/* (a hair over the ground: an object whose origin is in the ground is
		in no cluster of the level - not drawn, and no line meets it) */
		ground.z += dz + 0.08f;
		forward.i = cosine(DEGREES_TO_RADIANS(yaw));
		forward.j = sine(DEGREES_TO_RADIANS(yaw));
		forward.k = 0.f;
		object_index = forge_place(forge_globals.palette[entry].tag_index, &ground, &forward, global_up3d, TRUE, &refusal);
		platform_log("skirmish layout: object %s %s at %.2f %.2f %.2f", forge_globals.palette[entry].name,
			object_index != NONE ? "placed" : "refused", ground.x, ground.y, ground.z);
		forge_skirmish_editor.ready = FALSE;
		return object_index != NONE;
	}
	if (!strcmp(word, "put"))
	{
		static char const *const kinds[FORGE_SKIRMISH_LAYOUT_KINDS] = { "point", "base", "rally", "blocker" };
		char kind_word[16], extra[16];
		float x, y, z = 0.f, yaw = 0.f, w = 1.5f, l = 6.f, h = 4.f;
		short kind;
		int words;
		struct forge_spawn *spawn;
		boolean ground;

		extra[0] = kind_word[0] = 0;
		words = sscanf(text, "%15s %f %f %f %15s", kind_word, &x, &y, &z, extra);
		for (kind = 0; kind < FORGE_SKIRMISH_LAYOUT_KINDS && words >= 1 && strcmp(kind_word, kinds[kind]); kind++)
			;
		if (words < 3 || kind >= FORGE_SKIRMISH_LAYOUT_KINDS)
		{
			console_warning("forge skirmish layout put point|base|rally|blocker x y [z] [letter|player|enemy | yaw w l h]");
			return FALSE;
		}
		/* (on the ground under it: from high over it, or from a little over z) */
		ground = TRUE;
		z = words < 4 ? (global_structure_bsp_get() ? global_structure_bsp_get()->world_bounds.z1 : 100.f) : z + 3.f;
		kind = (short)(_forge_spawn_skirmish_point + kind);
		if (kind == _forge_spawn_skirmish_blocker)
			sscanf(text, "%*s %*f %*f %*f %f %f %f %f", &yaw, &w, &l, &h);
		spawn = forge_skirmish_layout_add(kind, (short)(kind == _forge_spawn_skirmish_point ? (extra[0] >= 'A' &&
			extra[0] < 'A' + FORGE_SKIRMISH_MAXIMUM_POINTS ? extra[0] - 'A' : forge_marker_new_index(kind)) :
			kind == _forge_spawn_skirmish_blocker ? 0 : !strcmp(extra, "enemy") ? 1 : !strcmp(extra, "player") ? 0 :
			forge_marker_new_index(kind)), x, y, z, yaw, TRUE);
		if (!spawn)
		{
			forge_marker_kind_room(kind, NONE, TRUE);
			return FALSE;
		}
		if (kind == _forge_spawn_skirmish_blocker)
		{
			/* (on the ground under it, its floor) */
			spawn->home.position.z -= FORGE_MARKER_CLEARANCE;
			spawn->volume_size[0] = (unsigned char)PIN((long)(w / FORGE_FILE_VOLUME_SIZE_UNIT + 0.5f), 1, 255);
			spawn->volume_size[1] = (unsigned char)PIN((long)(l / FORGE_FILE_VOLUME_SIZE_UNIT + 0.5f), 1, 255);
			spawn->volume_size[2] = (unsigned char)PIN((long)(h / FORGE_FILE_VOLUME_SIZE_UNIT + 0.5f), 1, 255);
		}
		forge_spawn_log("placed", spawn);
		return TRUE;
	}
	if (!strcmp(word, "log"))
	{
		short index;

		if (forge_skirmish_layout_count(NONE) && !forge_skirmish_editor.ready)
			forge_skirmish_layout_prepare();
		platform_log("skirmish layout: %d control points, %d bases, %d rally points, %d blockers; homes %.1f %.1f / %.1f %.1f",
			forge_skirmish_layout_count(_forge_spawn_skirmish_point), forge_skirmish_layout_count(_forge_spawn_skirmish_base),
			forge_skirmish_layout_count(_forge_spawn_skirmish_rally), forge_skirmish_layout_count(_forge_spawn_skirmish_blocker),
			forge_skirmish_editor.homes[0].x, forge_skirmish_editor.homes[0].y, forge_skirmish_editor.homes[1].x,
			forge_skirmish_editor.homes[1].y);
		for (index = 0; index < forge_globals.spawn_count; index++)
		{
			struct forge_spawn const *spawn = &forge_globals.spawns[index];
			struct forge_skirmish_layout_view view;
			short line;

			if (!forge_spawn_is_skirmish(spawn))
				continue;
			forge_spawn_log("layout:", spawn);
			csmemset(&view, 0, sizeof(view));
			forge_skirmish_layout_readout(spawn, &view);
			for (line = 1; line < view.line_count - 1; line++)
				platform_log("skirmish layout:   %s", view.lines[line]);
		}
		return TRUE;
	}
	if (!strcmp(word, "route"))
	{
		/* (a squad's way between two spots on the squads' map, as an order
		finds it: its waypoints, and whether a leg crosses a blocker) */
		struct skirmish_squad squad;
		real_point3d from, ground;
		float x0, y0, x1, y1;
		short index, crossings = 0;

		if (sscanf(text, "%f %f %f %f", &x0, &y0, &x1, &y1) != 4)
			return FALSE;
		forge_skirmish_layout_prepare();
		csmemset(&squad, 0, sizeof(squad));
		snprintf(squad.name, sizeof(squad.name), "%s", "route test");
		{
			struct structure_bsp *bsp = global_structure_bsp_get();
			real top = bsp ? bsp->world_bounds.z1 - 12.f : 50.f;

			from.x = x0;
			from.y = y0;
			from.z = 0.f;
			if (forge_skirmish_ground(x0, y0, top, &ground))
				from = ground;
			squad.order_point.x = x1;
			squad.order_point.y = y1;
			squad.order_point.z = 0.f;
			if (forge_skirmish_ground(x1, y1, top, &ground))
				squad.order_point = ground;
		}
		forge_skirmish_route(&squad, &from);
		for (index = 0; index < squad.route_count; index++)
		{
			real_point3d const *a = index ? &squad.route[index - 1] : &from, *b = &squad.route[index];
			short step, spawn_index;
			boolean crossed = FALSE;

			for (step = 0; step <= 20 && !crossed; step++)
			{
				real_point3d at;

				at.x = a->x + (b->x - a->x) * (real)step / 20.f;
				at.y = a->y + (b->y - a->y) * (real)step / 20.f;
				at.z = a->z + (b->z - a->z) * (real)step / 20.f + 0.5f;
				for (spawn_index = 0; spawn_index < forge_globals.spawn_count && !crossed; spawn_index++)
				{
					crossed = forge_spawn_is_blocker(&forge_globals.spawns[spawn_index]) &&
						forge_volume_contains(&forge_globals.spawns[spawn_index], &at);
				}
			}
			crossings += crossed;
			platform_log("skirmish layout: route waypoint %d at %.1f %.1f %.1f%s", index, b->x, b->y, b->z,
				crossed ? " (the leg to it crosses a blocker)" : "");
		}
		platform_log("skirmish layout: route from %.1f %.1f to %.1f %.1f: %d waypoints, %d legs through a blocker", x0, y0, x1, y1,
			(int)squad.route_count, (int)crossings);
		return TRUE;
	}
	if (!strcmp(word, "probe"))
	{
		/* (the level's surfaces down a column, from its top: each one's
		height and how it faces, for a cell the squads' map has wrong) */
		struct structure_bsp *bsp = global_structure_bsp_get();
		struct collision_result collision;
		real_point3d from;
		real_vector3d down;
		float px, py;
		short hits = 0;

		if (!bsp || sscanf(text, "%f %f", &px, &py) != 2)
			return FALSE;
		from.x = px;
		from.y = py;
		from.z = bsp->world_bounds.z1 - 0.1f;
		down.i = down.j = 0.f;
		down.k = bsp->world_bounds.z0 - from.z;
		while (hits++ < 12 && down.k < -0.1f && collision_test_vector(FLAG(_collision_test_structure_bit), &from, &down, NONE,
			&collision))
		{
			platform_log("skirmish probe: %.1f %.1f: surface at z %.2f, normal %.2f %.2f %.2f", px, py, collision.point.z,
				collision.plane.n.i, collision.plane.n.j, collision.plane.n.k);
			from.z = collision.point.z - 0.05f;
			down.k = bsp->world_bounds.z0 - from.z;
		}
		platform_log("skirmish probe: %.1f %.1f: %d surfaces", px, py, (int)hits - 1);
		return TRUE;
	}
	if (!strcmp(word, "grid"))
	{
		/* (the squads' map into the log, a line a row, a letter a cell, for
		a picture of it: the ground's height ('.' none, '+' a small piece),
		then each army's walk from its home (in 4-unit steps, '.' none)) */
		static char const digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
		char row[SKIRMISH_GRID_SIDE + 1];
		float low = (float)REAL_MAX, high = -(float)REAL_MAX;
		long cell;
		short x, y, layer;

		forge_skirmish_layout_prepare();
		if (!forge_skirmish_grid.built)
			return FALSE;
		for (cell = 0; cell < SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE; cell++)
		{
			if (forge_skirmish_grid.heights[cell] != SKIRMISH_GRID_NONE)
			{
				low = MIN(low, forge_skirmish_grid.heights[cell]);
				high = MAX(high, forge_skirmish_grid.heights[cell]);
			}
		}
		platform_log("skirmish grid: x0 %.2f y0 %.2f cell %.3f width %d height %d z %.2f %.2f", forge_skirmish_grid.x0,
			forge_skirmish_grid.y0, forge_skirmish_grid.cell, (int)forge_skirmish_grid.width, (int)forge_skirmish_grid.height,
			low, high);
		for (layer = 0; layer < 1 + NUMBER_OF_SKIRMISH_SIDES; layer++)
		{
			for (y = 0; y < forge_skirmish_grid.height; y++)
			{
				for (x = 0; x < forge_skirmish_grid.width; x++)
				{
					cell = (long)y * SKIRMISH_GRID_SIDE + x;
					if (forge_skirmish_grid.heights[cell] == SKIRMISH_GRID_NONE)
						row[x] = '.';
					else if (!layer)
					{
						row[x] = forge_skirmish_grid.piece_sizes[forge_skirmish_grid.piece[cell]] < SKIRMISH_GRID_SMALL_PIECE ? '+' :
							digits[PIN((long)((forge_skirmish_grid.heights[cell] - low) / MAX(high - low, 0.01f) * 61.f), 0, 61)];
					}
					else
					{
						float walk = skirmish_grid_reach[layer - 1][cell];

						row[x] = walk >= (float)REAL_MAX * 0.5f ? '.' : digits[PIN((long)(walk / 4.f), 0, 61)];
					}
				}
				row[x] = 0;
				platform_log("skirmish grid %c %03d %s", "hpe"[layer], (int)y, row);
			}
		}
		/* (the cells grown under what stands over them, and every cell's first
		floor under its top) */
		for (layer = 0; layer < 2; layer++)
		{
			for (y = 0; y < forge_skirmish_grid.height; y++)
			{
				for (x = 0; x < forge_skirmish_grid.width; x++)
				{
					float under = skirmish_grid_under[0][(long)y * SKIRMISH_GRID_SIDE + x];

					cell = (long)y * SKIRMISH_GRID_SIDE + x;
					row[x] = !layer ? (skirmish_grid_grown[cell] ? '#' : '.') : under == SKIRMISH_GRID_NONE ? '.' :
						digits[PIN((long)((under - low) / MAX(high - low, 0.01f) * 61.f), 0, 61)];
				}
				row[x] = 0;
				platform_log("skirmish grid %c %03d %s", "gv"[layer], (int)y, row);
			}
		}
		/* (the navigation's region under each cell: what the engine's walkable
		surfaces join, '.' none or not known yet) */
		platform_log("skirmish nav: %s for the grid (phase %d, %ld hops)", ai_nav_map_ready() ? "ready" : "not ready", (int)ai_nav_phase(), ai_nav_hop_count());
		for (y = 0; y < forge_skirmish_grid.height; y++)
		{
			for (x = 0; x < forge_skirmish_grid.width; x++)
			{
				real_point3d point, ground;
				long surface_index, region = NONE;

				cell = (long)y * SKIRMISH_GRID_SIDE + x;
				row[x] = '.';
				if (forge_skirmish_grid.heights[cell] == SKIRMISH_GRID_NONE)
					continue;
				forge_skirmish_grid_point(cell, &point);
				surface_index = forge_ai_ground(&point, &ground);
				if (surface_index != NONE && (real)fabs(ground.z - point.z) < 1.f)
					region = ai_nav_region(surface_index);
				if (region != NONE)
					row[x] = digits[region % 62];
			}
			row[x] = 0;
			platform_log("skirmish grid r %03d %s", (int)y, row);
		}
		/* (then the floors under a roof - a building's, a cave's -, which the
		squads' map doesn't see: where blockers may be wanted; '.' none) */
		{
			struct structure_bsp *bsp = global_structure_bsp_get();

			for (y = 0; bsp && y < forge_skirmish_grid.height; y++)
			{
				for (x = 0; x < forge_skirmish_grid.width; x++)
				{
					struct collision_result collision;
					real_point3d from;
					real_vector3d down;

					row[x] = '.';
					from.x = forge_skirmish_grid.x0 + ((real)x + 0.5f) * forge_skirmish_grid.cell;
					from.y = forge_skirmish_grid.y0 + ((real)y + 0.5f) * forge_skirmish_grid.cell;
					from.z = bsp->world_bounds.z1 - 0.1f;
					down.i = down.j = 0.f;
					down.k = bsp->world_bounds.z0 - bsp->world_bounds.z1;
					while (collision_test_vector(FLAG(_collision_test_structure_bit), &from, &down, NONE, &collision))
					{
						real top = collision.point.z;

						from.z = top - 0.05f;
						down.k = bsp->world_bounds.z0 - from.z;
						if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
							&from, &down, NONE, &collision))
						{
							break;
						}
						if (collision.plane.n.k > 0.7f && top - collision.point.z >= 2.f && collision.point.z >= low - 2.f &&
							collision.point.z <= high)
						{
							row[x] = digits[PIN((long)((collision.point.z - low) / MAX(high - low, 0.01f) * 61.f), 0, 61)];
							break;
						}
						from.z = collision.point.z - 0.05f;
						down.k = bsp->world_bounds.z0 - from.z;
						if (from.z < low - 2.f)
							break;
					}
				}
				row[x] = 0;
				platform_log("skirmish grid u %03d %s", (int)y, row);
			}
		}
		return TRUE;
	}
	return FALSE;
}

/* (forge_volumes_tick: every tick, after the players' update and before the
objects') a Skirmish game's battle is the whole level's. The engine keeps
the objects of the clusters no player sees asleep, and deletes what is made
there - a shot fired, its effects - at once (objects.c's activation, by
the players' combined PVS, which the players' update has just made): the
squads marched across The Silent Cartographer's island, met on its far
beach, out of the Spartan's sight, and stood there firing shots that never
were - nobody was ever hurt. Blood Gulch is one room, where it did not
show. So every cluster is put in the players' combined PVS for this tick:
the commander's armies fight wherever they are. Nothing of the game's code
is changed, and no other game's tick: a Skirmish game alone */
static void forge_skirmish_level_tick(
	void)
{
	struct structure_bsp *bsp;
	short cluster;

	if (!forge_skirmish.active || !forge_skirmish.placed)
		return;
	bsp = global_structure_bsp_get();
	for (cluster = 0; bsp && cluster < bsp->clusters.count &&
		cluster < (short)(sizeof(players_globals->combined_pvs) * 8); cluster++)
	{
		BIT_VECTOR_SET_FLAG(players_globals->combined_pvs, cluster, TRUE);
	}
}

/* (forge_map_loaded) a map loaded: a Skirmish game is this one's when it
was asked for and Forge's game is up */
static void forge_skirmish_map_loaded(
	void)
{
	boolean was_commander = forge_skirmish.commander;

	forge_skirmish.active = forge_skirmish.requested && forge_globals.game_active && forge_globals.playing;
	forge_skirmish.requested = FALSE;
	forge_skirmish.placed = FALSE;
	forge_skirmish.squad_count = 0;
	forge_skirmish.point_count = 0;
	skirmish_reach_alone = FALSE;
	forge_skirmish.reach_active = FALSE;
	forge_skirmish.commander = FALSE;
	forge_skirmish.map_overlay = FALSE;
	forge_skirmish.view_valid = FALSE;
	forge_skirmish.shown_count = 0;
	forge_skirmish.place_tried_tick = 0;
	forge_skirmish.distance = 0.f;
	forge_skirmish.select_pending = forge_skirmish.order_pending = forge_skirmish.view_toggle_pending = FALSE;
	/* (a body possessed is the old map's: nothing to give back) */
	forge_skirmish.possessing = FALSE;
	forge_skirmish.possess_pending = FALSE;
	forge_skirmish.picked_object = NONE;
	if (was_commander)
		forge_menu_command_close();
	if (forge_skirmish.active)
		platform_log("skirmish: %s loaded for a Skirmish game", forge_globals.game_map);
	/* (the map's Skirmish layout: a Forge game's to edit, a Skirmish game's
	to play; nobody else's) */
	csmemset(&forge_skirmish_editor, 0, sizeof(forge_skirmish_editor));
	forge_skirmish_objects.session = FALSE;
	forge_skirmish_cover.count = 0;
	forge_skirmish_cover.chosen = 0;
	if (forge_globals.game_active && (!forge_globals.playing || forge_skirmish.active))
		forge_skirmish_layout_load();
}

/* (forge_campaign_spawn_location, a mission's player about to spawn) a
mission whose Skirmish layout names its structure bsp ("bsp N": Assault on
the Control Room's valleys are several, and its start is in none Skirmish
plays in): that bsp loaded - the player spawns a tick later, as when the
mission's own start's is - and the player put at the layout's player's
base, in a Skirmish game and in a Forge game that edits the layout alike.
FALSE: the mission's own start */
static boolean forge_skirmish_spawn_location(
	long player_index,
	struct player_starting_location *location,
	short *result)
{
	struct forge_spawn const *base = forge_skirmish_layout_side(_forge_spawn_skirmish_base, _skirmish_side_player);
	struct scenario *scenario = global_scenario_get();
	short bsp = (short)(forge_skirmish_bounds.bsp_plus_one - 1);

	if (!base || bsp < 0 || !scenario || bsp >= scenario->structure_bsp_references.count)
		return FALSE;
	if (global_structure_bsp_index != bsp)
	{
		if (!scenario_switch_structure_bsp(bsp))
		{
			platform_log("skirmish: the layout's structure bsp %d could not be loaded: the mission's own start", (int)bsp);
			return FALSE;
		}
		platform_log("skirmish: the layout's structure bsp %d of %ld loaded", (int)bsp, scenario->structure_bsp_references.count);
		*result = _forge_spawn_location_wait;
		return TRUE;
	}
	csmemset(location, 0, sizeof(*location));
	location->position = base->home.position;
	location->facing = arctangent(base->home.forward.j, base->home.forward.i);
	location->team_index = (short)player_get(player_index)->team_index;
	location->game_types[0] = (short)(game_engine_running() ? game_engine_get_variant()->game_engine_index : 0);
	platform_log("skirmish: the player spawns at the layout's base, %.2f %.2f %.2f (structure bsp %d)", location->position.x,
		location->position.y, location->position.z, (int)bsp);
	*result = _forge_spawn_location_found;
	return TRUE;
}

/* the structure bsp a map's Skirmish layout names (its saved file's, else
its built-in one's "bsp N" line); NONE for none */
static short forge_skirmish_layout_bsp_of(
	char const *map)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];
	char const *line;
	int bsp = -1;

	if (!map[0])
		return NONE;
	if (forge_store_text_read(map, SKIRMISH_LAYOUT_FILE, text, sizeof(text)) < 0)
	{
		char const *builtin = forge_skirmish_layout_builtin(map);

		if (!builtin)
			return NONE;
		snprintf(text, sizeof(text), "%s", builtin);
	}
	for (line = text; line && *line; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL)
	{
		if (!strncmp(line, "bsp ", 4) && sscanf(line, "%*s %d", &bsp) == 1 && bsp >= 0)
			return (short)bsp;
	}
	return NONE;
}

/* "forge skirmish ...": start <map> [squads], view, select all|none|next|<n>,
order attack|move|hold|follow [x y z], pick x y, click x0 y0 [x1 y1], log */
static boolean forge_skirmish_command(
	char const *text)
{
	char word[32];
	char rest[160];

	if (!forge_word(&text, word, sizeof(word)))
	{
		console_warning("forge skirmish start <map> [squads] | view | select all|none|next|<n> | order <kind> [x y z] | click x y [x y] | right x y | log");
		return FALSE;
	}
	forge_rest(text, rest, sizeof(rest));
	/* "topdown [all]": the map's picture from above made again (all: every
	multiplayer map's in turn, a Forge game of each; forge_topdown.inc) */
	if (!strcmp(word, "topdown"))
		return forge_topdown_command(rest);
	if (!strcmp(word, "start"))
	{
		struct forge_skirmish_setup setup;
		char map_word[64], why[128];
		char const *at = rest;
		short map_index;
		char word2[32];

		if (!forge_word(&at, map_word, sizeof(map_word)) || (map_index = forge_map_of_word(map_word)) == NONE)
		{
			console_warning("forge skirmish start <map> [squads a side] [easy|normal|heroic|legendary] [ally] [enemy]");
			return FALSE;
		}
		csmemset(&setup, 0, sizeof(setup));
		setup.squads = SKIRMISH_DEFAULT_SQUADS;
		setup.difficulty = FORGE_SKIRMISH_NORMAL;
		setup.ally = FORGE_SKIRMISH_FACTION_MARINES;
		setup.enemy = FORGE_SKIRMISH_FACTION_COVENANT;
		setup.reinforcements = 1;
		if (forge_word(&at, word2, sizeof(word2)))
			setup.squads = (short)atoi(word2);
		if (forge_word(&at, word2, sizeof(word2)))
		{
			for (setup.difficulty = 0; setup.difficulty < NUMBER_OF_FORGE_SKIRMISH_DIFFICULTIES &&
				_stricmp(word2, skirmish_difficulty_names[setup.difficulty]); setup.difficulty++)
				;
		}
		if (forge_word(&at, word2, sizeof(word2)))
		{
			for (setup.ally = 0; setup.ally < NUMBER_OF_FORGE_SKIRMISH_FACTIONS && _stricmp(word2, skirmish_factions[setup.ally].name);
				setup.ally++)
				;
		}
		if (forge_word(&at, word2, sizeof(word2)))
		{
			for (setup.enemy = 0; setup.enemy < NUMBER_OF_FORGE_SKIRMISH_FACTIONS &&
				_stricmp(word2, skirmish_factions[setup.enemy].name); setup.enemy++)
				;
		}
		setup.vehicles = 0;
		/* (reinforcements: 0, 24, 48 or 96 a side) */
		if (forge_word(&at, word2, sizeof(word2)))
		{
			for (setup.reinforcements = FORGE_SKIRMISH_REINFORCEMENT_CHOICES - 1;
				setup.reinforcements > 0 && atoi(word2) < skirmish_tickets[setup.reinforcements]; setup.reinforcements--)
				;
		}
		/* (riding squads a side) */
		if (forge_word(&at, word2, sizeof(word2)))
			setup.vehicles = (short)PIN(atoi(word2), 0, FORGE_SKIRMISH_MAXIMUM_VEHICLES);
		/* (control points: 0 to 3) */
		setup.points = FORGE_SKIRMISH_POINTS_AUTO;
		if (forge_word(&at, word2, sizeof(word2)))
			setup.points = !_stricmp(word2, "auto") ? FORGE_SKIRMISH_POINTS_AUTO :
				(short)PIN(atoi(word2), 0, FORGE_SKIRMISH_MAXIMUM_POINTS);
		if (!forge_skirmish_start(map_index, &setup, why, sizeof(why)))
		{
			console_warning("forge skirmish: %s", why);
			return FALSE;
		}
		return TRUE;
	}
	/* "voices on|off": the squads' answers to a selection or an order;
	"voices list": the lines each squad's characters' dialogues have (the
	tests': what there is to answer with) */
	if (!strcmp(word, "voices") && !_stricmp(rest, "list"))
	{
		short squad_index, member, type;

		for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
		{
			struct skirmish_squad const *squad = &forge_skirmish.squads[squad_index];

			for (member = 0; member < squad->member_count; member++)
			{
				long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);
				char lines[1024];
				int used = 0;

				if (unit_index == NONE || unit_get(unit_index)->unit.dialogue_index == NONE)
					continue;
				lines[0] = 0;
				for (type = 0; type < NUMBER_OF_DIALOGUE_VOCALIZATION_TYPES && used < (int)sizeof(lines) - 40; type++)
				{
					short asked = type;
					long sound_definition_index = NONE;

					unit_test_speech(unit_index, _unit_speech_communicate, FALSE, FALSE, NULL, &asked, &sound_definition_index);
					if (sound_definition_index != NONE)
						used += snprintf(lines + used, sizeof(lines) - (size_t)used, "%s%s", used ? ", " : "", dialogue_get_vocalization_name(type, FALSE));
				}
				platform_log("skirmish: voice: %s %s #%ld (%s) has: %s", skirmish_side_names[squad->side], squad->name,
					squad->member_ids[member], tag_get_name(unit_get(unit_index)->unit.dialogue_index), lines[0] ? lines : "nothing");
			}
		}
		return TRUE;
	}
	if (!strcmp(word, "voices"))
	{
		forge_skirmish.setup.voices_off = !_stricmp(rest, "off") ? 1 : !_stricmp(rest, "on") ? 0 : !forge_skirmish.setup.voices_off;
		platform_log("skirmish: squad voices %s (%ld played, %ld kept quiet so far)", forge_skirmish.setup.voices_off ? "off" : "on",
			forge_skirmish_voice_state.played, forge_skirmish_voice_state.quiet);
		return TRUE;
	}
	if (!strcmp(word, "lobby"))
	{
		forge_menu_open_skirmish();
		if (rest[0] && forge_map_of_word(rest) != NONE)
			forge_menu_lobby_choose(forge_map_of_word(rest));
		return TRUE;
	}
	/* (the tests': "after <seconds> <command>", run that long after the
	armies are placed: from init.txt, before the game) */
	if (!strcmp(word, "after"))
	{
		char seconds[16];
		char const *at = rest;

		if (!forge_word(&at, seconds, sizeof(seconds)) || forge_skirmish.after_count >= SKIRMISH_MAXIMUM_AFTER)
			return FALSE;
		while (*at == ' ')
			at++;
		forge_skirmish.after[forge_skirmish.after_count].tick = (long)(atof(seconds) * TICKS_PER_SECOND);
		snprintf(forge_skirmish.after[forge_skirmish.after_count].text, sizeof(forge_skirmish.after[0].text), "%s", at);
		forge_skirmish.after_count++;
		return TRUE;
	}
	if (!strcmp(word, "layout"))
		return forge_skirmish_layout_command(rest);
	if (!forge_skirmish.active || !forge_skirmish.placed)
	{
		console_warning("forge skirmish: no Skirmish game is being played");
		return FALSE;
	}
	if (!strcmp(word, "camera"))
	{
		real x, y, distance = forge_skirmish.distance, yaw_degrees = forge_skirmish.yaw * 180.f / 3.14159265f;

		if (sscanf(rest, "%f %f %f %f", &x, &y, &distance, &yaw_degrees) < 2)
			return FALSE;
		forge_skirmish.focus.x = x;
		forge_skirmish.focus.y = y;
		forge_skirmish.distance = PIN(distance, SKIRMISH_CAMERA_NEAR, SKIRMISH_CAMERA_FAR);
		forge_skirmish.yaw = yaw_degrees * 3.14159265f / 180.f;
		return TRUE;
	}
	/* "spartan x y z [yaw]": the player's unit put on the ground there, looking
	yaw degrees round (the tests') */
	if (!strcmp(word, "spartan"))
	{
		long unit_index = forge_skirmish_player_unit();
		real_point3d at, ground;
		float yaw_degrees = 0.f;
		int words;

		words = sscanf(rest, "%f %f %f %f", &at.x, &at.y, &at.z, &yaw_degrees);
		if (unit_index == NONE || words < 3)
			return FALSE;
		/* (stood on the ground under the spot, facing yaw: the look turned
		with him) */
		if (forge_skirmish_ground(at.x, at.y, at.z, &ground))
			at = ground;
		at.z += 0.6f;
		object_set_position(unit_index, &at, NULL, NULL);
		if (words == 4)
		{
			real_vector3d forward;

			forward.i = (real)cos(yaw_degrees * 3.14159265f / 180.f);
			forward.j = (real)sin(yaw_degrees * 3.14159265f / 180.f);
			forward.k = 0.f;
			player_control_set_facing(0, &forward);
		}
		return TRUE;
	}
	/* "overview": the camera over the middle of the control points (none: of
	the map's ground), as far out as it goes, looking from the player's base
	toward the enemy's */
	if (!strcmp(word, "overview"))
	{
		real_point3d const *from = &forge_skirmish.bases[_skirmish_side_player];
		real_point3d const *to = &forge_skirmish.bases[_skirmish_side_enemy];
		real_point2d center;
		real half;

		if (!forge_skirmish_minimap_frame(&center, &half))
			return FALSE;
		forge_skirmish.focus.x = center.x;
		forge_skirmish.focus.y = center.y;
		forge_skirmish.focus.z = (from->z + to->z) * 0.5f;
		/* (with control points: over their middle, so all of them show) */
		if (forge_skirmish.point_count)
		{
			short index;

			forge_skirmish.focus.x = forge_skirmish.focus.y = forge_skirmish.focus.z = 0.f;
			for (index = 0; index < forge_skirmish.point_count; index++)
			{
				forge_skirmish.focus.x += forge_skirmish.points[index].position.x / (real)forge_skirmish.point_count;
				forge_skirmish.focus.y += forge_skirmish.points[index].position.y / (real)forge_skirmish.point_count;
				forge_skirmish.focus.z += forge_skirmish.points[index].position.z / (real)forge_skirmish.point_count;
			}
		}
		forge_skirmish.yaw = arctangent(to->y - from->y, to->x - from->x);
		/* (the points' spread across the wide screen: turned a quarter when
		they spread more along the look than across it) */
		{
			real along = 0.f, across = 0.f;
			short index;

			for (index = 0; index < forge_skirmish.point_count; index++)
			{
				real dx = forge_skirmish.points[index].position.x - forge_skirmish.focus.x;
				real dy = forge_skirmish.points[index].position.y - forge_skirmish.focus.y;

				along = MAX(along, (real)fabs(dx * cosine(forge_skirmish.yaw) + dy * sine(forge_skirmish.yaw)));
				across = MAX(across, (real)fabs(-dx * sine(forge_skirmish.yaw) + dy * cosine(forge_skirmish.yaw)));
			}
			if (along > across)
				forge_skirmish.yaw += 1.5707963f;
		}
		forge_skirmish.distance = SKIRMISH_CAMERA_FAR;
		/* (from the side the level leaves the camera its distance: Sidewinder's
		ridge stands between its points' middle and a camera south of it; the
		look turned half round first, then a quarter either way) */
		{
			static real const turns[4] = { 0.f, 3.14159265f, 1.5707963f, -1.5707963f };
			real down = SKIRMISH_CAMERA_PITCH_FAR, best = -1.f, best_yaw = forge_skirmish.yaw;
			short turn;

			for (turn = 0; turn < 4 && best < 0.9f; turn++)
			{
				real yaw = forge_skirmish.yaw + turns[turn], clear = 1.f;
				struct collision_result collision;
				real_point3d from = forge_skirmish.focus;
				real_vector3d reach;

				from.z += 0.5f;
				reach.i = -cosine(yaw) * cosine(down) * SKIRMISH_CAMERA_FAR;
				reach.j = -sine(yaw) * cosine(down) * SKIRMISH_CAMERA_FAR;
				reach.k = sine(down) * SKIRMISH_CAMERA_FAR;
				if (collision_test_vector(FLAG(_collision_test_structure_bit), &from, &reach, NONE, &collision))
					clear = collision.t;
				if (clear > best)
				{
					best = clear;
					best_yaw = yaw;
				}
			}
			forge_skirmish.yaw = best_yaw;
		}
		return TRUE;
	}
	if (!strcmp(word, "view"))
	{
		forge_skirmish.view_toggle_pending = TRUE;
		return TRUE;
	}
	if (!strcmp(word, "select"))
	{
		if (!strcmp(rest, "all"))
			forge_skirmish_select_all();
		else if (!strcmp(rest, "none"))
			forge_skirmish_select_none();
		else if (!strcmp(rest, "next"))
			forge_skirmish_select_next();
		else if (atoi(rest) >= 1 && atoi(rest) <= forge_skirmish.squad_count)
			forge_skirmish_select_squad((short)(atoi(rest) - 1), FALSE);
		platform_log("skirmish: %d squads selected", (int)forge_skirmish_selected_count());
		return TRUE;
	}
	if (!strcmp(word, "order"))
	{
		char kind[16];
		char const *at = rest;
		real_point3d point;
		short order, index;
		boolean has_point;

		forge_word(&at, kind, sizeof(kind));
		for (order = 0; order < NUMBER_OF_SKIRMISH_ORDERS && _stricmp(kind, skirmish_order_names[order]); order++)
			;
		if (order >= NUMBER_OF_SKIRMISH_ORDERS)
		{
			console_warning("forge skirmish order hold|move|attack|follow [x y z]");
			return FALSE;
		}
		has_point = sscanf(at, "%f %f %f", &point.x, &point.y, &point.z) == 3;
		for (index = 0; index < forge_skirmish.squad_count; index++)
		{
			if (forge_skirmish.squads[index].selected)
				forge_skirmish_order(index, order, has_point ? &point : NULL);
		}
		return TRUE;
	}
	if (!strcmp(word, "click") || !strcmp(word, "right"))
	{
		int x0 = 0, y0 = 0, x1, y1;
		int count = sscanf(rest, "%d %d %d %d", &x0, &y0, &x1, &y1);
		short hud_which;

		if (count < 2)
			return FALSE;
		if (count < 4)
		{
			x1 = x0;
			y1 = y0;
		}
		if (!strcmp(word, "right"))
		{
			forge_skirmish.order_pending = TRUE;
			forge_skirmish.order_x = (short)x0;
			forge_skirmish.order_y = (short)y0;
		}
		else if (count < 4 && forge_skirmish_hud_at((short)x0, (short)y0, &hud_which) != _skirmish_hud_none)
		{
			/* (on the HUD: a card, the minimap, a button, the map overlay) */
			forge_skirmish.hud_pending = TRUE;
			forge_skirmish.hud_x = (short)x0;
			forge_skirmish.hud_y = (short)y0;
		}
		else
		{
			forge_skirmish.select_pending = TRUE;
			forge_skirmish.select_x0 = (short)x0;
			forge_skirmish.select_y0 = (short)y0;
			forge_skirmish.select_x1 = (short)x1;
			forge_skirmish.select_y1 = (short)y1;
			forge_skirmish.select_add = FALSE;
		}
		return TRUE;
	}
	/* "possess [squad]": the selected squad's (or that squad's) character
	nearest the camera's spot taken; "release": given back */
	if (!strcmp(word, "possess"))
	{
		short squad_index;
		long target;

		if (atoi(rest) >= 1 && atoi(rest) <= forge_skirmish.squad_count)
			forge_skirmish_select_squad((short)(atoi(rest) - 1), FALSE);
		target = forge_skirmish_possess_target(&squad_index);
		return forge_skirmish_possess(target, squad_index);
	}
	/* "reach [seconds]": each side's first squad sent from its home to each
	control point in turn, given that long to get there (90 s), sent home
	after; "skirmish: reach: done" logged at the end (the tests') */
	if (!strcmp(word, "reach"))
	{
		short side, point_index;

		short only = strstr(rest, "player") ? _skirmish_side_player : strstr(rest, "enemy") ? _skirmish_side_enemy : NONE;

		forge_skirmish.reach_job_count = 0;
		for (side = 0; side < NUMBER_OF_SKIRMISH_SIDES; side++)
		{
			short squad_index;

			if (only != NONE && side != only)
				continue;
			for (squad_index = 0; squad_index < forge_skirmish.squad_count &&
				(forge_skirmish.squads[squad_index].side != side || !forge_skirmish_squad_alive(&forge_skirmish.squads[squad_index]));
				squad_index++)
				;
			if (squad_index >= forge_skirmish.squad_count)
				continue;
			for (point_index = 0; point_index < forge_skirmish.point_count; point_index++)
			{
				forge_skirmish.reach_jobs[forge_skirmish.reach_job_count].squad_index = squad_index;
				forge_skirmish.reach_jobs[forge_skirmish.reach_job_count].point_index = point_index;
				forge_skirmish.reach_job_count++;
			}
		}
		if (!forge_skirmish.reach_job_count)
			return FALSE;
		/* (a side alone: every other squad, and its vehicle, taken away) */
		if (only != NONE)
		{
			short squad_index;

			skirmish_reach_alone = TRUE;
			for (squad_index = 0; squad_index < forge_skirmish.squad_count; squad_index++)
			{
				struct skirmish_squad *squad = &forge_skirmish.squads[squad_index];
				short member;

				if (squad_index == forge_skirmish.reach_jobs[0].squad_index)
					continue;
				for (member = 0; member <= squad->member_count; member++)
				{
					long id = member < squad->member_count ? squad->member_ids[member] : squad->vehicle_id;
					long unit_index = id != NONE ? forge_skirmish_member_unit(id) : NONE;

					if (unit_index != NONE)
						object_delete(unit_index);
				}
			}
			platform_log("skirmish: reach: the %s's first squad alone, the others taken away", skirmish_side_names[only]);
		}
		forge_skirmish.reach_limit = (long)((atof(rest) > 0.0 ? atof(rest) : 90.0) * TICKS_PER_SECOND);
		forge_skirmish.reach_job = 0;
		forge_skirmish.reach_arrived = 0;
		forge_skirmish.reach_active = TRUE;
		forge_skirmish_reach_start();
		return TRUE;
	}
	if (!strcmp(word, "release"))
	{
		forge_skirmish_release("Back to the Spartan");
		return TRUE;
	}
	if (!strcmp(word, "log"))
	{
		short index;

		if (forge_skirmish.possessing)
		{
			platform_log("skirmish: possessing #%ld of %s (player unit %ld, the Spartan %ld)", forge_skirmish.possessed_id,
				forge_skirmish.squads[forge_skirmish.possessed_squad].name, forge_skirmish_player_unit(), forge_skirmish.spartan_unit);
		}

		forge_skirmish_cover_log(TRUE);
		platform_log("skirmish: %s view, camera over %.1f %.1f %.1f yaw %.2f distance %.1f; %d units on screen; %ld orders given",
			forge_skirmish.commander ? "commander" : "first person", forge_skirmish.focus.x, forge_skirmish.focus.y,
			forge_skirmish.focus.z, forge_skirmish.yaw, forge_skirmish.distance, (int)forge_skirmish.shown_count,
			forge_skirmish.orders_given);
		for (index = 0; index < forge_skirmish.squad_count; index++)
		{
			struct skirmish_squad const *squad = &forge_skirmish.squads[index];
			real_point3d center = { 0.f, 0.f, 0.f };

			forge_skirmish_squad_center(squad, &center);
			{
				long unit_index = forge_skirmish_member_unit(squad->member_ids[0]);
				long actor_index = unit_index != NONE ? forge_ai_actor(unit_index) : NONE;

				if (actor_index != NONE)
				{
					struct actor_datum *actor = actor_get(actor_index);

					struct forge_ai_mover const *mover = forge_ai_mover_of_actor(actor_index);

					platform_log("skirmish: %d's first: actor active %d dormant %d, surface %ld, action %d, destination %d, target prop %ld",
						(int)index + 1, (int)actor->meta.active, (int)actor->meta.dormant, actor->input.pathfinding_surface_index,
						(int)actor->state.action, (int)actor->orders.move.destination.destination_type, actor->target.target_prop_index);
					platform_log("skirmish: %d's first: path valid %d steps %d at %d, at destination %d, moving %d complete %d thwarted %d, distance %.1f, velocity %.2f",
						(int)index + 1, (int)actor->control.path.path.valid, (int)actor->control.path.path.step_count,
						(int)actor->control.path.path.step_index, (int)actor->control.path.at_destination, (int)actor->control.moving,
						(int)actor->control.movement_complete, (int)actor->control.movement_thwarted, actor->control.path.destination_distance,
						magnitude3d(&object_get(unit_index)->object.translational_velocity));
					if (mover)
					{
						platform_log("skirmish: %d's first: goal %s at %.1f %.1f %.1f (surface %ld), moves %ld failed %ld, wait %ld blocked %ld now %ld",
							(int)index + 1, forge_ai_goal_log_names[mover->goal_kind], mover->goal.x, mover->goal.y, mover->goal.z,
							mover->goal_surface_index, mover->moves, mover->moves_failed, mover->wait_until, mover->blocked_until,
							game_time_get());
					}
				}
			}
			/* (each of its members: where, riding or not, what its AI does) */
			{
				short member;

				for (member = 0; member < squad->member_count; member++)
				{
					long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);
					long actor_index = unit_index != NONE ? forge_ai_actor(unit_index) : NONE;
					struct forge_ai_mover const *mover = actor_index != NONE ? forge_ai_mover_of_actor(actor_index) : NULL;
					real_point3d at;

					if (unit_index == NONE)
						continue;
					object_get_origin(unit_index, &at);
					platform_log("skirmish: %d's #%ld: at %.1f %.1f %.1f%s, action %d, destination %d, goal %s, sent to a vehicle %d", (int)index + 1,
						squad->member_ids[member], at.x, at.y, at.z, object_get(unit_index)->object.parent_object_index != NONE ? " (riding)" : "",
						actor_index != NONE ? (int)actor_get(actor_index)->state.action : -1,
						actor_index != NONE ? (int)actor_get(actor_index)->orders.move.destination.destination_type : -1,
						mover ? forge_ai_goal_log_names[mover->goal_kind] : "none", mover ? (int)(mover->vehicle_index != NONE) : 0);
				}
			}
			platform_log("skirmish: %d %s %s%s: %d/%d alive at %.1f %.1f %.1f, %s at %.1f %.1f %.1f", (int)index + 1,
				skirmish_side_names[squad->side], squad->name, squad->selected ? " (selected)" : "",
				(int)forge_skirmish_squad_alive(squad), (int)squad->member_count, center.x, center.y, center.z,
				skirmish_order_names[squad->order], squad->order_point.x, squad->order_point.y, squad->order_point.z);
		}
		for (index = 0; index < forge_skirmish.point_count; index++)
		{
			struct skirmish_point const *point = &forge_skirmish.points[index];

			platform_log("skirmish: point %c at %.1f %.1f %.1f: %s, hold %.2f, %d of the player's and %d of the enemy's in it",
				(char)('A' + index), point->position.x, point->position.y, point->position.z,
				point->owner == NONE ? "neutral" : skirmish_side_names[point->owner], point->control, (int)point->present[0],
				(int)point->present[1]);
		}
		platform_log("skirmish: reinforcements left: %d for the player, %d for the enemy", (int)forge_skirmish.tickets[0],
			(int)forge_skirmish.tickets[1]);
		for (index = 0; index < forge_skirmish.shown_count; index++)
		{
			platform_log("skirmish: shown %d: squad %d at %.0f %.0f", (int)index, (int)forge_skirmish.shown[index].squad_index + 1,
				forge_skirmish.shown[index].x, forge_skirmish.shown[index].y);
		}
		return TRUE;
	}
	console_warning("forge skirmish: no \"%s\"", word);
	return FALSE;
}

/* ---------- public code */

char const *forge_skirmish_faction_name(
	short faction)
{
	return faction >= 0 && faction < NUMBER_OF_FORGE_SKIRMISH_FACTIONS ? skirmish_factions[faction].name : "";
}

char const *forge_skirmish_difficulty_name(
	short difficulty)
{
	return difficulty >= 0 && difficulty < NUMBER_OF_FORGE_SKIRMISH_DIFFICULTIES ? skirmish_difficulty_names[difficulty] : "";
}

char const *forge_skirmish_reinforcements_name(
	short reinforcements)
{
	return reinforcements >= 0 && reinforcements < FORGE_SKIRMISH_REINFORCEMENT_CHOICES ? skirmish_tickets_names[reinforcements] : "";
}

boolean forge_skirmish_map_playable(
	short map_index)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];

	if (map_index < 0 || map_index >= forge_map_count())
		return FALSE;
	if (!forge_maps[map_index].campaign)
		return TRUE;
	/* (a mission has no teams' bases: its built-in layout's, or a saved one
	with both armies' bases) */
	if (forge_store_text_read(forge_map_short(map_index), SKIRMISH_LAYOUT_FILE, text, sizeof(text)) >= 0)
		return strstr(text, "base player") && strstr(text, "base enemy");
	return forge_skirmish_layout_builtin(forge_map_short(map_index)) != NULL;
}

boolean forge_skirmish_start(
	short map_index,
	struct forge_skirmish_setup const *setup,
	char *why,
	int why_size)
{
	struct game_variant variant;
	static wchar_t const name[] = L"Skirmish";

	if (!forge_skirmish_map_playable(map_index))
	{
		snprintf(why, (size_t)why_size, "%s", "Skirmish is played on the multiplayer maps, and the missions with a Skirmish layout.");
		return FALSE;
	}
	if (setup->reinforcements < 0 || setup->reinforcements >= FORGE_SKIRMISH_REINFORCEMENT_CHOICES || setup->vehicles < 0 ||
		setup->vehicles > FORGE_SKIRMISH_MAXIMUM_VEHICLES || setup->points < FORGE_SKIRMISH_POINTS_AUTO || setup->points > FORGE_SKIRMISH_MAXIMUM_POINTS ||
		setup->ally < 0 || setup->ally >= NUMBER_OF_FORGE_SKIRMISH_FACTIONS || setup->enemy < 0 ||
		setup->enemy >= NUMBER_OF_FORGE_SKIRMISH_FACTIONS || setup->difficulty < 0 ||
		setup->difficulty >= NUMBER_OF_FORGE_SKIRMISH_DIFFICULTIES)
	{
		snprintf(why, (size_t)why_size, "%s", "no such army or difficulty");
		return FALSE;
	}
	forge_skirmish.setup = *setup;
	forge_skirmish.setup.squads = (short)PIN(setup->squads > 0 ? setup->squads : SKIRMISH_DEFAULT_SQUADS, 1,
		FORGE_SKIRMISH_MAXIMUM_SQUADS_A_SIDE);
	forge_globals.variant_pending = FALSE;
	forge_globals.variant_title[0] = 0;
	forge_globals.variant_file[0] = 0;
	build_game_variant_team_slayer(&variant);
	csmemset(variant.human_readable_game_description, 0, sizeof(variant.human_readable_game_description));
	csmemcpy(variant.human_readable_game_description, name, sizeof(name));
	variant.universal_variant.score_to_win = 999;
	forge_skirmish.requested = TRUE;
	forge_game_ask(map_index, &variant, TRUE);
	platform_log("skirmish: a Skirmish game of %s asked for: %d squads a side, %s against %s, %s", forge_maps[map_index].path,
		(int)forge_skirmish.setup.squads, skirmish_factions[setup->ally].name, skirmish_factions[setup->enemy].name,
		skirmish_difficulty_names[setup->difficulty]);
	return TRUE;
}

boolean forge_skirmish_commander(
	void)
{
	return forge_skirmish.active && forge_skirmish.commander;
}

void forge_skirmish_command_keys(
	unsigned int held)
{
	unsigned int pressed;

	if (!forge_skirmish_commander())
		return;
	forge_skirmish.held_before = forge_skirmish.held;
	forge_skirmish.held = held;
	/* (what was held as the screen opened counts once let go of) */
	pressed = forge_skirmish.held_before == 0xFFFFFFFF ? 0 : held & ~forge_skirmish.held_before;
	if (forge_skirmish.held_before == 0xFFFFFFFF && held)
		forge_skirmish.held = 0xFFFFFFFF;
	if (pressed & GUIDE_INPUT_X)
		forge_skirmish.view_toggle_pending = TRUE;
	if (pressed & GUIDE_INPUT_Y)
		forge_skirmish_select_next();
	if (pressed & GUIDE_INPUT_A)
		forge_skirmish_select_all();
	/* (B / Esc: the map overlay closed, else no squad selected) */
	if ((pressed & GUIDE_INPUT_B) && forge_skirmish.map_overlay)
		forge_skirmish.map_overlay = FALSE;
	else if (pressed & GUIDE_INPUT_B)
		forge_skirmish_select_none();
	/* (Back: the map overlay) */
	if (pressed & GUIDE_INPUT_BACK)
		forge_skirmish.map_overlay = !forge_skirmish.map_overlay;
	/* (Start: TAKE OVER, the selected squad's character) */
	if (pressed & GUIDE_INPUT_START)
		forge_skirmish.possess_pending = TRUE;
}

void forge_skirmish_command_pointer(
	struct halo_ui_pointer const *pointer)
{
	if (!forge_skirmish_commander())
		return;
	forge_skirmish.pointer_valid = TRUE;
	forge_skirmish.pointer_x = pointer->x;
	forge_skirmish.pointer_y = pointer->y;
	forge_skirmish.wheel = (signed char)PIN(forge_skirmish.wheel + pointer->wheel_steps, -8, 8);
	if (pointer->left_down && !forge_skirmish.left_was_down)
	{
		short which;

		forge_skirmish.hud_press = forge_skirmish_hud_at(pointer->x, pointer->y, &which);
		forge_skirmish.dragging = forge_skirmish.hud_press == _skirmish_hud_none;
		forge_skirmish.drag_x0 = pointer->x;
		forge_skirmish.drag_y0 = pointer->y;
	}
	if (!pointer->left_down && (forge_skirmish.left_was_down || pointer->left_clicks) && forge_skirmish.hud_press)
	{
		forge_skirmish.hud_pending = TRUE;
		forge_skirmish.hud_x = forge_skirmish.left_was_down ? forge_skirmish.drag_x0 : pointer->click_x;
		forge_skirmish.hud_y = forge_skirmish.left_was_down ? forge_skirmish.drag_y0 : pointer->click_y;
		forge_skirmish.hud_press = _skirmish_hud_none;
		forge_skirmish.dragging = FALSE;
	}
	else if (!pointer->left_down && !forge_skirmish.left_was_down && pointer->left_clicks)
	{
		short which;

		/* (a click too quick for a press to be seen: the HUD's, or the world's) */
		if (forge_skirmish_hud_at(pointer->click_x, pointer->click_y, &which) != _skirmish_hud_none)
		{
			forge_skirmish.hud_pending = TRUE;
			forge_skirmish.hud_x = pointer->click_x;
			forge_skirmish.hud_y = pointer->click_y;
		}
		else
		{
			forge_skirmish.select_pending = TRUE;
			forge_skirmish.select_x0 = forge_skirmish.select_x1 = pointer->click_x;
			forge_skirmish.select_y0 = forge_skirmish.select_y1 = pointer->click_y;
			forge_skirmish.select_add = FALSE;
		}
	}
	else if (!pointer->left_down && forge_skirmish.left_was_down)
	{
		forge_skirmish.select_pending = TRUE;
		forge_skirmish.select_x0 = forge_skirmish.dragging ? forge_skirmish.drag_x0 : pointer->click_x;
		forge_skirmish.select_y0 = forge_skirmish.dragging ? forge_skirmish.drag_y0 : pointer->click_y;
		forge_skirmish.select_x1 = forge_skirmish.left_was_down ? pointer->x : pointer->click_x;
		forge_skirmish.select_y1 = forge_skirmish.left_was_down ? pointer->y : pointer->click_y;
		forge_skirmish.select_add = FALSE;
		forge_skirmish.dragging = FALSE;
	}
	forge_skirmish.left_was_down = pointer->left_down != 0;
	if (pointer->right_clicks)
	{
		forge_skirmish.order_pending = TRUE;
		forge_skirmish.order_x = pointer->x;
		forge_skirmish.order_y = pointer->y;
	}
}

void forge_skirmish_view_get(
	struct forge_skirmish_view *view)
{
	short index;

	csmemset(view, 0, sizeof(*view));
	view->commander = forge_skirmish_commander();
	if (!forge_skirmish.active)
		return;
	view->map_overlay = forge_skirmish.map_overlay && view->commander;
	view->picture = forge_topdown_turned(&view->picture_side, &view->picture_serial);
	view->placed = forge_skirmish.placed;
	for (index = 0; index < forge_skirmish.squad_count && view->squad_count < FORGE_SKIRMISH_VIEW_SQUADS; index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[index];
		struct forge_skirmish_view_squad *shown = &view->squads[view->squad_count++];
		short alive = forge_skirmish_squad_alive(squad);

		shown->enemy = squad->side == _skirmish_side_enemy;
		shown->selected = squad->selected;
		shown->alive = alive;
		shown->total = squad->member_count;
		snprintf(shown->name, sizeof(shown->name), "%s", squad->name);
		snprintf(shown->order, sizeof(shown->order), "%s", skirmish_order_names[squad->order]);
		if (squad->vehicle_id != NONE && forge_skirmish_member_unit(squad->vehicle_id) != NONE)
			snprintf(shown->vehicle, sizeof(shown->vehicle), "%s", skirmish_factions[squad->faction].vehicle_name);
		view->alive[shown->enemy ? 1 : 0] += alive;
	}
	view->pointer_valid = forge_skirmish.pointer_valid;
	view->pointer_x = forge_skirmish.pointer_x;
	view->pointer_y = forge_skirmish.pointer_y;
	view->dragging = forge_skirmish.dragging;
	view->drag_x0 = forge_skirmish.drag_x0;
	view->drag_y0 = forge_skirmish.drag_y0;
	view->hover_enemy = FALSE;
	if (forge_skirmish.pointer_valid)
	{
		struct skirmish_shown const *shown = forge_skirmish_shown_at((real)forge_skirmish.pointer_x, (real)forge_skirmish.pointer_y);

		view->hover_enemy = shown && forge_skirmish.squads[shown->squad_index].side == _skirmish_side_enemy;
	}
	if (forge_skirmish.notice[0] && system_milliseconds() < forge_skirmish.notice_until)
		snprintf(view->notice, sizeof(view->notice), "%s", forge_skirmish.notice);
	view->right_order = forge_skirmish.right_order;
	view->tickets[0] = forge_skirmish.tickets[0];
	view->tickets[1] = forge_skirmish.tickets[1];
	view->wave_seconds = forge_skirmish.result ? 0 :
		(short)MAX(0, (forge_skirmish.wave_tick - game_time_get()) / TICKS_PER_SECOND);
	view->result = forge_skirmish.result;
	view->possessing = forge_skirmish.possessing;
	/* (the control points: on the minimap, on the screen, their holds) */
	for (index = 0; index < forge_skirmish.point_count && index < FORGE_SKIRMISH_MAXIMUM_POINTS; index++)
	{
		struct skirmish_point const *point = &forge_skirmish.points[index];
		struct forge_skirmish_view_point *shown = &view->points[view->point_count++];
		real_point3d over = point->position;
		real x, y;

		shown->owner = point->owner == NONE ? 0 : point->owner == _skirmish_side_player ? 1 : 2;
		shown->control = (float)point->control;
		shown->contested = point->present[0] && point->present[1];
		forge_skirmish_to_minimap(&point->position, &shown->map_x, &shown->map_y);
		/* (first person: the badge over the point, at a head's height) */
		if (!forge_skirmish.commander)
			over.z += 2.f;
		if (forge_skirmish.view_valid && forge_skirmish_world_to_menu(&over, &x, &y))
		{
			shown->on_screen = TRUE;
			shown->x = (float)x;
			shown->y = (float)y;
		}
		view->points_held[0] += point->owner == _skirmish_side_player;
		view->points_held[1] += point->owner == _skirmish_side_enemy;
	}
	/* (the units: on the screen where they were drawn, on the minimap where
	they stand) */
	for (index = 0; index < forge_skirmish.squad_count; index++)
	{
		struct skirmish_squad const *squad = &forge_skirmish.squads[index];
		short member;

		for (member = 0; member < squad->member_count && view->unit_count < FORGE_SKIRMISH_VIEW_UNITS; member++)
		{
			long unit_index = forge_skirmish_member_unit(squad->member_ids[member]);
			struct forge_skirmish_view_unit *unit;
			struct object_datum *object;
			real_point3d origin;
			short shown;

			if (unit_index == NONE)
				continue;
			object = object_get(unit_index);
			unit = &view->units[view->unit_count++];
			unit->enemy = squad->side == _skirmish_side_enemy;
			unit->selected = squad->selected;
			unit->health = (float)PIN(object->object.body_vitality, 0.f, 1.f);
			unit->shield = object->object.maximum_shield_vitality > 0.f ? (float)PIN(object->object.shield_vitality, 0.f, 1.f) : -1.f;
			object_get_origin(unit_index, &origin);
			forge_skirmish_to_minimap(&origin, &unit->map_x, &unit->map_y);
			for (shown = 0; shown < forge_skirmish.shown_count; shown++)
			{
				if (forge_skirmish.shown[shown].object_index == unit_index)
				{
					unit->on_screen = TRUE;
					unit->x = (float)forge_skirmish.shown[shown].x;
					unit->y = (float)forge_skirmish.shown[shown].y;
					break;
				}
			}
		}
	}
	for (index = 0; index < NUMBER_OF_SKIRMISH_SIDES; index++)
		forge_skirmish_to_minimap(&forge_skirmish.bases[index], &view->base_x[index], &view->base_y[index]);
	forge_skirmish_to_minimap(&forge_skirmish.focus, &view->focus_x, &view->focus_y);
}

/* (forge_draw) the Spartan's view of a Skirmish game: the squads along the
left and the quick order's prompt; TRUE when it is drawn */
static boolean forge_skirmish_draw_first_person(
	void)
{
	struct forge_skirmish_view view;

	if (!forge_skirmish.active || !forge_skirmish.placed || forge_skirmish.commander || game_time_get_paused() ||
		ui_widgets_take_input())
	{
		return FALSE;
	}
	forge_skirmish_view_get(&view);
	forge_menu_skirmish_strip(&view);
	return TRUE;
}

void forge_skirmish_layout_text(
	char *text,
	int size)
{
	char const *map = forge_skirmish_layout_map();
	char saved[8];

	snprintf(text, (size_t)size, "%d points, %d bases, %d rally, %d blockers, %d objects%s",
		forge_skirmish_layout_count(_forge_spawn_skirmish_point), forge_skirmish_layout_count(_forge_spawn_skirmish_base),
		forge_skirmish_layout_count(_forge_spawn_skirmish_rally), forge_skirmish_layout_count(_forge_spawn_skirmish_blocker),
		(int)forge_skirmish_objects_count(), map[0] && forge_store_text_read(map, SKIRMISH_LAYOUT_FILE, saved, sizeof(saved)) >= 0 ? " (a file is saved)" :
		" (none saved: built-in)");
}
