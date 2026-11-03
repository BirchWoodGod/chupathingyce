/*
RASTERIZER_VITA_DRAW_PRIMITIVES.C

(port) The native renderer's draws of the structure's dynamic triangles
(source/rasterizer/vita, port/vita/include/vita_native.h): the loops of
rasterizer_draw_dynamic_triangles_static_vertices and its two-stream twin
(rasterizer_xbox_draw_primitives.c, which includes this file on the Vita and
the gxm-null harness, for its dynamic triangle buffers), each draw a native
one in place of IDirect3DDevice8_DrawIndexedPrimitive. The streams and the
indices are set on the device as the Direct3D loops set them.
*/

#include "../../../port/vita/include/vita_native.h"

/* vertex_buffer1: the second stream (the lightmap's), or NULL. FALSE when
nothing could be drawn: the caller draws it the Direct3D way */
boolean rasterizer_vita_draw_dynamic_triangles(
	struct halo_native_draw const *native,
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer0,
	struct vertex_buffer const *vertex_buffer1)
{
	boolean drawn = FALSE;

	while (triangle_count > 0)
	{
		struct dynamic_triangle_buffer *dynamic_triangle_buffer;
		long local_triangle_count;

		if (dynamic_triangle_buffer_index == NONE || !dynamic_triangles.d3d_index_buffer ||
			dynamic_triangle_buffer_index < 0 || dynamic_triangle_buffer_index >= dynamic_triangles.buffer_count)
		{
			break;
		}
		if (!vertex_buffer0 || !vertex_buffer0->hardware_format ||
			(vertex_buffer1 && !vertex_buffer1->hardware_format))
		{
			break;
		}
		dynamic_triangle_buffer = &dynamic_triangles.buffers[dynamic_triangle_buffer_index];
		if (!draw_primitives_vertex_buffer_valid(vertex_buffer0) ||
			(vertex_buffer1 && !draw_primitives_vertex_buffer_valid(vertex_buffer1)) ||
			!draw_primitives_dynamic_triangle_count_valid(dynamic_triangle_buffer, first_triangle_index, &triangle_count) ||
			dynamic_triangle_buffer->triangle_start_index < 0 || triangle_count < 0)
		{
			break;
		}
		local_triangle_count = MIN(triangle_count, RASTERIZER_MAXIMUM_PRIMITIVES_PER_DRAW_COMMAND);
		IDirect3DDevice8_SetStreamSource(
			global_d3d_device,
			0,
			(IDirect3DVertexBuffer8 *)vertex_buffer0->hardware_format,
			rasterizer_geometry_get_vertex_size(vertex_buffer0->type));
		if (vertex_buffer1)
		{
			IDirect3DDevice8_SetStreamSource(
				global_d3d_device,
				1,
				(IDirect3DVertexBuffer8 *)vertex_buffer1->hardware_format,
				rasterizer_geometry_get_vertex_size(vertex_buffer1->type));
		}
		IDirect3DDevice8_SetIndices(global_d3d_device, dynamic_triangles.d3d_index_buffer, 0);
		if (halo_native_draw_indexed(
			native,
			D3DPT_TRIANGLELIST,
			NUMBER_OF_VERTICES_PER_TRIANGLE * (first_triangle_index + dynamic_triangle_buffer->triangle_start_index),
			local_triangle_count))
		{
			drawn = TRUE;
		}
		first_triangle_index += local_triangle_count;
		triangle_count -= local_triangle_count;
	}
	return drawn;
}
