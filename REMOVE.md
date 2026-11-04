# Piece I: removing the Halo 2 level builder (feat/h2-remove-builder)

Base: ark/1.2.0 6365f4075 + 967d23149 (the HUD sheets skip). Line numbers are this branch's
before the commits below (h2_level.c's are as on 6365f4075: nothing here edits it).

Owner (Nov 4): the builder gone before insider.5 - no Setup level build, no on-device make, no level
files of any kind. Kept: h2kit.pack/h2kit.base and emblems.h2emblem, made once per card at the first
Halo 2 start (they stay in halo2/levels: H2_LEVEL_FOLDER is still their folder).

Updated after 1.2.0 f2009f12b (E/F/G, piece H steps 5-6, the decal fix merged).

Legend: DONE = in a commit on this branch; LIST = to go, not done here (why); BLOCKED(lane) = waits
for that lane.

## Commits on this branch (in landing order)

1. "part 1" - game: no Setup build run; old level files are only deleted.
2. "part 2" - Setup without the level build step (tools/installer, tools/package_pc.py).
3. "REMOVE.md" - this file.
3b. "leftovers" - the manifest at halo2/maps, tick_hash_ab.sh's LEVELS, windows_build.py's comment, the
   menu's art store.
4. "ON by default" - the flip: HALO_H2_DIRECT, HALO_H2_HUD_AT_LOAD, HALO_H2_MENU_AT_LOAD default 1 (h2_level.h).
5. "no HUD or menu side files" - after the flip: no HUD/menu side files read or written (needs 4).

## Setup / installer (tools/installer, tools/package_pc.py)

- DONE (2): the level builder in halo_ce_vita_installer.py - H2Builder (1595), h2_builder_platform
  (1604), find_h2_builders (1608), _h2_builder_in (1629), read_h2_builder (1719), h2_builder_environment
  (1769, HALO_H2_BUILD_LEVELS 1961), run_h2_builder (1798), h2_level_made_line (1819), h2_level_files
  (1837), h2_made_stamp (1841), h2_level_ready (1849), build_h2_levels (1862-2055), h2_staged_levels
  (2056), H2_LEVEL_SUFFIXES/H2_UPLOAD_SUFFIXES/H2_MADE_SUFFIX (1161-1166), levels_bytes/H2_KIT_BYTES
  (1177, 1327-1330), the halo2/levels uploads and their manifest entries (3360-3460, 3519-3540), the
  status page's per-level checks (3749-3768), the CLI `h2 --builder` and its build run (4943-4960), the
  window's "Level builder" field, its checks and summary (5274, 5691-5699, 5860-5867, 5934-5943, 6322,
  6442-6462). Tests: tools/installer/tests/test_h2.py (builder tests 273-284, 440-582, 697-735),
  test_h2_upload.py, test_status.py (H2_LEVEL_SUFFIXES 140, 204, 264). README-installer.md 97-107.
- DONE (2): tools/package_pc.py - no builder in the PC package (--h2-builder, BUILDER_README,
  BUILDER.txt, h2_builder_versions). DONE (3b): tools/windows_build.py:368 (a comment naming "the Halo 2 level
  builder of the install helper").
- Setup's upload manifest moved to halo2/maps/h2-manifest.txt (an old card's halo2/levels one is read for
  its maps' lines once). The game's game_manager.c still looks in halo2/levels before halo2/maps for
  h2-manifest.txt: DONE (3b), halo2/maps' first (find_manifest).
- Kept: MCC maps / .dat files / h2_fonts copy (h2_plan, install_h2_files), the Xbox CE source copy
  (install_h2_ce_source: the game makes the kit from it).

## The game, outside h2_level.c

- DONE (1): map_loaders.c 131-159 - HALO_H2_BUILD_LEVELS, Setup's builder run (every listed level made,
  then exit).
- DONE (1): game_manager.c - the "out-of-date levels" check (scan_levels 465-517: the builder's stamp)
  is now "old level files": every made level found is out of date and can be deleted with all its side
  files (game_manager_delete_outdated 634: .h2art and .fxcache added). menu_functions.c 2138, 2180,
  2203, 13908 and lang/es.txt 3137, 3142, 3157: the words say so.
- DONE (5): h2_hud.c - the .h2hud reader (h2_hud_load 330-345, the reader's FILE 167-180, the
  HALO_H2_HUD_AT_LOAD check 271); h2_menu.c - h2_menu_art_read (.h2art, 641-685), the .h2menu read
  (h2_menu_load 790-812), h2_menu_at_load (497); h2_hud_make.c - h2_hud_make's .h2hud writer (1065-1095,
  now a no-op); h2_menu_make.c - h2_menu_make's .h2menu/.h2art writer (1910-1960, now a no-op).
- DONE (3b): h2_menu_make.c's art store (h2m.art, h2m_art_add's stored branch, h2m_art_free,
  H2_MENU_ART_SIGNATURE); h2h_list's builder fill went with h2_hud_make's body (5).
- BLOCKED(models lane, piece D done): h2_models_load.inc 339, 561, 705-713 - the .h2rec read and write;
  piece D keeps the record in memory, the file path stays until the models lane drops it.
- BLOCKED(h2rest, PC full-size): h2_texture_sidecar.c (the .texcache sidecar, 123-172, 279-349) - the PC
  tier's full-size bitmaps beside a made level; h2_hud_make.c 416 (the HUD's PC sidecar sheets) goes
  with it. The direct level's PC tier needs its own source for full-size bitmaps first.
- BLOCKED(effects / globals lane): .fxcache - h2_effects.c 6097-6330 (fx_cache_begin/_end, the effects'
  pixel cache beside a made level), h2_texture_sidecar.c 162-169.
- Not the builder's: scene_pack.c 1436 (.zidx is a scene pack's index, Halo CE's) - stays.

## h2_level.c - what goes there (NOT done: three lanes edit it)

- h2_level_build (22554-22580) and h2_level_build_made (22537), the file sink (_level_sink_file
  18158 and every `sink->kind == _level_sink_file` branch: 18705-18712, 21740, 22226, 22428, 22546),
  sidecar_begin/_end (17637-17700: BLOCKED h2rest), fx_cache use (18710-18712: BLOCKED effects).
- h2_level_cache_path (22924-23092): the made level's currency checks (22960-22990: 'h2lv', world stamp,
  source size, kit sound dats, lighting key, effects signature, caps word, model LOD, materials
  version; the .h2hud check 22985-22992), the sidecar check (23015), the .h2menu remake
  (23020-23030 with h2_level_menu_make 22888-22922 and h2_level_part_current 22867-22886), the
  on-device make and HALO_H2_BUILD_ON_DEVICE (23036-23090), H2_LEVEL_FOLDER_OLD (t:\h2) reads
  (22971, 23057). What it did besides that is on the direct path now - E/F/G LANDED (79487faca):
  the emblems' pack at the first Halo 2 start (h2_level_first_start, called by map_loaders.c's
  halo2_resolve), and h2_level_direct_prepare resolves the lighting tier, the sun (from the MCC map's
  sky, h2_shadows_level_resolved(.., NULL)) and the world (h2_level.c 23426-23439 on f2009f12b). Only
  the made-level copies in h2_level_cache_path (23177, 23256, 23289-23291, 23330-23332) remain, and go
  with it.
- map_loaders.c's halo2_resolve fallback to h2_level_cache_path (after HALO_H2_DIRECT): goes with it;
  the Xbox Halo 2 maps (halo2_xbox_describe) must play direct first.
- Version constants: H2_LEVEL_BUILDER_VERSION (h2_level.h 47) and the made header's fields 0x700-0x7FF
  (level_header_fields/level_header_write 18328, 18352-18424), H2_LEVEL_WORLD_OLDEST /
  h2_level_world_stamp_current (22858), h2_level_header_is_made / _stamp_current (23113-23130: the
  game_manager's sweep keeps is_made until old cards are gone), the part table (h2_level.h 84-104),
  H2_MATERIALS_BUILDER_VERSION's level use (h2_materials.h 50). G LANDED: the network identity is
  H2_MAKE_VERSION's (h2_level.h 95), so the builder versions can go with the builder's body.
- h2_loading_build_begin/_end (h2_loading.c 656: the build's progress bar) - becomes the direct make's
  load progress (piece B / load-time lane H decide).
- Strings: H2_LEVEL_NOT_SET_UP / _FOR_THIS_VERSION (h2_level.h 121-122; custom_edition_cache.c 2758) -
  only the campaign refusal uses them; go with it.
- Load time: BLOCKED(h2loadH) - a direct make every load (Vita3K main menu +2 s over a built level;
  piece H's pass is required before the builder's fallback goes).

## Tests and docs

- tools/tick_hash_ab.sh 35-36: LEVELS= links made levels into halo2/levels - DONE (3b; the A/B is direct
  vs direct). tools/h2/run-level.sh: plays direct by default after the flip.
- port/vita/tests/run_netns_online_test.sh 1759, 1808-1815 (h2hostile_canary: "nothing made under the
  hostile name" checks the builder's files) and h2latestart (HALO_TEST_H2_BUILD_SECONDS, h2_level.c
  22566): LIST, with h2_level.c.
- CONTRIBUTING.md 32-33 (bump H2_LEVEL_BUILDER_VERSION): LIST, with the constant.
- DESIGN.md (h2rest's): sections 2 and 7b describe this piece.

## Found while here: the postgame report goes back to Halo CE's menu

Halo 2's postgame carnage report (h2_menu.c h2_menu_postgame_wanted 4425) shows only when Halo 2's own
menu is in use: h2_menu_wanted() (HALO_H2_MENU=1, or the hub chose Halo 2) or HALO_H2_PCR=1. The
harness's HALO_NETWORK_TEST starts the game from Halo CE's menus, so none is wanted and the game's end
returns to Halo CE's menu: harness-only for players who start Halo 2 from its own menu (the hub). With
HALO_H2_PCR=1 the report shows, and with the HUD's sheets out of the level (967d23149) it is
pixel-identical to one with them (the white texel's fade from the HUD made at load). Open question, not
a harness matter: a Halo 2 map started from Halo CE's own game lists (not through the hub) gets Halo
CE's report, not Halo 2's - is that wanted?
