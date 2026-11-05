# Command mode: a commander game type under Forge (design, Nov 5 2026)

Name: **Command mode**, "COMMAND" in the menu. The label lives in one place:
`COMMAND_MODE_NAME` in `port/linux/game/command.h` plus its lang key
(`"COMMAND"` in `port/vita/app0/lang/es.txt`). It is an original mode built
from Halo CE's own units and maps, read at runtime from the player's own
files. It takes nothing from any other game: no name, leaders, units, maps,
UI or look. Nothing of Bungie's or Microsoft's goes in the repo, and no
built or converted level files go on the card.

Owner decisions (Nov 5) are folded in below. Where an item names a
decision, the number refers to section 13.

## 1. What it is

A team game type, picked like CTF or Slayer: **UNSC (red) vs Covenant
(blue)**. Each side has one **commander**. Everyone else plays on the ground
as in any team game, and ground players give no orders (decision 4). The
commander sees the map from above, orders the side's AI squads, and can
**drop into any of the side's units** to play it first-person. Leaving hands
the unit back to its AI. When no human takes a side's commander seat, an
**AI commander** plays it (decision 3).

It stays a simple objective game in feel. A variant uses **territories**
(AI squads can hold them), a **flag** (players carry it), or both
(decision 2). The economy only feeds the objective.

**Maps:** Blood Gulch only for now; it is built and proven first. Later,
and not set up yet: Sidewinder, Death Island, Infinity, Ice Fields,
Gephyrophobia, Danger Canyon. Halo CE big maps and Halo CE units only
(decision 5). Halo 2 maps come later.

## 2. The core loop

1. The round starts. Each side's **HQ is the map's own base**, with one
   infantry squad and a little income.
2. **Supply points** are territory circles placed per map. A side takes one
   by having more living units in it than the other side (players and AI
   both count). While a side holds a supply point it earns income every
   few seconds. Each HQ also pays a small trickle.
3. The commander spends resources on **HQ upgrades** (decision 1). An upgrade
   makes the games' own objects appear on the base:
   - **Barracks**: infantry squads can be bought (and arrive faster).
   - **Vehicle bay**: a vehicle spot where Warthogs, Ghosts and Scorpions
     appear, and the UNSC Pelican carries a Warthog.
   - **Defence**: the games' own turrets on the base, AI-manned.
   - **Supply**: more HQ income; crates appear on the base.
   Each upgrade has a cost and a short build time with a progress bar.
   Destroying the objects it placed (turrets, the vehicle spot's vehicle)
   removes their effect until they are rebuilt. Further upgrade levels come
   later.
4. **Reinforcements arrive by dropship** (section 6). A free wave comes
   every 60 s, so a side with no resources is never locked out. Bought
   squads come on the next flight.
5. **Objective**: a side scores while it holds an objective territory, or
   by capturing the flag (players carry it; the commander can carry it after
   dropping into a unit). The first side to the score limit wins, or the
   higher score when time runs out. The HQ can't be destroyed in v1.

## 3. The Command setup (placed once per map, saved like a Forge variant)

New Forge marker kinds, made like the SPAWNING category's markers
(forge_spawns.inc: no tag of the map's, saved in the map variant):

| marker | per map | what |
|---|---|---|
| HQ (team) | 1 per side, at the map's base | squads gather here; the commander's camera starts here |
| Landing spot + flight path (team) | 1 per side | where the side's dropship hovers, plus 2-4 path points in and out |
| Upgrade spot (team, kind) | a few per side | where an upgrade's objects appear (turret, crates, vehicle spot) |
| Supply point | 2-6 | a territory circle that pays income while held |
| Objective | 1-3 (territories) / the map's flag stands | scoring |

The game type is offered on a map only when a saved variant of it has the
setup. The map variant version is bumped for the new marker kinds; old
variants still read. Blood Gulch's setup ships as our own data (marker
positions only).

## 4. The map built out at load, in memory

A multiplayer Blood Gulch lacks the AI characters (actor variants, their
units, weapons, animations, sounds), the Pelican and the Covenant dropship,
and some upgrade objects. When a Command game starts, these are taken from
the **player's own Halo CE campaign maps** and added to the loaded map's
tags, **in memory**, the same idea as the Halo 2 direct path: nothing is
shipped, and no map or pack file is written to the card.

- Machinery to reuse:
  - scene_pack.c's builder (`build_tags`: a recipe's root tags and
    everything they reference, from the source map).
  - `scene_pack_place_tags` and scene_packs.c's commit, which put the tags
    after the map's own in the tag table.
  - The Halo 2 kit's `scene_pack_filter`, whose pixels and samples are not
    copied: each stays at its offset in its source and is read from there.
- **Built (Nov 5):** `scene_packs_load_in_memory(name)` builds a recipe
  through `scene_pack_build_many` with a `memory:` pack path. The pack
  comes back as bytes in the build's result, and nothing is written: no
  .pack, no .ok record, no .zidx source index. The game then reads the pack
  through `fmemopen` (a system temporary file on Windows, never the card).
  The recipes are `command_marines` (with dialogue: nothing stripped),
  `command_covenant` and `command_dropships`, all our own text. File packs
  build byte-identically to before (scene_pack_test buildmany, compared with
  1.2.0's builder), and a memory build's bytes equal the file build's.
- **Memory per map (PC, measured):** 9.6 MB of tag cache, plus pixels and
  samples held in RAM: marines 61.7 MB (dialogue included), Covenant 30.8 MB,
  dropships 3.7 MB. Each takes about 1 s to build at a Command game's start.
  That RAM cannot fit on the Vita. There, pixels and samples will be read by
  offset from the source campaign map's existing decompressed cache copy
  (Halo CE's map cache; lead OK, Nov 5), and only the tags stay in memory.

## 5. The commander's view and controls (built: the camera step, Nov 5)

The commander's own unit stays hidden and unhurt where it stood, as Forge's
monitor leaves the Spartan. The camera looks down at a fixed tilt of 55
degrees at a **focus** point on the ground, 8 to 45 wu along its line. The
focus height follows the top of the ground under it (a base's roof, not its
floor), eased so hills don't jolt it. Where the level stands between focus
and camera, the camera comes in at once and eases back out, and it is held
above the ground under it, so it never sees from inside a hill or a roof.
On a pad the focus is the **cursor** (the screen centre). On PC the mouse
pointer is free over the view (ui_widget.c hands it to command.c while no
menu is up).

The world shows rings on the ground: one under every unit (the chosen
squads' bright green, the others' blue, the enemy's red), the cursor, the
growing circle while A is held, and the chosen squads' order points. Each
ring point sits on the ground under it.

| action | Vita | pad (Xbox / PlayStation) | PC |
|---|---|---|---|
| **in and out of first person**: into the chosen squad's unit, with none chosen into your own; back up from any unit | Select + D-pad up | Back + RS click / Share + R3 | Tab |
| pan (speed scales with zoom) | left stick (L: faster) | left stick (LT/L2: faster) | W A S D or the screen's edges (Shift: faster) |
| turn about the focus / zoom | right stick across / up-down | right stick | Q, E / wheel |
| choose the squad at the cursor; held: a growing circle chooses every squad in it | Cross | A / Cross | left click; left drag: a box |
| all your squads | D-pad right | LB / L1 | Ctrl + A |
| camera to your base; twice: to the last alert (a squad of yours hurt) | D-pad left | RB / R1 | B |
| order at the cursor: ground = MOVE (several squads spread on a ring), an enemy = ATTACK | R | RT / R2 | right click |
| hold where they stand | Square | X / Square | H |
| drop in (extra) | Triangle | Y / Triangle | - |

The HUD's hint line and the Forge menu's CONTROLS panel name the buttons as
the player's button icons show them (HALO_BUTTON_ICONS: Xbox, PlayStation,
keyboard), with the in-and-out combo first.

## 6. Dropships (after the core)

UNSC reinforcements come by **Pelican**: it flies to the side's landing
spot, hovers, drops the squad and leaves. With the vehicle bay upgrade it
carries a Warthog underneath, as in the CE campaign. The **Covenant
dropship** drops Grunts, Jackals and Elites, or a Ghost for vehicles. The
flight is a **fixed path** from the setup's path markers: the dropship
object is moved along it by command.c (positions, velocities and facing
eased in and out each tick), not flown by the AI. Its riders sit in its
seats (the campaign's own seats) and get out at the hover, the way the
campaign's dropships unload. A dropship can be shot down: if it is
destroyed before the drop, its squad is lost. Its tags come from the
in-memory build out (section 4; Forge's `dropships` pack names the same
tags today).

## 7. Squads and orders on the existing AI (built)

A squad is command.c's own table: a side, up to 4 units, the order and its
point, and each member's place on a ring around that point (each place on
the ground under it, with its own walkable surface for the path search).
Each unit gets a free actor, the same way Forge places a character
(`actor_customize_unit`, `ai_scripting_attach_free`), on the side's team.
The actor is kept always active (`force_active`), because a dormant actor
is not updated and the order would never reach it.

No new AI: the orders steer the engine's actors the same way Halo 2's
command scripts do (`h2_ai_actor_orders`). One hook in actors.c,
`command_actor_orders`, runs after the action's own control and does
nothing unless Command mode runs. It calls `actor_move_to_point`, which
uses the AI's own path searches over the level's walkable surfaces.

- **MOVE**: each member goes to its place in the combat stance. In the
  asleep or alert stance the engine stops or slows the move, a relaxed walk
  of 0.35 wu/s; the combat stance runs at about 2 wu/s. Members fight as
  they go. When all are within 2.5 wu, the order becomes HOLD.
- **ATTACK**: the members magically see the target (as `ai_magically_see_unit`).
  A member with a target of its own fights it; otherwise it closes on the
  target's position, which is followed each frame.
- **HOLD**: the actors' own behaviour, but a member more than 6 wu from its
  place is walked back to it.
- **FOLLOW** (later): the point is a unit's position.

## 8. Dropping into a unit and leaving (built)

`players_set_local_player_unit` (the old cheat_bump_possession path)
puts the player in the unit. Its actor **stays attached**: an actor gives
its unit no control while a player has it (actors.c). Leaving puts the
player back in the hidden commander unit, and the actor drives the unit
again on the next tick, with its squad's order. If the unit dies, the
player goes back above the map. One player per unit, and only the
commander's side. In network play (later) the host does the same through
`network_player_attach_unit`.

## 9. Multiplayer (later)

Network play uses the existing Forge networking (forge_net.inc, host
authoritative) and the AI sync (network_actors.c: only the host runs the
AI). New client-to-host requests: `order`, `possess` / `release`,
`upgrade`. The host sends the squads table, resources, territory owners and
scores, upgrade progress and dropship flights. The host checks every
request: the asker must be that side's commander, the squad and unit must
be his side's, the cost must be paid, and positions are clamped to the map.

## 10. AI commander (last)

When a commander seat is empty, an AI commander buys upgrades on a fixed
priority (barracks, then supply, then vehicle bay, then defence), sends
squads to the nearest supply point or territory it doesn't hold, and holds
what it has. It uses the same order code as a human commander.

## 11. Order of work, and what is proven

1. **Core (done on PC, Blood Gulch):** commander view, squads, orders,
   drop in and leave. Proven by harness runs; see the lane report.
2. Dropship drops: path markers, Pelican and Covenant dropship, shoot-down.
3. HQ upgrades and the economy: supply territories and the HQ trickle.
4. Objectives: territories and flag.
5. AI commander.
6. Map built out at load in memory (section 4). This replaces the prototype's
   Forge packs, and it is needed before step 2 ships.

Later: network play, the free mouse pointer, upgrade levels, more maps, the
Vita version, Halo 2 maps.

## 12. Vita budget

The engine and Forge cap is 32 AI alive (FORGE_MAXIMUM_AI). The owner's
Vita target is 30 fps with 15 bots, and actors cost more than bots.

| | PC | Vita (first) |
|---|---|---|
| AI alive, both sides | 32 | 16 |
| squads per side | 4 | 2-3 |
| units per infantry squad | 4 | 3 |
| vehicles per side | 3 | 2 |
| humans | 8 | 4 |

The caps are one table in command.c. A squad waits for room the way Forge's
characters do. The Vita numbers will be measured on the dev Vita after the
PC loop is right, not guessed, and the build-out's memory (section 4) is
part of that measurement.

## 13. Owner decisions (Nov 5)

1. HQ = each map's own bases, with upgrades in the base (no free build pads
   in v1).
2. Objective: territories and flag; a variant uses either or both.
3. An AI commander plays the seat when no human takes it.
4. Ground players give no orders.
5. Halo CE big maps and Halo CE units only; Blood Gulch only for now.
6. Name: "Command mode", "COMMAND" in the menu.
7. Reinforcements arrive by dropship on fixed paths; dropships can be shot
   down.
8. The map is built out at load, in memory, from the player's own campaign
   maps; no built or converted files.
