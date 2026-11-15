/*
CACHE_FILES.C

symbols in this file:
001A9180 00f0:
	_cache_files_map_directory (0000)
001A9270 0030:
	_scenario_tags_unload (0000)
001A92A0 0010:
	_tag_files_open (0000)
001A92B0 0010:
	_tag_files_close (0000)
001A92C0 0040:
	_tag_groups_checksum (0000)
001A9300 0010:
	_cache_files_get_checksum (0000)
001A9310 00b0:
	_tag_loaded (0000)
001A93C0 0020:
	_cache_files_enable_writes (0000)
001A93E0 0090:
	_cache_files_disable_writes (0000)
001A9470 0020:
	_tag_block_resize (0000)
001A9490 0020:
	_tag_data_resize (0000)
001A94B0 0020:
	_tag_block_add_element (0000)
001A94D0 0010:
	_tag_block_delete_element (0000)
001A94E0 0020:
	_tag_load (0000)
001A9500 0010:
	_tag_unload (0000)
001A9510 0020:
	_tag_file_get_path (0000)
001A9530 0010:
	_tag_reference_set (0000)
001A9540 0020:
	_tag_iterator_new (0000)
001A9560 0070:
	_tag_iterator_next (0000)
001A95D0 00f0:
	_cache_get_tag_instance (0000)
001A96C0 0100:
	_cache_file_header_verify (0000)
001A97C0 0090:
	_cache_files_give_time_to_precache (0000)
001A9850 0130:
	_scenario_tags_load (0000)
001A9980 0120:
	_scenario_structure_bsp_load (0000)
001A9AA0 0080:
	_scenario_structure_bsp_unload (0000)
001A9B20 00b0:
	_tag_get (0000)
001A9BD0 0020:
	_tag_get_name (0000)
001A9BF0 0020:
	_tag_get_group_tag (0000)
002A62D8 0009:
	??_C@_08NDLPNBDL@d?3?2maps?2?$AA@ (0000)
002A62E4 000c:
	??_C@_0M@KPLLEAGM@d?3?2maps_it?2?$AA@ (0000)
002A62F0 000c:
	??_C@_0M@OACCOJFB@d?3?2maps_es?2?$AA@ (0000)
002A62FC 000c:
	??_C@_0M@PDFFCMII@d?3?2maps_fr?2?$AA@ (0000)
002A6308 000c:
	??_C@_0M@EADFFBPG@d?3?2maps_de?2?$AA@ (0000)
002A6314 001e:
	??_C@_0BO@JHMCCGLN@no?5valid?5map?5directory?5exists?$AA@ (0000)
002A6334 0023:
	??_C@_0CD@DIDKODIK@c?3?2halo?2SOURCE?2cache?2cache_files@ (0000)
002A6358 001f:
	??_C@_0BP@GJKOKCFG@cache_file_globals?4tags_loaded?$AA@ (0000)
002A6378 0015:
	??_C@_0BF@KAIMLJJI@global_tag_instances?$AA@ (0000)
002A6390 003d:
	??_C@_0DN@EPHHKDMF@tag_block_resize?$CI?$CJ?5is?5not?5suppor@ (0000)
002A63D0 003c:
	??_C@_0DM@FNPDMPEA@tag_data_resize?$CI?$CJ?5is?5not?5support@ (0000)
002A6410 0042:
	??_C@_0EC@MOKCAFPK@tag_block_add_element?$CI?$CJ?5is?5not?5s@ (0000)
002A6458 0045:
	??_C@_0EF@NIGPCFB@tag_block_delete_element?$CI?$CJ?5is?5no@ (0000)
002A64A0 0035:
	??_C@_0DF@IIJGOBIP@tag_load?$CI?$CJ?5is?5not?5supported?5with@ (0000)
002A64D8 0037:
	??_C@_0DH@OJBEKPBJ@tag_unload?$CI?$CJ?5is?5not?5supported?5wi@ (0000)
002A6510 003e:
	??_C@_0DO@CMGIBDCM@tag_file_get_path?$CI?$CJ?5is?5not?5suppo@ (0000)
002A6550 003e:
	??_C@_0DO@PNBFAACM@tag_reference_set?$CI?$CJ?5is?5not?5suppo@ (0000)
002A6590 0022:
	??_C@_0CC@JDEMIPEM@i?5don?8t?5think?5?$CF08x?5is?5a?5tag?5inde@ (0000)
002A65B4 0028:
	??_C@_0CI@MCDCHEHF@?8?$CFs?8?5does?5not?5appear?5to?5be?5a?5cac@ (0000)
002A65DC 0036:
	??_C@_0DG@MBMNLMG@the?5cache?5file?5?8?$CFs?8?5belongs?5to?5a@ (0000)
002A6614 0026:
	??_C@_0CG@GAKJDLAF@the?5cache?5file?5?8?$CFs?8?5is?5an?5old?5ve@ (0000)
002A663C 002e:
	??_C@_0CO@BLPPGPI@signature?5is?5?8?$CFc?$CFc?$CFc?$CFc?8?0?5should?5@ (0000)
002A666C 002b:
	??_C@_0CL@BCHNHKGI@tag_instance?9?$DOgroup_tag?$DN?$DNSTRUCTU@ (0000)
002A6698 001c:
	??_C@_0BM@EFCFDCHK@?$CBtag_instance?9?$DObase_address?$AA@ (0000)
002A66B8 005e:
	??_C@_0FO@FEJCGGNA@cache_file_globals?4structure_bsp@ (0000)
002A6718 001b:
	??_C@_0BL@OICFEJJN@tag_instance?9?$DObase_address?$AA@ (0000)
002A6734 0027:
	??_C@_0CH@HHANGOKG@can?8t?5get?$CI?$CJ?5a?5tag?5with?5a?5base?5ad@ (0000)
002A675C 002e:
	??_C@_0CO@IDEKIPEG@expected?5tag?5group?5?8?$CFs?8?5but?5got?5@ (0000)
00316820 0018:
	_data_00316820 (0000)
004CCB20 080c:
	_bss_004ccb20 (0000)
*/

/* ---------- headers */

/* (port) tag_get is defined here: the inline of tag_groups.h is for the rest */
#define HALO_CACHE_FILES_C
#include "cseries.h"
#ifdef HALO_RELOCATABLE_TAG_CACHE
#include "tag_relocate.h"
#endif
#include "cseries_windows.h"
#ifdef HALO_LINUX
int halo_epoch_on_mutator(void);
#endif
#include "errors.h"
#include "tag_files/tag_groups.h"
#include "tag_files/files.h"
#include "cache_files.h"
#include "physical_memory_map.h"
#include "sound_cache.h"
#ifdef HALO_LINUX
#include "h2_world.h"
#endif
#include "scenario/scenario_definitions.h"
#include "sound/sound_manager.h"
#ifdef HALO_LINUX
#include "load_profile.h"
#include "custom_edition_cache.h"
#include "custom_edition_maps.h"
#include "tag_schema.h" /* port: tag_validate.c */
#include "h2_caps.h" /* port: h2_caps_level_lifted */
#include "texture_cache.h" /* port: texture_cache_loads_pending */
#include "cache_files_decompress_windows.h" /* port: cache_copy_compressed_file_complete */
/* port: the port's text in the player's language (port/linux/src/lang.h,
through the -iquote port/linux/game path) */
#include "../src/lang.h"
#endif

/* ---------- constants */

enum
{
	/* port: a vertex or index buffer in a cache file (a D3DResource: Common,
	Data, Lock), as cache_files_disable_writes counts them */
	CACHE_FILE_BUFFER_SIZE = 12,
	/* port: what cache_file_read rounds a read's size up to a multiple of
	(cache_files_windows.c) */
	CACHE_FILE_SECTOR_SIZE = 512,
};

/* ---------- macros */

#define STRUCTURE_BSP_TAG 'sbsp'
#define CACHE_FILE_TAG_HEADER_SIGNATURE 'tags'
#define CACHE_FILE_STRUCTURE_BSP_HEADER_SIGNATURE 'sbsp'
#define CACHE_FILE_HEADER_SIGNATURE 'head'
#define CACHE_FILE_FOOTER_SIGNATURE 'foot'

/* ---------- structures */

struct cache_file_tag_instance
{
	long group_tag;
	long parent_group_tags[2];
	long tag_index;
	char *name;
	void *base_address;
	unsigned long unused[2];
};

#if defined(HALO_LINUX) && defined(HALO_RELEASE)
/* (tag_groups.h's tag_get_inline reads the instances by this layout) */
typedef char cache_file_tag_instance_layout_assert[
	sizeof(struct cache_file_tag_instance) == sizeof(struct halo_tag_instance_layout) &&
	offsetof(struct cache_file_tag_instance, base_address) == offsetof(struct halo_tag_instance_layout, base_address) ? 1 : -1];
#endif

struct cache_file_tag_header
{
	struct cache_file_tag_instance *tag_instances;
	long scenario_tag_index;
	unsigned long checksum;
	long tag_count;
	long vertex_buffer_count;
	void *vertex_buffers;
	long index_buffer_count;
	void *index_buffers;
	unsigned long signature;
};

struct cache_file_structure_bsp_header
{
	void *base_address;
	long vertex_buffer_count;
	void *vertex_buffers;
	long index_buffer_count;
	void *index_buffers;
	unsigned long signature;
};

struct cache_file_header
{
	unsigned long header_signature;
	long version;
	long file_length;
	byte reservedC[4];
	long tag_data_offset;
	long tag_data_size;
	byte reserved18[8];
	char name[0x20];
	char build[0x20];
	byte reserved60[4];
	unsigned long checksum;
	byte reserved68[0x794];
	unsigned long footer_signature;
};

struct cache_file_globals
{
	boolean tags_loaded;
	byte pad1[3];
	struct cache_file_header header;
	struct cache_file_tag_header *tag_header;
	struct cache_file_structure_bsp_header *structure_bsp_header;
};

typedef char verify_cache_file_tag_instance_size[
	sizeof(struct cache_file_tag_instance) == 0x20 ? 1 : -1];

typedef char verify_cache_file_tag_header_count_offset[
	offsetof(struct cache_file_tag_header, tag_count) == 0xC ? 1 : -1];

typedef char verify_cache_file_globals_size[
	sizeof(struct cache_file_globals) == 0x80C ? 1 : -1];
typedef char verify_cache_file_header_size[
	sizeof(struct cache_file_header) == 0x800 ? 1 : -1];

/* ---------- prototypes */

static struct cache_file_tag_instance *cache_get_tag_instance(
	long tag_index);
void texture_cache_close(
	void);
void display_error_damaged_media(
	void);
#ifdef HALO_LINUX
void display_error_damaged_media_reason(
	char const *format,
	...);
#endif
void texture_cache_open(
	void);
void sound_idle(
	void);
static boolean cache_file_region_contains(
	void const *region,
	unsigned long region_size,
	void const *address,
	long count,
	long element_size);
static boolean cache_file_tag_header_verify(
	struct cache_file_tag_header *tag_header,
	long tag_data_size,
	char const *scenario_name);
static boolean cache_file_structure_bsp_reference_verify(
	struct scenario_structure_bsp_reference *reference);

/* ---------- globals */

struct cache_file_globals cache_file_globals = { 0 };
#ifdef HALO_LINUX
/* port: the loaded tags' count, for tag_groups.h's release tag_get, which
checks a map's tag references against it */
long halo_loaded_tag_count = 0;
#endif
extern struct cache_file_tag_instance *global_tag_instances;
char const *data_00316820[] =
{
	"d:\\maps_de\\",
	"d:\\maps_fr\\",
	"d:\\maps_es\\",
	"d:\\maps_it\\",
	"d:\\maps\\",
	NULL
};

/* ---------- private code */

static struct cache_file_tag_instance *cache_get_tag_instance(
	long tag_index)
{
	short absolute_index;
	struct cache_file_tag_instance *tag_instance;

	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		518,
		cache_file_globals.tags_loaded);
	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		519,
		global_tag_instances);

	absolute_index = (short)tag_index;
	match_vassert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		522,
		absolute_index >= 0 && absolute_index < cache_file_globals.tag_header->tag_count,
		csprintf(temporary, "i don't think %08x is a tag index", tag_index));

	tag_instance = &global_tag_instances[absolute_index];
	match_vassert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		526,
		!(tag_index & 0xFFFF0000) || tag_instance->tag_index == tag_index,
		csprintf(temporary, "i don't think %08x is a tag index", tag_index));

	return tag_instance;
}

/* port: whether count elements of element_size bytes at address all lie in
the region_size bytes at region (no elements always do): a map's pointers
and counts are checked so before anything follows them */
static boolean cache_file_region_contains(
	void const *region,
	unsigned long region_size,
	void const *address,
	long count,
	long element_size)
{
	unsigned long offset = (unsigned long)address - (unsigned long)region;

	if (count == 0)
		return TRUE;

	return count > 0 &&
		(unsigned long)address >= (unsigned long)region &&
		offset <= region_size &&
		(unsigned long)count <= (region_size - offset) / (unsigned long)element_size;
}

/* port: whether the tag header of the tags just read (tag_data_size bytes
at the tag cache's base) can be trusted, as everything after trusts it:
its tag table and vertex and index buffers lie in the tag data, its tags'
count fits a tag index's absolute index, and it names a scenario tag */
static boolean cache_file_tag_header_verify(
	struct cache_file_tag_header *tag_header,
	long tag_data_size,
	char const *scenario_name)
{
	char const *problem = NULL;

	if (tag_header->signature != CACHE_FILE_TAG_HEADER_SIGNATURE)
	{
		problem = "signature";
	}
	else if (tag_header->tag_count <= 0 || tag_header->tag_count > UNSIGNED_SHORT_MAX)
	{
		problem = "tag count";
	}
	else if (!cache_file_region_contains(
		tag_header,
		tag_data_size,
		tag_header->tag_instances,
		tag_header->tag_count,
		sizeof(struct cache_file_tag_instance)))
	{
		problem = "tag table";
	}
	else if (!cache_file_region_contains(
		tag_header,
		tag_data_size,
		tag_header->vertex_buffers,
		tag_header->vertex_buffer_count,
		CACHE_FILE_BUFFER_SIZE))
	{
		problem = "vertex buffers";
	}
	else if (!cache_file_region_contains(
		tag_header,
		tag_data_size,
		tag_header->index_buffers,
		tag_header->index_buffer_count,
		CACHE_FILE_BUFFER_SIZE))
	{
		problem = "index buffers";
	}
	else
	{
		long scenario_absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_header->scenario_tag_index);
		long absolute_index;

		if (scenario_absolute_index >= tag_header->tag_count ||
			tag_header->tag_instances[scenario_absolute_index].tag_index != tag_header->scenario_tag_index ||
			tag_header->tag_instances[scenario_absolute_index].group_tag != SCENARIO_TAG)
		{
			problem = "scenario tag";
		}

		/* port: each tag's data lies in the tag cache, or there is none yet
		(a structure bsp's, set as it loads). Every tag_get goes by these.
		The port's own tags (menu_tags.c) are added after this, and may lie
		elsewhere */
		for (absolute_index = 0;
			!problem && absolute_index < tag_header->tag_count;
			absolute_index++)
		{
			void const *base_address = tag_header->tag_instances[absolute_index].base_address;

			if (base_address &&
				!cache_file_region_contains(tag_header, TAG_CACHE_SIZE, base_address, 1, 1))
			{
				problem = "tag data address";
			}
		}
	}

	if (problem)
	{
		error(_error_silent, "the cache file '%s' is damaged: its tag header's %s is wrong", scenario_name, problem);

		return FALSE;
	}

	return TRUE;
}

/* port: whether a structure bsp reference (the scenario's) may be loaded:
its bytes lie in the map and fit the tag cache after the tag data, where
they are read to (rounded up to whole sectors, as the read is), and it
names a structure bsp tag */
static boolean cache_file_structure_bsp_reference_verify(
	struct scenario_structure_bsp_reference *reference)
{
	byte *tag_cache_base_address = physical_memory_get_tag_cache_base_address();
	long tag_data_size = cache_file_globals.header.tag_data_size;
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(reference->structure_bsp.index);
	long read_size;

	if (reference->file_offset < 0 ||
		reference->file_size < (long)sizeof(struct cache_file_structure_bsp_header) ||
		reference->file_size > TAG_CACHE_SIZE ||
		reference->file_offset > cache_file_globals.header.file_length - reference->file_size)
	{
		error(
			_error_silent,
			"a structure bsp is damaged: %08x bytes at %08x, in %08x bytes",
			reference->file_size,
			reference->file_offset,
			cache_file_globals.header.file_length);

		return FALSE;
	}

	read_size = (reference->file_size + CACHE_FILE_SECTOR_SIZE - 1) & ~(CACHE_FILE_SECTOR_SIZE - 1);
#ifdef HALO_LINUX
	/* port: and a Halo 2 level's room after it for its collision BSP read
	from the map (h2_world.h; at most the tag cache, checked below) */
	{
		unsigned long room = h2_world_structure_bsp_room(reference);

		if (room > TAG_CACHE_SIZE)
			return FALSE;
		read_size += (long)room;
	}
	/* port: and past the scene packs' bytes after the tags
	(port/linux/game/scene_packs.c) */
	{
		unsigned long scene_packs_reserved_bytes(void);

		tag_data_size += (long)scene_packs_reserved_bytes();
		if (tag_data_size > TAG_CACHE_SIZE)
			tag_data_size = TAG_CACHE_SIZE;
	}
#endif
	if (!cache_file_region_contains(
		tag_cache_base_address + tag_data_size,
		TAG_CACHE_SIZE - tag_data_size,
		reference->base_address,
		read_size,
		1))
	{
		error(
			_error_silent,
			"a structure bsp is damaged: its %08x bytes at %08x would load to %08lx, outside the tag cache",
			reference->file_size,
			reference->file_offset,
			(unsigned long)reference->base_address);

		return FALSE;
	}

	if (reference->structure_bsp.index == NONE ||
		absolute_index >= cache_file_globals.tag_header->tag_count ||
		global_tag_instances[absolute_index].tag_index != reference->structure_bsp.index ||
		global_tag_instances[absolute_index].group_tag != STRUCTURE_BSP_TAG)
	{
		error(
			_error_silent,
			"a structure bsp is damaged: %08x is not a structure bsp tag",
			reference->structure_bsp.index);

		return FALSE;
	}

	return TRUE;
}

#ifdef HALO_LINUX
/* (cache_files_map_directory: the folder found, and the language's folder
it was found for) */
static char const *volatile cache_files_map_directory_found;
static char const *volatile cache_files_map_directory_found_for;
#endif

/* ---------- public code */

char const *cache_files_map_directory(
	void)
{
	char const *map_directory;
	struct file_reference reference;
	long directory_index;

	switch (XGetLanguage())
	{
	case XC_LANGUAGE_GERMAN:
		map_directory = "d:\\maps_de\\";
		break;
	case XC_LANGUAGE_FRENCH:
		map_directory = "d:\\maps_fr\\";
		break;
	case XC_LANGUAGE_SPANISH:
		map_directory = "d:\\maps_es\\";
		break;
	case XC_LANGUAGE_ITALIAN:
		map_directory = "d:\\maps_it\\";
		break;
	default:
		map_directory = "d:\\maps\\";
		break;
	}

#ifdef HALO_LINUX
	/* port: the folder found, by the language it was found for: every map
	path the game makes asks (a dozen times a join, every few seconds in a
	lobby), and each look was a file call on the game thread, which on the
	Vita waits for the memory card behind a map copy's writes (an insider.10
	lobby's 485 ms for one). The maps folder is the game's data's: it is not
	made or taken away while the game runs. */
	if (cache_files_map_directory_found && cache_files_map_directory_found_for == map_directory)
	{
		return cache_files_map_directory_found;
	}
	{
		char const *language_directory = map_directory;
		boolean found = TRUE;
#endif
	if (!file_exists(file_reference_create_from_path(&reference, map_directory, TRUE)))
	{
		for (directory_index = 0; data_00316820[directory_index]; directory_index++)
		{
			if (file_exists(file_reference_create_from_path(
				&reference,
				data_00316820[directory_index],
				TRUE)))
			{
				map_directory = data_00316820[directory_index];
				break;
			}
		}

		match_vassert(
			"c:\\halo\\SOURCE\\cache\\cache_files.c",
			60,
			data_00316820[directory_index],
			"no valid map directory exists");
#ifdef HALO_LINUX
		found = data_00316820[directory_index] != NULL;
#endif
	}
#ifdef HALO_LINUX
	/* (none found: looked for again next time) */
	if (found)
	{
		cache_files_map_directory_found = NULL;
		cache_files_map_directory_found_for = language_directory;
		cache_files_map_directory_found = map_directory;
	}
	}
#endif

	return map_directory;
}

#ifdef HALO_LINUX
/* the map file whose tags are loaded (its name without the extension), for
the Vita settings panel, which does not delete a map in use */
static char cache_files_loaded_map[64];

int halo_cache_map_in_use(
	char const *name)
{
	return cache_files_loaded_map[0] && !csstrcasecmp(cache_files_loaded_map, name);
}
#endif

void scenario_tags_unload(
	void)
{
#ifdef HALO_LINUX
	/* (platform_memory_log: what the map leaves behind) */
	char unloaded_map[NUMBEROF(cache_files_loaded_map)];

	csstrncpy(unloaded_map, cache_files_loaded_map, NUMBEROF(unloaded_map) - 1);
	unloaded_map[NUMBEROF(unloaded_map) - 1] = 0;
	cache_files_loaded_map[0] = 0;
#endif
	sound_cache_close();
#ifdef HALO_LINUX
	/* port: a Halo 2 level's sound tables go, its decoding stopped
	(port/linux/game/h2_sound.c), after the sound cache and before the tags */
	{
		extern void h2_sounds_unloaded(void);
		extern void h2_dialogue_dispose(void);
		extern void h2_render_only_dispose(void);

		h2_dialogue_dispose();
		h2_render_only_dispose();
		h2_sounds_unloaded();
	}
#endif
	texture_cache_close();
#ifdef HALO_LINUX
	/* port: the Halo 2 level's sidecar closed, after the texture cache that
	read from it (port/linux/game/h2_texture_sidecar.c) */
	{
		extern void h2_texture_sidecar_unloaded(void);
		extern void h2_texture_source_unloaded(void);
		extern void h2_world_unloaded(void);

		h2_texture_sidecar_unloaded();
		h2_texture_source_unloaded();
		/* (and the world read from its map: the next make's room) */
		h2_world_unloaded();
	}
	/* port: the menus' live backdrop let go, ui.map's scenario as it was,
	before the packs it was of (port/linux/game/menu_backdrop.c) */
	{
		extern void menu_backdrop_unloaded(void);

		menu_backdrop_unloaded();
	}
	/* port: the scene packs loaded beside the map go, their table before
	them back (port/linux/game/scene_packs.c), before the menus' */
	{
		extern void scene_packs_unloaded(void);

		scene_packs_unloaded();
	}
	/* port: the menus' tags go, and the map's own table comes back
	(port/linux/game/menu_tags.c): after the texture cache, which writes to
	the bitmaps it has loaded as it closes */
	{
		extern void menu_tags_unloaded(void);
		extern void h2_emblem_map_unloaded(void);
		extern void h2_cache_keep_end(void);

		/* (a shared open of the map's MCC file a refused load left: h2_cache.h) */
		h2_cache_keep_end();
		menu_tags_unloaded();
		/* (Halo 2 emblems' textures go with the map's texture memory:
		port/linux/game/h2_emblem.c) */
		h2_emblem_map_unloaded();
		/* (a Halo 2 level's HUD and menu textures go with it: the next
		level's make has their room - port/linux/game/h2_hud.c, h2_menu.c) */
		{
			extern void h2_hud_map_unloaded(void);
			extern void h2_menu_map_unloaded(void);
			extern void h2_texture_stream_map_unloaded(void);

			h2_hud_map_unloaded();
			h2_menu_map_unloaded();
			h2_texture_stream_map_unloaded();
		}
		/* (what the players wear: its packs go with the map: player_looks.c) */
		{
			extern void player_looks_map_unloaded(void);

			player_looks_map_unloaded();
		}
	}
	/* port: what the map's play kept for itself goes with it, so the next
	level is made with its room (The Heretic's, still held while The Armory
	was made on a Vita short of memory): the collision copies and their
	arenas (collision_bsp.c), the checkpoint copy's pieces
	(game_state_xbox.c) */
	{
		extern void collision_bsp_packed_map_unloaded(void);
		extern void game_state_checkpoint_copy_map_unloaded(void);

		collision_bsp_packed_map_unloaded();
		game_state_checkpoint_copy_map_unloaded();
	}
#endif
	cache_file_close();
#ifdef HALO_LINUX
	/* a Halo Custom Edition map has no Xbox vertex or index buffers
	(port/linux/game/custom_edition_cache.c) */
	if (custom_edition_cache_tags_loaded())
	{
		custom_edition_cache_tags_unload();
	}
	else
	{
		tags_header_deregister_vertex_and_index_buffers(cache_file_globals.tag_header);
	}
#else
	tags_header_deregister_vertex_and_index_buffers(cache_file_globals.tag_header);
#endif
	cache_file_globals.tags_loaded = FALSE;
	global_tag_instances = NULL;
#ifdef HALO_LINUX
	halo_loaded_tag_count = 0;
	if (unloaded_map[0])
	{
		if (platform_renderer_map_unloaded)
		{
			platform_renderer_map_unloaded();
		}
		platform_memory_log("unloaded", unloaded_map);
	}
#endif

	return;
}

#ifdef HALO_LINUX
/* port: the loaded tags' table and its count, for the menus' tags
(port/linux/game/menu_tags.c), which a copy with theirs added replaces -
in the tag header too, which the tag checks read (tag_validate.c), and the
release builds' count (halo_loaded_tag_count): the table first, then its
count, so that another thread looking a tag up meanwhile walks one table
or the other */
void *cache_files_tag_instances(
	long *count)
{
	*count = cache_file_globals.tags_loaded ? cache_file_globals.tag_header->tag_count : 0;
	return cache_file_globals.tags_loaded ? global_tag_instances : NULL;
}

void cache_files_set_tag_instances(
	void *instances,
	long count)
{
	if (!cache_file_globals.tags_loaded)
		return;
	/* (and the count the release builds' tag_get checks indices against,
	tag_groups.h: without it, every tag of ours read as the empty one) */
	if (count > cache_file_globals.tag_header->tag_count)
	{
		__atomic_store_n(&global_tag_instances, (struct cache_file_tag_instance *)instances, __ATOMIC_RELEASE);
		__atomic_store_n(&cache_file_globals.tag_header->tag_instances, (struct cache_file_tag_instance *)instances,
			__ATOMIC_RELEASE);
		__atomic_store_n(&cache_file_globals.tag_header->tag_count, count, __ATOMIC_RELEASE);
		__atomic_store_n(&halo_loaded_tag_count, count, __ATOMIC_RELEASE);
	}
	else
	{
		__atomic_store_n(&halo_loaded_tag_count, count, __ATOMIC_RELEASE);
		__atomic_store_n(&cache_file_globals.tag_header->tag_count, count, __ATOMIC_RELEASE);
		__atomic_store_n(&cache_file_globals.tag_header->tag_instances, (struct cache_file_tag_instance *)instances,
			__ATOMIC_RELEASE);
		__atomic_store_n(&global_tag_instances, (struct cache_file_tag_instance *)instances, __ATOMIC_RELEASE);
	}
}
#endif

void tag_files_open(
	void)
{
	cache_files_initialize();

	return;
}

void tag_files_close(
	void)
{
	cache_files_dispose();

	return;
}

unsigned long cache_files_get_checksum(
	void)
{
	return cache_file_globals.header.checksum;
}

unsigned long tag_groups_checksum(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		327,
		cache_file_globals.tags_loaded);

	return cache_file_globals.tag_header->checksum;
}

long tag_loaded(
	long group_tag,
	char const *name)
{
	/* port: a long, as the tags' count is (a short wrapped on a count past
	0x7FFF, and the walk never ended) */
	long absolute_index;
	long result = NONE;
#ifdef HALO_LINUX
	/* (port) the answers memoized: the game asks for the same few tags by
	name every frame (game_engine.c, ui_widget.c), and each ask scanned
	every tag's name (1.2% of the CPU on ARM). An entry holds for the map
	it was made in. */
	enum { TAG_LOADED_MEMO = 32 };
	/* (one table per thread - the tick and the render both ask - so an
	entry is never read while being written) */
	/* (every map's tags load at the same address, so the map is told
	apart by its header's crc and tag count, not the header pointer) */
	static struct
	{
		unsigned long map_key;
		long group_tag;
		char name[128];
		long result;
	} memo_tables[2][TAG_LOADED_MEMO];
	static unsigned long memo_next[2];
	unsigned long memo_index, memo_table = halo_epoch_on_mutator() ? 1 : 0;
	unsigned long map_key = cache_file_globals.tags_loaded ?
		(cache_file_globals.header.checksum * 2654435761UL) ^ (unsigned long)cache_file_globals.tag_header->tag_count ^ 0x80000000UL : 0;

	if (cache_file_globals.tags_loaded && name && strlen(name) < sizeof(memo_tables[0][0].name))
	{
		for (memo_index = 0; memo_index < TAG_LOADED_MEMO; memo_index++)
		{
			if (memo_tables[memo_table][memo_index].map_key == map_key &&
				memo_tables[memo_table][memo_index].group_tag == group_tag &&
				map_key && !_stricmp(name, memo_tables[memo_table][memo_index].name))
			{
				return memo_tables[memo_table][memo_index].result;
			}
		}
	}
#endif

	if (cache_file_globals.tags_loaded)
	{
		match_assert(
			"c:\\halo\\SOURCE\\cache\\cache_files.c",
			346,
			global_tag_instances);

		for (absolute_index = 0;
			absolute_index < cache_file_globals.tag_header->tag_count;
			absolute_index++)
		{
			if (group_tag == global_tag_instances[absolute_index].group_tag &&
				!_stricmp(name, global_tag_instances[absolute_index].name))
			{
				result = global_tag_instances[absolute_index].tag_index;
				break;
			}
		}
#ifdef HALO_LINUX
		if (name && strlen(name) < sizeof(memo_tables[0][0].name))
		{
			memo_index = memo_next[memo_table]++ % TAG_LOADED_MEMO;
			memo_tables[memo_table][memo_index].map_key = map_key;
			memo_tables[memo_table][memo_index].group_tag = group_tag;
			strcpy(memo_tables[memo_table][memo_index].name, name);
			memo_tables[memo_table][memo_index].result = result;
		}
#endif
	}

	return result;
}

void cache_files_enable_writes(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	XPhysicalProtect(physical_memory_get_tag_cache_base_address(), TAG_CACHE_SIZE, PAGE_READWRITE);
#else
	XPhysicalProtect((void *)0x803A6000, 0x01600000, PAGE_READWRITE);
#endif

	return;
}

void cache_files_disable_writes(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	XPhysicalProtect(physical_memory_get_tag_cache_base_address(), TAG_CACHE_SIZE, PAGE_READONLY);
#else
	XPhysicalProtect((void *)0x803A6000, 0x01600000, PAGE_READONLY);
#endif
	XPhysicalProtect(
		cache_file_globals.tag_header->vertex_buffers,
		cache_file_globals.tag_header->vertex_buffer_count * 12,
		PAGE_READWRITE);
	XPhysicalProtect(
		cache_file_globals.tag_header->index_buffers,
		cache_file_globals.tag_header->index_buffer_count * 12,
		PAGE_READWRITE);

	if (cache_file_globals.structure_bsp_header)
	{
		XPhysicalProtect(
			cache_file_globals.structure_bsp_header->vertex_buffers,
			cache_file_globals.structure_bsp_header->vertex_buffer_count * 12,
			PAGE_READWRITE);
		XPhysicalProtect(
			cache_file_globals.structure_bsp_header->index_buffers,
			cache_file_globals.structure_bsp_header->index_buffer_count * 12,
			PAGE_READWRITE);
	}

	return;
}

boolean tag_block_resize(
	struct tag_block *block,
	long count)
{
	error(_error_silent, "tag_block_resize() is not supported with a cache file active");

	return FALSE;
}

boolean tag_data_resize(
	struct tag_data *data,
	long size)
{
	error(_error_silent, "tag_data_resize() is not supported with a cache file active");

	return FALSE;
}

long tag_block_add_element(
	struct tag_block *block)
{
	error(_error_silent, "tag_block_add_element() is not supported with a cache file active");

	return NONE;
}

void tag_block_delete_element(
	struct tag_block *block,
	long element_index)
{
	error(_error_silent, "tag_block_delete_element() is not supported with a cache file active");

	return;
}

long tag_load(
	long group_tag,
	char const *name,
	unsigned long flags)
{
	error(_error_silent, "tag_load() is not supported with a cache file active");

	return NONE;
}

void tag_unload(
	long tag_index)
{
	error(_error_silent, "tag_unload() is not supported with a cache file active");

	return;
}

void tag_file_get_path(
	long group_tag,
	char const *name,
	char *path)
{
	error(_error_silent, "tag_file_get_path() is not supported with a cache file active");
	path[0] = 0;

	return;
}

void tag_reference_set(
	struct tag_reference *reference,
	unsigned long group_tag,
	char const *name)
{
	error(_error_silent, "tag_reference_set() is not supported with a cache file active");

	return;
}

void tag_iterator_new(
	struct tag_iterator *iterator,
	long group_tag)
{
	iterator->absolute_index = 0;
	iterator->group_tag = group_tag;

	return;
}

long tag_iterator_next(
	struct tag_iterator *iterator)
{
	long result = NONE;

	while (iterator->absolute_index < cache_file_globals.tag_header->tag_count)
	{
		struct cache_file_tag_instance *tag_instance =
			&global_tag_instances[iterator->absolute_index++];

		if (tag_instance &&
			(iterator->group_tag == NONE ||
			iterator->group_tag == tag_instance->group_tag ||
			iterator->group_tag == tag_instance->parent_group_tags[0] ||
			iterator->group_tag == tag_instance->parent_group_tags[1]))
		{
			result = tag_instance->tag_index;
			break;
		}
	}

	return result;
}

#ifdef HALO_LINUX
/* port (from OpenCE, MrBruh's "Harden map and network input" and "Load,
check and run Halo Custom Edition and OpenSauce maps"): whether size bytes
at address lie in the loaded map's tag cache: the Xbox tag cache, or the
one a Custom Edition map's tags were loaded into (custom_edition_cache.c),
which may be larger */
boolean cache_file_tag_cache_contains(
	void const *address,
	long size)
{
	unsigned long base = (unsigned long)physical_memory_get_tag_cache_base_address();
	unsigned long tag_cache_size = TAG_CACHE_SIZE;
	unsigned long offset;

	if (custom_edition_cache_tags_loaded())
		base = (unsigned long)custom_edition_cache_tag_cache(&tag_cache_size);
	offset = (unsigned long)address - base;

	return base && size > 0 &&
		(unsigned long)address >= base &&
		offset <= tag_cache_size &&
		(unsigned long)size <= tag_cache_size - offset;
}
#endif

#ifdef HALO_LINUX
/* port: map files are untrusted and the tag header the map carries (its tag
instance array, counts and buffer arrays) is read and its pointers walked by
the loader. On the Vita the pointers have been relocated into the tag cache
(tag_relocate.c); on the desktop they are absolute addresses in the mapped
window. Either way they must all lie inside the window and the array
extents must fit, or a crafted map would read out of bounds. A map that
fails is refused ("damaged or not supported") instead of loaded. */
#define MAXIMUM_LOADED_TAG_COUNT 0x20000
static boolean cache_file_tag_header_valid(
	struct cache_file_tag_header const *tag_header)
{
	unsigned long base = (unsigned long)physical_memory_get_tag_cache_base_address();
	unsigned long end = base + TAG_CACHE_SIZE;
	struct cache_file_tag_instance const *instances = tag_header->tag_instances;
	unsigned long instances_address = (unsigned long)instances;
	long scenario_absolute_index = (short)tag_header->scenario_tag_index;

	if (tag_header->signature != CACHE_FILE_TAG_HEADER_SIGNATURE ||
		tag_header->tag_count < 1 || tag_header->tag_count > MAXIMUM_LOADED_TAG_COUNT ||
		instances_address < base || instances_address >= end ||
		(unsigned long)tag_header->tag_count > (end - instances_address) / sizeof(struct cache_file_tag_instance) ||
		scenario_absolute_index < 0 || scenario_absolute_index >= tag_header->tag_count ||
		tag_header->vertex_buffer_count < 0 || tag_header->index_buffer_count < 0)
	{
		return FALSE;
	}
	if (tag_header->vertex_buffer_count > 0)
	{
		unsigned long address = (unsigned long)tag_header->vertex_buffers;

		if (address < base || address >= end ||
			(unsigned long)tag_header->vertex_buffer_count > (end - address) / sizeof(D3DVertexBuffer))
		{
			return FALSE;
		}
	}
	if (tag_header->index_buffer_count > 0)
	{
		unsigned long address = (unsigned long)tag_header->index_buffers;

		if (address < base || address >= end ||
			(unsigned long)tag_header->index_buffer_count > (end - address) / sizeof(D3DIndexBuffer))
		{
			return FALSE;
		}
	}
	/* the scenario tag the loader reads next must be a scenario in the
	window */
	if (instances[scenario_absolute_index].group_tag != SCENARIO_TAG ||
		(unsigned long)instances[scenario_absolute_index].base_address < base ||
		(unsigned long)instances[scenario_absolute_index].base_address >= end)
	{
		return FALSE;
	}

	return TRUE;
}
#endif

#ifdef HALO_LINUX
/* port: whether a map's header is a Halo 2 level this build's builder made
(port/linux/game/h2_level.c: 'h2lv' at 0x700) */
static boolean cache_file_header_is_h2_level(
	struct cache_file_header const *header)
{
	unsigned long marker;

	memcpy(&marker, (byte const *)header + 0x700, sizeof(marker));
	return marker == 'h2lv';
}

/* port: the most tag data a map may have: a Halo 2 level's may need a
large tag cache (physical_memory_map.h; relocatable builds), any other the
fixed one */
static long cache_file_header_tag_data_limit(
	struct cache_file_header const *header)
{
	return cache_file_header_is_h2_level(header) ? (long)TAG_CACHE_LARGE_MAXIMUM_SIZE : (long)TAG_CACHE_FIXED_SIZE;
}

/* port: the tag cache's room a map needs: a Halo 2 level records its tags'
and biggest structure BSP's at 0x730 (h2_level.c), any other map its tag
data (its structure BSPs were made to fit the fixed one) */
static unsigned long cache_file_header_tag_cache_room(
	struct cache_file_header const *header)
{
	unsigned long room = (unsigned long)header->tag_data_size;
	unsigned long marker;

	/* (h3up: a direct Halo 3 level's header the same - its 0x730 the room
	its last make came to, h3_level.c's in-memory hint) */
	memcpy(&marker, (byte const *)header + 0x700, sizeof(marker));
	if (cache_file_header_is_h2_level(header) || marker == 0x68336C76UL /* 'h3lv' */)
	{
		unsigned long recorded;

		memcpy(&recorded, (byte const *)header + 0x730, sizeof(recorded));
		if (recorded > room)
			room = recorded;
	}
	return room;
}
#endif

boolean cache_file_header_verify(
	struct cache_file_header *header,
	char const *scenario_name,
	boolean fatal)
{
#ifdef HALO_LINUX
	/* the native builds say what a Halo Custom Edition cache is instead of
	calling it an old version of this build's caches, and still refuse it
	(port/linux/game/custom_edition_cache.c) */
	if (custom_edition_cache_refuse(header, header->build, scenario_name, fatal))
	{
		return FALSE;
	}
#endif
	if (header->header_signature != CACHE_FILE_HEADER_SIGNATURE ||
		header->footer_signature != CACHE_FILE_FOOTER_SIGNATURE ||
		header->file_length < 0 ||
		header->file_length > 0x11600000 ||
		/* port: its name ends within its field (csstrlen read on past it) */
		!memchr(header->name, 0, sizeof(header->name))
#ifdef HALO_LINUX
		/* port: map files are untrusted - the tag data must be a sane range
		that fits the tag cache (TAG_CACHE_SIZE) and lies within the file, so the load
		below (a read of tag_data_size into the tag cache) cannot overrun it */
		|| header->tag_data_offset < (long)sizeof(struct cache_file_header)
		|| header->tag_data_size < (long)sizeof(struct cache_file_tag_header)
		|| header->tag_data_size > cache_file_header_tag_data_limit(header)
		|| header->tag_data_offset > header->file_length
		|| header->tag_data_size > header->file_length - header->tag_data_offset
#endif
		)
	{
		if (fatal)
		{
			match_vassert(
				"c:\\halo\\SOURCE\\cache\\cache_files.c",
				544,
				FALSE,
				csprintf(temporary, "'%s' does not appear to be a cache file", scenario_name));
		}

		return FALSE;
	}

	if (header->version != 5)
	{
		if (fatal)
		{
			match_vassert(
				"c:\\halo\\SOURCE\\cache\\cache_files.c",
				548,
				FALSE,
				csprintf(temporary, "the cache file '%s' is an old version", scenario_name));
		}

		return FALSE;
	}

#ifndef HALO_LINUX
	/* (the native builds try a cache file whatever build made it, NTSC's
	01.10.12.2276 included) */
	if (csstrcmp(header->build, "01.01.14.2342"))
	{
		if (fatal)
		{
			match_vassert(
				"c:\\halo\\SOURCE\\cache\\cache_files.c",
				553,
				FALSE,
				csprintf(
					temporary,
					"the cache file '%s' belongs to a different build (%s)",
					header->name,
					header->build));
		}

		return FALSE;
	}
#endif

	/* port: the map holds at least its header, and its tag data lies in it
	and fits the tag cache, which it is read into whole (a size rounded up
	to whole sectors still fits, the cache being whole sectors). Checked
	without overflow: the offset and size are each checked first */
	if (header->file_length < (long)sizeof(struct cache_file_header) ||
		header->tag_data_offset < 0 ||
		header->tag_data_size < 0 ||
#ifdef HALO_LINUX
		header->tag_data_size > cache_file_header_tag_data_limit(header) ||
#else
		header->tag_data_size > TAG_CACHE_SIZE ||
#endif
		header->tag_data_offset > header->file_length - header->tag_data_size)
	{
		error(
			_error_silent,
			"the cache file '%s' is damaged: %08x bytes of tag data at %08x, in %08x bytes",
			scenario_name,
			header->tag_data_size,
			header->tag_data_offset,
			header->file_length);

		return FALSE;
	}

	return TRUE;
}

/* port: the builds of the released maps, by region. Any build here plays
multiplayer with the others; a map of another build may differ in what
machines send each other, so its players cannot open the multiplayer menu
(ui_widget.c, ui_widget_launch_widget). A PAL build's maps are played as the
NTSC maps are (port/linux/game/pal_tags.c) */
static struct
{
	char const *build;
	char const *region;
} const cache_file_builds[] =
{
	{ "01.01.14.2342", "PAL" },
	{ "01.10.12.2276", "NTSC" },
	{ "01.08.15.1749", "NTSC" },
};

/* the region of a build's maps ("PAL" or "NTSC") if it is listed above, else
NULL; build is a cache file header's (which need not end it) */
char const *cache_files_build_region(
	char const *build)
{
	short index;

	for (index = 0; index < NUMBEROF(cache_file_builds); index++)
	{
		if (!csstrncmp(build, cache_file_builds[index].build, sizeof(cache_file_globals.header.build)))
			return cache_file_builds[index].region;
	}

	return NULL;
}

/* the region of the loaded map's build if it plays multiplayer, else NULL;
build gets the build */
char const *cache_files_multiplayer_region(
	char build[0x20])
{
	csstrncpy(build, cache_file_globals.header.build, 0x20);
	build[0x1F] = 0;
#ifdef HALO_LINUX
	/* port: MCC's own ui.map (Halo PC's build) is an MCC-only install's menus: its multiplayer is MCC's maps',
	each map's own build and copy checked as a custom map's (cache_files_map_plays_multiplayer,
	custom_edition_maps_host_copy_matches) - the menus' map is no reason to refuse it (Nov 8) */
	if (custom_edition_cache_mcc_menus())
		return "MCC";
#endif

	return cache_files_build_region(cache_file_globals.header.build);
}

/* whether the named map plays multiplayer with the others: FALSE only for
a map whose header is of a build not listed above (a map whose header cannot
be read is left to precaching, which tells of a missing map); build gets the
map's build, empty if unread. The multiplayer menus check the loaded map's
(ui.map's) build; this checks a multiplayer map's own, which may be of
another build: the object and damage messages name definitions by tag
index, which differs between builds */
boolean cache_files_map_plays_multiplayer(
	char const *map_name,
	char build[0x20])
{
	struct cache_file_header header;
	char path[256];
	HANDLE file;
	boolean result = TRUE;

	build[0] = 0;
	if (!map_name || !map_name[0])
		return TRUE;
#ifdef HALO_LINUX
	/* (port) a custom map (a modded Xbox map, a Custom Edition one:
	port/linux/game/custom_edition_maps.c) is of whatever build its tools
	wrote: the host's copy of it decides instead
	(custom_edition_maps_host_copy_matches, network_client_manager.c) */
	if (custom_edition_maps_display_index(map_name) != NONE)
		return TRUE;
#endif
	snprintf(path, sizeof(path), "%s%s.map", cache_files_map_directory(), tag_name_strip_path(map_name));
	file = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
	if (file != INVALID_HANDLE_VALUE)
	{
		unsigned long bytes_read;

		if (ReadFile(file, &header, sizeof(header), &bytes_read, NULL) &&
			bytes_read == sizeof(header) &&
			cache_file_header_verify(&header, path, FALSE))
		{
			csstrncpy(build, header.build, 0x20);
			build[0x1F] = 0;
			result = cache_files_build_region(header.build) != NULL;
		}
		CloseHandle(file);
	}

	return result;
}

/* tells the player that maps of a build (a cache file header's) do not play
multiplayer: map_name the map's, or NULL for the player's maps */
void cache_files_show_multiplayer_unavailable(
	char const *map_name,
	char const *build)
{
	void platform_log(char const *format, ...);
	void platform_show_message(char const *title, char const *message);
	char message[480];

	if (map_name)
	{
		platform_log("multiplayer is unavailable: the map %s is of build %s, which is not supported", map_name, build);
		snprintf(
			message,
			sizeof(message),
			T("The map %s (build %s) isn't supported for multiplayer yet.\n\nThe README lists the maps multiplayer plays."),
			tag_name_strip_path(map_name),
			build);
	}
	else
	{
		platform_log("multiplayer is unavailable: maps of build %s are not supported", build);
		snprintf(
			message,
			sizeof(message),
			T("Your maps (build %s) aren't supported for multiplayer yet.\n\nThe README lists the maps multiplayer plays."),
			build);
	}
	platform_show_message(T("Halo: multiplayer unavailable"), message);

	return;
}

#ifdef HALO_LINUX
/* port: the map whose precache last failed (cache_files_precache_failed),
not tried again every second (cache_files_give_time_to_precache) until a map
is chosen or a game's settings name one again */
static char cache_files_precache_failed_map[256];

void cache_files_precache_failure_forget(
	void)
{
	cache_files_precache_failed_map[0] = 0;

	return;
}

/* whether `map_name`'s precache failed and is not being tried (the local
game's start waits for nothing then: menu_functions.c h3_mp_local_update) */
boolean cache_files_precache_map_failed(
	char const *map_name)
{
	return map_name && map_name[0] && cache_files_precache_failed_map[0] &&
		!csstrcasecmp(cache_files_precache_failed_map, map_name) && !cache_files_precache_in_progress();
}

/* (map_share.c's: a joiner leaves its game, told why) */
boolean map_share_client_precache_failed(char const *level_name, char const *why);

/* A map that could not be precached: missing, cut short, a Halo PC map named
as an Xbox level with PC maps off, too big (cache_files_windows.c says which).
Retail Halo stopped at the damaged disc error for any of them, as this did:
in a joiner's lobby, the host's map (Ben's Battle Creek, October 2026), the
game closing. Now the player is told why: a joiner leaves its game at its next
frame (`blocking` FALSE: the lobby's precache, map_share.c), a host is told
at once, and a map being loaded is recorded as refused, so game_load fails
and the menu says why (custom_edition_cache_load_failure_show;
network_game_create_game_objects ends a network game). The menus' own map
has no menu to go back to: FALSE, and the damaged disc as before. */
boolean cache_files_precache_failed(
	char const *map_name,
	boolean blocking)
{
	void platform_log(char const *format, ...);
	char why[320];
	char const *name = tag_name_strip_path(map_name ? map_name : "");

	if (!csstrcasecmp(name, "ui"))
	{
		return FALSE;
	}
	if (!name[0])
	{
		snprintf(why, sizeof(why), T("no map was named"));
		platform_log("map: a map with no name could not be precached");
		error(_error_silent, "cache: a map with no name could not be precached");
		if (blocking)
		{
			halo_map_load_refused("", why);
		}
		return TRUE;
	}
	cache_files_precache_failure_describe(map_name, why, sizeof(why));
	platform_log("map: %s could not be precached: %s", name, why);
	/* (the menus' map lists show it as unusable from now on when it was the
	file's fault: map_checks.c) */
	{
		void map_checks_unusable(char const *level_name);
		void map_checks_forget(void);

		if (cache_files_precache_failure_the_file())
			map_checks_unusable(map_name);
		else
			map_checks_forget();
	}
	error(_error_silent, "cache: '%s' could not be precached: %s", map_name, why);
	csstrncpy(cache_files_precache_failed_map, map_name, sizeof(cache_files_precache_failed_map) - 1);
	cache_files_precache_failed_map[sizeof(cache_files_precache_failed_map) - 1] = 0;
	if (!blocking)
	{
		/* (a host's or a lone player's map chosen in the menus: said now,
		once (the map is not tried again until chosen again); the game
		does not start without it) */
		if (!map_share_client_precache_failed(map_name, why))
		{
			void platform_show_message(char const *title, char const *message);
			char message[480];
			/* (port: said once: a host's own client asks for the same map again as it joins
			its game, and failed the same way a moment after the host's own try, the dialog
			twice; the same map within 20 s is the one already told) */
			static char said_map[64];
			static unsigned long said_at;
			unsigned long now = system_milliseconds();

			if (said_at && !csstrcasecmp(said_map, name) && (long)(now - said_at) < 20000)
			{
				platform_log("map: %s's failure was just told", name);
				return TRUE;
			}
			csstrncpy(said_map, name, sizeof(said_map) - 1);
			said_map[sizeof(said_map) - 1] = 0;
			said_at = now ? now : 1;
			/* (a Halo 2 campaign level the Vita does not make: its title,
			then what to do, h2_level.h's H2_LEVEL_NOT_SET_UP) */
			if (!strncmp(why, "isn't set up on this Vita", 25))
				snprintf(message, sizeof(message), "%s %s.", custom_edition_maps_level_title(map_name), why);
			else
				snprintf(message, sizeof(message), T("Couldn't load %s: %s."), custom_edition_maps_level_title(map_name), why);
			platform_show_message(T("Halo: map"), message);
		}
		return TRUE;
	}
	halo_map_load_refused(map_name, why);

	return TRUE;
}
#endif

#ifdef HALO_LINUX
/* (cache_files_give_time_to_precache: since when a precache's start has
waited for the textures' loads, and for how long it may; the map it is for) */
static unsigned long cache_files_precache_deferred_since;
static char cache_files_precache_deferred_map[256];
#define PRECACHE_TEXTURE_DEFER_MILLISECONDS 30000UL

/* (the precache of `map_name` waits to start) */
static void cache_files_precache_defer(
	char const *map_name)
{
	if (!cache_files_precache_deferred_since || csstrcmp(cache_files_precache_deferred_map, map_name))
	{
		cache_files_precache_deferred_since = system_milliseconds() | 1;
		csstrncpy(cache_files_precache_deferred_map, map_name, sizeof(cache_files_precache_deferred_map) - 1);
		cache_files_precache_deferred_map[sizeof(cache_files_precache_deferred_map) - 1] = 0;
	}

	return;
}

/* port: whether the precache of `map_name` waits to start - for another
map's copy to stop, or for the textures' loads - and may now (the copy has
stopped; the loads are done, or its wait is over): main.c then gives it time
again */
boolean cache_files_precache_deferred(
	char const *map_name)
{
	return cache_files_precache_deferred_since && map_name && map_name[0] &&
		!csstrcmp(cache_files_precache_deferred_map, map_name) &&
		(!cache_files_precache_in_progress() || cache_copy_compressed_file_complete()) &&
		(!texture_cache_loads_pending() ||
			system_milliseconds() - cache_files_precache_deferred_since >= PRECACHE_TEXTURE_DEFER_MILLISECONDS);
}
#endif

boolean cache_files_give_time_to_precache(
	char const *map_name)
{
	boolean result = FALSE;

#ifdef HALO_LINUX
	/* (port: no map named, nothing to precache: an empty name passed for
	precached when a cache file was empty, and was a damaged disc when none
	was, network_game_client_update_precache_status) */
	if (!map_name || !map_name[0])
	{
		return FALSE;
	}
#endif
	if (cache_files_precache_map_loaded(map_name))
	{
		result = TRUE;
#ifdef HALO_LINUX
		cache_files_precache_deferred_since = 0;
#endif
	}
#ifdef HALO_LINUX
	/* (port: one that failed is not tried again each second) */
	else if (cache_files_precache_failed_map[0] && map_name &&
		!csstrcasecmp(cache_files_precache_failed_map, map_name) &&
		!cache_files_precache_in_progress())
	{
		cache_files_precache_deferred_since = 0;
	}
#endif
#if defined(HALO_LINUX) && !defined(HALO_DEDICATED_SERVER)
	/* port: another map's copy under way is asked to stop, and its end
	waited for by a later ask (main.c's, the next frame: the precache waits,
	cache_files_precache_deferred), not here: the copy stops between its
	pieces of the memory card's (xbox_files.c), and the game thread waited
	for the piece in progress */
	else if (cache_files_precache_in_progress() && !cache_files_precache_is_copying_map(map_name) &&
		!cache_copy_compressed_file_complete())
	{
		cache_files_precache_map_queue_end();
		cache_files_precache_defer(map_name);
	}
#endif
	else
	{
		if (cache_files_precache_in_progress() &&
			!cache_files_precache_is_copying_map(map_name))
		{
			cache_files_precache_map_end();
		}

		if (cache_files_precache_in_progress())
		{
			real progress;
			short status = cache_files_precache_map_status(&progress);

#ifdef HALO_LINUX
			/* port: said, not a damaged disc (cache_files_precache_failed) */
			if (status == 2)
			{
				cache_files_precache_map_end();
				if (!cache_files_precache_failed(map_name, FALSE))
				{
					display_error_damaged_media_reason("the menus' map %s could not be copied to the map cache",
						map_name ? map_name : "");
					display_error_damaged_media();
				}
			}
#else
			if (status == 2)
				display_error_damaged_media();
#endif
			else if (status == 1)
				cache_files_precache_map_end();
		}
#ifdef HALO_LINUX
		/* port: not while a texture's load is under way: a copy's start
		takes the texture cache's memory once every load is done
		(texture_cache_steal_memory), and the game thread waited for them -
		1.7 s of a lobby's frame on the harness's memory card as the menus
		came back after a game and the host chose the next map. The lobby
		asks again each second (network_game_client_update_precache_status);
		after PRECACHE_TEXTURE_DEFER_MILLISECONDS of loads it waits for them,
		as before (the menus' loads end: a screen's textures are finite). */
		else if (texture_cache_loads_pending() &&
			(!cache_files_precache_deferred_since || csstrcmp(cache_files_precache_deferred_map, map_name) ||
				system_milliseconds() - cache_files_precache_deferred_since < PRECACHE_TEXTURE_DEFER_MILLISECONDS))
		{
			cache_files_precache_defer(map_name);
		}
#endif
		else
		{
#ifdef HALO_LINUX
			cache_files_precache_deferred_since = 0;
#endif
			cache_files_precache_set_priority(0);
			if (!cache_files_precache_map_begin(map_name, FALSE))
#ifdef HALO_LINUX
			{
				if (!cache_files_precache_failed(map_name, FALSE))
				{
					display_error_damaged_media_reason("the menus' map %s could not be precached", map_name ? map_name : "");
					display_error_damaged_media();
				}
			}
#else
				display_error_damaged_media();
#endif
		}
	}

	return result;
}

#ifdef HALO_LINUX
void game_loading_screen_h2_wait(void);
/* port: a Halo 2 level's load in steps, logged, the loading screen drawn between (h2_level.h) */
void h2_load_step(char const *what);
#endif

#ifdef HALO_LINUX
/* (h2_kit_load_fill) size bytes of the open cache file at offset, read to to */
static int cache_file_level_read(
	void *context,
	unsigned long offset,
	unsigned long size,
	void *to)
{
	boolean read_complete = FALSE;
	/* (reads are of whole sectors: one of its own, the bytes asked for
	copied out of it) */
	unsigned long start = offset & ~(unsigned long)(CACHE_FILE_SECTOR_SIZE - 1);
	unsigned long length = (offset + size - start + CACHE_FILE_SECTOR_SIZE - 1) & ~(unsigned long)(CACHE_FILE_SECTOR_SIZE - 1);
	unsigned char *sectors = (unsigned char *)malloc(length + CACHE_FILE_SECTOR_SIZE);

	(void)context;
	if (!sectors)
		return FALSE;
	cache_file_read(NONE, (long)start, (long)length, sectors, &read_complete, TRUE);
	while (!read_complete)
		SwitchToThread();
	if (read_complete == TRUE)
		memcpy(to, sectors + (offset - start), size);
	free(sectors);
	return read_complete == TRUE;
}
#endif

long scenario_tags_load(
	char const *scenario_name)
{
	long result;
	char const *stripped_scenario_name;
	void *tag_cache_base_address;
	boolean read_complete;

	stripped_scenario_name = tag_name_strip_path(scenario_name);
	result = NONE;
#ifdef HALO_LINUX
	csstrncpy(cache_files_loaded_map, stripped_scenario_name, sizeof(cache_files_loaded_map) - 1);
	cache_files_loaded_map[sizeof(cache_files_loaded_map) - 1] = 0;
#endif
	texture_cache_open();
	sound_cache_open();
#ifdef HALO_LINUX
	/* port: the menus' XML read meanwhile, on a thread of its own, for
	ui.map (port/linux/game/menu_tags.c) */
	{
		extern void menu_tags_preload(char const *map_name);

		menu_tags_preload(stripped_scenario_name);
	}
	/* a Halo Custom Edition map, when those may run, is read in place into
	its own tag cache and has no Xbox vertex or index buffers
	(port/linux/game/custom_edition_cache.c) */
	if (custom_edition_cache_playable(stripped_scenario_name))
	{
		/* (a Halo 2 level's large tag cache given back first: the texture
		cache home again) */
		if (physical_memory_tag_cache_large())
		{
			texture_cache_close();
			physical_memory_tag_cache_fit(0);
			texture_cache_open();
		}
		cache_file_globals.tag_header = custom_edition_cache_tags_load(
			stripped_scenario_name,
			&cache_file_globals.header);
		if (cache_file_globals.tag_header)
		{
			global_tag_instances = cache_file_globals.tag_header->tag_instances;
			halo_loaded_tag_count = cache_file_globals.tag_header->tag_count;
			cache_file_globals.tags_loaded = TRUE;
			result = cache_file_globals.tag_header->scenario_tag_index;
			/* (port: its sounds too long for a permutation made chains of
			them, and its Ogg Vorbis sounds' sound cache file opened on the
			decoding thread: custom_edition_sounds.c) */
			custom_edition_sounds_map_loaded();
			/* (port: MCC's own ui.map as the menus' map: the PC menus' XML
			screens are built into its tags as an Xbox ui.map's are. A
			multiplayer map - the header's type 1 - gets the in-game set as
			an Xbox level does: the ElDewrito carnage report and scoreboard,
			the Halo 3 pause. Without it a game on a Custom Edition map, a
			host's of any version, ended on the game's own report whatever
			the player chose - RC2, Oct 25 2026. A campaign map keeps the
			game's own screens) */
			{
				extern void menu_tags_loaded(char const *map_name);
				short map_type;

				csmemcpy(&map_type, cache_file_globals.header.reserved60, sizeof(map_type));
				if (!csstrcasecmp(stripped_scenario_name, "ui") || map_type == 1)
					menu_tags_loaded(stripped_scenario_name);
			}
			/* (port: Forge, forge.c - a Forge, Command or FIREFIGHT game
			asked for on this map starts; anything of the last map's is
			gone. An install from MCC alone - the Vita's Setup, automatic
			mode - plays them on MCC's own copy of the multiplayer map,
			read here: without this its game never started) */
			{
				extern void forge_map_loaded(char const *scenario_name);

				forge_map_loaded(tag_get_name(result));
			}
		}
		else
		{
			/* (a map that cannot be loaded leaves nothing open: the menu's
			map is loaded next, custom_edition_cache_load_failure_show, and
			a texture cache opened twice lost the menu's textures) */
			sound_cache_close();
			texture_cache_close();
			cache_files_loaded_map[0] = 0;
		}

		return result;
	}
#endif
	if (cache_file_open(stripped_scenario_name, &cache_file_globals.header))
	{
		tag_cache_base_address = physical_memory_get_tag_cache_base_address();
		if (cache_file_header_verify(&cache_file_globals.header, scenario_name, TRUE))
		{
#ifdef HALO_LINUX
			/* port: a tag cache with the room the map needs (a large Halo 2
			level's own: physical_memory_map.c), else the map is refused */
			void *texture_cache_before = physical_memory_get_texture_cache_base_address();
			boolean fits = physical_memory_tag_cache_fit(cache_file_header_tag_cache_room(&cache_file_globals.header));
			/* port: a direct Halo 2 level (no level file, HALO_H2_DIRECT): its
			tags are made into the tag cache, not read (port/linux/game/h2_level.h) */
			boolean cache_file_direct_open(void);
			boolean direct_level = cache_file_direct_open();

			/* (the texture cache moved, or home again: opened there - it is
			empty yet) */
			if (physical_memory_get_texture_cache_base_address() != texture_cache_before)
			{
				texture_cache_close();
				texture_cache_open();
			}
			if (!fits)
			{
				error(_error_silent, "the cache file '%s' needs a larger tag cache than there is room for", scenario_name);
				cache_file_close();
				halo_map_load_refused(scenario_name, "not enough memory for this level's tags");

				return NONE;
			}
			tag_cache_base_address = physical_memory_get_tag_cache_base_address();
#endif
			csmemset(tag_cache_base_address, 0xCD, TAG_CACHE_SIZE);
#ifdef HALO_LINUX
			/* port: a Halo 2 level's load's steps begin (h2_level.h); another map's none */
			h2_load_step(cache_file_header_is_h2_level(&cache_file_globals.header) ? NULL : "");
#endif
#ifdef HALO_LINUX
			if (direct_level)
			{
				boolean h2_level_direct_make(char const *name, unsigned char *tags, unsigned long room, void *header, char *why,
					long why_size);
				void cache_file_direct_header_set(struct cache_file_header const *header);
				boolean cache_file_direct_open_halo3(void);
				boolean h3_level_direct_make(char const *name, unsigned char *tags, unsigned long room, void *header, char *why,
					long why_size);
				void platform_log(char const *format, ...);
				char why[192];
				boolean made = FALSE;
				long attempt;

				/* (its room is known only once made: made in the tag cache the
				resolve asked for - the fixed one for a multiplayer level, the
				large for a mission -, and made again in the other when the
				room it came to says a file level would have had that one: the
				same cache, so the same memory layout, as the file level's) */
				for (attempt = 0; attempt < 2 && !made; attempt++)
				{
					boolean large_held = physical_memory_tag_cache_large();
					boolean large_needed;
					void *texture_before = physical_memory_get_texture_cache_base_address();

					/* (a Halo 3 level's the same way: port/linux/game/h3_level.h) */
					made = cache_file_direct_open_halo3() ?
						h3_level_direct_make(stripped_scenario_name, tag_cache_base_address, (unsigned long)TAG_CACHE_SIZE,
							&cache_file_globals.header, why, sizeof(why)) :
						h2_level_direct_make(stripped_scenario_name, tag_cache_base_address, (unsigned long)TAG_CACHE_SIZE,
							&cache_file_globals.header, why, sizeof(why));
					/* (failed in the fixed one: perhaps for want of room - the large) */
					large_needed = made ? cache_file_header_tag_cache_room(&cache_file_globals.header) > TAG_CACHE_FIXED_SIZE :
						!large_held;
					if (attempt > 0 || large_needed == large_held || (!made && large_held))
						break;
					made = FALSE;
					if (!physical_memory_tag_cache_fit(large_needed ? (unsigned long)TAG_CACHE_LARGE_MAXIMUM_SIZE : 0))
					{
						snprintf(why, sizeof(why), "not enough memory for this level's tags");
						break;
					}
					if (physical_memory_get_texture_cache_base_address() != texture_before)
					{
						texture_cache_close();
						texture_cache_open();
					}
					tag_cache_base_address = physical_memory_get_tag_cache_base_address();
					csmemset(tag_cache_base_address, 0xCD, TAG_CACHE_SIZE);
					platform_log("cache: the direct level %s made again in the %s tag cache (%lu KB)", stripped_scenario_name,
						large_needed ? "large" : "fixed", (unsigned long)TAG_CACHE_SIZE / 1024);
				}
				if (!made)
				{
					error(_error_silent, "the direct level '%s' could not be made: %s", scenario_name, why);
					cache_file_close();
					halo_map_load_refused(scenario_name, why);

					return NONE;
				}
				cache_file_direct_header_set(&cache_file_globals.header);
				{
					void h2_level_direct_room_remember(char const *name, unsigned long room);
					void h3_level_direct_room_remember(char const *name, unsigned long room);

					/* (the room it came to: made in that tag cache at once next time;
					a Halo 3 level's kept in memory by h3_level.c - no file is written
					for a Halo 3 level, and Halo 2's folder has its own zanzibar) */
					if (cache_file_direct_open_halo3())
						h3_level_direct_room_remember(stripped_scenario_name,
							cache_file_header_tag_cache_room(&cache_file_globals.header));
					else
						h2_level_direct_room_remember(stripped_scenario_name,
							cache_file_header_tag_cache_room(&cache_file_globals.header));
				}
				read_complete = TRUE;
			}
			else
#endif
			{
			cache_file_read(
				NONE,
				cache_file_globals.header.tag_data_offset,
				cache_file_globals.header.tag_data_size,
				tag_cache_base_address,
				&read_complete,
				TRUE);
			while (!read_complete)
			{
				SwitchToThread();
#ifdef HALO_LINUX
				/* port: Halo 2's loading screen goes on while the tags read
				(game.c; nothing when it is not up) */
				game_loading_screen_h2_wait();
#endif
			}
			}

#ifdef HALO_LINUX
			h2_load_step("the tags made or read");
#endif
			/* port (from OpenCE, MrBruh's "Harden map and network input"):
			tags that did not all read, or whose header cannot be trusted,
			are not loaded: the map is refused, as one whose header is wrong
			is, and closed for the next to open (the header is checked where
			the tags are, once relocated) */
			if (read_complete != TRUE)
			{
				error(_error_silent, "the cache file '%s' could not be read", scenario_name);
				cache_file_close();
				halo_map_load_refused(scenario_name, "this map file is damaged or not supported");

				return NONE;
			}
#ifdef HALO_LINUX
			/* port: a Halo 2 level's kit's tags, not saved in it, made from
			h2kit.pack as the builder made them, before the tags are relocated
			(port/linux/game/h2_level.c h2_kit_load_fill) */
			{
				extern int h2_kit_load_fill(unsigned char const *file_header, unsigned char *tags, unsigned long *tag_data_size,
					unsigned long tag_cache_size, unsigned long link, int (*read)(void *context, unsigned long offset, unsigned long size,
					void *to), void *context, char const *map_name);
				unsigned long whole_size = (unsigned long)cache_file_globals.header.tag_data_size;
				/* (a direct level's kit tags were placed by its make) */
				int filled = direct_level ? 1 : h2_kit_load_fill((unsigned char const *)&cache_file_globals.header, tag_cache_base_address, &whole_size,
					(unsigned long)TAG_CACHE_SIZE, 0x803A6000UL, cache_file_level_read, NULL, stripped_scenario_name);

				/* (the tag data the whole, the kit's tags among them) */
				cache_file_globals.header.tag_data_size = (long)whole_size;
				if (!filled)
				{
					cache_file_close();
					halo_map_load_refused(scenario_name, "this level's kit could not be made: run Setup again");

					return NONE;
				}
			}
#endif
#ifdef HALO_RELOCATABLE_TAG_CACHE
			/* (a direct level's tags were made where they lie: nothing to relocate) */
			if (!direct_level)
				halo_tag_relocate_tags(tag_cache_base_address, cache_file_globals.header.tag_data_size);
#endif
#ifdef HALO_LINUX
			/* port: HALO_H2_DIRECT_CHECK=1, a file level: the same level made
			again directly and compared with these tags, byte for byte
			(port/linux/game/h2_level.h, the compare tool of the direct level) */
			if (!direct_level && cache_file_header_is_h2_level(&cache_file_globals.header))
			{
				void h2_level_direct_check(char const *map_name, unsigned char *tags, unsigned long tag_data_size,
					unsigned long tag_cache_size, int (*file_read)(void *context, unsigned long offset, unsigned long size, void *to));

				h2_level_direct_check(stripped_scenario_name, tag_cache_base_address,
					(unsigned long)cache_file_globals.header.tag_data_size, (unsigned long)TAG_CACHE_SIZE, cache_file_level_read);
			}
			/* port: a Halo 2 level's tags made as it loads, after the map's
			(port/linux/game/h2_load_tags.c), before any is checked: the tag
			data then ends past them */
			{
				extern int h2_load_tags_make(unsigned char const *file_header, unsigned char *tags, unsigned long *tag_data_size,
					unsigned long tag_cache_size, char const *map_name);
				unsigned long made_size = (unsigned long)cache_file_globals.header.tag_data_size;

				if (!h2_load_tags_make((unsigned char const *)&cache_file_globals.header, tag_cache_base_address, &made_size,
					(unsigned long)TAG_CACHE_SIZE, stripped_scenario_name))
				{
					cache_file_close();
					halo_map_load_refused(scenario_name, "this level's tags could not be made: run Setup again");

					return NONE;
				}
				cache_file_globals.header.tag_data_size = (long)made_size;
			}
			/* port: the Halo 2 modules below each open the level's MCC map:
			one open kept and shared through the load (h2_cache.h), let go
			after the last of them */
			{
				extern void h2_cache_keep_begin(void);

				h2_cache_keep_begin();
				h2_load_step("the tags made at load (h2_load_tags_make)");
			}
			/* port: a Halo 2 level's models and animations made again from
			its MCC map and compared with its own, HALO_H2_MODELS_AT_LOAD=1
			(port/linux/game/h2_models_load.inc) - before the tag check, which
			corrects some of them */
			{
				extern void h2_models_map_loaded(char const *map_name);

				h2_models_map_loaded(stripped_scenario_name);
				h2_load_step("the models at load");
			}
			/* port: HALO_H2_TAGS_HASH=<file>: every tag hashed, position-free,
			the proof of the tags made at load (h2_effects.c h2_tags_hash_dump) */
			{
				extern void h2_tags_hash_dump(unsigned char *tags, unsigned long tag_data_size, char const *map_name);

				h2_tags_hash_dump((unsigned char *)tag_cache_base_address, (unsigned long)cache_file_globals.header.tag_data_size,
					stripped_scenario_name);
			}
#endif
			if (!cache_file_tag_header_verify(
				tag_cache_base_address,
				cache_file_globals.header.tag_data_size,
				scenario_name))
			{
				cache_file_close();
				halo_map_load_refused(scenario_name, "this map file is damaged or not supported");

				return NONE;
			}
			cache_file_globals.tag_header = tag_cache_base_address;
			match_vassert(
				"c:\\halo\\SOURCE\\cache\\cache_files.c",
				0x94,
				cache_file_globals.tag_header->signature == CACHE_FILE_TAG_HEADER_SIGNATURE,
				csprintf(
					temporary,
					"signature is '%c%c%c%c', should be '%c%c%c%c'",
					((char *)&cache_file_globals.tag_header->signature)[3],
					((char *)&cache_file_globals.tag_header->signature)[2],
					((char *)&cache_file_globals.tag_header->signature)[1],
					((char *)&cache_file_globals.tag_header->signature)[0],
					't',
					'a',
					'g',
					's'));
#ifdef HALO_LINUX
			/* port: refuse a map whose tag header is damaged or crafted
			before anything reads its tags (tag_cache_base_address holds the
			relocated tags now) */
			if (!cache_file_tag_header_valid(cache_file_globals.tag_header)
#ifdef HALO_RELOCATABLE_TAG_CACHE
				/* a tag block whose count or pointer did not fit the tag data:
				a crafted map (tag_relocate.c) */
				|| (!direct_level && halo_tag_relocate_anomalies() != 0)
#endif
				)
			{
				error(_error_silent, "cache: '%s' has a damaged or unsupported tag header; refusing it", scenario_name);
				halo_map_load_refused(scenario_name, "this map file is damaged or not supported");
				cache_file_globals.tag_header = NULL;
				return NONE;
			}
			/* port (from OpenCE, MrBruh's "Validate map tags before
			loading"): and every tag checked against its group's schema
			before anything reads it (port/linux/game/tag_validate.c), where
			the tags are now (relocated): a map whose tags' pointers cannot be
			trusted is refused; what can be corrected is */
			{
				boolean validated;

				/* port: a Halo 2 level this machine made at the PC tier
				has the Custom Edition tools' block maximums (h2_caps.h:
				its player graphs' animations past the Xbox's 256) */
				tag_validate_allow_tool_maximums((boolean)h2_caps_level_lifted(&cache_file_globals.header));
				validated = tag_validate_tags(
					tag_cache_base_address,
					cache_file_globals.header.tag_data_size,
					cache_file_globals.header.file_length,
					stripped_scenario_name);
				/* port: HALO_H2_TAGS_HASH: every tag hashed again after the check,
				to <name>.after (h2_effects.c h2_tags_hash_dump) */
				{
					extern void h2_tags_hash_dump_after(unsigned char *tags, unsigned long tag_data_size, char const *map_name);

					h2_tags_hash_dump_after((unsigned char *)tag_cache_base_address, (unsigned long)cache_file_globals.header.tag_data_size,
						stripped_scenario_name);
				}
				tag_validate_allow_tool_maximums(FALSE);

				if (!validated)
				{
					error(_error_silent, "cache: '%s' failed the tag check (above); refusing it", scenario_name);
					/* (a check with no memory to run in is the session's
					memory, not the map: the player is told to restart) */
					halo_map_load_refused(scenario_name, tag_validate_out_of_memory() ?
						"out of memory: restart the game" : "this map file is damaged or not supported");
					cache_file_globals.tag_header = NULL;
					return NONE;
				}
				if (tag_validate_corrections())
				{
					error(_error_silent, "cache: '%s' needed %ld tag corrections (above)", scenario_name,
						tag_validate_corrections());
				}
			}
#endif
			global_tag_instances = cache_file_globals.tag_header->tag_instances;
#ifdef HALO_LINUX
			halo_loaded_tag_count = cache_file_globals.tag_header->tag_count;
#endif
			tags_header_register_vertex_and_index_buffers(cache_file_globals.tag_header);
#ifdef HALO_LINUX
			/* port: and the tables of the tags made as the level loaded
			(h2_load_tags.c), now that the tag check has seen them */
			{
				extern void h2_load_tags_buffers_register(void);

				h2_load_tags_buffers_register();
				h2_load_step("the tag check and buffers");
			}
#endif
			cache_file_globals.tags_loaded = TRUE;
#ifdef HALO_LINUX
			/* port: a PAL map played as the NTSC maps are (port/linux/game/pal_tags.c) */
			{
				extern void pal_tags_loaded(char const *build);

				pal_tags_loaded(cache_file_globals.header.build);
			}
#endif
			result = cache_file_globals.tag_header->scenario_tag_index;
#ifdef HALO_LINUX
			/* port: OpenCE's multiplayer screens, added to ui.map's tags
			when the player's Halo PC data is in the maps folder
			(port/linux/game/menu_tags.c) */
			{
				extern void menu_tags_loaded(char const *map_name);

				menu_tags_loaded(stripped_scenario_name);
				h2_load_step("the in-game menus");
			}
			/* port: Forge (port/linux/game/forge.c): a Forge game asked
			for on this map starts; anything of the last map's is gone */
			{
				extern void forge_map_loaded(char const *scenario_name);

				forge_map_loaded(tag_get_name(result));
				h2_load_step("forge");
			}
			/* port: the first local player's model from a Custom Edition
			map, in a local multiplayer game (port/linux/game/player_models.c) */
			{
				extern void player_models_map_loaded(long scenario_index);

				player_models_map_loaded(result);
				h2_load_step("the player models");
			}
			/* port: the part palettes of a Halo 2 level's characters of
			more nodes than the renderer skins at once (h2_biped.c, the
			PC's; any other map's cleared) */
			{
				extern void h2_bipeds_part_palettes(void);

				h2_bipeds_part_palettes();
				h2_load_step("the bipeds' part palettes");
			}
			/* port: a Halo 2 campaign level's AI (h2_ai.c) - before its
			sounds, which carry its mission dialogue's lines */
			{
				extern void h2_ai_map_loaded(char const *map_name);

				h2_ai_map_loaded(stripped_scenario_name);
				h2_load_step("the AI");
			}
			/* port: a Halo 2 level's stand-in sounds given Halo 2's own,
			from the player's sounds_neutral.dat (port/linux/game/h2_sound.c) */
			{
				extern void h2_sounds_map_loaded(char const *map_name);

				h2_sounds_map_loaded(stripped_scenario_name);
				h2_load_step("the sounds");
			}

			/* port: a Halo 2 level's bitmaps full size on the PC, from the
			sidecar beside its file (port/linux/game/h2_texture_sidecar.c) */
			{
				extern void h2_texture_sidecar_map_loaded(char const *map_name);
				extern void h2_texture_source_map_loaded(char const *map_name);

				h2_texture_sidecar_map_loaded(stripped_scenario_name);
				/* (port: and those left in MCC's textures.dat, read from
				there - port/linux/game/h2_texture_source.c) */
				h2_texture_source_map_loaded(stripped_scenario_name);
				h2_load_step("the texture sources");
			}
			/* port: a Halo 2 level's large textures' bases resident, their
			detail streamed (port/linux/game/h2_texture_stream.c) */
			{
				extern void h2_texture_stream_map_loaded(char const *map_name);

				h2_texture_stream_map_loaded(stripped_scenario_name);
				h2_load_step("the texture streaming's bases");
			}
			{
				extern void h2_texture_source_report(void);

				h2_texture_source_report();
			}
			/* port: Halo 2's gravity on a Halo 2 level, Halo CE's on any
			other map (port/linux/game/h2_player_physics.c) */
			{
				extern void h2_player_physics_map_loaded(char const *scenario_name);

				h2_player_physics_map_loaded(tag_get_name(result));
				h2_load_step("the player physics");
			}
			/* port: a Halo 2 level's crates' physics, from its Halo 2 map
			(port/linux/game/ragdolls_props.c) */
			{
				extern void ragdolls_props_map_loaded(char const *map_name);

				ragdolls_props_map_loaded(stripped_scenario_name);
				h2_load_step("the ragdolls and props");
			}
			/* port: a Halo 2 level's phantoms - its gravity lifts -, from
			its Halo 2 map (port/linux/game/h2_phantoms.c) */
			{
				extern void h2_phantoms_map_loaded(char const *map_name);

				h2_phantoms_map_loaded(stripped_scenario_name);
				h2_load_step("the phantoms");
			}
			/* port: a Halo 2 level's multiplayer rules (spawn influences,
			zones, starting grenades), from its Halo 2 map
			(port/linux/game/h2_rules.c) */
			{
				extern void h2_rules_map_loaded(char const *map_name);

				h2_rules_map_loaded(stripped_scenario_name);
				h2_load_step("the rules");
				{
					extern void h2_hud_mp_preload(void);

					h2_hud_mp_preload();
				}
			}
			/* port: a Halo 2 level's weapons' dual wielding, recoil and
			overheated heat loss, from its Halo 2 map, whether the level was
			made in this session or loaded from its file
			(port/linux/game/h2_weapons.c) */
			{
				extern void h2_weapon_fields_map_loaded(char const *map_name);

				h2_weapon_fields_map_loaded(stripped_scenario_name);
				h2_load_step("the weapons' values");
			}
			/* port: a Halo 2 level's bipeds' overshield shaders, found by
			name (port/linux/game/h2_biped.c) */
			{
				extern void h2_bipeds_overshields_map_loaded(void);

				h2_bipeds_overshields_map_loaded();
				h2_load_step("the overshields");
			}
			/* port: a Halo 2 level's globals' player values, from its Halo 2
			map (port/linux/game/h2_biped.c) */
			{
				extern void h2_bipeds_globals_map_loaded(char const *map_name);

				h2_bipeds_globals_map_loaded(stripped_scenario_name);
				h2_load_step("the bipeds' globals");
			}
			/* (the shared open of the MCC map let go: h2_cache.h) */
			{
				extern void h2_cache_keep_end(void);

				h2_cache_keep_end();
				h2_load_step("the keep's end");
			}
			/* (harness, the direct level's A/B: HALO_H2_TAGS_DUMP=path writes the
			loaded tags - every maker's done - to path, for a word compare of a
			file level's and a direct one's) */
			if (getenv("HALO_H2_TAGS_DUMP") && cache_file_header_is_h2_level(&cache_file_globals.header))
			{
				FILE *dump = fopen(getenv("HALO_H2_TAGS_DUMP"), "wb");

				if (dump)
				{
					fwrite(tag_cache_base_address, 1, (size_t)TAG_CACHE_SIZE, dump);
					fclose(dump);
				}
			}
#endif
		}
		/* port: a map refused is closed for the next to open */
		else
		{
			cache_file_close();
		}
	}
#ifdef HALO_LINUX
	/* port: an Xbox cache that did not load (not in the cache, a header that
	failed cache_file_header_verify, or a tag header refused above) returns
	to the menu with a message rather than stopping the game fatally */
	if (result == NONE)
	{
		halo_map_load_refused(stripped_scenario_name, "this map file is damaged or not supported");
	}
#endif

	return result;
}

boolean scenario_structure_bsp_load(
	struct scenario_structure_bsp_reference *reference)
{
	struct cache_file_tag_instance *tag_instance;
	byte *tag_cache_base_address;
#ifdef HALO_LINUX
	unsigned long long started = halo_load_profile_now();
#endif
	/* port: the bsp's header, once read and checked */
	struct cache_file_structure_bsp_header *structure_bsp_header;
#ifdef HALO_LINUX
	/* port: a Halo 2 level's room after it for its world's collision BSP */
	unsigned long world_room = 0;
#endif

#ifdef HALO_LINUX
	/* port: the menus' live backdrop's bsp (port/linux/game/menu_backdrop.c),
	a scene pack's: nothing read, its header the backdrop's */
	{
		extern int menu_backdrop_structure_bsp_load(struct scenario_structure_bsp_reference const *reference,
			void **header);
		void *backdrop_header = NULL;

		if (menu_backdrop_structure_bsp_load(reference, &backdrop_header))
		{
			cache_file_globals.structure_bsp_header = backdrop_header;
			return backdrop_header != NULL;
		}
	}
#endif

	/* port (from OpenCE, MrBruh's "Harden map and network input"): the tag
	data's size was checked as the map loaded (cache_file_header_verify);
	the bsp's reference is the map's, and is checked before anything is
	read where it says, its read rounded up to whole sectors too (a Custom
	Edition map's by its own loader) */
	if (!custom_edition_cache_tags_loaded() &&
		(cache_file_globals.header.tag_data_size < 0 ||
			cache_file_globals.header.tag_data_size > TAG_CACHE_SIZE ||
			!cache_file_structure_bsp_reference_verify(reference)))
	{
		halo_map_load_refused(cache_files_loaded_map, "this map file is damaged or not supported");
		return FALSE;
	}

	tag_cache_base_address = physical_memory_get_tag_cache_base_address();
#ifdef HALO_LINUX
	/* port: a structure BSP reference's file range and load address come
	from the (untrusted) map; the Xbox loader reads file_size bytes from the
	file into base_address. Refuse one that would read out of the file or
	write past the tag cache (a Custom Edition BSP is read and bounds-checked
	by custom_edition_cache.c instead). */
	if (!custom_edition_cache_tags_loaded())
	{
		unsigned long tag_data_size = (unsigned long)cache_file_globals.header.tag_data_size;
		unsigned long base = (unsigned long)tag_cache_base_address;
		unsigned long load = (unsigned long)reference->base_address;

		/* (and a Halo 2 level's room after it for its collision BSP, read
		from the map as it loads: h2_world.h) */
		world_room = h2_world_structure_bsp_room(reference);
		if (reference->file_offset < (long)sizeof(struct cache_file_header) ||
			world_room > TAG_CACHE_SIZE ||
			(unsigned long)reference->file_size > TAG_CACHE_SIZE - world_room ||
			(unsigned long)reference->file_size + world_room > base + TAG_CACHE_SIZE - load ||
			reference->file_size <= 0 ||
			(unsigned long)reference->file_size > TAG_CACHE_SIZE - tag_data_size ||
			reference->file_offset > cache_file_globals.header.file_length ||
			(unsigned long)reference->file_size > (unsigned long)(cache_file_globals.header.file_length - reference->file_offset) ||
			load < base + tag_data_size ||
			load >= base + TAG_CACHE_SIZE ||
			(unsigned long)reference->file_size > base + TAG_CACHE_SIZE - load)
		{
			error(_error_silent, "cache: structure BSP %ld has a damaged or unsupported range (0x%lX+0x%lX at 0x%lX); refusing it",
				(long)reference->structure_bsp.index, (unsigned long)reference->file_offset,
				(unsigned long)reference->file_size, load);
			halo_map_load_refused(cache_files_loaded_map, "this map file is damaged or not supported");
			return FALSE;
		}
	}
	if (!custom_edition_cache_tags_loaded())
	{
		/* (port: but the scene packs' bytes, after the tags and after the
		bsps, and a build's scratch: port/linux/game/scene_packs.c) */
		void scene_packs_free_room_clear(void);

		scene_packs_free_room_clear();
	}
#else
	csmemset(
		tag_cache_base_address + cache_file_globals.header.tag_data_size,
		0xCD,
		0x01600000 - cache_file_globals.header.tag_data_size);
#endif
#ifdef HALO_LINUX
	halo_load_profile_add(_halo_load_bsp_clear, started, TAG_CACHE_SIZE - cache_file_globals.header.tag_data_size);
	started = halo_load_profile_now();
#endif
	{
		boolean read_complete;

		cache_file_read(
			NONE,
			reference->file_offset,
			reference->file_size,
			reference->base_address,
			&read_complete,
			TRUE);
		while (!read_complete)
		{
			SwitchToThread();
			if (system_milliseconds() - sound_render_time() > 33)
			{
				sound_idle();
			}
		}

		/* port (from OpenCE, MrBruh's "Harden map and network input"): a
		bsp that did not all read, or whose header is not one, is not
		loaded (its pointers are checked once relocated, below) */
		structure_bsp_header = reference->base_address;
		if (read_complete != TRUE ||
			structure_bsp_header->signature != CACHE_FILE_STRUCTURE_BSP_HEADER_SIGNATURE)
		{
			error(
				_error_silent,
				"a structure bsp is damaged: its %08x bytes at %08x %s",
				reference->file_size,
				reference->file_offset,
				read_complete != TRUE ? "could not be read" : "have a wrong header");
			halo_map_load_refused(cache_files_loaded_map, "this map file is damaged or not supported");

			return FALSE;
		}
	}
#ifdef HALO_LINUX
	halo_load_profile_add(_halo_load_bsp_read, started, reference->file_size);
	started = halo_load_profile_now();
#endif

#ifdef HALO_RELOCATABLE_TAG_CACHE
	/* (a Custom Edition map's structure BSP is linked to where it is read:
	custom_edition_cache.c) */
	if (!custom_edition_cache_tags_loaded())
	{
#ifdef HALO_LINUX
		/* port: a direct Halo 2 level's BSP (HALO_H2_DIRECT) was made linked
		where it is read: nothing to move (its links would be moved twice -
		on the Vita the real tag cache lies inside the Xbox window) */
		boolean cache_file_direct_open(void);
		boolean direct_level = cache_file_direct_open();
#else
		boolean direct_level = FALSE;
#endif

		if (!direct_level)
			halo_tag_relocate_structure_bsp(tag_cache_base_address, reference->base_address, reference->file_size);
		/* port: a tag block in the structure BSP whose count or pointer did
		not fit (a crafted map): refuse it */
		if (!direct_level && halo_tag_relocate_anomalies() != 0)
		{
			error(_error_silent, "cache: structure BSP %ld has a damaged or unsupported block; refusing it",
				(long)reference->structure_bsp.index);
			halo_map_load_refused(cache_files_loaded_map, "this map file is damaged or not supported");
			return FALSE;
		}
	}
	else
		custom_edition_cache_structure_bsp_moved(reference->base_address, reference->file_size, reference->file_offset);
#elif defined(HALO_LINUX)
	/* (port: a Custom Edition map's tags may be linked elsewhere than they
	are in every build: a Halo: CE Anniversary map's always are) */
	if (custom_edition_cache_tags_loaded())
		custom_edition_cache_structure_bsp_moved(reference->base_address, reference->file_size, reference->file_offset);
#endif
#ifdef HALO_LINUX
	halo_load_profile_add(_halo_load_bsp_relocate, started, 0);
	started = halo_load_profile_now();
#endif
	/* port (from OpenCE, MrBruh's "Harden map and network input"): a bsp
	whose header's pointers leave what was read (where they are now,
	relocated) is not loaded */
	if (!cache_file_region_contains(
			reference->base_address,
			reference->file_size,
			structure_bsp_header->base_address,
			1,
			1) ||
		!cache_file_region_contains(
			reference->base_address,
			reference->file_size,
			structure_bsp_header->vertex_buffers,
			structure_bsp_header->vertex_buffer_count,
			CACHE_FILE_BUFFER_SIZE) ||
		!cache_file_region_contains(
			reference->base_address,
			reference->file_size,
			structure_bsp_header->index_buffers,
			structure_bsp_header->index_buffer_count,
			CACHE_FILE_BUFFER_SIZE))
	{
		error(
			_error_silent,
			"a structure bsp is damaged: its %08x bytes at %08x have a wrong header",
			reference->file_size,
			reference->file_offset);
		halo_map_load_refused(cache_files_loaded_map, "this map file is damaged or not supported");

		return FALSE;
	}
	cache_file_globals.structure_bsp_header = structure_bsp_header;
	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		0xE0,
		cache_file_globals.structure_bsp_header->signature==CACHE_FILE_STRUCTURE_BSP_HEADER_SIGNATURE);
#ifdef HALO_LINUX
	/* port: refuse an Xbox structure BSP whose header is damaged before its
	buffers are registered or its tag instance is set (a Custom Edition BSP
	is checked by custom_edition_cache.c) */
	if (!custom_edition_cache_tags_loaded())
	{
		struct cache_file_structure_bsp_header const *bsp = cache_file_globals.structure_bsp_header;
		unsigned long base = (unsigned long)tag_cache_base_address;
		unsigned long end = base + TAG_CACHE_SIZE;
		short absolute_index = (short)reference->structure_bsp.index;

		if (bsp->signature != CACHE_FILE_STRUCTURE_BSP_HEADER_SIGNATURE ||
			bsp->vertex_buffer_count < 0 || bsp->index_buffer_count < 0 ||
			absolute_index < 0 || absolute_index >= cache_file_globals.tag_header->tag_count ||
			(bsp->vertex_buffer_count > 0 && ((unsigned long)bsp->vertex_buffers < base ||
				(unsigned long)bsp->vertex_buffers >= end ||
				(unsigned long)bsp->vertex_buffer_count > (end - (unsigned long)bsp->vertex_buffers) / sizeof(D3DVertexBuffer))) ||
			(bsp->index_buffer_count > 0 && ((unsigned long)bsp->index_buffers < base ||
				(unsigned long)bsp->index_buffers >= end ||
				(unsigned long)bsp->index_buffer_count > (end - (unsigned long)bsp->index_buffers) / sizeof(D3DIndexBuffer))))
		{
			error(_error_silent, "cache: structure BSP %ld has a damaged or unsupported header; refusing it",
				(long)reference->structure_bsp.index);
			halo_map_load_refused(cache_files_loaded_map, "this map file is damaged or not supported");
			cache_file_globals.structure_bsp_header = NULL;
			return FALSE;
		}
	}
#endif
#ifdef HALO_LINUX
	/* port (from OpenCE, MrBruh's "Validate map tags before loading"): and
	checked against its schema, as the map's tags were, where it is now
	(relocated), before its buffers are registered
	(port/linux/game/tag_validate.c; a Custom Edition map's too) */
	/* (port) a Halo 2 level's world read from its map now, its collision BSP
	in the room after the BSP, checked with it (h2_world.h) */
	if (!custom_edition_cache_tags_loaded() &&
		!h2_world_structure_bsp_read(reference, (byte *)reference->base_address, (unsigned long)reference->file_size, world_room))
	{
		error(_error_silent, "cache: structure BSP %ld: its world could not be read from its Halo 2 map%s; refusing it",
			(long)reference->structure_bsp.index, h2_world_memory_short() ? " (out of memory)" : "");
		halo_map_load_refused(cache_files_loaded_map, h2_world_memory_short() ? "out of memory: restart the game" :
			"its Halo 2 map cannot be read");
		cache_file_globals.structure_bsp_header = NULL;
		return FALSE;
	}
	if (!tag_validate_structure_bsp(
		reference->structure_bsp.index,
		reference->base_address,
		reference->file_size + (long)world_room))
	{
		error(_error_silent, "cache: structure BSP %ld failed the tag check (above); refusing it",
			(long)reference->structure_bsp.index);
		halo_map_load_refused(cache_files_loaded_map, tag_validate_out_of_memory() ?
			"out of memory: restart the game" : "this map file is damaged or not supported");
		cache_file_globals.structure_bsp_header = NULL;
		return FALSE;
	}
#endif
	structure_bsp_header_register_vertex_buffers(cache_file_globals.structure_bsp_header);
#ifdef HALO_LINUX
	halo_load_profile_add(_halo_load_bsp_vertex_buffers, started, 0);
	/* a Halo Custom Edition structure BSP has no Xbox vertex buffers: its
	vertices are compressed and given buffers instead
	(port/linux/game/custom_edition_geometry.c) */
	if (custom_edition_cache_tags_loaded() &&
		!custom_edition_structure_bsp_load(cache_file_globals.structure_bsp_header->base_address))
	{
		cache_file_globals.structure_bsp_header = NULL;

		return FALSE;
	}
#endif
	tag_instance = cache_get_tag_instance(reference->structure_bsp.index);
	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		0xEA,
		!tag_instance->base_address);
	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		0xEB,
		tag_instance->group_tag==STRUCTURE_BSP_TAG);
	tag_instance->base_address = cache_file_globals.structure_bsp_header->base_address;

	return TRUE;
}

void scenario_structure_bsp_unload(
	struct scenario_structure_bsp_reference *reference)
{
	struct cache_file_tag_instance *tag_instance;

	structure_bsp_header_deregister_vertex_buffers(cache_file_globals.structure_bsp_header);
#ifdef HALO_LINUX
	/* the buffers a Halo Custom Edition structure BSP was given
	(port/linux/game/custom_edition_geometry.c) */
	if (custom_edition_cache_tags_loaded())
	{
		custom_edition_structure_bsp_unload();
	}
#endif
#ifdef HALO_LINUX
	/* port: the menus' live backdrop's bsp keeps its root: its pack's
	(port/linux/game/menu_backdrop.c) */
	{
		extern int menu_backdrop_structure_bsp_is(struct scenario_structure_bsp_reference const *reference);

		if (menu_backdrop_structure_bsp_is(reference))
		{
			cache_file_globals.structure_bsp_header = NULL;
			return;
		}
	}
#endif
	tag_instance = cache_get_tag_instance(reference->structure_bsp.index);
	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		256,
		tag_instance->base_address);
	match_assert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		257,
		tag_instance->group_tag==STRUCTURE_BSP_TAG);
	tag_instance->base_address = NULL;
	cache_file_globals.structure_bsp_header = NULL;

	return;
}

void *tag_get(
	long group_tag,
	long tag_index)
{
	char expected_group[16];
	char returned_group[16];

	struct cache_file_tag_instance *tag_instance;

#ifdef HALO_LINUX
	/* port: a map's tag reference is untrusted (tag_groups.h's release
	tag_get checks the same): an index past the tags, or a tag of another
	group, gets the empty data rather than memory past the tags */
	if (!cache_file_globals.tags_loaded || !global_tag_instances ||
		(short)tag_index < 0 || (short)tag_index >= cache_file_globals.tag_header->tag_count ||
		!global_tag_instances[(short)tag_index].base_address ||
		(global_tag_instances[(short)tag_index].group_tag != group_tag &&
		global_tag_instances[(short)tag_index].parent_group_tags[0] != group_tag &&
		global_tag_instances[(short)tag_index].parent_group_tags[1] != group_tag))
	{
		tag_index_error("tag", tag_index, cache_file_globals.tags_loaded ? cache_file_globals.tag_header->tag_count : 0);
		return tag_empty_data_sized(0x10000);
	}
#endif
	tag_instance = cache_get_tag_instance(tag_index);
	match_vassert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		298,
		tag_instance->group_tag == group_tag ||
		tag_instance->parent_group_tags[0] == group_tag ||
		tag_instance->parent_group_tags[1] == group_tag,
		csprintf(
			temporary,
			"expected tag group '%s' but got '%s' for %08x",
			tag_to_string(group_tag, expected_group),
			tag_to_string(tag_instance->group_tag, returned_group),
			tag_index)
	);
	match_vassert(
		"c:\\halo\\SOURCE\\cache\\cache_files.c",
		302,
		tag_instance->base_address,
		csprintf(temporary, "can't get() a tag with a base address!")
	);
	
	return tag_instance->base_address;
}

#ifdef HALO_LINUX
/* whether the index is a loaded tag of the group (or a group it inherits
from): the distributed netcode names tags another machine sent
(port/linux/game/network_damage.c), which tag_get would only assert on */
boolean tag_index_is_group(
	long tag_index,
	long group_tag)
{
	short absolute_index = (short)tag_index;
	struct cache_file_tag_instance *tag_instance;

	if (tag_index == NONE || !cache_file_globals.tags_loaded || !global_tag_instances ||
		absolute_index < 0 || absolute_index >= cache_file_globals.tag_header->tag_count)
	{
		return FALSE;
	}
	tag_instance = &global_tag_instances[absolute_index];
	return tag_instance->tag_index == tag_index && tag_instance->base_address &&
		(tag_instance->group_tag == group_tag || tag_instance->parent_group_tags[0] == group_tag ||
			tag_instance->parent_group_tags[1] == group_tag);
}

#endif
char *tag_get_name(
	long tag_index)
{
	return cache_get_tag_instance(tag_index)->name;
}

#ifdef HALO_LINUX
/* (port) the loaded map's tag data's bytes, at the tag cache's start (the
structure bsp loaded after them: Forge's probe, port/linux/game/forge.c) */
long cache_file_tag_data_size(
	void)
{
	return cache_file_globals.header.tag_data_size;
}

/* (port) the map loaded a Halo 2 level this machine made (h2_level.c) */
boolean cache_file_is_halo2_level(
	void)
{
	boolean h2_level_header_is_made(unsigned char const *header);

	return !custom_edition_cache_tags_loaded() &&
		h2_level_header_is_made((unsigned char const *)&cache_file_globals.header);
}

#endif
unsigned long tag_get_group_tag(
	long tag_index)
{
	return cache_get_tag_instance(tag_index)->group_tag;
}
