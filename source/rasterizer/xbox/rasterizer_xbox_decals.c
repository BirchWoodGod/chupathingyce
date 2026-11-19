/*
RASTERIZER_XBOX_DECALS.C

symbols in this file:
0014A5F0 01b0:
	_D3DDevice_SetRenderState (0000)
0014A7A0 0050:
	_D3DDevice_SetTextureStageState (0000)
0014A7F0 0120:
	_rasterizer_decal_vertices_purge_proc (0000)
0014A910 0090:
	_rasterizer_decal_vertices_locked_proc (0000)
0014A9A0 0040:
	__rasterizer_decals_update_function_pointers (0000)
0014A9E0 0220:
	_IDirect3DDevice8_SetRenderState@12 (0000)
0014AC00 0010:
	__rasterizer_decals_initialize_for_new_map (0000)
0014AC10 0040:
	__rasterizer_decals_dispose_from_old_map (0000)
0014AC50 0040:
	__rasterizer_decals_flush (0000)
0014AC90 0010:
	_rasterizer_decal_vertices_begin_update (0000)
0014ACA0 0010:
	_rasterizer_decal_vertices_end_update (0000)
0014ACB0 0070:
	__rasterizer_decal_vertices_new (0000)
0014AD20 0060:
	_IDirect3DDevice8_SetTextureStageState@16 (0000)
0014AD80 0030:
	_IDirect3DDevice8_DrawPrimitive@16 (0000)
0014ADB0 0070:
	__rasterizer_decal_vertices_delete (0000)
0014AE20 0010:
	_IDirect3DDevice8_SetStreamSource@16 (0000)
0014AE30 0070:
	__rasterizer_decals_end (0000)
0014AEA0 0020:
	_IDirect3DDevice8_SetVertexData4ub@24 (0000)
0014AEC0 0010:
	_D3DVertexBuffer_Unlock@4 (0000)
0014AED0 0010:
	_IDirect3DVertexBuffer8_Release@4 (0000)
0014AEE0 0010:
	_IDirect3DVertexBuffer8_Register@8 (0000)
0014AEF0 0020:
	_IDirect3DVertexBuffer8_Lock@20 (0000)
0014AF10 0010:
	_IDirect3DVertexBuffer8_Unlock@4 (0000)
0014AF20 0110:
	__rasterizer_decals_initialize (0000)
0014B030 00b0:
	__rasterizer_decals_dispose (0000)
0014B0E0 00d0:
	__rasterizer_decal_vertices_lock (0000)
0014B1B0 0010:
	__rasterizer_decal_vertices_unlock (0000)
0014B1C0 02d0:
	__rasterizer_decals_begin (0000)
0014B490 0350:
	__rasterizer_decals_draw (0000)
0028DD18 0058:
	_D3DPRIMITIVETOVERTEXCOUNT (0000)
0028DD70 0012:
	??_C@_0BC@JENGFNKJ@decal_index?$CB?$DNNONE?$AA@ (0000)
0028DD88 005d:
	??_C@_0FN@KMDPMKOA@?$CD?$CD?$CD?5ERROR?5decals?3?5deleting?5perma@ (0000)
0028DDE8 005a:
	??_C@_0FK@BJHCLOEJ@?$CD?$CD?$CD?5ERROR?5decals?3?5deleting?5locke@ (0000)
0028DE44 000f:
	??_C@_0P@MKLHCCBN@decal_index?$CB?$DN0?$AA@ (0000)
0028DE54 000c:
	??_C@_0M@LJKLFPHM@decal_index?$AA@ (0000)
0028DE60 0029:
	??_C@_0CJ@FLPDNPAK@lruv_has_locked_proc?$CIlocal_verte@ (0000)
0028DE8C 0038:
	??_C@_0DI@DFPBIFJA@c?3?2halo?2SOURCE?2rasterizer?2xbox?2r@ (0000)
0028DEC4 0013:
	??_C@_0BD@GMDLIMJM@local_vertex_cache?$AA@ (0000)
0028DED8 002a:
	??_C@_0CK@DKKOCKIP@cache_size?$CFsizeof?$CIstruct?5decal_v@ (0000)
0028DF04 0027:
	??_C@_0CH@FLDEKCGM@cache_size?$DOsizeof?$CIstruct?5decal_v@ (0000)
0028DF2C 0012:
	??_C@_0BC@NONEJICN@cache_index?$CB?$DNNONE?$AA@ (0000)
0028DF40 0013:
	??_C@_0BD@NBMEPDOH@decal?5vertex?5cache?$AA@ (0000)
0028DF54 001e:
	??_C@_0BO@OHOOIFNI@local_d3d_vertex_buffer?9?$DOData?$AA@ (0000)
0028DF74 000f:
	??_C@_0P@PKAEFIHO@decal?5vertices?$AA@ (0000)
0028DF84 0018:
	??_C@_0BI@PCGDDGMG@local_d3d_vertex_buffer?$AA@ (0000)
0028DF9C 0032:
	??_C@_0DC@BMDAFKAI@vertex_data_offset?$CFsizeof?$CIstruct@ (0000)
0028DFD0 0022:
	??_C@_0CC@GHCFEIDO@intensity?$DM?$DNPIXEL32_COMPONENT_MAS@ (0000)
0028DFF4 0031:
	??_C@_0DB@GLODBMEM@?$CD?$CD?$CD?5ERROR?5unsupported?5framebuffe@ (0000)
0030CEF4 0004:
	_last_decal_index_queried_by_lruv_cache (0000)
0045E8E8 0002:
	_local_layer (0000)
0045E8EC 0004:
	_rasterizer_decal_cached_bitmap_group_index (0000)
0045E8F0 0002:
	_rasterizer_decal_cached_bitmap_index (0000)
0045E8F4 0002:
	_local_framebuffer_blend_function (0000)
0045E8F8 0004:
	_local_d3d_vertex_buffer (0000)
0045E8FC 0004:
	_local_vertex_cache (0000)
0045E900 0001:
	_locked_decal_reported (0000)
0045E901 0001:
	_permanent_decal_reported (0000)
0045E902 0001:
	_local_filthy_decal_fog_hack_enabled (0000)
*/

/* ---------- headers */

#include "rasterizer/rasterizer_frame_statistics.h"
#include "cseries/cseries.h"
#include "cseries/errors.h"
#include "effects/decal_definitions.h"
#include "effects/decals.h"
#include "math/integer_math.h"
#include "memory/data.h"
#include "memory/lruv_cache.h"
#include "rasterizer/rasterizer.h"
/* The XDK's stock D3DINLINE (static __forceinline) definitions supply both the
 * inline expansions used below and the out-of-line wrapper bodies January
 * retains in this object. Do not redefine D3DINLINE, take a wrapper's address
 * or hand-write a wrapper body: any of those changes the emitted ABI. */
#include <xtl.h>
#include "rasterizer/xbox/rasterizer_xbox.h"
#include "saved games/game_state.h"

/* ---------- constants */

enum
{
	NUMBER_OF_DECAL_LAYERS = 5
};

enum
{
	_decal_layer_primary = 0,
	_decal_layer_secondary,
	_decal_layer_light,
	_decal_layer_alpha_tested,
	_decal_layer_water
};

enum
{
	_decal_locked_bit,
	_decal_permanent_bit
};

enum
{
	_shader_framebuffer_blend_function_alpha_blend = 0,
	_shader_framebuffer_blend_function_multiply,
	_shader_framebuffer_blend_function_double_multiply,
	_shader_framebuffer_blend_function_add,
	_shader_framebuffer_blend_function_reverse_subtract,
	_shader_framebuffer_blend_function_min,
	_shader_framebuffer_blend_function_max,
	_shader_framebuffer_blend_function_alpha_multiply_add,
	NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS
};

enum
{
	_rasterizer_drawing_mode_normal = 0
};

enum
{
	_rasterizer_statistics_mode_geometry = 2
};

enum
{
	PIXEL32_COMPONENT_MASK = 0xff
};

enum
{
	RASTERIZER_STENCIL_MODE_REJECT = 2,
	RASTERIZER_STENCIL_MODE_WRITE_ALPHA_TESTED_DECAL = 4
};

enum
{
	MAXIMUM_DECALS_PER_MAP = 2048,
	DECAL_VERTEX_CACHE_PAGE_SIZE_BITS = 6,
	DECAL_VERTEX_CACHE_PAGE_COUNT = 2560,
	DECAL_VERTEX_CACHE_SIZE = DECAL_VERTEX_CACHE_PAGE_COUNT << DECAL_VERTEX_CACHE_PAGE_SIZE_BITS
#ifdef HALO_LINUX
	/* (port) Halo 2's cache is 0x500 pages of 64 bytes, one quad to a page
	as here (0x43890, 0x180d80): full, it evicts old decals, so its 1024
	records seldom run out; a level gets it by the map (decals.c) */
	,H2_DECAL_VERTEX_CACHE_PAGE_COUNT = 0x500
#endif
};

/* ---------- macros */

#define DECAL_GET(index) ((struct decal_datum *)datum_get(global_decal_data, (index)))
static boolean decal_cull_none;     /* (fix/h2-decals) the pass's cull mode is NONE now (an instance's decal) */

/* ---------- structures */

struct rasterizer_decals_debug_options
{
	byte reserved0000[2];
	short statistics_mode;
	short drawing_mode;
	byte reserved0006[0xf];
	boolean draw_environment_decals;
	byte reserved0016[0x3e];
	long decal_zbias;
	byte reserved0058[9];
	boolean filthy_decal_fog_hack_enabled;
};

struct pixel_shader_definition
{
	unsigned long alpha_inputs[8];
	unsigned long final_combiner_inputs_abcd;
	unsigned long final_combiner_inputs_efg;
	unsigned long constant_0[8];
	unsigned long constant_1[8];
	unsigned long alpha_outputs[8];
	unsigned long rgb_inputs[8];
	unsigned long compare_mode;
	unsigned long final_combiner_constant_0;
	unsigned long final_combiner_constant_1;
	unsigned long rgb_outputs[8];
	unsigned long combiner_count;
	unsigned long texture_modes;
	unsigned long dot_mapping;
	unsigned long input_texture;
	unsigned long c0_mapping;
	unsigned long c1_mapping;
	unsigned long final_combiner_constants;
};

struct decal_vertex
{
	real_point3d position;
	unsigned long texcoord;
};

struct decal_datum
{
	short identifier;
	unsigned short flags;
	short cluster_index;
	short layer;
	real_point3d position;
	long creation_time;
	byte sequence_index;
	byte unused_was_frames_remaining;
	byte sprite_index;
	byte bitmap_index;
	real lifetime;
	real decay_time;
	pixel32 color;
	byte intensity;
	byte unused;
	short quad_count;
	long definition_index;
	long previous_decal_index;
	long next_decal_index;
};

typedef char verify_decal_datum_size[
	sizeof(struct decal_datum) == 0x38 ? 1 : -1];

/* Only the fields the rasterizer touches are recovered; the complete decal
   tag definition is not yet authenticated. */
struct decal_shader_definition
{
	word flags;
	byte reserved0002[2];
	short framebuffer_blend_function;
	byte reserved0006[0x16];
	struct tag_reference map;
};

struct decal_definition
{
	byte reserved0000[0xbc];
	struct decal_shader_definition shader;
};

typedef char verify_decal_definition_framebuffer_blend_function_offset[
	offsetof(
		struct decal_definition,
		shader.framebuffer_blend_function) == 0xc0 ? 1 : -1];
typedef char verify_decal_definition_map_index_offset[
	offsetof(
		struct decal_definition,
		shader.map.index) == 0xe4 ? 1 : -1];

#ifdef HALO_LINUX
/* (port) a converted Halo 2 level's lit decal (h2_level.c: its decal
shader's flags' top bit): drawn as Halo 2 draws its lit alpha-blended
decals, its texture times its colour (the light where it is, decals.c)
doubled - its state told apart from the plain alpha blend's */
#define DECAL_SHADER_H2_LIT_BIT 15
#define DECAL_BLEND_STATE(shader) ((shader)->framebuffer_blend_function | \
	(TEST_FLAG((shader)->flags, DECAL_SHADER_H2_LIT_BIT) ? 0x100 : 0))
#else
#define DECAL_BLEND_STATE(shader) ((shader)->framebuffer_blend_function)
#endif

/* ---------- prototypes */

static void rasterizer_decal_vertices_purge_proc(
	long decal_index);
static boolean rasterizer_decal_vertices_locked_proc(
	long decal_index);

/* ---------- globals */

extern struct data_array *global_decal_data;
extern D3DDevice *global_d3d_device;
static short local_layer = 0;
static long rasterizer_decal_cached_bitmap_group_index = 0;
static short rasterizer_decal_cached_bitmap_index = 0;
static short local_framebuffer_blend_function = 0;
static D3DVertexBuffer *local_d3d_vertex_buffer = NULL;
static struct lruv_cache *local_vertex_cache = NULL;
static boolean locked_decal_reported = FALSE;
static boolean permanent_decal_reported = FALSE;
static boolean local_filthy_decal_fog_hack_enabled = FALSE;
extern struct rasterizer_decals_debug_options rasterizer_debug_options;
extern struct rasterizer_window_begin_parameters global_window_parameters;
extern struct pixel_shader_definition pixel_shader;

long last_decal_index_queried_by_lruv_cache = NONE;
#ifdef HALO_LINUX
/* (the stress's report: decals the cache evicted for a new one's room) */
static boolean rasterizer_decals_evicting = FALSE;
long rasterizer_decals_evicted = 0;
#endif

/* ---------- public code */

void rasterizer_decal_vertices_end_update(
	void)
{
	return;
}

void *_rasterizer_decal_vertices_lock(
	long cache_index,
	long cache_size)
{
	byte *vertex_data = NULL;
	unsigned long vertex_data_offset;

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		217,
		cache_index!=NONE);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		218,
		local_vertex_cache);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		219,
		global_d3d_device);
	vertex_data_offset = (unsigned long)lruv_block_get_address(
		local_vertex_cache,
		cache_index);
	rasterizer_globals.current_lock_operation = _rasterizer_lock_decal_vertices;
	IDirect3DVertexBuffer8_Lock(
		local_d3d_vertex_buffer,
		vertex_data_offset,
		cache_size,
		&vertex_data,
		D3DLOCK_READONLY);
	rasterizer_globals.current_lock_operation = _rasterizer_lock_none;

	return vertex_data;
}

void _rasterizer_decal_vertices_unlock(
	void)
{
	IDirect3DVertexBuffer8_Unlock(local_d3d_vertex_buffer);

	return;
}

void _rasterizer_decals_initialize_for_new_map(
	void)
{
	return;
}

void _rasterizer_decals_dispose_from_old_map(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		131,
		local_vertex_cache);
	decals_unlock(TRUE);
	lruv_flush(local_vertex_cache);

	return;
}

void rasterizer_decal_vertices_begin_update(
	void)
{
	lruv_idle(local_vertex_cache);

	return;
}

void _rasterizer_decals_update_function_pointers(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		116,
		local_vertex_cache);
	lruv_update_function_pointers(
		local_vertex_cache,
		rasterizer_decal_vertices_purge_proc,
		rasterizer_decal_vertices_locked_proc);

	return;
}

void _rasterizer_decals_initialize(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		89,
		global_d3d_device);
	local_d3d_vertex_buffer = match_malloc(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		91,
		sizeof(D3DVertexBuffer));
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		92,
		local_d3d_vertex_buffer);
	local_d3d_vertex_buffer->Common = 1;
	local_d3d_vertex_buffer->Data = (unsigned long)game_state_gpu_malloc(
		"decal vertices",
		NULL,
		DECAL_VERTEX_CACHE_SIZE);
	local_d3d_vertex_buffer->Lock = 0;
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		96,
		local_d3d_vertex_buffer->Data);
	IDirect3DVertexBuffer8_Register(
		local_d3d_vertex_buffer,
		NULL);
	local_vertex_cache = game_state_lruv_cache_new(
		"decal vertex cache",
		DECAL_VERTEX_CACHE_PAGE_COUNT,
		DECAL_VERTEX_CACHE_PAGE_SIZE_BITS,
		MAXIMUM_DECALS_PER_MAP,
		rasterizer_decal_vertices_purge_proc,
		rasterizer_decal_vertices_locked_proc);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		106,
		local_vertex_cache);

	return;
}

void _rasterizer_decals_dispose(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		0x99,
		local_vertex_cache);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		0x9A,
		local_d3d_vertex_buffer);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		0x9B,
		global_d3d_device);
	if (local_d3d_vertex_buffer)
	{
		IDirect3DVertexBuffer8_Release(local_d3d_vertex_buffer);
		local_d3d_vertex_buffer = NULL;
	}
	lruv_delete(local_vertex_cache);

	return;
}

long _rasterizer_decal_vertices_new(
	long cache_size)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		204,
		cache_size>sizeof(struct decal_vertex));
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		205,
		cache_size%sizeof(struct decal_vertex)==0);

#ifdef HALO_LINUX
	/* (port) HALO_DECAL_CACHE_WINDOW=n (64, the default; 0 off): a new
	decal's vertices take the least recently drawn room among the n decals
	after the last one made (lruv_set_search_window), not among all 2048
	the cache can hold: the cache's search walked every decal in it for
	each new one, a tenth of the tick in a battle on x86 (a Custom Edition
	AI war: 4-7 new decals a tick, the cache full). The decals evicted are
	then not the oldest drawn of all, but old ones nearby in the cache:
	what is on screen is drawn every frame and stays. Only the picture can
	differ; decals are this machine's alone. */
	{
		extern volatile unsigned long halo_settings_generation;
		static unsigned long settings_seen;
		static struct lruv_cache *windowed_cache;
		static long window = -1;

		if (window < 0 || settings_seen != halo_settings_generation || windowed_cache != local_vertex_cache)
		{
			const char *setting = getenv("HALO_DECAL_CACHE_WINDOW");

			settings_seen = halo_settings_generation;
			window = setting ? atol(setting) : 64;
			if (window < 0)
				window = 0;
			if (windowed_cache && windowed_cache != local_vertex_cache)
				lruv_set_search_window(windowed_cache, 0);
			windowed_cache = local_vertex_cache;
			lruv_set_search_window(local_vertex_cache, window);
		}
	}
	{
		long cache_index;

		rasterizer_decals_evicting = TRUE;
		cache_index = lruv_block_new(local_vertex_cache, cache_size);
		rasterizer_decals_evicting = FALSE;
		return cache_index;
	}
#else
	return lruv_block_new(local_vertex_cache, cache_size);
#endif
}

void _rasterizer_decal_vertices_delete(
	long cache_index)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		0x106,
		cache_index!=NONE);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		0x107,
		local_vertex_cache);
	lruv_block_delete(local_vertex_cache, cache_index);

	return;
}

#ifdef HALO_LINUX
/* (port) the map's rules choose the cache's size: Halo 2's on its levels, the
whole buffer on Halo CE's. Called with the cache empty (flushed with the old
map), so no block lies past the end. */
void rasterizer_decals_set_cache_size(
	boolean halo2)
{
	void game_state_lruv_cache_resized(struct lruv_cache *cache, long page_count);
	long page_count = halo2 ? H2_DECAL_VERTEX_CACHE_PAGE_COUNT : DECAL_VERTEX_CACHE_PAGE_COUNT;

	lruv_resize(local_vertex_cache, page_count);
	game_state_lruv_cache_resized(local_vertex_cache, page_count);
}

/* (port, debug: HALO_STRESS_DECALS_ANY) a vertex block's index and identifier
are its decal's (decal_insert): the blocks, and how many have no decal. The
decals with no block are the records less the blocks that have one. */
void rasterizer_decals_stress_check(
	long *block_count,
	long *unmatched_count,
	long *page_count,
	long *cache_page_count)
{
	struct data_iterator iterator;
	struct lruv_cache_block *block;
	long matched = 0;

	*block_count = 0;
	*unmatched_count = 0;
	*page_count = 0;
	*cache_page_count = local_vertex_cache->page_count;
	data_iterator_new(&iterator, local_vertex_cache->blocks);
	while ((block = data_iterator_next(&iterator)) != NULL)
	{
		*block_count += 1;
		*page_count += block->page_count;
		if (datum_try_and_get(global_decal_data, iterator.datum_index))
			matched++;
		else
			*unmatched_count += 1;
	}
	*unmatched_count += global_decal_data->actual_count - matched;
}
#endif

void _rasterizer_decals_begin(
	short layer)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		283,
		global_d3d_device);

	{
		short decal_layer_profiles[NUMBER_OF_DECAL_LAYERS] =
		{
			_rasterizer_profile_environment_decals_primary,
			_rasterizer_profile_environment_decals_secondary,
			_rasterizer_profile_environment_decals_light,
			_rasterizer_profile_environment_decals_alpha_tested,
			_rasterizer_profile_environment_decals_water
		};

		if (layer >= 0 && layer < NUMBER_OF_DECAL_LAYERS)
			rasterizer_profile_begin(decal_layer_profiles[layer]);
	}

	local_layer = layer;
	if (rasterizer_debug_options.drawing_mode != _rasterizer_drawing_mode_normal)
		return;
	if (!rasterizer_debug_options.draw_environment_decals)
		return;

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		307,
		layer>=0 && layer<NUMBER_OF_DECAL_LAYERS);
	local_framebuffer_blend_function = NONE;
	rasterizer_decal_cached_bitmap_index = NONE;
	rasterizer_decal_cached_bitmap_group_index = NONE;
	local_filthy_decal_fog_hack_enabled = FALSE;
	rasterizer_set_texture(0, 0, 1, NONE, 0);
	IDirect3DDevice8_SetTextureStageState(
		global_d3d_device,
		0,
		D3DTSS_ADDRESSU,
		D3DTADDRESS_CLAMP);
	IDirect3DDevice8_SetTextureStageState(
		global_d3d_device,
		0,
		D3DTSS_ADDRESSV,
		D3DTADDRESS_CLAMP);
	IDirect3DDevice8_SetTextureStageState(
		global_d3d_device,
		0,
		D3DTSS_MAGFILTER,
		D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(
		global_d3d_device,
		0,
		D3DTSS_MINFILTER,
		D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(
		global_d3d_device,
		0,
		D3DTSS_MIPFILTER,
		D3DTEXF_LINEAR);
	IDirect3DDevice8_SetRenderState(
		global_d3d_device,
		D3DRS_CULLMODE,
		decal_zalways_diagnostic() >= 2 ? D3DCULL_NONE : D3DCULL_CCW);
	decal_cull_none = decal_zalways_diagnostic() >= 2;
	IDirect3DDevice8_SetRenderState(
		global_d3d_device,
		D3DRS_ALPHABLENDENABLE,
		TRUE);
	IDirect3DDevice8_SetRenderState(
		global_d3d_device,
		D3DRS_ZENABLE,
		TRUE);
	IDirect3DDevice8_SetRenderState(
		global_d3d_device,
		D3DRS_ZWRITEENABLE,
		FALSE);
	IDirect3DDevice8_SetRenderState(
		global_d3d_device,
		D3DRS_ZFUNC,
		(decal_zalways_diagnostic() == 1 || decal_zalways_diagnostic() == 2) ? D3DCMP_ALWAYS : D3DCMP_LESSEQUAL);
	IDirect3DDevice8_SetRenderState(
		global_d3d_device,
		D3DRS_ZBIAS,
		rasterizer_debug_options.decal_zbias);
	if (layer == _decal_layer_alpha_tested)
	{
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ALPHATESTENABLE,
			TRUE);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ALPHAREF,
			0x7f);
		rasterizer_set_stencil_mode(RASTERIZER_STENCIL_MODE_WRITE_ALPHA_TESTED_DECAL);
	}
	else
	{
		if (rasterizer_debug_options.filthy_decal_fog_hack_enabled &&
			global_window_parameters.fog.atmospheric_maximum_density == 1.0f)
			local_filthy_decal_fog_hack_enabled = TRUE;
		if (local_filthy_decal_fog_hack_enabled)
		{
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ALPHATESTENABLE,
				TRUE);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ALPHAREF,
				0);
		}
		else
		{
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ALPHATESTENABLE,
				FALSE);
		}
	}
	rasterizer_set_vertex_shader_permutation(1, 10, 0);
	csmemset(&pixel_shader, 0, sizeof(pixel_shader));
	pixel_shader.texture_modes = 1;
	pixel_shader.rgb_outputs[0] = 0xc00;
	pixel_shader.alpha_outputs[1] = 0xc00;
	pixel_shader.rgb_outputs[1] = 0xc00;
	if (local_filthy_decal_fog_hack_enabled)
	{
		pixel_shader.combiner_count = 3;
		pixel_shader.constant_0[0] = 0x1000000;
		pixel_shader.alpha_inputs[2] = 0x1c151115;
		pixel_shader.alpha_outputs[2] = 0xc00;
	}
	else
	{
		pixel_shader.combiner_count = 2;
	}
	pixel_shader.final_combiner_inputs_abcd = 0xc;
	pixel_shader.final_combiner_inputs_efg = 0x1c00;
	IDirect3DDevice8_SetStreamSource(
		global_d3d_device,
		0,
		local_d3d_vertex_buffer,
		sizeof(struct decal_vertex));

	return;
}

#ifdef HALO_LINUX
/* (port) decals drawn in batches: consecutive decals with the same blend
function, bitmap, colour and intensity go into one draw, their quads
gathered in order into a scratch stream (each was its own draw with its own
vertex-constant colour: ~800 draws a frame in a long fight, ~20 us each on
the Vita's CPU). Same primitives in the same order, so the same image. */
enum { DECAL_BATCH_VERTICES = 8192 };
static D3DVertexBuffer *decal_batch_buffer;
static struct decal_vertex *decal_batch_vertices;
static long decal_batch_quads;
static boolean decal_batch_open;
static long decal_batch_key[4];

/* (port) and each vertex's colour - the value the decal's own draw gave
input register 9 (SetVertexData4ub: red, green, blue, 255 - intensity, each
/ 255) - in a stream of its own, which the batch's draw takes register 9
from (halo_d3d_stream_attribute): decals that differ only in colour or fade
(a fading decal's intensity is its own: 790 decals went out as 25 draws,
fading as 180) are then one draw - the same quads in the same order, each
vertex shaded from the same register values. A batch then shares the blend
function, bitmap group and bitmap only. HALO_DECAL_COLOR_STREAM=0: a
colour per draw, as before */
enum { DECAL_COLOR_STREAM = 15 };
static D3DVertexBuffer *decal_color_buffer;
static float (*decal_batch_colors)[4];
static float decal_batch_last_color[4];
static long decal_batch_material[3];
/* the batch's quads so far all have one colour (then drawn with it as the
register's value, without the colour stream, which is filled only once a
quad of another colour joins) */
static boolean decal_batch_one_color;
static float decal_batch_first_color[4];
void halo_d3d_stream_attribute(long reg, long stream);

static int decal_color_stream_enabled(void)
{
	static int enabled = -1;

	if (enabled < 0)
	{
		const char *setting = getenv("HALO_DECAL_COLOR_STREAM");

		enabled = !setting || atoi(setting) != 0;
	}
	return enabled && decal_batch_colors;
}

void *halo_d3d_resource_pointer(const void *resource);
void platform_log(const char *format, ...);
void *halo_d3d_contiguous_alloc(unsigned long size);

/* (debug) HALO_DECAL_STATS=1: decals and their draws per frame, logged
every 300 frames */
static unsigned long decal_stats_decals, decal_stats_draws, decal_stats_frames;
/* (decal_stack_cap) */
static unsigned long decal_stack_dropped;
extern char *getenv(const char *name);
extern int atoi(const char *text);
extern void qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *));
extern double atof(const char *text);
extern double floor(double value);

/* (perf/vita-gpu-effects) HALO_RENDER_PROFILE=1: the decal passes' split,
every 300 frames - each cluster's sort, the decals' loop (state, vertices
gathered), the batches' draws - and the cluster lists walked */
unsigned long long vita_host_time_us(void);
static int decal_split_enabled = -1;
static unsigned long long decal_split_us[3];
static unsigned long decal_split_calls, decal_split_frames;
#define DECAL_SPLIT_NOW() (decal_split_enabled > 0 ? vita_host_time_us() : 0)

/* (the sort memo's, decal_sort_cluster; the view cull's, decal_in_view) */
static unsigned long decal_sort_memo_hits, decal_sort_memo_misses, decal_view_culled;

void halo_decal_stats_frame(void)
{
	static int enabled = -1;

	if (decal_split_enabled < 0)
	{
		const char *setting = getenv("HALO_RENDER_PROFILE");

		decal_split_enabled = setting && atoi(setting) && vita_host_time_us;
	}
	if (decal_split_enabled > 0 && ++decal_split_frames % 300 == 0)
	{
		platform_log("decals-split (ms/frame): sort %.3f decals %.3f draws %.3f; %.1f cluster lists a frame",
			decal_split_us[0] / 300000.0, decal_split_us[1] / 300000.0, decal_split_us[2] / 300000.0, decal_split_calls / 300.0);
		memset(decal_split_us, 0, sizeof(decal_split_us));
		decal_split_calls = 0;
	}
	if (enabled < 0)
	{
		const char *setting = getenv("HALO_DECAL_STATS");
		enabled = setting && atoi(setting);
	}
	if (enabled && ++decal_stats_frames % 300 == 0)
	{
		platform_log("decals: %.1f decals and %.1f draws a frame; %.1f left out by the stack cap; cluster orders %.1f kept, %.1f sorted; %.1f out of view passed over",
			decal_stats_decals / 300.0, decal_stats_draws / 300.0, decal_stack_dropped / 300.0,
			decal_sort_memo_hits / 300.0, decal_sort_memo_misses / 300.0, decal_view_culled / 300.0);
		decal_sort_memo_hits = decal_sort_memo_misses = 0;
		decal_view_culled = 0;
		decal_stats_decals = decal_stats_draws = 0;
		decal_stack_dropped = 0;
	}
}

/* (port, debug) a decal's fade rounded to HALO_DECAL_LEVELS steps, to
let more neighbours share a draw; off by default: it changed the game's
fades and gained nothing once the decals are drawn sorted */
static unsigned long decal_intensity_rounded(unsigned long intensity)
{
	static long levels = -1;
	unsigned long step, rounded;

	if (levels < 0)
	{
		const char *setting = getenv("HALO_DECAL_LEVELS");
		levels = setting ? atoi(setting) : 0;
	}
	if (levels <= 1 || levels >= 256)
		return intensity;
	step = 256 / (unsigned long)levels;
	rounded = (intensity + step / 2) / step * step;
	return rounded > 255 ? 255 : rounded;
}

/* (port) a cluster's decals drawn grouped by what a batch must share -
blend function, bitmap, colour, intensity - and otherwise in their list
order: a decal type picks among several bitmaps at random, so neighbours
alternated bitmaps and 780 decals went out as 467 draws. Only the order of
overlapping decals of different kinds can change. HALO_DECAL_SORT=0 keeps
the list order; more than DECAL_SORT_MAXIMUM decals are drawn unsorted */
enum { DECAL_SORT_MAXIMUM = 2048 };
struct decal_sort_entry
{
	long key[4];
	long order;
	long decal_index;
	/* (the decal and its definition, looked up once for both passes) */
	struct decal_datum *decal;
	struct decal_definition *definition;
};
static struct decal_sort_entry decal_sorted[DECAL_SORT_MAXIMUM];
static struct decal_sort_entry decal_sort_scratch[DECAL_SORT_MAXIMUM];
static long decal_sorted_count, decal_sorted_cursor;

/* the batch order: by key, then by list order (every entry's own, so the
order is one whatever sorts it) */
static int decal_sort_before(const struct decal_sort_entry *left, const struct decal_sort_entry *right)
{
	int index;

	for (index = 0; index < 4; index++)
		if (left->key[index] != right->key[index])
			return left->key[index] < right->key[index];
	return left->order < right->order;
}

/* (insertion sort in runs of 16, then bottom-up merges: the comparison
inline, where qsort called it through a pointer - hundreds of decals a
frame in a long fight) */
static void decal_sort_entries(struct decal_sort_entry *entries, long count)
{
	enum { RUN = 16 };
	struct decal_sort_entry *from = entries, *to = decal_sort_scratch;
	long start, width;

	for (start = 0; start < count; start += RUN)
	{
		long end = start + RUN < count ? start + RUN : count, i;

		for (i = start + 1; i < end; i++)
		{
			struct decal_sort_entry value = entries[i];
			long place = i;

			while (place > start && decal_sort_before(&value, &entries[place - 1]))
			{
				entries[place] = entries[place - 1];
				place--;
			}
			entries[place] = value;
		}
	}
	for (width = RUN; width < count; width *= 2)
	{
		struct decal_sort_entry *swap;

		for (start = 0; start < count; start += 2 * width)
		{
			long middle = start + width < count ? start + width : count;
			long end = start + 2 * width < count ? start + 2 * width : count;
			long left = start, right = middle, out = start;

			while (left < middle && right < end)
				to[out++] = decal_sort_before(&from[right], &from[left]) ? from[right++] : from[left++];
			while (left < middle)
				to[out++] = from[left++];
			while (right < end)
				to[out++] = from[right++];
		}
		swap = from;
		from = to;
		to = swap;
	}
	if (from != entries)
		memcpy(entries, from, count * sizeof(entries[0]));
}

static unsigned long decal_intensity_rounded(unsigned long intensity);

/* (port, opt-in) HALO_DECAL_STACK_CAP=n: at most n decals of a cluster's
layer drawn in one spot (a cell of HALO_DECAL_STACK_CELL world units,
default 0.15, around their centres), the newest; the older ones under them
are left out. Where a fight piles hundreds of scorch marks and holes on one
wall (a10's knot, the player pinned by plasma: ~800 quads, 2.4 screens of
blended pixels) the GPU blends each of them; the oldest are mostly covered.
Not the same image (an old mark that showed through goes): off by default.
HALO_DECAL_STACK_CAP=0 off */
static long decal_stack_cap_value = -1;
static real decal_stack_cell = 0.15f;
static long decal_stack_order[DECAL_SORT_MAXIMUM];
static struct { unsigned long key; long count; } decal_stack_cells[2 * DECAL_SORT_MAXIMUM];

static int decal_stack_newer_first(const void *left, const void *right)
{
	long a = decal_sorted[*(const long *)left].decal->creation_time;
	long b = decal_sorted[*(const long *)right].decal->creation_time;

	if (a != b)
		return a > b ? -1 : 1;
	return *(const long *)left - *(const long *)right;
}

static long decal_stack_cap(long count)
{
	long index, kept = 0, table_size;

	if (decal_stack_cap_value < 0)
	{
		const char *setting = getenv("HALO_DECAL_STACK_CAP");
		const char *cell = getenv("HALO_DECAL_STACK_CELL");

		decal_stack_cap_value = setting ? atoi(setting) : 0;
		if (cell && atof(cell) > 0.0)
			decal_stack_cell = (real)atof(cell);
	}
	if (decal_stack_cap_value <= 0 || count <= decal_stack_cap_value)
		return count;
	table_size = 2 * count;
	memset(decal_stack_cells, 0, table_size * sizeof(decal_stack_cells[0]));
	for (index = 0; index < count; index++)
		decal_stack_order[index] = index;
	qsort(decal_stack_order, count, sizeof(decal_stack_order[0]), decal_stack_newer_first);
	for (index = 0; index < count; index++)
	{
		struct decal_sort_entry *entry = &decal_sorted[decal_stack_order[index]];
		real_point3d const *position = &entry->decal->position;
		unsigned long key = ((unsigned long)(long)floor(position->x / decal_stack_cell) * 73856093UL) ^
			((unsigned long)(long)floor(position->y / decal_stack_cell) * 19349663UL) ^
			((unsigned long)(long)floor(position->z / decal_stack_cell) * 83492791UL);
		long slot;

		key = (key ^ (key >> 13)) | 1;
		for (slot = (long)(key % (unsigned long)table_size);
			decal_stack_cells[slot].key && decal_stack_cells[slot].key != key;
			slot = (slot + 1) % table_size)
		{
		}
		decal_stack_cells[slot].key = key;
		if (decal_stack_cells[slot].count++ >= decal_stack_cap_value)
			entry->decal_index = NONE;
	}
	for (index = 0; index < count; index++)
	{
		if (decal_sorted[index].decal_index == NONE)
		{
			decal_stack_dropped++;
			continue;
		}
		decal_sorted[kept] = decal_sorted[index];
		decal_sorted[kept].order = kept;
		kept++;
	}
	return kept;
}

/* (fix/h2-decals, diagnostic) HALO_H2_DECAL_ZALWAYS=1: decals drawn with no
depth test; HALO_H2_DECAL_DRAWLOG=1: each decal drawn logged now and then */
static int decal_zalways_diagnostic(void)
{
	static int setting = -1;

	if (setting < 0)
		setting = getenv("HALO_H2_DECAL_ZALWAYS") ? atoi(getenv("HALO_H2_DECAL_ZALWAYS")) : 0;
	return setting;
}

static int decal_drawlog_diagnostic(void)
{
	static int setting = -1;

	if (setting < 0)
		setting = getenv("HALO_H2_DECAL_DRAWLOG") ? atoi(getenv("HALO_H2_DECAL_DRAWLOG")) : 0;
	return setting;
}

/* (perf/zan-render) a cluster's batch order remembered by its layer and
cluster: the order is the sort's of the entries' keys alone (decal_sort_before:
key, then list place), so the same keys in the same list order sort the same
- then the order kept is taken again instead of sorting (Zanzibar's gate view:
~75 cluster lists a frame, most the same as the frame before). The keys are
compared in full. HALO_DECAL_SORT_MEMO=0: sorted every time, as before */
enum { DECAL_SORT_MEMO_SLOTS = 512, DECAL_SORT_MEMO_PROBES = 8, DECAL_SORT_MEMO_POOL = 2048 };
struct decal_sort_memo
{
	long tag;       /* layer << 16 | cluster, + 1; 0 a free slot */
	long count, capacity;
	long *keys;     /* count x 4 */
	short *order;   /* the sorted entries' list places */
};
static struct decal_sort_memo decal_sort_memos[DECAL_SORT_MEMO_SLOTS];
/* (the memos' room: a fixed pool, given out as slots need it and taken back
whole when it runs out - no allocation while drawing: Halo CE's b30 fight
follows the C heap's layout, and a realloc here moved its particle systems) */
static long decal_sort_memo_pool_keys[DECAL_SORT_MEMO_POOL * 4];
static short decal_sort_memo_pool_order[DECAL_SORT_MEMO_POOL];
static long decal_sort_memo_pool_used;

static int decal_sort_memo_enabled(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen = ~0UL;
	static int enabled = 1;

	if (settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_DECAL_SORT_MEMO");

		settings_seen = halo_settings_generation;
		enabled = !setting || !*setting || atoi(setting) != 0;
	}
	return enabled;
}

static struct decal_sort_memo *decal_sort_memo_slot(short cluster_index)
{
	long tag = (((long)local_layer << 16) | (cluster_index & 0xFFFF)) + 1;
	unsigned long slot = ((unsigned long)tag * 2654435761UL >> 7) % DECAL_SORT_MEMO_SLOTS;
	long probe;

	for (probe = 0; probe < DECAL_SORT_MEMO_PROBES; probe++, slot = (slot + 1) % DECAL_SORT_MEMO_SLOTS)
	{
		if (decal_sort_memos[slot].tag == tag)
			return &decal_sort_memos[slot];
		if (!decal_sort_memos[slot].tag)
		{
			decal_sort_memos[slot].tag = tag;
			decal_sort_memos[slot].count = 0;
			return &decal_sort_memos[slot];
		}
	}
	return NULL;
}

/* the entries put in the order remembered for them: FALSE when their keys
are not the ones it was for */
static boolean decal_sort_memo_apply(struct decal_sort_memo const *memo, struct decal_sort_entry *entries, long count)
{
	long index;

	if (!memo || memo->count != count)
		return FALSE;
	for (index = 0; index < count; index++)
	{
		long const *key = &memo->keys[4 * index];

		if (key[0] != entries[index].key[0] || key[1] != entries[index].key[1] ||
			key[2] != entries[index].key[2] || key[3] != entries[index].key[3])
		{
			return FALSE;
		}
	}
	for (index = 0; index < count; index++)
		decal_sort_scratch[index] = entries[memo->order[index]];
	memcpy(entries, decal_sort_scratch, count * sizeof(entries[0]));
	return TRUE;
}

/* (before the sort) the keys; (after) the order */
static boolean decal_sort_memo_keys(struct decal_sort_memo *memo, struct decal_sort_entry const *entries, long count)
{
	long index;

	if (!memo)
		return FALSE;
	if (count > memo->capacity)
	{
		long room = (count + 15) & ~15L;

		if (room > DECAL_SORT_MEMO_POOL)
		{
			memo->count = 0;
			return FALSE;
		}
		if (decal_sort_memo_pool_used + room > DECAL_SORT_MEMO_POOL)
		{
			/* (the pool spent: every memo let go, this one first again) */
			long tag = memo->tag;

			memset(decal_sort_memos, 0, sizeof(decal_sort_memos));
			decal_sort_memo_pool_used = 0;
			memo->tag = tag;
		}
		memo->keys = &decal_sort_memo_pool_keys[4 * decal_sort_memo_pool_used];
		memo->order = &decal_sort_memo_pool_order[decal_sort_memo_pool_used];
		memo->capacity = room;
		decal_sort_memo_pool_used += room;
	}
	for (index = 0; index < count; index++)
	{
		memo->keys[4 * index] = entries[index].key[0];
		memo->keys[4 * index + 1] = entries[index].key[1];
		memo->keys[4 * index + 2] = entries[index].key[2];
		memo->keys[4 * index + 3] = entries[index].key[3];
	}
	memo->count = 0;
	return TRUE;
}

static void decal_sort_memo_order(struct decal_sort_memo *memo, struct decal_sort_entry const *entries, long count)
{
	long index;

	for (index = 0; index < count; index++)
		memo->order[index] = (short)entries[index].order;
	memo->count = count;
}

#ifdef HALO_LINUX
static boolean decal_in_view(long decal_index, struct decal_datum const *decal, boolean lock_held);
#endif

/* (the cluster's decals in view, sorted; 0 unsorted - the list walked as it
is -, -1 none in view) */
static long decal_sort_cluster(long decal_index, short cluster_index, boolean lock_held)
{
	static int enabled = -1;
	long count = 0, culled = 0;

	if (enabled < 0)
	{
		const char *setting = getenv("HALO_DECAL_SORT");
		enabled = !setting || atoi(setting);
	}
	if (!enabled)
		return 0;
	while (decal_index != NONE)
	{
		struct decal_datum *decal = DECAL_GET(decal_index);
		struct decal_definition *definition = decal_definition_get(decal->definition_index);
		struct decal_sort_entry *entry;
		pixel32 color = decal->color;

		if (count == DECAL_SORT_MAXIMUM)
			return 0;
#ifdef HALO_LINUX
		if (!decal_in_view(decal_index, decal, lock_held))
		{
			decal_index = decal->next_decal_index;
			culled++;
			continue;
		}
#endif
		entry = &decal_sorted[count];
		entry->key[0] = DECAL_BLEND_STATE(&definition->shader);
		entry->key[1] = definition->shader.map.index;
		entry->key[2] = ((long)(char)decal->bitmap_index << 8) ^ (long)(color & 0x00ffffff) * 512;
		entry->key[3] = (long)decal_intensity_rounded((decal->intensity * (color >> 24) + 127) >> 8);
		entry->order = count;
		entry->decal_index = decal_index;
		entry->decal = decal;
		entry->definition = definition;
		count++;
		decal_index = decal->next_decal_index;
	}
	if (!count && culled)
		return -1;
	if (count > 1)
		count = decal_stack_cap(count);
	if (count > 1)
	{
		/* (not with the stack cap: it leaves entries out) */
		struct decal_sort_memo *memo = decal_sort_memo_enabled() && decal_stack_cap_value <= 0 ?
			decal_sort_memo_slot(cluster_index) : NULL;

		if (decal_sort_memo_apply(memo, decal_sorted, count))
			decal_sort_memo_hits++;
		else
		{
			boolean keep = decal_sort_memo_keys(memo, decal_sorted, count);

			decal_sort_entries(decal_sorted, count);
			if (keep)
				decal_sort_memo_order(memo, decal_sorted, count);
			if (memo)
				decal_sort_memo_misses++;
		}
	}
	return count;
}

static void decal_batch_flush(void)
{
	unsigned long long split_at = decal_batch_quads > 0 ? DECAL_SPLIT_NOW() : 0;

	if (decal_batch_quads > 0)
	{
		decal_stats_draws++;
		IDirect3DDevice8_SetStreamSource(global_d3d_device, 0, decal_batch_buffer, sizeof(struct decal_vertex));
		if (decal_color_stream_enabled() && decal_batch_one_color)
		{
			IDirect3DDevice8_SetVertexData4f(global_d3d_device, 9, decal_batch_first_color[0], decal_batch_first_color[1],
				decal_batch_first_color[2], decal_batch_first_color[3]);
			IDirect3DDevice8_DrawPrimitive(global_d3d_device, D3DPT_QUADLIST, 0, decal_batch_quads);
		}
		else if (decal_color_stream_enabled())
		{
			IDirect3DDevice8_SetStreamSource(global_d3d_device, DECAL_COLOR_STREAM, decal_color_buffer, sizeof(decal_batch_colors[0]));
			halo_d3d_stream_attribute(9, DECAL_COLOR_STREAM);
			IDirect3DDevice8_DrawPrimitive(global_d3d_device, D3DPT_QUADLIST, 0, decal_batch_quads);
			halo_d3d_stream_attribute(-1, 0);
			/* (register 9 left as the last decal's draw left it) */
			IDirect3DDevice8_SetVertexData4f(global_d3d_device, 9, decal_batch_last_color[0], decal_batch_last_color[1],
				decal_batch_last_color[2], decal_batch_last_color[3]);
		}
		else
			IDirect3DDevice8_DrawPrimitive(global_d3d_device, D3DPT_QUADLIST, 0, decal_batch_quads);
		if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_geometry)
			rasterizer_frame_statistics.decal_draw_count++;
	}
	decal_batch_quads = 0;
	if (split_at)
		decal_split_us[2] += vita_host_time_us() - split_at;
}

/* (port) HALO_DECAL_BATCH_CLUSTERS=1 (the default): a batch goes on from one
cluster's decals into the next one's (it ended with each cluster: Zanzibar's
gate view drew the same few decal kinds as ~40 draws over 5 layers); 0 = a
flush at each cluster's end, as before */
static int decal_batch_clusters_enabled(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen = ~0UL;
	static int enabled = 1;

	if (settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_DECAL_BATCH_CLUSTERS");

		settings_seen = halo_settings_generation;
		enabled = !setting || !*setting || atoi(setting) != 0;
	}
	return enabled;
}

void halo_cache_lock_acquire_at(const char *site, void *caller);
void halo_cache_lock_release(void);

/* (port) HALO_DECAL_LOCK_ONCE (default 1): _rasterizer_decals_draw's lock */
static int decal_lock_once_enabled(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen = ~0UL;
	static int enabled = 1;

	if (settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_DECAL_LOCK_ONCE");

		settings_seen = halo_settings_generation;
		enabled = !setting || !*setting || atoi(setting) != 0;
	}
	return enabled;
}

static void decal_batch_ensure(void)
{
	if (!decal_batch_buffer)
	{
		decal_batch_buffer = (D3DVertexBuffer *)malloc(sizeof(D3DVertexBuffer));
		memset(decal_batch_buffer, 0, sizeof(*decal_batch_buffer));
		decal_batch_vertices = (struct decal_vertex *)halo_d3d_contiguous_alloc(DECAL_BATCH_VERTICES * sizeof(struct decal_vertex));
		if (!decal_batch_vertices)
			platform_log("decals: no contiguous memory for the batch stream");
		decal_batch_buffer->Common = 1;
		decal_batch_buffer->Data = (unsigned long)decal_batch_vertices;
		decal_batch_buffer->Lock = 0;
		IDirect3DVertexBuffer8_Register(decal_batch_buffer, NULL);
		decal_color_buffer = (D3DVertexBuffer *)malloc(sizeof(D3DVertexBuffer));
		memset(decal_color_buffer, 0, sizeof(*decal_color_buffer));
		decal_batch_colors = (float (*)[4])halo_d3d_contiguous_alloc(DECAL_BATCH_VERTICES * sizeof(decal_batch_colors[0]));
		decal_color_buffer->Common = 1;
		decal_color_buffer->Data = (unsigned long)decal_batch_colors;
		decal_color_buffer->Lock = 0;
		IDirect3DVertexBuffer8_Register(decal_color_buffer, NULL);
	}
}
#endif

#ifdef HALO_LINUX
/* (perf/vita-gpu-effects) each decal's reach for the merged passes' marks,
by its slot (below); (perf/zan-render) and the view cull's */
struct decal_radius_memo
{
	long decal_index;
	long creation_time;
	unsigned long offset;
	long quad_count;
	real_point3d position;
	real radius;
};
static struct decal_radius_memo decal_radius_memos[MAXIMUM_DECALS_PER_MAP];
int halo_vita_gpu_particles(void);

/* (perf/zan-render) HALO_DECAL_VIEW_CULL=1 (the default): a decal whose
vertices' sphere (round its position, the farthest vertex and a twentieth of
a unit, kept by its slot while its creation time, place in the vertex cache,
quads and position stay) is wholly outside the view is passed over - not
sorted, copied or drawn: none of its quads reach the screen (Zanzibar: the
decals of the clusters in view but behind or beside the camera, ~14 draws a
frame at two of the fixed views). A decal whose vertices are not where they
are read is kept. 0: every decal of the clusters drawn, as before */
static int decal_view_cull_enabled(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen = ~0UL;
	static int enabled = 1;

	if (settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_DECAL_VIEW_CULL");

		settings_seen = halo_settings_generation;
		enabled = !setting || !*setting || atoi(setting) != 0;
	}
	return enabled;
}

short render_frustum_sphere_visible(struct render_frustum const *frustum, real_point3d const *point, real radius);

static boolean decal_in_view(long decal_index, struct decal_datum const *decal, boolean lock_held)
{
	unsigned long offset;
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(decal_index);
	struct decal_radius_memo *memo;

	if (!decal_view_cull_enabled() || decal->quad_count <= 0 || slot < 0 || slot >= MAXIMUM_DECALS_PER_MAP)
		return TRUE;
	offset = (unsigned long)(lock_held ? lruv_block_get_address_held(local_vertex_cache, decal_index) :
		lruv_block_get_address(local_vertex_cache, decal_index));
	if (!(offset < DECAL_VERTEX_CACHE_SIZE && offset + decal->quad_count * 4 * sizeof(struct decal_vertex) <= DECAL_VERTEX_CACHE_SIZE))
		return TRUE;
	memo = &decal_radius_memos[slot];
	if (memo->creation_time != decal->creation_time || memo->offset != offset || memo->quad_count != decal->quad_count ||
		memo->position.x != decal->position.x || memo->position.y != decal->position.y || memo->position.z != decal->position.z ||
		memo->decal_index != decal_index)
	{
		const struct decal_vertex *quads = (const struct decal_vertex *)
			((const byte *)halo_d3d_resource_pointer(local_d3d_vertex_buffer) + offset);
		real radius_squared = 0.0f;
		long vertex;

		for (vertex = 0; vertex < decal->quad_count * 4; vertex++)
		{
			real dx = quads[vertex].position.x - decal->position.x;
			real dy = quads[vertex].position.y - decal->position.y;
			real dz = quads[vertex].position.z - decal->position.z;
			real d = dx * dx + dy * dy + dz * dz;

			if (d > radius_squared)
				radius_squared = d;
		}
		memo->decal_index = decal_index;
		memo->creation_time = decal->creation_time;
		memo->offset = offset;
		memo->quad_count = decal->quad_count;
		memo->position = decal->position;
		memo->radius = square_root(radius_squared) + 0.05f;
	}
	if (render_frustum_sphere_visible(&global_window_parameters.frustum, &decal->position, memo->radius))
		return TRUE;
	decal_view_culled++;
	return FALSE;
}
#endif

void _rasterizer_decals_draw(
	short cluster_index)
{
	long decal_index;

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		408,
		global_d3d_device);
	if (rasterizer_debug_options.drawing_mode != _rasterizer_drawing_mode_normal)
		return;
	if (!rasterizer_debug_options.draw_environment_decals)
		return;

	decal_index = decal_get_first_decal_index(cluster_index, local_layer);
#ifdef HALO_LINUX
	unsigned long long split_at = decal_index != NONE ? DECAL_SPLIT_NOW() : 0;
	unsigned long long split_draws = decal_split_us[2];
	/* (perf/zan-render) the cache lock held over the cluster's decals, its
	vertex cache's addresses read under it (lruv_block_get_address took and
	let go the lock for each decal: Zanzibar's gate view ~490 a frame) - and
	each decal's vertices copied while the tick cannot purge its block.
	HALO_DECAL_LOCK_ONCE=0: a lock a decal, as before */
	boolean lock_held = decal_index != NONE && decal_lock_once_enabled();

	if (lock_held)
		halo_cache_lock_acquire_at(__func__, __builtin_return_address(0));

	decal_split_calls++;
	/* the cluster's decals in batch order (decal_sort_cluster) */
	decal_sorted_count = decal_sort_cluster(decal_index, cluster_index, lock_held);
	decal_sorted_cursor = 0;
	if (decal_sorted_count < 0)
	{
		/* (none in view) */
		decal_sorted_count = 0;
		decal_index = NONE;
	}
	if (decal_sorted_count > 0)
		decal_index = decal_sorted[0].decal_index;
	if (split_at)
	{
		unsigned long long now = vita_host_time_us();

		decal_split_us[0] += now - split_at;
		split_at = now;
	}
#endif
	while (decal_index != NONE)
	{
#ifdef HALO_LINUX
		struct decal_datum *decal = decal_sorted_count > 0 ? decal_sorted[decal_sorted_cursor].decal : DECAL_GET(decal_index);

		/* (the list walked unsorted: the view cull here) */
		if (decal_sorted_count <= 0 && !decal_in_view(decal_index, decal, lock_held))
		{
			decal_index = decal->next_decal_index;
			continue;
		}
		struct decal_definition *definition = decal_sorted_count > 0 ? decal_sorted[decal_sorted_cursor].definition :
			decal_definition_get(decal->definition_index);
#else
		struct decal_datum *decal = DECAL_GET(decal_index);
		struct decal_definition *definition = decal_definition_get(decal->definition_index);
#endif
		struct decal_shader_definition *shader = &definition->shader;
		short framebuffer_blend_function = (short)DECAL_BLEND_STATE(shader);
		unsigned long vertex_data_offset;
		pixel32 color;
		unsigned long intensity;
#ifdef HALO_LINUX
		long key[4];

		color = decal->color;
		intensity = decal_intensity_rounded((decal->intensity * (color >> 24) + 127) >> 8);
		key[0] = framebuffer_blend_function;
		key[1] = shader->map.index;
		key[2] = ((long)(char)decal->bitmap_index << 8) ^ (long)(color & 0x00ffffff) * 512;
		key[3] = (long)intensity;
		/* (fix/h2-decals) a decal on a Halo 2 instance (decals.c's
		_decal_h2_instance_bit, bit 2) is drawn with no culling: with
		D3DCULL_CCW its quads never show though placed right (AUDIT.md).
		(h2/render-accuracy) The change of cull mode flushes the batch here,
		before this decal's blend, shader and texture are set: made after
		them, the flush closed the batch this decal's quads then went into
		(open FALSE, quads in it), the next decal of another bitmap did not
		flush it, and they were drawn with that decal's texture - Cairo's
		biohazard sign, on an instance, drawn with the COMMONS R.01 banner's
		picture, every instance decal with the bitmap of the decal after it */
		{
			boolean wants = TEST_FLAG(decal->flags, 2) != 0;

			if (wants != decal_cull_none)
			{
				if (decal_batch_open || decal_batch_quads > 0)
				{
					decal_batch_flush();
					decal_batch_open = FALSE;
				}
				IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_CULLMODE, wants ? D3DCULL_NONE : D3DCULL_CCW);
				decal_cull_none = wants;
			}
		}
		decal_batch_ensure();
		decal_stats_decals++;
		if (decal_color_stream_enabled())
		{
			/* (what the decal's draw state is made of: the blend function,
			and the bitmap - the colour goes with the vertices) */
			long material[3];

			material[0] = framebuffer_blend_function;
			material[1] = shader->map.index;
			material[2] = (char)decal->bitmap_index;
			if (decal_batch_open && (material[0] != decal_batch_material[0] || material[1] != decal_batch_material[1] ||
				material[2] != decal_batch_material[2]))
			{
				decal_batch_flush();
				decal_batch_open = FALSE;
			}
			if (!decal_batch_open)
				memcpy(decal_batch_material, material, sizeof(material));
		}
		else if (decal_batch_open && memcmp(key, decal_batch_key, sizeof(key)) != 0)
		{
			decal_batch_flush();
			decal_batch_open = FALSE;
		}
#endif

		if (local_framebuffer_blend_function != framebuffer_blend_function)
		{
			local_framebuffer_blend_function = framebuffer_blend_function;
			if ((framebuffer_blend_function & 0xFF) == _shader_framebuffer_blend_function_multiply ||
				(framebuffer_blend_function & 0xFF) == _shader_framebuffer_blend_function_double_multiply)
			{
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_COLORWRITEENABLE,
					D3DCOLORWRITEENABLE_ALL);
			}
			else
			{
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_COLORWRITEENABLE,
					D3DCOLORWRITEENABLE_RED|D3DCOLORWRITEENABLE_GREEN|D3DCOLORWRITEENABLE_BLUE);
			}
#ifdef HALO_LINUX
			/* (port: a Halo 2 lit decal's state, its blend's own with its
			colour doubled - the second combiner's output shifted left) */
			pixel_shader.rgb_outputs[1] = (local_framebuffer_blend_function & 0x100) ?
				0xc00 | (PS_COMBINEROUTPUT_SHIFTLEFT_1 << 12) : 0xc00;
#endif
			switch (local_framebuffer_blend_function & 0xFF)
			{
				case _shader_framebuffer_blend_function_add:
				case _shader_framebuffer_blend_function_reverse_subtract:
				case _shader_framebuffer_blend_function_max:
					pixel_shader.rgb_inputs[0] = 0x08040000;
					pixel_shader.rgb_inputs[1] = 0x340c0000;
					break;

				case _shader_framebuffer_blend_function_multiply:
				case _shader_framebuffer_blend_function_min:
					pixel_shader.rgb_inputs[0] = 0x28240820;
					pixel_shader.rgb_inputs[1] = 0x340c1420;
					pixel_shader.alpha_inputs[1] = 0x341c1420;
					break;

				case _shader_framebuffer_blend_function_double_multiply:
					pixel_shader.rgb_inputs[0] = 0xa8240820;
					pixel_shader.rgb_inputs[1] = 0x340c14a0;
					pixel_shader.alpha_inputs[1] = 0x341c14a0;
					break;

				case _shader_framebuffer_blend_function_alpha_blend:
					pixel_shader.rgb_inputs[0] = 0x08040000;
					pixel_shader.rgb_inputs[1] = 0x200c0000;
					pixel_shader.alpha_inputs[1] = 0x34180000;
					break;

				case _shader_framebuffer_blend_function_alpha_multiply_add:
					pixel_shader.rgb_inputs[0] = 0x08040000;
					pixel_shader.rgb_inputs[1] = 0x340c0000;
					pixel_shader.alpha_inputs[1] = 0x34180000;
					break;

				default:
					match_vassert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
						470,
						FALSE,
						"### ERROR unsupported framebuffer blend function");
					break;
			}
			rasterizer_set_framebuffer_blend_function(local_framebuffer_blend_function & 0xFF);
			rasterizer_set_pixel_shader(&pixel_shader);
			if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_geometry)
				rasterizer_frame_statistics.decal_shader_change_count++;
		}

		if (rasterizer_decal_cached_bitmap_group_index != shader->map.index ||
			rasterizer_decal_cached_bitmap_index != (char)decal->bitmap_index)
		{
			rasterizer_decal_cached_bitmap_group_index = shader->map.index;
			rasterizer_decal_cached_bitmap_index = (char)decal->bitmap_index;
			rasterizer_set_texture(
				0,
				0,
				1,
				rasterizer_decal_cached_bitmap_group_index,
				rasterizer_decal_cached_bitmap_index);
			if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_geometry)
				rasterizer_frame_statistics.decal_texture_change_count++;
		}

#ifdef HALO_LINUX
		vertex_data_offset = (unsigned long)(lock_held ? lruv_block_get_address_held(local_vertex_cache, decal_index) :
			lruv_block_get_address(local_vertex_cache, decal_index));
#else
		vertex_data_offset = (unsigned long)lruv_block_get_address(local_vertex_cache, decal_index);
#endif
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		/* (port: the native renderer's merged passes - a decal drawn between
		the lightmap and diffuse passes marks the surfaces its quads' sphere
		reaches, structure_render.c; one whose vertices are not where they
		are read, every surface) */
		if (local_layer == _decal_layer_light || local_layer == _decal_layer_alpha_tested)
		{
			void structure_render_merge_touch_decal(long decal_index, long creation_time, real_point3d const *center,
				real radius);
			void structure_render_merge_touch_all(void);

			if (decal->quad_count > 0 && vertex_data_offset < DECAL_VERTEX_CACHE_SIZE &&
				vertex_data_offset + decal->quad_count * 4 * sizeof(struct decal_vertex) <= DECAL_VERTEX_CACHE_SIZE)
			{
				/* (perf/vita-gpu-effects) the radius kept by the decal's slot
				while its creation time, place in the vertex cache, quads and
				centre stay: a decal's vertices do not move (they are made
				again at a new place in the cache if purged) */
				long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(decal_index);
				struct decal_radius_memo *memo = slot >= 0 && slot < MAXIMUM_DECALS_PER_MAP && halo_vita_gpu_particles() ?
					&decal_radius_memos[slot] : NULL;

				if (!memo || memo->creation_time != decal->creation_time || memo->offset != vertex_data_offset ||
					memo->quad_count != decal->quad_count || memo->position.x != decal->position.x ||
					memo->position.y != decal->position.y || memo->position.z != decal->position.z ||
					memo->decal_index != decal_index)
				{
					const struct decal_vertex *quads = (const struct decal_vertex *)
						((const byte *)halo_d3d_resource_pointer(local_d3d_vertex_buffer) + vertex_data_offset);
					real radius_squared = 0.0f;
					real radius;
					long vertex;

					for (vertex = 0; vertex < decal->quad_count * 4; vertex++)
					{
						real dx = quads[vertex].position.x - decal->position.x;
						real dy = quads[vertex].position.y - decal->position.y;
						real dz = quads[vertex].position.z - decal->position.z;
						real d = dx * dx + dy * dy + dz * dz;

						if (d > radius_squared)
							radius_squared = d;
					}
					radius = square_root(radius_squared) + 0.05f;
					if (memo)
					{
						memo->decal_index = decal_index;
						memo->creation_time = decal->creation_time;
						memo->offset = vertex_data_offset;
						memo->quad_count = decal->quad_count;
						memo->position = decal->position;
						memo->radius = radius;
					}
					structure_render_merge_touch_decal(decal_index, decal->creation_time, &decal->position, radius);
				}
				else
					structure_render_merge_touch_decal(decal_index, decal->creation_time, &decal->position, memo->radius);
			}
			else
				structure_render_merge_touch_all();
		}
#endif
		color = decal->color;
		intensity = (decal->intensity * (color >> 24) + 127) >> 8;
#ifdef HALO_LINUX
		intensity = decal_intensity_rounded(intensity);
#endif
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
			510,
			intensity<=PIXEL32_COMPONENT_MASK);
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
			511,
			vertex_data_offset%sizeof(struct decal_vertex)==0);
#ifdef HALO_LINUX
		if (decal_color_stream_enabled())
		{
			/* (the values SetVertexData4ub gives the register) */
			decal_batch_last_color[0] = (BYTE)(color >> 16) / 255.0f;
			decal_batch_last_color[1] = (BYTE)(color >> 8) / 255.0f;
			decal_batch_last_color[2] = (BYTE)color / 255.0f;
			decal_batch_last_color[3] = (BYTE)(PIXEL32_COMPONENT_MASK - intensity) / 255.0f;
			decal_batch_open = TRUE;
		}
		else if (!decal_batch_open)
		{
			IDirect3DDevice8_SetVertexData4ub(
				global_d3d_device,
				9,
				color >> 16,
				color >> 8,
				color,
				PIXEL32_COMPONENT_MASK - intensity);
			memcpy(decal_batch_key, key, sizeof(key));
			decal_batch_open = TRUE;
		}
		/* (a block with no pages - first_page_index NONE right after a
		structure bsp switch - has an offset outside the buffer: its
		vertices are not there to copy) */
		if (decal_batch_vertices && decal->quad_count > 0 && decal->quad_count * 4 <= DECAL_BATCH_VERTICES &&
			vertex_data_offset < DECAL_VERTEX_CACHE_SIZE &&
			vertex_data_offset + decal->quad_count * 4 * sizeof(struct decal_vertex) <= DECAL_VERTEX_CACHE_SIZE)
		{
			const struct decal_vertex *source = (const struct decal_vertex *)
				((const byte *)halo_d3d_resource_pointer(local_d3d_vertex_buffer) + vertex_data_offset);

			if ((decal_batch_quads + decal->quad_count) * 4 > DECAL_BATCH_VERTICES)
				decal_batch_flush();
			memcpy(decal_batch_vertices + decal_batch_quads * 4, source, decal->quad_count * 4 * sizeof(struct decal_vertex));
			if (decal_drawlog_diagnostic() && decal_stats_frames % 100 == 50 && decal->quad_count >= 3 && local_layer == 1)
			{
				long q;

				for (q = 0; q < 2; q++)
					platform_log("h2 decals:   quad %ld: %.2f %.2f %.2f | %.2f %.2f %.2f | %.2f %.2f %.2f | %.2f %.2f %.2f", q,
						source[q * 4].position.x, source[q * 4].position.y, source[q * 4].position.z,
						source[q * 4 + 1].position.x, source[q * 4 + 1].position.y, source[q * 4 + 1].position.z,
						source[q * 4 + 2].position.x, source[q * 4 + 2].position.y, source[q * 4 + 2].position.z,
						source[q * 4 + 3].position.x, source[q * 4 + 3].position.y, source[q * 4 + 3].position.z);
			}
			if (decal_drawlog_diagnostic() && decal_stats_frames % 100 == 50)
				platform_log("h2 decals: drawn #%lx cluster %d layer %d quads %d blend %d bitmap %d first %.2f %.2f %.2f colour %08lx intensity %lu",
					(unsigned long)decal_index, cluster_index, local_layer, decal->quad_count, (int)(framebuffer_blend_function & 0xFF), (int)(char)decal->bitmap_index,
					source[0].position.x, source[0].position.y, source[0].position.z, (unsigned long)color, (unsigned long)intensity);
			if (decal_color_stream_enabled())
			{
				long vertex;

				if (!decal_batch_quads)
				{
					memcpy(decal_batch_first_color, decal_batch_last_color, sizeof(decal_batch_first_color));
					decal_batch_one_color = TRUE;
				}
				else if (decal_batch_one_color && memcmp(decal_batch_first_color, decal_batch_last_color, sizeof(decal_batch_last_color)))
				{
					/* (another colour: the quads so far get theirs) */
					for (vertex = 0; vertex < decal_batch_quads * 4; vertex++)
						memcpy(decal_batch_colors[vertex], decal_batch_first_color, sizeof(decal_batch_first_color));
					decal_batch_one_color = FALSE;
				}
				if (!decal_batch_one_color)
					for (vertex = decal_batch_quads * 4; vertex < (decal_batch_quads + decal->quad_count) * 4; vertex++)
						memcpy(decal_batch_colors[vertex], decal_batch_last_color, sizeof(decal_batch_last_color));
			}
			decal_batch_quads += decal->quad_count;
		}
		if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_geometry)
		{
			rasterizer_frame_statistics.decal_triangle_count += 2*decal->quad_count;
			rasterizer_frame_statistics.decal_vertex_count += 4*decal->quad_count;
		}
#else
		IDirect3DDevice8_SetVertexData4ub(
			global_d3d_device,
			9,
			color >> 16,
			color >> 8,
			color,
			PIXEL32_COMPONENT_MASK - intensity);
		IDirect3DDevice8_DrawPrimitive(
			global_d3d_device,
			D3DPT_QUADLIST,
			vertex_data_offset/sizeof(struct decal_vertex),
			decal->quad_count);
		if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_geometry)
		{
			rasterizer_frame_statistics.decal_draw_count++;
			rasterizer_frame_statistics.decal_triangle_count += 2*decal->quad_count;
			rasterizer_frame_statistics.decal_vertex_count += 4*decal->quad_count;
		}
#endif

#ifdef HALO_LINUX
		if (decal_sorted_count > 0)
			decal_index = ++decal_sorted_cursor < decal_sorted_count ? decal_sorted[decal_sorted_cursor].decal_index : NONE;
		else
#endif
		decal_index = decal->next_decal_index;
	}
#ifdef HALO_LINUX
	/* (the batch stays open into the next cluster's decals of this layer:
	nothing else draws between the clusters' calls - render.c's layer loops
	- and a decal of another blend function or bitmap flushes it first, so
	the same quads go out in the same order with the same states, in fewer
	draws; _rasterizer_decals_end flushes it) */
	if (!decal_batch_clusters_enabled())
	{
		decal_batch_flush();
		decal_batch_open = FALSE;
	}
	if (lock_held)
		halo_cache_lock_release();
	/* (the loop's time less the draws made in it) */
	if (split_at)
		decal_split_us[1] += vita_host_time_us() - split_at - (decal_split_us[2] - split_draws);
#endif

	return;
}

void _rasterizer_decals_end(
	void)
{
#ifdef HALO_LINUX
	/* (the layer's last batch, kept open across its clusters) */
	decal_batch_flush();
	decal_batch_open = FALSE;
#endif
	if (local_layer == _decal_layer_alpha_tested)
		rasterizer_set_stencil_mode(RASTERIZER_STENCIL_MODE_REJECT);

	{
		short decal_layer_profiles[NUMBER_OF_DECAL_LAYERS] =
		{
			_rasterizer_profile_environment_decals_primary,
			_rasterizer_profile_environment_decals_secondary,
			_rasterizer_profile_environment_decals_light,
			_rasterizer_profile_environment_decals_alpha_tested,
			_rasterizer_profile_environment_decals_water
		};

		if (local_layer >= 0 && local_layer < NUMBER_OF_DECAL_LAYERS)
			rasterizer_profile_end(decal_layer_profiles[local_layer]);
	}

	return;
}

void _rasterizer_decals_flush(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		0x8E,
		local_vertex_cache);
	decals_unlock(FALSE);
	lruv_flush(local_vertex_cache);

	return;
}

/* ---------- private code */

static void rasterizer_decal_vertices_purge_proc(
	long decal_index)
{
#ifdef HALO_LINUX
	if (rasterizer_decals_evicting)
		rasterizer_decals_evicted++;
	/* (port) Halo 2's pool of 1024 records (decals.c) can refuse a decal after
	its vertices' block was made: the block freed has no decal to purge */
	if (!datum_try_and_get(global_decal_data, decal_index))
		return;
#endif
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		29,
		lruv_has_locked_proc(local_vertex_cache));
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		30,
		decal_index);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		31,
		decal_index!=NONE);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		32,
		decal_index!=0);
	if (TEST_FLAG(DECAL_GET(decal_index)->flags, _decal_locked_bit) &&
		!locked_decal_reported)
	{
		error(
			2,
			"### ERROR decals: deleting locked decal (#%d, queried=#%d) in rasterizer -- tell Bernie!!",
			decal_index,
			last_decal_index_queried_by_lruv_cache);
		locked_decal_reported = TRUE;
	}
	if (TEST_FLAG(DECAL_GET(decal_index)->flags, _decal_permanent_bit) &&
		!permanent_decal_reported)
	{
		error(
			2,
			"### ERROR decals: deleting permanent decal (#%d, queried=#%d) in rasterizer -- tell Bernie!!",
			decal_index,
			last_decal_index_queried_by_lruv_cache);
		permanent_decal_reported = TRUE;
	}
	decal_delete(decal_index);

	return;
}

static boolean rasterizer_decal_vertices_locked_proc(
	long decal_index)
{
	struct decal_datum *decal;
	boolean locked;

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		71,
		decal_index);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		72,
		decal_index!=NONE);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_decals.c",
		73,
		decal_index!=0);
	decal = DECAL_GET(decal_index);
	locked = TEST_FLAG(decal->flags, _decal_locked_bit) ||
		TEST_FLAG(decal->flags, _decal_permanent_bit);
	last_decal_index_queried_by_lruv_cache = decal_index;

	return locked;
}
