/* tick_hash.c

(debug) HALO_TICK_HASH=<file>: after every game tick, a 64-bit hash of the
whole game state (the arena game_state_malloc hands out, which is what a
saved game stores: objects, AI, physics, players, effects) is written to
<file> as "tick <game time> <hash>" (made of the allocations' hashes below;
an lruv cache's two function pointers are left out, since code addresses
differ between builds). Two builds that simulate identically
write identical files, so this is the oracle for changes meant to leave the
simulation exactly as it was (tick performance work).

Run it with HALO_FIXED_TICK=1 (every frame elapses exactly one tick and the
sound runs on the frame clock: halo_fixed_tick below) and the tick on the
main thread (no HALO_TICK_THREAD), so the ticks do not depend on the
machine's speed. Two more things make runs byte-identical:
	- every run starts from the same savegame.bin in the save root: the
	  game state arena starts as the last run left that file, and a few
	  fields are never initialised;
	- a build with every stack local zero-initialised (clang
	  -ftrivial-auto-var-init=zero, added by a compiler wrapper): stack
	  bytes the game copies into its state uninitialised (struct
	  location's bonus word, which nothing reads, and the like - the
	  objects' own is now set as it is copied, objects.c) are
	  otherwise whatever the stack held.
HALO_NO_MOUTH=1 (game_sound.c) on both sides of a comparison made with the
tick thread on or on the Vita: lip sync otherwise carries the mixer's timing
into the speakers' nodes (HALO_FIXED_TICK runs the sound on the frame clock,
so it needs none).
Then two runs of one binary agree tick for tick (b30, 3741 ticks), and a
change meant to leave the simulation alone is checked by running both
builds the same way and comparing (tools/tick_hash_compare.py).

HALO_TICK_HASH_DUMP=<game time>: also writes the whole game state at that
tick to <file>.<game time>.bin, to find which allocation (data/gamestate.txt
lists them in order) two runs first differ in.

HALO_TICK_HASH_MASK=1: leaves out what is scratch rather than simulation:
each object's magic_number (the object marker's stamp: every marker session
- the sound manager's obstruction vectors among them, whose count follows
the sound cache and mixer - writes it into the objects it visits, and only
the current session's stamp is ever compared) and the render's own
allocations in the game state (cached object render states, decal vertex
cache, decal vertices), and the objects' memory pool is hashed as its live
objects (its free and compacted-away bytes hold stale stamps). Two runs of one build then agree where they
otherwise drift apart on those alone (b30, the heavy-fight benchmark,
triage/perf2-status.md).

HALO_TICK_HASH_MASK=2: also what the render writes into the game state's
objects and lights each frame: each object's cached render state index and
each light's marker stamp, frame light index and first-person weapon flag.
The render-only settings (the objects too small to draw, the shadows, the
dynamic lights' cap...) change those and nothing else: compared with this,
two runs of one build with different render settings agree.

HALO_TICK_HASH_MASK_FREE=1 (with or without HALO_TICK_HASH_MASK): also
each data array's first_free_absolute_index (data.c), the slot datum_new's
search starts at. No slot below it is free, whatever its value, and
datum_new gives the lowest free slot from it, so it names no state of its
own: builds that move it differently (a full array's search starting at the
end: data.c's datum_new) make the same datums in the same slots, and compare
with this. Every data array in the game state, an lruv cache's blocks among
them.

HALO_TICK_HASH_MASK_FRAMES=2: that field hashed as 0 in every slot, the
free ones too. With 1, a Halo 2 mission's two runs on the gxm-null harness
parted at tick 2-3, in particles made while the level loaded: their
distance counts the loading's frames. A deleted particle's slot keeps the
field too. Whether a particle was deleted for being undrawn is in the hash
all the same.

HALO_TICK_HASH_MASK_FRAMES=1: also each particle's last_rendered_frame_index,
hashed as its distance from the render's frame index (particles.c), which is
all the game compares: the frames a run draws before the game begins (the
menus', the loading's) are more or fewer with the machine's load, and shift
every particle's alike; two runs of one build under load otherwise part at
the game's first particles (Blood Gulch Slayer's tick 20, in some runs of
eight at once).

<file>.alloc gets each allocation's own hash after every tick (binary:
a 32-bit game time and one 64-bit hash per allocation), <file>.names their
names in the same order: tools/tick_hash_compare.py names the allocations
two runs differ in and the tick each first differs at. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* host paths, not the game's Xbox paths (port/linux/include/stdio.h) */
#undef fopen

void halo_game_state_range(void **base, unsigned long *size);
void halo_game_state_gpu_range(void **base, unsigned long *size);
int halo_game_state_allocation(int index, const char **name, void **base, unsigned long *size);
int halo_game_state_allocation_is_lruv_cache(int index);
short *halo_game_state_allocation_first_free(int index);
/* (HALO_TICK_HASH_MASK_FRAMES) particles.c */
int halo_tick_hash_particle_frames(long *saved, int maximum, int restore);
long game_time_get(void);

/* HALO_FIXED_TICK=1: the knobs that make a run's simulation independent of
the machine's speed and of real time: main.c (one tick per frame),
random_math.c (local random seed), sound_manager.c (sound clock),
xbox_sound_cache.c (sound loads finish before they are used) and
dsound_sdl.c (the mixer advances one tick's worth of audio per frame) */
int halo_fixed_tick(void)
{
	static int fixed = -1;

	if (fixed < 0)
	{
		const char *setting = getenv("HALO_FIXED_TICK");

		fixed = setting && atoi(setting) != 0;
	}
	return fixed;
}

/* (game.c's game_tick, as each tick begins) HALO_TICK_HASH with
HALO_FIXED_TICK: the local random sequence (effects, particles, first person
idles) started again from a seed of the tick's own. The frames draw between
the ticks and take from the same sequence (the render's particles, effects),
and the frames that run no tick - a host waiting for its machines to load,
whose count follows the machine's load and timing - left each run's
sequence where they did: two runs of one build parted at a first person
weapon's idle pose time (Zanzibar's tick 19, ticks_until_pose 319 vs 351),
then at the effects and decals. The game begins the sequence at one seed
already (game.c); this keeps it there tick by tick. HALO_TICK_HASH_LOCAL_SEED=0
turns it off */
void halo_tick_hash_before_tick(void)
{
	static int reseed = -1;

	if (reseed < 0)
	{
		char const *path = getenv("HALO_TICK_HASH");
		char const *setting = getenv("HALO_TICK_HASH_LOCAL_SEED");

		reseed = path && *path && halo_fixed_tick() && !(setting && atoi(setting) == 0);
	}
	if (reseed)
	{
		unsigned long *get_global_local_random_seed_address(void);

		*get_global_local_random_seed_address() = 0x12345678UL ^ ((unsigned long)game_time_get() * 0x9E3779B1UL);
	}
}

/* HALO_FIXED_TICK_FRAMES=<n> (1-4, with HALO_FIXED_TICK): n frames a tick,
each a nth of a tick of game time (main.c) and of sound (sound_manager.c,
dsound_sdl.c): with frame interpolation the frames between ticks are drawn,
and a run's ticks compare with a run of one frame a tick */
int halo_fixed_tick_frames(void)
{
	static int frames = -1;

	if (frames < 0)
	{
		const char *setting = getenv("HALO_FIXED_TICK_FRAMES");

		frames = setting && atoi(setting) >= 1 && atoi(setting) <= 4 ? atoi(setting) : 1;
	}
	return frames;
}

/* (HALO_TICK_HASH_MASK) the objects' marker stamps, cleared for the hash
and put back: objects.c */
int halo_tick_hash_object_marks(long *saved, int maximum, int restore);
unsigned long long halo_tick_hash_live_objects(void);
/* (HALO_TICK_HASH_MASK=2) the render's fields in the objects and the lights:
objects.c, object_lights.c */
int halo_tick_hash_object_render_states(long *saved, int maximum, int restore);
int halo_tick_hash_light_render_fields(long *saved, int maximum, int restore);

static int mask = -1;
static int mask_free = -1;
static int mask_frames = -1;
static int mask_render_only = -1;
static int mask_render_nodes = -1;
void h2_render_only_hash(int restore);
void h2_render_nodes_hash(int restore);
#define MAXIMUM_SAVED_PARTICLE_FRAMES 8192
static long saved_particle_frames[MAXIMUM_SAVED_PARTICLE_FRAMES];

/* (HALO_TICK_HASH_MASK_FREE) each data array's first_free_absolute_index,
zeroed for the hash and put back */
#define MAXIMUM_SAVED_FREE_HINTS 512
static short saved_free_hints[MAXIMUM_SAVED_FREE_HINTS];

static int free_hints(int restore)
{
	void *allocation;
	unsigned long allocation_size;
	const char *name;
	int index, count = 0;

	for (index = 0; halo_game_state_allocation(index, &name, &allocation, &allocation_size); index++)
	{
		short *first_free = halo_game_state_allocation_first_free(index);

		if (!first_free || count >= MAXIMUM_SAVED_FREE_HINTS)
			continue;
		if (restore)
			*first_free = saved_free_hints[count];
		else
		{
			saved_free_hints[count] = *first_free;
			*first_free = 0;
		}
		count++;
	}
	return count;
}

/* (HALO_TICK_HASH_MASK=2, too: the first-person weapons, whose view
model the render poses from its camera, and the scenario's atmospheric fog
states, each window's from its camera: both differ with the moment a frame
draws, which frame interpolation puts between the ticks) */
static int masked_allocation(const char *name)
{
	return name && (!strcmp(name, "cached object render states") || !strcmp(name, "decal vertex cache") ||
		!strcmp(name, "decal vertices") || (mask >= 2 && !strcmp(name, "first person weapons")));
}

static int state = -1;
static FILE *file, *allocations;
static int named;
static long dump_tick = -1;
static long dump_every;
static const char *path;

static unsigned long long hash_words(unsigned long long hash, const unsigned int *words, unsigned long count)
{
	unsigned long i;

	for (i = 0; i < count; i++)
	{
		hash ^= words[i];
		hash *= 0x100000001B3ULL;
	}
	return hash;
}

/* the ticks simulated since start-up (the scripted test player's clock
under HALO_FIXED_TICK: port/linux/src/xinput_sdl.c) */
volatile unsigned long halo_ticks_simulated;

#define MAXIMUM_SAVED_MARKS 4096
static long saved_marks[MAXIMUM_SAVED_MARKS];
static long saved_render_states[MAXIMUM_SAVED_MARKS];
#define MAXIMUM_SAVED_LIGHT_FIELDS (3 * 4096)
static long saved_light_fields[MAXIMUM_SAVED_LIGHT_FIELDS];

/* one allocation's hash, with the masks of mask_level (above) */
static unsigned long long allocation_hash_of(int index, const char *name, const unsigned int *words,
	unsigned long allocation_size, int mask_level)
{
	unsigned long long allocation_hash;

	if (mask_level && masked_allocation(name))
		allocation_hash = 0;
	else if (mask_level >= 2 && name && !strcmp(name, "scenario globals") && allocation_size == 0x100)
	{
		/* (its atmospheric fog states, 4 to 0xB4, left out) */
		allocation_hash = hash_words(0xCBF29CE484222325ULL, words, 1);
		allocation_hash = hash_words(allocation_hash, words + 0xB4 / 4, (0x100 - 0xB4) / 4);
	}
	else if (mask_level && name && !strcmp(name, "object globals") && allocation_size == 152)
	{
		/* (the object marker session flag, at 1: the render thread's marking sets it for a while) */
		unsigned int first = words[0] & ~0xFF00u;

		allocation_hash = hash_words(0xCBF29CE484222325ULL, &first, 1);
		allocation_hash = hash_words(allocation_hash, words + 1, allocation_size / 4 - 1);
	}
	else if (mask_level && name && !strcmp(name, "objects"))
		allocation_hash = halo_tick_hash_live_objects();
	else if (mask_level && name && !strcmp(name, "effect") && allocation_size > 0x38 && (allocation_size - 0x38) % 0xFC == 0)
	{
		/* (each effect datum's particle_counts, its last 32 bytes:
		particles spawn frame-side, so the first shot's effect counts
		5 in one run and 4 in another - the drift two runs of one
		build showed at tick 13 - and nothing reads them back into the
		simulation; effects.c's effect_datum, 0xFC bytes after the
		data array's 0x38) */
		unsigned long datum, datums = (allocation_size - 0x38) / 0xFC;

		allocation_hash = hash_words(0xCBF29CE484222325ULL, words, 0x38 / 4);
		for (datum = 0; datum < datums; datum++)
			allocation_hash = hash_words(allocation_hash, words + (0x38 + 0xFC * datum) / 4, (0xFC - 32) / 4);
	}
	else if (halo_game_state_allocation_is_lruv_cache(index) && allocation_size >= 0x28)
	{
		/* (an lruv cache's two procs, at 0x20 and 0x24, are code
		addresses, which differ between builds) */
		static const unsigned int zeros[2];

		allocation_hash = hash_words(0xCBF29CE484222325ULL, words, 8);
		allocation_hash = hash_words(allocation_hash, zeros, 2);
		allocation_hash = hash_words(allocation_hash, words + 10, allocation_size / 4 - 10);
	}
	else
		allocation_hash = hash_words(0xCBF29CE484222325ULL, words, allocation_size / 4);
	return allocation_hash;
}

/* (ptick.c, HALO_PTICK_CHECK) every allocation's hash now, the objects' marker stamps masked (mask 1):
the game state compared before and after a speculative run; returns how many */
int halo_tick_hash_allocations_now(unsigned long long *out, int maximum)
{
	int saved = halo_tick_hash_object_marks(saved_marks, MAXIMUM_SAVED_MARKS, 0);
	const char *name;
	void *allocation;
	unsigned long allocation_size;
	int index, count = 0;

	for (index = 0; halo_game_state_allocation(index, &name, &allocation, &allocation_size); index++)
		if (count < maximum)
			out[count++] = allocation_hash_of(index, name, (const unsigned int *)allocation, allocation_size, 1);
	halo_tick_hash_object_marks(saved_marks, saved, 1);
	return count;
}

void halo_tick_hash_after_tick(void)
{
	int saved_mark_count = 0, saved_render_state_count = 0, saved_light_field_count = 0, saved_particle_frame_count = 0;
	void *base, *gpu_base;
	unsigned long size, gpu_size;
	unsigned long long hash = 0xCBF29CE484222325ULL;
	long time;

	halo_ticks_simulated++;
	{
		extern int halo_tick_hash_main_menu_loaded(void);

		/* (the main menu's scene builds its objects as its workers finish: wall-clock, not simulation) */
		if (halo_tick_hash_main_menu_loaded())
			return;
	}
	if (state < 0)
	{
		const char *dump = getenv("HALO_TICK_HASH_DUMP");

		path = getenv("HALO_TICK_HASH");
		file = path && *path ? fopen(path, "w") : NULL;
		state = file != NULL;
		if (file)
		{
			char name[512];

			snprintf(name, sizeof(name), "%s.alloc", path);
			allocations = fopen(name, "wb");
		}
		if (dump)
			dump_tick = atol(dump);
		/* (HALO_TICK_HASH_DUMP_EVERY=<ticks>: every so many game ticks too -
		fix/mcc-tag-cache-base's tag pointer census) */
		if (getenv("HALO_TICK_HASH_DUMP_EVERY"))
			dump_every = atol(getenv("HALO_TICK_HASH_DUMP_EVERY"));
	}
	if (!state)
		return;
	if (mask < 0)
		mask = getenv("HALO_TICK_HASH_MASK") ? atoi(getenv("HALO_TICK_HASH_MASK")) : 0;
	if (mask_free < 0)
		mask_free = getenv("HALO_TICK_HASH_MASK_FREE") ? atoi(getenv("HALO_TICK_HASH_MASK_FREE")) : 0;
	if (mask)
		saved_mark_count = halo_tick_hash_object_marks(saved_marks, MAXIMUM_SAVED_MARKS, 0);
	if (mask_free)
		free_hints(0);
	if (mask_frames < 0)
		mask_frames = getenv("HALO_TICK_HASH_MASK_FRAMES") ? atoi(getenv("HALO_TICK_HASH_MASK_FRAMES")) : 0;
	if (mask_frames)
	{
		extern int halo_tick_hash_particle_frames_zero;

		halo_tick_hash_particle_frames_zero = mask_frames >= 2;
	}
	if (mask_frames)
		saved_particle_frame_count = halo_tick_hash_particle_frames(saved_particle_frames, MAXIMUM_SAVED_PARTICLE_FRAMES, 0);
	if (mask >= 2)
	{
		saved_render_state_count = halo_tick_hash_object_render_states(saved_render_states, MAXIMUM_SAVED_MARKS, 0);
		saved_light_field_count = halo_tick_hash_light_render_fields(saved_light_fields, MAXIMUM_SAVED_LIGHT_FIELDS, 0);
	}
	/* (perf/vita-native-2) HALO_TICK_HASH_MASK_RENDER_ONLY=1: the objects'
	Halo 2 render-only nodes (orientations and matrices) hashed as zeros -
	what HALO_H2_RENDER_ONLY leaves unsampled for objects not drawn, and
	nothing else reads (h2_render_only.c) */
	if (mask_render_only < 0)
		mask_render_only = getenv("HALO_TICK_HASH_MASK_RENDER_ONLY") ? atoi(getenv("HALO_TICK_HASH_MASK_RENDER_ONLY")) : 0;
	if (mask_render_only)
		h2_render_only_hash(0);
	/* (perf/h2-render-nodes) HALO_TICK_HASH_MASK_RENDER_NODES=1: the
	matrices Halo 2's render-only subtrees leave to the render hashed as
	zeros (h2_render_nodes.c): stale in the tick with HALO_H2_RENDER_NODES */
	if (mask_render_nodes < 0)
		mask_render_nodes = getenv("HALO_TICK_HASH_MASK_RENDER_NODES") ? atoi(getenv("HALO_TICK_HASH_MASK_RENDER_NODES")) : 0;
	if (mask_render_nodes)
		h2_render_nodes_hash(0);
	halo_game_state_range(&base, &size);
	halo_game_state_gpu_range(&gpu_base, &gpu_size);
	time = game_time_get();
	{
		const char *name;
		void *allocation;
		unsigned long allocation_size;
		unsigned int stamp = (unsigned int)time;
		int index;

		if (!named)
		{
			char names_path[512];
			FILE *names;

			snprintf(names_path, sizeof(names_path), "%s.names", path);
			names = fopen(names_path, "w");
			for (index = 0; names && halo_game_state_allocation(index, &name, &allocation, &allocation_size); index++)
				fprintf(names, "%s %lu\n", name ? name : "?", allocation_size);
			if (names)
				fclose(names);
			/* <path>.offsets: each allocation's offset from the arena's base and its size (the
			allocations are aligned: cumulative sizes do not place them), for the dump's diff */
			snprintf(names_path, sizeof(names_path), "%s.offsets", path);
			names = fopen(names_path, "w");
			for (index = 0; names && halo_game_state_allocation(index, &name, &allocation, &allocation_size); index++)
				fprintf(names, "%lu %lu\n", (unsigned long)((char *)allocation - (char *)base), allocation_size);
			if (names)
				fclose(names);
			named = 1;
		}
		if (allocations)
			fwrite(&stamp, sizeof(stamp), 1, allocations);
		for (index = 0; halo_game_state_allocation(index, &name, &allocation, &allocation_size); index++)
		{
			const unsigned int *words = (const unsigned int *)allocation;
			unsigned long long allocation_hash;

			allocation_hash = allocation_hash_of(index, name, words, allocation_size, mask);

			if (allocations)
				fwrite(&allocation_hash, sizeof(allocation_hash), 1, allocations);
			hash ^= allocation_hash;
			hash *= 0x100000001B3ULL;
		}
	}
	fprintf(file, "tick %ld %016llx\n", time, hash);
	{
		/* HALO_TICK_HASH_ARRAYS=name,name: every tick's bytes of those allocations to PATH.arrays
		(record: tick, allocation index, size, bytes), for field-level run-to-run comparison */
		static const char *list;
		static FILE *arrays;
		static int arrays_state = -1;

		if (arrays_state < 0)
		{
			char name[512];

			list = getenv("HALO_TICK_HASH_ARRAYS");
			arrays_state = list && *list;
			if (arrays_state)
			{
				snprintf(name, sizeof(name), "%s.arrays", path);
				arrays = fopen(name, "wb");
			}
		}
		if (arrays_state && arrays)
		{
			const char *name;
			void *allocation;
			unsigned long allocation_size;
			int index;

			for (index = 0; halo_game_state_allocation(index, &name, &allocation, &allocation_size); index++)
			{
				char token[128];
				const char *at = list;
				int found = 0;

				while (name && *at)
				{
					const char *end = strchr(at, ',');
					size_t length = end ? (size_t)(end - at) : strlen(at);

					char *underscore;

					snprintf(token, sizeof(token), "%.*s", (int)length, at);
					while ((underscore = strchr(token, '_')) != NULL)
						*underscore = ' ';
					if (!strcmp(token, name))
						found = 1;
					at += length + (end ? 1 : 0);
				}
				if (found)
				{
					extern unsigned long halo_tick_hash_live_objects_size(void);
					extern void halo_tick_hash_live_objects_write(void *out);
					int live = !strcmp(name, "objects");
					unsigned int header[3] = {(unsigned int)time, (unsigned int)index,
						live ? (unsigned int)halo_tick_hash_live_objects_size() : (unsigned int)allocation_size};

					fwrite(header, sizeof(header), 1, arrays);
					if (live)
						halo_tick_hash_live_objects_write(arrays);
					else
						fwrite(allocation, 1, allocation_size, arrays);
				}
			}
		}
	}
	if (time == dump_tick || (dump_every > 0 && time > 0 && time % dump_every == 0))
	{
		char name[512];
		FILE *out;

		snprintf(name, sizeof(name), "%s.%ld.bin", path, time);
		out = fopen(name, "wb");
		if (out)
		{
			fwrite(base, 1, size, out);
			fwrite(gpu_base, 1, gpu_size, out);
			fclose(out);
		}
	}
	/* (the dump above is masked too) */
	if (mask)
		halo_tick_hash_object_marks(saved_marks, saved_mark_count, 1);
	if (mask_free)
		free_hints(1);
	if (mask_frames)
		halo_tick_hash_particle_frames(saved_particle_frames, saved_particle_frame_count, 1);
	if (mask >= 2)
	{
		halo_tick_hash_object_render_states(saved_render_states, saved_render_state_count, 1);
		halo_tick_hash_light_render_fields(saved_light_fields, saved_light_field_count, 1);
	}
	if (mask_render_nodes)
		h2_render_nodes_hash(1);
	if (mask_render_only)
		h2_render_only_hash(1);
	if ((time & 63) == 0)
	{
		fflush(file);
		if (allocations)
			fflush(allocations);
	}
}
