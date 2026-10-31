# Project Ark: lanes for Halo 2 in Halo CE

Halo 2 runs on our own native Halo CE engine port (the one behind Halo CE
for PS Vita). The game reads the player's own MCC Halo 2 maps at runtime and
converts them; nothing of Bungie's ships. The order is fixed:

1. **The full game on PC** (Linux/Windows): everything below that isn't ARM
   or Vita.
2. **ARM on the Raspberry Pi**: correctness and speed on ARM.
3. **The PS Vita.**

Each lane has one owner at a time. Pick a lane, tell BirchWood, and work on
a branch named `lane/<your-name>/<topic>`, based on `1.2.0` (pull requests go
into `1.2.0`). See CONTRIBUTING.md for building,
testing and the rules.

Agents (Claude, run by BirchWood) keep these areas, so please don't take them
without asking: **online and security** (lobbies, who may join a Halo 2 game,
the netcode, fuzzing), **vehicles and weapons**, and **integration** (merging
and testing every branch, yours included).

## Where the lanes stand (Oct 31 2026)

Live status is in the pinned tracker issue (#12). In short:

- **1. Campaign and AI:** running. Cairo Station reaches its end; a sweep of every mission is under way, then scripts, cutscenes, AI and skulls.
- **2. Visual parity:** plasma, bloom, sea, shields, suns, decals, glass and object lighting are in on PC. Weather plates and a few maps' skies are open.
- **4. Jolt physics:** vehicle hulls running behind a switch.
- **5. Multiplayer rules and feel:** map logic, player logic, vehicle damage and medals are in.
- **6. Sound and music:** map ambience and the mix are in. PC reverb is open.
- **7. Menus and HUD finish:** score panel, Territories, prompts and the post-game report are in; the Halo 2 menu's rows and mouse support are in testing.
- **9. Collection hub:** in `1.2.0`; game switcher in the lobbies.
- **12. Map picker:** one list by game, with map pictures in testing.

## Open lanes

### 1. Campaign and AI
Make the 15 campaign levels play like Halo 2.
- AI: Banshee and Phantom flight, Wraith mortar aim, Grunts panicking when a
  Brute leader dies (today only Elite leaders), Flood infection forms going
  to bodies (today a straight push), Enforcer and Heretic behaviour.
- Play each level by hand against MCC and file what differs (agents only run
  scripted playthroughs).
- Files: `port/linux/game/h2_ai.c`, `h2_scripts.c`, `h2_campaign.c`,
  `h2_cinematics.c`. Halo 2's scripts: the level's compiled scripts in the map
  (dump them with `HALO_H2_SCRIPT_DUMP=*`).

### 2. Visual parity with MCC
- Glass (`one_alpha_env`, off by default: `HALO_H2_GLASS=1`), the bright
  rubble at Outskirts' start, distant rain/snow layers (off:
  `HALO_H2_WEATHER_PLATES=1`), the plasma rifle's muzzle flame lean, the
  Scarab's material colour, and the ~11% of shaders whose templates aren't
  translated yet (the log names them as unknown templates when a level loads).
- Work from side-by-sides: MCC (Halo 2 Classic) next to ours at the same
  spot.
- Files: `h2_materials*.c`, `h2_level.c`, `h2_effects.c`, the renderer
  (`source/rasterizer`, `port/linux` d3d8/GL).

### 3. Live screens in cutscenes
- 7 cutscenes (Cairo, Metropolis, Delta Halo, Regret, The Great Journey,
  High Charity, the Sentinel Walls) show a live camera view on an in-world
  screen (`texture_camera` shaders). Needs a second render of the scene into
  a texture from the script's camera, plus the script calls. Several days,
  PC first.

### 4. Jolt physics
- Switch Halo 2 from the CE engine's physics (fed Halo 2's values) to Jolt
  Physics. A working prototype is on branch `eval/jolt`
  (`HALO_PHYSICS_ENGINE=jolt`: props and vehicle hulls). Tune against MCC
  (props, vehicles, ragdolls). Never Havok, never Havok code.

### 5. Multiplayer rules and feel
- Every game type against Halo 2's rules (Slayer, CTF, Assault, Territories,
  King of the Hill, Oddball, Juggernaut), spawns, Containment's 6 unset
  vehicle spots (what MCC Slayer spawns there), bots on Halo 2 maps.

### 6. Sound and music
- Mixing and volumes against MCC, music cues, dialogue variety, anything
  missing or too loud.

### 7. Menus and HUD finish
- Video and Audio options (values and layout), a live 3D player model on the
  Appearance screen, player rows (colour, emblem, rank), Select Variant,
  pickup prompts. Rule: MCC's files first, then Halo 2 Vista for anything the
  files don't decide (MCC runs on the Vista build). The main menu keeps the
  darker blue on purpose.

### 8. Halo 2 content inside Halo CE
- Halo 2 maps, weapons and vehicles (and dual wield, boarding) playable inside
  Halo CE itself, from the player's own files.

### 9. Collection hub
- One menu that launches Halo CE or Halo 2, each opening its own original
  main menu.

### 12. Map picker folders and campaign choice (ElDewrito menus)
With Halo CE's maps, Halo 2's 25 multiplayer maps, custom maps and MCC
mods, the ElDewrito ("Online" style) SELECT MAP list is far too long to
scroll on a Vita. And CAMPAIGN has to let the player choose which campaign
to play.
- **CAMPAIGN:** first choose the campaign (**Halo: Combat Evolved**,
  **Halo 2**, later others; a campaign only shows when the player has its
  files), then its missions and difficulty as today. Each campaign keeps
  its own saved game / last checkpoint and its own lobby scene, and
  remembers the last campaign picked.
- **Seamless saga:** finishing a campaign carries straight on into the next
  game's (Halo CE's The Maw and its credits, then Halo 2's opening), at the
  same difficulty, with the save following along, so the games play as one
  story. The player can still pick any campaign on its own, and a setting
  turns the carry-on off.

For SELECT MAP, a folder system:
- Top-level folders, e.g. **Halo CE**, **Halo 2**, **Custom maps**,
  **Mods** (MCC Workshop), and **Recent** / **Favourites**; a folder only
  shows when it has maps.
- Inside a folder: the maps in a sensible order (the game's own order for
  stock maps), with the map's picture and text as today.
- Fast with a pad: L/R (or the shoulder buttons) jump between folders, the
  list remembers the folder and map last used, B goes up a level.
- The same for the Forge lobby's map picker and anywhere else a long map
  list shows (game type lists if they get long too).
- Classic and Classic+ keep the original Xbox list (classic stays classic);
  the settings panel keeps every option reachable.
- Files: `port/vita/app0/menus/online/campaign.xml` and `multiplayer.xml` (the lobby's
  pickers), `port/linux/game/menu_functions.c` (the h3/online lobby's map
  list), the map list builders for custom maps and mods.

### 13. HaloMaps in File Share (custom map downloads)
From a tester's suggestion (Mister Anderson): get Custom Edition maps from
HaloMaps instead of needing the exact file already, built into **File
Share** as a new source beside friends' shares. **Target: the Halo CE Vita
1.1.x line** (1.1.2 or a later 1.1.x, branch from `release-1.1.1`, not `1.2.0`),
then carried into 1.2.0.
- **Map index (our Linode):** a small service listing HaloMaps' Custom
  Edition maps - name, HaloMaps download link, and the map's fingerprint
  (the hash the game compares when joining). Only fingerprints and links
  are stored: no maps re-hosted. Ask HaloMaps' admins first (their
  bandwidth); they may prefer to give us a list.
- **Join a PC game with a map you don't have:** the game asks the index for
  that exact fingerprint; if HaloMaps has it, "Download <map> from HaloMaps
  (size)?" - HTTPS download, unpack the .map (.zip first; .rar and installer
  .exe skipped), the fingerprint must match the host's exactly, then the
  same safety checks as map sharing (map validator), installed to maps/,
  joined.
- **File Share's HaloMaps tab:** browse/search the index, download, play,
  delete; mark maps known not to fit the Vita's memory.
- Security first: nothing installs unless its fingerprint matches and it
  passes the map checks; the index service is ours, HTTPS, signed list.
- Files: File Share's menus and `port/linux/game/map_share*.c`, the map validator, the Vita HTTPS download code
  (`posix_https.c`, `vita_update_download.c` patterns), a new service in the
  monitor-bot/Linode tools.

## Later lanes: wait for the PC game to be finished

These are listed so you can read up and plan, but **don't start the work
until BirchWood says the PC game is done.** Fixing for ARM or the Vita now
means doing it twice, because the PC lanes above still change memory use,
rendering and timing.

### 10. ARM / Raspberry Pi
- Build and run Halo 2 on the Pi (ARM). Find ARM-only bugs (alignment,
  signedness, float rounding), then speed. Earlier Halo work ran headless on
  the Pi, so the tooling exists.

### 11. PS Vita
- Memory: most campaign levels don't fit the Vita's tag cache yet (a fit
  test, `port/vita/tests/run_h2_levels_fit_test.sh`, reports each level),
  District's map is over its slot, and known savings are listed (duplicate
  Scarab collision, Halo CE animations left in Halo 2 levels, per-weapon arm
  models).
- Rendering fallbacks: per-vertex PRT, distortion and mesh particles are PC
  only today.
- Frame rate on real hardware. Jolt on the Vita (owner wants it).
