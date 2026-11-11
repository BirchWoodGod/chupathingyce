/* ---------- precomputed draws (vita_precomputed.h; included by d3d8_gxm.c)

The Vita's pre-built push buffers for the structure (perf/vita-precomputed-
draws). A static draw - the caller names it by a key and asks at the top of
its draw function, before any Direct3D call - is drawn the Direct3D way the
first time it is met under a given Direct3D state, and the worker BAKES what
it resolved for it (its programs, textures, fragment uniforms, streams,
fixed-function states) into GXM's precomputed objects (vita_gxm.h). From
then on the game's thread REPLAYS it: an entry in a list record - the slot,
this frame's indices, this frame's vertex constant snapshots - with no state
block, no hash of the material, no record of its own; the worker touches
its textures (the texture cache's entries), sets the baked state and draws
with sceGxmDrawPrecomputed.

What makes a slot: the caller's key (the material, the pass, the vertex
buffers) mixed with the PRE-STATE HASH, the hash of the Direct3D state as it
is at the hook - render states, texture stage states, the textures bound,
the palettes, the targets - cached by d3d_state_serial (a run of replays
changes no state: no rehash). A slot is thus one draw under one state: what
the draw's own Direct3D calls set is a function of the material (the caller
says volatile for the materials whose calls depend on time), and what they
do not set is in the hash. The vertex constants the draw wrote between the
hook and its draw call (-84..-82, the texture transform, chunk B) are logged
with the bake and WRITTEN AGAIN at each replay (constants_store, as the
caller would), so every chunk a replay reads is a live snapshot - nothing
is baked on the vertex side. The fragment uniforms are the bake's (copies).

A texture of a bake may move: the pool recycles its segment, its decode or
more detail lands, a map's streaming. The worker touches each entry at the
replay (vita_texture_entry_touch: kept from recycling, its decode polled)
and compares its control words with the bake's; one that differs has the
entry drawn the plain way with the fresh texture - exactly what the Direct3D
draw would do - and the slot baked again.

HALO_PRECOMPUTED_WORLD: 0 off, 1 on, 2 check - nothing replayed; a draw of a
ready slot is compared on the worker, field by field, with what the replay
would draw, and its constant writes with those the replay would make;
HALO_PRECOMPUTED_SLOTS (2048); HALO_PRECOMPUTED_MB and _VSTATE (vita_gxm.c).
Slots are dropped at a BSP switch and at map unload. */

#define PRECOMPUTED_CONSTANT_WRITES 4
#define PRECOMPUTED_CONSTANT_REGISTERS 8
#define PRECOMPUTED_ENTRIES_PER_FRAME 6144
#define PRECOMPUTED_ENTRIES_PER_LIST 256
#define PRECOMPUTED_PROBES 8
#define PRECOMPUTED_SLOTS_DEFAULT 4096

enum
{
	_precomputed_slot_empty,
	/* a record tagged to bake into it is on its way to the worker */
	_precomputed_slot_baking,
	_precomputed_slot_ready,
	/* never baked: a blend of passes, a render target sampled, the bake failed */
	_precomputed_slot_refused,
};

struct precomputed_material;

struct precomputed_slot
{
	unsigned long long key;
	volatile unsigned char state;
	unsigned char constant_write_count, constant_register_count, pad;
	unsigned long last_frame, rebakes;
	/* the frame a bake was asked for: one not back after a few frames (its
	draw left out on the worker) is asked again */
	unsigned long baking_frame;
	/* the draw as the worker issued it: its programs, layout, streams and
	states (its uniform and texture pointers are the bake's) */
	struct vgxm_draw draw;
	struct vertex_shader_object *program;
	/* per stage: the texture cache's entry (NULL: none, or the zero
	texture), the control words the cache held at the bake, those the bake
	sampled (the sampler applied), the header and palette for a plain get,
	the sampler states */
	const void *texture_entry[D3DTSS_MAXSTAGES];
	unsigned long texture_control[D3DTSS_MAXSTAGES][4];
	unsigned long sampled_control[D3DTSS_MAXSTAGES][4];
	DWORD texture_header[D3DTSS_MAXSTAGES][5];
	const D3DCOLOR *palette[D3DTSS_MAXSTAGES];
	DWORD sampler_state[D3DTSS_MAXSTAGES][6];
	unsigned char texture_bound[D3DTSS_MAXSTAGES];
	/* (the game's thread, at the draw's record) the Direct3D texture objects
	the draw bound and their texture cache datum generations: the bitmap
	the object holds may be evicted and the datum reused (xbox_texture_cache.c
	halo_texture_cache_object_generation) */
	const void *texture_object[D3DTSS_MAXSTAGES];
	unsigned long texture_generation[D3DTSS_MAXSTAGES];
	/* the vertex constant writes between the hook and the draw */
	struct
	{
		unsigned short first, count;
	} constant_write[PRECOMPUTED_CONSTANT_WRITES];
	float constant_values[PRECOMPUTED_CONSTANT_REGISTERS][4];
	struct vgxm_precomputed *baked;
	struct precomputed_material *material;
	/* what the draw leaves in the words that are in its key (the vertex
	shader words and the game's vertex shader state: a draw sets its shader
	only when the game's belief differs, so what it leaves depends on the
	pre-state - the slot's, not the material's), as its last plain draw
	under this key left them */
	DWORD keyed_leftover[10];
	unsigned char keyed_known;
};

/* the device words of the key (precomputed_device_word) */
static const unsigned char precomputed_keyed_words[10] = { 0, 1, 2, 18, 19, 20, 21, 22, 23, 24 };

/* a material by the caller's key: the stages its program samples, known
from its first bake. The pre-state hash covers only those stages' texture
states and textures: what other passes leave on the stages the draw does
not sample (a light's address modes on stage 1, a model's texture) is no
part of what it draws, and on a Halo CE level it changed every frame */
#define PRECOMPUTED_MATERIALS 1024
#define PRECOMPUTED_LEFTOVERS 64
/* the device's words a draw may leave besides the states (precomputed_device_word):
the vertex program, its slot and address, the indices and their base, streams 0-3
(data, stride, in place), the blend-alpha-single flag, the game's vertex shader
runtime state (rasterizer_xbox_vertex_shaders_runtime.c: the shader it believes
is set - a draw sets its own only when that differs - and the packed shaders, 7
words); then three that are only watched (a draw that changes them is never
replayed): the simple fragment, the stream attribute register, the custom
fragment. Words 0-2 and the runtime state are always in the pre-state hash: what
a draw leaves there depends on them */
/* the texture binds a material's plain draw makes (vita_precomputed.h):
made again at each replay */
#define PRECOMPUTED_BINDS 6
struct precomputed_bind
{
	long definition;
	short type, usage, sequence;
	unsigned char kind, stage;
};
#define PRECOMPUTED_VS_RUNTIME_FIRST 18
#define PRECOMPUTED_VS_RUNTIME_WORDS 7
#define PRECOMPUTED_DEVICE_APPLIED 25
#define PRECOMPUTED_DEVICE_WORDS 28
struct precomputed_material
{
	unsigned long long caller;
	volatile unsigned char sampled_mask, known;
	/* the leftovers below are known (a plain draw of the material ended);
	the material is never replayed (its draw left more words than kept, or
	wrote vertex constants after its draw call, or a watched device word) */
	unsigned char leftovers_known, replay_refused;
	/* its plain draw's texture binds known (binds_known), how many, and
	the stages they bind */
	unsigned char binds_known, bind_count, bind_stages, pad;
	struct precomputed_bind binds[PRECOMPUTED_BINDS];
	/* the words the draw's own setters change (learned from the plain
	draws' diffs, growing): the pre-state is what it inherits - the rest */
	unsigned long written_render[(D3DRS_MAX + 31) / 32];
	unsigned long written_stage[D3DTSS_MAXSTAGES];
	unsigned long written_device;
	unsigned char written_texture, written_palette;
	unsigned short leftover_count;
	/* the pre-state hash's state part, kept while the state serial stands */
	unsigned long prestate_serial;
	unsigned long long prestate_hash;
	/* what the draw leaves (the value of every word it writes, as its
	plain draw left it at the end of the caller's draw function): set again
	at each replay, so the state after a replay is the state after the
	Direct3D draw - for the draws that follow, hooked or not
	(precomputed_leftover_code: kind << 13 | stage << 11 | index) */
	unsigned short leftover_code[PRECOMPUTED_LEFTOVERS];
	DWORD leftover_value[PRECOMPUTED_LEFTOVERS];
};

/* the texture stage states the device reads for a draw (the rest - W
addressing, anisotropy, coordinate index, colour key - it never does):
ADDRESSU/V, the filters, the LOD bias, COLORSIGN, ALPHAKILL, the bump
matrix, BORDERCOLOR, the port's wrap-coordinates word */
#define PRECOMPUTED_STAGE_STATES_READ ((1UL << 10) | (1UL << 11) | (1UL << 13) | (1UL << 14) | (1UL << 15) | (1UL << 16) | \
	(1UL << 20) | (1UL << 21) | (1UL << 22) | (1UL << 23) | (1UL << 24) | (1UL << 25) | (1UL << 26) | (1UL << 27) | \
	(1UL << 29) | (1UL << 31))

struct precomputed_entry
{
	struct precomputed_slot *slot;
	const unsigned short *indices;
	unsigned long index_count;
	unsigned char primitive, vertex_chunk_d_registers;
	unsigned short pad;
	const void *vertex_chunks[VITA_VC_CHUNKS];
};

static struct
{
	int mode;
	unsigned long settings_seen;
	unsigned long slot_count, slot_mask;
	struct precomputed_slot *slots;
	struct precomputed_material *materials;
	unsigned long slots_used, materials_used;
	/* (the game's thread) the slot the next draw record bakes into, or
	checks against; the constant writes logged meanwhile */
	struct precomputed_slot *pending;
	int pending_check, pending_overflow;
	unsigned char write_count, register_count;
	struct
	{
		unsigned short first, count;
	} write[PRECOMPUTED_CONSTANT_WRITES];
	float values[PRECOMPUTED_CONSTANT_REGISTERS][4];
	/* (check mode) what the replay would have written, compared at the draw */
	float check_values[PRECOMPUTED_CONSTANT_REGISTERS][4];
	/* the pre-state hash, cached while the state serial stands */
	unsigned long prestate_serial;
	unsigned long long prestate_hash, prestate_stage_hash[D3DTSS_MAXSTAGES];
	int prestate_valid;
	/* the held list record, its entries appended in the frame's arena */
	struct render_record *held;
	struct precomputed_entry *held_entries;
	unsigned long held_count;
	D3DSurface *held_render_target, *held_depth_stencil;
	const struct record_view *held_view;
	const void *held_vertex_uniforms;
	int held_phase, held_sky_depth;
	struct precomputed_entry *arenas[3];
	unsigned long entries_used;
	/* the slot begun (halo_precomputed_begin) for the replays that follow */
	struct precomputed_slot *replaying;
	/* statistics, since the last line */
	unsigned long replays, lists, normal, volatile_draws, baking, bakes, rebakes, refused, fallbacks, skipped,
		ring_full, rehashes, evicted;
	unsigned long check_compared, check_different, check_differences[8], check_constants, check_constants_different;
	unsigned long check_stale, check_fallback_different, check_logged[8];
	/* (check mode) the plain draws' leftovers against what the replay sets */
	unsigned long check_leftovers, check_leftovers_different;
	unsigned long frames;
	unsigned long logged_differences;
	/* (halo_precomputed_structure_bsp_switched, the tick's thread) a flush
	asked for: done on the game's thread at its next hook */
	volatile int flush_requested;
	int last_outcome;
	struct precomputed_material *begin_material;
	/* a plain hooked draw, from its hook to the end of the caller's draw
	function (halo_precomputed_done): the state before it, to learn what it
	writes and what it leaves; the hook's index range (a draw record outside
	it is not the hook's draw); the slot it checks against (check mode) */
	int plain_open, plain_foreign, plain_tail_constants, plain_drew;
	/* the plain region's texture binds (halo_precomputed_bind_note) */
	struct precomputed_bind plain_binds[PRECOMPUTED_BINDS];
	unsigned char plain_bind_count, plain_bind_overflow, plain_unnoted;
	unsigned long rebinds, rebinds_moved, binds_refused;
	const unsigned short *expect_indices;
	unsigned long expect_count;
	struct precomputed_slot *check_slot, *begin_slot;
	DWORD before_render_state[D3DRS_MAX];
	DWORD before_texture_state[D3DTSS_MAXSTAGES][D3DTSS_MAX];
	D3DBaseTexture *before_textures[D3DTSS_MAXSTAGES];
	D3DPalette *before_palettes[D3DTSS_MAXSTAGES];
	DWORD before_device[PRECOMPUTED_DEVICE_WORDS];
	/* leftovers set at the replays (words changed), plain regions ended,
	materials refused */
	unsigned long leftover_words, plains_ended, foreign_draws, materials_refused;
	unsigned long nothing_drawn, texture_moves, orphans, ring_streams, stand_ins;
	/* (slot eviction, the game's thread) bakes of evicted slots, freed by
	the worker: it owns the free list */
	struct vgxm_precomputed *orphan[64];
	volatile unsigned long orphan_put, orphan_take;
} pc;

int halo_precomputed_last_outcome(void)
{
	return pc.last_outcome;
}

static BOOL precomputed_slots_make(void);
static void precomputed_stats_line(unsigned long frames);
static DWORD precomputed_device_word(int index);
static void precomputed_plain_end(void);
static void precomputed_plain_snapshot(void);
static void precomputed_slot_fill(struct precomputed_slot *slot, const struct render_command *command,
	const struct vgxm_draw *draw, struct vgxm_precomputed *baked);

static const char *const precomputed_difference_names[8] = {
	"programs", "layout", "streams", "states", "fragment uniforms", "textures", "primitive", "constants"
};

int halo_precomputed_mode(void)
{
	extern volatile unsigned long halo_settings_generation;

	if (pc.settings_seen != halo_settings_generation || !pc.settings_seen)
	{
		const char *setting = getenv("HALO_PRECOMPUTED_WORLD");
		int mode = setting && *setting ? atoi(setting) : 0;

		if (mode < 0 || mode > 2)
			mode = 0;
		if (!pc.settings_seen)
		{
			const char *slots = getenv("HALO_PRECOMPUTED_SLOTS");
			unsigned long count = slots && *slots ? (unsigned long)atol(slots) : PRECOMPUTED_SLOTS_DEFAULT;
			unsigned long power = 256;

			while (power < count && power < 65536)
				power *= 2;
			pc.slot_count = power;
			pc.slot_mask = power - 1;
		}
		if (mode != pc.mode && pc.slots && pc.mode)
			precomputed_stats_line(pc.frames % 300 ? pc.frames % 300 : 300);
		if (mode != pc.mode && pc.slots)
			platform_log("precomputed draws: mode %d -> %d (since the last line: %lu replays in %lu lists, %lu plain, %lu bakes so far)",
				pc.mode, mode, pc.replays, pc.lists, pc.normal, pc.bakes);
		pc.mode = mode;
		pc.settings_seen = halo_settings_generation ? halo_settings_generation : 1;
		/* (debug) HALO_PRECOMPUTED_ALLOC=1: the slots allocated with the mode
		off too, so an A/B of the draw hash has the same memory layout on
		both sides (uninitialised bytes a vertex format pads with) */
		if (!mode && getenv("HALO_PRECOMPUTED_ALLOC") && atoi(getenv("HALO_PRECOMPUTED_ALLOC")))
			precomputed_slots_make();
	}
	return pc.mode;
}

static BOOL precomputed_slots_make(void)
{
	int index;

	if (pc.slots)
		return TRUE;
	pc.slots = lasting_alloc(pc.slot_count * sizeof(*pc.slots), "precomputed slots");
	pc.materials = lasting_alloc(PRECOMPUTED_MATERIALS * sizeof(*pc.materials), "precomputed materials");
	for (index = 0; index < 3; index++)
		pc.arenas[index] = lasting_alloc(PRECOMPUTED_ENTRIES_PER_FRAME * sizeof(struct precomputed_entry), "precomputed entries");
	if (!pc.slots || !pc.materials || !pc.arenas[0] || !pc.arenas[1] || !pc.arenas[2])
	{
		platform_log("precomputed draws: no memory for %lu slots: off", pc.slot_count);
		pc.mode = 0;
		return FALSE;
	}
	platform_log("precomputed draws: %lu slots (%lu KB), %d entries a frame", pc.slot_count,
		pc.slot_count * sizeof(*pc.slots) / 1024, PRECOMPUTED_ENTRIES_PER_FRAME);
	return TRUE;
}

static int precomputed_pending_draw(void)
{
	return pc.pending != NULL;
}

unsigned long halo_texture_cache_object_generation(const void *hardware_format);

/* (the game's thread) the slot's textures as bound now, and their datum
generations; whether any datum moved on since */
static void precomputed_textures_note_bound(struct precomputed_slot *slot)
{
	int stage;

	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		slot->texture_object[stage] = device.textures[stage];
		slot->texture_generation[stage] = device.textures[stage] ? halo_texture_cache_object_generation(device.textures[stage]) : 0;
	}
}

static BOOL precomputed_textures_moved(const struct precomputed_slot *slot)
{
	int stage;

	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
		if (slot->texture_object[stage] && halo_texture_cache_object_generation(slot->texture_object[stage]) != slot->texture_generation[stage])
			return TRUE;
	return FALSE;
}

static int precomputed_slot_ready(const struct precomputed_slot *slot)
{
	return slot && __atomic_load_n(&slot->state, __ATOMIC_ACQUIRE) == _precomputed_slot_ready;
}

/* ---------- the pre-state hash (the game's thread) */

static unsigned long long precomputed_hash64(unsigned long long hash, const void *data, unsigned long bytes)
{
	const unsigned long *words = data;

	for (bytes /= 4; bytes; bytes--)
		hash = (hash ^ *words++) * 1099511628211ull;
	return hash;
}

static unsigned long long precomputed_prestate_hash(struct precomputed_material *material)
{
	unsigned long long hash;
	unsigned long words[D3DTSS_MAXSTAGES * 6 + 8 + 3 + PRECOMPUTED_VS_RUNTIME_WORDS];
	unsigned long stage_mask = material && material->known ? material->sampled_mask : 0xf;
	int stage, count = 0;

	if (!material)
		return 0;
	if (material->prestate_serial != d3d_state_serial || !material->prestate_hash)
	{
		/* the render states the draw inherits, and the read states of the
		stages it samples that it inherits */
		unsigned long state;

		hash = 1469598103934665603ull;
		for (state = 0; state < D3DRS_MAX; state++)
			if (!(material->written_render[state / 32] & (1UL << (state % 32))))
				hash = (hash ^ D3D__RenderState[state]) * 1099511628211ull;
		for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
		{
			unsigned long read = PRECOMPUTED_STAGE_STATES_READ & ~material->written_stage[stage];

			if (!(stage_mask & (1UL << stage)))
				continue;
			hash = (hash ^ (unsigned long)(stage + 1)) * 1099511628211ull;
			for (state = 0; state < D3DTSS_MAX; state++)
				if (read & (1UL << state))
					hash = (hash ^ D3D__TextureState[stage][state]) * 1099511628211ull;
		}
		material->prestate_hash = hash ? hash : 1;
		material->prestate_serial = d3d_state_serial;
		pc.rehashes++;
	}
	hash = material->prestate_hash;
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		const D3DBaseTexture *texture = device.textures[stage];

		if (!(stage_mask & (1UL << stage)) || (material->written_texture & (1UL << stage)))
			continue;
		words[count++] = (unsigned long)stage;
		words[count++] = texture ? texture->Data : 0;
		words[count++] = texture ? texture->Format : 0;
		words[count++] = texture ? texture->Size : 0;
		words[count++] = texture ? halo_texture_cache_object_generation(texture) : 0;
		if (!(material->written_palette & (1UL << stage)))
			words[count++] = device.palettes[stage] ? device.palettes[stage]->Data : 0;
	}
	words[count++] = device.render_target ? device.render_target->Data : 0;
	words[count++] = device.depth_stencil ? device.depth_stencil->Data : 0;
	words[count++] = (unsigned long)halo_blend_alpha_single;
	words[count++] = (unsigned long)simple_fragment;
	words[count++] = (unsigned long)device.extra_attribute_reg;
	words[count++] = (unsigned long)(size_t)custom_fragment_current.body;
	words[count++] = (unsigned long)device_sky_depth;
	words[count++] = (unsigned long)device.base_vertex_index;
	{
		/* (always: a draw sets its vertex shader only when the game's belief
		differs - what it leaves depends on both) */
		int word;

		words[count++] = precomputed_device_word(0);
		words[count++] = precomputed_device_word(1);
		words[count++] = precomputed_device_word(2);
		for (word = 0; word < PRECOMPUTED_VS_RUNTIME_WORDS; word++)
			words[count++] = precomputed_device_word(PRECOMPUTED_VS_RUNTIME_FIRST + word);
	}
	return precomputed_hash64(hash, words, count * sizeof(words[0]));
}

/* ---------- the materials (by the caller's key) */

static struct precomputed_material *precomputed_material_find(unsigned long long caller)
{
	unsigned long index = (unsigned long)(caller ^ (caller >> 23)) & (PRECOMPUTED_MATERIALS - 1), probe;

	for (probe = 0; probe < PRECOMPUTED_PROBES; probe++, index = (index + 1) & (PRECOMPUTED_MATERIALS - 1))
	{
		struct precomputed_material *material = &pc.materials[index];

		if (material->caller == caller)
			return material;
		if (!material->caller)
		{
			material->caller = caller;
			material->known = 0;
			material->sampled_mask = 0xf;
			pc.materials_used++;
			return material;
		}
	}
	return NULL;
}

/* ---------- the slots */

static struct precomputed_slot *precomputed_slot_find(unsigned long long key, BOOL make)
{
	unsigned long index = (unsigned long)(key ^ (key >> 29)) & pc.slot_mask, probe;
	struct precomputed_slot *oldest = NULL;

	for (probe = 0; probe < PRECOMPUTED_PROBES; probe++, index = (index + 1) & pc.slot_mask)
	{
		struct precomputed_slot *slot = &pc.slots[index];

		if (slot->state != _precomputed_slot_empty || slot->key)
		{
			if (slot->key == key)
				return slot;
			/* (a slot drawn from lately may be in a list the worker has not
			reached: not evicted - it reads the slot) */
			if (slot->state != _precomputed_slot_baking && slot->last_frame + 4 < device.frame &&
				(!oldest || slot->last_frame < oldest->last_frame))
			{
				oldest = slot;
			}
			continue;
		}
		if (!make)
			return NULL;
		pc.slots_used++;
		slot->key = key;
		slot->state = _precomputed_slot_empty;
		slot->last_frame = device.frame;
		return slot;
	}
	if (!make || !oldest)
		return NULL;
	/* (full here: the slot drawn from longest ago gives way; its bake is
	the worker's to free) */
	if (oldest->baked)
	{
		unsigned long put = pc.orphan_put;

		if (put - pc.orphan_take < 64)
		{
			pc.orphan[put % 64] = oldest->baked;
			__atomic_store_n(&pc.orphan_put, put + 1, __ATOMIC_RELEASE);
		}
		else
			pc.orphans++;
	}
	memset(oldest, 0, sizeof(*oldest));
	oldest->key = key;
	oldest->last_frame = device.frame;
	pc.evicted++;
	return oldest;
}

static void precomputed_pending_clear(void)
{
	/* (a bake armed whose draw never came: the plain path drew nothing - a
	Halo 2 material without specular, a run the pass refuses - which is a
	property of the material: not asked again) */
	if (pc.pending && !pc.pending_check && pc.pending->state == _precomputed_slot_baking)
	{
		pc.pending->state = _precomputed_slot_refused;
		pc.nothing_drawn++;
	}
	pc.pending = NULL;
	pc.pending_check = 0;
	pc.pending_overflow = 0;
	pc.write_count = 0;
	pc.register_count = 0;
}

/* (constants_store, the game's thread) a vertex constant write while a bake
is pending: logged for the replay (values as written: the device compares
them with the registers at the replay as it did here) */
static void precomputed_constants_note(unsigned long first, const void *data, unsigned long count)
{
	/* (a write after the hook's draw call: its replay could not make it) */
	if (pc.plain_open && pc.plain_drew)
		pc.plain_tail_constants = 1;
	if (!pc.pending || pc.pending_check || pc.pending_overflow)
		return;
	if (pc.write_count >= PRECOMPUTED_CONSTANT_WRITES || pc.register_count + count > PRECOMPUTED_CONSTANT_REGISTERS)
	{
		pc.pending_overflow = 1;
		return;
	}
	pc.write[pc.write_count].first = (unsigned short)first;
	pc.write[pc.write_count].count = (unsigned short)count;
	pc.write_count++;
	memcpy(pc.values[pc.register_count], data, count * sizeof(pc.values[0]));
	pc.register_count = (unsigned char)(pc.register_count + count);
}

/* (draw_indexed_common, the game's thread) the draw record made while a
slot was pending: tagged to bake into it, or to be checked against it */
static void precomputed_record_tag(struct render_record *record, const WORD *index_data)
{
	struct precomputed_slot *slot = pc.pending;

	if (!pc.plain_open)
		return;
	if (!index_data || index_data < pc.expect_indices || index_data >= pc.expect_indices + pc.expect_count)
	{
		/* not the hook's draw (its indices are not the hook's range): the
		caller's function drew something else - nothing is learned from
		this region, and its slot is not baked from this record */
		pc.plain_foreign = 1;
		pc.foreign_draws++;
		if (slot && !pc.pending_check && slot->state == _precomputed_slot_baking)
			slot->state = _precomputed_slot_empty;
		pc.pending = NULL;
		pc.pending_check = 0;
		pc.pending_overflow = 0;
		pc.write_count = 0;
		pc.register_count = 0;
		return;
	}
	pc.plain_drew = 1;
	if (!slot)
		return;
	record->draw.precomputed = slot;
	if (pc.pending_check)
	{
		/* the constant writes the caller made against those the replay
		would have made (the registers the bake logged) */
		int write, failed = 0;
		unsigned long index = 0;

		for (write = 0; write < slot->constant_write_count; write++)
		{
			unsigned long first = slot->constant_write[write].first, count = slot->constant_write[write].count;

			if (memcmp(&device.constants[first], pc.check_values[index], count * sizeof(pc.check_values[0])))
				failed = 1;
			index += count;
		}
		pc.check_constants++;
		{
			/* (diagnostic) the textures the draw binds now against the bake's:
			another object, or the same object with its header rewritten */
			static unsigned long logged;
			int stage;

			for (stage = 0; stage < D3DTSS_MAXSTAGES && logged < 8; stage++)
			{
				const D3DBaseTexture *texture = device.textures[stage];

				if (!slot->texture_bound[stage])
					continue;
				if (texture != slot->texture_object[stage])
				{
					logged++;
					platform_log("precomputed check: key %016llx stage %d: another texture object %p (gen %lu) than the bake's %p (gen %lu, now %lu): header %08lx vs %08lx",
						slot->key, stage, (const void *)texture, texture ? halo_texture_cache_object_generation(texture) : 0,
						slot->texture_object[stage], slot->texture_generation[stage],
						slot->texture_object[stage] ? halo_texture_cache_object_generation(slot->texture_object[stage]) : 0,
						texture ? (unsigned long)texture->Data : 0, (unsigned long)slot->texture_header[stage][1]);
				}
				else if (texture && (texture->Data != slot->texture_header[stage][1] || texture->Format != slot->texture_header[stage][3] ||
					texture->Size != slot->texture_header[stage][4]))
				{
					logged++;
					platform_log("precomputed check: key %016llx stage %d: the texture object %p's header rewritten: %08lx/%08lx/%08lx was %08lx/%08lx/%08lx (gen %lu, now %lu)",
						slot->key, stage, (const void *)texture, (unsigned long)texture->Data, (unsigned long)texture->Format,
						(unsigned long)texture->Size, (unsigned long)slot->texture_header[stage][1], (unsigned long)slot->texture_header[stage][3],
						(unsigned long)slot->texture_header[stage][4], slot->texture_generation[stage],
						halo_texture_cache_object_generation(texture));
				}
			}
		}
		if (failed)
		{
			pc.check_constants_different++;
			pc.check_differences[7]++;
			if (pc.logged_differences++ < 8)
				platform_log("precomputed check: key %016llx: the constant writes differ (frame %lu)", slot->key, device.frame);
		}
		record->draw.precomputed = slot;
		pc.pending = NULL;
		pc.pending_check = 0;
		return;
	}
	{
		/* a stage bound to a stand-in while its bitmap loads (rasterizer_xbox.c):
		the bake would keep the stand-in - asked again later */
		int stage;

		for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
		{
			const D3DBaseTexture *texture = device.textures[stage];

			if (texture && texture >= &d3d_stand_in_textures[0] && texture < &d3d_stand_in_textures[d3d_stand_in_texture_count])
			{
				slot->state = _precomputed_slot_empty;
				pc.stand_ins++;
				record->draw.precomputed = NULL;
				pc.pending = NULL;
				pc.pending_overflow = 0;
				pc.write_count = 0;
				pc.register_count = 0;
				return;
			}
		}
	}
	if (pc.pending_overflow)
	{
		/* (more constant writes than a slot keeps: not one to bake) */
		slot->state = _precomputed_slot_refused;
		pc.refused++;
		record->draw.precomputed = NULL;
	}
	else
	{
		slot->constant_write_count = pc.write_count;
		slot->constant_register_count = pc.register_count;
		memcpy(slot->constant_write, pc.write, sizeof(slot->constant_write));
		memcpy(slot->constant_values, pc.values, sizeof(slot->constant_values));
		precomputed_textures_note_bound(slot);
		pc.baking++;
	}
	pc.pending = NULL;
	pc.pending_overflow = 0;
	pc.write_count = 0;
	pc.register_count = 0;
}

/* (draw_indexed_common) a tagged record whose streams are ring copies: its
slot is refused for good, the record drawn as any other */
static void precomputed_record_untag(struct render_record *record)
{
	struct precomputed_slot *slot = record->draw.precomputed;

	if (!slot)
		return;
	if (slot->state == _precomputed_slot_baking || slot->state == _precomputed_slot_ready)
	{
		slot->state = _precomputed_slot_refused;
		pc.ring_streams++;
	}
	record->draw.precomputed = NULL;
}

/* ---------- the list records (the game's thread) */

static void replay_commit_held(void)
{
	struct render_record *record = pc.held;

	if (!record)
		return;
	pc.held = NULL;
	record->replay.count = pc.held_count;
	pc.held_count = 0;
	pc.lists++;
	command_commit(record);
}

static struct render_record *replay_list_begin(void)
{
	struct render_record *record;
	const struct record_view *view;
	const void *vertex_uniforms;

	if (pc.entries_used >= PRECOMPUTED_ENTRIES_PER_FRAME)
		return NULL;
	if (!(view = record_view_current()) || !(vertex_uniforms = vertex_uniforms_snapshot(FALSE)))
		return NULL;
	if (!(record = command_begin(_command_replay)))
		return NULL;
	record->phase = (signed char)halo_render_phase;
	record->sky_depth = (unsigned char)device_sky_depth;
	record->immediate = 0;
	record->simple = 0;
	record->cull = 0;
	record->visibility_index = 0;
	record->attribute_count = 0;
	record->stream_count = 0;
	record->replay.entries = &pc.arenas[state_arena_index][pc.entries_used];
	record->replay.count = 0;
	record->replay.view = view;
	record->replay.vertex_uniforms = vertex_uniforms;
	pc.held = record;
	pc.held_entries = &pc.arenas[state_arena_index][pc.entries_used];
	pc.held_count = 0;
	pc.held_render_target = device.render_target;
	pc.held_depth_stencil = device.depth_stencil;
	pc.held_view = view;
	pc.held_vertex_uniforms = vertex_uniforms;
	pc.held_phase = halo_render_phase;
	pc.held_sky_depth = device_sky_depth;
	return record;
}

/* ---------- a plain hooked draw: what it writes, what it leaves (the game's thread) */

void *halo_vertex_shader_runtime_state(unsigned long *bytes);

/* the game's vertex shader runtime state, as bytes */
static unsigned char *precomputed_vs_runtime(void)
{
	static unsigned char *state;

	if (!state)
	{
		unsigned long bytes = 0;
		unsigned char *pointer = halo_vertex_shader_runtime_state(&bytes);

		if (bytes != PRECOMPUTED_VS_RUNTIME_WORDS * 4)
			platform_log("precomputed draws: the vertex shader runtime state is %lu bytes, not %d", bytes, PRECOMPUTED_VS_RUNTIME_WORDS * 4);
		state = pointer;
	}
	return state;
}

static int precomputed_device_keyed(int index)
{
	return index <= 2 || (index >= PRECOMPUTED_VS_RUNTIME_FIRST && index < PRECOMPUTED_VS_RUNTIME_FIRST + PRECOMPUTED_VS_RUNTIME_WORDS);
}

/* the device's words besides the states (PRECOMPUTED_DEVICE_WORDS) */
static DWORD precomputed_device_word(int index)
{
	switch (index)
	{
	case 0: return (DWORD)(size_t)device.vertex_shader;
	case 1: return (DWORD)device.program_address;
	case 2: return (DWORD)(size_t)device.program_slots[0];
	case 3: return (DWORD)device.base_vertex_index;
	case 4: return (DWORD)(size_t)D3D__IndexData;
	case 17: return (DWORD)halo_blend_alpha_single;
	case 25: return (DWORD)simple_fragment;
	case 26: return (DWORD)device.extra_attribute_reg;
	case 27: return (DWORD)(size_t)custom_fragment_current.body;
	case 18: case 19: case 20: case 21: case 22: case 23: case 24:
	{
		DWORD word;

		memcpy(&word, precomputed_vs_runtime() + (index - PRECOMPUTED_VS_RUNTIME_FIRST) * 4, 4);
		return word;
	}
	default:
	{
		int stream = (index - 5) / 3;

		switch ((index - 5) % 3)
		{
		case 0: return device.streams[stream].data;
		case 1: return (DWORD)device.streams[stream].stride;
		default: return (DWORD)device.streams[stream].in_place;
		}
	}
	}
}

static void precomputed_device_word_set(int index, DWORD value)
{
	switch (index)
	{
	case 0: device.vertex_shader = (struct vertex_shader_object *)(size_t)value; break;
	case 1: device.program_address = value; break;
	case 2: device.program_slots[0] = (struct vertex_shader_object *)(size_t)value; break;
	case 3: device.base_vertex_index = value; break;
	case 4: D3D__IndexData = (WORD *)(size_t)value; break;
	case 17: halo_blend_alpha_single = (unsigned char)value; break;
	case 18: case 19: case 20: case 21: case 22: case 23: case 24:
		memcpy(precomputed_vs_runtime() + (index - PRECOMPUTED_VS_RUNTIME_FIRST) * 4, &value, 4);
		break;
	default:
		if (index >= 5 && index < 17)
		{
			int stream = (index - 5) / 3;

			switch ((index - 5) % 3)
			{
			case 0: device.streams[stream].data = value; break;
			case 1: device.streams[stream].stride = value; break;
			default: device.streams[stream].in_place = (BOOL)value; break;
			}
		}
		break;
	}
}

enum
{
	_leftover_render,
	_leftover_stage,
	_leftover_texture,
	_leftover_palette,
	_leftover_device,
};

static DWORD precomputed_leftover_current(unsigned short code)
{
	unsigned long kind = code >> 13, stage = (code >> 11) & 3, index = code & 0x7ff;

	switch (kind)
	{
	case _leftover_render: return D3D__RenderState[index];
	case _leftover_stage: return D3D__TextureState[stage][index];
	case _leftover_texture: return (DWORD)(size_t)device.textures[stage];
	case _leftover_palette: return (DWORD)(size_t)device.palettes[stage];
	default: return precomputed_device_word((int)index);
	}
}

static DWORD precomputed_leftover_before(unsigned short code)
{
	unsigned long kind = code >> 13, stage = (code >> 11) & 3, index = code & 0x7ff;

	switch (kind)
	{
	case _leftover_render: return pc.before_render_state[index];
	case _leftover_stage: return pc.before_texture_state[stage][index];
	case _leftover_texture: return (DWORD)(size_t)pc.before_textures[stage];
	case _leftover_palette: return (DWORD)(size_t)pc.before_palettes[stage];
	default: return pc.before_device[index];
	}
}

/* (a replay) the material's leftovers set, through the stores the setters
use (a changed word marks the state dirty and moves the state serial) */
static void precomputed_leftovers_apply(const struct precomputed_material *material)
{
	unsigned long index;

	for (index = 0; index < material->leftover_count; index++)
	{
		unsigned short code = material->leftover_code[index];
		unsigned long kind = code >> 13, stage = (code >> 11) & 3, word = code & 0x7ff;
		DWORD value = material->leftover_value[index];

		if (precomputed_leftover_current(code) == value)
			continue;
		pc.leftover_words++;
		switch (kind)
		{
		case _leftover_render:
			render_state_store(word, value);
			break;
		case _leftover_stage: texture_state_store(stage, word, value); break;
		case _leftover_texture: device.textures[stage] = (D3DBaseTexture *)(size_t)value; break;
		case _leftover_palette: device.palettes[stage] = (D3DPalette *)(size_t)value; break;
		default: precomputed_device_word_set((int)word, value); break;
		}
	}
}

/* the state before a plain hooked draw */
static void precomputed_plain_snapshot(void)
{
	int index;

	memcpy(pc.before_render_state, D3D__RenderState, sizeof(pc.before_render_state));
	memcpy(pc.before_texture_state, D3D__TextureState, sizeof(pc.before_texture_state));
	memcpy(pc.before_textures, device.textures, sizeof(pc.before_textures));
	memcpy(pc.before_palettes, device.palettes, sizeof(pc.before_palettes));
	for (index = 0; index < PRECOMPUTED_DEVICE_WORDS; index++)
		pc.before_device[index] = precomputed_device_word(index);
	pc.plain_open = 1;
	pc.plain_foreign = 0;
	pc.plain_tail_constants = 0;
	pc.plain_drew = 0;
	pc.plain_bind_count = 0;
	pc.plain_bind_overflow = 0;
	pc.plain_unnoted = 0;
}

int halo_precomputed_noting(void)
{
	return pc.plain_open && !pc.plain_foreign;
}

void halo_precomputed_bind_note(int kind, int stage, int type, int usage, long definition, int sequence)
{
	struct precomputed_bind *bind;

	if (!pc.plain_open || pc.plain_foreign || pc.plain_drew)
	{
		/* (a bind after the hook's draw call: its replay makes the binds
		before - not one to replay) */
		if (pc.plain_open && pc.plain_drew)
			pc.plain_unnoted = 1;
		return;
	}
	if (pc.plain_bind_count >= PRECOMPUTED_BINDS || stage < 0 || stage >= D3DTSS_MAXSTAGES)
	{
		pc.plain_bind_overflow = 1;
		return;
	}
	bind = &pc.plain_binds[pc.plain_bind_count++];
	memset(bind, 0, sizeof(*bind));
	bind->kind = (unsigned char)kind;
	bind->stage = (unsigned char)stage;
	bind->type = (short)type;
	bind->usage = (short)usage;
	bind->definition = definition;
	bind->sequence = (short)sequence;
}

void halo_precomputed_bind_unnoted(void)
{
	if (pc.plain_open)
		pc.plain_unnoted = 1;
}

/* (halo_precomputed_done: the caller's draw function ended) what the plain
draw wrote joins the material's written words; what it left is the
material's leftovers (check mode: compared first with what the replay
would have left) */
static void precomputed_plain_end(void)
{
	struct precomputed_material *material = pc.begin_material;
	unsigned long index;
	int stage;

	if (!pc.plain_open)
		return;
	pc.plain_open = 0;
	pc.plains_ended++;
	if (pc.pending)
		precomputed_pending_clear();
	if (!material || pc.plain_foreign || !pc.plain_drew)
	{
		pc.check_slot = NULL;
		return;
	}
	/* (the words this draw changed: its own from now on) */
	for (index = 0; index < D3DRS_MAX; index++)
		if (D3D__RenderState[index] != pc.before_render_state[index])
			material->written_render[index / 32] |= 1UL << (index % 32);
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		for (index = 0; index < D3DTSS_MAX; index++)
			if (D3D__TextureState[stage][index] != pc.before_texture_state[stage][index])
				material->written_stage[stage] |= 1UL << index;
		if (device.textures[stage] != pc.before_textures[stage])
			material->written_texture |= (unsigned char)(1 << stage);
		if (device.palettes[stage] != pc.before_palettes[stage])
			material->written_palette |= (unsigned char)(1 << stage);
	}
	for (index = 0; index < PRECOMPUTED_DEVICE_WORDS; index++)
		if (precomputed_device_word((int)index) != pc.before_device[index])
			material->written_device |= 1UL << index;
	material->prestate_serial = 0;
	if (pc.plain_tail_constants || (material->written_device >> PRECOMPUTED_DEVICE_APPLIED))
	{
		if (!material->replay_refused)
			pc.materials_refused++;
		material->replay_refused = 1;
	}
	/* its texture binds: learned the first time, the same every time after
	(a function of the material) - else, or a cache call outside a bind,
	never replayed */
	if (pc.plain_bind_overflow || pc.plain_unnoted ||
		(material->binds_known && (material->bind_count != pc.plain_bind_count ||
			memcmp(material->binds, pc.plain_binds, pc.plain_bind_count * sizeof(pc.plain_binds[0])))))
	{
		if (!material->replay_refused)
		{
			pc.materials_refused++;
			pc.binds_refused++;
		}
		material->replay_refused = 1;
	}
	else if (!material->binds_known)
	{
		material->bind_count = pc.plain_bind_count;
		material->bind_stages = 0;
		for (index = 0; index < pc.plain_bind_count; index++)
		{
			material->binds[index] = pc.plain_binds[index];
			material->bind_stages |= (unsigned char)(1 << pc.plain_binds[index].stage);
		}
		material->binds_known = 1;
	}
	if (pc.check_slot && material->leftovers_known)
	{
		/* (check mode) what the replay would have left: the leftovers set
		on the state before - against what the draw left */
		unsigned long different = 0, kept;
		unsigned short code;

		pc.check_leftovers++;
		for (index = 0; index < D3DRS_MAX + D3DTSS_MAXSTAGES * (D3DTSS_MAX + 2) + PRECOMPUTED_DEVICE_APPLIED; index++)
		{
			DWORD replayed;

			if (index < D3DRS_MAX)
				code = (unsigned short)((_leftover_render << 13) | index);
			else if (index < D3DRS_MAX + D3DTSS_MAXSTAGES * D3DTSS_MAX)
				code = (unsigned short)((_leftover_stage << 13) | (((index - D3DRS_MAX) / D3DTSS_MAX) << 11) |
					((index - D3DRS_MAX) % D3DTSS_MAX));
			else if (index < D3DRS_MAX + D3DTSS_MAXSTAGES * (D3DTSS_MAX + 1))
				code = (unsigned short)((_leftover_texture << 13) | ((index - D3DRS_MAX - D3DTSS_MAXSTAGES * D3DTSS_MAX) << 11));
			else if (index < D3DRS_MAX + D3DTSS_MAXSTAGES * (D3DTSS_MAX + 2))
				code = (unsigned short)((_leftover_palette << 13) | ((index - D3DRS_MAX - D3DTSS_MAXSTAGES * (D3DTSS_MAX + 1)) << 11));
			else
				code = (unsigned short)((_leftover_device << 13) | (index - D3DRS_MAX - D3DTSS_MAXSTAGES * (D3DTSS_MAX + 2)));
			replayed = precomputed_leftover_before(code);
			if ((code >> 13) == _leftover_device && precomputed_device_keyed(code & 0x7ff))
			{
				int word;

				for (word = 0; word < 10; word++)
					if (precomputed_keyed_words[word] == (code & 0x7ff))
						replayed = pc.check_slot->keyed_known ? pc.check_slot->keyed_leftover[word] : precomputed_leftover_current(code);
			}
			else
			for (kept = 0; kept < material->leftover_count; kept++)
				if (material->leftover_code[kept] == code)
				{
					replayed = material->leftover_value[kept];
					break;
				}
			if (replayed != precomputed_leftover_current(code))
			{
				if (!different++ && pc.logged_differences++ < 8)
					platform_log("precomputed check: key %016llx: the leftovers differ (frame %lu): kind %u stage %u word %u: replay %08lx, draw %08lx",
						pc.check_slot->key, device.frame, code >> 13, (code >> 11) & 3, code & 0x7ff, (unsigned long)replayed,
						(unsigned long)precomputed_leftover_current(code));
			}
		}
		if (different)
			pc.check_leftovers_different++;
	}
	pc.check_slot = NULL;
	if (pc.begin_slot)
	{
		/* (the slot's: the words of its key, as this draw left them) */
		int word;

		for (word = 0; word < 10; word++)
			pc.begin_slot->keyed_leftover[word] = precomputed_device_word(precomputed_keyed_words[word]);
		pc.begin_slot->keyed_known = 1;
	}
	{
		/* the leftovers: every word the material writes, as it is now */
		unsigned long count = 0;

#define LEFTOVER_ADD(code_value) \
		do { \
			if (count >= PRECOMPUTED_LEFTOVERS) \
				goto too_many; \
			material->leftover_code[count] = (unsigned short)(code_value); \
			material->leftover_value[count] = precomputed_leftover_current((unsigned short)(code_value)); \
			count++; \
		} while (0)
		for (index = 0; index < D3DRS_MAX; index++)
			if (material->written_render[index / 32] & (1UL << (index % 32)))
				LEFTOVER_ADD((_leftover_render << 13) | index);
		for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
		{
			for (index = 0; index < D3DTSS_MAX; index++)
				if (material->written_stage[stage] & (1UL << index))
					LEFTOVER_ADD((_leftover_stage << 13) | (stage << 11) | index);
			if (material->written_texture & (1 << stage))
				LEFTOVER_ADD((_leftover_texture << 13) | (stage << 11));
			if (material->written_palette & (1 << stage))
				LEFTOVER_ADD((_leftover_palette << 13) | (stage << 11));
		}
		for (index = 0; index < PRECOMPUTED_DEVICE_APPLIED; index++)
			if ((material->written_device & (1UL << index)) && !precomputed_device_keyed((int)index))
				LEFTOVER_ADD((_leftover_device << 13) | index);
#undef LEFTOVER_ADD
		material->leftover_count = (unsigned short)count;
		material->leftovers_known = 1;
		return;
too_many:
		if (!material->replay_refused)
			pc.materials_refused++;
		material->replay_refused = 1;
		material->leftover_count = 0;
	}
}

/* (the caller: its draw function's end, on the plain path) */
void halo_precomputed_done(void)
{
	if (pc.plain_open)
		precomputed_plain_end();
}

/* (the caller: before halo_precomputed_begin) the indices the hook's draw
reads: a draw record outside them is not the hook's */
void halo_precomputed_expect(const unsigned short *indices, unsigned long count)
{
	pc.expect_indices = indices;
	pc.expect_count = count;
}

/* (debug) HALO_PRECOMPUTED_LOG_MISSES set: a material met under a new key
names the hashed words that moved since its last key (64 lines) */
#define PRECOMPUTED_LOG_WORDS (D3DRS_MAX + D3DTSS_MAXSTAGES * (D3DTSS_MAX + 6) + 8 + 3 + PRECOMPUTED_VS_RUNTIME_WORDS)
static void precomputed_log_miss(struct precomputed_material *material, unsigned long long key)
{
	static DWORD *seen;
	static unsigned long long *seen_key, *seen_signature;
	static unsigned long logged, from_frame = (unsigned long)-1;
	unsigned long long signature;
	DWORD words[PRECOMPUTED_LOG_WORDS];
	unsigned long count = 0, index, stage_mask = material->known ? material->sampled_mask : 0xf, slot_index;
	DWORD *last;
	int stage;

	if (!seen)
	{
		seen = lasting_alloc(PRECOMPUTED_MATERIALS * PRECOMPUTED_LOG_WORDS * sizeof(DWORD), "precomputed debug");
		seen_key = lasting_alloc(PRECOMPUTED_MATERIALS * sizeof(*seen_key), "precomputed debug");
		seen_signature = lasting_alloc(PRECOMPUTED_MATERIALS * sizeof(*seen_signature), "precomputed debug");
		if (!seen || !seen_key || !seen_signature)
			return;
		memset(seen_key, 0, PRECOMPUTED_MATERIALS * sizeof(*seen_key));
		from_frame = (unsigned long)atol(getenv("HALO_PRECOMPUTED_LOG_MISSES"));
	}
	/* (what the material hashes - its written words, its stages: a key that
	moves with it is the learning, not a miss) */
	signature = precomputed_hash64(1469598103934665603ull, material->written_render, sizeof(material->written_render));
	signature = precomputed_hash64(signature, material->written_stage, sizeof(material->written_stage));
	signature ^= ((unsigned long long)material->written_texture << 8) | ((unsigned long long)material->written_palette << 16) |
		((unsigned long long)stage_mask << 24) | ((unsigned long long)material->written_device << 32);
	/* (the words as precomputed_prestate_hash takes them; one not hashed is 0) */
	for (index = 0; index < D3DRS_MAX; index++)
		words[count++] = (material->written_render[index / 32] & (1UL << (index % 32))) ? 0 : D3D__RenderState[index];
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		unsigned long read = (stage_mask & (1UL << stage)) ? PRECOMPUTED_STAGE_STATES_READ & ~material->written_stage[stage] : 0;
		const D3DBaseTexture *texture = device.textures[stage];
		int textured = (stage_mask & (1UL << stage)) && !(material->written_texture & (1UL << stage));

		for (index = 0; index < D3DTSS_MAX; index++)
			words[count++] = (read & (1UL << index)) ? D3D__TextureState[stage][index] : 0;
		words[count++] = textured && texture ? texture->Data : 0;
		words[count++] = textured && texture ? texture->Format : 0;
		words[count++] = textured && texture ? texture->Size : 0;
		words[count++] = textured && texture ? halo_texture_cache_object_generation(texture) : 0;
		words[count++] = textured && !(material->written_palette & (1UL << stage)) && device.palettes[stage] ? device.palettes[stage]->Data : 0;
		words[count++] = 0;
	}
	words[count++] = device.render_target ? device.render_target->Data : 0;
	words[count++] = device.depth_stencil ? device.depth_stencil->Data : 0;
	words[count++] = (DWORD)halo_blend_alpha_single;
	words[count++] = (DWORD)simple_fragment;
	words[count++] = (DWORD)device.extra_attribute_reg;
	words[count++] = (DWORD)(size_t)custom_fragment_current.body;
	words[count++] = (DWORD)device_sky_depth;
	words[count++] = (DWORD)device.base_vertex_index;
	words[count++] = precomputed_device_word(0);
	words[count++] = precomputed_device_word(1);
	words[count++] = precomputed_device_word(2);
	for (index = 0; index < PRECOMPUTED_VS_RUNTIME_WORDS; index++)
		words[count++] = precomputed_device_word(PRECOMPUTED_VS_RUNTIME_FIRST + (int)index);
	slot_index = (unsigned long)(material - pc.materials);
	last = &seen[slot_index * PRECOMPUTED_LOG_WORDS];
	if (seen_key[slot_index] && seen_key[slot_index] != key && seen_signature[slot_index] == signature && device.frame >= from_frame)
	{
		struct precomputed_slot *slot = precomputed_slot_find(key, FALSE);

		if ((!slot || slot->state == _precomputed_slot_empty) && logged < 96)
		{
			char list[512];
			unsigned long length = 0;

			logged++;
			list[0] = 0;
			for (index = 0; index < count && length < sizeof(list) - 48; index++)
				if (words[index] != last[index])
				{
					const char *part = index < D3DRS_MAX ? "rs" : index < D3DRS_MAX + D3DTSS_MAXSTAGES * (D3DTSS_MAX + 6) ? "stage" : "misc";
					unsigned long at = index < D3DRS_MAX ? index : index < D3DRS_MAX + D3DTSS_MAXSTAGES * (D3DTSS_MAX + 6) ?
						index - D3DRS_MAX : index - D3DRS_MAX - D3DTSS_MAXSTAGES * (D3DTSS_MAX + 6);

					if (index >= D3DRS_MAX && index < D3DRS_MAX + D3DTSS_MAXSTAGES * (D3DTSS_MAX + 6))
						length += (unsigned long)snprintf(list + length, sizeof(list) - length, " stage%lu.%lu %lx->%lx",
							at / (D3DTSS_MAX + 6), at % (D3DTSS_MAX + 6), (unsigned long)last[index], (unsigned long)words[index]);
					else
						length += (unsigned long)snprintf(list + length, sizeof(list) - length, " %s%lu %lx->%lx", part, at,
							(unsigned long)last[index], (unsigned long)words[index]);
				}
			platform_log("precomputed miss: material %016llx (frame %lu, stages %x):%s", material->caller, device.frame,
				(unsigned)stage_mask, list);
		}
	}
	seen_key[slot_index] = key;
	seen_signature[slot_index] = signature;
	memcpy(last, words, count * sizeof(DWORD));
}

int halo_precomputed_begin(unsigned long long key, int volatile_draw)
{
	struct precomputed_slot *slot;
	int mode = halo_precomputed_mode();

	pc.replaying = NULL;
	pc.begin_material = NULL;
	pc.begin_slot = NULL;
	/* (a plain region the caller never ended: nothing learned from it) */
	if (pc.plain_open)
	{
		pc.plain_foreign = 1;
		precomputed_plain_end();
	}
	if (pc.pending)
		precomputed_pending_clear();
	if (__atomic_load_n(&pc.flush_requested, __ATOMIC_ACQUIRE))
	{
		__atomic_store_n(&pc.flush_requested, 0, __ATOMIC_RELEASE);
		precomputed_flush("structure BSP switched", TRUE);
	}
	if (!mode || !device.gpu_ready || !commands || worker_enabled <= 0)
		return 0;
	if (!pc.slots && !precomputed_slots_make())
		return 0;
	if (volatile_draw || custom_fragment_current.body || device.extra_attribute_reg >= 0 || device.visibility_test_active ||
		command_hold || !device.render_target)
	{
		pc.volatile_draws++;
		pc.last_outcome = 3;
		return 0;
	}
	{
		struct precomputed_material *material = precomputed_material_find(key);
		static int log_on = -1;

		if (log_on < 0)
			log_on = getenv("HALO_PRECOMPUTED_LOG_MISSES") != NULL;
		if (!material || material->replay_refused)
		{
			pc.normal++;
			pc.last_outcome = 3;
			return 0;
		}
		(void)__atomic_load_n(&material->known, __ATOMIC_ACQUIRE);
		key = precomputed_hash64(precomputed_prestate_hash(material), &key, sizeof(key));
		pc.begin_material = material;
		if (log_on)
			precomputed_log_miss(material, key);
	}
	if (!key)
		key = 1;
	if (!(slot = precomputed_slot_find(key, TRUE)))
	{
		pc.normal++;
		pc.last_outcome = 3;
		precomputed_plain_snapshot();
		return 0;
	}
	pc.last_outcome = slot->state == _precomputed_slot_empty ? 1 : slot->state == _precomputed_slot_ready ? 0 :
		slot->state == _precomputed_slot_baking ? 2 : 3;
	slot->last_frame = device.frame;
	slot->material = pc.begin_material;
	pc.begin_slot = slot;
	if (slot->state == _precomputed_slot_baking && device.frame > slot->baking_frame + 8)
		slot->state = _precomputed_slot_empty;
	if (slot->state == _precomputed_slot_ready && precomputed_textures_moved(slot))
	{
		slot->state = _precomputed_slot_empty;
		pc.texture_moves++;
	}
	if (slot->state == _precomputed_slot_ready && (!pc.begin_material->leftovers_known || pc.begin_material->replay_refused ||
		!pc.begin_material->binds_known || !slot->keyed_known))
	{
		/* (what the draw leaves is not known yet: drawn the plain way, which
		learns it) */
		pc.normal++;
		precomputed_plain_snapshot();
		return 0;
	}
	if (slot->state == _precomputed_slot_ready)
	{
		if (mode == 2)
		{
			/* checked: the draw goes the Direct3D way, compared on the
			worker; the constant writes it makes compared here, what it
			leaves at its end (precomputed_plain_end) */
			pc.pending = slot;
			pc.pending_check = 1;
			memcpy(pc.check_values, slot->constant_values, sizeof(pc.check_values));
			pc.normal++;
			precomputed_plain_snapshot();
			pc.check_slot = slot;
			return 0;
		}
		{
			/* the texture binds the draw would have made (the game's texture
			cache touched and loading as for the plain draw); a texture they
			bind now that is not the bake's (a bitmap evicted and read again,
			a stand-in while it loads): drawn the plain way, which binds
			them again - the same binds within the frame - and baked again */
			struct precomputed_material *material = pc.begin_material;
			int bind, stage;

			for (bind = 0; bind < material->bind_count; bind++)
				rasterizer_precomputed_rebind(material->binds[bind].kind, material->binds[bind].stage, material->binds[bind].type,
					material->binds[bind].usage, material->binds[bind].definition, material->binds[bind].sequence);
			pc.rebinds += material->bind_count;
			for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
				if ((material->bind_stages & (1 << stage)) && (const void *)device.textures[stage] != slot->texture_object[stage])
					break;
			if (stage < D3DTSS_MAXSTAGES)
			{
				slot->state = _precomputed_slot_empty;
				pc.rebinds_moved++;
				pc.normal++;
				pc.last_outcome = 3;
				precomputed_plain_snapshot();
				pc.plain_foreign = 1;
				return 0;
			}
		}
		{
			/* the constant writes the draw would have made */
			int write;
			unsigned long index = 0;

			for (write = 0; write < slot->constant_write_count; write++)
			{
				constants_store(slot->constant_write[write].first, slot->constant_values[index], slot->constant_write[write].count);
				index += slot->constant_write[write].count;
			}
		}
		/* what the draw would have left, for the draws that follow */
		precomputed_leftovers_apply(pc.begin_material);
		{
			int word;

			for (word = 0; word < 10; word++)
				if (precomputed_device_word(precomputed_keyed_words[word]) != slot->keyed_leftover[word])
				{
					precomputed_device_word_set(precomputed_keyed_words[word], slot->keyed_leftover[word]);
					pc.leftover_words++;
				}
		}
		pc.replaying = slot;
		return 1;
	}
	pc.normal++;
	precomputed_plain_snapshot();
	if (slot->state == _precomputed_slot_empty)
	{
		slot->state = _precomputed_slot_baking;
		slot->baking_frame = device.frame;
		pc.pending = slot;
		pc.pending_check = 0;
		pc.pending_overflow = 0;
		pc.write_count = 0;
		pc.register_count = 0;
	}
	return 0;
}

int halo_precomputed_replay(const unsigned short *indices, unsigned long index_count)
{
	struct precomputed_slot *slot = pc.replaying;
	struct precomputed_entry *entry;
	const struct record_view *view;
	const void *vertex_uniforms;
	struct render_record scratch;

	if (!slot || !indices || !index_count)
		return 0;
	/* the list this entry joins: the held one while the targets, the view,
	the vm snapshot, the phase and the sky flag are its; else a new one */
	view = record_view_current();
	vertex_uniforms = vertex_uniforms_snapshot(FALSE);
	if (!view || !vertex_uniforms)
		return 0;
	if (pc.held && (pc.held_render_target != device.render_target || pc.held_depth_stencil != device.depth_stencil ||
		pc.held_view != view || pc.held_vertex_uniforms != vertex_uniforms || pc.held_phase != halo_render_phase ||
		pc.held_sky_depth != device_sky_depth || pc.held_count >= PRECOMPUTED_ENTRIES_PER_LIST ||
		(unsigned long)(pc.held_entries - pc.arenas[state_arena_index]) + pc.held_count != pc.entries_used))
	{
		replay_commit_held();
	}
	if (!pc.held && !replay_list_begin())
	{
		pc.ring_full++;
		return 0;
	}
	entry = &pc.held_entries[pc.held_count];
	entry->slot = slot;
	entry->primitive = (unsigned char)gxm_primitive(D3DPT_TRIANGLELIST);
	entry->index_count = index_count;
	if (memory_is_static(indices, index_count * sizeof(unsigned short)))
		entry->indices = indices;
	else if ((entry->indices = index_reuse_find(indices, index_count)) != NULL)
		stats.reused_indices += index_count * sizeof(WORD);
	else
	{
		entry->indices = ring_copy(indices, index_count * sizeof(unsigned short));
		stats.copied_indices += index_count * sizeof(WORD);
		if (!entry->indices)
		{
			pc.ring_full++;
			return 0;
		}
		index_reuse_keep(indices, index_count, entry->indices);
	}
	/* the live chunks the bake's program reads (constants_snapshot works
	on a record: a scratch one) */
	if (!constants_snapshot(slot->program, &scratch))
	{
		pc.ring_full++;
		return 0;
	}
	memcpy(entry->vertex_chunks, scratch.draw.vertex_chunks, sizeof(entry->vertex_chunks));
	entry->vertex_chunk_d_registers = scratch.vertex_chunk_d_registers;
	pc.held_count++;
	pc.entries_used++;
	pc.replays++;
	stats.draws++;
	draw_counter_stream++;
	return 1;
}

void halo_precomputed_end(void)
{
	pc.replaying = NULL;
}

/* the "precomputed:" line: per-frame rates over FRAMES, then the rates restart */
static void precomputed_stats_line(unsigned long frames)
{
	if (!frames)
		frames = 1;
	{
		unsigned long bakes_alive = 0, bytes = vgxm_precomputed_bytes(&bakes_alive);

		platform_log("precomputed: mode %d: %lu replays/frame in %lu lists, %lu plain (%lu volatile, %lu baking); slots "
			"%lu/%lu (%lu materials), %lu bakes %lu rebakes %lu refused (%lu drew nothing, %lu ring streams, %lu stand-ins) %lu evicted, %lu fallback draws, %lu skipped, %lu ring-full, "
			"%lu rehashes/frame, %lu leftover words/frame, %lu foreign draws, %lu materials refused, %lu texture moves; bakes alive %lu, %lu KB; check %lu compared %lu different (%lu %lu %lu %lu %lu %lu %lu), "
			"constants %lu/%lu different; %lu stale (fallback %lu different); leftovers %lu/%lu different; texture binds made again "
			"%lu/frame (%lu moved), %lu materials refused for their binds",
			pc.mode, pc.replays / frames, pc.lists / frames, pc.normal / frames, pc.volatile_draws / frames,
			pc.baking / frames, pc.slots_used, pc.slot_count, pc.materials_used, pc.bakes, pc.rebakes, pc.refused, pc.nothing_drawn, pc.ring_streams, pc.stand_ins, pc.evicted, pc.fallbacks,
			pc.skipped, pc.ring_full, pc.rehashes / frames, pc.leftover_words / frames, pc.foreign_draws, pc.materials_refused, pc.texture_moves, bakes_alive, bytes / 1024, pc.check_compared, pc.check_different,
			pc.check_differences[0], pc.check_differences[1], pc.check_differences[2], pc.check_differences[3],
			pc.check_differences[4], pc.check_differences[5], pc.check_differences[6], pc.check_constants_different,
			pc.check_constants, pc.check_stale, pc.check_fallback_different, pc.check_leftovers_different, pc.check_leftovers,
			pc.rebinds / frames, pc.rebinds_moved, pc.binds_refused);
	}
	pc.replays = pc.lists = pc.normal = pc.volatile_draws = pc.baking = pc.rehashes = pc.leftover_words = pc.rebinds = 0;
}

/* (record_state_frame_end) */
static void precomputed_frame_end(void)
{
	replay_commit_held();
	precomputed_pending_clear();
	pc.replaying = NULL;
	pc.entries_used = 0;
	if (pc.plain_open)
	{
		pc.plain_foreign = 1;
		precomputed_plain_end();
	}
	pc.frames++;
	if (pc.mode && pc.frames % 300 == 0)
		precomputed_stats_line(300);
}

/* every slot dropped (a BSP or a map gone); with wait, after the worker has
drawn everything recorded (the lists reference the slots) */
static void precomputed_flush(const char *why, BOOL wait)
{
	unsigned long index, alive = 0;

	if (!pc.slots)
		return;
	replay_commit_held();
	precomputed_pending_clear();
	pc.replaying = NULL;
	if (wait && worker_enabled > 0)
		worker_wait_presented(0);
	for (index = 0; index < pc.slot_count; index++)
	{
		struct precomputed_slot *slot = &pc.slots[index];

		if (slot->baked)
		{
			vgxm_precomputed_free(slot->baked);
			alive++;
		}
	}
	memset(pc.slots, 0, pc.slot_count * sizeof(*pc.slots));
	memset(pc.materials, 0, PRECOMPUTED_MATERIALS * sizeof(*pc.materials));
	pc.slots_used = 0;
	pc.materials_used = 0;
	pc.prestate_valid = 0;
	if (alive)
		platform_log("precomputed draws: %lu bakes dropped (%s)", alive, why);
}

void halo_precomputed_structure_bsp_switched(void)
{
	__atomic_store_n(&pc.flush_requested, 1, __ATOMIC_RELEASE);
}

/* ---------- the worker's side */

/* (bind_recorded_textures) a stage's texture as the worker resolved it:
the cache's entry (NULL: the zero texture, or none) and whether a bake
could keep it (not a render target, not a linear texture, decoded) */
static void precomputed_texture_note(struct render_command *command, int stage, const void *entry,
	const struct vgxm_texture *source, BOOL bakeable)
{
	command->texture_entry[stage] = entry;
	command->texture_source[stage] = source;
	if (!bakeable)
		command->texture_unbakeable = TRUE;
}

/* (the worker) a bake's texture as it stands now: the entry's fast path, or -
when that declines (the memory watch moved on: any texture the game's cache
read meanwhile) - the full lookup by the bake's header, which re-validates the
entry; NULL when the bitmap's memory changed or another entry answers */
static const struct vgxm_texture *precomputed_texture_now(const struct precomputed_slot *slot, int stage)
{
	const struct vgxm_texture *texture = vita_texture_entry_touch(slot->texture_entry[stage], 1);
	struct xgpu_texture_description description;

	if (texture)
		return texture;
	texture = vita_texture_get(slot->texture_header[stage], slot->palette[stage], &description, 1);
	if (!texture || vita_texture_last_entry() != slot->texture_entry[stage])
		return NULL;
	return texture;
}

/* (execute_draw, before the draw) a draw of a ready slot in check mode
against what its replay would draw */
static void precomputed_check(struct render_command *command, const struct vgxm_draw *draw)
{
	struct precomputed_slot *slot = command->precomputed;
	const struct vgxm_draw *baked = &slot->draw;
	unsigned long differences = 0;
	int stage, index;

	if (slot->state != _precomputed_slot_ready || !slot->baked)
		return;
	pc.check_compared++;
	{
		/* a texture of the bake no longer as baked: the replay would have
		drawn this entry the plain way with the fresh textures and baked
		again - that path checked here: the textures it would bind against
		the draw's, then the slot baked again from this draw */
		BOOL stale = FALSE;

		for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
		{
			const struct vgxm_texture *texture;

			if (!slot->texture_entry[stage])
				continue;
			texture = precomputed_texture_now(slot, stage);
			if (!texture || memcmp(texture->control, slot->texture_control[stage], sizeof(slot->texture_control[stage])))
				stale = TRUE;
		}
		if (stale)
		{
			struct vgxm_precomputed *fresh;
			int failed = 0;

			pc.check_stale++;
			for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
			{
				const struct vgxm_texture *source;
				struct xgpu_texture_description description;
				struct vgxm_texture sampled;
				DWORD *state = slot->sampler_state[stage];
				DWORD mip_filter = state[2];

				if (!slot->texture_bound[stage] || !slot->texture_entry[stage])
					continue;
				source = vita_texture_get(slot->texture_header[stage], slot->palette[stage], &description, 1);
				if (!source)
				{
					source = vgxm_zero_texture(0);
					mip_filter = D3DTEXF_NONE;
				}
				else if (description.levels <= 1)
					mip_filter = D3DTEXF_NONE;
				if (!source)
					continue;
				sampled = *source;
				vgxm_texture_set_sampler(&sampled, state[0], state[1], mip_filter, state[3], state[4], dword_to_float(state[5]));
				if (!draw->textures[stage] || memcmp(sampled.control, draw->textures[stage]->control, sizeof(sampled.control)))
					failed = 1;
			}
			if (failed)
			{
				pc.check_fallback_different++;
				if (pc.logged_differences++ < 8)
					platform_log("precomputed check: key %016llx: the fallback's textures differ from the draw's (frame %lu)", slot->key,
						device.frame);
			}
			if ((fresh = vgxm_precomputed_bake(draw)) != NULL)
			{
				precomputed_slot_fill(slot, command, draw, fresh);
				slot->rebakes++;
				pc.rebakes++;
			}
			return;
		}
	}
	if (draw->vertex_shader != baked->vertex_shader || draw->fragment_shader != baked->fragment_shader)
		differences |= 1UL << 0;
	if (draw->attribute_count != baked->attribute_count ||
		memcmp(draw->attributes, baked->attributes, draw->attribute_count * sizeof(draw->attributes[0])))
	{
		differences |= 1UL << 1;
	}
	if (draw->stream_count != baked->stream_count || memcmp(draw->streams, baked->streams, draw->stream_count * sizeof(draw->streams[0])) ||
		memcmp(draw->strides, baked->strides, draw->stream_count * sizeof(draw->strides[0])))
	{
		differences |= 1UL << 2;
	}
	if (memcmp(&draw->depth_test, &baked->depth_test,
		offsetof(struct vgxm_draw, color_write) + sizeof(draw->color_write) - offsetof(struct vgxm_draw, depth_test)) ||
		draw->cull != baked->cull || draw->depth_bias_slope != baked->depth_bias_slope ||
		draw->depth_bias_units != baked->depth_bias_units)
	{
		differences |= 1UL << 3;
	}
	for (index = 0; index < 2; index++)
	{
		const void *copy = vgxm_precomputed_uniforms(slot->baked, index);
		unsigned long bytes = index == 0 ? 18 * 16 : 15 * 16;

		if ((draw->fragment_uniforms[index] != NULL) != (copy != NULL) ||
			(copy && memcmp(draw->fragment_uniforms[index], copy, bytes)))
		{
			differences |= 1UL << 4;
		}
	}
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		if ((draw->textures[stage] != NULL) != (slot->texture_bound[stage] != 0) ||
			(draw->textures[stage] && memcmp(draw->textures[stage]->control, slot->sampled_control[stage], 16)))
		{
			differences |= 1UL << 5;
		}
	}
	if (draw->primitive != baked->primitive)
		differences |= 1UL << 6;
	if (differences)
	{
		pc.check_different++;
		for (index = 0; index < 7; index++)
			if (differences & (1UL << index))
				pc.check_differences[index]++;
		for (index = 0; index < 7; index++)
			if ((differences & (1UL << index)) && pc.check_logged[index] < 4)
				break;
		if (index < 7 && pc.check_logged[index]++ < 4)
		{
			char names[128];
			unsigned long length = 0;

			names[0] = 0;
			for (index = 0; index < 7; index++)
				if ((differences & (1UL << index)) && length < sizeof(names) - 24)
					length += (unsigned long)snprintf(names + length, sizeof(names) - length, "%s%s", length ? ", " : "", precomputed_difference_names[index]);
			platform_log("precomputed check: key %016llx differs: %s (frame %lu, program %lu/%lu vs %lu/%lu, streams %p %p vs %p %p, "
				"stages %d%d%d%d vs %d%d%d%d)", slot->key, names, device.frame, draw->vertex_shader, draw->fragment_shader,
				baked->vertex_shader, baked->fragment_shader, draw->streams[0], draw->streams[1], baked->streams[0], baked->streams[1],
				draw->textures[0] != NULL, draw->textures[1] != NULL, draw->textures[2] != NULL, draw->textures[3] != NULL,
				slot->texture_bound[0], slot->texture_bound[1], slot->texture_bound[2], slot->texture_bound[3]);
			for (index = 0; index < 2; index++)
			{
				const float *copy = vgxm_precomputed_uniforms(slot->baked, index), *now = draw->fragment_uniforms[index];
				unsigned long rows = index == 0 ? 18 : 15, row;
				char list[160];
				unsigned long length = 0;

				list[0] = 0;
				for (row = 0; copy && now && row < rows && length < sizeof(list) - 60; row++)
					if (memcmp(copy + row * 4, now + row * 4, 16))
						length += (unsigned long)snprintf(list + length, sizeof(list) - length, " %lu (%g %g %g %g -> %g %g %g %g)", row,
							copy[row * 4], copy[row * 4 + 1], copy[row * 4 + 2], copy[row * 4 + 3],
							now[row * 4], now[row * 4 + 1], now[row * 4 + 2], now[row * 4 + 3]);
				if (length)
					platform_log("  fragment uniforms %d rows differing:%s (combiners %lu, modes %08lx, stage 0 %08lx)", index, list,
						(unsigned long)(command->key.combiner_state[D3DRS_PSCOMBINERCOUNT] & 0xff),
						(unsigned long)command->key.texture_modes, (unsigned long)command->texture_header[0][1]);
			}
			for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
			{
				if (!draw->textures[stage] && !slot->texture_bound[stage])
					continue;
				platform_log("  stage %d: header %08lx/%08lx/%08lx vs %08lx/%08lx/%08lx, object %p gen %lu (now %lu), control %08lx.. vs %08lx..",
					stage, (unsigned long)command->texture_header[stage][1], (unsigned long)command->texture_header[stage][3],
					(unsigned long)command->texture_header[stage][4], (unsigned long)slot->texture_header[stage][1],
					(unsigned long)slot->texture_header[stage][3], (unsigned long)slot->texture_header[stage][4],
					slot->texture_object[stage], slot->texture_generation[stage],
					slot->texture_object[stage] ? halo_texture_cache_object_generation(slot->texture_object[stage]) : 0,
					draw->textures[stage] ? draw->textures[stage]->control[2] : 0, slot->sampled_control[stage][2]);
			}
		}
	}
}

/* the slot's copy of a draw as the worker resolved it, with its bake */
static void precomputed_slot_fill(struct precomputed_slot *slot, const struct render_command *command,
	const struct vgxm_draw *draw, struct vgxm_precomputed *baked)
{
	int stage;

	slot->draw = *draw;
	slot->program = command->program;
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		slot->texture_entry[stage] = command->texture_entry[stage];
		slot->texture_bound[stage] = draw->textures[stage] != NULL;
		if (command->texture_source[stage])
			memcpy(slot->texture_control[stage], command->texture_source[stage]->control, sizeof(slot->texture_control[stage]));
		else
			memset(slot->texture_control[stage], 0, sizeof(slot->texture_control[stage]));
		if (draw->textures[stage])
			memcpy(slot->sampled_control[stage], draw->textures[stage]->control, sizeof(slot->sampled_control[stage]));
		memcpy(slot->texture_header[stage], command->texture_header[stage], sizeof(slot->texture_header[stage]));
		slot->palette[stage] = command->palette[stage];
		memcpy(slot->sampler_state[stage], command->sampler_state[stage], sizeof(slot->sampler_state[stage]));
	}
	if (slot->baked && slot->baked != baked)
		vgxm_precomputed_free(slot->baked);
	slot->baked = baked;
	if (slot->material)
	{
		unsigned char mask = 0;

		for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
			if (command->key.sampler_type[stage] != _xgpu_sampler_none)
				mask |= (unsigned char)(1 << stage);
		slot->material->sampled_mask = mask;
		__atomic_store_n(&slot->material->known, 1, __ATOMIC_RELEASE);
	}
	while (pc.orphan_take != __atomic_load_n(&pc.orphan_put, __ATOMIC_ACQUIRE))
	{
		vgxm_precomputed_free(pc.orphan[pc.orphan_take % 64]);
		pc.orphan_take++;
	}
}

/* (execute_draw, after the draw was issued) the draw baked into its slot */
static void precomputed_bake(struct render_command *command, const struct vgxm_draw *draw, int blend_passes)
{
	struct precomputed_slot *slot = command->precomputed;
	struct vgxm_precomputed *baked;
	int stage;

	if (!slot || slot->state != _precomputed_slot_baking)
		return;
	if (blend_passes || command->custom || command->sky_depth || command->segment_count > 1 || command->texture_unbakeable ||
		command->immediate || draw->visibility_index || draw->vertex_extra || command->native)
	{
		slot->state = _precomputed_slot_refused;
		pc.refused++;
		return;
	}
	if (!draw->fragment_uniforms[0] || !draw->fragment_uniforms[1] || !draw->vertex_shader || !draw->fragment_shader)
	{
		/* (not this time: a snapshot missing, a program still compiling) */
		slot->state = _precomputed_slot_empty;
		return;
	}
	if (!(baked = vgxm_precomputed_bake(draw)))
	{
		slot->state = _precomputed_slot_refused;
		pc.refused++;
		return;
	}
	precomputed_slot_fill(slot, command, draw, baked);
	pc.bakes++;
	__atomic_store_n(&slot->state, _precomputed_slot_ready, __ATOMIC_RELEASE);
}

/* an entry of a list record drawn: from the bake while its textures are as
baked, else the plain way with the fresh textures, and baked again */
static void replay_entry(const struct render_record *record, const struct precomputed_entry *entry, BOOL has_depth)
{
	static struct vgxm_texture sampled[D3DTSS_MAXSTAGES];
	struct precomputed_slot *slot = entry->slot;
	struct vgxm_draw draw;
	BOOL stale = FALSE;
	int stage;

	if (__atomic_load_n(&slot->state, __ATOMIC_ACQUIRE) != _precomputed_slot_ready || !slot->baked)
	{
		pc.skipped++;
		return;
	}
	draw = slot->draw;
	draw.indices = entry->indices;
	draw.index_count = entry->index_count;
	draw.primitive = entry->primitive;
	draw.visibility_index = 0;
	memcpy(draw.vertex_chunks, entry->vertex_chunks, sizeof(draw.vertex_chunks));
	draw.vertex_chunk_d_registers = entry->vertex_chunk_d_registers;
	draw.vertex_uniforms = record->replay.vertex_uniforms;
	memcpy(draw.viewport_offset, record->replay.view->viewport_offset, sizeof(draw.viewport_offset));
	memcpy(draw.viewport_scale, record->replay.view->viewport_scale, sizeof(draw.viewport_scale));
	memcpy(draw.clip, record->replay.view->clip, sizeof(draw.clip));
	draw.vertex_extra = NULL;
	draw.fragment_uniforms[0] = vgxm_precomputed_uniforms(slot->baked, 0);
	draw.fragment_uniforms[1] = vgxm_precomputed_uniforms(slot->baked, 1);
	(void)has_depth;
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		const struct vgxm_texture *texture;

		draw.textures[stage] = NULL;
		if (!slot->texture_entry[stage])
			continue;
		texture = precomputed_texture_now(slot, stage);
		if (!texture || memcmp(texture->control, slot->texture_control[stage], sizeof(slot->texture_control[stage])))
			stale = TRUE;
	}
	if (!stale)
	{
		vgxm_precomputed_draw(slot->baked, &draw);
		return;
	}
	/* a texture moved: the draw the plain way with the textures as they
	are now, as bind_recorded_textures would bind them, then baked again */
	pc.fallbacks++;
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		const struct vgxm_texture *source;
		struct xgpu_texture_description description;
		DWORD *state = slot->sampler_state[stage];
		DWORD mip_filter = state[2];

		if (!slot->texture_bound[stage])
			continue;
		if (!slot->texture_entry[stage])
		{
			/* (the zero texture: as baked) */
			sampled[stage] = *(const struct vgxm_texture *)&slot->sampled_control[stage];
			draw.textures[stage] = &sampled[stage];
			continue;
		}
		source = vita_texture_get(slot->texture_header[stage], slot->palette[stage], &description, 1);
		if (!source)
		{
			/* (not decoded now: zeros, as bind_recorded_textures) */
			source = vgxm_zero_texture(0);
			if (!source)
			{
				pc.skipped++;
				return;
			}
			mip_filter = D3DTEXF_NONE;
		}
		else if (description.levels <= 1)
			mip_filter = D3DTEXF_NONE;
		sampled[stage] = *source;
		vgxm_texture_set_sampler(&sampled[stage], state[0], state[1], mip_filter, state[3], state[4], dword_to_float(state[5]));
		draw.textures[stage] = &sampled[stage];
		slot->texture_entry[stage] = vita_texture_last_entry();
		memcpy(slot->texture_control[stage], source->control, sizeof(slot->texture_control[stage]));
		memcpy(slot->sampled_control[stage], sampled[stage].control, sizeof(slot->sampled_control[stage]));
	}
	vgxm_draw(&draw);
	{
		struct vgxm_precomputed *baked = vgxm_precomputed_bake(&draw);

		if (baked)
		{
			vgxm_precomputed_free(slot->baked);
			slot->baked = baked;
			slot->rebakes++;
			pc.rebakes++;
		}
		/* (the entry's textures as rebuilt: the bake's now) */
	}
}

static void execute_replay(struct render_record *record)
{
	BOOL has_depth;
	unsigned long index;

	if (census.active && census_skips(record->phase))
		return;
	if (!bind_recorded_targets(record->targets, record->color_version, &has_depth))
	{
		stats.skipped_no_target++;
		return;
	}
	for (index = 0; index < record->replay.count; index++)
		replay_entry(record, &record->replay.entries[index], has_depth);
	if (worker_color_entry && record->replay.count)
		worker_color_entry->drawn = TRUE;
}
