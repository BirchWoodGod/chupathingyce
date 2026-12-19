# B7: older Halo 2 decomp-based rules still switched on by default

Tree read: `birchwood-all` at `bb75fff18`. Starting inventory: the provenance audit of 2026-12-14 (made on
`4194a3b68`), checked against this tree. Paths without a directory are under `port/linux/game/halo2/`.

## Result in short

- **146 ledger rules are on by default.** They are the rules the code itself marks `TO RE-DERIVE`: 151 IDs in
  all, less 4 that are opt-in and off (AI-14, LIT-2, VBO-1, VBO-2) and 1 already re-derived from the maps (AI-42).
- **Sources.** 138 of the 146 came from halo2-decompiled (AI-25 from that and the tag-test code both). 4 came
  from the tag-test code alone (AI-38..AI-41, read from a disassembly of the H2EK's tag test program). BLM-1,
  BLM-2 and ANM-1 came from MCC's `halo2.dll` (BLM-1 also from the H2EK's `sapien.exe`). RND-1 is cited "to the
  Xbox's code".
- **Outside the ledger, also on by default:** 5 rules still cited to `halo2.dll` code addresses, 2 to the tag-test
  code (skulls, chapter title box), and 2 to halo2-decompiled with no ledger ID (the unsuspecting test, the barrel
  recovery). They are in "Outside the ledger" below.
- **Nothing changed since the audit.** `4194a3b68..bb75fff18` adds no ledger entry, removes none, and adds no new
  decompilation, `halo2.dll` or tag-test citation.
- **Partly re-derived already** (retail Xbox in xemu, h2-game round 1): DMG-1 (four weapons on a Spartan shield),
  DMG-2, DMG-3, PRJ-4 (the parent's damage), RUL-9 (2-player game). They stay in the
  table with a note.
- **Opt-in and off, so not counted:** the libh2d comparison build (`configure.py --h2-decomp`, default false;
  `#if defined(HALO_H2_DECOMP)` blocks; run-time `HALO_H2_DECOMP_LEAVES`, `HALO_H2_DECOMP_ORACLE`), and the four
  rules named above.

## How to read the tables

- **Rule**: the ledger's own wording, shortened to the rule (the "Observe:" part is left in the source file).
- **Source**: what the comment cited before round 10 removed the citations (commits `2e17ced32`, `a1adfc18d`,
  `86c9f595a`, `5fd151df9`, all 2026-12-07). Read from those commits' removed lines. File names such as
  `unknown_2003a0.cpp` and the function addresses are halo2-decompiled's own names (retail Xbox addresses).
  The match is per diff hunk: where one hunk rewrote a comment covering several rules, a rule can list a
  neighbour's file as well. "file not named" means the removed comment said "the decompilation" without a file; for AI-32, AI-34,
  AI-36 and AI-37 no citation was found in the removed lines at all, and the source is taken from the file
  header's own statement that its rules came from Halo 2 decompilations.
- **file:line**: the ledger entry in the file's header, then the code sites that carry the ID.
- **Switch**: an environment switch that turns the rule off (or, where marked, on). "(set)" means any value.
  "none" means the rule cannot be turned off without a code change. Switches were read from the code next to
  each rule; none was run.

## The ledger, by unit

### AI: AI (h2_ai.c)

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| AI-1 | squad counts by difficulty (easy/normal the normal count, heroic the mean, legendary the insane one) | halo2-decompiled (unknown_2003a0.cpp) | h2_ai.c:45 (ledger); h2_ai.c:2241, h2_ai.c:5288 | none |
| AI-2 | starting location priority ("always place" 100, else the seat type; ties random, freed when all were taken) | halo2-decompiled (unknown_2003a0.cpp) | h2_ai.c:48 (ledger); h2_ai.c:2466, h2_ai.c:5287 | none |
| AI-3 | order endings each 2 s (the last ending that holds wins; its delay counts down and then gives the order whatever the triggers do; latching triggers; AND/OR) | halo2-decompiled (unknown_2003a0.cpp; unknown_290e20.cpp) | h2_ai.c:51 (ledger); h2_ai.c:2430, h2_ai.c:2494, h2_ai.c:2524, h2_ai.c:13440, h2_ai.c:13527, ... | none |
| AI-4 | ai_disposable (the 25 m / 10 s rule, the model's disappear distance, the PVS sight test, once a second, new actors not disposable) | halo2-decompiled (ai.cpp; unknown_0b8ca0.cpp; unknown_26b230.cpp; unknown_272b70.cpp) | h2_ai.c:55 (ledger); h2_ai.c:2498, h2_ai.c:3097, h2_ai.c:5376, h2_ai.c:8442, h2_ai.c:8473, ... | none |
| AI-5 | a squad's secondary areas and its trigger | halo2-decompiled (unknown_2003a0.cpp) | h2_ai.c:58 (ledger); h2_ai.c:2585, h2_ai.c:10562, h2_ai.c:13681 | none |
| AI-6 | berserk (the charge's "berserk whenever charge"; the last Brute of a squad) | halo2-decompiled (unknown_1a9b50.cpp) | h2_ai.c:60 (ledger); h2_ai.c:10971, h2_ai.c:16742 | none |
| AI-7 | a starting location's ai index names its first placed actor (the counts, ai_erase, ai_kill, ai_vehicle_exit, ai_migrate on it alone) | halo2-decompiled (unknown_272b70.cpp) | h2_ai.c:63 (ledger); h2_ai.c:4928, h2_ai.c:4941, h2_ai.c:5731, h2_ai.c:6164, h2_ai.c:6533 | none |
| AI-8 | ai_erase deletes the squad's vehicles but one a player is in | halo2-decompiled (unknown_272b70.cpp) | h2_ai.c:66 (ledger); h2_ai.c:5207, h2_ai.c:6129 | none |
| AI-9 | a squad's strength over its actor count, the dead kept | halo2-decompiled (unknown_2003a0.cpp; unknown_272b70.cpp) | h2_ai.c:68 (ledger); h2_ai.c:2505, h2_ai.c:5798, h2_ai.c:13352 | none |
| AI-10 | the order time (written at every order given) | halo2-decompiled (unknown_2003a0.cpp) | h2_ai.c:70 (ledger); h2_ai.c:6470, h2_ai.c:13366 | none |
| AI-11 | command scripts (HALO_H2_CS_IN_ACTOR, off by default; their overrides all clear at the start; facing and aiming apart; cs_shoot's engagement) | halo2-decompiled (actor_behavior_x87.cpp; hs_scheduler.cpp; unknown_1e3920.cpp; unknown_257d00.cpp; ...; functions 0x1fc7e0, 0x1fee20, 0x257d80, 0x258660, ...) | h2_ai.c:72 (ledger); h2_ai.c:2400, h2_ai.c:6753, h2_ai.c:6772, h2_ai.c:7253, h2_ai.c:7278, ... | the "run in the actor's update" part is opt-in, off: `HALO_H2_CS_IN_ACTOR=1`. The rest is on; `HALO_H2_CS_FACE_OVER_AIM`, `HALO_H2_CS_SHOOT_DELAYED` (set) give the older behaviour |
| AI-12 | "fighting" (status above alert, fresh within 20 s) | halo2-decompiled (actors_sse.cpp; unknown_2003a0.cpp) | h2_ai.c:76 (ledger); h2_ai.c:6892 | none |
| AI-13 | cs_abort_on_* tests and the Force combat status floor | halo2-decompiled (unknown_257d00.cpp; functions 0x258660, 0x2662f0) | h2_ai.c:78 (ledger); h2_ai.c:6833, h2_ai.c:6881, h2_ai.c:7036, h2_ai.c:8927 | none |
| AI-14 | actor activation (HALO_H2_ACTOR_ACTIVATION, off by default) | halo2-decompiled (ai.cpp; unknown_1e3920.cpp; unknown_272b70.cpp) | h2_ai.c:80 (ledger); h2_ai.c:7146, h2_ai.c:7152, h2_ai.c:7194, h2_ai.c:7219, h2_ai.c:7352, ... | **off by default**: opt-in `HALO_H2_ACTOR_ACTIVATION=1` |
| AI-15 | cs_go_to ends on arrival or failure (pathfinding failsafe retries) | halo2-decompiled (unknown_257d00.cpp; unknown_29f5b0.cpp) | h2_ai.c:82 (ledger); h2_ai.c:7767 | none |
| AI-16 | cs_approach (within <distance>; beyond <max> not approached) | halo2-decompiled (unknown_272b70.cpp) | h2_ai.c:84 (ledger); h2_ai.c:14350 | none |
| AI-17 | a hop's ballistic launch (least speed + 0.03, vertical >= 1.2) | halo2-decompiled (unknown_1f5560.cpp) | h2_ai.c:85 (ledger); h2_ai.c:15701 | `HALO_H2_JUMP_LAUNCH_OLD=1` |
| AI-18 | the actor types' leaders (Grunt: Elite; Brute: Prophet) | halo2-decompiled (unknown_25d690.cpp) | h2_ai.c:87 (ledger); h2_ai.c:1542 | none |
| AI-19 | path settings and hop rules (hints from their own sector; walkable bit; step sectors; edge widths) | halo2-decompiled (path.cpp; unknown_1f9240.cpp) | h2_ai.c:88 (ledger); h2_ai.c:2643, h2_ai.c:2656, h2_ai.c:2692, h2_ai.c:4585, h2_ai.c:15473, ... | none |
| AI-20 | an object's AI point (body marker; head when looking) | halo2-decompiled (ai.cpp) | h2_ai.c:91 (ledger); h2_ai.c:7832, h2_ai.c:7839, h2_ai.c:7844 | `HALO_H2_CS_OBJECT_POINT_OLD`, `HALO_H2_CS_LOOK_BODY` (set) |
| AI-21 | cs_grenade, cs_set_behavior, cs_deploy_turret's steps | halo2-decompiled (unknown_1c10a0.cpp; functions 0x1c1160, 0x258cf0, 0x259430) | h2_ai.c:93 (ledger); h2_ai.c:8666, h2_ai.c:8729, h2_ai.c:8765 | none |
| AI-22 | firing patterns at run time (the accuracy ramp's blend; no weapon entry fallback) | halo2-decompiled (unknown_1fc7e0.cpp; functions 0x1e5280, 0x1fc7e0) | h2_ai.c:94 (ledger); h2_ai.c:785, h2_ai.c:9246, h2_ai.c:9321 | none |
| AI-23 | which perception entry an actor sees with | halo2-decompiled (character_tag_accessors.cpp; functions 0x1e51a0) | h2_ai.c:96 (ledger); h2_ai.c:9493 | `HALO_H2_PERCEPTION_OLD` (set) |
| AI-24 | the shield glow's damage sum and decay (look observed: veins, not a white blob) | halo2-decompiled (damage.cpp) | h2_ai.c:97 (ledger); h2_ai.c:9585 | `HALO_H2_SHIELD_GLOW_OLD` (set) |
| AI-25 | ai_magically_see (5 s marks; awareness; remembered places) | halo2-decompiled (unknown_272b70.cpp; functions 0x25c230, 0x25c860, 0x25cca0, 0x25ccd0, ...) + tag-test code (disassembly of the H2EK tag test program; 0xa4f110, 0xa71260) | h2_ai.c:99 (ledger); h2_ai.c:9919 | `HALO_H2_MAGIC_SIGHT_OLD=1` |
| AI-26 | actors boarding the player's vehicle (12 wu, 24 for their squad, health 0.5) | halo2-decompiled (unknown_1b8c80.cpp; functions 0x1b9640, 0x1ba990) | h2_ai.c:101 (ledger); h2_ai.c:10699 | none |
| AI-27 | combat dialogue of a command script's actor (cs_enable_dialogue) | halo2-decompiled (unknown_20fe20.cpp) | h2_ai.c:103 (ledger); h2_ai.c:11048 | none |
| AI-28 | ai_scene and cs_switch | halo2-decompiled (unknown_290e20.cpp; functions 0x2768d0, 0x291b40) | h2_ai.c:104 (ledger); h2_ai.c:14132, h2_ai.c:14235 | none |
| AI-29 | the AI's human plane (thrust scale) | halo2-decompiled (vehicles.cpp; functions 0xf2360) | h2_ai.c:105 (ledger); h2_ai.c:16446, h2_ai.c:16464, h2_ai.c:16501, h2_ai.c:16513 | `HALO_H2_FLIER_LEVEL` (set; part of it) |
| AI-30 | major upgrades walked up the major character chain | halo2-decompiled (functions 0x1e0850) | h2_ai.c:106 (ledger); h2_ai.c:1224 | none |
| AI-31 | follow orders (each 2 s; 10 areas at most; positions out of the active areas let go) | halo2-decompiled (functions 0x203bf0, 0x204450) | h2_ai.c:107 (ledger); h2_ai.c:2432, h2_ai.c:2551, h2_ai.c:2552, h2_ai.c:10510, h2_ai.c:10543, ... | none |
| AI-32 | the AI globals' danger values' order (0x20..0x2C) | halo2-decompiled (file not named in the removed comment) | h2_ai.c:109 (ledger); h2_ai.c:4640 | none |
| AI-33 | actor vitality by difficulty (heroic half way) | halo2-decompiled (functions 0x1e04a0) | h2_ai.c:110 (ledger); h2_ai.c:9827 | none |
| AI-34 | clumps (6 wu, by team, a new one at the actor's own place) | halo2-decompiled (file not named in the removed comment) | h2_ai.c:111 (ledger); h2_ai.c:9905 | none |
| AI-35 | the leader-dead, peer-dead and scary-target retreats | halo2-decompiled (functions 0x1b52a0) | h2_ai.c:112 (ledger); h2_ai.c:10294, h2_ai.c:10471, h2_ai.c:13886, h2_ai.c:13942 | `HALO_H2_PERCEIVED_LEADER_DEATH` (set) |
| AI-36 | the Flood's infect impulse | halo2-decompiled (file not named in the removed comment) | h2_ai.c:113 (ledger); h2_ai.c:16139 | none |
| AI-37 | the grenade impulse at a target seen | halo2-decompiled (file not named in the removed comment) | h2_ai.c:114 (ledger); h2_ai.c:1850 | none |
| AI-38 | danger crouch (behaviour 0x31: crouch over the engage properties' crouch danger threshold, stand under the stand threshold; no engage properties in the chain, none; "disallow crouch", never) | tag-test code (disassembly of the H2EK tag test program; 0xa05800, 0xa20070, 0xa6d5c2) | h2_ai.c:115 (ledger); h2_ai.c:1605, h2_ai.c:17991, h2_ai.c:18032 | none |
| AI-39 | presearch (an orphaned target guarded for a time drawn between the character's presearch bounds, shared by the clump; ended early once the target is past the min certainty radius; none for a place only magically seen) | tag-test code (disassembly of the H2EK tag test program; 0xa175c0, 0xa18f80) | h2_ai.c:119 (ledger); h2_ai.c:10070, h2_ai.c:10129 | `HALO_H2_PRESEARCH=0` |
| AI-40 | a unit's scariness (its character's, or the AI globals' player scariness; plus its weapon's; plus berserk) | tag-test code (disassembly of the H2EK tag test program; 0xaa3a20) | h2_ai.c:123 (ledger); h2_ai.c:10379 | none |
| AI-41 | the scary target retreat (the threshold, the facing test - aim within 25 degrees or passing within 1.5 wu) | tag-test code (disassembly of the H2EK tag test program; 0xa22a40, 0xaa6500, 0xaa7da0) | h2_ai.c:125 (ledger); h2_ai.c:10407, h2_ai.c:10443 | none |
| AI-42 | the ai index *(re-derived from the maps (round 10); listed for completeness)* | halo2-decompiled (squads.cpp; unknown_272b70.cpp) | h2_ai.c:130 (ledger); h2_ai.h:38 | none |

### BIP: Bipeds

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| BIP-1 | a unit holds its weapon by the marker its biped's preferred gun node names where the weapon has it, else by its handle node (empty in every Halo 2 weapon: its origin) | halo2-decompiled (unit_object_type.cpp) | h2_biped.c:6 (ledger); h2_biped.c:5371 | `HALO_H2_WEAPON_GRIP_OLD` (set) |

### BUD: AI budget

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| BUD-1 | the perception slice: 5 actors a tick past a rotating cursor get the full prop status update (line of sight); others' prop timers keep growing, the focused prop sampled every tick | halo2-decompiled (unknown_1e3920.cpp) | h2_ai_budget.c:6 (ledger) | `HALO_H2_AI_BUDGET=0` |
| BUD-2 | the service slots: two counters per actor, +1 a tick, the slot given to the one beating the last tick's highest and 0.5 s; the first gates moves and firing position searches, the second the tracked props' re-picking | halo2-decompiled (file not named in the removed comment) | h2_ai_budget.c:11 (ledger); h2_ai_budget.c:123, h2_ai_budget.c:208, h2_ai_budget.h:19 | `HALO_H2_AI_BUDGET=0` |

### CIN: Cinematics / devices

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| CIN-1 | a device's track: the last track's root motion so far kept, its pose blended out over the new track's interpolation seconds (each node's local pose) | halo2-decompiled (devices.cpp; functions 0xba350) | h2_cinematics.c:6 (ledger); h2_cinematics.c:167, h2_cinematics.c:2779 | none |
| CIN-2 | a device's overlay (the Scarab's main gun opening, firing, closing): channel 1, its poses deltas over the track's - rotations multiplied, translations added (blend method 2) - at its own position | halo2-decompiled (devices.cpp; unknown_279d80.cpp) | h2_cinematics.c:11 (ledger); h2_cinematics.c:175, h2_cinematics.c:2921 | none |

### CMP: Campaign BSP switch

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| CMP-1 | the BSP switch for placed objects: an unparented placed object stays when its policy says so (its own BSP, the manual BSPs, any) or a player is in it; else a persistent kind (bipeds, vehicles, weapons, equipment, garbage, machines, controls, crates, creatures) is hidden and comes back when its BSP loads again | halo2-decompiled (unknown_0b7300.cpp) | h2_campaign.c:6 (ledger); h2_campaign.c:225, h2_campaign.c:254, h2_campaign.c:301, h2_campaign.c:313, h2_campaign.h:61 | `HALO_H2_BSP_HIDE_OLD` (set) |

### COL: Collision damage

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| COL-1 | the other object's blow: over a quarter of the fixed impulse, the other's share of the faster speed times its transfer scale times the larger impulse is a force (none when both are under 1.5 wu/s), the damage scale over the game acceleration limits, the other object (its driver) owning the damage | halo2-decompiled (unknown_1d96d0.cpp; unknown_1da550.cpp; functions 0x1da6d0, 0x1da9e0) | h2_collision_damage.c:6 (ledger); h2_collision_damage.c:516, h2_collision_damage.h:8, h2_vehicle_physics.h:214 | none |
| COL-2 | its own speed: faster than 4 wu/s and the larger impulse over the minimum absolute acceleration, the damage scale over the absolute limits | halo2-decompiled (functions 0x1da9e0) | h2_collision_damage.c:13 (ledger); h2_collision_damage.c:540, h2_vehicle_physics.h:216 | none |
| COL-3 | a crash is the ticks within 0.35 s of its first damage (the window a body's recent impulse is kept) | halo2-decompiled (unknown_1d96d0.cpp; functions 0x1d96d4) | h2_collision_damage.c:17 (ledger); h2_collision_damage.c:458 | `HALO_H2_CRASH_EACH_TICK=1` |
| COL-4 | each tick a body's largest contact impulse per mass against a fixed body and against a moving one (and that object), its speed taken from before the step | halo2-decompiled (unknown_1d96d0.cpp; unknown_1da550.cpp; functions 0x1da6d0, 0x1da9e0) | h2_collision_damage.c:20 (ledger); h2_collision_damage.c:66, h2_collision_damage.c:75, h2_collision_damage.c:500, h2_collision_damage.h:8 | none |

### DLG: Dialogue

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| DLG-1 | an actor in its retreat behaviour (flee, cower) says nothing under scream priority | halo2-decompiled (unknown_20fe20.cpp) | h2_dialogue.c:6 (ledger); h2_dialogue.c:1450 | `HALO_H2_RETREAT_SPEAKS=1` |

### DMG: Damage

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| DMG-1 | the damage table: a damage effect's damage groups' modifier for each of the struck material's two armors (general, specific), multiplied *(partly re-derived in xemu (BR, SMG, needle, plasma pistol on a Spartan shield))* | halo2-decompiled (damage.cpp; functions 0xd5bc0, 0xd5de0, 0xd6800, 0xd8cb0, ...) | h2_damage.c:6 (ledger); h2_damage.c:130, h2_damage.c:240, h2_damage.h:18 | `HALO_H2_DAMAGE_AS_IS` (set) |
| DMG-2 | a shield's overflow reaches the body as raw damage (divided by the shield's multiplier); 0x100 sections ignore shields *(re-derived in xemu)* | halo2-decompiled (damage.cpp; functions 0xd5bc0, 0xd5de0, 0xd6800, 0xd8cb0, ...) | h2_damage.c:11 (ledger); h2_damage.c:354 | none |
| DMG-3 | the head test: a section flagged 0x80 takes the headshot *(re-derived in xemu)* | halo2-decompiled (damage.cpp; functions 0xd5bc0, 0xd5de0, 0xd6800, 0xd8cb0, ...) | h2_damage.c:15 (ledger); h2_biped.c:10, h2_biped.c:3643, h2_damage.c:354 | none |
| DMG-4 | a body's regeneration: damage past its minimum stuns it for its stun time, then it recharges at its rate to its recharge fraction | halo2-decompiled (damage.cpp; functions 0xd5bc0, 0xd5de0, 0xd6800, 0xd8cb0, ...) | h2_damage.c:18 (ledger); h2_damage.c:1021, h2_damage.c:1072, h2_damage.h:22, h2_object_sleep.c:509 | none |
| DMG-5 | the riders rule: a vehicle with a living rider (in its seats or its turret's) does not die; its body held at none, it dies when the last rider dies in it, and is whole again to a quarter when the last rider gets out alive | halo2-decompiled (damage.cpp; functions 0xd5bc0, 0xd5de0, 0xd6800, 0xd8cb0, ...) | h2_damage.c:22 (ledger); h2_damage.c:638, h2_damage.c:671, h2_damage.c:715, h2_damage.h:165 | `HALO_H2_VEHICLE_DIES_WITH_RIDERS` (set) |
| DMG-6 | damage to riders: a rider hit takes its seat's direct scale times the effect's; a vehicle hit passes its damage to each rider with a seat entry, the seat's transfer scale (maximum within its fall-off radius of the origin, else minimum) times the effect's | halo2-decompiled (damage.cpp; functions 0xd7b80, 0xdb210, 0xdc230) | h2_damage.c:27 (ledger); h2_damage.c:984, h2_damage.h:149, h2_vehicle_physics.c:2441, h2_vehicles.c:3278 | none |

### EFX: Effects

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| EFX-1 | a particle function on the effect's A or B scale (inputs 9, 10): at 1, its spread the range input's | halo2-decompiled (functions 0x248df1) | h2_effects.c:6 (ledger); h2_effects.c:985 | none |
| EFX-2 | a sprite decal's size: its sprite's bitmap size times radius over the decal's maximum sprite extent (16 in every MCC decal), scale over pixels per unit | halo2-decompiled (unknown_17cb00.cpp) | h2_effects.c:10 (ledger); h2_effects.c:2879 | `HALO_H2_DECAL_SPRITE_SIZE_OLD` (set) |
| EFX-3 | a decal's "next decal in chain" placed with it (the plasma burn's inner then outer glow) | halo2-decompiled (unknown_17d9a0.cpp) | h2_effects.c:14 (ledger); h2_effects.c:2914 | none |
| EFX-4 | a sprite's corners -1..1 x its size | halo2-decompiled (functions 0x224550) | h2_effects.c:17 (ledger); h2_effects.c:5157 | none |

### EMB: Emblems

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| EMB-1 | the emblem composition: the foreground toggle (1 unless flags bit 0), the overlays' colour and alpha sums and the waypoint emblem's background map placement | halo2-decompiled (unknown_0bb760.cpp; functions 0xbc970) | h2_emblem.c:6 (ledger) | none |
| EMB-2 | an armour's colours: in a team game the primary is the team's colour and the secondary the player's primary; the emblem's own two the same in every game | halo2-decompiled (unknown_07f720.cpp; unknown_139296.cpp; functions 0x1392f8, 0x7f790) | h2_emblem.c:11 (ledger); h2_emblem.c:1108, h2_emblem.h:118 | none |
| EMB-3 | a body keeps its player's emblem (the appearance copied into the object) | halo2-decompiled (functions 0x14bfc0) | h2_emblem.c:15 (ledger); h2_emblem.c:126 | none |
| EMB-4 | emblems only in multiplayer; the campaign's armour has none | halo2-decompiled (functions 0xbc970) | h2_emblem.c:19 (ledger); h2_biped.c:10, h2_biped.c:1819, h2_emblem.h:29 | `HALO_H2_NO_EMBLEMS` (set: no emblem at all) |
| EMB-5 | the team colours read from the multiplayer globals' team colour block (12 bytes each from 0x10) | halo2-decompiled (file not named in the removed comment) | h2_emblem.c:21 (ledger); h2_emblem.c:436 | none |

### EPR: Emblem / profile protocol

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| EPR-1 | the appearance's checks: every colour one of the 18, the model -1..3 let by (a list of 2), the foreground of 64 and background of 32 in range, no unknown flag | halo2-decompiled (player_profile_storage.cpp; unknown_153750.cpp; functions 0x153750) | h2_emblem_protocol.c:6 (ledger); h2_emblem_protocol.h:13, h2_emblem_protocol.h:32, h2_emblem_protocol.h:101 | none |
| EPR-2 | a new profile's appearance and a bot's ranges (16 colours, 64 foregrounds, 32 backgrounds) | halo2-decompiled (player_profile_storage.cpp; unknown_153750.cpp; functions 0x153750) | h2_emblem_protocol.c:10 (ledger); h2_emblem_protocol.h:99, h2_emblem_protocol.h:106 | none |
| EPR-3 | the Appearance list's rows and the flags: bit 0 the foreground's "a" layer off (X on Choose Emblem), bits 1 and 2 the flips, 3 "show in campaign" | halo2-decompiled (unknown_2c4e9c.cpp) | h2_emblem_protocol.c:13 (ledger); h2_emblem.h:51, h2_emblem_protocol.h:17 | none |

### HUD: HUD

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| HUD-1 | the score display: the charge meter ("player is arming bomb": the bomb's arming or a territory's taking) and the Territories bars, each in its holder's (else contender's) team colour, filled to its fraction *(the Territories bars are inert today (Territories is stubbed); the charge meter is live)* | halo2-decompiled (unknown_157450.cpp; functions 0x15f3a0, 0x7f720) | h2_hud.c:6 (ledger); h2_hud.c:659, h2_hud.c:1171, h2_hud.c:3875 | none |
| HUD-2 | a score bar's fill: the owner's score over the score to win, or over the higher score when there is none | halo2-decompiled (unknown_157450.cpp) | h2_hud.c:12 (ledger); h2_hud.c:1219 | none |
| HUD-3 | time and timed scores written m:ss, " :ss" under a minute | halo2-decompiled (unknown_1600f0.cpp) | h2_hud.c:15 (ledger); h2_hud.c:657, h2_hud.c:1703 | none |
| HUD-4 | the motion sensor shows a player's unit moving faster than 1.05 x the globals' sneak forward speed (a crouched walk does not show); others by the HUD globals' minimum | halo2-decompiled (unknown_1a1c3e.cpp) | h2_hud.c:17 (ledger); h2_hud.c:2840 | none |
| HUD-5 | the rows' colours: a free for all's each player's armour primary, a team game's the multiplayer globals' team colours; the leader's row on top, a tie keeps the player's own on top | halo2-decompiled (unknown_07f720.cpp; functions 0x159460, 0x7f720, 0x7f790) | h2_hud.c:21 (ledger); h2_hud.c:3839, h2_hud.c:3869 | none |

### ITM: Item physics

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| ITM-1 | an item's bounces: a slow impact (under 1.5 u/s) that does not rest bounces back by 1.8 of its speed (fast ones and floors 1.4); over 1.0 u/s a slow impact bounces as a fast one; an object's bounce at most 15 u/s; the tick it bounces it stays put | halo2-decompiled (items.cpp; projectiles.cpp; unit_object_type.cpp; functions 0x10b850, 0x10cf80, 0xce6b0, 0xfaa60) | h2_item_physics.c:6 (ledger); h2_item_physics.c:91, h2_item_physics.c:93, h2_item_physics.h:9 | `HALO_H2_STOCK_ITEM_PHYSICS` (set) |
| ITM-2 | four slow impacts in a row and the item rests where it is | halo2-decompiled (items.cpp) | h2_item_physics.c:11 (ledger); h2_item_physics.h:25 | `HALO_H2_STOCK_ITEM_PHYSICS` (set) |
| ITM-3 | a push on an item at rest spins it about the ground's normal by up to 90 degrees a second, the spin dying x0.9 a tick | halo2-decompiled (items.cpp; projectiles.cpp; unit_object_type.cpp; functions 0x10b850, 0x10cf80, 0xce6b0, 0xfaa60) | h2_item_physics.c:14 (ledger); h2_item_physics.h:9 | `HALO_H2_STOCK_ITEM_PHYSICS` (set) |
| ITM-4 | a unit's drop at most 4 u/s | halo2-decompiled (items.cpp; projectiles.cpp; unit_object_type.cpp; functions 0x10b850, 0x10cf80, 0xce6b0, 0xfaa60) | h2_item_physics.c:17 (ledger); h2_item_physics.c:98, h2_item_physics.h:9 | `HALO_H2_STOCK_ITEM_PHYSICS` (set) |
| ITM-5 | a bouncing projectile (a grenade) left under 0.3 u/s stops | halo2-decompiled (items.cpp; projectiles.cpp; unit_object_type.cpp; functions 0x10b850, 0x10cf80, 0xce6b0, 0xfaa60) | h2_item_physics.c:19 (ledger); h2_item_physics.c:100, h2_item_physics.h:10 | `HALO_H2_STOCK_ITEM_PHYSICS` (set) |

### LIT: Lighting

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| LIT-1 | a PRT object's environment: the nearest sample and the nearest on its far side, blended by where the position falls along the segment between them | halo2-decompiled (functions 0x022c30, 0x22cf0) | h2_lighting.c:6 (ledger); h2_lighting.c:720, h2_lighting.c:867, h2_lighting.h:181 | `HALO_H2_NO_PRT_LIGHT` or `HALO_H2_PRT_LIGHT_AVERAGE` (set) |
| LIT-2 | the object light record (opt-in, HALO_H2_OBJECT_LIGHT_RECORD, off in every build): the lightmap under the object, its directionality and the ground's albedo by the global lighting tag | halo2-decompiled (file not named in the removed comment) | h2_lighting.c:11 (ledger); h2_lighting.c:1052, h2_lighting.c:1062, h2_world_load.inc:545 | **off by default**: opt-in `HALO_H2_OBJECT_LIGHT_RECORD=1` |
| LIT-3 | a tag function's value for the linear (4) and linear key (5) types, then its output bounds | halo2-decompiled (functions 0x13b390) | h2_lighting.c:16 (ledger); h2_lighting.c:1109 | none |

### LVL: Level build

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| LVL-1 | the vehicles' flashlights input: a second's fade to a flag that is false from every level's start and that game_can_use_flashlights sets | halo2-decompiled (unknown_0bb760.cpp; unknown_0bffa0.cpp; functions 0xc18e0) | h2_level.c:6 (ledger); h2_level.c:7512, h2_vehicle_boost.c:13 | `HALO_H2_FLASHLIGHTS_ALLOWED` (set) |
| LVL-2 | a netgame placement's spawn time: its own, else its collection's, else 0 (the default, 30 s) | halo2-decompiled (functions 0x15ac50) | h2_level.c:12 (ledger); h2_level.c:19787 | none |
| LVL-3 | an editor placement of a biped, vehicle, weapon, equipment, garbage, crate or creature stays at a BSP switch ("any BSP"); a structure placement, or another type, lives in its origin BSP alone | halo2-decompiled (file not named in the removed comment) | h2_level.c:15 (ledger); h2_campaign.c:14, h2_level.c:17578 | none |

### MDP: Medals protocol

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| MDP-1 | the medal counters' order: the postgame report's (string ids 0x741..0x758, each named by its length and the postgame string list's ids) | halo2-decompiled (unknown_157450.cpp; unknown_196d20.cpp; unknown_232d43.cpp; unknown_241620.cpp; ...; functions 0x1970a0) | h2_medals_protocol.c:6 (ledger); h2_medals_protocol.h:16 | none |

### MRD: Machine riders

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| MRD-1 | a biped's jump keeps its ground's velocity | halo2-decompiled (bipeds.cpp) | h2_machine_riders.c:6 (ledger); h2_machine_riders.c:102, h2_machine_riders.c:238 | `HALO_H2_MACHINE_RIDE=0` (whole unit) |

### OBA: Object animation

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| OBA-1 | an animated object's position is a ratio of its frames less one, no frame between the last and the first | halo2-decompiled (unknown_1c62f0.cpp) | h2_objanim.c:6 (ledger); h2_objanim.c:788 | none |

### PCR: Postgame report

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| PCR-1 | the postgame report's screen: a tab bar over the pages (team stats first in a team game; player, kill, pvp - against the focused row's player -, medal stats), each page's columns as listed below, a player who left in grey | halo2-decompiled (unknown_232d43.cpp) | h2_menu.c:6 (ledger); h2_menu.c:6610, h2_menu.c:7865 | `HALO_H2_PCR=0` (the whole report screen) |
| PCR-2 | the medal page: up to eight medals from the highest kind down, the chains' and the sprees' highest alone | halo2-decompiled (file not named in the removed comment) | h2_menu.c:12 (ledger); h2_menu.c:6628, h2_menu.c:6988 | none |
| PCR-3 | Oddball's two columns: kills_on_ball (the carrier killed) and kills_from_ball (a kill with the ball) | halo2-decompiled (unknown_2bc1b0.cpp) | h2_menu.c:15 (ledger); h2_menu.c:6963 | none |

### PLD: Effect play distance

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| PLD-1 | the effect play distances: an impact effect (a projectile's material effects, not its detonations) is made within the always distance, not past the never distance, and between them only in a cluster visible last frame; no distances, no cluster or a cinematic playing: made | halo2-decompiled (effects.cpp; projectiles.cpp) | h2_play_distance.c:6 (ledger) | `HALO_H2_PLAY_DISTANCE=0` |

### PRJ: Projectiles

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| PRJ-1 | the lock-on's times: locking takes half a second, a lock is kept a second without its target, a target is available a second after it was last in the reticle; the trigger's lock states | halo2-decompiled (weapons.cpp; functions 0x103bd0, 0x103c40, 0x106280) | h2_projectiles.c:6 (ledger); h2_projectiles.c:60, h2_projectiles.c:69, h2_projectiles.h:24 | none |
| PRJ-2 | damage scaled by the distance flown when "damage scales based on distance" (the shotgun: full at the muzzle, its lower bound at 8 units) | halo2-decompiled (functions 0xf8200, 0xfaa60, 0xfc330) | h2_projectiles.c:11 (ledger); h2_projectiles.h:19 | none |
| PRJ-3 | a guided projectile's angular velocity a random one between its bounds for each projectile | halo2-decompiled (functions 0xf8200, 0xfaa60, 0xfc330) | h2_projectiles.c:15 (ledger); h2_projectiles.c:273, h2_projectiles.h:21 | none |
| PRJ-4 | the super-combine at the tag's count of stuck projectiles, the parent then taking the attached super detonation damage *(the parent's damage re-derived in xemu)* | halo2-decompiled (functions 0xf8200, 0xfaa60, 0xfc330) | h2_projectiles.c:18 (ledger); h2_projectiles.c:465, h2_projectiles.h:22 | none |

### RAG: Ragdoll

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| RAG-1 | the joints' schedule: every ragdoll joint's limits and friction scaled by 1 + (1 - min(0.8 s, 1)) x 2, 1, 1.333 or 1.666 by the biped's index, a body loose for 1.25 s | halo2-decompiled (bipeds.cpp; unknown_1cec30.cpp; functions 0x1d35d0, 0xe0e00, 0xe0ef0) | h2_ragdoll_rules.c:6 (ledger); h2_ragdoll_rules.h:20 | none |
| RAG-2 | the push of a body going limp: with a killing blow a spin about the mass centre (random 1.5..3.25 wu/s x min(push scale, 0.7), each body by its place along the line); else its own | halo2-decompiled (bipeds.cpp; unknown_1cec30.cpp; functions 0x1d35d0, 0xe0e00, 0xe0ef0) | h2_ragdoll_rules.c:10 (ledger); h2_ragdoll_rules.h:34 | none |

### RUL: Multiplayer rules

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| RUL-1 | spawn influences: each living enemy, friend, enemy/friendly/empty vehicle, moving vehicle and live grenade (at its lead time), each dead ally where he died, and the static respawn zones, by the multiplayer globals' weights and radii; full inside the inner radius, less to the outer, in a height band; plus a random share of the random bias; the best unblocked location wins | halo2-decompiled (unknown_14b560.cpp; unknown_23b500.cpp; functions 0x14ef00, 0x23b060, 0x23b500, 0x23b8e0, ...) | h2_rules.c:6 (ledger); h2_rules.c:62, h2_rules.c:753, h2_rules.c:792, h2_rules.c:851, h2_rules.c:877 | none |
| RUL-2 | a zone's heights left 0 are the scenario's, else the globals'; the scenario's non-0 heights and overloads replace the globals' | halo2-decompiled (functions 0x23aea0, 0x23b3f0) | h2_rules.c:15 (ledger); h2_rules.c:536, h2_rules.c:540 | none |
| RUL-3 | a zone's game bits (slayer 0, oddball 1, king 2, CTF 3, race 4; Territories 8 reads its own) and team bits (red 0, blue 1) | halo2-decompiled (functions 0x23b170) | h2_rules.c:19 (ledger); h2_rules.c:730, h2_rules.c:769, h2_rules.c:911 | none |
| RUL-4 | the territories a side holds weigh on its spawn ("controlled territory") *(inert today: Territories is not built in (stubs), so no territory is ever held)* | halo2-decompiled (unknown_2bd960.cpp) | h2_rules.c:23 (ledger); h2_rules.c:783 | none |
| RUL-5 | a location is blocked when a unit or vehicle stands where the player's own shape would | halo2-decompiled (functions 0x23bb70) | h2_rules.c:26 (ledger); h2_rules.c:944 | none |
| RUL-6 | netgame equipment: the timer starts on pick-up or move, or when gone (body depletion); a new one when it runs out (the old deleted first if "destroy existing", but a vehicle sat in or with a player near is kept); none while the last one lies there | halo2-decompiled (unknown_157450.cpp; functions 0x15ae70) | h2_rules.c:29 (ledger); h2_level.c:14, h2_rules.c:73, h2_rules.c:1064, h2_rules.c:1942, h2_vehicle_wrecks.c:9 | none |
| RUL-7 | a vehicle left empty away from home with nobody near for its respawn-on-empty time comes home | halo2-decompiled (unknown_157450.cpp; functions 0x15ae70) | h2_rules.c:35 (ledger); h2_rules.c:73, h2_rules.c:1194 | none |
| RUL-8 | the game variant's fields in MCC's game_variants/*.bin (score to win 0x50, time limit 0x54, respawn 0x80, suicide penalty 0x84, flag reset 0xF4) and the flag reset timer counting from when the flag leaves its carrier | halo2-decompiled (unknown_2420a0.cpp) | h2_rules.c:38 (ledger); h2_rules.c:84, h2_rules.c:90 | none |
| RUL-9 | a multiplayer spawn's starting frag count is its limit - 2 (1 in a game of 9 or more players), plasma 0 *(re-derived for a 2-player game; 9+ players open)* | halo2-decompiled (functions 0x15e970) | h2_rules.c:43 (ledger); h2_rules.c:1796 | none |
| RUL-10 | teleporters: one per key, its first entrance and exit; the nearest player within half a unit of an entrance, riding nothing, sent; the teleporter rests its recharge time; a filled exit holds him (message every 4 s), no telefrag | halo2-decompiled (teleporters.cpp) | h2_rules.c:49 (ledger); h2_rules.c:98, h2_rules.h:38 | none |

### SCR: Scripts

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| SCR-1 | the script runtime's scheduling and evaluation (threads, sleeps, continuous and dormant scripts, as this engine's Halo CE runtime) | halo2-decompiled (hs_evaluation.cpp; hs_scheduler.cpp) | h2_scripts.c:6 (ledger) | none |

### SLP: Object sleep

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| SLP-1 | an object is updated only while awake; activity from its type update, damage update, change colours, animation and children, or a creation countdown (6 ticks past the game's sixth, 0 for a machine), keeps it awake; else, not woken this tick (velocity set, moved, struck, attached to, animating, physics active), it sleeps | halo2-decompiled (file not named in the removed comment) | h2_object_sleep.c:6 (ledger); h2_object_sleep.c:403, h2_object_sleep.c:425, h2_object_sleep.c:459, h2_object_sleep.c:467, h2_object_sleep.c:509 | `HALO_H2_OBJECT_SLEEP=0` |
| SLP-2 | a live biped is woken every tick; a dead one while its body's physics run | halo2-decompiled (file not named in the removed comment) | h2_object_sleep.c:14 (ledger); h2_object_sleep.c:382, h2_object_sleep.c:384 | `HALO_H2_CORPSE_SLEEP=0` |

### SND: Sound

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| SND-1 | a sound's gain: its playback gain base plus, picked by its scale (0..1) between lower and upper, its class's gain bounds added to its own gain modifier bounds, all in dB | halo2-decompiled (unknown_124f90.cpp; unknown_218c60.cpp; functions 0x1251e0, 0x126000) | h2_sound.c:6 (ledger); h2_gestalt.h:84, h2_sound.c:1282, h2_sound.c:3051, h2_sound.c:4345 | none |
| SND-2 | a sound scenery placement's override distance bounds taken before the sound's own | halo2-decompiled (unknown_124f90.cpp) | h2_sound.c:11 (ledger); h2_sound.c:4333 | none |
| SND-3 | a script's sound length from its tag (the duration in ticks) | halo2-decompiled (functions 0x18a1c0) | h2_sound.c:14 (ledger); h2_scripts.c:1676, h2_sound.c:3178 | none |

### VBO: Vehicle boost / lights

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| VBO-1 | the ticks a Warthog has been braked: its handbrake held, or over 1 wu/s its throttle against its way; the tail lights' "jump" function on for the first half second of a brake or while the handbrake is held | halo2-decompiled (vehicles.cpp; functions 0xf5bf0, 0xf5d70) | h2_vehicle_boost.c:6 (ledger); h2_spec_play.c:154, h2_spec_play.c:353, h2_spec_play.c:369, h2_vehicle_boost.c:289, h2_vehicle_boost.c:327, ... | **off by default**: opt-in `HALO_H2_VBO_DECOMP=1` |
| VBO-2 | a headlight's value: driver seat power by flashlights allowed, faded over a second to the flag (LVL-1) | halo2-decompiled (unknown_0bffa0.cpp; functions 0xc18e0) | h2_vehicle_boost.c:12 (ledger); h2_spec_play.c:154, h2_vehicle_boost.c:327, h2_vehicle_boost.c:684 | **off by default**: opt-in `HALO_H2_VBO_DECOMP=1` |

### VDM: Vehicle damage

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| VDM-1 | a response's effect at its effect marker (the effect's "replace"), facing its way; else the region's middle; else the object's | halo2-decompiled (functions 0xd9d60) | h2_vehicle_damage.c:6 (ledger); h2_vehicle_damage.c:618 | `HALO_H2_NO_VEHICLE_DAMAGE` (set, whole unit) |
| VDM-2 | a section's responses fire as its health falls past them whatever the damage (area or hit; the response's type not tested) | halo2-decompiled (damage.cpp; functions 0xdaaa0, 0xdae60) | h2_vehicle_damage.c:10 (ledger); h2_vehicle_damage.c:930 | `HALO_H2_RESPONSE_TYPES` (set); `HALO_H2_NO_VEHICLE_DAMAGE` (whole unit) |
| VDM-3 | garbage a response's transition effect throws: made at its location's marker facing its way, its speed between the part's velocity bounds along the marker's forward turned by up to its cone angle, a random spin axis between its angular velocity bounds, the effect's velocity added | halo2-decompiled (unknown_175bd0.cpp) | h2_vehicle_damage.c:15 (ledger); h2_vehicle_damage.c:361, h2_vehicle_damage.h:73 | `HALO_H2_NO_VEHICLE_DAMAGE` (set, whole unit) |

### VEH: Vehicles

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| VEH-1 | boarding: a boarder no faster or slower than the vehicle by more than the seat's maximum relative velocity | halo2-decompiled (unit_object_type.cpp) | h2_vehicles.c:6 (ledger); h2_vehicles.c:698 | `HALO_H2_BOARDING=0` (all boarding) |
| VEH-2 | a standing turret's aim limits from the aim screen of the animation it aims with (yaw: right frames x right yaw a frame .. left frames x left yaw a frame, pitch the same) | halo2-decompiled (unknown_10f1e0.cpp) | h2_vehicles.c:9 (ledger); h2_vehicles.c:1955 | `HALO_H2_NO_TURRET_AIM_LIMITS` (set) |
| VEH-3 | an actor on a turret: the seat's yaw minimum and maximum, not its aim (the anti-personnel turret's -5..5) | halo2-decompiled (file not named in the removed comment) | h2_vehicles.c:13 (ledger); h2_vehicles.c:2183 | none |
| VEH-4 | a vehicle's flip back over: Halo 2's spin bounds a tick's | halo2-decompiled (file not named in the removed comment) | h2_vehicles.c:16 (ledger); h2_vehicles.c:5258 | none |

### VPH: Vehicle physics

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| VPH-1 | the force model: controls and steering, the Warthog's and the Ghost's, the engine and gears, the brakes, the contact counters, the friction and anti-gravity points, the step and its brake | halo2-decompiled (unknown_2056e0.cpp; unknown_206090.cpp; vehicles.cpp) | h2_vehicle_physics.c:6 (ledger); h2_vehicle_physics.c:176, h2_vehicle_physics.c:180, h2_vehicle_physics.c:192, h2_vehicle_physics.c:195, h2_vehicle_physics.c:201, ... | `HALO_H2_STOCK_VEHICLE_PHYSICS` (set, whole unit) |
| VPH-2 | the fighter: its tricks (a roll left or right, a loop) and its tuning (the trick's wait and lengths, the lift's speeds, the trick's strafe, the drift's brake, the 0.4 throttle floor, the dive's climb) | halo2-decompiled (vehicles.cpp) | h2_vehicle_physics.c:12 (ledger); h2_vehicle_physics.c:142, h2_vehicle_physics.c:150, h2_vehicle_physics.c:205, h2_vehicle_physics.c:1313, h2_vehicle_physics.c:1328, ... | `HALO_H2_STOCK_VEHICLE_PHYSICS` (set, whole unit) |
| VPH-3 | a rider is thrown out when the vehicle is upside down and touching longer than the seat's turnover time (0.55 s when the seat has none) | halo2-decompiled (bipeds.cpp) | h2_vehicle_physics.c:17 (ledger); h2_vehicle_physics.c:2244 | `HALO_H2_STOCK_VEHICLE_PHYSICS` (set, whole unit) |
| VPH-4 | a seat's aim clamped to its yaw and pitch limits; the looking vector free | halo2-decompiled (unit_object_type.cpp) | h2_vehicle_physics.c:20 (ledger); h2_vehicle_physics.c:2264 | `HALO_H2_STOCK_VEHICLE_PHYSICS` (set, whole unit) |
| VPH-5 | a dying vehicle's push: the destroyed response's acceleration about the marker's forward, turned at random between its inner and outer cone angles | halo2-decompiled (damage.cpp; functions 0x179fb0, 0xd9640) | h2_vehicle_physics.c:23 (ledger); h2_vehicle_physics.c:2353, h2_vehicles.c:738 | `HALO_H2_NO_DEATH_PUSH` (set); `HALO_H2_STOCK_VEHICLE_PHYSICS` |
| VPH-6 | a hit on a child part (a turret) goes to the child alone unless the parent takes body damage for its children; turrets do not die from damage; the hit passes to the child's riders | halo2-decompiled (damage.cpp; functions 0xd7b80, 0xdb210) | h2_vehicle_physics.c:27 (ledger); h2_vehicle_physics.c:2439 | `HALO_H2_TURRET_HITS_HURT` (set); `HALO_H2_STOCK_VEHICLE_PHYSICS` |
| VPH-7 | a flying vehicle with power is held inside the level's vehicle floor and ceiling (a spring of 6 a second, vertical speed damped 0.3 a second) | halo2-decompiled (file not named in the removed comment) | h2_vehicle_physics.c:31 (ledger); h2_vehicle_physics.c:2057 | `HALO_H2_STOCK_VEHICLE_PHYSICS` (set, whole unit) |
| VPH-8 | an impulse on a force model vehicle: its gravity scale's; a jeep with more than half its wheels not gripping takes 45% of the part along its floor of a push into the ground | halo2-decompiled (damage.cpp; functions 0x179fb0, 0xd9640) | h2_vehicle_physics.c:34 (ledger); h2_vehicle_physics.c:2476, h2_vehicles.c:738 | `HALO_H2_STOCK_VEHICLE_PHYSICS` (set, whole unit) |
| VPH-9 | a rider getting in or out pushes the vehicle down at his place (his mass over the vehicle's, x dt x gravity x the seat's entrance or exit scale) | halo2-decompiled (file not named in the removed comment) | h2_vehicle_physics.c:38 (ledger); h2_vehicle_physics.c:2526 | `HALO_H2_STOCK_VEHICLE_PHYSICS` (set, whole unit) |

### WPN: Weapons

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| WPN-1 | the animation codecs' formats (first read with a decompilation's samplers as a guide; the owner's animations decoded, drawn and compared since) | halo2-decompiled (unknown_28c510.cpp; unknown_2c4d60.cpp) | h2_weapons.c:6 (ledger); h2_animation.c:2, h2_weapons.c:74 | none |
| WPN-2 | melee: a strike meeting a surface does its self-damage response (the strike's own entry's second reference) and jolts the camera; a player's strikes 1..4 all its first hit's; the damage pyramid used halved over five rays each way | halo2-decompiled (unit_object_type.cpp; functions 0xcf3d0) | h2_weapons.c:11 (ledger); h2_weapons.c:187, h2_weapons.c:461, h2_weapons.c:5026, h2_weapons.c:5036 | none |
| WPN-3 | material responses: the projectile's response block's fields and the lookup up the global materials' parent chain; Halo 2's response types as this engine's | halo2-decompiled (projectiles.cpp) | h2_weapons.c:16 (ledger); h2_weapons.c:339, h2_weapons.c:4614, h2_weapons.c:4633, h2_weapons.c:4724 | none |
| WPN-4 | overpenetration by the region's material (an Elite's skinned parts let a BR round through) | halo2-decompiled (projectiles.cpp) | h2_weapons.c:20 (ledger); h2_weapons.c:4558 | none |
| WPN-5 | the sword's lunge target: its aim assist's, the autoaim level full, within the autoaim angle and range | halo2-decompiled (unknown_14b560.cpp) | h2_weapons.c:23 (ledger); h2_weapons.c:5057 | none |
| WPN-6 | every detonation damages its area by the projectile's detonation damage, stuck or not, after a stuck one's parent takes its attached damage | halo2-decompiled (projectiles.cpp; functions 0xf8200, 0xfaa60, 0xfc330) | h2_weapons.c:26 (ledger); h2_projectiles.h:22, h2_weapons.c:6577 | `HALO_H2_NO_DETONATION_PART` (set; the added damage part) |
| WPN-7 | the shake radius: past the damage radius, players out to the shake radius are added at no damage and shaken by 1 - distance / radius | halo2-decompiled (damage.cpp; functions 0xd6c80) | h2_weapons.c:30 (ledger); h2_weapons.c:6803 | none |
| WPN-8 | the sniper and beam rifle kills reported as "sniped" though their categories are bullet and plasma | halo2-decompiled (unknown_157450.cpp) | h2_weapons.c:34 (ledger); h2_weapons.c:6868 | none |
| WPN-9 | "faster when owned by player" (bit 10): a player's shot at 1.5 times its speed | halo2-decompiled (projectiles.cpp; functions 0xfd8b0) | h2_weapons.c:37 (ledger); h2_weapons.c:6929, h2_weapons.c:7005 | none |
| WPN-10 | a projectile with no range disappears past its air damage range's end | halo2-decompiled (projectiles.cpp) | h2_weapons.c:40 (ledger); h2_weapons.c:6937 | none |
| WPN-11 | the super detonation's count of stuck projectiles a short at the projectile's 0xE6 | halo2-decompiled (projectiles.cpp) | h2_weapons.c:43 (ledger); h2_weapons.c:4829 | none |

### WRK: Vehicle wrecks

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| WRK-1 | a destroyed vehicle's respawn: its placement's spawn time (else 30 s); as the timer runs out, the wreck to be replaced is left while anyone sits in it or a player stands near, tried again a second later (RUL-6) | halo2-decompiled (unknown_157450.cpp; functions 0x15ac50, 0x15ae70) | h2_vehicle_wrecks.c:6 (ledger); h2_vehicle_wrecks.c:646, h2_vehicle_wrecks.c:656 | `HALO_H2_NO_WRECKS` (set, whole unit) |
| WRK-2 | an effect's acceleration on its vehicle each tick of the event: a direction between the cone's angles from the location's forward, at the location, by its acceleration scale | halo2-decompiled (unknown_175bd0.cpp; functions 0x179fb0) | h2_vehicle_wrecks.c:11 (ledger); h2_vehicle_wrecks.c:728 | `HALO_H2_WRECK_SELF_PUSH` (set); `HALO_H2_NO_WRECKS` |

### ANM, BLM, RND (ledger entries written as prose in their headers)

| ID | Rule | Source | file:line | Switch |
|---|---|---|---|---|
| ANM-1 | an aim overlay with no blend screen is not aimed | `halo2.dll` (MCC's program; no address kept) | h2_animation.c:7 (ledger); h2_animation.c:2534 | none |
| BLM-1 | bloom: threshold 0.9, brightness 0.5 x amount x (brightness + 1), the sky's BLOOM OVERRIDE pull | `halo2.dll` and the H2EK's `sapien.exe` (embedded shaders and code); the script override order cites `halo2.dll` 0x18096fbf0 | h2_bloom.c:1 (ledger); h2_bloom.c:15, h2_bloom.c:66, h2_bloom.c:157 | `HALO_H2_BLOOM=0` |
| BLM-2 | the sky's gamma power and its weighing | same as BLM-1 (the tag test's frames already show it) | h2_bloom.c:6 (ledger); h2_bloom.c:25, h2_bloom.c:169 | `HALO_H2_SKY_GAMMA=0` |
| RND-1 | the tick leaves the render-only nodes (hlmt 0xA4) to the draw | other: "the Xbox's code" (no file kept) | h2_render_nodes.c:1 (ledger); h2_render_nodes.c:14, h2_render_only.c:1, h2_render_only.c:11 | `HALO_H2_RENDER_NODES=0` |

## Outside the ledger

Rules that are on by default, rest on a decompiled source, and have no ledger ID.

| Rule | Source | file:line | Switch |
|---|---|---|---|
| Cinematic depth of field: the bounds move over the call's time; a time below 0 leaves it | `halo2.dll` 0x180967f10 | h2_cinematics.c:2333 | `HALO_H2_NO_DOF` (set; the effect) |
| Cinematic crossfade: the last frame fades out over the seconds | `halo2.dll` 0x180967e70 | h2_cinematics.c:2381 | none found |
| Script bloom overrides: each value set replaces the frame's, after the sky's | `halo2.dll` 0x18096fbf0 | h2_scripts.c:3690, h2_bloom.c:66 | `HALO_H2_BLOOM=0` (the pass) |
| Cinematic light direction: the vector negated | `halo2.dll` 0x1808d0950 | h2_scripts.c:5364 | `HALO_H2_NO_CINEMATIC_LIGHTING` (set; the effect) |
| An object's "random constant": its datum index through a linear congruential step | `halo2.dll` 0x1808d36c3 (an algorithm read from the program) | h2_weapon_counter.c:113 (`h2_object_random_constant`) | none |
| Skulls: the numbering of the 15 skulls and the effect rules its header lists (Envy, Assassins, Thunderstorm, Famine, Blind, Ghost, Black Eye, Catch, Sputnik, Mythic, Anger, and the pick-up's fade and sound) | tag-test code (the tag test's debug globals table and each effect's reader in its code) | h2_skulls.c:8-26; hooks behind `h2_skull_on` | no skull is on unless chosen (`HALO_H2_SKULLS` mask, `game.h2_skulls`) or found in a level. The code is always built |
| Chapter title box layout | tag-test code (`halo2_tag_test.exe`'s title draw) | h2_script_text.c:907-912 | `HALO_H2_TITLE_AT` (test placement only) |
| The unsuspecting test (assassination from behind): asleep, or look and damage direction the same way across the ground | halo2-decompiled (`unit_object_type.cpp` 0xcc010) | source/units/units.c:12599-12626 (`unit_unsuspecting_h2`); called at source/objects/damage.c:1948 | none (on with the Halo 2 damage rules) |
| The barrel's fire recovery: back to idle that long after the trigger is let go; rounds per second pace only a held trigger | halo2-decompiled (`weapons.cpp` 0x103e60, 0x103f60, 0x103dd0) | items/h2_weapon_fields.h:38-42; filled at h2_weapons.c:7719-7721 | none |

Citations left in comments for rules that are already in the ledger (the audit's "missed sites"; all still
there):

| file:line | Says | Ledger rule |
|---|---|---|
| h2_ai.c:2951 | clumps "(0x502420)" | AI-34 |
| h2_ai.c:7297, h2_ai.c:4739 | "0x258660's state 1 -> 0x258b60(0x258cf0)" | AI-11 (the opt-in part) |
| source/hs/hs_runtime.c:4344-4345 | "halo2-decompiled hs_scheduler.cpp 0x209310 ... unknown_257d00.cpp 0x258660" | AI-11 (the opt-in part) |
| h2_ai_budget.c:69 | "g_4f55d0+0xc/+0xe/+0x10" | BUD-2 |
| h2_object_sleep.c:383, h2_object_sleep.h:25 | "(0x113e40)", "(0xbba20)" | SLP-1, SLP-2 |
| source/units/units.c:12909 | "unit_object_type.cpp's seat test" | VEH-1 |
| source/objects/damage_effect_definitions.h:199 | "the decompilation's player radius" | WPN-7 |

First written from a decompilation, since re-stated from another source (the code says so; listed so the
cleanup can decide):

| file:line | What | Now cited to |
|---|---|---|
| h2_medals.c:28-33 | the medal rules | published rules; "where a detail was only in that source it is not relied on" |
| h2_menu_make.c:1-4 | the font files' run-length glyph decoder | every glyph of the owner's fonts decoding to what the menus draw |
| h2_animation.c:1-5 (WPN-1) | the animation codecs' formats | the decoded poses playing every cutscene and first-person animation. WPN-1 is still in the ledger |

## Off by default (for completeness; not part of the count)

| What | Source | Where | Switch |
|---|---|---|---|
| libh2d: 79 vendored files of halo2-decompiled at `84bef2f1` | halo2-decompiled, as code | port/third_party/halo2-decompiled/ ; tools/h2d_vendor.py; tools/linux_build.py:209-237; configure.py:108-114; port/notices/components.json:994-1006 | build: `configure.py --h2-decomp` (default false) |
| The comparison interface | calls into libh2d | h2d_api.h, h2d_leaves.c, h2d_leaves.h, h2d_oracle.c, h2_tag_window.c, h2_tag_window.h | built only with `HALO_H2_DECOMP` |
| `#if defined(HALO_H2_DECOMP)` blocks | compare, and with `HALO_H2_DECOMP_LEAVES=1` let libh2d choose | h2_ai.c:728, 9522; h2_animation.c:891, 908, 4045; h2_damage.c:285; h2_weapons.c:4683; port/linux/game/halo2_mode.c:498, 558, 1297 | build flag, then `HALO_H2_DECOMP_LEAVES=1` / `HALO_H2_DECOMP_ORACLE` |
| AI-14, LIT-2, VBO-1, VBO-2, and AI-11's "run in the actor's update" | halo2-decompiled | see the tables | opt-in switches in the tables |

## File list

Files that carry a ledger rule or one of the rules above (54 ledger files):

- `port/linux/game/halo2/h2_ai.c`
- `port/linux/game/halo2/h2_ai.h`
- `port/linux/game/halo2/h2_ai_budget.c`
- `port/linux/game/halo2/h2_ai_budget.h`
- `port/linux/game/halo2/h2_animation.c`
- `port/linux/game/halo2/h2_biped.c`
- `port/linux/game/halo2/h2_bloom.c`
- `port/linux/game/halo2/h2_campaign.c`
- `port/linux/game/halo2/h2_campaign.h`
- `port/linux/game/halo2/h2_cinematics.c`
- `port/linux/game/halo2/h2_collision_damage.c`
- `port/linux/game/halo2/h2_collision_damage.h`
- `port/linux/game/halo2/h2_damage.c`
- `port/linux/game/halo2/h2_damage.h`
- `port/linux/game/halo2/h2_dialogue.c`
- `port/linux/game/halo2/h2_effects.c`
- `port/linux/game/halo2/h2_emblem.c`
- `port/linux/game/halo2/h2_emblem.h`
- `port/linux/game/halo2/h2_emblem_protocol.c`
- `port/linux/game/halo2/h2_emblem_protocol.h`
- `port/linux/game/halo2/h2_gestalt.h`
- `port/linux/game/halo2/h2_hud.c`
- `port/linux/game/halo2/h2_item_physics.c`
- `port/linux/game/halo2/h2_item_physics.h`
- `port/linux/game/halo2/h2_level.c`
- `port/linux/game/halo2/h2_lighting.c`
- `port/linux/game/halo2/h2_lighting.h`
- `port/linux/game/halo2/h2_machine_riders.c`
- `port/linux/game/halo2/h2_medals_protocol.c`
- `port/linux/game/halo2/h2_medals_protocol.h`
- `port/linux/game/halo2/h2_menu.c`
- `port/linux/game/halo2/h2_objanim.c`
- `port/linux/game/halo2/h2_object_sleep.c`
- `port/linux/game/halo2/h2_play_distance.c`
- `port/linux/game/halo2/h2_projectiles.c`
- `port/linux/game/halo2/h2_projectiles.h`
- `port/linux/game/halo2/h2_ragdoll_rules.c`
- `port/linux/game/halo2/h2_ragdoll_rules.h`
- `port/linux/game/halo2/h2_render_nodes.c`
- `port/linux/game/halo2/h2_render_only.c`
- `port/linux/game/halo2/h2_rules.c`
- `port/linux/game/halo2/h2_rules.h`
- `port/linux/game/halo2/h2_scripts.c`
- `port/linux/game/halo2/h2_sound.c`
- `port/linux/game/halo2/h2_spec_play.c`
- `port/linux/game/halo2/h2_vehicle_boost.c`
- `port/linux/game/halo2/h2_vehicle_damage.c`
- `port/linux/game/halo2/h2_vehicle_damage.h`
- `port/linux/game/halo2/h2_vehicle_physics.c`
- `port/linux/game/halo2/h2_vehicle_physics.h`
- `port/linux/game/halo2/h2_vehicle_wrecks.c`
- `port/linux/game/halo2/h2_vehicles.c`
- `port/linux/game/halo2/h2_weapons.c`
- `port/linux/game/halo2/h2_world_load.inc`

Outside the ledger:

- `port/linux/game/halo2/h2_cinematics.c`, `h2_scripts.c`, `h2_weapon_counter.c`, `h2_bloom.c` (`halo2.dll` addresses)
- `port/linux/game/halo2/h2_skulls.c`, `h2_script_text.c` (tag-test code)
- `source/units/units.c`, `source/objects/damage.c`, `port/linux/game/halo2/items/h2_weapon_fields.h`,
  `port/linux/game/halo2/h2_weapons.c` (halo2-decompiled, no ledger ID)
- `source/hs/hs_runtime.c`, `source/objects/damage_effect_definitions.h`, `port/linux/game/halo2/h2_ai_budget.c`,
  `h2_object_sleep.c`, `h2_object_sleep.h` (leftover citations)
- `port/linux/game/halo2/h2_medals.c`, `h2_menu_make.c` (first written from a decompilation, re-stated)

Opt-in, off: `port/third_party/halo2-decompiled/` (79 files), `tools/h2d_vendor.py`, `tools/linux_build.py`,
`configure.py`, `port/notices/components.json`, `port/linux/game/halo2/h2d_api.h`, `h2d_leaves.c`, `h2d_leaves.h`,
`h2d_oracle.c`, `h2_tag_window.c`, `h2_tag_window.h`, `port/linux/game/halo2_mode.c`.

Not in this list on purpose: `port/linux/game/ark/` (upstream's older copy of the same units; not ours to
change), and the rules whose reference is MCC frames, the H2EK's shader text or tag-test runs used as
observation. Those are a different category in the audit (its sections 1 and 2), not decomp-based rules.

## How this was made

- The ledger IDs, their text and their code sites were collected by script from the tree (every `XXX-n` defined
  in a `TO RE-DERIVE` header, then every other line that names it).
- The source of each rule was read from the lines the four round-10 commits removed, hunk by hunk.
- Switches were read by hand at each rule's code site.
- Nothing was built or run. The decompilation itself was not opened.
