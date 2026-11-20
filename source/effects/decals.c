/*
DECALS.C

symbols in this file:
00086FE0 0130:
	_decal_check (0000)
00087110 0080:
	_decal_set_first_decal_index (0000)
00087190 0180:
	_decal_sprite_get_bounds (0000)
00087310 00a0:
	_decals_initialize (0000)
000873B0 00b0:
	_decals_initialize_for_new_map (0000)
00087460 0070:
	_decals_dispose_from_old_map (0000)
000874D0 0010:
	_decals_dispose (0000)
000874E0 0170:
	_decals_unlock (0000)
00087650 0080:
	_decal_get_first_decal_index (0000)
000876D0 0010:
	_decal_new_from_media_collision (0000)
000876E0 01b0:
	_render_debug_decals (0000)
00087890 0050:
	_projection_from_vector3d (0000)
000878E0 0060:
	_projection_sign_from_vector3d (0000)
00087940 00e0:
	_project_point2d (0000)
00087A20 0050:
	_triple_product3d (0000)
00087A70 0090:
	_plane2d_from_points (0000)
00087B00 0040:
	_plane3d_from_point_and_normal (0000)
00087B40 0030:
	_plane3d_negate (0000)
00087B70 0030:
	_plane3d_distance_to_point (0000)
00087BA0 0110:
	_real_a_rgb_color_to_pixel32 (0000)
00087CB0 0070:
	_bsp3d_get_plane_from_designator (0000)
00087D20 0190:
	_decal_update (0000)
00087EB0 0070:
	_decal_reinsert (0000)
00087F20 02c0:
	_decal_insert (0000)
000881E0 01f0:
	_decals_reconnect_to_structure_bsp (0000)
000883D0 0220:
	_decals_disconnect_from_structure_bsp (0000)
000885F0 0050:
	_decals_update (0000)
00088640 0190:
	_decals_delete_permanent_from_cluster (0000)
000887D0 01a0:
	_decal_delete (0000)
00088970 02a0:
	_decal_projection_create (0000)
00088C10 06f0:
	_decal_clip_to_surface (0000)
00089300 1820:
	_decal_new_from_collision (0000)
0008AB20 01a0:
	_decal_new (0000)
00259930 0044:
	_decal_wrap_parameters (0000)
00259974 0024:
	??_C@_0CE@PKGKLMN@?$CBlayer_check?5?$HM?$HM?5layer?$DN?$DNdecal?9?$DOla@ (0000)
00259998 0024:
	??_C@_0CE@PMCDPOFC@cluster_index?$DN?$DNdecal?9?$DOcluster_in@ (0000)
002599BC 0020:
	??_C@_0CA@FFOMHEBD@c?3?2halo?2SOURCE?2effects?2decals?4c?$AA@ (0000)
002599DC 0029:
	??_C@_0CJ@BKINAOBK@layer?$DO?$DN0?5?$CG?$CG?5layer?$DMNUMBER_OF_DECA@ (0000)
00259A08 0041:
	??_C@_0EB@OBNKLKGI@cluster_index?$DO?$DN0?5?$CG?$CG?5cluster_inde@ (0000)
00259A4C 0007:
	??_C@_06FFNMNHIJ@extent?$AA@ (0000)
00259A54 000e:
	??_C@_0O@MAIKJNJC@sprite_bounds?$AA@ (0000)
00259A64 000b:
	??_C@_0L@KFJNHKLL@definition?$AA@ (0000)
00259A70 000e:
	??_C@_0O@EKGCOMJI@decal_globals?$AA@ (0000)
00259A80 000e:
	??_C@_0O@GFHIOAJM@decal?5globals?$AA@ (0000)
00259A90 0012:
	??_C@_0BC@DBAPGLGJ@global_decal_data?$AA@ (0000)
00259AA4 0007:
	??_C@_06FNIEFDBE@decals?$AA@ (0000)
00259AB0 0044:
	??_C@_0EE@OLGOOHOI@?$CD?$CD?$CD?5ERROR?5decals?3?5permanent?5coun@ (0000)
00259AF8 0041:
	??_C@_0EB@DFPFDBH@?$CD?$CD?$CD?5ERROR?5decals?3?5locked?5count?5i@ (0000)
00259B40 0046:
	??_C@_0EG@JHKMCNDN@?$CD?$CD?$CD?5ERROR?5decals?3?5duplicate?5surf@ (0000)
00259B88 0006:
	??_C@_05PEENBMOG@color?$AA@ (0000)
00259B90 001b:
	??_C@_0BL@NGHLOACP@alpha?$DO?$DN0?40f?5?$CG?$CG?5alpha?$DM?$DN1?40f?$AA@ (0000)
00259BAC 001d:
	??_C@_0BN@KCHNANLB@?4?4?2bitmaps?2bitmaps_inlines?4h?$AA@ (0000)
00259BCC 0013:
	??_C@_0BD@LPCEAGAP@f?$DO?$DN0?40f?5?$CG?$CG?5f?$DM?$DN1?40f?$AA@ (0000)
00259BE0 001e:
	??_C@_0BO@HLBLEDNJ@decal?9?$DOdefinition_index?$CB?$DNNONE?$AA@ (0000)
00259C00 0021:
	??_C@_0CB@PFKIGAKK@?$CD?$CD?$CD?5ERROR?5failed?5to?5insert?5decal@ (0000)
00259C24 0023:
	??_C@_0CD@DCCMGEFL@next?9?$DOcluster_index?$DN?$DNcluster_ind@ (0000)
00259C48 0049:
	??_C@_0EJ@NBFMBGG@?$CD?$CD?$CD?5ERROR?5decals?3?5failed?5to?5unlo@ (0000)
00259C94 0031:
	??_C@_0DB@JNHNEGFP@?$CD?$CD?$CD?5ERROR?5decals?3?5infinite?5loop?5@ (0000)
00259CC8 003b:
	??_C@_0DL@ENKJDMFL@decal_globals?9?$DOfirst_disconnecte@ (0000)
00259D04 0037:
	??_C@_0DH@MPACCKAA@decal?9?$DOlayer?$DO?$DN0?5?$CG?$CG?5decal?9?$DOlayer?$DM@ (0000)
00259D3C 001b:
	??_C@_0BL@ODAOPDKM@decal?9?$DOcluster_index?$DN?$DNNONE?$AA@ (0000)
00259D58 0024:
	??_C@_0CE@KECMKPKI@decal?9?$DOcluster_index?$DN?$DNcluster_in@ (0000)
00259D7C 0022:
	??_C@_0CC@MKGKINNH@decal_globals?9?$DOpermanent_count?$DO?$DN@ (0000)
00259DA0 002c:
	??_C@_0CM@MAEMJIML@?$CBTEST_FLAG?$CIdecal?9?$DOflags?0?5_decal_@ (0000)
00259DD0 004d:
	??_C@_0EN@LNGBHJKL@decal_get_first_decal_index?$CIdeca@ (0000)
00259E20 0042:
	??_C@_0EC@DGIGMKEO@?$CD?$CD?$CD?5ERROR?5decals?3?5deleting?5perma@ (0000)
00259E64 003f:
	??_C@_0DP@BICALKPG@?$CD?$CD?$CD?5ERROR?5decals?3?5deleting?5locke@ (0000)
00259EA4 0006:
	??_C@_05CFEEDGHM@decal?$AA@ (0000)
00259EAC 000b:
	??_C@_0L@PPHAJBEH@projection?$AA@ (0000)
00259EB8 0006:
	??_C@_05JFMNHLBI@basis?$AA@ (0000)
00259EC0 003f:
	??_C@_0DP@PCODPOLL@geometry?9?$DOdecal_surface_count?$DMMA@ (0000)
00259F00 006f:
	??_C@_0GP@JPNMMOPK@deviant_surface_count?5?$CG?$CG?5?$CKdevian@ (0000)
00259F70 0015:
	??_C@_0BF@NGACPBPD@deviant_surface_list?$AA@ (0000)
00259F88 007b:
	??_C@_0HL@CPOHEJM@surface_queue_write_index?5?$CG?$CG?5?$CKsu@ (0000)
0025A004 000e:
	??_C@_0O@MONIPKDM@surface_queue?$AA@ (0000)
0025A014 0009:
	??_C@_08GMGMDIBM@geometry?$AA@ (0000)
0025A020 0026:
	??_C@_0CG@IGINKMHI@type?$DO?$DN0?5?$CG?$CG?5type?$DMNUMBER_OF_DECAL_@ (0000)
0025A048 0046:
	??_C@_0EG@JHOMKFJL@?$CD?$CD?$CD?5WTF?5decals?3?5failed?5to?5alloca@ (0000)
0025A090 0041:
	??_C@_0EB@NPLPNMDO@?$CD?$CD?$CD?5WTF?5decals?3?5failed?5to?5insert@ (0000)
0025A0D4 0028:
	??_C@_0CI@FELCGKJB@?$CD?$CD?$CD?5WTF?5decals?3?5failed?5to?5lock?5v@ (0000)
0025A0FC 001d:
	??_C@_0BN@FJJJPKIB@quad_index?$DN?$DNdecal_quad_count?$AA@ (0000)
0025A11C 0038:
	??_C@_0DI@NKLICGOE@decal_surface_vertex_index?$CL1?$DMdec@ (0000)
0025A154 003c:
	??_C@_0DM@CJCALELL@decal_surface_vertex_count?$DO?$DNNUMB@ (0000)
0025A190 001f:
	??_C@_0BP@DMKBANMF@?$CIu?$CG0x8000?$CJ?$DN?$DN0?5?$CG?$CG?5?$CIv?$CG0x8000?$CJ?$DN?$DN0?$AA@ (0000)
0025A1B0 0004:
	__real@46fffe00 (0000)
0025A1B4 0004:
	__real@47000000 (0000)
0025A1B8 0061:
	??_C@_0GB@BFKPFOAD@decal_geometry?4decal_surface_ver@ (0000)
0025A220 0045:
	??_C@_0EF@GKPEALIB@?$CD?$CD?$CD?5ERROR?3?5decals?3?5failed?5to?5wra@ (0000)
0025A268 001c:
	??_C@_0BM@OHCKIEGH@closest_surface_index?$CB?$DNNONE?$AA@ (0000)
0025A284 003c:
	??_C@_0DM@IKBFNNO@deviant_surface_bunch_size?$DMMAXIM@ (0000)
0025A2C0 003c:
	??_C@_0DM@PHDNGGDN@surface_queue_write_index?$DM?$DNMAXIM@ (0000)
0025A2FC 003a:
	??_C@_0DK@BPOMGHAN@surface_queue_read_index?$DMMAXIMUM@ (0000)
0025A338 0059:
	??_C@_0FJ@FJNHAALP@?$CD?$CD?$CD?5DECALS?3?5Bernie?5doesn?8t?5under@ (0000)
0025A394 002b:
	??_C@_0CL@PJMHEHFM@?$CD?$CD?$CD?5ERROR?5unsupported?5projection@ (0000)
0025A3C0 0004:
	__real@b8d1b717 (0000)
0025A3C4 0011:
	??_C@_0BB@INIEPHFC@?$CBeditor_geometry?$AA@ (0000)
0025A3D8 000f:
	??_C@_0P@FPCAJBIO@decals_enabled?$AA@ (0000)
0025A3E8 0009:
	??_C@_08ICEJNDOI@velocity?$AA@ (0000)
0025A3F4 000a:
	??_C@_09BHPEDNK@collision?$AA@ (0000)
0025A400 0007:
	??_C@_06NHCMNMEH@origin?$AA@ (0000)
0025A408 001a:
	??_C@_0BK@DEMGPIOC@local_random_seed_address?$AA@ (0000)
002DD190 0001:
	_decals_enabled (0000)
00435D78 7804:
	_decal_geometry (0000)
*/

/* ---------- headers */

#define plane2d_from_points plane2d_from_points_inline
#include "effects/decals.h"
#ifdef HALO_LINUX
#include "render_epoch.h"
#else
#define halo_epoch_threaded 0
#endif
#include "cseries/cseries.h"
#include "math/real_math.h"
#include "physics/collision_bsp_definitions.h"
#undef plane2d_from_points
#include "physics/collision_bsp.h" /* port: collision_surface_edge_ring_continues */

#include "cseries/errors.h"
#include "game/game.h"
#include "math/geometry.h"
#include "memory/data.h"
#include "rasterizer/rasterizer.h"
#include "structures/structures.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "physics/collisions.h"
#include "physics/collision_usage.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "cache/texture_cache.h"
#include "effects/decal_definitions.h"
#include "rasterizer/rasterizer_debug_options.h"
#include "render/render.h"
#include "render/render_debug.h"
#include "saved games/game_state.h"
#include "shaders/shader_definitions.h"
#ifdef HALO_LINUX
#include <stdlib.h>
#include "cache/cache_files.h"
#include "game/players.h"
#include "view_distance.h"
/* (port) a Halo 2 level's decals on its instances: decal_h2_new */
#include "physics/collision_models.h"
#include "physics/collision_model_definitions.h"
#include "tag_files/tag_files.h"
#include <string.h>
#include "native_switch.h" /* (perf/grunt-tick-2: HALO_DECAL_INPUT_USED) */
void platform_log(const char *format, ...);
void platform_log(const char *format, ...);
#endif
#include "tag_files/tag_files.h"

/* ---------- constants */

enum
{
	NUMBER_OF_DECAL_LAYERS = 5,
	MAXIMUM_DECALS_PER_MAP = 2048,
	MAXIMUM_DECAL_VERTICES = 1024,
	MAXIMUM_DECAL_SURFACE_QUEUE_SIZE = 1024
};

enum
{
	_decal_locked_bit,
	_decal_permanent_bit,
	_decal_h2_instance_bit      /* (port) on a Halo 2 instance: drawn with no culling (rasterizer_xbox_decals.c) */
};

enum
{
	_bitmap_group_type_sprites = 3
};

enum
{
	_collision_surface_two_sided_bit,
	_collision_surface_invisible_bit,
	_collision_surface_climbable_bit,
	_collision_surface_breakable_bit
};

/* ---------- macros */

#define DECAL_GET(index) ((struct decal_datum *)datum_get(global_decal_data, (index)))

/* ---------- structures */

struct decal_editor_geometry;

struct decal_shader_definition
{
	struct shader shader;
	word flags;
	short type;
	short framebuffer_blend_function;
	word pad02E;
	long unused030[5];
	struct tag_reference map;
	long unused054[5];
};

struct decal_definition
{
	word flags;                                 /* 0x000 */
	short type;                                 /* 0x002 */
	short layer;                                /* 0x004 */
	word pad006;
	struct tag_reference next_decal_in_chain;   /* 0x008 */
	real radius_lower_bound;                    /* 0x018 */
	real radius_upper_bound;                    /* 0x01C */
	/* (port) a converted Halo 2 level's decal: Halo 2's "max overlapping
	count" (its tag's 0x06) and "radius overlap rejection" (0x18), written
	by h2_level.c into words a Halo CE decal leaves unused (0: no rule) */
	short h2_overlap_limit;                     /* 0x020 */
	word h2_pad022;
	real h2_overlap_scale;                      /* 0x024 */
	long unused028;
	real intensity_lower_bound;                 /* 0x02C */
	real intensity_upper_bound;                 /* 0x030 */
	real_rgb_color color_lower_bound;           /* 0x034 */
	real_rgb_color color_upper_bound;           /* 0x040 */
	long unused04C[3];
	short animation_loop_frame_index;
	short animation_speed;
	long unused05C[7];
	real lifetime_lower_bound;                  /* 0x078 */
	real lifetime_upper_bound;                  /* 0x07C */
	real decay_time_lower_bound;                /* 0x080 */
	real decay_time_upper_bound;                /* 0x084 */
	long unused088[3];
	struct decal_shader_definition shader;      /* 0x094 */
	real runtime_maximum_sprite_extent;         /* 0x0FC */
	word runtime_incremental_counter;
	word pad102;
	long unused104[2];
};

typedef char decal_definition_size_check[
	sizeof(struct decal_definition) == 0x10C ? 1 : -1];

typedef char decal_definition_map_index_offset_check[
	offsetof(struct decal_definition, shader.map.index) == 0xE4 ? 1 : -1];

struct decal_vertex
{
	real_point3d position;
	real_point2d texcoord;
	boolean clipped;
	byte pad015[3];
};

struct decal_geometry
{
	struct decal_vertex decal_vertices[MAXIMUM_DECAL_VERTICES];
	short decal_vertex_count;
	short decal_surface_vertex_counts[MAXIMUM_DECAL_SURFACE_QUEUE_SIZE];
	short decal_surface_count;
	long decal_surface_indices[MAXIMUM_DECAL_SURFACE_QUEUE_SIZE];
};

typedef char decal_geometry_size_check[
	sizeof(struct decal_geometry) == 0x7804 ? 1 : -1];

struct decal_projection
{
	real_matrix4x3 basis;
	real_rectangle2d extent;
	real_plane3d plane;
	short projection;
	boolean sign;
	byte pad057;
	real_point2d decal_points2d[4];
	real_vector2d texture_u_axis;
	real_vector2d texture_v_axis;
	real texture_scale;
};

typedef char decal_projection_size_check[
	sizeof(struct decal_projection) == 0x8C ? 1 : -1];

struct decal_render_vertex
{
	real_point3d position;
	short texcoord[2];
};

struct decal_quad
{
	struct decal_render_vertex vertices[4];
};

struct decal_wrap_parameters
{
	real minimum_wrap_angle;
	real minimum_skip_angle;
	real radius_exclusion_multiplier;
	boolean wrap;
	byte pad00D[3];
};

struct decal_datum
{
	short identifier;
	word flags;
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

typedef char decal_size_check[
	sizeof(struct decal_datum) == 0x38 ? 1 : -1];

struct decal_globals
{
	long first_decal_indices[NUMBER_OF_DECAL_LAYERS][MAXIMUM_CLUSTERS_PER_STRUCTURE];
	long first_disconnected_decal_index;
	long locked_count;
	long permanent_count;
};

/* ---------- prototypes */

static void decal_check(
	long decal_index,
	boolean layer_check);
static void decal_update(
	long decal_index);
static void decal_set_first_decal_index(
	short cluster_index,
	short layer,
	long decal_index);
static void decal_reinsert(
	long decal_index,
	short cluster_index,
	short layer);
static void decal_sprite_get_bounds(
	struct decal_definition const *definition,
	short sequence_index,
	short sprite_index,
	real radius,
	real_rectangle2d *sprite_bounds,
	real_rectangle2d *extent);
/* These January-private callees belong to this translation unit. */
static void decal_projection_create(
	real_matrix4x3 const *basis,
	real_rectangle2d const *extent,
	struct decal_projection *projection);
static void decal_clip_to_surface(
	struct decal_geometry *geometry,
	struct decal_projection const *projection,
	long surface_index,
	boolean update_surface_queue,
	real radius,
	short type,
	long *surface_queue,
	short *surface_queue_write_index,
	long *deviant_surface_list,
	short *deviant_surface_count);
static long decal_insert(
	long cache_index,
	short cluster_index,
	short layer,
	long next_decal_index,
	boolean permanent);
/* port: whether a collision edge's vertices (from the map) are the bsp's */
static boolean decal_collision_edge_vertices_valid(
	struct collision_bsp const *collision_bsp,
	long edge_index);

/* ---------- globals */

extern struct data_array *global_decal_data;

boolean decals_enabled= TRUE;
static real_point2d decal_points2d_temp[2][12];
static struct decal_globals *decal_globals;
static struct decal_geometry decal_geometry = {0};
static boolean decal_locked_count_reported = FALSE;
static boolean decal_insert_locked_count_reported = FALSE;
static boolean decals_unlock_locked_count_reported = FALSE;
static boolean decals_unlock_permanent_count_reported = FALSE;
static boolean decal_delete_locked_reported = FALSE;
static boolean decal_delete_permanent_reported = FALSE;
static boolean decal_collision_edge_vertices_reported = FALSE;

struct decal_wrap_parameters const decal_wrap_parameters[NUMBER_OF_DECAL_TYPES] =
{
	{ 40.0f, 110.0f, 1.5f, TRUE },
	{ 40.0f, 110.0f, 1.5f, TRUE },
	{ 40.0f, 110.0f, 1.5f, TRUE },
	{ 10.0f,  10.0f, 1.5f, FALSE }
};

static real const seconds_per_tick = 1.0f / TICKS_PER_SECOND;

#ifdef HALO_LINUX
/* (port) the light the permanent decal being made is drawn in (its colour
times it), NULL its own colour: structure_runtime_decals.c */
real_rgb_color const *decal_permanent_light = NULL;

/* (port) a converted Halo 2 level ("h2\" scenarios): Halo 2's decal rules,
from halo2-decomp unknown_17d9a0.cpp (0x17e670 placement, 0x17ef10
preparation) and unknown_17d2a0.cpp (0x17cfa0 records):
- a decal lands on the structure (its collision type 1) or on a piece of
  instanced geometry (type 3), never on an object (type 4: the ray is cast
  again without objects, so it passes a vehicle or crate and lands on what
  is behind). This engine makes Halo 2's instances sceneries and machines
  (h2_level.c: "h2\instances\N"), so a decal that meets one is clipped
  against that object's collision BSP in its node's space and its vertices
  carried to the world (decal_object_*). Instances never move or die.
- a decal of radius over 0.1 (maximum radius x 2 > 0.2) that lands on the
  structure is also tried on the instances within radius x maximum x 0.25
  of it (a ray from its centre to each instance's centre, 2 x that long);
  one that lands on an instance tries six world-axis rays for the structure,
  the first that lands ends it.
- "max overlapping count" (tag 0x06) and "radius overlap rejection" (0x18):
  24 recent placements are kept; a decal of the same definition within
  maximum radius x rejection + the recorded radius of `count` unexpired ones
  is refused (the rest of its chain with it).
- a collision surface takes the decal (its projection, or a wrap's) only
  if one of its corners lies within radius x 0.05 of the projection's plane
  (0x17dd80 with 0x17d900; the wrap's surfaces grouped only so near each
  other's planes, 0x17fd20): a scorch on a tunnel's floor stays off the
  ground above it and the walls' tops (Halo CE: the angle alone).
- 1024 decal records (0x400; Halo CE 2048); a tenth of the first-in-chain
  decals "locked", trimmed to 128 past 256 (Halo CE 256 past 512).
Lifetime and fade (0x17ccd0: alpha = remaining / fade time) are Halo CE's
own rule already. HALO_H2_STOCK_DECALS=1: Halo CE's rules on Halo 2 levels;
HALO_H2_DECAL_LOG=1: each placement and refusal logged. */
static boolean decals_h2_rules = FALSE;
static boolean decals_h2_log = FALSE;
static struct collision_bsp const *decal_object_bsp = NULL;    /* the collision BSP clipped against in place of the structure's */
static real_matrix4x3 const *decal_object_matrix = NULL;       /* its node's matrix: its space to the world */
static short decal_object_cluster = NONE;                      /* the cluster the decal is listed in */
static real_point3d decal_object_world_point;                  /* where the decal is, in the world */
static real decal_object_lift = 0.0f;                          /* (experiment, HALO_H2_DECAL_LIFT) wu along the hit's normal */
static boolean decal_object_mirrored = FALSE;                  /* this polygon's quads are to be reversed */
static real_plane3d decal_object_world_plane;                  /* the hit's plane in the world */
static boolean decal_object_winding_flip = FALSE;              /* (experiment, HALO_H2_DECAL_WIND=1) the other sense */
static boolean decal_last_placed = FALSE;                      /* a decal_new_from_collision made a decal */

enum { H2_DECAL_RECENT_COUNT = 24, H2_MAXIMUM_DECALS = 1024 };

struct decal_recent
{
	long definition_index;      /* NONE empty */
	real_point3d position;
	real radius;                /* maximum radius x rejection */
	real expires;               /* seconds; 0 never */
	unsigned long frame;        /* the tick it was recorded */
};

static struct decal_recent decal_recent[H2_DECAL_RECENT_COUNT];
static long decals_refused_pool_full = 0;                      /* (the stress's report) */
static long decals_placed = 0;
extern long rasterizer_decals_evicted;

static boolean decal_h2_overlap_allows(
	long definition_index,
	struct decal_definition const *definition,
	real_point3d const *position);
static char const *decal_h2_short_name(
	long definition_index);

static struct collision_bsp *decal_bsp_get(
	void)
{
	return decal_object_bsp ? (struct collision_bsp *)decal_object_bsp : global_collision_bsp_get();
}
#else
#define decal_bsp_get() global_collision_bsp_get()
#endif

/* ---------- public code */

void decals_initialize(
	void)
{
	global_decal_data = game_state_data_new(
		"decals",
		MAXIMUM_DECALS_PER_MAP,
		sizeof(struct decal_datum));
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 593, global_decal_data);
	global_decal_data->identifier_zero_invalid = TRUE;

	decal_globals = game_state_malloc(
		"decal globals",
		NULL,
		sizeof(struct decal_globals));
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 596, decal_globals);

	rasterizer_decals_initialize();

	decal_geometry.decal_vertex_count = 0;
	decal_geometry.decal_surface_count = 0;

	return;
}

void decals_initialize_for_new_map(
	void)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 610, global_decal_data);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 611, decal_globals);

	csmemset(
		decal_globals->first_decal_indices,
		NONE,
		sizeof(decal_globals->first_decal_indices));
	decal_globals->first_disconnected_decal_index = NONE;
	decal_globals->locked_count = 0;
	decal_globals->permanent_count = 0;

	data_make_valid(global_decal_data);
	rasterizer_decals_initialize_for_new_map();

	decal_geometry.decal_vertex_count = 0;
	decal_geometry.decal_surface_count = 0;

#ifdef HALO_LINUX
	/* (port) a Halo 2 level's decals by Halo 2's rules */
	{
		char const *scenario_name = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;
		short i;

		decals_h2_rules = scenario_name && !strncmp(scenario_name, "h2\\", 3) && !HALO_ENV_ONCE("HALO_H2_STOCK_DECALS");
		decals_h2_log = decals_h2_rules && HALO_ENV_ONCE("HALO_H2_DECAL_LOG") != NULL;
		decal_object_lift = HALO_ENV_ONCE("HALO_H2_DECAL_LIFT") ? (real)atof(HALO_ENV_ONCE("HALO_H2_DECAL_LIFT")) : 0.0f;
		decal_object_winding_flip = HALO_ENV_ONCE("HALO_H2_DECAL_WIND") && atoi(HALO_ENV_ONCE("HALO_H2_DECAL_WIND")) != 0;
		for (i = 0; i < H2_DECAL_RECENT_COUNT; i++)
			decal_recent[i].definition_index = NONE;
		decal_object_bsp = NULL;
		decal_object_matrix = NULL;
		decal_object_cluster = NONE;
		rasterizer_decals_set_cache_size(decals_h2_rules);
	}
#endif

	return;
}

void decals_dispose_from_old_map(
	void)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 777, global_decal_data);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 778, decal_globals);
	rasterizer_decals_dispose_from_old_map();
	data_make_invalid(global_decal_data);

	return;
}

void decals_dispose(
	void)
{
	global_decal_data = NULL;
	rasterizer_decals_dispose();

	return;
}

void decals_unlock(
	boolean permanent)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 801, global_decal_data);

	if (global_decal_data->valid)
	{
		struct data_iterator iterator;
		struct decal_datum *decal;

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 808, decal_globals);

		data_iterator_new(&iterator, global_decal_data);
		while ((decal = data_iterator_next(&iterator)) != NULL)
		{
			if (TEST_FLAG(decal->flags, _decal_locked_bit))
			{
				SET_FLAG(decal->flags, _decal_locked_bit, FALSE);
				decal_globals->locked_count -= 1;
			}

			if (permanent && TEST_FLAG(decal->flags, _decal_permanent_bit))
			{
				SET_FLAG(decal->flags, _decal_permanent_bit, FALSE);
				decal_globals->permanent_count -= 1;
			}
		}

		if (decal_globals->locked_count != 0)
		{
			if (!decals_unlock_locked_count_reported)
			{
				error(
					_error_silent,
					"### ERROR decals: locked count is invalid (#%d) -- tell Bernie!!",
					decal_globals->locked_count);
				decals_unlock_locked_count_reported = TRUE;
			}
			decal_globals->locked_count = 0;
		}

		if (permanent && decal_globals->permanent_count != 0)
		{
			if (!decals_unlock_permanent_count_reported)
			{
				error(
					_error_silent,
					"### ERROR decals: permanent count is invalid (#%d) -- tell Bernie!!",
					decal_globals->permanent_count);
				decals_unlock_permanent_count_reported = TRUE;
			}
			decal_globals->permanent_count = 0;
		}
	}

	decal_geometry.decal_vertex_count = 0;
	decal_geometry.decal_surface_count = 0;

	return;
}

long decal_get_first_decal_index(
	short cluster_index,
	short layer)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1006,
		cluster_index>=0 && cluster_index<MAXIMUM_CLUSTERS_PER_STRUCTURE);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1007,
		layer>=0 && layer<NUMBER_OF_DECAL_LAYERS);

	return decal_globals->first_decal_indices[layer][cluster_index];
}

void decal_new_from_media_collision(
	long decal_definition_index,
	struct collision_result const *collision,
	real_vector3d const *velocity,
	real radius_modifier,
	boolean permanent,
	short forced_sequence_index,
	struct decal_editor_geometry *editor_geometry)
{
	return;
}

void render_debug_decals(
	void)
{
	if (debug_decals)
	{
		short decal_surface_vertex_base = 0;
		short decal_surface_index;

		for (decal_surface_index = 0;
			decal_surface_index<decal_geometry.decal_surface_count;
			decal_surface_index++)
		{
			short decal_surface_vertex_count =
				decal_geometry.decal_surface_vertex_counts[decal_surface_index];
			struct decal_vertex *previous_decal_vertex =
				&decal_geometry.decal_vertices[
					decal_surface_vertex_base + decal_surface_vertex_count - 1];
			short decal_surface_vertex_index;

			for (decal_surface_vertex_index = 0;
				decal_surface_vertex_index<
					decal_geometry.decal_surface_vertex_counts[decal_surface_index];
				decal_surface_vertex_index++)
			{
				struct decal_vertex *decal_vertex =
					&decal_geometry.decal_vertices[
						decal_surface_vertex_base + decal_surface_vertex_index];

				render_debug_line(
					TRUE,
					&previous_decal_vertex->position,
					&decal_vertex->position,
					global_real_argb_yellow);
				render_debug_point(
					TRUE,
					&decal_vertex->position,
					0.0625f,
					decal_vertex->clipped
						? global_real_argb_red
						: global_real_argb_white);

				previous_decal_vertex = decal_vertex;
			}

			{
				short other_decal_surface_index;

				for (other_decal_surface_index = 0;
					other_decal_surface_index<decal_geometry.decal_surface_count;
					other_decal_surface_index++)
				{
					if (other_decal_surface_index!=decal_surface_index)
					{
						long other_surface_index =
							decal_geometry.decal_surface_indices[other_decal_surface_index];
						long surface_index =
							decal_geometry.decal_surface_indices[decal_surface_index];

						if (surface_index==other_surface_index)
						{
							error(
								_error_silent,
								"### ERROR decals: duplicate surface indices in queue -- tell Bernie!!");
						}
					}
				}
			}

			decal_surface_vertex_base += decal_surface_vertex_count;
		}

		{
			short rendered_cluster_index;

			for (rendered_cluster_index = 0;
				rendered_cluster_index<render.rendered_cluster_count;
				rendered_cluster_index++)
			{
				short cluster_index =
					rendered_cluster_get(rendered_cluster_index)->cluster_index;
				short layer;

				for (layer = 0; layer<NUMBER_OF_DECAL_LAYERS; layer++)
				{
					long decal_index = decal_get_first_decal_index(cluster_index, layer);

					while (decal_index!=NONE)
					{
						struct decal_datum *decal = DECAL_GET(decal_index);
						char string[64];

						sprintf(
							string,
							"%d",
							decal->quad_count * NUMBER_OF_VERTICES_PER_QUADRALATERAL);
						render_debug_string_at_point(
							FALSE,
							&decal->position,
							string,
							global_real_argb_red);

						decal_index = decal->next_decal_index;
					}
				}
			}
		}
	}

	return;
}

static void decal_sprite_get_bounds(
	struct decal_definition const *definition,
	short sequence_index,
	short sprite_index,
	real radius,
	real_rectangle2d *sprite_bounds,
	real_rectangle2d *extent)
{
	struct bitmap_group *bitmap_group_definition;
	struct bitmap_group_sequence *sequence;
	struct bitmap_group_sprite *sprite;
	struct bitmap_data *bitmap;
	real aspect_scale = 1.0f;
	real scale;
	real width_scale;
	real height_scale;

	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 0x107, definition);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 0x108, sprite_bounds);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 0x109, extent);

	bitmap_group_definition = bitmap_group_get(definition->shader.map.index);
	sequence = TAG_BLOCK_GET_ELEMENT(
		&bitmap_group_definition->sequences,
		sequence_index,
		struct bitmap_group_sequence);
	sprite = TAG_BLOCK_GET_ELEMENT(
		&sequence->sprites,
		sprite_index,
		struct bitmap_group_sprite);
	bitmap = TAG_BLOCK_GET_ELEMENT(
		&bitmap_group_definition->bitmaps,
		sprite->bitmap_index,
		struct bitmap_data);

	*sprite_bounds = sprite->bounds;

	if (TEST_FLAG(definition->flags,
		_decal_definition_preserve_aspect_bit))
	{
		aspect_scale = ((sprite->bounds.x1 - sprite->bounds.x0)
			/ (sprite->bounds.y1 - sprite->bounds.y0))
			* ((real)bitmap->height / (real)bitmap->width);
	}

	scale = radius / definition->runtime_maximum_sprite_extent;
	width_scale = (real)bitmap->width * scale;
	height_scale = (real)bitmap->height * scale * aspect_scale;

	extent->x0 = (0.0f - sprite->registration_point.x) * width_scale;
	extent->x1 = (sprite->bounds.x1 - sprite->registration_point.x
		- sprite->bounds.x0) * width_scale;
	extent->y0 = (0.0f - sprite->registration_point.y) * height_scale;
	extent->y1 = (sprite->bounds.y1 - sprite->registration_point.y
		- sprite->bounds.y0) * height_scale;

	return;
}

real_plane2d *plane2d_from_points(
	real_plane2d *plane,
	real_point2d const *point0,
	real_point2d const *point1)
{
	plane->n.i = point1->y - point0->y;
	plane->n.j = point0->x - point1->x;

	if (normalize2d(&plane->n) == 0.0f)
	{
		plane->d = 0.0f;

		return NULL;
	}

	plane->d = dot_product2d((real_vector2d *)point0, &plane->n);

	return plane;
}

pixel32 real_a_rgb_color_to_pixel32(
	real alpha,
	real_rgb_color const *color)
{
	real scale = 255.0f;
	pixel32 result;

	match_assert(
		"..\\bitmaps\\bitmaps_inlines.h",
		243,
		alpha>=0.0f && alpha<=1.0f);
	match_vassert(
		"..\\bitmaps\\bitmaps_inlines.h",
		244,
		valid_real_rgb_color(color),
		csprintf(
			temporary,
			"%s: assert_valid_real_rgb_color(%f, %f, %f)",
			"color",
			color->red,
			color->green,
			color->blue));

#ifdef HALO_LINUX
	result = (pixel32)(
		((long)halo_rint((double)color->blue * scale) & 0xff) |
		(((long)halo_rint((double)color->green * scale) & 0xff) << 8) |
		(((long)halo_rint((double)color->red * scale) & 0xff) << 16) |
		((long)halo_rint((double)alpha * scale) << 24));
#else
	__asm
	{
		mov		edx, color
		fld		alpha
		fld		dword ptr [edx]
		fld		dword ptr [edx+4]
		fld		dword ptr [edx+8]
		fld		scale
		fmul	st(4), st
		fmul	st(3), st
		fmul	st(2), st
		fmulp	st(1), st
		fistp	result
		and		result, 0FFh
		mov		edx, result
		fistp	result
		and		result, 0FFh
		shl		result, 8
		or		edx, result
		fistp	result
		and		result, 0FFh
		shl		result, 16
		or		edx, result
		fistp	result
		shl		result, 24
		or		edx, result
		mov		result, edx
	}
#endif

	return result;
}

void decals_update(
	void)
{
	if (global_decal_data->valid)
	{
		struct data_iterator iterator;

		data_iterator_new(&iterator, global_decal_data);

		while (data_iterator_next(&iterator))
		{
			decal_update(iterator.datum_index);
		}
	}

	return;
}

void decals_delete_permanent_from_cluster(
	short cluster_index)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 887,
		cluster_index>=0 && cluster_index<MAXIMUM_CLUSTERS_PER_STRUCTURE);

	if (global_decal_data->valid)
	{
		short layer;

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 893, decal_globals);

		for (layer = 0; layer<NUMBER_OF_DECAL_LAYERS; layer++)
		{
			long decal_index;

			if (cluster_index==NONE)
			{
				decal_index = (layer==0)
					? decal_globals->first_disconnected_decal_index
					: NONE;
			}
			else
			{
				decal_index = decal_get_first_decal_index(cluster_index, layer);
			}

			while (decal_index!=NONE)
			{
				struct decal_datum *decal = DECAL_GET(decal_index);
				long next_decal_index = decal->next_decal_index;

				match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 920, decal->cluster_index==cluster_index);

				if (TEST_FLAG(decal->flags, _decal_permanent_bit))
				{
					SET_FLAG(decal->flags, _decal_permanent_bit, FALSE);
					decal_globals->permanent_count -= 1;

					match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 927,
						!TEST_FLAG(decal->flags, _decal_locked_bit));

					rasterizer_decal_vertices_delete(decal_index);
				}

				decal_index = next_decal_index;
			}
		}

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 936, decal_globals->permanent_count>=0);
	}

	return;
}

void decal_delete(
	long decal_index)
{
	struct decal_datum *decal= DECAL_GET(decal_index);

	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 947, decal);

	if (TEST_FLAG(decal->flags, _decal_locked_bit) && !decal_delete_locked_reported)
	{
		error(
			_error_silent,
			"### ERROR decals: deleting locked decal (#%d) -- tell Bernie!!",
			decal_index);
		decal_delete_locked_reported= TRUE;
	}

	if (TEST_FLAG(decal->flags, _decal_permanent_bit) && !decal_delete_permanent_reported)
	{
		error(
			_error_silent,
			"### ERROR decals: deleting permanent decal (#%d) -- tell Bernie!!",
			decal_index);
		decal_delete_permanent_reported= TRUE;
	}

	if (decal->next_decal_index!=NONE)
	{
		DECAL_GET(decal->next_decal_index)->previous_decal_index= decal->previous_decal_index;
	}

	if (decal->previous_decal_index!=NONE)
	{
		DECAL_GET(decal->previous_decal_index)->next_decal_index= decal->next_decal_index;
	}
	else if (decal->cluster_index==NONE)
	{
		match_assert(
			"c:\\halo\\SOURCE\\effects\\decals.c",
			987,
			decal_globals->first_disconnected_decal_index==decal_index);

		decal_globals->first_disconnected_decal_index= decal->next_decal_index;
	}
	else
	{
		match_assert(
			"c:\\halo\\SOURCE\\effects\\decals.c",
			992,
			decal_get_first_decal_index(decal->cluster_index, decal->layer)==decal_index);

		decal_set_first_decal_index(
			decal->cluster_index,
			decal->layer,
			decal->next_decal_index);
	}

	datum_delete(global_decal_data, decal_index);

	return;
}

static void decal_projection_create(
	real_matrix4x3 const *basis,
	real_rectangle2d const *extent,
	struct decal_projection *projection)
{
	real_point3d point;

	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 0x410, basis);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 0x411, projection);

	projection->basis = *basis;
	projection->extent = *extent;
	plane3d_from_point_and_normal(
		&projection->plane,
		&basis->position,
		&basis->up);
	projection->projection = projection_from_vector3d(&projection->plane.n);
	projection->sign = projection_sign_from_vector3d(
		&projection->plane.n,
		projection->projection);

	point.x = extent->x0 * basis->forward.i
		+ extent->y0 * basis->left.i
		+ basis->position.x;
	point.y = extent->y0 * basis->left.j
		+ extent->x0 * basis->forward.j
		+ basis->position.y;
	point.z = extent->y0 * basis->left.k
		+ extent->x0 * basis->forward.k
		+ basis->position.z;
	project_point3d(
		&point,
		projection->projection,
		projection->sign,
		&projection->decal_points2d[0]);

	point.x = extent->x1 * basis->forward.i
		+ extent->y0 * basis->left.i
		+ basis->position.x;
	point.y = extent->y0 * basis->left.j
		+ extent->x1 * basis->forward.j
		+ basis->position.y;
	point.z = extent->y0 * basis->left.k
		+ extent->x1 * basis->forward.k
		+ basis->position.z;
	project_point3d(
		&point,
		projection->projection,
		projection->sign,
		&projection->decal_points2d[1]);

	point.x = extent->x1 * basis->forward.i
		+ extent->y1 * basis->left.i
		+ basis->position.x;
	point.y = extent->y1 * basis->left.j
		+ extent->x1 * basis->forward.j
		+ basis->position.y;
	point.z = extent->x1 * basis->forward.k
		+ extent->y1 * basis->left.k
		+ basis->position.z;
	project_point3d(
		&point,
		projection->projection,
		projection->sign,
		&projection->decal_points2d[2]);

	point.x = extent->y1 * basis->left.i
		+ extent->x0 * basis->forward.i
		+ basis->position.x;
	point.y = extent->y1 * basis->left.j
		+ extent->x0 * basis->forward.j
		+ basis->position.y;
	point.z = extent->y1 * basis->left.k
		+ extent->x0 * basis->forward.k
		+ basis->position.z;
	project_point3d(
		&point,
		projection->projection,
		projection->sign,
		&projection->decal_points2d[3]);

	vector_from_points2d(
		&projection->decal_points2d[0],
		&projection->decal_points2d[1],
		&projection->texture_u_axis);
	vector_from_points2d(
		&projection->decal_points2d[0],
		&projection->decal_points2d[3],
		&projection->texture_v_axis);
	projection->texture_scale = 1.0f / cross_product2d(
		&projection->texture_u_axis,
		&projection->texture_v_axis);

	return;
}

#ifdef HALO_LINUX
/* (port, Halo 2's rules: 0x17d900) the least distance of a surface's corners
from a plane; a ring that ends early is as far as can be */
static real decal_h2_surface_plane_distance(
	struct collision_bsp *collision_bsp,
	long surface_index,
	real_plane3d const *plane)
{
	struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(&collision_bsp->surfaces, surface_index, struct collision_surface);
	long edge_index = surface->first_edge_index;
	short edge_count = 0;
	real best = 1.0e30f;

	do
	{
		struct collision_edge *edge;
		boolean surface_on_right;
		real distance;

		if (!collision_surface_edge_ring_continues(collision_bsp, edge_index, edge_count++) ||
			!decal_collision_edge_vertices_valid(collision_bsp, edge_index))
		{
			return 1.0e30f;
		}
		edge = TAG_BLOCK_GET_ELEMENT(&collision_bsp->edges, edge_index, struct collision_edge);
		surface_on_right = edge->surface_indices[1]==surface_index;
		distance = (real)fabs(plane3d_distance_to_point(plane,
			&TAG_BLOCK_GET_ELEMENT(&collision_bsp->vertices, edge->vertex_indices[!surface_on_right], struct collision_vertex)->point));
		if (distance < best)
			best = distance;
		edge_index = edge->edge_indices[surface_on_right];
	}
	while (edge_index!=surface->first_edge_index);
	return best;
}

/* (Halo 2: 0x45dc1c) a surface takes a decal within this many radii of its plane */
#define DECAL_H2_SURFACE_REACH 0.05f
#endif

static void decal_clip_to_surface(
	struct decal_geometry *geometry,
	struct decal_projection const *projection,
	long surface_index,
	boolean update_surface_queue,
	real radius,
	short type,
	long *surface_queue,
	short *surface_queue_write_index,
	long *deviant_surface_list,
	short *deviant_surface_count)
{
	match_assert(
		"c:\\halo\\SOURCE\\effects\\decals.c",
		1147,
		type>=0 && type<NUMBER_OF_DECAL_TYPES);

	/* port: and a surface that is the bsp's (a neighbor across an edge, a
	map's index) */
	if (surface_index!=NONE &&
		collision_bsp_valid_surface_index(decal_bsp_get(), surface_index))
	{
		short working_surface_queue_write_index;
		short working_deviant_surface_count;
		struct collision_bsp *collision_bsp = decal_bsp_get();
		struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(
			&collision_bsp->surfaces,
			surface_index,
			struct collision_surface);
		real_plane3d surface_plane;
		real surface_angle;

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1160, projection);
		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1161, geometry);

		if (update_surface_queue)
		{
			match_assert(
				"c:\\halo\\SOURCE\\effects\\decals.c",
				1165,
				surface_queue);
			match_assert(
				"c:\\halo\\SOURCE\\effects\\decals.c",
				1166,
				surface_queue_write_index &&
					*surface_queue_write_index>=0 &&
					*surface_queue_write_index<=MAXIMUM_DECAL_SURFACE_QUEUE_SIZE);
			match_assert(
				"c:\\halo\\SOURCE\\effects\\decals.c",
				1167,
				deviant_surface_list);
			match_assert(
				"c:\\halo\\SOURCE\\effects\\decals.c",
				1168,
				deviant_surface_count &&
					*deviant_surface_count>=0 &&
					*deviant_surface_count<=MAXIMUM_DECAL_SURFACE_QUEUE_SIZE);

			working_surface_queue_write_index = *surface_queue_write_index;
			working_deviant_surface_count = *deviant_surface_count;
		}

		bsp3d_get_plane_from_designator(
			&collision_bsp->bsp3d,
			surface->plane_designator,
			&surface_plane);
		surface_angle = angle_between_normals3d(
			&surface_plane.n,
			&projection->plane.n);

		boolean project = !update_surface_queue ||
			surface_angle<=DEGREES_TO_RADIANS(
				decal_wrap_parameters[type].minimum_wrap_angle);

#ifdef HALO_LINUX
		/* (port) Halo 2's rule (0x17dd80): the angle asked of a wrap's
		surfaces too, and a surface farther than radius x 0.05 from the
		projection's plane at its nearest corner not projected onto (its
		neighbours still walked) */
		if (decals_h2_rules)
		{
			project = surface_angle<=DEGREES_TO_RADIANS(decal_wrap_parameters[type].minimum_wrap_angle) &&
				decal_h2_surface_plane_distance(collision_bsp, surface_index, &projection->plane) < radius * DECAL_H2_SURFACE_REACH;
		}
#endif
		if (project)
		{
			long edge_index = surface->first_edge_index;
			short edge_iteration = 0;
			real_point2d surface_point2d;
			real_point2d surface_point2d_previous;
			real_point2d const *input_points = projection->decal_points2d;
			short decal_point_count = 4;
			long clip_flags = 0;

			do
			{
				struct collision_edge *edge;
				boolean surface_on_right;
				struct collision_vertex *edge_start;
				real_plane2d surface_edge_plane;
				real_point2d *output_points = decal_points2d_temp[edge_iteration&1];

				/* port: a surface whose ring of edges ends early (as
				collision_surface_edge_ring_continues says, or at an edge
				whose vertices aren't the bsp's: a map's indices) gets no
				decal. Within MAXIMUM_EDGES_PER_COLLISION_SURFACE edges the
				decal's 4 points clip to no more than the 12 the temporary
				polygons hold */
				if (!collision_surface_edge_ring_continues(collision_bsp, edge_index, edge_iteration) ||
					!decal_collision_edge_vertices_valid(collision_bsp, edge_index))
				{
					decal_point_count = 0;
					break;
				}
				edge = TAG_BLOCK_GET_ELEMENT(
					&collision_bsp->edges,
					edge_index,
					struct collision_edge);
				surface_on_right = edge->surface_indices[1]==surface_index;
				edge_start = TAG_BLOCK_GET_ELEMENT(
					&collision_bsp->vertices,
					edge->vertex_indices[!surface_on_right],
					struct collision_vertex);

				if (edge_iteration==0)
				{
					struct collision_vertex *edge_end = TAG_BLOCK_GET_ELEMENT(
						&collision_bsp->vertices,
						edge->vertex_indices[surface_on_right],
						struct collision_vertex);

					project_point3d(
						&edge_end->point,
						projection->projection,
						projection->sign,
						&surface_point2d_previous);
				}

				project_point3d(
					&edge_start->point,
					projection->projection,
					projection->sign,
					&surface_point2d);

				if (plane2d_from_points(
					&surface_edge_plane,
					&surface_point2d,
					&surface_point2d_previous))
				{
					boolean clipped;

					decal_point_count = convex_polygon2d_clip_to_plane(
						decal_point_count,
						input_points,
						&surface_edge_plane,
						12,
						output_points,
						&clip_flags,
						&clipped,
						0.0f);

					if (update_surface_queue && clipped &&
						working_surface_queue_write_index<MAXIMUM_DECAL_SURFACE_QUEUE_SIZE)
					{
						struct collision_vertex *edge_end = TAG_BLOCK_GET_ELEMENT(
							&collision_bsp->vertices,
							edge->vertex_indices[surface_on_right],
							struct collision_vertex);
						real_vector3d surface_edge_vector;

						vector_from_points3d(
							&edge_start->point,
							&edge_end->point,
							&surface_edge_vector);
						if (fast_vector_intersects_sphere(
							&edge_start->point,
							&surface_edge_vector,
							&projection->basis.position,
							radius * decal_wrap_parameters[type].radius_exclusion_multiplier))
						{
							long adjacent_surface_index =
								edge->surface_indices[!surface_on_right];
							short queue_index = 0;

							while (adjacent_surface_index!=NONE &&
								queue_index<working_surface_queue_write_index)
							{
								if (surface_queue[queue_index]==adjacent_surface_index)
									adjacent_surface_index = NONE;

								queue_index++;
							}

							if (adjacent_surface_index!=NONE)
							{
								surface_queue[working_surface_queue_write_index++] =
									adjacent_surface_index;
							}
						}
					}
				}
				else
				{
					decal_point_count = 0;
				}

				input_points = output_points;
				edge_index = edge->edge_indices[surface_on_right];
				edge_iteration++;
				surface_point2d_previous = surface_point2d;
			}
			while (edge_index!=surface->first_edge_index && decal_point_count>0);

			if (decal_point_count>=NUMBER_OF_VERTICES_PER_TRIANGLE &&
				decal_point_count<=MAXIMUM_DECAL_VERTICES-geometry->decal_vertex_count &&
				!(surface->flags & (FLAG(_collision_surface_two_sided_bit) |
					FLAG(_collision_surface_invisible_bit) |
					FLAG(_collision_surface_breakable_bit))))
			{
				short decal_point_index;

				match_assert(
					"c:\\halo\\SOURCE\\effects\\decals.c",
					1365,
					geometry->decal_surface_count<MAXIMUM_DECAL_SURFACE_QUEUE_SIZE);
				geometry->decal_surface_indices[geometry->decal_surface_count] =
					surface_index;
				geometry->decal_surface_vertex_counts[geometry->decal_surface_count] =
					decal_point_count;
				geometry->decal_surface_count++;

				for (decal_point_index = 0;
					decal_point_index<decal_point_count;
					decal_point_index++)
				{
					real_vector2d vector;
					real texture_y;

					vector_from_points2d(
						&projection->decal_points2d[0],
						&input_points[decal_point_index],
						&vector);
					texture_y = -cross_product2d(
						&vector,
						&projection->texture_u_axis) * projection->texture_scale;
					geometry->decal_vertices[geometry->decal_vertex_count].texcoord.x =
						cross_product2d(
						&vector,
						&projection->texture_v_axis) * projection->texture_scale;
					geometry->decal_vertices[geometry->decal_vertex_count].texcoord.y =
						texture_y;
					geometry->decal_vertices[geometry->decal_vertex_count].clipped =
						TEST_FLAG(clip_flags, decal_point_index);

					project_point2d(
						&input_points[decal_point_index],
						&surface_plane,
						projection->projection,
						projection->sign,
						&geometry->decal_vertices[geometry->decal_vertex_count].position);

					if (!TEST_FLAG(clip_flags, decal_point_index))
					{
						point_from_line3d(
							&geometry->decal_vertices[geometry->decal_vertex_count].position,
							&surface_plane.n,
							rasterizer_debug_options.zoffset,
							&geometry->decal_vertices[geometry->decal_vertex_count].position);
					}

					geometry->decal_vertex_count++;
				}
			}
		}
		else if (update_surface_queue)
		{
			long edge_index = surface->first_edge_index;
			short edge_count = 0;
			boolean ring_closed = TRUE;

			do
			{
				struct collision_edge *edge;
				boolean surface_on_right;
				struct collision_vertex *edge_start;

				/* port: (as above; and a surface whose ring ends early is
				no deviant surface to wrap around) */
				if (!collision_surface_edge_ring_continues(collision_bsp, edge_index, edge_count++) ||
					!decal_collision_edge_vertices_valid(collision_bsp, edge_index))
				{
					ring_closed = FALSE;
					break;
				}
				edge = TAG_BLOCK_GET_ELEMENT(
					&collision_bsp->edges,
					edge_index,
					struct collision_edge);
				surface_on_right = edge->surface_indices[1]==surface_index;
				edge_start = TAG_BLOCK_GET_ELEMENT(
					&collision_bsp->vertices,
					edge->vertex_indices[!surface_on_right],
					struct collision_vertex);

				if (working_surface_queue_write_index<MAXIMUM_DECAL_SURFACE_QUEUE_SIZE)
				{
					struct collision_vertex *edge_end = TAG_BLOCK_GET_ELEMENT(
						&collision_bsp->vertices,
						edge->vertex_indices[surface_on_right],
						struct collision_vertex);
					real_vector3d surface_edge_vector;

					vector_from_points3d(
						&edge_start->point,
						&edge_end->point,
						&surface_edge_vector);
					if (fast_vector_intersects_sphere(
						&edge_start->point,
						&surface_edge_vector,
						&projection->basis.position,
						radius * decal_wrap_parameters[type].radius_exclusion_multiplier))
					{
						long adjacent_surface_index =
							edge->surface_indices[!surface_on_right];
						short queue_index = 0;

						while (adjacent_surface_index!=NONE &&
							queue_index<working_surface_queue_write_index)
						{
							if (surface_queue[queue_index]==adjacent_surface_index)
								adjacent_surface_index = NONE;

							queue_index++;
						}

						if (adjacent_surface_index!=NONE)
						{
							surface_queue[working_surface_queue_write_index++] =
								adjacent_surface_index;
						}
					}
				}

				edge_index = edge->edge_indices[surface_on_right];
			}
			while (edge_index!=surface->first_edge_index);

			if (ring_closed &&
				surface_angle<=DEGREES_TO_RADIANS(
					decal_wrap_parameters[type].minimum_skip_angle) &&
				working_deviant_surface_count<MAXIMUM_DECAL_SURFACE_QUEUE_SIZE)
			{
				deviant_surface_list[working_deviant_surface_count++] = surface_index;
			}
		}

		if (update_surface_queue)
		{
			*surface_queue_write_index = working_surface_queue_write_index;
			*deviant_surface_count = working_deviant_surface_count;
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (port) a Halo 2 level whose world is read from the map (HALO_H2_WORLD_FROM_MAP,
h2_world.h): its render triangles are Halo 2's own, and its collision surfaces -
which the walk above clips a decal to - lie apart from them by up to a quarter
of a world unit (Lockout's grilles and panels: a frag's scorch measured 0.009 wu
off on average, a tenth of its corners behind the faces drawn), so the decal,
drawn on the collision planes, failed the depth test in bands. Halo 2 lays a
decal on its render mesh's faces: each polygon the walk made is laid so here -
cut to each render triangle facing it near its plane, moved onto that
triangle's plane along the polygon's normal, its texture coordinates the
polygon's own at each point (the walk's projection and wrap kept), with the
engine's own small offset off the face (rasterizer_debug_options.zoffset) as
the collision polygons had. A polygon with no render face near it is not
drawn, as Halo 2 draws none there. HALO_H2_DECALS_ON_COLLISION=1: as before */
enum
{
	DECAL_WORLD_MAXIMUM_TRIANGLES = 2048,
	DECAL_WORLD_MAXIMUM_POINTS = 24
};

static struct decal_world_triangles
{
	float center[3], reach;
	long count, dropped, visited;
	float corners[DECAL_WORLD_MAXIMUM_TRIANGLES][3][3];
	float normals[DECAL_WORLD_MAXIMUM_TRIANGLES][3];
} decal_world_triangles;
static struct decal_geometry decal_world_input;

static void decal_world_triangle_take(void *context, float const *a, float const *b, float const *c)
{
	struct decal_world_triangles *list = (struct decal_world_triangles *)context;
	float e1[3], e2[3], n[3], length;
	int k;

	/* (only one whose box meets the sphere asked about: the world's ranges
	are a cluster's triangles, their spheres wide) */
	for (k = 0; k < 3; k++)
	{
		float lo = MIN(a[k], MIN(b[k], c[k])), hi = MAX(a[k], MAX(b[k], c[k]));

		if (lo > list->center[k] + list->reach || hi < list->center[k] - list->reach)
			return;
	}
	for (k = 0; k < 3; k++)
		e1[k] = b[k] - a[k], e2[k] = c[k] - a[k];
	/* (clockwise triangles, as the world's are: their front's normal) */
	n[0] = e2[1] * e1[2] - e2[2] * e1[1];
	n[1] = e2[2] * e1[0] - e2[0] * e1[2];
	n[2] = e2[0] * e1[1] - e2[1] * e1[0];
	length = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
	if (length <= 1.0e-12f)
		return;
	if (list->count >= DECAL_WORLD_MAXIMUM_TRIANGLES)
	{
		list->dropped++;
		return;
	}
	for (k = 0; k < 3; k++)
	{
		list->corners[list->count][0][k] = a[k];
		list->corners[list->count][1][k] = b[k];
		list->corners[list->count][2][k] = c[k];
		list->normals[list->count][k] = n[k] / length;
	}
	list->count++;
}

/* points (2D) of a convex polygon clipped to the inside (left, counter-
clockwise) of the edge p->q; the points kept, at most maximum */
static short decal_world_clip_edge(float const (*in)[2], short count, float const p[2], float const q[2], float (*out)[2],
	short maximum)
{
	short i, n = 0;

	for (i = 0; i < count; i++)
	{
		float const *a = in[i], *b = in[(i + 1) % count];
		float da = (q[0] - p[0]) * (a[1] - p[1]) - (q[1] - p[1]) * (a[0] - p[0]);
		float db = (q[0] - p[0]) * (b[1] - p[1]) - (q[1] - p[1]) * (b[0] - p[0]);

		if (da >= 0.0f && n < maximum)
		{
			out[n][0] = a[0];
			out[n][1] = a[1];
			n++;
		}
		if ((da >= 0.0f) != (db >= 0.0f) && n < maximum)
		{
			float t = da / (da - db);

			out[n][0] = a[0] + (b[0] - a[0]) * t;
			out[n][1] = a[1] + (b[1] - a[1]) * t;
			n++;
		}
	}
	return n;
}

/* (HALO_H2_DECAL_GAP) the decal's vertices' distances to the world's faces
under them (the nearest face whose triangle holds the vertex's foot), logged */
static void decal_world_gap_report(struct decal_geometry const *geometry, real_point3d const *center, long definition_index)
{
	extern int h2_world_boxes_bypass;
	extern long h2_world_triangles_near(float const center[3], float radius,
		void (*each)(void *context, float const *a, float const *b, float const *c), void *context);
	struct decal_world_triangles *list = &decal_world_triangles;
	float c[3] = { center->x, center->y, center->z };
	float worst = 0.0f, sum = 0.0f;
	long near = 0, behind = 0, none = 0;
	short i;

	/* (the faces within reach of the decal's farthest vertex) */
	{
		float reach = 0.0f;

		for (i = 0; i < geometry->decal_vertex_count; i++)
		{
			real_point3d const *p = &geometry->decal_vertices[i].position;
			float d = sqrtf((p->x - c[0]) * (p->x - c[0]) + (p->y - c[1]) * (p->y - c[1]) + (p->z - c[2]) * (p->z - c[2]));

			if (d > reach)
				reach = d;
		}
		list->count = list->dropped = 0;
		memcpy(list->center, c, sizeof(c));
		list->reach = reach + 0.05f;
		h2_world_boxes_bypass = 1;
		h2_world_triangles_near(c, list->reach, decal_world_triangle_take, list);
		h2_world_boxes_bypass = 0;
	}
	for (i = 0; i < geometry->decal_vertex_count; i++)
	{
		real_point3d const *p = &geometry->decal_vertices[i].position;
		float best = 1.0e30f, best_signed = 0.0f;
		long t;

		for (t = 0; t < list->count; t++)
		{
			/* (the distance to the nearest point of the triangle: Ericson's
			closest point on a triangle) */
			float const *a = list->corners[t][0], *b = list->corners[t][1], *cc = list->corners[t][2], *n = list->normals[t];
			float ab[3], ac[3], ap[3], bp[3], cp[3], q[3], d1, d2, d3, d4, d5, d6, va, vb, vc, v, w, dist, signed_d;
			int k;

			for (k = 0; k < 3; k++)
			{
				float pk = k == 0 ? p->x : k == 1 ? p->y : p->z;

				ab[k] = b[k] - a[k], ac[k] = cc[k] - a[k], ap[k] = pk - a[k], bp[k] = pk - b[k], cp[k] = pk - cc[k];
			}
			d1 = ab[0] * ap[0] + ab[1] * ap[1] + ab[2] * ap[2];
			d2 = ac[0] * ap[0] + ac[1] * ap[1] + ac[2] * ap[2];
			d3 = ab[0] * bp[0] + ab[1] * bp[1] + ab[2] * bp[2];
			d4 = ac[0] * bp[0] + ac[1] * bp[1] + ac[2] * bp[2];
			d5 = ab[0] * cp[0] + ab[1] * cp[1] + ab[2] * cp[2];
			d6 = ac[0] * cp[0] + ac[1] * cp[1] + ac[2] * cp[2];
			vc = d1 * d4 - d3 * d2;
			vb = d5 * d2 - d1 * d6;
			va = d3 * d6 - d5 * d4;
			if (d1 <= 0.0f && d2 <= 0.0f)
				memcpy(q, a, sizeof(q));
			else if (d3 >= 0.0f && d4 <= d3)
				memcpy(q, b, sizeof(q));
			else if (d6 >= 0.0f && d5 <= d6)
				memcpy(q, cc, sizeof(q));
			else if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
				for (v = d1 / (d1 - d3), k = 0; k < 3; k++) q[k] = a[k] + v * ab[k];
			else if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
				for (w = d2 / (d2 - d6), k = 0; k < 3; k++) q[k] = a[k] + w * ac[k];
			else if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
				for (w = (d4 - d3) / ((d4 - d3) + (d5 - d6)), k = 0; k < 3; k++) q[k] = b[k] + w * (cc[k] - b[k]);
			else
			{
				float denom = 1.0f / (va + vb + vc);

				v = vb * denom, w = vc * denom;
				for (k = 0; k < 3; k++)
					q[k] = a[k] + ab[k] * v + ac[k] * w;
			}
			dist = sqrtf((p->x - q[0]) * (p->x - q[0]) + (p->y - q[1]) * (p->y - q[1]) + (p->z - q[2]) * (p->z - q[2]));
			signed_d = (p->x - a[0]) * n[0] + (p->y - a[1]) * n[1] + (p->z - a[2]) * n[2];
			if (dist < best)
				best = dist, best_signed = signed_d;
		}
		if (best > 1.0e29f)
		{
			none++;
			continue;
		}
		near++;
		sum += best;
		if (best > worst)
			worst = best;
		if (best_signed < -0.0005f)
			behind++;
	}
	platform_log("decal gap: %s %d vertices: %ld over a face (mean %.5f, worst %.5f wu, %ld behind), %ld over none (%ld faces, %ld not taken)",
		tag_get_name(definition_index), (int)geometry->decal_vertex_count, near, near ? sum / (float)near : 0.0f, worst, behind, none,
		list->count, list->dropped);
}

/* (the decals' log) the time the laying took: the thread's CPU time on the
desktop harness (a loaded host's waits left out), the host's clock else */
#if defined(__linux__) && !defined(HALO_VITA)
/* (debug timing) the calling thread's processor time, us (Linux's clock 3) */
static unsigned long long decal_cpu_us(void)
{
	struct decal_cpu_time { long seconds, nanoseconds; } now;
	extern int clock_gettime(int clock, struct decal_cpu_time *time);

	if (clock_gettime(3, &now) != 0)
		return 0;
	return (unsigned long long)now.seconds * 1000000ULL + (unsigned long long)now.nanoseconds / 1000ULL;
}

static unsigned long long decal_world_time_us(void)
{
	return decal_cpu_us();
}
#else
static unsigned long long decal_world_time_us(void)
{
	extern unsigned long long vita_host_time_us(void);

	return vita_host_time_us();
}
#endif

/* (decal_geometry_onto_world) one polygon's pieces, on the faces they lie on */
enum
{
	DECAL_WORLD_MAXIMUM_PIECES = 256
};

struct decal_world_piece
{
	short count;
	long triangle;
	float points[DECAL_WORLD_MAXIMUM_POINTS][2];
};

static struct decal_world_pieces
{
	long count;
	struct decal_world_piece pieces[DECAL_WORLD_MAXIMUM_PIECES];
} decal_world_pieces;

/* pieces a and b (of found) merged into a when they lie on one face plane,
share an edge, and their union is convex (b removed); TRUE if they were */
static boolean decal_world_pieces_merge(struct decal_world_pieces *found, struct decal_world_triangles const *list, long a, long b)
{
	struct decal_world_piece *pa = &found->pieces[a], *pb = &found->pieces[b];
	float const *na = list->normals[pa->triangle], *nb = list->normals[pb->triangle];
	float const *ca = list->corners[pa->triangle][0], *cb = list->corners[pb->triangle][0];
	float const eps = 1.0e-4f;
	short i, j, k;

	if (na[0] * nb[0] + na[1] * nb[1] + na[2] * nb[2] < 0.99999f ||
		fabsf((cb[0] - ca[0]) * na[0] + (cb[1] - ca[1]) * na[1] + (cb[2] - ca[2]) * na[2]) > 1.0e-3f)
	{
		return FALSE;
	}
	for (i = 0; i < pa->count; i++)
	{
		float const *a0 = pa->points[i], *a1 = pa->points[(i + 1) % pa->count];

		for (j = 0; j < pb->count; j++)
		{
			float const *b0 = pb->points[j], *b1 = pb->points[(j + 1) % pb->count];
			float merged[2 * DECAL_WORLD_MAXIMUM_POINTS][2];
			short n = 0, m, positive = 0, negative = 0;

			/* (the edge a0 a1 is b's b1 b0: the same edge, the other way) */
			if (fabsf(a0[0] - b1[0]) > eps || fabsf(a0[1] - b1[1]) > eps || fabsf(a1[0] - b0[0]) > eps || fabsf(a1[1] - b0[1]) > eps)
				continue;
			/* a's points from a1 round to a0, then b's after b1 round to before b0 */
			for (k = 0; k < pa->count; k++)
			{
				float const *q = pa->points[(i + 1 + k) % pa->count];

				merged[n][0] = q[0], merged[n][1] = q[1], n++;
			}
			for (k = 2; k < pb->count; k++)
			{
				float const *q = pb->points[(j + k) % pb->count];

				merged[n][0] = q[0], merged[n][1] = q[1], n++;
			}
			/* (points on a straight line dropped; convex if every turn is one way) */
			for (m = 0; m < n && n > 3; )
			{
				float const *p0 = merged[(m + n - 1) % n], *p1 = merged[m], *p2 = merged[(m + 1) % n];
				float turn = (p1[0] - p0[0]) * (p2[1] - p1[1]) - (p1[1] - p0[1]) * (p2[0] - p1[0]);

				if (fabsf(turn) <= 1.0e-7f)
				{
					memmove(merged[m], merged[m + 1], sizeof(merged[0]) * (unsigned long)(n - m - 1));
					n--;
				}
				else
				{
					positive += turn > 0.0f;
					negative += turn < 0.0f;
					m++;
				}
			}
			if ((positive && negative) || n < 3 || n > DECAL_WORLD_MAXIMUM_POINTS)
				return FALSE;
			memcpy(pa->points, merged, sizeof(merged[0]) * (unsigned long)n);
			pa->count = n;
			*pb = found->pieces[--found->count];
			return TRUE;
		}
	}
	return FALSE;
}

/* the decal's polygons (geometry, made on the collision surfaces) laid on the
world's render triangles about center within reach; FALSE if the world gave
none there (the polygons kept as they are) */
static boolean decal_geometry_onto_world(struct decal_geometry *geometry, real_point3d const *center, real reach)
{
	extern long h2_world_triangles_near(float const center[3], float radius,
		void (*each)(void *context, float const *a, float const *b, float const *c), void *context);
	struct decal_geometry *input = &decal_world_input;
	struct decal_world_triangles *list = &decal_world_triangles;
	float c[3] = { center->x, center->y, center->z };
	/* (how far off a polygon's plane a face may lie and be its face: the
	measured gap's worst, with room) */
	float const tolerance = 0.3f;
	short s, first = 0;

	list->count = list->dropped = 0;
	memcpy(list->center, c, sizeof(c));
	list->reach = reach + tolerance;
	list->visited = h2_world_triangles_near(c, reach + tolerance, decal_world_triangle_take, list);
	if (!list->count)
		return FALSE;
	/* (perf/grunt-tick-2) the input's used part copied, not its 30 KB: the
	loop below reads its surface count, the first decal_surface_count surface
	vertex counts and indices and the vertices those counts cover, nothing
	else (Zanzibar's fight: ~10 decals a tick, 3% of the tick's memory
	stall in callgrind's Vita model). HALO_DECAL_INPUT_USED=0: the whole
	struct, as before; =2: the used part, the rest filled with 0xff bytes
	(a read of it would show in the tick hash) */
	{
		static int used_mode = -1;
		static unsigned long used_seen;

		halo_native_switch("HALO_DECAL_INPUT_USED", &used_mode, &used_seen);
		if (!used_mode || geometry->decal_surface_count < 0 || geometry->decal_surface_count > MAXIMUM_DECAL_SURFACE_QUEUE_SIZE)
			*input = *geometry;
		else
		{
			short surfaces = geometry->decal_surface_count, k;
			long vertices = geometry->decal_vertex_count > 0 ? geometry->decal_vertex_count : 0, sum = 0;

			for (k = 0; k < surfaces; k++)
				sum += geometry->decal_surface_vertex_counts[k] > 0 ? geometry->decal_surface_vertex_counts[k] : 0;
			if (sum > vertices)
				vertices = sum;
			if (vertices > MAXIMUM_DECAL_VERTICES)
				vertices = MAXIMUM_DECAL_VERTICES;
			if (used_mode == 2)
				memset(input, 0xff, sizeof(*input));
			memcpy(input->decal_vertices, geometry->decal_vertices, (size_t)vertices * sizeof(input->decal_vertices[0]));
			input->decal_vertex_count = geometry->decal_vertex_count;
			memcpy(input->decal_surface_vertex_counts, geometry->decal_surface_vertex_counts, (size_t)surfaces * sizeof(input->decal_surface_vertex_counts[0]));
			input->decal_surface_count = surfaces;
			memcpy(input->decal_surface_indices, geometry->decal_surface_indices, (size_t)surfaces * sizeof(input->decal_surface_indices[0]));
		}
	}
	geometry->decal_surface_count = 0;
	geometry->decal_vertex_count = 0;
	for (s = 0; s < input->decal_surface_count; first += input->decal_surface_vertex_counts[s], s++)
	{
		short count = input->decal_surface_vertex_counts[s], i, k, best_i = 1, best_k = 2;
		struct decal_vertex const *v = &input->decal_vertices[first];
		float n[3], u[3], w[3], origin[3], length, best = 0.0f, polygon[DECAL_WORLD_MAXIMUM_POINTS][2];
		/* the texture coordinates as an affine map of the plane's coordinates */
		float map[2][3];
		long t;

		if (count < 3 || count > DECAL_WORLD_MAXIMUM_POINTS)
			continue;
		/* (its plane's front: its collision surface's - the walk's polygons
		wind against it) */
		{
			struct collision_bsp *collision_bsp = decal_bsp_get();
			long surface_index = input->decal_surface_indices[s];
			real_plane3d plane;

			if (surface_index == NONE || !collision_bsp_valid_surface_index(collision_bsp, surface_index))
				continue;
			bsp3d_get_plane_from_designator(&collision_bsp->bsp3d,
				TAG_BLOCK_GET_ELEMENT(&collision_bsp->surfaces, surface_index, struct collision_surface)->plane_designator, &plane);
			n[0] = plane.n.i, n[1] = plane.n.j, n[2] = plane.n.k;
		}
		origin[0] = v[0].position.x, origin[1] = v[0].position.y, origin[2] = v[0].position.z;
		/* (u along the first edge, w = n x u: counter-clockwise seen from n's side) */
		u[0] = v[1].position.x - origin[0], u[1] = v[1].position.y - origin[1], u[2] = v[1].position.z - origin[2];
		{
			float d = u[0] * n[0] + u[1] * n[1] + u[2] * n[2];

			for (k = 0; k < 3; k++)
				u[k] -= d * n[k];
		}
		length = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
		if (length <= 1.0e-12f)
			continue;
		for (k = 0; k < 3; k++)
			u[k] /= length;
		w[0] = n[1] * u[2] - n[2] * u[1];
		w[1] = n[2] * u[0] - n[0] * u[2];
		w[2] = n[0] * u[1] - n[1] * u[0];
		for (i = 0; i < count; i++)
		{
			float d[3] = { v[i].position.x - origin[0], v[i].position.y - origin[1], v[i].position.z - origin[2] };

			polygon[i][0] = d[0] * u[0] + d[1] * u[1] + d[2] * u[2];
			polygon[i][1] = d[0] * w[0] + d[1] * w[1] + d[2] * w[2];
		}
		/* (the map from the widest triangle of the corners: 0, best_i, best_k) */
		for (i = 1; i < count; i++)
		{
			for (k = i + 1; k < count; k++)
			{
				float area = (polygon[i][0] - polygon[0][0]) * (polygon[k][1] - polygon[0][1]) -
					(polygon[k][0] - polygon[0][0]) * (polygon[i][1] - polygon[0][1]);

				if (fabsf(area) > best)
					best = fabsf(area), best_i = i, best_k = k;
			}
		}
		if (best <= 1.0e-12f)
			continue;
		{
			float x1 = polygon[best_i][0] - polygon[0][0], y1 = polygon[best_i][1] - polygon[0][1];
			float x2 = polygon[best_k][0] - polygon[0][0], y2 = polygon[best_k][1] - polygon[0][1];
			float det = x1 * y2 - x2 * y1;
			int axis;

			for (axis = 0; axis < 2; axis++)
			{
				float t0 = axis ? v[0].texcoord.y : v[0].texcoord.x;
				float t1 = (axis ? v[best_i].texcoord.y : v[best_i].texcoord.x) - t0;
				float t2 = (axis ? v[best_k].texcoord.y : v[best_k].texcoord.x) - t0;

				/* t = t0 + a (x - x0) + b (y - y0) */
				map[axis][0] = (t1 * y2 - t2 * y1) / det;
				map[axis][1] = (x1 * t2 - x2 * t1) / det;
				map[axis][2] = t0 - map[axis][0] * polygon[0][0] - map[axis][1] * polygon[0][1];
			}
		}
		{
			struct decal_world_pieces *found = &decal_world_pieces;
			long a_index, b_index;
			boolean merged;

			float lo[3] = { 1.0e30f, 1.0e30f, 1.0e30f }, hi[3] = { -1.0e30f, -1.0e30f, -1.0e30f };

			/* (the polygon's box, a face's reach about it: a face out of it is
			passed over before its corners are projected) */
			for (i = 0; i < count; i++)
			{
				float const pv[3] = { v[i].position.x, v[i].position.y, v[i].position.z };

				for (k = 0; k < 3; k++)
				{
					lo[k] = MIN(lo[k], pv[k] - tolerance);
					hi[k] = MAX(hi[k], pv[k] + tolerance);
				}
			}
			found->count = 0;
			for (t = 0; t < list->count && found->count < DECAL_WORLD_MAXIMUM_PIECES; t++)
			{
				float const *tn = list->normals[t], *a = list->corners[t][0], *b3 = list->corners[t][1], *c3 = list->corners[t][2];

				if ((a[0] > hi[0] && b3[0] > hi[0] && c3[0] > hi[0]) || (a[0] < lo[0] && b3[0] < lo[0] && c3[0] < lo[0]) ||
					(a[1] > hi[1] && b3[1] > hi[1] && c3[1] > hi[1]) || (a[1] < lo[1] && b3[1] < lo[1] && c3[1] < lo[1]) ||
					(a[2] > hi[2] && b3[2] > hi[2] && c3[2] > hi[2]) || (a[2] < lo[2] && b3[2] < lo[2] && c3[2] < lo[2]))
				{
					continue;
				}
				float facing = tn[0] * n[0] + tn[1] * n[1] + tn[2] * n[2], corner[3][2], piece[2][DECAL_WORLD_MAXIMUM_POINTS + 3][2];
				short pieces, e;
				boolean near = TRUE;

				/* (a face turned to the polygon's side, within 60 degrees) */
				if (facing < 0.5f)
					continue;
				for (i = 0; i < 3; i++)
				{
					float d[3] = { list->corners[t][i][0] - origin[0], list->corners[t][i][1] - origin[1], list->corners[t][i][2] - origin[2] };

					corner[i][0] = d[0] * u[0] + d[1] * u[1] + d[2] * u[2];
					corner[i][1] = d[0] * w[0] + d[1] * w[1] + d[2] * w[2];
				}
				/* (counter-clockwise in the plane's coordinates, as the polygon's
				points are clipped to its edges' left) */
				if ((corner[1][0] - corner[0][0]) * (corner[2][1] - corner[0][1]) -
					(corner[2][0] - corner[0][0]) * (corner[1][1] - corner[0][1]) < 0.0f)
				{
					float swap[2] = { corner[1][0], corner[1][1] };

					corner[1][0] = corner[2][0], corner[1][1] = corner[2][1];
					corner[2][0] = swap[0], corner[2][1] = swap[1];
				}
				pieces = count;
				memcpy(piece[0], polygon, sizeof(float) * 2 * (unsigned long)count);
				for (e = 0; e < 3 && pieces >= 3; e++)
					pieces = decal_world_clip_edge((float const (*)[2])piece[e & 1], pieces, corner[e], corner[(e + 1) % 3], piece[(e + 1) & 1],
						DECAL_WORLD_MAXIMUM_POINTS + 3);
				if (pieces < 3 || pieces > DECAL_WORLD_MAXIMUM_POINTS)
					continue;
				/* (the face near the polygon's plane at each of the piece's points) */
				for (i = 0; i < pieces && near; i++)
				{
					float const *q = piece[1][i];
					float pt[3];

					for (k = 0; k < 3; k++)
						pt[k] = origin[k] + q[0] * u[k] + q[1] * w[k];
					near = fabsf(((a[0] - pt[0]) * tn[0] + (a[1] - pt[1]) * tn[1] + (a[2] - pt[2]) * tn[2]) / facing) <= tolerance;
				}
				if (!near)
					continue;
				found->pieces[found->count].count = pieces;
				memcpy(found->pieces[found->count].points, piece[1], sizeof(float) * 2 * (unsigned long)pieces);
				found->pieces[found->count].triangle = t;
				found->count++;
			}
			/* the pieces on one face plane that share an edge merged while their
			union is convex: a flat wall's triangles give the polygon back in
			few pieces (the decal cache holds Halo 2's budget of quads) */
			/* (each piece grown by every later one it merges with, the later
			ones looked over again after each merge: a merge can join a piece
			to one it did not touch before) */
			{
				boolean any;

				do
				{
					any = FALSE;
					for (a_index = 0; a_index < found->count; a_index++)
					{
						do
						{
							merged = FALSE;
							for (b_index = a_index + 1; b_index < found->count && !merged; b_index++)
								merged = decal_world_pieces_merge(found, list, a_index, b_index);
							any |= merged;
						}
						while (merged);
					}
				}
				while (any);
			}
			for (b_index = 0; b_index < found->count; b_index++)
			{
				struct decal_world_piece const *piece = &found->pieces[b_index];
				float const *tn = list->normals[piece->triangle], *a = list->corners[piece->triangle][0];
				float facing = tn[0] * n[0] + tn[1] * n[1] + tn[2] * n[2];

				if (geometry->decal_surface_count >= MAXIMUM_DECAL_SURFACE_QUEUE_SIZE ||
					geometry->decal_vertex_count + piece->count > MAXIMUM_DECAL_VERTICES)
				{
					break;
				}
				/* each point moved onto the face along the polygon's normal */
				for (i = 0; i < piece->count; i++)
				{
					float const *q = piece->points[i];
					float pt[3], along;
					struct decal_vertex *out = &geometry->decal_vertices[geometry->decal_vertex_count + i];

					for (k = 0; k < 3; k++)
						pt[k] = origin[k] + q[0] * u[k] + q[1] * w[k];
					along = ((a[0] - pt[0]) * tn[0] + (a[1] - pt[1]) * tn[1] + (a[2] - pt[2]) * tn[2]) / facing;
					out->position.x = pt[0] + n[0] * along + tn[0] * rasterizer_debug_options.zoffset;
					out->position.y = pt[1] + n[1] * along + tn[1] * rasterizer_debug_options.zoffset;
					out->position.z = pt[2] + n[2] * along + tn[2] * rasterizer_debug_options.zoffset;
					out->texcoord.x = map[0][0] * q[0] + map[0][1] * q[1] + map[0][2];
					out->texcoord.y = map[1][0] * q[0] + map[1][1] * q[1] + map[1][2];
					out->clipped = FALSE;
				}
				geometry->decal_surface_indices[geometry->decal_surface_count] = input->decal_surface_indices[s];
				geometry->decal_surface_vertex_counts[geometry->decal_surface_count] = piece->count;
				geometry->decal_surface_count++;
				geometry->decal_vertex_count += piece->count;
			}
		}
	}
	return TRUE;
}
#endif

void decals_disconnect_from_structure_bsp(
	void)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 713, global_decal_data);

	if (global_decal_data->valid)
	{
		short cluster_index;

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 719, decal_globals);

		for (cluster_index= 0; cluster_index<MAXIMUM_CLUSTERS_PER_STRUCTURE; cluster_index++)
		{
			short layer;

			for (layer= 0; layer<NUMBER_OF_DECAL_LAYERS; layer++)
			{
				long first_decal_index= decal_get_first_decal_index(cluster_index, layer);
				long decal_index= first_decal_index;
				long iteration_count= 0;

				while (decal_index!=NONE)
				{
					struct decal_datum *decal= DECAL_GET(decal_index);
					long next_decal_index= decal->next_decal_index;

					if (iteration_count++>MAXIMUM_DECALS_PER_MAP)
					{
						error(_error_silent, "### ERROR decals: infinite loop -- tell Bernie!!");
						break;
					}

					match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 746, decal->cluster_index==cluster_index);

					decal->cluster_index= NONE;

					if (decal->next_decal_index==NONE)
					{
						decal->next_decal_index= decal_globals->first_disconnected_decal_index;

						if (decal_globals->first_disconnected_decal_index!=NONE)
						{
							DECAL_GET(decal_globals->first_disconnected_decal_index)->previous_decal_index= decal_index;
						}

						decal_globals->first_disconnected_decal_index= first_decal_index;

						decal_set_first_decal_index(cluster_index, layer, NONE);
					}

					decal_index= next_decal_index;
				}
			}
		}
	}

	return;
}

void decals_reconnect_to_structure_bsp(
	void)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 633, global_decal_data);

	if (global_decal_data->valid)
	{
		long decal_index;
		long iteration_count= 0;

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 641, decal_globals);

		decal_index= decal_globals->first_disconnected_decal_index;

		while (decal_index!=NONE)
		{
			struct decal_datum *decal= DECAL_GET(decal_index);
			long next_decal_index= decal->next_decal_index;
			struct location location;

			if (iteration_count++>MAXIMUM_DECALS_PER_MAP)
			{
				error(_error_silent, "### ERROR decals: infinite loop -- tell Bernie!!");
				break;
			}

			match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 660, decal->cluster_index==NONE);
			match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 661,
				decal->layer>=0 && decal->layer<NUMBER_OF_DECAL_LAYERS);

			decal_check(decal_index, FALSE);

			scenario_location_from_point(&location, &decal->position);

			if (location.cluster_index!=NONE)
			{
				if (decal->next_decal_index!=NONE)
				{
					DECAL_GET(decal->next_decal_index)->previous_decal_index= decal->previous_decal_index;
				}

				if (decal->previous_decal_index!=NONE)
				{
					DECAL_GET(decal->previous_decal_index)->next_decal_index= decal->next_decal_index;
				}
				else
				{
					match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 682,
						decal_globals->first_disconnected_decal_index==decal_index);

					decal_globals->first_disconnected_decal_index= decal->next_decal_index;
				}

				decal_reinsert(decal_index, location.cluster_index, decal->layer);
			}

			decal_check(decal_index, FALSE);

			decal_index= next_decal_index;
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (h2/render-accuracy) whether a permanent decal is left out of the light
where it is (decal_new_from_collision): a converted Halo 2 level's decal
that is not one of its lit alpha-blends (h2_level.c marks those with the
shader flags' top bit, DECAL_SHADER_H2_LIT_BIT) - the desktop's alone;
HALO_H2_DECAL_LIGHT_ALL=1, the Vita and its null build: none left out */
static boolean decal_permanent_light_skips(struct decal_definition const *definition)
{
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
	(void)definition;
	return FALSE;
#else
	static int light_all = -1;

	if (light_all < 0)
		light_all = getenv("HALO_H2_DECAL_LIGHT_ALL") && atoi(getenv("HALO_H2_DECAL_LIGHT_ALL"));
	return !light_all && decals_h2_rules && !TEST_FLAG(definition->shader.flags, 15);
#endif
}
#endif

void decal_new_from_collision(
	long decal_definition_index,
	struct collision_result const *collision,
	real_vector3d const *velocity,
	real radius_modifier,
	boolean permanent,
	short forced_sequence_index,
	struct decal_editor_geometry *editor_geometry)
{
	struct collision_bsp *collision_bsp = decal_bsp_get();
	boolean reuse_previous_geometry = FALSE;
	real_matrix4x3 basis;
	real_rectangle2d extent;
	real_rectangle2d sprite_bounds;
	real radius;
	short sequence_index;
	short sprite_index;
	short bitmap_index;

	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2033, collision);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2034, velocity);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2035, decals_enabled);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2037, !editor_geometry);

	while (decal_definition_index!=NONE)
	{
		short surface_queue_read_index = 0;
		short deviant_surface_count = 0;
		struct decal_definition *definition = decal_definition_get(decal_definition_index);
		struct bitmap_group *bitmap_group = bitmap_group_get(definition->shader.map.index);

		/* port: a type the wrap table has (the map's value). A bad one is
		made a scratch in the tag, so it is said once. */
		if (!VALID_INDEX(definition->type, NUMBER_OF_DECAL_TYPES))
		{
			error(
				_error_silent,
				"decal %s has type %d (made a scratch)",
				tag_get_name(decal_definition_index),
				definition->type);
			definition->type = _decal_type_scratch;
		}
		/* port: a decal's bitmap group is a map's: one with no bitmaps (or
		a sprite group with no sequences) has nothing to draw, and its first
		bitmap or sequence was read from no block at all (the map fuzzer's;
		the release builds' block accessor does not check) */
		if (bitmap_group->bitmaps.count <= 0 || !bitmap_group->bitmaps.address ||
			(bitmap_group->type==_bitmap_group_type_sprites &&
			(bitmap_group->sequences.count <= 0 || !bitmap_group->sequences.address)))
		{
			return;
		}

#ifdef HALO_LINUX
		/* (port) Halo 2's overlap rule, each decal of the chain (a refusal
		ends the chain, as 0x17ee20 does on 0x17ef10's false) */
		if (decals_h2_rules && !permanent &&
			!decal_h2_overlap_allows(decal_definition_index, definition,
				decal_object_matrix ? &decal_object_world_point : &collision->point))
		{
			return;
		}
#endif

		if (!reuse_previous_geometry)
		{
			real_vector3d axis_vector;
			real_vector3d tangent;
			real_vector3d bitangent;
			real cosine;
			real sine;

			if (TEST_FLAG(definition->flags, _decal_definition_no_random_rotation_bit) &&
				dot_product3d(&collision->plane.n, velocity) < -_real_epsilon)
			{
				cosine = -1.0f;
				sine = 0.0f;

				if (TEST_FLAG(definition->flags, _decal_definition_SAPIEN_ONLY_snap_to_axis_bit))
				{
					short projection = projection_from_vector3d(velocity);
					real sign = projection_sign_from_vector3d(velocity, projection)
						? 1.0f
						: -1.0f;

					switch (projection)
					{
					case _x:
						set_real_vector3d(&axis_vector, sign, 0.0f, 0.0f);
						break;
					case _y:
						set_real_vector3d(&axis_vector, 0.0f, sign, 0.0f);
						break;
					case _z:
						set_real_vector3d(&axis_vector, 0.0f, 0.0f, sign);
						break;
					default:
						match_vassert("c:\\halo\\SOURCE\\effects\\decals.c", 2120,
							FALSE, "### ERROR unsupported projection dimension");
						break;
					}

					if (dot_product3d(&collision->plane.n, velocity) > 0.0f)
					{
						add_vectors3d(&axis_vector, &collision->plane.n, &axis_vector);
					}
					else
					{
						subtract_vectors3d(&axis_vector, &collision->plane.n, &axis_vector);
					}

					normalize3d(&axis_vector);
					cross_product3d(&collision->plane.n, &axis_vector, &tangent);
					cross_product3d(&collision->plane.n, &tangent, &bitangent);

					if (magnitude_squared3d(&tangent) < _real_epsilon ||
						magnitude_squared3d(&bitangent) < _real_epsilon)
					{
						real reflection_scale = -dot_product3d(velocity, &collision->plane.n);

						axis_vector.i = reflection_scale * collision->plane.n.i + velocity->i;
						axis_vector.j = reflection_scale * collision->plane.n.j + velocity->j;
						axis_vector.k = reflection_scale * collision->plane.n.k + velocity->k;

						projection = projection_from_vector3d(&axis_vector);
						sign = projection_sign_from_vector3d(&axis_vector, projection)
							? 1.0f
							: -1.0f;

						switch (projection)
						{
						case _x:
							set_real_vector3d(&axis_vector, sign, 0.0f, 0.0f);
							break;
						case _y:
							set_real_vector3d(&axis_vector, 0.0f, sign, 0.0f);
							break;
						case _z:
							set_real_vector3d(&axis_vector, 0.0f, 0.0f, sign);
							break;
						default:
							match_vassert("c:\\halo\\SOURCE\\effects\\decals.c", 2152,
								FALSE, "### ERROR unsupported projection dimension");
							break;
						}

						if (dot_product3d(&axis_vector, &collision->plane.n) > 0.0f)
						{
							add_vectors3d(&axis_vector, &collision->plane.n, &axis_vector);
						}
						else
						{
							subtract_vectors3d(&axis_vector, &collision->plane.n, &axis_vector);
						}

						normalize3d(&axis_vector);
						cross_product3d(&collision->plane.n, &axis_vector, &tangent);
						cross_product3d(&collision->plane.n, &tangent, &bitangent);
					}
				}
				else
				{
					cross_product3d(&collision->plane.n, velocity, &tangent);
					cross_product3d(&collision->plane.n, &tangent, &bitangent);
				}
			}
			else
			{
				real angle = real_local_random_range(0.0f, 2.0f * _pi);

				cosine = (real)cos(angle);
				sine = (real)sin(angle);
				perpendicular3d(&collision->plane.n, &tangent);
				cross_product3d(&collision->plane.n, &tangent, &bitangent);
			}

			normalize3d(&tangent);
			normalize3d(&bitangent);

			basis.forward.i = cosine * bitangent.i - tangent.i * sine;
			basis.forward.j = cosine * bitangent.j - tangent.j * sine;
			basis.forward.k = cosine * bitangent.k - tangent.k * sine;
			basis.left.i = tangent.i * cosine + bitangent.i * sine;
			basis.left.j = tangent.j * cosine + bitangent.j * sine;
			basis.left.k = tangent.k * cosine + bitangent.k * sine;
			basis.up = collision->plane.n;
			basis.position = collision->point;

			if (forced_sequence_index==NONE)
			{
				sequence_index = local_random_range(0, (short)bitmap_group->sequences.count);

				if (sequence_index>=bitmap_group->sequences.count)
				{
					error(_error_silent,
						"### DECALS: Bernie doesn't understand how local_random_range() works, don't tell Jason!!");
					sequence_index = (short)(bitmap_group->sequences.count - 1);
				}
			}
			else
			{
				sequence_index = forced_sequence_index;
			}

			sprite_index = 0;

			if (radius_modifier==0.0f)
			{
				radius_modifier = 1.0f;
			}

			radius = real_local_random_range(
				definition->radius_lower_bound,
				definition->radius_upper_bound) * radius_modifier;
		}

		if (bitmap_group->type==_bitmap_group_type_sprites)
		{
			struct bitmap_group_sequence *sequence;
			struct bitmap_group_sprite *sprite;

			/* port: (a forced sequence is the caller's, from the map) */
			if (!VALID_INDEX(sequence_index, bitmap_group->sequences.count))
			{
				return;
			}
			sequence = TAG_BLOCK_GET_ELEMENT(
				&bitmap_group->sequences,
				sequence_index,
				struct bitmap_group_sequence);
			if (!VALID_INDEX(sprite_index, sequence->sprites.count) || !sequence->sprites.address)
			{
				return;
			}
			sprite = TAG_BLOCK_GET_ELEMENT(
				&sequence->sprites,
				sprite_index,
				struct bitmap_group_sprite);

			bitmap_index = sprite->bitmap_index;
			/* port: (the sprite's bitmap is the map's index too) */
			if (!VALID_INDEX(bitmap_index, bitmap_group->bitmaps.count))
			{
				return;
			}
			decal_sprite_get_bounds(
				definition,
				sequence_index,
				0,
				radius,
				&sprite_bounds,
				&extent);
		}
		else
		{
			real aspect = 1.0f;

			bitmap_index = 0;
			if (TEST_FLAG(definition->flags, _decal_definition_preserve_aspect_bit))
			{
				struct bitmap_data *bitmap = TAG_BLOCK_GET_ELEMENT(
					&bitmap_group->bitmaps,
					0,
					struct bitmap_data);

				aspect = (real)bitmap->height / (real)bitmap->width;
			}

			extent.x0 = -radius;
			extent.x1 = radius;
			extent.y0 = -(aspect * radius);
			extent.y1 = aspect * radius;
			sprite_bounds.x0 = sprite_bounds.y0 = 0.0f;
			sprite_bounds.x1 = sprite_bounds.y1 = 1.0f;
		}

		if (!permanent)
		{
#ifdef HALO_LINUX
			/* port: the bitmap asked for, but the decal made whether or not
			the texture cache has it yet (Chupathingy b1e96de0b, OpenH1
			8b556bfc). The Xbox left the decal out until its bitmap was in;
			what the cache holds is the cache file thread's and the render's,
			by the clock, the machine's load and what was drawn, and a decal
			left out in one run and made in another moved every local random
			number the tick draws after it - the particles, contrails and
			effects of the same tick, the objects later (two runs of one
			gxm-null build apart at Zanzibar's tick 46 under load). Drawing
			it loads its bitmap (rasterizer_set_texture) */
			_texture_cache_bitmap_get_hardware_format(
				TAG_BLOCK_GET_ELEMENT(&bitmap_group->bitmaps, bitmap_index, struct bitmap_data),
				FALSE,
				TRUE);
#else
			if (!_texture_cache_bitmap_get_hardware_format(
				TAG_BLOCK_GET_ELEMENT(&bitmap_group->bitmaps, bitmap_index, struct bitmap_data),
				FALSE,
				TRUE))
			{
				return;
			}
#endif
		}

		{
			struct decal_projection projection;
			long surface_queue[MAXIMUM_DECAL_SURFACE_QUEUE_SIZE];
			long deviant_surface_list[MAXIMUM_DECAL_SURFACE_QUEUE_SIZE];
			long deviant_surface_bunch[MAXIMUM_DECAL_SURFACE_QUEUE_SIZE];
			struct decal_render_vertex render_vertices[MAXIMUM_DECAL_VERTICES];
			short surface_queue_write_index;
			real_rectangle3d normal_bounds;

			decal_projection_create(&basis, &extent, &projection);
			normal_bounds.x0 = basis.up.i;
			normal_bounds.x1 = basis.up.i;
			normal_bounds.y0 = basis.up.j;
			normal_bounds.y1 = basis.up.j;
			normal_bounds.z0 = basis.up.k;
			normal_bounds.z1 = basis.up.k;
			decal_geometry.decal_surface_count = 0;
			decal_geometry.decal_vertex_count = 0;
			surface_queue[0] = collision->surface_index;
			surface_queue_write_index = 1;

			while (surface_queue_read_index<surface_queue_write_index)
			{
				match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2353,
					surface_queue_read_index<MAXIMUM_DECAL_SURFACE_QUEUE_SIZE);
				match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2354,
					surface_queue_write_index<=MAXIMUM_DECAL_SURFACE_QUEUE_SIZE);

				decal_clip_to_surface(
					&decal_geometry,
					&projection,
					surface_queue[surface_queue_read_index++],
					TRUE,
					radius,
					definition->type,
					surface_queue,
					&surface_queue_write_index,
					deviant_surface_list,
					&deviant_surface_count);
			}

			if (decal_wrap_parameters[definition->type].wrap && deviant_surface_count>0)
			{
				short remaining_deviant_surface_count = deviant_surface_count;

				while (remaining_deviant_surface_count>0)
				{
					short deviant_surface_bunch_size = 0;
					short deviant_surface_index;

					for (deviant_surface_index = 0;
						!deviant_surface_bunch_size && deviant_surface_index<deviant_surface_count;
						deviant_surface_index++)
					{
						long deviant_surface = deviant_surface_list[deviant_surface_index];

						if (deviant_surface!=NONE)
						{
							struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(
								&collision_bsp->surfaces,
								deviant_surface,
								struct collision_surface);
							real_plane3d surface_plane;
							short next_deviant_surface_index;

							bsp3d_get_plane_from_designator(
								&collision_bsp->bsp3d,
								surface->plane_designator,
								&surface_plane);

							match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2399,
								deviant_surface_bunch_size<MAXIMUM_DECAL_SURFACE_QUEUE_SIZE);
							deviant_surface_bunch[deviant_surface_bunch_size++] = deviant_surface;
							deviant_surface_list[deviant_surface_index] = NONE;

							for (next_deviant_surface_index = (short)(deviant_surface_index + 1);
								next_deviant_surface_index<deviant_surface_count;
								next_deviant_surface_index++)
							{
								long next_deviant_surface = deviant_surface_list[next_deviant_surface_index];

								if (next_deviant_surface!=NONE)
								{
									struct collision_surface *next_surface = TAG_BLOCK_GET_ELEMENT(
										&collision_bsp->surfaces,
										next_deviant_surface,
										struct collision_surface);
									real_plane3d next_surface_plane;
									real angle;

									bsp3d_get_plane_from_designator(
										&collision_bsp->bsp3d,
										next_surface->plane_designator,
										&next_surface_plane);

									angle = angle_between_normals3d(&surface_plane.n, &next_surface_plane.n);
									if (angle<=DEGREES_TO_RADIANS(decal_wrap_parameters[definition->type].minimum_wrap_angle)
#ifdef HALO_LINUX
										/* (port) Halo 2's (0x17fd20): and each within radius x
										0.05 of the other's plane */
										&& (!decals_h2_rules ||
											(decal_h2_surface_plane_distance(collision_bsp, next_deviant_surface, &surface_plane) < radius * DECAL_H2_SURFACE_REACH &&
											decal_h2_surface_plane_distance(collision_bsp, deviant_surface, &next_surface_plane) < radius * DECAL_H2_SURFACE_REACH))
#endif
										)
									{
										match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2422,
											deviant_surface_bunch_size<MAXIMUM_DECAL_SURFACE_QUEUE_SIZE);
										deviant_surface_bunch[deviant_surface_bunch_size++] = next_deviant_surface;
										deviant_surface_list[next_deviant_surface_index] = NONE;
									}
								}
							}

							{
								long closest_surface_index = NONE;
								real closest_minimum_distance;
								real closest_maximum_distance;
								real_plane3d closest_surface_plane;
								real_point3d closest_edge_start;
								real_point3d closest_edge_end;
								short bunch_index;

								for (bunch_index = 0;
									bunch_index<deviant_surface_bunch_size;
									bunch_index++)
								{
									long bunch_surface_index = deviant_surface_bunch[bunch_index];
									struct collision_surface *bunch_surface = TAG_BLOCK_GET_ELEMENT(
										&collision_bsp->surfaces,
										bunch_surface_index,
										struct collision_surface);
									long edge_index = bunch_surface->first_edge_index;
									short edge_count = 0;

									do
									{
										struct collision_edge *edge;
										boolean surface_on_right;
										struct collision_vertex *edge_start;
										struct collision_vertex *edge_end;
										real minimum_distance;
										real maximum_distance;

										/* port: (as in decal_clip_to_surface: the deviant
										surfaces' rings all closed there) */
										if (!collision_surface_edge_ring_continues(collision_bsp, edge_index, edge_count++) ||
											!decal_collision_edge_vertices_valid(collision_bsp, edge_index))
										{
											break;
										}
										edge = TAG_BLOCK_GET_ELEMENT(
											&collision_bsp->edges,
											edge_index,
											struct collision_edge);
										surface_on_right = edge->surface_indices[1]==bunch_surface_index;
										edge_start = TAG_BLOCK_GET_ELEMENT(
											&collision_bsp->vertices,
											edge->vertex_indices[!surface_on_right],
											struct collision_vertex);
										edge_end = TAG_BLOCK_GET_ELEMENT(
											&collision_bsp->vertices,
											edge->vertex_indices[surface_on_right],
											struct collision_vertex);
										minimum_distance = (real)fabs(plane3d_distance_to_point(&projection.plane, &edge_start->point));
										maximum_distance = (real)fabs(plane3d_distance_to_point(&projection.plane, &edge_end->point));

										if (minimum_distance>maximum_distance)
										{
											real swap_distance = minimum_distance;

											minimum_distance = maximum_distance;
											maximum_distance = swap_distance;
										}

										if (closest_surface_index==NONE ||
											(minimum_distance<=closest_minimum_distance &&
											 maximum_distance<=closest_maximum_distance))
										{
											bsp3d_get_plane_from_designator(
												&collision_bsp->bsp3d,
												bunch_surface->plane_designator,
												&closest_surface_plane);
											closest_minimum_distance = minimum_distance;
											closest_maximum_distance = maximum_distance;
											closest_edge_start = edge_start->point;
											closest_edge_end = edge_end->point;
											closest_surface_index = bunch_surface_index;
										}

										edge_index = edge->edge_indices[surface_on_right];
									}
									while (edge_index!=bunch_surface->first_edge_index);
								}

								match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2493,
									closest_surface_index!=NONE);

								{
									struct decal_projection wrapped_projection;
									real_vector3d edge_axis;

									vector_from_points3d(&closest_edge_start, &closest_edge_end, &edge_axis);

									if (normalize3d(&edge_axis) > 0.0f)
									{
										real sign = triple_product3d(
											&closest_surface_plane.n,
											&projection.plane.n,
											&edge_axis) < 0.0f ? 1.0f : -1.0f;
										real angle;
										real_matrix4x3 rotation;
										real_matrix4x3 wrapped_basis;

										angle = angle_between_normals3d(
											&closest_surface_plane.n,
											&projection.plane.n) * sign;
										matrix4x3_rotation_from_axis_and_angle(
											&rotation,
											&edge_axis,
											(real)sin(angle),
											(real)cos(angle));

										wrapped_basis.position.x = basis.position.x - closest_edge_start.x;
										wrapped_basis.position.y = basis.position.y - closest_edge_start.y;
										wrapped_basis.position.z = basis.position.z - closest_edge_start.z;
										matrix4x3_transform_point(&rotation, &wrapped_basis.position, &wrapped_basis.position);
										matrix4x3_transform_normal(&rotation, &basis.forward, &wrapped_basis.forward);
										matrix4x3_transform_normal(&rotation, &basis.left, &wrapped_basis.left);
										matrix4x3_transform_normal(&rotation, &basis.up, &wrapped_basis.up);
										wrapped_basis.scale = 1.0f;
										wrapped_basis.position.x += closest_edge_start.x;
										wrapped_basis.position.y += closest_edge_start.y;
										wrapped_basis.position.z += closest_edge_start.z;

										decal_projection_create(&wrapped_basis, &extent, &wrapped_projection);
										normal_bounds.x0 = MIN(wrapped_basis.up.i, normal_bounds.x0);
										normal_bounds.x1 = MAX(wrapped_basis.up.i, normal_bounds.x1);
										normal_bounds.y0 = MIN(wrapped_basis.up.j, normal_bounds.y0);
										normal_bounds.y1 = MAX(wrapped_basis.up.j, normal_bounds.y1);
										normal_bounds.z0 = MIN(wrapped_basis.up.k, normal_bounds.z0);
										normal_bounds.z1 = MAX(wrapped_basis.up.k, normal_bounds.z1);
									}
									else
									{
										error(_error_silent,
											"### ERROR: decals: failed to wrap decal around edge -- tell Bernie!!");
										wrapped_projection = projection;
									}

									for (bunch_index = 0;
										bunch_index<deviant_surface_bunch_size;
										bunch_index++)
									{
										decal_clip_to_surface(
											&decal_geometry,
											&wrapped_projection,
											deviant_surface_bunch[bunch_index],
											FALSE,
											radius,
											definition->type,
											NULL,
											NULL,
											NULL,
											NULL);
									}
								}
							}

							remaining_deviant_surface_count -= deviant_surface_bunch_size;
						}
					}
				}
			}

#ifdef HALO_LINUX
			/* (port) a Halo 2 level's world read from the map: the decal laid on
			its render faces, as Halo 2 lays it (decal_geometry_onto_world) */
			if (decals_h2_rules && !decal_object_matrix && !editor_geometry && decal_geometry.decal_surface_count > 0)
			{
				extern boolean h2_world_active(void);
				static int on_collision = -1;

				if (on_collision < 0)
					on_collision = getenv("HALO_H2_DECALS_ON_COLLISION") && atoi(getenv("HALO_H2_DECALS_ON_COLLISION"));
				if (!on_collision && h2_world_active())
				{
					unsigned long long started = decal_world_time_us();
					short before = decal_geometry.decal_surface_count;
					boolean laid = decal_geometry_onto_world(&decal_geometry, &basis.position,
						(real)sqrt(MAX(extent.x1 - extent.x0, extent.y1 - extent.y0) * MAX(extent.x1 - extent.x0, extent.y1 - extent.y0) * 0.5f) +
							radius);

					if (decals_h2_log)
						platform_log("h2 decals: %s laid on the world's faces: %s, %d collision polygons -> %d pieces (%d vertices) of %ld "
							"triangles near (%ld more not taken; %ld visited) in %.2f ms", decal_h2_short_name(decal_definition_index),
							laid ? "yes" : "no faces there", (int)before, (int)decal_geometry.decal_surface_count,
							(int)decal_geometry.decal_vertex_count, decal_world_triangles.count, decal_world_triangles.dropped,
							decal_world_triangles.visited, (double)(decal_world_time_us() - started) / 1000.0);
				}
				/* (HALO_H2_DECAL_GAP=1, a check: each vertex's distance to the
				nearest world face under it) */
				if (HALO_ENV_ONCE("HALO_H2_DECAL_GAP") && h2_world_active())
					decal_world_gap_report(&decal_geometry, &basis.position, decal_definition_index);
			}
#endif
			if (decal_geometry.decal_surface_count<=0 || decal_geometry.decal_vertex_count<=0)
			{
#ifdef HALO_LINUX
				if (decals_h2_log)
				{
					struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(&collision_bsp->surfaces, collision->surface_index, struct collision_surface);
					real_plane3d surface_plane;

					bsp3d_get_plane_from_designator(&collision_bsp->bsp3d, surface->plane_designator, &surface_plane);
					platform_log("h2 decals: %s clipped to nothing on surface %ld (flags %x, %ld surfaces): its plane %.2f %.2f %.2f vs the hit's %.2f %.2f %.2f (%.0f deg), hit %.2f %.2f %.2f",
						decal_h2_short_name(decal_definition_index), collision->surface_index, surface->flags, collision_bsp->surfaces.count,
						surface_plane.n.i, surface_plane.n.j, surface_plane.n.k, collision->plane.n.i, collision->plane.n.j, collision->plane.n.k,
						RADIANS_TO_DEGREES(angle_between_normals3d(&surface_plane.n, &collision->plane.n)),
						collision->point.x, collision->point.y, collision->point.z);
				}
#endif
				return;
			}

			{
				real_vector3d offset = { 0.0f, 0.0f, 0.0f };
				short decal_quad_count = 0;
				short decal_surface_index;
				long cache_size;
				long cache_index;

				if (normal_bounds.x1 - normal_bounds.x0<=0.5f &&
					normal_bounds.y1 - normal_bounds.y0<=0.5f &&
					normal_bounds.z1 - normal_bounds.z0<=0.5f)
				{
					offset.i = normal_bounds.x0 + normal_bounds.x1;
					offset.j = normal_bounds.y0 + normal_bounds.y1;
					offset.k = normal_bounds.z0 + normal_bounds.z1;
					normalize3d(&offset);
					scale_vector3d(&offset, rasterizer_debug_options.zoffset, &offset);
				}

				for (decal_surface_index = 0;
					decal_surface_index<decal_geometry.decal_surface_count;
					decal_surface_index++)
				{
					match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2650,
						decal_geometry.decal_surface_vertex_counts[decal_surface_index]>=NUMBER_OF_VERTICES_PER_TRIANGLE);
					decal_quad_count += (short)((decal_geometry.decal_surface_vertex_counts[decal_surface_index] - 1) / 2);
				}

				cache_size = decal_quad_count * sizeof(struct decal_quad);
				cache_index = rasterizer_decal_vertices_new(cache_size);

				if (cache_index!=NONE)
				{
					long decal_index = decal_insert(
						cache_index,
#ifdef HALO_LINUX
						decal_object_matrix ? decal_object_cluster : collision->location.cluster_index,
#else
						collision->location.cluster_index,
#endif
						definition->layer,
						NONE,
						permanent);

					if (decal_index!=NONE)
					{
						struct decal_datum *decal = DECAL_GET(decal_index);
						struct decal_quad *quads = rasterizer_decal_vertices_lock(
							(short)cache_index,
							cache_size);

						if (quads)
						{
							short decal_vertex_index;

							for (decal_vertex_index = 0;
								decal_vertex_index<decal_geometry.decal_vertex_count;
								decal_vertex_index++)
							{
								struct decal_vertex *decal_vertex =
									&decal_geometry.decal_vertices[decal_vertex_index];
								real_point2d texcoord;
								long u;
								long v;

								texcoord.x = PIN((sprite_bounds.x1 - sprite_bounds.x0) * decal_vertex->texcoord.x + sprite_bounds.x0, 0.0f, 1.0f);
								texcoord.y = PIN((sprite_bounds.y1 - sprite_bounds.y0) * decal_vertex->texcoord.y + sprite_bounds.y0, 0.0f, 1.0f);
								u = fast_ftol((real)floor(PIN(texcoord.x * 32768.0f, 0.0f, 32767.0f) + 0.5f));
								v = fast_ftol((real)floor(PIN(texcoord.y * 32768.0f, 0.0f, 32767.0f) + 0.5f));

								match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2696,
									(u&0x8000)==0 && (v&0x8000)==0);

								render_vertices[decal_vertex_index].texcoord[0] = (short)u;
								render_vertices[decal_vertex_index].texcoord[1] = (short)v;
#ifdef HALO_LINUX
								/* (port) an instance's decal: clipped in its node's
								space, drawn in the world's */
								if (decal_object_matrix)
								{
									real_point3d world, lifted = decal_vertex->position;

									if (decal_object_lift != 0.0f)
									{
										lifted.x += collision->plane.n.i * decal_object_lift;
										lifted.y += collision->plane.n.j * decal_object_lift;
										lifted.z += collision->plane.n.k * decal_object_lift;
									}
									matrix4x3_transform_point(decal_object_matrix, &lifted, &world);
									render_vertices[decal_vertex_index].position.x = offset.i + world.x;
									render_vertices[decal_vertex_index].position.y = offset.j + world.y;
									render_vertices[decal_vertex_index].position.z = offset.k + world.z;
									continue;
								}
#endif
								render_vertices[decal_vertex_index].position.x = offset.i + decal_vertex->position.x;
								render_vertices[decal_vertex_index].position.y = offset.j + decal_vertex->position.y;
								render_vertices[decal_vertex_index].position.z = offset.k + decal_vertex->position.z;
							}

#ifdef HALO_LINUX
							decal->position = decal_object_matrix ? decal_object_world_point : collision->point;
							if (decal_object_matrix)
								SET_FLAG(decal->flags, _decal_h2_instance_bit, TRUE);
							decal_last_placed = TRUE;
							if (decals_h2_log && decal_object_matrix)
							{
								real farthest = 0.0f;

								for (decal_vertex_index = 0; decal_vertex_index < decal_geometry.decal_vertex_count; decal_vertex_index++)
								{
									real d = distance_squared3d(&render_vertices[decal_vertex_index].position, &decal_object_world_point);

									if (d > farthest)
										farthest = d;
								}
								platform_log("h2 decals: %s on the instance: %d vertices, %d quads, the farthest %.2f from the hit; first %.2f %.2f %.2f; node at %.2f %.2f %.2f scale %.2f",
									decal_h2_short_name(decal_definition_index), decal_geometry.decal_vertex_count, decal_quad_count, (double)sqrt(farthest),
									render_vertices[0].position.x, render_vertices[0].position.y, render_vertices[0].position.z,
									decal_object_matrix->position.x, decal_object_matrix->position.y, decal_object_matrix->position.z, decal_object_matrix->scale);
							}
							if (decals_h2_log && decal_geometry.decal_vertex_count >= 4)
							{
								/* (the polygons' area, against the extent's: a ring walked
								out of order gives slivers) */
								real area = 0.0f;
								short base = 0, s, k;

								for (s = 0; s < decal_geometry.decal_surface_count; s++)
								{
									short count = decal_geometry.decal_surface_vertex_counts[s];
									real_vector3d sum = { 0.0f, 0.0f, 0.0f };

									for (k = 1; k + 1 < count; k++)
									{
										real_vector3d a, b, c;

										vector_from_points3d(&render_vertices[base].position, &render_vertices[base + k].position, &a);
										vector_from_points3d(&render_vertices[base].position, &render_vertices[base + k + 1].position, &b);
										cross_product3d(&a, &b, &c);
										add_vectors3d(&sum, &c, &sum);
									}
									area += 0.5f * magnitude3d(&sum);
									base += count;
								}
								platform_log("h2 decals: %s %s texcoords %d,%d %d,%d %d,%d %d,%d sprite %.2f..%.2f %.2f..%.2f extent %.2f..%.2f %.2f..%.2f, %d surfaces of area %.3f (the extent's %.3f)",
									decal_h2_short_name(decal_definition_index), decal_object_matrix ? "instance" : "structure",
									render_vertices[0].texcoord[0], render_vertices[0].texcoord[1], render_vertices[1].texcoord[0], render_vertices[1].texcoord[1],
									render_vertices[2].texcoord[0], render_vertices[2].texcoord[1], render_vertices[3].texcoord[0], render_vertices[3].texcoord[1],
									sprite_bounds.x0, sprite_bounds.x1, sprite_bounds.y0, sprite_bounds.y1, extent.x0, extent.x1, extent.y0, extent.y1,
									decal_geometry.decal_surface_count, area, (extent.x1 - extent.x0) * (extent.y1 - extent.y0));
							}
#else
							decal->position = collision->point;
#endif
#ifdef HALO_LINUX
							decals_placed++;
#endif
							decal->creation_time = game_time_get();
							decal->sequence_index = (byte)sequence_index;
							decal->sprite_index = 0;
							decal->bitmap_index = (byte)bitmap_index;
							decal->lifetime = real_local_random_range(
								definition->lifetime_lower_bound,
								definition->lifetime_upper_bound);
							decal->decay_time = real_local_random_range(
								definition->decay_time_lower_bound,
								definition->decay_time_upper_bound);
							decal->definition_index = decal_definition_index;
							decal->quad_count = decal_quad_count;

							{
								real intensity = real_local_random_range(
									definition->intensity_lower_bound,
									definition->intensity_upper_bound);
								real_rgb_color color;
								real interpolation = real_local_random_range(0.0f, 1.0f);

								rgb_colors_interpolate(
									&color,
									(definition->flags >> _decal_definition_color_interpolate_in_hsv_bit) & 3,
									&definition->color_lower_bound,
									&definition->color_upper_bound,
									interpolation);
#ifdef HALO_LINUX
								/* (port) a converted Halo 2 level's own decal in
								the light where it is (structure_runtime_decals.c) */
								/* (h2/render-accuracy) only a lit one: Halo 2
								samples the light for its two lit alpha-blend
								layers alone (halo2-decomp unknown_180d80.cpp
								0x180d80: function_d47d0 when the decal's layer,
								tag +4, is 0 or 1); its double multiply,
								multiply, max and add decals keep their colour
								bounds as they are. Darkened by the light, a
								double multiply's colour pulled its texture to
								the neutral grey (rasterizer_xbox_decals.c's
								combiner: lerp(0.5, map, colour)) - Cairo's
								large_scorch on q2_0's floor drew nothing.
								The desktop's alone; HALO_H2_DECAL_LIGHT_ALL=1
								every permanent decal lit, as before, which the
								Vita and its null build keep */
								if (permanent && decal_permanent_light && !decal_permanent_light_skips(definition))
								{
									color.red *= decal_permanent_light->red;
									color.green *= decal_permanent_light->green;
									color.blue *= decal_permanent_light->blue;
								}
#endif
								decal->color = real_a_rgb_color_to_pixel32(intensity, &color);
								decal->intensity = 255;
							}

							{
								struct decal_quad *quad = quads;
								short quad_index = 0;
								short decal_surface_vertex_base = 0;

								for (decal_surface_index = 0;
									decal_surface_index<decal_geometry.decal_surface_count;
									decal_surface_index++)
								{
									short decal_surface_vertex_count =
										decal_geometry.decal_surface_vertex_counts[decal_surface_index];
									short decal_surface_vertex_index;

									match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2744,
										decal_surface_vertex_count>=NUMBER_OF_VERTICES_PER_TRIANGLE);

#ifdef HALO_LINUX
									/* (port) an instance's decal: its polygon wound the
									way the structure's are (the collision edge rings of
									h2_level.c's instance collision models may run the
									other way, and a mirroring node turns them inside out):
									the polygon's normal from its world vertices against the
									hit's world normal; opposite, the quads are reversed */
									decal_object_mirrored = FALSE;
									if (decal_object_matrix || (decals_h2_log && decal_surface_index == 0))
									{
										struct decal_render_vertex const *v = &render_vertices[decal_surface_vertex_base];
										real_vector3d a, b, n;
										real sign;

										vector_from_points3d(&v[0].position, &v[1].position, &a);
										vector_from_points3d(&v[0].position, &v[2].position, &b);
										cross_product3d(&a, &b, &n);
										sign = dot_product3d(&n, decal_object_matrix ? &decal_object_world_plane.n : &collision->plane.n);
										if (decal_object_matrix)
											decal_object_mirrored = decal_object_winding_flip ? sign > 0.0f : sign < 0.0f;
										if (decals_h2_log && decal_surface_index == 0)
											platform_log("h2 decals: %s %s polygon winding %s its normal%s", decal_h2_short_name(decal_definition_index),
												decal_object_matrix ? "instance" : "structure", sign < 0.0f ? "against" : "with",
												decal_object_mirrored ? " (reversed)" : "");
									}
#endif
									for (decal_surface_vertex_index = 1;
										decal_surface_vertex_index + 1<decal_surface_vertex_count;
										decal_surface_vertex_index += 2)
									{
										match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2748,
											decal_surface_vertex_index+1<decal_surface_vertex_count);

										quad->vertices[0] = render_vertices[decal_surface_vertex_base];
										quad->vertices[1] = render_vertices[decal_surface_vertex_base + decal_surface_vertex_index];
										quad->vertices[2] = render_vertices[decal_surface_vertex_base + decal_surface_vertex_index + 1];
										quad->vertices[3] = render_vertices[(decal_surface_vertex_index + 2>=decal_surface_vertex_count)
											? decal_surface_vertex_base
											: decal_surface_vertex_base + decal_surface_vertex_index + 2];
#ifdef HALO_LINUX
										/* (port) an instance placed mirrored (its matrix of a
										negative determinant) turns the quads inside out: wound
										back, or the rasterizer's culling drops them */
										if (decal_object_matrix && decal_object_mirrored)
										{
											struct decal_render_vertex swapped = quad->vertices[1];

											quad->vertices[1] = quad->vertices[3];
											quad->vertices[3] = swapped;
										}
#endif
										quad++;
										quad_index++;
									}

									decal_surface_vertex_base += decal_surface_vertex_count;
								}

								match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 2764,
									quad_index==decal_quad_count);
							}

							rasterizer_decal_vertices_unlock();
							reuse_previous_geometry = TEST_FLAG(
								definition->flags,
								_decal_definition_geometry_inherited_by_next_decal_in_chain_bit);
							decal_definition_index = definition->next_decal_in_chain.index;
						}
						else
						{
							rasterizer_decal_vertices_delete(cache_index);
							if (debug_decals)
							{
								error(_error_silent, "### WTF decals: failed to lock vertices");
							}
							return;
						}
					}
					else
					{
						rasterizer_decal_vertices_delete(cache_index);
						if (debug_decals)
						{
							error(_error_silent,
								"### WTF decals: failed to insert decal (locked=%d, permanent=%d)",
								decal_globals->locked_count,
								decal_globals->permanent_count);
						}
						return;
					}
				}
				else
				{
					if (debug_decals)
					{
						error(_error_silent,
							"### WTF decals: failed to allocate vertices (locked=%d, permanent=%d)",
							decal_globals->locked_count,
							decal_globals->permanent_count);
					}
					return;
				}
			}
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (port) HALO_DECAL_MIN_PIXELS=n (0, the default: off): a decal that would
be less than n pixels across from every local player's view is not made -
the bullet holes and scorches of a battle far off, each a collision ray, a
clip against the surface and an allocation in the decal cache, whose search
walks every decal in it (in a Custom Edition AI war, a fifth of the tick on
x86). Its largest radius in its chain counts, and the view nearest it
(view_distance.c). Decals are this machine's alone (the local random seed;
nothing of them is sent), so only the picture changes: the marks of a
distant fight are missing when the player gets there. Permanent decals
(the level's own) are always made. */
static boolean decal_too_small_to_see(
	long decal_definition_index,
	real_point3d const *origin,
	real radius_modifier)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen;
	static long minimum_pixels = -1;
	static long made, skipped, report_time;
	real radius = 0.0f;
	real across;
	short chain;
	boolean result;

	if (minimum_pixels < 0 || settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_DECAL_MIN_PIXELS");

		settings_seen = halo_settings_generation;
		minimum_pixels = setting ? atol(setting) : 0;
	}
	if (minimum_pixels <= 0)
		return FALSE;
	for (chain = 0; chain < 8 && decal_definition_index != NONE; chain++)
	{
		struct decal_definition *definition = decal_definition_get(decal_definition_index);

		if (definition->radius_upper_bound > radius)
			radius = definition->radius_upper_bound;
		decal_definition_index = definition->next_decal_in_chain.index;
	}
	if (radius_modifier > 0.0f)
		radius *= radius_modifier;
	/* (pixels across = 2 r K / d, compared squared) */
	across = 2.0f * radius * HALO_VIEW_PIXELS_PER_UNIT_AT_UNIT_DISTANCE;
	result = across * across < (real)(minimum_pixels * minimum_pixels) * halo_view_distance_squared(origin);
	if (result)
		skipped++;
	else
		made++;
	/* (HALO_TICK_PROFILE: how many, every 300 ticks) */
	if (game_time_get() - report_time >= 300 || game_time_get() < report_time)
	{
		static int report = -1;

		if (report < 0)
			report = getenv("HALO_TICK_PROFILE") && atoi(getenv("HALO_TICK_PROFILE"));
		if (report && (made || skipped))
			platform_log("decals: %ld made, %ld too small to see (HALO_DECAL_MIN_PIXELS %ld)", made, skipped, minimum_pixels);
		made = skipped = 0;
		report_time = game_time_get();
	}
	return result;
}
#endif

#ifdef HALO_LINUX
/* (port) a decal tag's name without its folders, for the log */
static char const *decal_h2_short_name(
	long definition_index)
{
	char const *name = definition_index != NONE ? tag_get_name(definition_index) : NULL;
	char const *slash = name ? strrchr(name, '\\') : NULL;

	return slash ? slash + 1 : name ? name : "?";
}

/* Halo 2's overlap rule (halo2-decomp unknown_17d9a0.cpp, 0x17ef10): of the
24 recent placements, those of this definition, unexpired, within maximum
radius x rejection + their recorded radius; `limit` of them refuse this one.
Otherwise it is recorded in an empty or expired slot, or the oldest. FALSE
refuses the decal. */
static boolean decal_h2_overlap_allows(
	long definition_index,
	struct decal_definition const *definition,
	real_point3d const *position)
{
	real scale = definition->h2_overlap_scale;
	real now, radius;
	long count = 0, chosen = NONE;
	unsigned long oldest = 0;
	short i;

	if (definition->h2_overlap_limit <= 0)
		return TRUE;
	if (scale == 0.0f)
		scale = 1.0f;
	now = game_time_get() * seconds_per_tick;
	radius = definition->radius_upper_bound * scale;
	for (i = 0; i < H2_DECAL_RECENT_COUNT; i++)
	{
		struct decal_recent const *e = &decal_recent[i];
		real distance;

		if (e->definition_index != definition_index || e->radius <= 0.0f || (e->expires != 0.0f && e->expires <= now))
			continue;
		distance = radius + e->radius;
		if (distance * distance >= distance_squared3d(position, &e->position) && ++count >= definition->h2_overlap_limit)
		{
			if (decals_h2_log)
				platform_log("h2 decals: %s refused at %.2f %.2f %.2f: %ld of its kind within %.2f (limit %d)",
					decal_h2_short_name(definition_index), position->x, position->y, position->z, count, distance, definition->h2_overlap_limit);
			return FALSE;
		}
	}
	for (i = 0; i < H2_DECAL_RECENT_COUNT; i++)
	{
		struct decal_recent const *e = &decal_recent[i];

		if (e->definition_index == NONE || (e->expires > 0.0f && now > e->expires))
		{
			chosen = i;
			break;
		}
		if (e->frame <= oldest || !oldest)
		{
			chosen = i;
			oldest = e->frame;
		}
	}
	if (chosen != NONE)
	{
		struct decal_recent *e = &decal_recent[chosen];

		e->definition_index = definition_index;
		e->position = *position;
		e->radius = radius;
		e->expires = definition->lifetime_upper_bound != 0.0f ? definition->lifetime_upper_bound + now : 0.0f;
		e->frame = (unsigned long)game_time_get();
	}
	return TRUE;
}

/* whether an object is one of a Halo 2 level's instanced geometry pieces
(h2_level.c: sceneries and machines named "h2\instances\N") */
static boolean decal_h2_object_is_instance(
	long object_index)
{
	struct object_datum *object = object_try_and_get(object_index);
	char const *name;

	if (!object || (object->object.type != _object_type_scenery && object->object.type != _object_type_machine))
		return FALSE;
	name = object->definition_index != NONE ? tag_get_name(object->definition_index) : NULL;
	return name && !strncmp(name, "h2\\instances\\", 13);
}

/* (whether decal_h2_new is placing a level's own permanent decal - its
runtime decals: structure_runtime_decals.c) */
static boolean decal_h2_permanent = FALSE;

/* a decal on an instance (Halo 2's type 3 placement): the collision carried
into the node's space, the decal clipped against that node's collision BSP
there, its vertices carried back to the world */
static void decal_h2_new_on_instance(
	long definition_index,
	struct collision_result const *collision,
	real_vector3d const *velocity,
	real radius_modifier,
	short forced_sequence_index,
	char const *how)
{
	struct collision_model_instance instance;
	struct collision_node const *node;
	struct collision_bsp const *bsp;
	real_matrix4x3 const *matrix;
	struct collision_result local;
	real_vector3d local_velocity;
	short cluster = collision->location.cluster_index;

	if (!collision_model_instance_new(&instance, collision->object_index) || !instance.model || !instance.matrices ||
		!VALID_INDEX(collision->node_index, instance.node_count) || !VALID_INDEX(collision->node_index, instance.model->nodes.count))
	{
		return;
	}
	node = TAG_BLOCK_GET_ELEMENT(&instance.model->nodes, collision->node_index, struct collision_node);
	if (!VALID_INDEX(collision->bsp_index, node->bsps.count))
		return;
	bsp = TAG_BLOCK_GET_ELEMENT(&node->bsps, collision->bsp_index, struct collision_bsp);
	if (!collision_bsp_valid_surface_index((struct collision_bsp *)bsp, collision->surface_index))
		return;
	if (cluster == NONE)
	{
		struct location location;

		scenario_location_from_point(&location, &collision->point);
		cluster = location.cluster_index;
	}
	if (!VALID_INDEX(cluster, MAXIMUM_CLUSTERS_PER_STRUCTURE))
		return;
	matrix = &instance.matrices[collision->node_index];
	{
		real_vector3d cross;

		cross_product3d(&matrix->forward, &matrix->left, &cross);
		decal_object_mirrored = dot_product3d(&cross, &matrix->up) * matrix->scale < 0.0f;
	}
	local = *collision;
	matrix4x3_inverse_transform_point(matrix, &collision->point, &local.point);
	matrix4x3_inverse_transform_plane(matrix, &collision->plane, &local.plane);
	matrix4x3_inverse_transform_vector(matrix, velocity, &local_velocity);
	decal_object_bsp = bsp;
	decal_object_matrix = matrix;
	decal_object_cluster = cluster;
	decal_object_world_point = collision->point;
	decal_object_world_plane = collision->plane;
	decal_last_placed = FALSE;
	decal_new_from_collision(definition_index, &local, &local_velocity, radius_modifier, decal_h2_permanent, forced_sequence_index, NULL);
	decal_object_bsp = NULL;
	decal_object_matrix = NULL;
	decal_object_cluster = NONE;
	if (decals_h2_log)
		platform_log("h2 decals: %s %s %s (%s%s) at %.2f %.2f %.2f, node %d bsp %d surface %ld, cluster %d",
			decal_h2_short_name(definition_index), decal_last_placed ? "on" : "NOT on", how,
			tag_get_name(object_get(collision->object_index)->definition_index), decal_object_mirrored ? ", mirrored" : "",
			collision->point.x, collision->point.y, collision->point.z, collision->node_index, collision->bsp_index,
			collision->surface_index, cluster);
}

/* a Halo 2 level's decal (halo2-decomp unknown_17d9a0.cpp 0x17e670, the
rules at decals_h2_rules): on the structure, or on an instance in its own
space; through objects; a large one on the instances near its landing, or on
the structure about an instance landing */
static void decal_h2_new(
	long definition_index,
	real_point3d const *origin,
	real_vector3d const *velocity,
	real radius_modifier,
	short forced_sequence_index)
{
	struct decal_definition *definition = decal_definition_get(definition_index);
	unsigned long const flags = FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_structure_bit) |
		FLAG(_collision_test_media_bit) | FLAG(_collision_test_try_to_keep_location_valid_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_machines_bit);
	struct collision_result collision;
	real_point3d start = *origin, center;
	real_vector3d ray = *velocity;
	long ignore_object_index = NONE;
	boolean placed = FALSE, on_world = FALSE;
	short pass;

	for (pass = 0; pass < 4; pass++)
	{
		if (!collision_test_vector(flags, &start, &ray, ignore_object_index, &collision))
		{
			if (decals_h2_log)
				platform_log("h2 decals: %s met nothing from %.2f %.2f %.2f", decal_h2_short_name(definition_index), origin->x, origin->y, origin->z);
			return;
		}
		if (collision.type == _collision_result_object)
		{
			if (decal_h2_object_is_instance(collision.object_index))
			{
				decal_h2_new_on_instance(definition_index, &collision, velocity, radius_modifier, forced_sequence_index, "instance");
				placed = decal_last_placed;
				center = collision.point;
				break;
			}
			/* an object (type 4): Halo 2 casts its ray again without
			objects - it goes on past this one */
			{
				real_point3d end;
				real_vector3d direction = ray;

				if (decals_h2_log)
					platform_log("h2 decals: %s through %s", decal_h2_short_name(definition_index),
						tag_get_name(object_get(collision.object_index)->definition_index));
				add_vectors3d((real_vector3d const *)&start, &ray, (real_vector3d *)&end);
				normalize3d(&direction);
				start.x = collision.point.x + direction.i * 0.01f;
				start.y = collision.point.y + direction.j * 0.01f;
				start.z = collision.point.z + direction.k * 0.01f;
				vector_from_points3d(&start, &end, &ray);
				ignore_object_index = collision.object_index;
				if (magnitude_squared3d(&ray) < 1e-8f)
					return;
				continue;
			}
		}
		if (collision.type == _collision_result_structure && !TEST_FLAG(definition->flags, _decal_definition_water_effect_bit))
		{
			decal_last_placed = FALSE;
			decal_new_from_collision(definition_index, &collision, velocity, radius_modifier, decal_h2_permanent, forced_sequence_index, NULL);
			placed = decal_last_placed;
			on_world = TRUE;
			center = collision.point;
			if (decals_h2_log)
				platform_log("h2 decals: %s %s the structure at %.2f %.2f %.2f, surface %ld, cluster %d",
					decal_h2_short_name(definition_index), placed ? "on" : "NOT on",
					collision.point.x, collision.point.y, collision.point.z, collision.surface_index, collision.location.cluster_index);
		}
		/* (media: Halo CE's decal_new_from_media_collision makes nothing) */
		break;
	}

	/* the large decals' second landings */
	if (!placed || !(definition->radius_upper_bound * 2.0f > 0.2f))
		return;
	{
		real search_radius = radius_modifier * definition->radius_upper_bound * 0.25f;
		real length = search_radius * 2.0f;

		if (on_world)
		{
			struct object_iterator iterator;
			struct object_datum *object;

			object_iterator_new(&iterator, _object_mask_scenery | _object_mask_machine, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				real_vector3d direction;
				real_point3d adjacent_origin;
				struct collision_result adjacent;
				real distance;

				if (!decal_h2_object_is_instance(iterator.index))
					continue;
				vector_from_points3d(&center, &object->object.bounding_sphere_center, &direction);
				distance = normalize3d(&direction);
				if (distance < 0.0001f || distance > search_radius + object->object.bounding_sphere_radius)
					continue;
				adjacent_origin.x = center.x + direction.i * 0.01f;
				adjacent_origin.y = center.y + direction.j * 0.01f;
				adjacent_origin.z = center.z + direction.k * 0.01f;
				scale_vector3d(&direction, length, &direction);
				if (collision_test_vector(flags & ~FLAG(_collision_test_media_bit), &adjacent_origin, &direction, NONE, &adjacent) &&
					adjacent.type == _collision_result_object && adjacent.object_index == iterator.index)
				{
					decal_h2_new_on_instance(definition_index, &adjacent, &direction, radius_modifier, forced_sequence_index, "near instance");
				}
			}
		}
		else
		{
			static real_vector3d const axes[6] =
			{
				{ 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },
				{ 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f }
			};
			short axis;

			for (axis = 0; axis < 6; axis++)
			{
				real_point3d axis_origin;
				real_vector3d axis_ray;
				struct collision_result world;

				axis_origin.x = center.x + axes[axis].i * 0.01f;
				axis_origin.y = center.y + axes[axis].j * 0.01f;
				axis_origin.z = center.z + axes[axis].k * 0.01f;
				scale_vector3d(&axes[axis], length, &axis_ray);
				if (collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_structure_bit) |
						FLAG(_collision_test_try_to_keep_location_valid_bit), &axis_origin, &axis_ray, NONE, &world) &&
					world.type == _collision_result_structure && world.location.cluster_index != NONE)
				{
					decal_last_placed = FALSE;
					decal_new_from_collision(definition_index, &world, &axis_ray, radius_modifier, decal_h2_permanent, forced_sequence_index, NULL);
					if (decals_h2_log)
						platform_log("h2 decals: %s %s the structure about the instance, axis %d, at %.2f %.2f %.2f",
							decal_h2_short_name(definition_index), decal_last_placed ? "on" : "NOT on", axis, world.point.x, world.point.y, world.point.z);
					if (decal_last_placed)
						break;
				}
			}
		}
	}
}
#endif

void decal_new(
	long decal_definition_index,
	real_point3d const *origin,
	real_vector3d const *velocity,
	real radius_modifier,
	boolean permanent,
	short forced_sequence_index,
	struct decal_editor_geometry *editor_geometry)
{
#ifdef HALO_LINUX
	if (decals_enabled && !permanent && !editor_geometry &&
		decal_too_small_to_see(decal_definition_index, origin, radius_modifier))
	{
		return;
	}
#endif
	if (decals_enabled)
	{
		unsigned long *local_random_seed_address= get_global_local_random_seed_address();
		unsigned long local_random_seed= 0;
		struct collision_result collision;

		if (permanent)
		{
			match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1533, local_random_seed_address);
			match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1534, origin);

			local_random_seed= *local_random_seed_address;
			*local_random_seed_address= ((unsigned long const *)origin)[2]
				^ ((unsigned long const *)origin)[1]
				^ ((unsigned long const *)origin)[0]
				^ 0xdeadc0de;
		}

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1550,
			(HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)));
		if (!HALO_COLLISION_USERS_SHARED) global_current_collision_users[global_current_collision_user_depth++] =
			_collision_user_decals;

#ifdef HALO_LINUX
		/* (port) a Halo 2 level's: Halo 2's placement (the level's own
		permanent decals as Halo CE places them) */
		if (decals_h2_rules && !permanent && !editor_geometry)
		{
			decal_h2_new(decal_definition_index, origin, velocity, radius_modifier, forced_sequence_index);
		}
		/* (h2/render-accuracy: a level's own decals - its runtime decals -
		placed as Halo 2 places them, halo2-decomp unknown_17d9a0.cpp 0x17e670:
		the ray from 1 cm back along its direction, the structure, the
		instances (Halo 2's mask 0x20800007, type 3) and through objects -
		Halo CE's ray from the point itself, the structure alone, missed every
		sign on an instance or whose point is on its wall: Cairo's
		danger_biohazard on the emergency light's pillar, the armory's R.01.
		HALO_H2_RUNTIME_DECALS_OLD=1: Halo CE's) */
		else if (decals_h2_rules && permanent && !editor_geometry && !HALO_ENV_ONCE("HALO_H2_RUNTIME_DECALS_OLD"))
		{
			real_point3d start = *origin;
			real_vector3d direction = *velocity;

			if (normalize3d(&direction) > 0.0f)
			{
				start.x -= direction.i * 0.01f;
				start.y -= direction.j * 0.01f;
				start.z -= direction.k * 0.01f;
			}
			decal_h2_permanent = TRUE;
			decal_h2_new(decal_definition_index, &start, velocity, radius_modifier, forced_sequence_index);
			decal_h2_permanent = FALSE;
		}
		else
#endif
		if (collision_test_vector(
			FLAG(_collision_test_front_facing_surfaces_bit) |
				FLAG(_collision_test_structure_bit) |
				FLAG(_collision_test_media_bit) |
				FLAG(_collision_test_try_to_keep_location_valid_bit),
			origin,
			velocity,
			NONE,
			&collision))
		{
			if (collision.type==_collision_result_media)
			{
				decal_new_from_media_collision(decal_definition_index, &collision, velocity,
					radius_modifier, permanent, forced_sequence_index, editor_geometry);
			}
			else if (collision.type==_collision_result_structure)
			{
				struct decal_definition *definition= decal_definition_get(decal_definition_index);

				if (!TEST_FLAG(definition->flags, _decal_definition_water_effect_bit))
				{
					decal_new_from_collision(decal_definition_index, &collision, velocity,
						radius_modifier, permanent, forced_sequence_index, editor_geometry);
				}
			}
		}

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1586,
			(HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth > 1)));
		if (!HALO_COLLISION_USERS_SHARED) --global_current_collision_user_depth;

		if (permanent)
		{
			match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 1590, local_random_seed_address);

			*local_random_seed_address= local_random_seed;
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (port, debug) HALO_STRESS_DECALS=n: the tick makes n short-lived decals
on the ground around the first local player every frame (as impacts and
explosions do), so that they expire, are evicted and are inserted into the
same cluster lists all the time: the decals' share of the grenade crash
(rasterizer_decals_update_for_frame, rasterizer_xbox.c).
HALO_STRESS_DECALS_ANY=1 uses every decal definition of the level, however long
it lasts, so the records fill up (chains placed as any decal's are);
HALO_STRESS_DECALS_SPREAD=n scatters them n world units around the player (4
by default) from high up; HALO_STRESS_DECALS_ANY=2 only the small ones that last,
bullet holes, which fill the records before the vertex cache evicts any.
HALO_STRESS_DECALS_ANY also logs the table every 5 s
and checks that each vertex block has its decal and each decal its block.
"@decals burst F N": N a frame for F frames, the others off (HALO_STRESS_DECALS=0
and HALO_STRESS_DECALS_ANY set). "@decals aim N S": N now from the camera's point
along the view, scattered S world units across it: a wall's bullet holes. */
static long decals_stress_burst_frames = 0;
static int decals_stress_burst_count = 0;
static long decals_stress_definitions[256];
static short decals_stress_definition_count = 0;

void decals_stress_burst(
	long frames,
	int count)
{
	decals_stress_burst_frames = frames;
	decals_stress_burst_count = count;
}

void decals_stress_aim(
	int count,
	real spread,
	real_point3d const *point,
	real_vector3d const *forward)
{
	real_vector3d left, up;
	real_vector3d world_up = { 0.0f, 0.0f, 1.0f };
	int index;

	if (!decals_stress_definition_count)
		return;
	cross_product3d(&world_up, forward, &left);
	normalize3d(&left);
	cross_product3d(forward, &left, &up);
	for (index = 0; index < count; index++)
	{
		real_point3d origin = *point;
		real_vector3d ray = *forward;
		real across = spread * ((real)(rand() % 2001 - 1000) / 1000.0f);
		real along = spread * ((real)(rand() % 2001 - 1000) / 1000.0f) * 0.6f;

		origin.x += left.i * across + up.i * along;
		origin.y += left.j * across + up.j * along;
		origin.z += left.k * across + up.k * along;
		scale_vector3d(&ray, 40.0f, &ray);
		decal_new(decals_stress_definitions[rand() % decals_stress_definition_count], &origin, &ray, 1.0f, FALSE, NONE, NULL);
	}
}

void decals_stress_update(
	void)
{
	static int wanted = -1;
	static int every_definition = -1;
	static int spread = 4;
#define definitions decals_stress_definitions
#define definition_count decals_stress_definition_count
	static unsigned long generation;
	int this_frame;
	static long frames;
	long player_index;
	long unit_index;
	short index;

	if (wanted < 0)
	{
		const char *setting = getenv("HALO_STRESS_DECALS");

		wanted = setting ? atoi(setting) : 0;
		every_definition = getenv("HALO_STRESS_DECALS_ANY") ? atoi(getenv("HALO_STRESS_DECALS_ANY")) : 0;
		if (getenv("HALO_STRESS_DECALS_SPREAD"))
			spread = atoi(getenv("HALO_STRESS_DECALS_SPREAD"));
		if (spread < 1)
			spread = 1;
	}
	this_frame = decals_stress_burst_frames > 0 ? decals_stress_burst_count : wanted;
	if (decals_stress_burst_frames > 0)
		decals_stress_burst_frames--;
	if ((wanted <= 0 && !every_definition) || !global_decal_data || !global_decal_data->valid)
		return;
	if (generation != halo_map_generation)
	{
		struct tag_iterator iterator;
		long tag_index;

		generation = halo_map_generation;
		definition_count = 0;
		tag_iterator_new(&iterator, DECAL_GROUP_TAG);
		while ((tag_index = tag_iterator_next(&iterator)) != NONE && definition_count < NUMBEROF(definitions))
		{
			struct decal_definition *definition = decal_definition_get(tag_index);

			/* (seconds) */
			if (every_definition == 2 ? (definition->radius_upper_bound < 0.15f && definition->lifetime_upper_bound >= 20.0f) :
				every_definition || (definition->lifetime_upper_bound > 0.0f && definition->lifetime_upper_bound < 10.0f))
				definitions[definition_count++] = tag_index;
		}
		platform_log("HALO_STRESS_DECALS: %d decals a frame from %d short-lived decal definitions", wanted, definition_count);
	}
	player_index = local_player_get_player_index(0);
	if (!definition_count || player_index == NONE)
		return;
	unit_index = player_get(player_index)->unit_index;
	if (unit_index == NONE || !object_try_and_get(unit_index))
		return;
	for (index = 0; index < this_frame; index++)
	{
		real_point3d origin = object_get(unit_index)->object.position;
		real_vector3d ray = { 0.0f, 0.0f, -4.0f };

		origin.x += (real)(rand() % (spread * 100) - spread * 50) / 50.0f;
		origin.y += (real)(rand() % (spread * 100) - spread * 50) / 50.0f;
		if (spread > 4)
		{
			origin.z += 6.0f;
			ray.k = -30.0f;
		}
		else
			origin.z += 1.0f;
		decal_new(definitions[rand() % definition_count], &origin, &ray, 1.0f, FALSE, NONE, NULL);
	}
	if (every_definition && ++frames % 150 == 0)
	{
		struct data_iterator iterator;
		struct decal_datum *decal;
		long locked = 0;
		long permanent = 0;
		long blocks = 0;
		long unmatched = 0;
		long pages = 0;
		long cache_pages = 0;
		long oldest = 0;

		data_iterator_new(&iterator, global_decal_data);
		while ((decal = (struct decal_datum *)data_iterator_next(&iterator)) != NULL)
		{
			locked += TEST_FLAG(decal->flags, _decal_locked_bit) ? 1 : 0;
			permanent += TEST_FLAG(decal->flags, _decal_permanent_bit) ? 1 : 0;
			if (!TEST_FLAG(decal->flags, _decal_permanent_bit) && game_time_get() - decal->creation_time > oldest)
				oldest = game_time_get() - decal->creation_time;
		}
		rasterizer_decals_stress_check(&blocks, &unmatched, &pages, &cache_pages);
		platform_log("decal stress: %d records, %ld vertex blocks, %ld without their partner; locked %ld (count %ld), permanent %ld (count %ld); %ld refused, pool full; %ld placed, %ld evicted, %ld of %ld pages, oldest %.1f s",
			global_decal_data->actual_count, blocks, unmatched, locked, decal_globals->locked_count, permanent, decal_globals->permanent_count, decals_refused_pool_full,
			decals_placed, rasterizer_decals_evicted, pages, cache_pages, oldest * seconds_per_tick);
	}
#undef definitions
#undef definition_count

	return;
}
#endif

/* ---------- private code */

static void decal_update(
	long decal_index)
{
	struct decal_datum *decal = DECAL_GET(decal_index);
	real elapsed = (game_time_get() - decal->creation_time) * seconds_per_tick;

	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 307, decal->definition_index!=NONE);

	decal_definition_get(decal->definition_index);

	decal->intensity = 255;

	if (!TEST_FLAG(decal->flags, _decal_permanent_bit))
	{
		if (decal->lifetime == 0.0f || elapsed < decal->lifetime)
		{
			if (decal->lifetime > 0.0f && decal->decay_time > 0.0f)
			{
				real f = decal->lifetime - elapsed;

				if (f < decal->decay_time)
				{
					f /= decal->decay_time;

					match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 322, f>=0.0f && f<=1.0f);

					decal->intensity = (byte)fast_ftol(f * 255.0f);
				}
			}
		}
		else
		{
			if (TEST_FLAG(decal->flags, _decal_locked_bit))
			{
				SET_FLAG(decal->flags, _decal_locked_bit, FALSE);

				if (--decal_globals->locked_count < 0 && !decal_locked_count_reported)
				{
					error(_error_silent,
						"### ERROR decals: locked count is invalid (#%d) -- tell Bernie!!",
						decal_globals->locked_count);
					decal_locked_count_reported = TRUE;
				}
			}

			rasterizer_decal_vertices_delete(decal_index);
		}
	}

	return;
}
static void decal_check(
	long decal_index,
	boolean layer_check)
{
	struct decal_datum *decal = DECAL_GET(decal_index);

	if (decal->previous_decal_index!=NONE)
	{
		short cluster_index= DECAL_GET(decal->previous_decal_index)->cluster_index;
		short layer= DECAL_GET(decal->previous_decal_index)->layer;

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 194, cluster_index==decal->cluster_index);
		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 195, !layer_check || layer==decal->layer);
	}

	if (decal->next_decal_index!=NONE)
	{
		short cluster_index= DECAL_GET(decal->next_decal_index)->cluster_index;
		short layer= DECAL_GET(decal->next_decal_index)->layer;

		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 203, cluster_index==decal->cluster_index);
		match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 204, !layer_check || layer==decal->layer);
	}

	return;
}

static void decal_reinsert(
	long decal_index,
	short cluster_index,
	short layer)
{
	long first_decal_index= decal_get_first_decal_index(cluster_index, layer);
	struct decal_datum *decal = DECAL_GET(decal_index);

	decal->previous_decal_index= NONE;
	decal->next_decal_index= first_decal_index;
	decal->cluster_index= cluster_index;
	decal->layer= layer;

	if (first_decal_index!=NONE)
	{
		DECAL_GET(first_decal_index)->previous_decal_index= decal_index;
	}

	decal_set_first_decal_index(cluster_index, layer, decal_index);

	return;
}

static long decal_insert(
	long cache_index,
	short cluster_index,
	short layer,
	long next_decal_index,
	boolean permanent)
{
	struct data_iterator iterator;
	long decal_index;
#ifdef HALO_LINUX
	/* (port) Halo 2's record pool holds 1024 decals (0x17d220: data_new
	"decals" 0x400); a full one makes no decal (0x17cfa0). The vertices are
	taken first, as Halo 2 takes them, since taking them may evict an old
	decal and make the room. NONE means no record exists at cache_index: the
	block's delete then has no decal to purge
	(rasterizer_decal_vertices_purge_proc). */
	if (decals_h2_rules && global_decal_data->actual_count >= H2_MAXIMUM_DECALS)
	{
		decals_refused_pool_full++;
		if (decals_h2_log)
			platform_log("h2 decals: refused, %d records live (Halo 2's pool of %d)", global_decal_data->actual_count, H2_MAXIMUM_DECALS);
		return NONE;
	}
#endif
	decal_index = datum_new_at_index(global_decal_data, cache_index);

	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 479,
		cluster_index>=0 && cluster_index<MAXIMUM_CLUSTERS_PER_STRUCTURE);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 480,
		layer>=0 && layer<NUMBER_OF_DECAL_LAYERS);

	if (decal_index != NONE)
	{
		struct decal_datum *new_decal = DECAL_GET(decal_index);

		if (permanent)
		{
			new_decal->flags = FLAG(_decal_permanent_bit);
			decal_globals->permanent_count++;
		}
		else if (100 * seed_random(get_global_local_random_seed_address()) < 655350)
		{
			new_decal->flags = FLAG(_decal_locked_bit);
			decal_globals->locked_count++;

#ifdef HALO_LINUX
			/* (port) Halo 2 trims its locked decals to 128 past 256
			(0x17cfa0: 0x100, 0x17ce60: 0x80), the same 41% chance */
			if (decal_globals->locked_count > (decals_h2_rules ? 256 : 512))
#else
			if (decal_globals->locked_count > 512)
#endif
			{
				short restart_count = 0;

				data_iterator_new(&iterator, global_decal_data);
#ifdef HALO_LINUX
				while (decal_globals->locked_count > (decals_h2_rules ? 128 : 256))
#else
				while (decal_globals->locked_count > 256)
#endif
				{
					struct decal_datum *decal = data_iterator_next(&iterator);

					if (decal)
					{
						if (TEST_FLAG(decal->flags, _decal_locked_bit) &&
							(100 * seed_random(get_global_local_random_seed_address()) < 2686935 ||
							decal->cluster_index == NONE))
						{
							SET_FLAG(decal->flags, _decal_locked_bit, FALSE);
							decal_globals->locked_count--;
						}
					}
					else
					{
						data_iterator_new(&iterator, global_decal_data);
						if (++restart_count >= 100)
						{
							error(
								_error_silent,
								"### ERROR decals: failed to unlock decals during insert -- tell Bernie!!");
#ifdef HALO_LINUX
							/* (as 0x17cfa0: the record, not yet linked into a
							cluster, released) */
							if (TEST_FLAG(new_decal->flags, _decal_locked_bit))
								decal_globals->locked_count--;
							datum_delete(global_decal_data, decal_index);
#endif
							return NONE;
						}
					}
				}

				if (decal_globals->locked_count < 0 && !decal_insert_locked_count_reported)
				{
					error(
						_error_silent,
						"### ERROR decals: locked count is invalid (#%d) -- tell Bernie!!",
						decal_globals->locked_count);
					decal_insert_locked_count_reported = TRUE;
				}
			}
		}
		else
		{
			new_decal->flags = 0;
		}
		if (next_decal_index != NONE)
		{
			struct decal_datum *next = DECAL_GET(next_decal_index);

			match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 556,
				next->cluster_index==cluster_index);

			if (next->previous_decal_index != NONE)
			{
				DECAL_GET(next->previous_decal_index)->next_decal_index = decal_index;
			}
			else
			{
				decal_set_first_decal_index(cluster_index, layer, decal_index);
			}

			next->previous_decal_index = decal_index;
			new_decal->previous_decal_index = decal_index;
			new_decal->next_decal_index = next_decal_index;
			new_decal->cluster_index = cluster_index;
			new_decal->layer = layer;
		}
		else
		{
			decal_reinsert(decal_index, cluster_index, layer);
		}
	}
	else
	{
		error(_error_silent, "### ERROR failed to insert decal");
	}

	return decal_index;
}

static void decal_set_first_decal_index(
	short cluster_index,
	short layer,
	long decal_index)
{
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 216,
		cluster_index>=0 && cluster_index<MAXIMUM_CLUSTERS_PER_STRUCTURE);
	match_assert("c:\\halo\\SOURCE\\effects\\decals.c", 217,
		layer>=0 && layer<NUMBER_OF_DECAL_LAYERS);

	decal_globals->first_decal_indices[layer][cluster_index]= decal_index;

	return;
}

/* port: an edge (one of the bsp's) whose vertices are not both the bsp's
ends its surface's ring (reported once; the retail ones all are) */
static boolean decal_collision_edge_vertices_valid(
	struct collision_bsp const *collision_bsp,
	long edge_index)
{
	struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
		&collision_bsp->edges,
		edge_index,
		struct collision_edge);

	if (VALID_INDEX(edge->vertex_indices[0], collision_bsp->vertices.count) &&
		VALID_INDEX(edge->vertex_indices[1], collision_bsp->vertices.count))
	{
		return TRUE;
	}

	if (!decal_collision_edge_vertices_reported)
	{
		error(_error_silent, "collision edge #%ld's vertices are not the bsp's", edge_index);
		decal_collision_edge_vertices_reported = TRUE;
	}

	return FALSE;
}

/* ---------- end of file */
