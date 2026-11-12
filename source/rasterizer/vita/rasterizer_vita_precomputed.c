/*
RASTERIZER_VITA_PRECOMPUTED.C

(port) The structure's static draws replayed from the Vita's precomputed
draws (port/vita/include/vita_precomputed.h): what
rasterizer_draw_dynamic_triangles_static_vertices(2) would hand the device -
the frame's dynamic triangles' indices, in the same ranges - handed to the
device's replay of a draw it baked before, when the caller's key is known
under the Direct3D state of this moment. Included by
rasterizer_xbox_draw_primitives.c on the Vita and the gxm-null harness.
*/

#include "../../../port/vita/include/vita_precomputed.h"

static unsigned long precomputed_last_pass;
/* (rasterizer_xbox.c) the plain region's texture binds noted */
extern int rasterizer_precomputed_noting;

unsigned long long rasterizer_precomputed_key(unsigned long pass, void const *shader, long bitmap_index,
	void const *vertex_buffer, unsigned long extra)
{
	unsigned long words[5];

	if (pass <= _precomputed_pass_fog)
		precomputed_last_pass = pass;
	unsigned long long hash = 1469598103934665603ull;
	int index;

	words[0] = pass;
	words[1] = (unsigned long)(size_t)shader;
	words[2] = (unsigned long)bitmap_index;
	words[3] = (unsigned long)(size_t)vertex_buffer;
	words[4] = extra;
	for (index = 0; index < 5; index++)
		hash = (hash ^ words[index]) * 1099511628211ull;
	return hash;
}

boolean rasterizer_precomputed_dynamic_triangles(unsigned long long key, boolean volatile_draw,
	long dynamic_triangle_buffer_index, long first_triangle_index, long triangle_count,
	struct vertex_buffer const *vertex_buffer0, struct vertex_buffer const *vertex_buffer1)
{
	struct dynamic_triangle_buffer *dynamic_triangle_buffer;
	D3DIndexBuffer *index_buffer;
	unsigned short const *indices;

	rasterizer_precomputed_noting = 0;
	if (!halo_precomputed_mode())
		return FALSE;
	/* (what the plain draw tests, before it draws: a draw it would refuse
	is left to it) */
	if (dynamic_triangle_buffer_index == NONE || !vertex_buffer0 || !vertex_buffer0->hardware_format ||
		(vertex_buffer1 && !vertex_buffer1->hardware_format) || !dynamic_triangles.d3d_index_buffer ||
		dynamic_triangle_buffer_index < 0 || dynamic_triangle_buffer_index >= dynamic_triangles.buffer_count ||
		!VALID_INDEX(vertex_buffer0->type, NUMBER_OF_RASTERIZER_VERTEX_TYPES) ||
		(vertex_buffer1 && !VALID_INDEX(vertex_buffer1->type, NUMBER_OF_RASTERIZER_VERTEX_TYPES)))
	{
		return FALSE;
	}
	dynamic_triangle_buffer = &dynamic_triangles.buffers[dynamic_triangle_buffer_index];
	if (first_triangle_index < 0 || triangle_count > dynamic_triangle_buffer->triangle_count - first_triangle_index ||
		triangle_count <= 0)
	{
		return FALSE;
	}
	index_buffer = DYNAMIC_TRIANGLES_INDEX_BUFFER(dynamic_triangle_buffer);
	if (!index_buffer || !index_buffer->Data)
		return FALSE;
	/* (the streams are the bake's: another buffer, or one moved, is another key) */
	key = rasterizer_precomputed_key((unsigned long)((D3DVertexBuffer *)vertex_buffer0->hardware_format)->Data, vertex_buffer1,
		vertex_buffer1 ? (long)((D3DVertexBuffer *)vertex_buffer1->hardware_format)->Data : 0, index_buffer, (unsigned long)key) ^ (key >> 7);
	indices = (unsigned short const *)index_buffer->Data +
		NUMBER_OF_VERTICES_PER_TRIANGLE * (first_triangle_index + dynamic_triangle_buffer->triangle_start_index);
	halo_precomputed_expect(indices, (unsigned long)(NUMBER_OF_VERTICES_PER_TRIANGLE * triangle_count));
	{
		/* (debug) HALO_PRECOMPUTED_TRACE=<call>: ~600 hooks from that call on,
		each with its pass, outcome and the stage states that moved */
		static long trace_from = -1, trace_calls;
		extern void platform_log(const char *format, ...);
		int replayed = halo_precomputed_begin(key, volatile_draw);

		if (trace_from < 0)
		{
			const char *setting = getenv("HALO_PRECOMPUTED_TRACE");

			trace_from = setting && *setting ? atol(setting) : 0;
		}
		trace_calls++;
		if (trace_from && trace_calls > trace_from && trace_calls < trace_from + 600)
			platform_log("precomputed hook %ld: pass %lu outcome %d vb %p ib %p first %ld volatile %d | s2 addr %lu/%lu/%lu filt %lu/%lu/%lu s3 filt %lu/%lu s1 addr %lu/%lu",
				trace_calls, precomputed_last_pass, halo_precomputed_last_outcome(), (void *)vertex_buffer0, (void *)index_buffer,
				first_triangle_index, volatile_draw, (unsigned long)D3D__TextureState[2][10], (unsigned long)D3D__TextureState[2][11],
				(unsigned long)D3D__TextureState[2][12], (unsigned long)D3D__TextureState[2][13], (unsigned long)D3D__TextureState[2][14],
				(unsigned long)D3D__TextureState[2][15], (unsigned long)D3D__TextureState[3][14], (unsigned long)D3D__TextureState[3][15],
				(unsigned long)D3D__TextureState[1][10], (unsigned long)D3D__TextureState[1][11]);
		if (replayed)
			goto replay;
	}
	{
		/* (debug) HALO_PRECOMPUTED_LOG_MISSES=<frame>: from that many calls
		on, the draws not replayed are named */
		static long log_from = -1, calls;
		extern void platform_log(const char *format, ...);

		if (log_from < 0)
		{
			const char *setting = getenv("HALO_PRECOMPUTED_LOG_MISSES");

			log_from = setting && *setting ? atol(setting) : 0;
		}
		calls++;
		if (log_from && calls > log_from && calls < log_from + 400)
			platform_log("precomputed miss %d: pass %lu key %016llx vb %p ib %p first %ld count %ld volatile %d", halo_precomputed_last_outcome(),
				precomputed_last_pass, key, (void *)vertex_buffer0, (void *)index_buffer, first_triangle_index, triangle_count, volatile_draw);
		/* (the plain draw's texture binds noted, for its replays to make) */
		rasterizer_precomputed_noting = halo_precomputed_noting();
		return FALSE;
	}
replay:
	while (triangle_count > 0)
	{
		long local_triangle_count = MIN(triangle_count, RASTERIZER_MAXIMUM_PRIMITIVES_PER_DRAW_COMMAND);

		halo_precomputed_replay(indices, (unsigned long)(NUMBER_OF_VERTICES_PER_TRIANGLE * local_triangle_count));
		indices += NUMBER_OF_VERTICES_PER_TRIANGLE * local_triangle_count;
		triangle_count -= local_triangle_count;
	}
	halo_precomputed_end();
	return TRUE;
}

/* (the end of a hooked draw function, on its plain path) */
void rasterizer_precomputed_draw_done(void)
{
	rasterizer_precomputed_noting = 0;
	halo_precomputed_done();
}
