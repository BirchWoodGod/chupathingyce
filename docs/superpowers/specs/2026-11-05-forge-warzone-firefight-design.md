# Forge game modes: Warzone and Firefight (design, Nov 5 2026)

Two original game modes made by the map maker in Forge and played on Halo CE
multiplayer maps against the AI of the player's own Halo CE campaign maps:

- **WARZONE**: a big map, red vs blue players, capturable bases, AI enemies
  and named bosses that come in waves and are worth points. The first team
  to 1000 points wins, or a team wins early by destroying the enemy core,
  whose shield is down only while it holds that team's home base.
- **FIREFIGHT**: co-op against AI waves. Waves make rounds,
  rounds make sets. The team shares a pool of lives and earns a score, the
  difficulty climbs, and each set adds skulls. Some rounds have an objective
  (defend, hold, kill the boss).

The rules, words and UI are our own. Names (owner, Nov 5): **FIREFIGHT** and
**WARZONE**, each in one define (`FORGE_FIREFIGHT_NAME`, `FORGE_WARZONE_NAME`
in `forge_modes.h`) plus its lang key, the same way as `COMMAND_MODE_NAME`.
No other game's name,
logos, announcer, medals or screens are used. Nothing of Bungie's or
Microsoft's goes in the repo: the AI, ships and objects are read at runtime
from the player's own maps, built in memory, and nothing is written to the
card.

## 1. What is reused (no parallel copies)

| need | existing machinery | change |
|---|---|---|
| AI characters, dropships, Shade, crates in memory | Command mode's build-out: `scene_packs_load_in_memory` with `command_marines`, `command_covenant`, `command_dropships` | add memory recipes `mode_flood` (c20/d20: infection, combat forms, carrier) and `mode_sentinels` (c20/c40), our own text, the same as Forge's `flood_ai` / `sentinel_ai` lists |
| a squad: units with free actors, kept active, MOVE / ATTACK / HOLD on the engine's path search | command.c's squad table, `command_actor_orders` hook | **shared change** (section 7): a squad gets an engine team that is not only red/blue (hostile AI) |
| delivery by Pelican / Covenant dropship, shoot-down | command.c's flights | **shared change**: a flight sent to any drop point, not only a base's path |
| capturing by unit count, rings on the ground | `command_territories_*`, `command_render_world` | **shared change**: territories made from given points and radii (the bases), not only the KOTH hills |
| Halo 3-look HUD panels, fonts, button glyphs | `command_draw`'s art (`command_art_*`, `pc\h3\font_*`, `command_input_glyphs`) | **shared change**: the drawing helpers exported (e.g. `command_hud.h`) |
| end of game, carnage report | `game_engine_end_game`, `command_carnage_report` hook in carnage_report.c | new report types 101 (Firefight), 102 (Warzone) through one more hook |
| AI teams, brain, respawn, cap waiting | Forge's character code (`forge_ai_team_index`, `forge_ai_apply`, FORGE_MAXIMUM_AI waiting) | none: placed allied characters stay plain Forge characters |
| markers with no tag, drawn only for the monitor | forge_spawns.inc / forge_markers.inc (player spawns) | new marker kinds (section 2) |
| file, network edit and sync | forge_files.c (version bump), forge_net.inc (host checks every request), network_actors.c (only the host runs AI) | new record kinds; one mode-state message |
| team play rules, sides forced by the host | infection.c (Slayer-based, host-authoritative state) | pattern only |

The new code goes in its own files: `port/linux/game/forge_modes.c/.h`
(shared by both modes: waves, bosses, scoring, HUD, network state),
`forge_firefight.inc`, `forge_warzone.inc`, and `forge_mode_markers.inc`
(the Forge objects, included by forge.c like forge_spawns.inc). Hooks in
shared files are one call each and do nothing unless a mode runs. Only one of
Command, Firefight and Warzone runs in a game.

## 2. Forge objects a map maker places

The browser's **OBJECTIVES** category (Forge's game type objects: CTF flag,
hill point, oddball spawn, race checkpoint) gets the modes' six items after
its own. No new category: the category list, its indices on the network
(DELETE ALL's groups) and the browser's L/R order stay as they are. Every item is a marker like a player
spawn point: no tag of the map's, drawn see-through for the monitor (a ring
showing its radius, its team's colour, an icon letter), taken, moved, turned
and deleted like a spawn point, properties with Square, counted in the
objects' budget. Online, only the host edits it, and a joiner's edit is a
request the host checks. In play, the monitor's markers are hidden. Bases
and cores show in play as rings on the ground and as HUD items.

At most `FORGE_MAXIMUM_MODE_MARKERS` (64) per layout, inside the 256-object
budget.

| item | properties (the window's rows, reused by kind as the spawn point reuses them) |
|---|---|
| **AI SPAWN ZONE** | SQUAD (table below), COUNT (1-8 units, made as squads of up to 4), RADIUS (2-16 wu), TEAM (HOSTILE / RED / BLUE / PLAYERS for Firefight allies), MODE (both / Firefight / Warzone), ROUNDS (Firefight: all, or 1-5 as a mask), WAVES (Firefight: all, or 1-5 and BOSS as a mask), TIMING (Warzone: starts at minute 0-20, then every 30-300 s), DELIVERY (on the ground / by dropship to the nearest drop point), DEFENDS (none, or a base A-E: the zone's squads are that base's **defenders**, holding it; while one of them lives the base can't be captured, as in the owner's Oct 20 wish "Hunters guarding a base") |
| **BOSS** | KIND (boss table), NAME (from our own list of names, never typed text, so shared variants carry no free text), POINTS (25-500), TOUGHNESS (x1-x8 body and shield), ROUND (Firefight: which round's last wave) or TIME (Warzone: minute it appears, and whether it comes back), DELIVERY |
| **BASE** | LETTER (A-E, the first free one when placed, each base its own; saved in the base's record so a zone's DEFENDS link stays right whatever the records' order), OWNER AT START (none / red / blue), HOME (a team's home base: it can only be taken after that team's other bases are lost), RADIUS (3-20 wu), CAPTURE TIME (5-30 s) |
| **CORE** | TEAM (red / blue), HULL (1000-10000), placed in that team's home base. Its shield is up (no damage taken) except while the other team holds this team's home base. The thing you shoot is a real object of the map (the default is the base's own structure point, marked with a ring and a health bar; the map maker can place any Forge object on the marker as the core's look). Damage is counted by the existing damage hook (as the dropship hulls are, because many tags have 0 vitality) |
| **DROP POINT** | TEAM (any / red / blue / hostile), SHIP (by species / Pelican / Covenant dropship), YAW (where the ship comes from) |
| **FIREFIGHT OBJECTIVE** | KIND (DEFEND ZONE: keep enemies out of it for the time; HOLD ZONE: a player inside it for the time; DEFEND OBJECT: the object placed on it must survive, health as a core's; KILL BOSS: the round's bosses dead), ROUND (1-5), RADIUS, TIME (30-300 s) |
| player spawns | the existing SPAWNING items. Their GAME TYPE row gets FIREFIGHT and WARZONE. A Warzone spawn inside a base's radius is used only while the team holds that base (Warzone spawns at the bases you own) |

**Squad table** (`forge_mode_squads[]`, stable ids saved in files, only Halo
CE's own actor variants from the recipes above; a squad whose source map is
missing is skipped and named on the lobby screen):

| id | squad | members |
|---|---|---|
| 0 | Marines | marine assault rifle x4 |
| 1 | Armoured marines | marine_armored assault rifle x3 + sniper rifle x1 |
| 2 | Grunts | grunt minor plasma pistol x3 + grunt major needler x1 |
| 3 | Grunts and Jackals | grunts x2 + jackal minor x2 |
| 4 | Elite and Grunts | elite minor plasma rifle x1 + grunts x3 |
| 5 | Elites | elite minor x1 + elite major x1 |
| 6 | Stealth Elites | stealth elite plasma rifle x2 |
| 7 | Hunter pair | hunter x2 |
| 8 | Flood combat forms | combat human x2 + combat elite x2 |
| 9 | Flood pod | infection forms (one swarm) + carrier x1 |
| 10 | Sentinels | sentinel x3 + sentinel major x1 |
| 11 | Shade crew | a Shade with a Grunt |

**Boss table**: Elite commander (energy sword), Elite major, Stealth Elite
leader, Hunter, Flood carrier (huge), Sentinel major. A boss is one unit from
the squad machinery, with its toughness scaled (body and shield vitality)
and its name and health bar over it. It usually comes with escorts (a squad
of its species from the same table). Names come from our own invented list
(for example "Ironjaw", "the Red Reaver", "Old Thunder", "Ashkeeper",
"Nightglass"). None of them comes from another game.

## 3. Game options

Each mode's options are one struct with defaults and clamps, the same way as
`infection_settings`. The map maker's defaults are saved in the map variant
(section 4). The Forge lobby and the settings panel (Game, Forge and File
Share, a new Firefight / Warzone page) can change them for a match, and the
host sends what was played.

**Firefight**

| option | range (default) |
|---|---|
| sets | 1-5, or endless (3) |
| rounds per set | 1-5 (3) |
| waves per round | 1-5 (5); the last wave of a set's last round is the boss wave |
| lives | shared by the team: 0 = unlimited, 1-30 (7); +1 for each round cleared (0-3, 1) |
| starting difficulty | Easy / Normal / Heroic / Legendary (Normal) |
| difficulty ramp | off / each set / each round (each set) |
| skulls | off / each set adds one / all chosen ones from the start (each set adds one), from the map maker's skull list |
| round time | off / 3-15 min (off). When time runs out: the round is lost and the game is over, or a life is lost (game over) |
| allied AI | on / off: the PLAYERS team's spawn zones and placed Forge characters (on) |
| resupply between rounds | the map's weapons put back (on) |

Score: points per kill by kind (Grunt 10, Jackal 20, Elite 30-60 by rank,
Hunter 100, infection form 2, combat form 20, carrier 10, Sentinel 30,
major 50, boss: its POINTS), plus a round bonus. Each skull on multiplies
the score (x1.1 to x1.5 by skull). Game over: lives at 0 and no player
alive, or a failed round objective or round time.

**Skulls (owner, Nov 5).** Halo CE has no skull system. Firefight's skulls
are the Halo 2 skulls we already ship, under their Halo 2 names, their
effects applied to Halo CE's AI:
Mythic (enemy vitality x2), Catch (enemies throw more grenades), Black Eye
(shields recharge only by melee), Famine (dropped weapons half ammo),
Thunderstorm (enemies rank up: minor to major), Iron (a death costs two
lives), Blind (no HUD).

**Warzone**

| option | range (default) |
|---|---|
| point limit | 250-2000 (1000) |
| cores | on / off (on). Owner's rule: the point limit wins; destroying the enemy core wins early; a core's shield drops only while the other team holds that team's home base (and comes back up when the base is retaken) |
| core hull | from the CORE marker (3000) |
| points | player kill 5, AI kill by kind 1-10, boss its POINTS, base captured 50, each base held 1 every 5 s (each 0-100) |
| waves | the first one at 0:30, then every 30-300 s (90), from the spawn zones' timing |
| AI share | hostile 16 / red allies 8 / blue allies 8 (within the totals of section 5) |
| time limit | 0-60 min (20); when it runs out, the higher score wins |
| players | 2-16, red and blue; bots filling teams is a later layer (they need to target AI: the bot lane's area) |

A base's defenders (zones with DEFENDS) come at the start (or at their
zone's start minute) and HOLD inside the base's radius. While any of them is
alive the base shows as guarded and no capture progress is made. They don't
come back once killed. A defended base taken later isn't guarded again.
Warzone's hostile AI holds its spawn zone, the same as a Command HOLD with
its leash. A boss stays near its marker. Allied AI garrison their team's
bases. A capture works the same as Command's territories: more living units
of one team in the radius for the CAPTURE TIME, with players and AI counted.

## 4. The map variant: version 8

Version 8 of the .hmv format (forge_files.h; versions 5-7 are Forge's
teleporters, game type objects and physics, Oct 30). It is written only when
a layout holds a mode marker or mode settings. Every other layout is written
as before (version 1-7, byte-identical), so normal Forge variants stay
readable by older builds, and every version 1-7 file reads exactly as today.
An older build refuses a version 8 file as "another version", which is
already the rule.

- **New record kinds** (after `_forge_record_kill_zone`):
  `_forge_record_ai_zone`, `_boss`, `_base`, `_core`, `_drop_point`,
  `_ff_objective`. They take no path (`FORGE_FILE_NO_PATH`). The record's
  existing fields hold most of the data: team, position, yaw, `variant` =
  squad / boss / objective / ship id, `count`, `respawn_seconds` = Warzone
  interval, `game_types` = mode bits, `ai_team` = TEAM. The 12 reserved
  bytes become, **in version 8 and for these kinds only**, a `mode` field:
  radius (u8, quarter wu), rounds mask (u8), waves mask (u8), points (u16),
  toughness (u8), time seconds (u16), start minute (u8), index (u8: a boss's
  name id, a base's letter, a zone's defended base letter + 1), flags
  (u8: HOME, DELIVERY, comes back), 1 byte reserved and zero. For every
  other kind, and in every older version, they must still be zero.
- **Player spawns**: the game types mask gets FIREFIGHT (1 << 6) and WARZONE
  (1 << 7), version 8 only.
- **Mode settings block**: header flag bit 1, `FORGE_FILE_FLAG_MODE_SETTINGS`,
  puts a fixed 64-byte block between the records and the meta: version (u8),
  Firefight settings (24 bytes), Warzone settings (24 bytes), the skull list
  (u16), reserved zeros. The payload size and CRC cover it. With the flag
  clear, the layout is the same as today.
- **Checks** (forge_file_decode, before anything is used, for our files and
  for received ones alike): every new field is range-checked like today's
  fields (ids within their tables, masks within their bits, radius and times
  within their ranges, reserved bytes zero), at most 64 mode markers, at
  most one core per team, at most 5 bases. forge_files_test, the fuzzer and
  run_forge_files_test.sh (ASan/UBSan) get v8 cases: a good file, each field
  out of range, v1-v7 round trips unchanged.
- **File Share**: variants only, as today. A v8 variant is a normal map
  variant file, with no new file kind and no free text added.

## 5. AI budget

The owner's numbers, for both Vita and PC: **32 AI alive in total, at most
16 per team.** The groups are counted separately:

- **Firefight**: enemies (every hostile faction together) up to 16 alive and
  allies (the PLAYERS team: spawn zones and placed Forge characters) up to 16
  when both sides have AI; enemies may take the allies' unused share, up to
  32 in total (lead, Nov 5).
- **Warzone**: hostile up to 16; red allies plus blue allies up to 16 (8
  each by default).
- A wave squad that has no room waits, the same way Forge's and Command's
  characters do ("AI 32/32, 4 waiting"). A boss jumps the queue, but it never
  goes past the cap.
- One counter is used for everything (`command_ai_alive` and Forge's
  `forge_ai_alive`, made to agree). A Flood swarm counts as one. What the
  game spawns by itself (a carrier's infection forms) is not counted, the
  same as Forge today.
- Vita: the Command lane's memory path (pixels and samples served from the
  campaign map's cache copy, and its "Preparing campaign files" step) is a
  prerequisite for running either mode on the Vita. The 32-AI frame time is
  measured on Vita3K as a relative number, then on the dev Vita when it is
  back.

## 6. Network play

This uses the same model as Forge's AI today. The host runs the AI and the
mode, and the clients mirror it:

- A network Forge game (forge_net.inc) started as a Firefight or Warzone game
  sends the layout to joiners as a checked map variant (v8), so the markers
  and settings arrive the way any layout does. Only the host spawns, orders
  and scores. network_actors.c already gives the clients the host's AI.
- One new host-to-client message, `_forge_net_mode_state` (forge_net_protocol,
  host version `FORGE_NET_HOST_VERSION_MODES` 5), sent when something changes
  and once a second: set / round / wave, lives, scores, base owners and
  capture progress, boss list (unit index, name id, health), core hulls,
  skulls on, timers, game over. A client checks every field the same way the
  protocol checks requests (ranges, indices, its own copy of the tables) and
  never decides anything by itself. Players send no requests (there is no
  commander). Forge's host-version hello refuses older joiners from a mode
  game.
- Sides: Warzone puts players on red and blue the way team games do;
  Firefight puts every player on one team. The host forces this, the same
  way infection.c forces sides.
- Crossplay: the same rule as network Forge. A machine that does not answer
  the mode version is refused from that game only.
- Before the first network step, the mode-state message gets a security
  review (the owner's top priority for online play): the parser is fuzzed
  in net_fuzz_forge.c.

## 7. Shared changes in command.c: the thin command_squads.h API

command.c is all statics. After Command's steps 5-6 are in 1.2.0, this lane
(lead, Nov 5) adds a thin public API in `command_squads.h`, with no behaviour
change for Command mode (proved by Command's own runs, before and after), the
lead telling the Command lane which lines it covers:

1. `command_squad_spawn_team(team, composition, at, flags)`: a squad on any
   engine team (hostile: the species' own team, the same as Forge's DEFAULT
   AI team), not shown in the commander's list and never ordered by a
   commander or the AI commander.
2. `command_squad_order_move / _attack / _hold(squad, point or unit)` and
   `command_squad_living(squad)`.
3. `command_flight_send_to(drop point, yaw, ship, team, composition)`: the
   path is built from that point with `command_path_at`.
4. `command_territory_add(point, radius, capture seconds)` plus the owner
   and progress queries, and the ring drawing for them.
5. The HUD art helpers (`command_hud.h`): panel, band, fonts, glyphs.
6. `command_ai_alive_team(team)`.

Until that API exists, this lane builds the parts that don't need it (the
file format, the Forge objects, the lobby rows and settings). It doesn't
copy squad, flight or HUD code.

## 8. Order of work

1. **This spec** (report to the lead; questions below).
2. **Forge objects**: file v8 plus tests and fuzzing; the OBJECTIVES category
   and items, property rows, marker drawing (radius rings), save/load, host
   checks for network edits. Proof: forge harness with no new failures
   against 1.2.0's base (about 35 fail there already), forge_files tests,
   full-size screenshots of the markers and properties, gate, `ninja vita`.
3. **Firefight on Blood Gulch**, local: waves from the spawn zones (on the
   ground first, then by dropship), rounds and sets, lives, score, HUD, the
   end and the carnage report; then the boss wave and the difficulty ramp.
   Proof runs: a full set, game over by lives, a boss kill.
4. **Warzone on Blood Gulch**, local with one or two players: bases, hostile
   waves and bosses, points, the cores (shield down while the enemy holds
   the home base), HUD, carnage report.
5. **Network** (host-run, the mode-state message, its security review).
6. **Polish**: skulls, round objectives, settings panel pages, Vita3K check
   after the memory path, then more maps (Sidewinder, Death Island, Infinity,
   Ice Fields, Gephyrophobia, Danger Canyon). Halo 2 maps come later.

## 9. Decisions (Nov 5)

1. Names: FIREFIGHT and WARZONE (owner).
2. Skulls: the Halo 2 skulls we ship, Halo 2 names, applied to CE AI (owner).
3. Firefight: enemies may take the allies' unused share up to 32 in total;
   16 per team when both sides have AI (lead).
4. Warzone: first to 1000 wins, or destroy the enemy core early; a core's
   shield drops while the other team holds that team's home base (owner,
   Halo 5's rule).
5. Bots in Warzone: a later layer (lead).
6. command_squads.h: this lane adds it after Command steps 5-6 are in 1.2.0
   (16635ec9e) and this branch is rebased; no behaviour change for Command
   mode, proven by Command's own runs (lead).
