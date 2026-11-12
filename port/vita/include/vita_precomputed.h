/*
VITA_PRECOMPUTED.H

(port, perf/vita-precomputed-draws) The static draws replayed from GXM's
precomputed objects (port/vita/platform/d3d8_gxm_precomputed.inc): the
Vita's version of the Xbox's pre-built push buffers for the structure.

A draw that does not change from frame to frame - the structure's lightmap,
diffuse, specular and fog passes of a material under a lightmap - is drawn
the Direct3D way the first time (its record built on the game's thread, its
programs, textures and states resolved on the worker) and BAKED there into
GXM's precomputed fragment state, vertex state and draw; from then on the
caller asks at the TOP of its draw function, before any Direct3D call, and
when the slot is ready the draw is replayed: an entry in a list record (the
slot, this frame's indices, the live vertex constant snapshots), nothing
hashed, no state block, no record of its own; on the worker sceGxmDrawPrecomputed
with the baked state. The draw's identity is the caller's key (what it
would draw) mixed with the device's hash of the Direct3D state at the hook
(what it would draw it under), so a slot stands for exactly one draw under
exactly one state. The vertex constants the draw wrote between the hook and
its draw call are replayed into the device at each replay, so every vertex
chunk is live. The caller says volatile for a material whose Direct3D calls
depend on time (texture animation, self-illumination): those are never baked.

HALO_PRECOMPUTED_WORLD=0 off (default), 1 on, 2 check: nothing replayed,
every draw of a ready slot compared on the worker with what its replay would
have drawn ("precomputed" line in the log).

Game ABI and VitaSDK ABI alike: scalars only.
*/

#ifndef __HALO_VITA_PRECOMPUTED_H
#define __HALO_VITA_PRECOMPUTED_H

/* 0 off, 1 on, 2 check */
int halo_precomputed_mode(void);
/* the key's slot under the state of this moment: 1 = ready, the caller
replays each of its index ranges with halo_precomputed_replay and ends with
halo_precomputed_end, touching no Direct3D state; 0 = not ready: the caller
draws the Direct3D way as before (that draw is baked into the slot, unless
volatile_draw, or checked against it in check mode) */
int halo_precomputed_begin(unsigned long long key, int volatile_draw);
/* a replay of the slot begun: a triangle list's indices as
IDirect3DDevice8_DrawIndexedPrimitive would read them (D3D__IndexData +
start); 0 when it could not be recorded (the ring full: the draw is lost,
as a Direct3D draw that fails) */
int halo_precomputed_replay(const unsigned short *indices, unsigned long index_count);
void halo_precomputed_end(void);
/* (before halo_precomputed_begin) the indices the hook's draw will read: a
draw record outside them is not the hook's draw */
void halo_precomputed_expect(const unsigned short *indices, unsigned long count);
/* (the end of the caller's draw function, on the plain path) what the plain
draw wrote and left is learned here: a replay leaves the same state */
void halo_precomputed_done(void);
/* (debug) what the last halo_precomputed_begin did: 0 replayed, 1 a new
slot (first sighting), 2 a slot still baking, 3 volatile or refused */
int halo_precomputed_last_outcome(void);
/* (scenario_switch_structure_bsp) the slots dropped: the new BSP's vertex
buffers reuse the addresses */
void halo_precomputed_structure_bsp_switched(void);

/* (rasterizer_xbox.c) the texture binds of a plain hooked draw: noted while
its region is open (halo_precomputed_noting), learned per material at its
end, made again at each replay (rasterizer_precomputed_rebind, the game's) -
the game's texture cache's touches and loads, which the tick reads back, are
then a replay's as they are the plain draw's. A cache call outside a noted
bind (halo_precomputed_bind_unnoted) refuses the material. kind 0:
rasterizer_set_texture (type, usage, definition, sequence); 1:
rasterizer_set_texture_bitmap_data (definition = the bitmap) */
int halo_precomputed_noting(void);
void halo_precomputed_bind_note(int kind, int stage, int type, int usage, long definition, int sequence);
void halo_precomputed_bind_unnoted(void);
void rasterizer_precomputed_rebind(int kind, int stage, int type, int usage, long definition, int sequence);

#endif
