# Lane feat/h2-level-at-load: a Halo 2 level with NO level file

Owner (Nov 4): "the rebuilt feature completely scrapped". A Halo 2 level must play from MCC's own files
(the map, shared.map, single_player_shared.map, mainmenu.map, textures.dat, sounds_*.dat, h2_fonts) with
nothing made on disk: no <level>.map, no .h2rec/.h2hud/.h2menu/.h2art, no builder, no on-device make.
Lead (12:31): insider.5 ships only when the builder is fully gone; no "slim level made on the device"
stepping stone - the target is the file-less level straight away. Section 7b marks the independent
pieces for a split across agents.

Worktree ~/halo-test-out/h2rest on 1.2.0 cbce4173e (world step 2 in: stub BSPs, bsp_write at load).
Harness: ~/halo-test-out/h2rest-runs (run.sh = the switch-on lane's runner on this tree, gxm-null, the Vita's
memory; gate-h2rest.sh = tools/gate.sh on this tree, no push).

## 1. What the builder makes today, and who reads it

h2_level_build_made (port/linux/game/h2_level.c 17582-21358) in order:
1. open the MCC map (h2_cache_open), its first structure BSP; level_gather (BSP materials/shaders/sky/
   fog/water/instances); a campaign level's other BSPs (bsps_gather); bump maps; objects_gather +
   decals_gather; h2_weapons_gather; h2_effects_gather; shader_model_maps_make; h2_menu_make (writes
   .h2menu/.h2art); h2_bipeds_gather; h2_ai_gather; kit_load (h2kit.pack: the scene pack made once per
   card from the player's bloodgulch.map + shared.map).
2. the FILE: header (0x800) | the kit's data (pixels+samples the level uses, kit_compact) | the bitmaps'
   pixels (textures.dat's inflated, cut to the tier's side; the MADE ones: effect sheets, HUD sheets,
   sky/water/bump/tint bakes - bitmap_made, 27 call sites) | lightmap atlases (none with the world at load)
   | [tags written below] | the structure BSPs (a stub each with the world at load) | the kit diff
   (kit_at_load) | the tag data | zlib tail.
3. the TAG DATA (struct region tags, link XBOX_TAG_CACHE_ADDRESS 0x803A6000): tag header (0x28) | the
   instance table (0x20 x tag_count) | the kit's tags copied in and re-linked (kit_relink) | the level's
   tags' names | then the writers, in THIS order: looping sounds' and sound environments' roots, vessel/
   music sound copies, the scenario (h2_scripts_write, BSP block, starting locations, decal palette,
   starting profiles, trigger volumes, BSP switches, object names, netgame equipment + vehicle palette/
   placements, campaign item placements, bipeds' placements, netgame flags, starting equipment, powerup
   times), item collections (itmc), planar fogs, skies, the instanced geometry's coll+scen/mach tags,
   model shaders (soso), the vertex/index tables, the models (model_made_write), the objects + graphs +
   collision models, h2_weapons_write, h2_bipeds_write, h2_ai_write, h2_effects_write, the shaders (one
   writer per kind), the bitmap tags (bitmap_write: file offset + size of the pixels), decals,
   h2_effects_bitmaps_write, the lightmaps bitmap (empty with the world at load).
4. the header fields the ENGINE reads (cache_files*.c, game_manager.c, h2_*.c): 'head'/5, file length (8),
   tag data offset (0x10) and size (0x14), name (0x20), build string (0x40), map type (0x60: 1 MP), the
   checksum (0x64), 'h2lv' (0x700), the world stamp (0x704), source size (0x708), kit sound dats (0x70C),
   lighting key (0x710), materials version (0x714), effects signature (0x718), caps word (0x71C), the sun
   (0x720-0x72C, h2_shadows), the tag cache room (0x730), model LOD (0x734), the library identity (0x738),
   the part table (0x740 'h2pt'), the load-tags ranges (0x780 'h2lt'), the kit record (0x7C8 'h2kt'),
   'foot' (0x7FC).
5. what is read FROM THE FILE after the tags: the structure BSP stubs (cache_file_read at the scenario's
   BSP block's file offsets, cache_files.c 2150-2380, then h2_world_structure_bsp_read fills the room),
   the bitmaps' pixels (xbox_texture_cache.c -> cache_file_read_bitmap; h2_texture_stream.c the mips),
   the kit's sound samples (xbox_sound_cache.c -> cache_file_read at samples.file_offset: the kit data
   copied into the file), the kit diff (h2_kit_load_fill). Halo 2's own sounds already come from
   sounds_*.dat (h2_sound.c, the sound cache's own source), the kit's bitmaps' pixels from the kit data.
6. the SIDE FILES: <level>.h2hud (h2_hud.c; HALO_H2_HUD_AT_LOAD makes the sheets from the map and still
   reads a widgets file "<map>.h2hudl" it writes itself), <level>.h2menu + mainmenu.h2art (h2_menu.c),
   <level>.h2rec (h2_models_load.inc: the effects' references into at-load collision models),
   h2kit.pack + h2kit.base (the kit; also a scene pack recipe's folder, scene_packs.c), emblems.h2emblem
   (h2_emblem.c), .texcache (PC tier sidecar), .made; game_manager.c deletes an outdated level's set.

The engine already has every hook a file-less level needs:
- cache_files_windows.c's IN-PLACE slot (in_place_attach, 563): a precache of a made level attaches the
  file to a cache slot with its header and copies nothing; the read dispatch (2479) reads the slot's
  file. A header made in memory and a slot with NO file is the same shape.
- the read dispatch already has three sources besides the slot's file: custom_edition_cache_read (per
  map), scene_packs_read (offsets from SCENE_PACK_FILE_BASE 0x70000000 served from each loaded pack's
  own file), h2_texture_sidecar_read (per bitmap tag). A fourth, "the direct level's window", is the
  same table entry (cache_request_custom_edition[]).
- the tags: h2_load_tags.h's makers already write tags into the tag cache at load with real addresses
  (the models lane's "region over the tag cache": struct region with link = the cache's base, b.fixed);
  the world lane's bsp_write runs at load into the BSP's room. Every writer of h2_level.c takes a
  struct region, so the SAME writers produce the same bytes into the tag cache instead of a file buffer.

## 2. End state: the direct level

A level named by a Halo 2 map that has no level file is a "direct level": h2_level_direct_load(name)
makes, in memory, exactly what h2_level_build_made + the loader made together, with the gathers run
once and the writers writing into the tag cache:

```
map_loaders.c halo2_resolve(name)  -> h2_level_direct_prepare(maps_directory, name): the map opened,
   the HEADER made in memory (section 3), a cache slot attached with no file (cache_files_windows.c:
   direct_attach: header set, map_file->file none, in_place_pending as a made level's), path = a marker
   "d:\halo2\maps\<name>.map" (the MCC map itself names the level: no file in halo2\levels)
cache_file_open(name)              -> the slot's header (unchanged)
scenario_tags_load                 -> for a direct level: no cache_file_read of the tag data; instead
   h2_level_direct_make(tag_cache_base, TAG_CACHE_SIZE, &tag_data_size): the kit's tags placed first
   (from h2kit.pack, scene_pack_load_file straight into the cache, kit_relink to the real base), the
   table and names, then every writer of section 1.3 in its order into a region over the tag cache
   (link = base, fixed capacity = the cache less the BSP room); then the existing sequence as today:
   h2_load_tags_make (the models'/effects' makers: their ranges recorded in the in-memory header the
   same way, or - better, once all lanes are at load - called directly in table order), tag check,
   h2_*_map_loaded hooks
structure BSP load                 -> the scenario's BSP block names a file offset in the direct window;
   the read dispatch serves the stub (0x18+0x288 bytes, kept in memory) and h2_world_structure_bsp_read
   fills the room as today
cache_file_read(offset)            -> the dispatch's new source for offsets in the direct window:
   [H2_DIRECT_KIT_BASE, +pack data size): h2kit.pack's data section (the kit's samples and pixels; the
     kit is rebased to this window instead of kit_data_offset - no kit_compact: the whole pack's data is
     the file, 28 MB on the card already; nothing copied)
   [H2_DIRECT_BSP_BASE, +k*0x1000): the BSP stubs
   the bitmaps (by bitmap TAG, not by offset): textures.dat's own, the world lane's cut 3a; the made
     DERIVED maps (multipurpose/plasma/multichannel/bump/tint copies: section 5) made again on demand
     from textures.dat by the same conversion code; the menu's and HUD's sheets never go through the
     cache (made into GPU textures as the HUD-at-load does)
unload (cache_file_close / map change) -> the direct level's memory let go: the made pixels, the stubs,
   the slot detached
```

No level FILE is written or read anywhere; the kit pack and the emblem pack are the only files the game
makes for Halo 2 (once per card; the emblems are the owner's call, the kit is the effects lane's).

### What goes, in the end
h2_level_cache_path/h2_level_build/h2_level_build_made's file half (the stream, the pixels' pass, the
lightmaps' pass, the stub/kit-diff/tag writes, the header write, the staleness test, the part table),
the on-device make (h2_loading_build_begin's progress bar becomes the load's), HALO_H2_BUILD_LEVELS,
h2_level_menu_make (the menu made into memory), the .h2hud/.h2hudl/.h2menu/.h2art/.h2rec readers and
writers, game_manager's outdated-level sweep for Halo 2, Setup's --build-levels (tools/installer:
PLAN.md section 4 lists it), tools/package_pc.py --h2-builder, the builder tests.

## 3. The header made in memory

struct cache_file_header built by h2_level_direct_header(): 'head', 5, file_length = the direct window's
end (so the BSP range check "file_offset <= file_length" holds), tag_data_offset = 0 (unused: no read),
tag_data_size = what the make used, name, "01.10.12.2276", map type (the scenario's netgame items), the
checksum: the Vita tier's hash of (engine make version, the MCC map's header, the tier), 'h2lv' (the
engine's tests "is a Halo 2 level": cache_file_is_halo2_level, game_manager, h2_caps, in-place logic
excluded), 0x704 the make version (h2_level_header_stamp_current must say current: nothing is ever
"outdated" again - game_manager's sweep sees no files), 0x708-0x71C as today (h2_caps_level_lifted reads
0x71C; h2_lighting its key), the sun at 0x720 from h2_shadows_sun_from_cache (h2_shadows then reads the
header in memory, not a file - small edit in h2_shadows.c), 0x730 the tag cache room = tags + the biggest
BSP's stub + its world room (h2_world_structure_bsp_room reads the scenario BSP block's word 0xC as
today), 0x734 model LOD, the part table (kept for the menu/HUD code that asks a part's version; all
"this game's"), 'h2lt' ranges only while the models/effects makers still run through h2_load_tags_make.

## 4. Tag cache layout, sizing, order and ids

Layout (unchanged from a made level, so every A/B and compare tool holds):
```
base: tag header 0x28 | instances 0x20 x N | kit tags (h2kit.pack tags_size, ~7-8 MB) | names |
      the level's tags in the writers' order (section 1.3) | [16-aligned] load-tags ranges' room
      (models 'h2md'/'h2mw', effects 'h2fx' - until they are direct calls) | [0x1000] BSP stub + world
      room (the biggest BSP's: bsp.link in the scenario's BSP block)
```
Size (Vita large tag cache 44 MB; PLAN's numbers): Lockout 6.3 MB level tags + 8.5 MB at-load models +
BSP room ~1.7 MB -> ~17 MB; Zanzibar ~7 + 10 + 4.5 -> ~22 MB; Outskirts 9.6 + ~20 + BSP -> ~33 MB;
Cairo 10.8 + 11.2 + 30.4 -> 52 MB: DOES NOT FIT the Vita today (models lane's issue, PLAN section 5;
not this lane's but it bounds the end state: Cairo stays a PC/Vita3K-only direct level until it fits).
The direct make adds nothing to the tag cache: the same tags, the same room.

Order and ids: the table is the formula at h2_level.c 18007-18175 - kit tags [0, kit_count) in the pack's
order; scenario; sbsp; lightmaps bitmap; shaders [build->shader_count]; bitmaps [bitmap_count];
instances' coll [scenery_count]; scen/mach [scenery_count]; soso [soso_count]; models [model_count];
objects [object_count]; graphs; objects' collision; objanim collision; object names (ustr); itmc
[itmc_count]; planar fogs; skies; weapons' tags (h2_weapons_tag_count); bipeds'; effects'; the sounds'
(vessels, music, loops, environments: fixed counts); AI's; decals; the other BSPs; [load test]. Every
count is a function of the MCC map's tags and the kit's recipe, read in a fixed order (block order of the
scenario, the BSP's materials in cluster order, the objects by placement order, the weapons by the
netgame/profile order): the same MCC files give the same table on every machine. Tag ids = tag_id(i)
(index + the salt), so the network's tag indices agree across machines when their tables agree.

Determinism rules the make must keep (and the proof is the byte compare of section 7):
- no env-dependent branch inside the make but the documented switches (the tier: h2_caps_tier; model_lod;
  HALO_H2_* debug knobs are harness-only); a gather that would SKIP something for want of memory fails
  the load instead of making a different level (the world lane's world_trouble rule - keep it);
- the kit is one pack per recipe (recipe hash in the pack): two machines with the same recipe have the
  same kit tags in the same order (Setup's and the Vita's own are byte-identical by design: kit_base);
- the same bytes at the same offsets on every load of one machine: region_alloc is sequential, nothing
  allocates from a hash of a pointer. This matters because a script global can hold a tag-cache ADDRESS
  (the models lane's hs-globals-at-tick-1 finding): tick hashes, replays and saves on one machine need
  identical layouts load to load. Across machines addresses already differ (the PC's base is not the
  Vita's); the network carries indices, not addresses, so order is what crossplay needs;
- the h2 network identity (h2_level_network_identity: builder versions + lighting/effects/materials/caps
  keys + the MCC map's header + size) stays the join gate; "builder version" becomes the make version.

## 5. Memory at load (the Vita)

Today the level is MADE before physical_memory_tag_cache_fit grows the tag cache (h2_level_cache_path
runs in the resolve step), so the build has the 44 MB the cache will take; at load the direct make runs
with the cache already held. Budget on the Vita: C heap 48 MB (28-34 MB in use with the menus), large
tag cache 44 MB, memory window ~27 MB (h2_cache's inflated chunks, h2_level_window_alloc), the build
heap (h2_build_heap.c: free user RAM less 8 MB; what the gathers malloc). What the direct make needs
beyond today's at-load makers (proven: Outskirts world+models at load on Vita3K: C heap 41.4 MB in use,
7.8 MB free at the tightest):
- the kit: read straight into the tag cache (no window copy, no spill): 0 extra;
- the level's tags: written into the tag cache (no region buffer, no spill): 0 extra (today's build held
  the 6-11 MB tag region in the build heap);
- the gathers: sequential per system, each freed once written (as the models makers do):
  weapons+HUD, effects, bipeds+AI, scenario/objects/decals, shaders. The build's measured peak is the
  bipeds' gather (+20 MB on Cairo, trimmed now by the models lane); the writers' peak 35 MB on Cairo
  INCLUDED the tag region and the kit copy (18 MB together) which are gone here;
- the MADE bitmaps' pixels (section 2) - MEASURED (this harness, Vita memory, Nov 4; HALO_H2_MADE_PIXELS
  lists them): Lockout 409 bitmaps 11,784 KB; Zanzibar 415, 12,045 KB; Outskirts 490, 20,551 KB; Cairo
  494, 25,989 KB. Far too much to keep resident on the Vita. Lockout's by kind: h2\bitmaps 5,393 KB (164:
  the per-shader DERIVED maps the engine's shader kinds need - "<texture> multipurpose", "plasma",
  "multichannel", "alpha bump", tints -, A8R8G8B8 256x256 mostly: a channel rearrangement or a bake of
  one or two textures.dat textures each); h2\menu 4,852 KB (14: the pause menu's fonts and dialog panes,
  512x512 A8R8G8B8: the MENU part's); h2\hud 1,156 KB (218 DXT sheets: HUD_AT_LOAD makes these already);
  h2\characters 384 KB (13). So the direct level needs no "made pixels window" at all but THREE sources:
  (i) the menu's 4.9 MB: made as the menu part loads into GPU textures and freed (h2_menu.c already
      reads them from .h2art; the HUD-at-load path, rasterizer_bitmap_new, is the model) - piece C;
  (ii) the per-shader derived maps (5.4-15 MB): a "derived bitmap" read source in the dispatch that
      makes the pixels AGAIN on demand from textures.dat when the texture cache asks (the same
      conversion code: exact bytes, no quality cut), with a small LRU of made results in the memory
      window (2-4 MB) so a cache turnover does not redo every map; the derivation is a chunk inflate plus
      a swizzle, ~1-3 ms a 256x256 on a Vita - to be measured. This is the world lane's 3a neighbour
      (the same dispatch source serves textures.dat's own bitmaps and these derived ones; agree the
      interface with them: one entry "h2 bitmap at load" keyed by bitmap tag, two kinds of recipe);
  (iii) the HUD sheets: HALO_H2_HUD_AT_LOAD's path (piece C). The characters' 384 KB go with (ii).
  Flag: making the derived maps DXT instead of A8R8G8B8 would halve/quarter them but is a quality cut -
  not done.
Target: C heap never under 6 MB free at the tightest, the window under 27 MB, nothing on the card.
The marks: HALO_H2_DEBUG heap samples (HEAP_SAMPLE) at each phase, platform_memory_log at the make's end,
the harness run with the Vita's memory (run.sh: build heap 52 MB, window 27000 KB).

## 6. Threads and load time

Nothing in the make is parallel today but the world lane's lightmap page decodes (worker threads in
batches). The make is 60-70% map reads + zlib inflates + conversions (PLAN section 1: Lockout 2.2 s PC:
tags+BSP 0.77, weapons+HUD 0.40, kit 0.29, bipeds+AI 0.22, bitmaps 0.17, gather 0.13). Parallel
candidates: the GATHERS (weapons | effects | bipeds+AI | objects) are independent in what they produce;
they share one h2_cache (its chunk cache and segment memory are not thread-safe) - so a parallel first
version would need either a lock round h2_cache's inflate+segment path (coarse, little gain) or one
h2_cache per worker (memory: each holds inflated chunks; a budget each). The WRITERS must stay
sequential (allocation order = layout = determinism). Decision: sequential first, measure; parallel
gathers only if the Vita load time misses the target, and then by per-worker caches with a budget,
behind a switch, proven by the same byte compare. The world lane's pages already use the cores.

Measured on this harness (PC, Vita memory, Nov 4, switches off - so with the world/models/bitmaps the
other lanes take out): Lockout made in 1,939 ms: gather 49, weapons+HUD 220, effects 48, model maps 56,
menu 16, bipeds+AI 159, kit load 267, kit data 44, bitmaps 154, the tags+BSP+file the rest (~900).
Zanzibar 2,174 ms (gather 170, weapons+HUD 206, bipeds+AI 162, kit 264). Outskirts/Cairo: the build
itself fails with the Vita's memory on 1.2.0 with the switches off ("Halo 2's player models could not be
written": the switch-on lane's defaults are not in 1.2.0 yet) - their phases: campaign BSPs 620/412,
bipeds+AI 334/429, weapons+HUD 221/189, model maps 143/147, kit 271/267.
Expected load time, direct, with the world and models at load as today (PLAN's phase times less the
file, the bitmaps' pixels (3a) and the lightmaps; PC ms -> Vita3K ~4-5x -> Vita ~5-10x):
| level     | PC make | + makers (models/effects) | + world | Vita3K est. | Vita est.  |
| Lockout   | ~1.0 s  | 0.4 s                     | 0.1 s   | 5-7 s       | 8-13 s     |
| Zanzibar  | ~1.3 s  | 0.45 s                    | 0.1 s   | 7-9 s       | 11-16 s    |
| Outskirts | ~1.7 s  | 0.65 s                    | 0.3 s   | 10-13 s     | 18-25 s    |
| Cairo     | ~1.8 s  | 0.7 s                     | 0.15 s  | 11-14 s     | (no fit)   |
Today a level is made ONCE (9-14 s Vita3K per MP level, 14-31 s a mission) and then loads in ~2-4 s;
direct pays the make at EVERY load and at every campaign BSP/level change. This is the cost of the
owner's call and is flagged here; the kit read (0.3 s PC / 0.7 Vita3K every load) and the bipeds' gather
are the first things to trim. Measured numbers replace these at each step.

## 7. Steps (each behind a switch, each proven before the next)

Proofs: (a) BYTE COMPARE: the direct make's tag data vs a level made by the builder from the same MCC
files - the instance table (group, id, name text) and every tag's bytes with addresses taken relative
to the link: 0 differ (the models lane's compare method, h2_models_load.inc); (b) tick-hash A/B
(tools/tick_hash_ab.sh, alone, IGNORE=header): direct vs the file level IDENTICAL on Lockout and
Zanzibar (7 bots 60 s) and one mission; (c) Vita3K shots (own pref dir, display :180, textures.dat
linked); (d) C heap / window marks and load times on the harness with the Vita's memory; (e) GATE OK.

0. Measure + the compare tool (no engine change): HALO_H2_DIRECT_CHECK=1 at a level's load runs the
   make into a scratch region and compares with the loaded level's tags; log the made bitmaps' bytes (N),
   the phases' times and heap samples with the Vita's memory. Report the numbers.
1. The make split from the file (h2_level.c): h2_level_build_made's body becomes level_make(struct
   build *, struct level_sink *) - the gathers and writers unchanged, the sink either the stream (the
   builder, until it is deleted; its output byte-identical: Lockout's file compared) or "direct" (the
   region over the tag cache, the made pixels kept, the stubs kept). Proof: the builder's file identical
   before/after the split; the direct make's compare 0 differ.
2. HALO_H2_DIRECT=1: the header in memory, the slot attached with no file, the read window, the kit from
   h2kit.pack's own data, the stubs from memory; the derived bitmaps on demand (piece J; until it lands,
   their pixels held in the memory window on the harness only); the level file deleted first for the
   run. Proof: Lockout and Zanzibar load and play on the harness; A/B direct vs file IDENTICAL;
   03a_oldmombasa plays through its BSP switches.
   B's hook list (cache_files_windows.c line numbers of 8bc379ff7): cache_file_get_map_path (2542) ->
   map_loaders_resolve -> halo2_resolve (map_loaders.c 121): for a direct level the "path" is the MCC
   map's own and h2_level_direct_prepare(maps_directory, name) makes the header; cache_files_precache
   (1375): cache_file_read_header_from_dvd takes the direct header; the slot attach next to
   in_place_attach (1459): direct_attach = the header in the slot, no file, in_place_pending; the cache
   file thread's dispatch (2479): a direct slot's reads go to h2_level_direct_read(offset, size, buffer)
   (the window of section 2) as in_place_read's do; cache_files.c scenario_tags_load (1790): for a
   direct slot no cache_file_read of the tag data - h2_level_direct_make(tag_cache_base, size,
   &tag_data_size) instead, then h2_load_tags_make and the rest unchanged; cache_file_close /
   in_place_detach (1152, 3102): the direct level's memory let go.
3. The side files: HUD widgets in memory (h2_hud_make_loaded's "<map>.h2hudl" becomes a buffer; the
   sheets are already made at load), menu + art in memory (h2_menu_make's writer to a buffer the reader
   takes), shadows' sun from the header, .h2rec: the record computed from the make (the effects pass runs
   in the make, so the stubs' references are known in memory - no file; coordinate with the models and
   effects lanes, whose makers read it), emblems unchanged. Proof: the same A/Bs; Vita3K Lockout and
   Zanzibar with NO file in halo2/levels but h2kit.pack and emblems.h2emblem; shots.
4. Vita memory and time: Outskirts and Cairo direct on the harness with the Vita's memory and on Vita3K;
   heap/window marks; the per-system gather-then-free order tuned; the kit read trimmed. Report.
5. Default on (HALO_H2_DIRECT default 1; the file path only when a made level is present and
   HALO_H2_DIRECT=0 - the switches kept until the lead says), then the SEPARATE commit deleting the
   builder: h2_level_build*, the on-device make, HALO_H2_BUILD_LEVELS, Setup's --build-levels and the
   builder archives, game_manager's sweep, the readers of the side files.

## 7b. Work split: what is independent (lead, 12:31: insider.5 ships only when the builder is gone)

The one serialising piece is the SPLIT (step 1: the driver's body as level_make(build, sink) with the
stream sink and the direct sink). It is mechanical and lands first, alone, in one commit; everything
below branches from it. The pieces, their inputs and their proof, so they can go to separate agents:

Lead's decisions (Nov 4, after the design): A then B then H are this lane's (H is REQUIRED before the
default flips: an MP level must load no slower than an insider.4 built level does today - baseline to be
measured on Vita3K first); C to a new agent now; E + F + G to the switch-on lane's agent; J to the world
lane with its 3a work (one interface); D to the models lane after its current fixes. The kit pack and
emblems stay as once-per-card files made at the first Halo 2 start (owner confirmed, Nov 4 13:00; no
need to design them away). Cairo is NOT left off the Vita: left-out maps are bugs (the models
lane owns the maker overflow; the direct level must fit too). "H2 make version" constant: OK.

| piece | owner | files | depends on | independent of | proof |
|---|---|---|---|---|---|
| A. the split: struct level_sink (file / direct), level_make(maps, name, sink, result) = the driver's body with the tags' link from the sink, the header writer factored out (level_header_write + level_header_fields); the file sink byte-identical | this lane (first, one mechanical commit) | h2_level.c (driver only) | - | all | builder's files (lockout/zanzibar .map/.h2hud/.h2menu) byte-identical before/after; GATE OK |
| B. the direct sink (region over the tag cache, the file-only passes skipped, the stubs kept) + the compare tool (HALO_H2_DIRECT_CHECK: the make into a scratch region compared with the loaded level's tags, 0 differ) + the loader hooks: header in memory, slot attach with no file, the read window (kit data from h2kit.pack, stubs from memory), the tag read replaced by the make | this lane (after A) | cache_files.c, cache_files_windows.c, map_loaders.c, h2_level.c (direct sink only) | A (the sink) | C, D, E | Lockout/Zanzibar play with the file deleted; A/B direct vs file IDENTICAL |
| C. HUD widgets + menu/art in memory (the menu's 4.9 MB of made pixels straight to GPU textures) | new agent (now) | h2_hud.c, h2_hud_make.c, h2_menu.c, h2_menu_make.c | - (the writers take a buffer instead of a FILE; the file path stays until step 5) | A, B | HUD/menu shots identical on a file level with the buffer path on; then on the direct level |
| D. the .h2rec record computed in the make (no sidecar) | models lane (after its fixes) | h2_models_load.inc (reader API), h2_level.c (the effects pass's record kept in memory) | A; the effects lane's kit re-pointing at load decides the final form | B, C | models compare 0 differ with no .h2rec file |
| E. shadows' sun + lighting tier from the in-memory header / the cache | switch-on lane's agent | h2_shadows.c, h2_level.c (h2_level_cache_path's resolve calls) | - | all | sun yaw/pitch logged equal file vs direct |
| F. kit pack + emblems: made at first Halo 2 start if missing (today: made in h2_level_cache_path, which goes); they stay files (owner) | switch-on lane's agent | h2_level.c (kit_load's maker), h2_emblem.c | - | all | a card with no halo2/levels folder gets both before the first direct level |
| G. the h2 network identity / compat without builder versions (the H2 make version constant) | switch-on lane's agent | h2_level.c (h2_level_network_identity/compat), custom_edition_maps.c unchanged | - | all | two harness instances join (run_netns_online_test.sh h2) |
| H. Vita memory + time pass: Vita3K baseline of an insider.4 built level's load first; gather-then-free order, kit read, PARALLEL gathers (per-worker h2_cache with a budget; writers sequential) | this lane (after B; required before the default flips) | h2_level.c, h2_cache.c | B | C-G | harness marks with the Vita's memory; Vita3K MP level load <= the built level's; Outskirts and Cairo fit |
| J. the derived bitmaps made on demand (section 5 ii): the dispatch source by bitmap tag, the conversion code called at a texture-cache miss, the LRU | world lane (with 3a) | h2_level.c (the conversions: bitmap_made's 27 callers' pixel makers), cache_files_windows.c dispatch, h2_texture_stream.c | the 3a source (one interface) | A-H | pixel bytes of each derived map identical to the builder's (dump compare); Vita texture turnover timed |
| I. delete the builder, Setup's path, the on-device make, game_manager's sweep, the side-file readers | this lane, last | h2_level.[ch], map_loaders.c, game_manager.c, h2_hud*.c, h2_menu*.c, tools/installer, tools/package_pc.py, tests | B-H all proven, default on | - | GATE OK; Setup tests |

Also already in flight in other lanes and NOT here: textures.dat bitmaps at load (world lane, 3a: the
direct window's one other source), effects + kit at load (effects lane), the models' makers (models
lane). B does not wait for them: until they land, their saved tags are made by the same writers into the
tag cache (the direct sink writes what the builder wrote), so a direct level plays with no file even
while those lanes finish; each of them removes its part from the make when it lands.

## 8. Overlaps with the other lanes (small, separate edits; told before committing)
- h2_level.c: the split (step 1) moves the driver's body into a function - a mechanical, whole-body move
  that the world and models lanes also edit (their at-load code is in the .inc files and in the driver's
  model/BSP passes). I will do the split as ONE commit with no other change, rebased on 1.2.0 the day it
  lands, and tell the lead first so the other lanes rebase once.
- h2_cache.c (world): nothing unless parallel gathers come (then a lock or per-worker caches).
- cache_files.c / cache_files_windows.c: the direct branch at the in-place attach, the read dispatch, the
  tag read and the BSP stub read (4 small hooks, all behind HALO_H2_DIRECT).
- h2_hud*.c, h2_menu*.c, h2_shadows.c, h2_models_load.inc (.h2rec), game_manager.c: step 3, each a few
  lines; the .h2rec reader is the models lane's - I will propose the in-memory record API to them.
- the installer (switch-on lane): untouched until step 5.

## 9. Open questions for the lead
1. Every load pays the make (section 6): 8-16 s on a Vita for an MP level, more for a mission and at each
   campaign level change. Accepted as the price of "no rebuilt levels", or do we want the make's
   sequential parts on the other cores before the default flips?
2. (ANSWERED, owner Nov 4) h2kit.pack and emblems.h2emblem stay as once-per-card files made at the
   first Halo 2 start.
3. Cairo does not fit the Vita's tag cache with the models at load (models lane): the direct level
   inherits it. Report it as the one level that stays off the Vita until the models fit?
4. The h2 network identity: with no builder version, I propose make version = the engine's H2 make
   version constant (bumped when the make's bytes change), same role as before.
