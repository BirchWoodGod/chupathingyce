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
#define PRECOMPUTED_UNDO_MAX 160

enum
{
	_precomputed_slot_empty,
	/* a record tagged to bake into it is on its way to the worker */
	_precomputed_slot_baking,
	_precomputed_slot_ready,
	/* never baked: a blend of passes, a render target sampled, the bake failed */
	_precomputed_slot_refused,
};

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
	/* the vertex constant writes between the hook and the draw */
	struct
	{
		unsigned short first, count;
	} constant_write[PRECOMPUTED_CONSTANT_WRITES];
	float constant_values[PRECOMPUTED_CONSTANT_REGISTERS][4];
	struct vgxm_precomputed *baked;
};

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
	unsigned long slots_used;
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
	unsigned long long prestate_hash;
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
	unsigned long frames;
	unsigned long logged_differences;
	/* (halo_precomputed_structure_bsp_switched, the tick's thread) a flush
	asked for: done on the game's thread at its next hook */
	volatile int flush_requested;
	int last_outcome;
	/* a plain hooked draw's own leftovers (vita_precomputed.h: the pre-
	state): the state before it, and after its draw call the words it
	changed, set back at the next hook where nothing changed them since */
	int plain_pending;
	DWORD before_render_state[D3DRS_MAX];
	DWORD before_texture_state[D3DTSS_MAXSTAGES][D3DTSS_MAX];
	D3DBaseTexture *before_textures[D3DTSS_MAXSTAGES];
	D3DPalette *before_palettes[D3DTSS_MAXSTAGES];
	struct
	{
		unsigned char kind, stage;
		unsigned short index;
		DWORD before, after;
	} undo[PRECOMPUTED_UNDO_MAX];
	unsigned long undo_count, undos, undo_words;
	unsigned long nothing_drawn;
} pc;

int halo_precomputed_last_outcome(void)
{
	return pc.last_outcome;
}

static void precomputed_plain_recorded(void);
static void precomputed_plain_undo(void);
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
		if (mode != pc.mode && pc.slots)
			platform_log("precomputed draws: mode %d -> %d", pc.mode, mode);
		pc.mode = mode;
		pc.settings_seen = halo_settings_generation ? halo_settings_generation : 1;
	}
	return pc.mode;
}

static BOOL precomputed_slots_make(void)
{
	int index;

	if (pc.slots)
		return TRUE;
	pc.slots = lasting_alloc(pc.slot_count * sizeof(*pc.slots), "precomputed slots");
	for (index = 0; index < 3; index++)
		pc.arenas[index] = lasting_alloc(PRECOMPUTED_ENTRIES_PER_FRAME * sizeof(struct precomputed_entry), "precomputed entries");
	if (!pc.slots || !pc.arenas[0] || !pc.arenas[1] || !pc.arenas[2])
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

static unsigned long long precomputed_prestate_hash(void)
{
	unsigned long long hash;
	unsigned long words[D3DTSS_MAXSTAGES * 4 + 8];
	int stage, count = 0;

	if (!pc.prestate_valid || pc.prestate_serial != d3d_state_serial)
	{
		hash = 1469598103934665603ull;
		hash = precomputed_hash64(hash, D3D__RenderState, sizeof(DWORD) * D3DRS_MAX);
		hash = precomputed_hash64(hash, D3D__TextureState, sizeof(DWORD) * D3DTSS_MAXSTAGES * D3DTSS_MAX);
		pc.prestate_hash = hash;
		pc.prestate_serial = d3d_state_serial;
		pc.prestate_valid = 1;
		pc.rehashes++;
	}
	hash = pc.prestate_hash;
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		const D3DBaseTexture *texture = device.textures[stage];

		words[count++] = texture ? texture->Data : 0;
		words[count++] = texture ? texture->Format : 0;
		words[count++] = texture ? texture->Size : 0;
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
	return precomputed_hash64(hash, words, count * sizeof(words[0]));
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
	/* (full here: the slot drawn from longest ago gives way) */
	if (oldest->baked)
		vgxm_precomputed_free(oldest->baked);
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
static void precomputed_record_tag(struct render_record *record)
{
	struct precomputed_slot *slot = pc.pending;

	if (pc.plain_pending)
		precomputed_plain_recorded();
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
		pc.baking++;
	}
	pc.pending = NULL;
	pc.pending_overflow = 0;
	pc.write_count = 0;
	pc.register_count = 0;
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

/* the state before a plain hooked draw, for its leftovers */
static void precomputed_plain_snapshot(void)
{
	memcpy(pc.before_render_state, D3D__RenderState, sizeof(pc.before_render_state));
	memcpy(pc.before_texture_state, D3D__TextureState, sizeof(pc.before_texture_state));
	memcpy(pc.before_textures, device.textures, sizeof(pc.before_textures));
	memcpy(pc.before_palettes, device.palettes, sizeof(pc.before_palettes));
	pc.plain_pending = 1;
	pc.undo_count = 0;
}

/* (precomputed_record_tag: the plain draw's draw call) the words its
setters changed, kept with what they were */
static void precomputed_plain_recorded(void)
{
	unsigned long index, count = 0;
	int stage;

	pc.plain_pending = 0;
	for (index = 0; index < D3DRS_MAX; index++)
	{
		if (D3D__RenderState[index] != pc.before_render_state[index])
		{
			if (count >= PRECOMPUTED_UNDO_MAX)
				goto overflow;
			pc.undo[count].kind = 0;
			pc.undo[count].stage = 0;
			pc.undo[count].index = (unsigned short)index;
			pc.undo[count].before = pc.before_render_state[index];
			pc.undo[count].after = D3D__RenderState[index];
			count++;
		}
	}
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		for (index = 0; index < D3DTSS_MAX; index++)
		{
			if (D3D__TextureState[stage][index] != pc.before_texture_state[stage][index])
			{
				if (count >= PRECOMPUTED_UNDO_MAX)
					goto overflow;
				pc.undo[count].kind = 1;
				pc.undo[count].stage = (unsigned char)stage;
				pc.undo[count].index = (unsigned short)index;
				pc.undo[count].before = pc.before_texture_state[stage][index];
				pc.undo[count].after = D3D__TextureState[stage][index];
				count++;
			}
		}
		if (device.textures[stage] != pc.before_textures[stage])
		{
			if (count >= PRECOMPUTED_UNDO_MAX)
				goto overflow;
			pc.undo[count].kind = 2;
			pc.undo[count].stage = (unsigned char)stage;
			pc.undo[count].index = 0;
			pc.undo[count].before = (DWORD)(size_t)pc.before_textures[stage];
			pc.undo[count].after = (DWORD)(size_t)device.textures[stage];
			count++;
		}
		if (device.palettes[stage] != pc.before_palettes[stage])
		{
			if (count >= PRECOMPUTED_UNDO_MAX)
				goto overflow;
			pc.undo[count].kind = 3;
			pc.undo[count].stage = (unsigned char)stage;
			pc.undo[count].index = 0;
			pc.undo[count].before = (DWORD)(size_t)pc.before_palettes[stage];
			pc.undo[count].after = (DWORD)(size_t)device.palettes[stage];
			count++;
		}
	}
	pc.undo_count = count;
	return;
overflow:
	pc.undo_count = 0;
}

/* (the next hook) the plain draw's leftovers set back, through the
setters, where nothing changed them since */
static void precomputed_plain_undo(void)
{
	unsigned long index;

	for (index = 0; index < pc.undo_count; index++)
	{
		unsigned char kind = pc.undo[index].kind, stage = pc.undo[index].stage;
		unsigned short word = pc.undo[index].index;
		DWORD before = pc.undo[index].before, after = pc.undo[index].after;

		switch (kind)
		{
		case 0:
			if (D3D__RenderState[word] == after)
			{
				D3DDevice_SetRenderState((D3DRENDERSTATETYPE)word, before);
				pc.undo_words++;
			}
			break;
		case 1:
			if (D3D__TextureState[stage][word] == after)
			{
				texture_state_store(stage, word, before);
				pc.undo_words++;
			}
			break;
		case 2:
			if ((DWORD)(size_t)device.textures[stage] == after)
			{
				device.textures[stage] = (D3DBaseTexture *)(size_t)before;
				pc.undo_words++;
			}
			break;
		case 3:
			if ((DWORD)(size_t)device.palettes[stage] == after)
			{
				device.palettes[stage] = (D3DPalette *)(size_t)before;
				pc.undo_words++;
			}
			break;
		}
	}
	if (pc.undo_count)
		pc.undos++;
	pc.undo_count = 0;
}

int halo_precomputed_begin(unsigned long long key, int volatile_draw)
{
	struct precomputed_slot *slot;
	int mode = halo_precomputed_mode();

	pc.replaying = NULL;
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
	/* (a plain draw whose draw call never came: its snapshot dropped) */
	pc.plain_pending = 0;
	if (pc.undo_count)
		precomputed_plain_undo();
	if (volatile_draw || custom_fragment_current.body || device.extra_attribute_reg >= 0 || device.visibility_test_active ||
		command_hold || !device.render_target)
	{
		pc.volatile_draws++;
		pc.last_outcome = 3;
		precomputed_plain_snapshot();
		return 0;
	}
	{
		/* (debug) HALO_PRECOMPUTED_LOG_MISSES set: a caller's key met before
		under another pre-state names the part of the state that moved */
		static int log_on = -1;
		struct precomputed_seen
		{
			unsigned long long caller;
			unsigned long long parts[5];
			DWORD texture_state[D3DTSS_MAXSTAGES][D3DTSS_MAX];
			DWORD render_state[D3DRS_MAX];
		};
		static struct precomputed_seen *seen;
		unsigned long long caller = key;

		if (log_on < 0)
		{
			log_on = getenv("HALO_PRECOMPUTED_LOG_MISSES") != NULL;
			if (log_on)
				seen = lasting_alloc(256 * sizeof(*seen), "precomputed debug");
		}
		key = precomputed_hash64(precomputed_prestate_hash(), &key, sizeof(key));
		if (log_on && seen)
		{
			unsigned long long parts[5];
			unsigned long index = (unsigned long)(caller ^ (caller >> 17)) & 255, words[D3DTSS_MAXSTAGES * 4], count = 0;
			int stage;

			parts[0] = precomputed_hash64(1469598103934665603ull, D3D__RenderState, sizeof(DWORD) * D3DRS_MAX);
			parts[1] = precomputed_hash64(1469598103934665603ull, D3D__TextureState, sizeof(DWORD) * D3DTSS_MAXSTAGES * D3DTSS_MAX);
			for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
			{
				const D3DBaseTexture *texture = device.textures[stage];

				words[count++] = texture ? texture->Data : 0;
				words[count++] = texture ? texture->Format : 0;
				words[count++] = texture ? texture->Size : 0;
				words[count++] = device.palettes[stage] ? device.palettes[stage]->Data : 0;
			}
			parts[2] = precomputed_hash64(1469598103934665603ull, words, count * sizeof(words[0]));
			parts[3] = ((unsigned long long)(device.render_target ? device.render_target->Data : 0) << 32) |
				(device.depth_stencil ? device.depth_stencil->Data : 0);
			parts[4] = ((unsigned long long)halo_blend_alpha_single << 40) | ((unsigned long long)(simple_fragment & 0xff) << 32) |
				((unsigned long)device.extra_attribute_reg & 0xffff) | ((unsigned long)device_sky_depth << 16) |
				((unsigned long)device.base_vertex_index << 24);
			if (seen[index].caller == caller)
			{
				static unsigned long logged;
				int part, changed = 0;

				for (part = 0; part < 5; part++)
					if (seen[index].parts[part] != parts[part])
						changed |= 1 << part;
				if (changed && logged++ < 64)
				{
					unsigned long state;

					platform_log("precomputed pre-state moved for key %016llx: %s%s%s%s%s", caller,
						changed & 1 ? "render states " : "", changed & 2 ? "stage states " : "", changed & 4 ? "textures " : "",
						changed & 8 ? "targets " : "", changed & 16 ? "misc" : "");
					if (changed & 1)
					{
						int named = 0;

						for (state = 0; state < D3DRS_MAX && named < 8; state++)
							if (seen[index].render_state[state] != D3D__RenderState[state])
							{
								platform_log("  render state %lu: %08lx -> %08lx", state, (unsigned long)seen[index].render_state[state],
									(unsigned long)D3D__RenderState[state]);
								named++;
							}
					}
					if (changed & 2)
					{
						int named = 0, s2;

						for (s2 = 0; s2 < D3DTSS_MAXSTAGES; s2++)
							for (state = 0; state < D3DTSS_MAX && named < 8; state++)
								if (seen[index].texture_state[s2][state] != D3D__TextureState[s2][state])
								{
									platform_log("  stage %d state %lu: %08lx -> %08lx", s2, state,
										(unsigned long)seen[index].texture_state[s2][state], (unsigned long)D3D__TextureState[s2][state]);
									named++;
								}
					}
				}
			}
			seen[index].caller = caller;
			memcpy(seen[index].parts, parts, sizeof(parts));
			memcpy(seen[index].texture_state, D3D__TextureState, sizeof(seen[index].texture_state));
			memcpy(seen[index].render_state, D3D__RenderState, sizeof(seen[index].render_state));
		}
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
	if (slot->state == _precomputed_slot_baking && device.frame > slot->baking_frame + 8)
		slot->state = _precomputed_slot_empty;
	if (slot->state == _precomputed_slot_ready)
	{
		if (mode == 2)
		{
			/* checked: the draw goes the Direct3D way, compared on the
			worker; the constant writes it makes compared here */
			pc.pending = slot;
			pc.pending_check = 1;
			memcpy(pc.check_values, slot->constant_values, sizeof(pc.check_values));
			pc.normal++;
			precomputed_plain_snapshot();
			return 0;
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

/* (record_state_frame_end) */
static void precomputed_frame_end(void)
{
	replay_commit_held();
	precomputed_pending_clear();
	pc.replaying = NULL;
	pc.entries_used = 0;
	pc.plain_pending = 0;
	pc.undo_count = 0;
	pc.frames++;
	if (pc.mode && pc.frames % 300 == 0)
	{
		unsigned long bakes_alive = 0, bytes = vgxm_precomputed_bytes(&bakes_alive);
		unsigned long frames = pc.frames ? 300 : 1;

		platform_log("precomputed: mode %d: %lu replays/frame in %lu lists, %lu plain (%lu volatile, %lu baking); slots "
			"%lu/%lu, %lu bakes %lu rebakes %lu refused (%lu drew nothing) %lu evicted, %lu fallback draws, %lu skipped, %lu ring-full, "
			"%lu rehashes/frame, %lu undos/frame (%lu words); bakes alive %lu, %lu KB; check %lu compared %lu different (%lu %lu %lu %lu %lu %lu %lu), "
			"constants %lu/%lu different; %lu stale (fallback %lu different)",
			pc.mode, pc.replays / frames, pc.lists / frames, pc.normal / frames, pc.volatile_draws / frames,
			pc.baking / frames, pc.slots_used, pc.slot_count, pc.bakes, pc.rebakes, pc.refused, pc.nothing_drawn, pc.evicted, pc.fallbacks,
			pc.skipped, pc.ring_full, pc.rehashes / frames, pc.undos / frames, pc.undo_words / frames, bakes_alive, bytes / 1024, pc.check_compared, pc.check_different,
			pc.check_differences[0], pc.check_differences[1], pc.check_differences[2], pc.check_differences[3],
			pc.check_differences[4], pc.check_differences[5], pc.check_differences[6], pc.check_constants_different,
			pc.check_constants, pc.check_stale, pc.check_fallback_different);
		pc.replays = pc.lists = pc.normal = pc.volatile_draws = pc.baking = pc.rehashes = pc.undos = pc.undo_words = 0;
	}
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
	pc.slots_used = 0;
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
			texture = vita_texture_entry_touch(slot->texture_entry[stage], 1);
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
				vgxm_precomputed_free(slot->baked);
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
	slot->baked = baked;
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
		texture = vita_texture_entry_touch(slot->texture_entry[stage], 1);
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
