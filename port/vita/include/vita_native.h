/*
VITA_NATIVE.H

(port) The native renderer's way into the Vita's Direct3D device
(port/vita/platform/d3d8_gxm.c): draws whose GPU programs, fragment
constants, sampler states and per-draw vertex values the renderer
(source/rasterizer/vita) gives itself, instead of the game's Direct3D
render, texture stage and pixel shader states that the device translates
into Cg at run time (nv2a_psh_cg.c, nv2a_vsh_cg.c).

A native draw still goes through the device's record ring, in the game's
order with its other draws, and takes from the device what the Direct3D
draw would: the targets, the viewport, the textures bound on each stage
(IDirect3DDevice8_SetTexture), the vertex declaration and streams, the
indices, the vertex constant chunks its program reads (the view: chunk A
and C2), and the fixed-function states that the pass's begin set (depth,
stencil, blend, colour writes). It leaves every Direct3D state as it was,
so the draws around it that the native renderer does not take are drawn
as before.

Its programs are Cg as every other program is: compiled by the shader
compiler, or shipped in shaders.pak (vita_shader_pack.py), found by their
Cg's hash. Game ABI and VitaSDK ABI alike: scalars, pointers and float
arrays only.
*/

#ifndef __HALO_VITA_NATIVE_H
#define __HALO_VITA_NATIVE_H

/* ---------- constants */

/* (stages 4..7: textures a patch takes from the device's stages 0..3:
halo_native_patch) */
#define HALO_NATIVE_STAGES 8
/* the per-draw vertex values (the program's cB[], BUFFER[2]) and the
fragment values (fuA[], BUFFER[0]) a draw carries at most, float4s */
#define HALO_NATIVE_VERTEX_VALUES 8
#define HALO_NATIVE_FRAGMENT_VALUES 8

/* the device's vertex constant chunks a native vertex program reads
(vita_xgpu.h VITA_VC_*: cA[12] at BUFFER[0], cC2[32] at BUFFER[4]; its
own values cB[] are BUFFER[2], vm[] BUFFER[1]) */
#define HALO_NATIVE_CHUNK_A 0x01UL
#define HALO_NATIVE_CHUNK_C2 0x08UL

/* the passes, each with its own switch (halo_native_pass_enabled) */
enum
{
	_halo_native_environment_lightmap = 0,
	_halo_native_environment_diffuse,
	_halo_native_environment_fog,
	/* (1b) the lightmap and diffuse texture passes as one where nothing
	draws on a surface between them (rasterizer_vita_environment.c) */
	_halo_native_environment_merged,
	NUMBER_OF_HALO_NATIVE_PASSES
};

/* ---------- structures */

/* a program pair: the renderer keeps it (static, never freed); the
worker fills in the shader ids */
struct halo_native_program
{
	const char *vertex_source;
	const char *fragment_source;
	/* HALO_NATIVE_CHUNK_* the vertex program reads */
	unsigned long vertex_chunks;
	/* the input registers its declaration feeds as NORMPACKED3 (the
	program unpacks them itself): a record whose declaration packs others
	is not drawn */
	unsigned long packed_mask;
	/* (the worker's) 0 unresolved, 1 ready, -1 failed */
	volatile long state;
	/* (halo_native_program_usable) asked for on the worker's next present */
	volatile long queued;
	unsigned long vertex_shader, fragment_shader;
	/* (the log) its name */
	const char *name;
};

/* a stage's sampler: D3DTEXF_* and D3DTADDRESS_* as Direct3D's */
struct halo_native_sampler
{
	unsigned char min_filter, mag_filter, mip_filter;
	unsigned char address_u, address_v;
	/* 1: the stage samples a cube map */
	unsigned char cube;
	unsigned char pad[2];
};

struct halo_native_draw
{
	const struct halo_native_program *program;
	/* the stages the program samples (bit per stage), each its texture as
	bound on the device's stage */
	unsigned long stage_mask;
	struct halo_native_sampler samplers[HALO_NATIVE_STAGES];
	/* cB[] */
	const float (*vertex_values)[4];
	unsigned long vertex_value_count;
	/* fuA[] */
	const float (*fragment_values)[4];
	unsigned long fragment_value_count;
	/* the render phase (render.c halo_render_phase) is the device's */
};

/* ---------- prototypes (d3d8_gxm.c) */

/* whether the native renderer draws a pass: HALO_NATIVE=1 every pass,
HALO_NATIVE_<PASS>=0/1 one of them (HALO_NATIVE_LIGHTMAPS, HALO_NATIVE_DIFFUSE,
HALO_NATIVE_FOG);
default off */
int halo_native_pass_enabled(int pass);
/* whether the texture bound on a stage is one a native draw samples as it
is (a texture of the map's, swizzled 2D or a cube as cube says - no render
target, no linear texture), or no texture at all (zeros sampled) */
int halo_native_stage_plain(int stage, int cube);
/* the current vertex declaration's input registers fed as NORMPACKED3 */
unsigned long halo_native_declaration_packed_mask(void);
/* whether a program's shaders are ready (compiled, or found in the pack
or the memory card's cache); one not yet is asked for on the worker - in
the background - and its draws go the Direct3D way meanwhile, so nothing
is left undrawn while a program compiles; one that failed never is */
int halo_native_program_usable(struct halo_native_program *program);
/* whether a stage whose coordinates span this many texels a unit fetches
them wrapped (d3d8_gxm.c halo_d3d_texcoord_extent: the far-reaching
coordinates' rule) */
int halo_native_wrap_stage(float texels_per_unit);
/* whether the alpha test's function is GREATER (the reference's), the one
the native programs test */
int halo_native_alpha_test_greater(void);
/* an indexed draw of the device's streams and its index buffer's indices
(as IDirect3DDevice8_DrawIndexedPrimitive), with the native draw's
program, samplers and values; FALSE if it could not be recorded (the
draw is lost, as a Direct3D draw that fails) */
int halo_native_draw_indexed(const struct halo_native_draw *native, unsigned long primitive_type,
	unsigned long start_index, unsigned long primitive_count);
/* the same from an index list of the caller's (copied) */
int halo_native_draw_indices(const struct halo_native_draw *native, unsigned long primitive_type,
	const unsigned short *indices, unsigned long index_count);

/* ---------- held records (1b)

Between halo_native_hold_begin and halo_native_hold_end the records the
game makes are kept from the worker (in the ring, in order), so the native
records among them can be changed once the frame knows more: a pass's draw
made as a pair (halo_native_draw_indexed_pair: the draw, then a copy that
draws nothing) and either rewritten by halo_native_patch - its program,
samplers, values and indices, its stages 4..7 the textures bound on the
device's stages 0..3 now. A hold the ring cannot take (it fills) ends by
itself: halo_native_hold_intact then says FALSE and nothing may be patched;
the records stay as they were made. */
void halo_native_hold_begin(void);
void halo_native_hold_end(void);
int halo_native_hold_intact(void);
/* (handles: 0 for none) */
int halo_native_draw_indexed_pair(const struct halo_native_draw *native, unsigned long primitive_type,
	unsigned long start_index, unsigned long primitive_count, unsigned long handles[2]);
/* native NULL: the record's program, samplers and values kept, only its
indices changed (index_count 0: it draws nothing) */
int halo_native_patch(unsigned long handle, const struct halo_native_draw *native, int textures_from_device,
	const unsigned short *indices, unsigned long index_count);

#endif
