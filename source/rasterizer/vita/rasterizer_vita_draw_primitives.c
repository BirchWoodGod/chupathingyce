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

		if (dynamic_triangle_buffer_index == NONE ||
			dynamic_triangle_buffer_index < 0 || dynamic_triangle_buffer_index >= dynamic_triangles.buffer_count ||
			!DYNAMIC_TRIANGLES_INDEX_BUFFER(&dynamic_triangles.buffers[dynamic_triangle_buffer_index]))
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
		/* (a buffer's own index buffer - a Halo 2 level's world, rasterizer_
		dynamic_triangles_static -, else the frame's shared one: as the
		Direct3D loops bind it) */
		IDirect3DDevice8_SetIndices(global_d3d_device, DYNAMIC_TRIANGLES_INDEX_BUFFER(dynamic_triangle_buffer), 0);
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

/* (the merged passes) the draw of one run as a held pair
(halo_native_draw_indexed_pair): FALSE, nothing drawn, for a run of more
triangles than one draw takes */
boolean rasterizer_vita_draw_dynamic_triangles_pair(
	struct halo_native_draw const *native,
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer0,
	struct vertex_buffer const *vertex_buffer1,
	unsigned long handles[2])
{
	struct dynamic_triangle_buffer *dynamic_triangle_buffer;
	long count = triangle_count;

	handles[0] = handles[1] = 0;
	if (triangle_count <= 0 || triangle_count > RASTERIZER_MAXIMUM_PRIMITIVES_PER_DRAW_COMMAND ||
		dynamic_triangle_buffer_index == NONE ||
		dynamic_triangle_buffer_index < 0 || dynamic_triangle_buffer_index >= dynamic_triangles.buffer_count ||
		!DYNAMIC_TRIANGLES_INDEX_BUFFER(&dynamic_triangles.buffers[dynamic_triangle_buffer_index]) ||
		!vertex_buffer0 || !vertex_buffer0->hardware_format || !vertex_buffer1 || !vertex_buffer1->hardware_format)
	{
		return FALSE;
	}
	dynamic_triangle_buffer = &dynamic_triangles.buffers[dynamic_triangle_buffer_index];
	if (!draw_primitives_vertex_buffer_valid(vertex_buffer0) || !draw_primitives_vertex_buffer_valid(vertex_buffer1) ||
		!draw_primitives_dynamic_triangle_count_valid(dynamic_triangle_buffer, first_triangle_index, &count) ||
		count != triangle_count || dynamic_triangle_buffer->triangle_start_index < 0)
	{
		return FALSE;
	}
	IDirect3DDevice8_SetStreamSource(global_d3d_device, 0, (IDirect3DVertexBuffer8 *)vertex_buffer0->hardware_format,
		rasterizer_geometry_get_vertex_size(vertex_buffer0->type));
	IDirect3DDevice8_SetStreamSource(global_d3d_device, 1, (IDirect3DVertexBuffer8 *)vertex_buffer1->hardware_format,
		rasterizer_geometry_get_vertex_size(vertex_buffer1->type));
	IDirect3DDevice8_SetIndices(global_d3d_device, DYNAMIC_TRIANGLES_INDEX_BUFFER(dynamic_triangle_buffer), 0);
	halo_native_draw_indexed_pair(native, D3DPT_TRIANGLELIST,
		NUMBER_OF_VERTICES_PER_TRIANGLE * (first_triangle_index + dynamic_triangle_buffer->triangle_start_index),
		triangle_count, handles);
	return TRUE;
}

/* (the merged passes) a draw of a list of triangles of the streams' (three
indices each) */
boolean rasterizer_vita_draw_triangle_list(
	struct halo_native_draw const *native,
	unsigned short const *indices,
	long index_count,
	struct vertex_buffer const *vertex_buffer0,
	struct vertex_buffer const *vertex_buffer1)
{
	if (!index_count || !vertex_buffer0 || !vertex_buffer0->hardware_format ||
		(vertex_buffer1 && !vertex_buffer1->hardware_format))
	{
		return FALSE;
	}
	IDirect3DDevice8_SetStreamSource(global_d3d_device, 0, (IDirect3DVertexBuffer8 *)vertex_buffer0->hardware_format,
		rasterizer_geometry_get_vertex_size(vertex_buffer0->type));
	if (vertex_buffer1)
	{
		IDirect3DDevice8_SetStreamSource(global_d3d_device, 1, (IDirect3DVertexBuffer8 *)vertex_buffer1->hardware_format,
			rasterizer_geometry_get_vertex_size(vertex_buffer1->type));
	}
	return halo_native_draw_indices(native, D3DPT_TRIANGLELIST, indices, (unsigned long)index_count) != 0;
}
