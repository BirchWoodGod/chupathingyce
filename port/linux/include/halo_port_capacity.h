/*
HALO_PORT_CAPACITY.H

Memory capacity of the native builds (Windows, Linux, Android), sized for the
session limits in halo_port_limits.h, which includes this file. Game sources
use these values only under #ifdef HALO_LINUX, so the byte-matching MSVC build
keeps the Xbox sizes (given in parentheses below).

Every machine in a session must be built with the same values: the game is
simulated in lockstep on every machine, and a pool that runs full changes the
simulation (an object or a deterministic effect is not created).
*/

#ifndef __HALO_PORT_CAPACITY_H
#define __HALO_PORT_CAPACITY_H

/* ---------- game state

The Xbox game state is 0x345000 bytes at 0x80061000 and ends where the tag
cache begins (0x803A6000). Cache files are linked to that tag cache address,
so the game state cannot grow in place. The native builds put a 16 MB game
state above the tag cache (which ends at 0x819A6000), inside the Xbox memory
window (0x80000000-0x88000000, port/linux/src/platform.h) and below everything
the window hands out top-down (texture and sound caches, Direct3D resources).

The CPU part holds about 13.6 MB of pools at the sizes below (the Xbox pools
fill 3,165,260 of its 0x305000 bytes); the GPU part holds only the decal
vertices, as on the Xbox. A change to a pool's size changes the game state's
layout: saved games of builds before it no longer load.

The desktop builds (the PC tier: not the Vita, Android, the servers or the
Vita's stand-ins) have a 64 MB tag cache, room for a Halo 2 campaign level's
tags and structure BSP (port/linux/game/h2_level.c; Outskirts needs 25 MB),
so their game state sits above that (0x803A6000 + 64 MB = 0x843A6000)
instead. A campaign save made with the game state at the old address is not
resumed (the level starts from its beginning: game_state.c's
game_state_persistent_storage_made_here), as on any move of it.

The PC tier's multiplayer map cache slots (cache_files_windows.c, three
files in z:\, sparse on Linux) are 128 MB, not the Xbox's 47 MB: a Halo 2
multiplayer level made from the player's MCC map (port/linux/game/h2_level.c)
is copied into one whole, and Headlong's is 52 MB (its tags, BSP, bitmaps
and the kit's weapons and vehicles). The Vita tier's slots are 64 MB (its
levels' textures at most 256 a side: Headlong's 54 MB). An Xbox or Custom Edition map is still
held to the Xbox's size where it is checked for the network and map
sharing (custom_edition_cache.c, map_share_protocol.c). */

#if !defined(HALO_VITA) && !defined(HALO_ANDROID) && !defined(__ANDROID__) && !defined(HALO_DEDICATED_SERVER) && \
	!defined(HALO_GXM_NULL) && !defined(HALO_NET_AS_VITA)
#define HALO_PORT_PC_TAG_CACHE 1
#define HALO_PORT_TAG_CACHE_SIZE 0x4000000 /* (0x1600000) */
#define HALO_PORT_GAME_STATE_BASE_ADDRESS 0x84400000 /* (0x80061000) */
#define HALO_PORT_MULTIPLAYER_CACHE_FILE_SIZE 0x08000000 /* (0x02F00000) */
/* a structure bsp's surfaces: a Halo 2 campaign level's biggest bsp has
more than the Xbox's 131072 (Old Mombasa's first 166343, Delta Cliffs'
137359), and a Halo 3 multiplayer level with its instanced geometry made
into the bsp more again (Longshore 361236, Icebox 370551, h3_level.c) - the
render's surface flags are bits, 64 KB at this size */
#define HALO_PORT_MAXIMUM_SURFACES_PER_STRUCTURE 0x80000 /* (0x20000) */
#else
#define HALO_PORT_TAG_CACHE_SIZE 0x1600000 /* (0x1600000) */
#define HALO_PORT_GAME_STATE_BASE_ADDRESS 0x81A00000 /* (0x80061000) */
#if defined(HALO_VITA) || defined(HALO_GXM_NULL) || defined(HALO_NET_AS_VITA)
/* the Vita tier's: 64 MB, room for its Halo 2 multiplayer levels (Headlong's
54 MB, Desolation's 53 MB; their tags 15-19 MB, bitmaps at most 256 a side
9-18 MB, the kit's data 11 MB). A slot is a file on the memory card
(z:\cache00n.map), read as the texture and sound caches ask for pieces of
it: its size costs the card's room (three slots, 51 MB more than the
Xbox's), not memory */
#define HALO_PORT_MULTIPLAYER_CACHE_FILE_SIZE 0x04000000 /* (0x02F00000) */
/* and the PC tier's surfaces a structure bsp: Old Mombasa's first has 166343,
Delta Cliffs' 137359 (the render's surface flags bits: 32 KB at this size,
the visibility's decorator and surface sets 32 KB each) */
#define HALO_PORT_MAXIMUM_SURFACES_PER_STRUCTURE 0x40000 /* (0x20000) */
#else
#define HALO_PORT_MULTIPLAYER_CACHE_FILE_SIZE 0x02F00000 /* (0x02F00000) */
#define HALO_PORT_MAXIMUM_SURFACES_PER_STRUCTURE 0x20000 /* (0x20000) */
#endif
#endif
#define HALO_PORT_GAME_STATE_CPU_SIZE 0xFC0000 /* (0x305000) */
#define HALO_PORT_GAME_STATE_GPU_SIZE 0x40000 /* (0x40000) */
#define HALO_PORT_GAME_STATE_SIZE (HALO_PORT_GAME_STATE_CPU_SIZE+HALO_PORT_GAME_STATE_GPU_SIZE)

/* ---------- AI

The Xbox's sizes. Upstream's co-op makes these four times larger (and the
game state 4 MB more) for its extra enemies (port/linux/game/coop_enemies.c);
the Vita keeps the campaign's: a larger game state would leave single
player's saves behind (their layout) and take memory the Vita does not have,
and its co-op host has no extra enemies (network.coop_enemies_mode "none",
port_config.c). With these the extra enemies find no room
(coop_enemies.c leaves a level's 256 actors to it). These pools are a host's
only: a client of the distributed netcode runs no AI, and as one (Crossplay
on) it joins a PC co-op host whose pools are these four times over; the AI
units it drives go in a table of their own, which holds that host's 1056
(port/linux/game/network_actor_table.h; docs/crossplay.md 6.2). */

#define HALO_PORT_MAXIMUM_ACTORS 256 /* (256) */
#define HALO_PORT_MAXIMUM_PROPS 768 /* (768) */
#define HALO_PORT_MAXIMUM_SWARMS 32 /* (32) */
#define HALO_PORT_MAXIMUM_SWARM_COMPONENTS 256 /* (256) */

/* ---------- objects */

#define HALO_PORT_MAXIMUM_OBJECTS_PER_MAP 8192 /* (2048) */
#define HALO_PORT_OBJECT_MEMORY_POOL_SIZE 0x800000 /* (0x100000) */
/* each of the two reference lists of every cluster partition (collideable
objects, noncollideable objects, lights) */
#define HALO_PORT_MAXIMUM_CLUSTER_REFERENCES 8192 /* (2048) */
#define HALO_PORT_MAXIMUM_RENDERED_OBJECTS 1024 /* (256) */
#define HALO_PORT_MAXIMUM_CACHED_OBJECT_RENDER_STATES 1024 /* (256) */
/* objects one explosion can damage */
#define HALO_PORT_MAXIMUM_AREA_OF_EFFECT_OBJECTS 256 /* (64) */
/* object references shared by all script object lists */
#define HALO_PORT_MAXIMUM_LISTED_OBJECTS_PER_MAP 1024 /* (128) */

/* ---------- effects, particles, lights and sounds */

#define HALO_PORT_MAXIMUM_EFFECTS 2048 /* (256) */
#define HALO_PORT_MAXIMUM_EFFECT_LOCATIONS 4096 /* (512) */
#define HALO_PORT_MAXIMUM_PARTICLES 8192 /* (1024) */
#define HALO_PORT_MAXIMUM_PARTICLE_SYSTEMS 256 /* (64) */
#define HALO_PORT_MAXIMUM_SYSTEM_PARTICLES 4096 /* (512) */
#define HALO_PORT_MAXIMUM_CONTRAILS 1024 /* (256) */
#define HALO_PORT_MAXIMUM_CONTRAIL_POINTS 8192 /* (1024) */
#define HALO_PORT_MAXIMUM_LIGHTS_PER_MAP 4096 /* (896) */
/* Each object's light volumes and such (a Halo 2 campaign level's filled the
Xbox's 64: 03a's late Phantom had no antigrav glow, the Scarab's beam was never
drawn). The PC tier's: its game state has moved since 1.1.1 already. The
other tiers keep the layout of their saves; a Halo CE level stays at 64
(widgets.c). Nothing in the simulation hangs on a widget, so tiers may differ
in a session */
#ifdef HALO_PORT_PC_TAG_CACHE
#define HALO_PORT_MAXIMUM_WIDGETS 1024 /* (64) */
#define HALO_PORT_MAXIMUM_LIGHT_VOLUMES 1024 /* (256) */
#else
#define HALO_PORT_MAXIMUM_WIDGETS 64 /* (64) */
#define HALO_PORT_MAXIMUM_LIGHT_VOLUMES 256 /* (256) */
#endif
#define HALO_PORT_MAXIMUM_GAME_LOOPING_SOUNDS 4096 /* (1024) */

#endif /* __HALO_PORT_CAPACITY_H */
