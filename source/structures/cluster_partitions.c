/*
CLUSTER_PARTITIONS.C

symbols in this file:
00180C10 0080:
	_reference_list_remove (0000)
00180C90 00c0:
	_reference_list_copy (0000)
00180D50 00d0:
	_cluster_partition_new (0000)
00180E20 0030:
	_cluster_partition_make_valid (0000)
00180E50 0030:
	_cluster_partition_make_invalid (0000)
00180E80 0030:
	_cluster_partition_delete (0000)
00180EB0 0030:
	_cluster_partition_get_next_datum (0000)
00180EE0 0040:
	_cluster_partition_get_first_cluster (0000)
00180F20 0030:
	_cluster_partition_get_next_cluster (0000)
00180F50 0050:
	_cluster_partition_copy (0000)
00180FA0 0050:
	_code_00180fa0 (0000)
00180FF0 0200:
	_cluster_partition_reconnect (0000)
001811F0 00b0:
	_cluster_partition_disconnect (0000)
001812A0 0080:
	_cluster_partition_get_first_datum (0000)
002A0A94 003a:
	??_C@_0DK@NMKBPPFN@attempt?5to?5remove?5invalid?5elemen@ (0000)
002A0AD0 001d:
	??_C@_0BN@NFEHOLIC@?4?4?2objects?2reference_lists?4h?$AA@ (0000)
002A0AF0 002d:
	??_C@_0CN@HMHOKAKO@result?9?$DOmaximum_count?$DN?$DNsource?9?$DOm@ (0000)
002A0B20 001b:
	??_C@_0BL@LCCDAOLG@result?9?$DOsize?$DN?$DNsource?9?$DOsize?$AA@ (0000)
002A0B3C 002f:
	??_C@_0CP@NPCAPMLK@couldn?8t?5allocate?5?$CFs?5cluster?5par@ (0000)
002A0B6C 000b:
	??_C@_0L@LMJLHDGO@?$CFs?5cluster?$AA@ (0000)
002A0B78 000b:
	??_C@_0L@FHNEJCED@cluster?5?$CFs?$AA@ (0000)
002A0B84 0013:
	??_C@_0BD@HGMPGNNE@cluster?5references?$AA@ (0000)
002A0B98 004d:
	??_C@_0EN@JKAMLONC@cluster_index?$DO?$DN0?5?$CG?$CG?5cluster_inde@ (0000)
002A0BE8 002f:
	??_C@_0CP@DHFJNEOJ@c?3?2halo?2SOURCE?2structures?2cluste@ (0000)
002A0C18 0028:
	??_C@_0CI@IEBPGENP@an?5object?5or?5light?5spanned?5?$CFd?5cl@ (0000)
002A0C40 001f:
	??_C@_0BP@ELGEMBFB@?$CKfirst_cluster_reference?$DN?$DNNONE?$AA@ (0000)
002A0C60 0018:
	??_C@_0BI@INKNBGDF@first_cluster_reference?$AA@ (0000)
002A0C78 000a:
	??_C@_09IKAEIPAD@partition?$AA@ (0000)
*/

/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/errors.h"
#include "memory/data.h"
#include "objects/objects.h"
#include "objects/reference_lists.h"
#include "saved games/game_state.h"
#include "scenario/scenario.h"
#include "cluster_partitions.h"
#include "structure_bsp_definitions.h"
#include "structures/structures.h"
#ifdef HALO_LINUX
/* (HALO_TICK_PROFILE=2) objects_update's phases: objects_phases.h */
#include "objects_phases.h"
#else
#define HALO_OBJECTS_PHASE_PUSH(phase) ((void)0)
#define HALO_OBJECTS_PHASE_POP() ((void)0)
#endif

/* ---------- constants */

/* ---------- macros */

/* ---------- structures */

/* ---------- prototypes */

void reference_list_remove(
	struct data_array *array,
	long *first_reference_index,
	long datum_index);
void reference_list_copy(
	struct data_array *result,
	struct data_array *source);

static long *code_00180fa0(
	struct cluster_partition *partition,
	short cluster_index);

/* ---------- globals */

/* ---------- public code */

#ifdef HALO_LINUX
#include "render_epoch.h"
#include "native_switch.h"
void platform_log(const char *format, ...);
/* reference_list_get_next_datum_index, ending the walk at a node the caller
cannot get instead of loading through NULL: a node freed under the walk
outside the epoch (the render thread deleted lights' nodes while the tick
walked them: object_lights.c, lights_update_unattached) cost a data abort.
The cause is fixed; this keeps a stray one to a light, object or cluster
missed for a frame, and names it. */
static long reference_list_walk_next(
	struct data_array *array,
	long *reference_index)
{
	struct data_reference *reference;

	if (*reference_index == NONE)
		return NONE;
	/* (try: datum_get asserts on a node freed or reused under the walk - a
	helper's walk torn by the committer's relink (ptick.h; without the
	epoch's tombstones the node is reused at once) ends here and its item
	is invalid; a serial walk never meets one) */
	reference = (struct data_reference *)datum_try_and_get(array, *reference_index);
	if (!reference)
	{
		static unsigned long missed;

		if (missed++ < 8)
			platform_log("%s: walk met node 0x%08lx it cannot get (count %d, %s thread): walk ended",
				array->name, (unsigned long)*reference_index, (int)array->count,
				halo_epoch_on_mutator() ? "tick" : "render");
		*reference_index = NONE;
		return NONE;
	}
	*reference_index = reference->next_reference_index;
	return reference->datum_index;
}

/* the next datum of the walk that the caller may see: a render skips
datums the tick is still constructing this epoch (render_epoch.h) */
static long cluster_partition_next_ready_datum(
	struct cluster_partition const *partition,
	long *reference_index)
{
	long datum_index = reference_list_walk_next(partition->data_reference_data, reference_index);

	while (datum_index != NONE && partition->datum_data && !halo_epoch_sees_tick_inline() &&
		halo_epoch_datum_state(partition->datum_data, datum_index & 0xFFFF) == _halo_epoch_datum_created)
	{
		datum_index = reference_list_walk_next(partition->data_reference_data, reference_index);
	}
	return datum_index;
}
#endif

#ifdef HALO_LINUX
/* (port) where reference_list_add_last appends to a cluster's list of datums,
without walking it: each list's last node, remembered by the address of its
head (a slot per head, by hash; a miss walks as before). A node stays in the
list it was added to until reference_list_remove takes it out, which moves
its list's entry to the node before it when it was the last (or forgets the
entry); a node that is found again with its identifier and no next node is
still that list's last. The whole table is forgotten when the lists
are rebuilt (cluster_partition_make_valid, _copy) or the game state is
replaced (halo_map_generation). The lights' and objects' reconnects walked
their clusters' lists a node at a time, every tick they moved (~95 lights a
tick in b30's beach fight). */
#define LIST_TAIL_SLOTS 1024
static struct
{
	long *head;
	long tail;
	unsigned long generation;
	unsigned long map_generation;
} list_tails[LIST_TAIL_SLOTS];
static unsigned long list_tail_generation = 1;

/* (port) A cluster's list of datums as cluster_partition_get_cluster_datums
last walked it, kept until any list of any partition changes (a connect, a
disconnect, a partition made again or copied: cluster_datums_changes) or the
game state is replaced (halo_map_generation). A vehicle's mass points test
the clusters it is in again and again between two moves: Covenant V Marines'
Banshee (22 mass points) has its ground planes, antigravity probes and up to
four passes against penetration ask for the same few clusters some 110 times a
tick, each walk a reference at a time through the cluster's list (a cache
miss each on the Vita, ~60 objects a list in its fight). The tick's own
(the render's walks are left alone); the copy is the list in its order. */
#define CLUSTER_DATUMS_CACHE_ENTRIES 16
#define CLUSTER_DATUMS_CACHE_LENGTH 256
static struct
{
	struct cluster_partition const *partition;
	short cluster_index;
	unsigned long changes;
	unsigned long map_generation;
	long count;
	long datums[CLUSTER_DATUMS_CACHE_LENGTH];
} cluster_datums_cache[CLUSTER_DATUMS_CACHE_ENTRIES];
static unsigned long cluster_datums_changes = 1;
static unsigned long cluster_datums_cache_next;

static unsigned long list_tail_slot(long *head)
{
	return (unsigned long)((((unsigned long)(size_t)head) >> 2) * 2654435761UL) % LIST_TAIL_SLOTS;
}

static void list_tail_forget(long *head)
{
	unsigned long slot = list_tail_slot(head);

	if (list_tails[slot].head == head)
		list_tails[slot].head = NULL;
}

/* (perf/vita-native) cluster_partition_disconnect's walk, saved: taking a
datum out of a cluster's list walked the list from its head to the datum's
node (reference_list_remove), a cache miss a node on the Vita - and a datum
that relinks every tick (a turning gear, a door moving: ~37 machines a tick
on Cairo Station, "machine map" 1.4 ms a tick there) is the list's LAST node
each time, behind every prop of its room. Two side tables, outside the game
state, say where the node is and which node is before it:
- unlink_nodes, by the absolute index of the datum's cluster reference (the
  node of its own list of clusters): that reference's identifier and the
  datum's node in that cluster's list, written when the pair is made
  (cluster_partition_reconnect_to_clusters, the only place either is made);
- unlink_previous, by the absolute index of a list node: the node's
  identifier and the node before it (identifier 0: it is the list's first),
  written when it is appended and when the node before it is taken out.
Nothing is trusted: the node must be alive under the recorded identifier
and name this datum, and the node before it must be alive and point at it
(or the list's head must) - a live node pointing at it IS the node before
it, each node being in one list. Anything else walks as before (and the
walk leaves the tables right). The list after it is the same list: the
same node deleted, the same link rewritten, the same remembered tail.
The tables are forgotten with the remembered tails (list_tail_generation,
halo_map_generation). HALO_LIST_UNLINK=0: the walk, as before; =2: both,
compared (the log names a difference). */
#define UNLINK_TABLE_PARTITIONS 4
#define UNLINK_TABLE_ENTRIES 4096
struct unlink_node { unsigned short reference_identifier, node_absolute, node_identifier; };
struct unlink_previous { unsigned short node_identifier, previous_absolute, previous_identifier; };
static struct
{
	struct data_array const *array; /* the partition's list nodes (data_reference_data) */
	struct unlink_node *nodes;
	struct unlink_previous *previous;
	unsigned long generation;
	unsigned long map_generation;
} unlink_tables[UNLINK_TABLE_PARTITIONS];
static int unlink_mode = -1;
static unsigned long unlink_mode_seen;
unsigned long cluster_list_unlink_census[3]; /* fast, walked, mismatches (=2) */

static int unlink_table_get(struct data_array const *array, boolean create)
{
	int index;

	/* (native_switch.h; turned on again: what the tables say is from
	before it was off, when they were not kept - forgotten) */
	if (halo_native_switch("HALO_LIST_UNLINK", &unlink_mode, &unlink_mode_seen) && unlink_mode)
	{
		for (index = 0; index < UNLINK_TABLE_PARTITIONS; index++)
		{
			if (unlink_tables[index].array)
				unlink_tables[index].generation = 0;
		}
	}
	if (!unlink_mode || !halo_epoch_mutator_alone_inline())
		return NONE;
	for (index = 0; index < UNLINK_TABLE_PARTITIONS; index++)
	{
		if (unlink_tables[index].array == array || !unlink_tables[index].array)
			break;
	}
	if (index == UNLINK_TABLE_PARTITIONS || (!unlink_tables[index].array && !create))
		return NONE;
	if (!unlink_tables[index].array)
	{
		struct unlink_node *nodes = (struct unlink_node *)calloc(UNLINK_TABLE_ENTRIES, sizeof(*nodes));
		struct unlink_previous *previous = (struct unlink_previous *)calloc(UNLINK_TABLE_ENTRIES, sizeof(*previous));

		if (!nodes || !previous)
		{
			free(nodes);
			free(previous);
			return NONE;
		}
		unlink_tables[index].nodes = nodes;
		unlink_tables[index].previous = previous;
		unlink_tables[index].array = array;
		unlink_tables[index].generation = list_tail_generation;
		unlink_tables[index].map_generation = halo_map_generation;
	}
	if (unlink_tables[index].generation != list_tail_generation ||
		unlink_tables[index].map_generation != halo_map_generation)
	{
		memset(unlink_tables[index].nodes, 0, UNLINK_TABLE_ENTRIES * sizeof(*unlink_tables[index].nodes));
		memset(unlink_tables[index].previous, 0, UNLINK_TABLE_ENTRIES * sizeof(*unlink_tables[index].previous));
		unlink_tables[index].generation = list_tail_generation;
		unlink_tables[index].map_generation = halo_map_generation;
	}
	return index;
}

/* (the node before a list node, NONE: it is the list's first) */
static void unlink_previous_set(int table, long node_index, long previous_index)
{
	unsigned long absolute = (unsigned long)node_index & 0xFFFF;

	if (table != NONE && node_index != NONE && absolute < UNLINK_TABLE_ENTRIES)
	{
		struct unlink_previous *entry = &unlink_tables[table].previous[absolute];

		entry->node_identifier = (unsigned short)((unsigned long)node_index >> 16);
		entry->previous_absolute = (unsigned short)((unsigned long)previous_index & 0xFFFF);
		entry->previous_identifier = previous_index == NONE ? 0 : (unsigned short)((unsigned long)previous_index >> 16);
	}
}

static long cluster_list_add_last(
	struct data_array *array,
	long *first_reference_index,
	long datum_index)
{
	unsigned long slot = list_tail_slot(first_reference_index);
	long reference_index = datum_new(array);
	long previous_index = NONE;

	if (reference_index != NONE)
	{
		struct data_reference *reference = (struct data_reference *)datum_get(array, reference_index);
		long *link = NULL;

		reference->datum_index = datum_index;
		reference->next_reference_index = NONE;
		if (list_tails[slot].head == first_reference_index &&
			list_tails[slot].generation == list_tail_generation &&
			list_tails[slot].map_generation == halo_map_generation &&
			*first_reference_index != NONE)
		{
			struct data_reference *last = (struct data_reference *)datum_try_and_get(array, list_tails[slot].tail);

			if (last && last != reference && last->next_reference_index == NONE)
			{
				link = &last->next_reference_index;
				previous_index = list_tails[slot].tail;
			}
		}
		if (!link)
		{
			link = first_reference_index;
			while (*link != NONE)
			{
				struct data_reference *last = (struct data_reference *)datum_get(array, *link);

				if (!last)
					break;
				previous_index = *link;
				link = &last->next_reference_index;
			}
		}
		__atomic_thread_fence(__ATOMIC_RELEASE);
		halo_epoch_datum_ready(array, reference_index & 0xFFFF);
		*link = reference_index;
		/* (perf/vita-native: the node before it, for its unlink) */
		unlink_previous_set(unlink_table_get(array, TRUE), reference_index, previous_index);
		list_tails[slot].head = first_reference_index;
		list_tails[slot].tail = reference_index;
		list_tails[slot].generation = list_tail_generation;
		list_tails[slot].map_generation = halo_map_generation;
	}
	else
	{
		/* port: a full list (more objects or lights in its clusters than the
		lists hold: a PC co-op host's multiplied enemies) drops the datum out
		of them, as reference_list_add does and as release builds did, rather
		than halt on another machine's numbers (OpenCE's warning) */
		static long dropped;

		if (dropped++ < 8)
			error(_error_silent, "WARNING: maximum %ss per map (%d) exceeded.", array->name, array->maximum_count);
	}
	return reference_index;
}
#endif

void reference_list_remove(
	struct data_array *array,
	long *first_reference_index,
	long datum_index)
{
	long *reference_index = first_reference_index;
	struct data_reference *reference;
#ifdef HALO_LINUX
	/* (the list's remembered last node, kept: the node before a last node
	taken out becomes the last) */
	long previous_index = NONE;
#endif

	while (*reference_index != NONE)
	{
		reference = (struct data_reference *)datum_get(array, *reference_index);
		if (reference->datum_index == datum_index)
		{
#ifdef HALO_LINUX
			unsigned long slot = list_tail_slot(first_reference_index);

			if (list_tails[slot].head == first_reference_index && list_tails[slot].tail == *reference_index)
			{
				if (previous_index != NONE && reference->next_reference_index == NONE)
					list_tails[slot].tail = previous_index;
				else
					list_tails[slot].head = NULL;
			}
			/* (perf/vita-native: the node after it now follows the node before it) */
			if (reference->next_reference_index != NONE)
				unlink_previous_set(unlink_table_get(array, FALSE), reference->next_reference_index, previous_index);
#endif
			datum_delete(array, *reference_index);
			*reference_index = reference->next_reference_index;

			return;
		}

#ifdef HALO_LINUX
		previous_index = *reference_index;
#endif
		reference_index = &reference->next_reference_index;
	}
#ifdef HALO_LINUX
	list_tail_forget(first_reference_index);
#endif

	match_vassert(
		"..\\objects\\reference_lists.h",
		0x6d,
		FALSE,
		csprintf(temporary, "attempt to remove invalid element %ld from reference list", datum_index));

	return;
}

/* The initialization and cursor-advance order preserve January's coalescing
 * of the source cursor into EBX and the loop index into ESI. */
void reference_list_copy(
	struct data_array *result,
	struct data_array *source)
{
	short absolute_index;
	struct data_reference *source_reference;
	struct data_reference *result_reference;

	match_assert("..\\objects\\reference_lists.h", 0x88, result->size==source->size);
	match_assert("..\\objects\\reference_lists.h", 0x89, result->maximum_count==source->maximum_count);
	absolute_index = 0;
	result_reference = result->data;
	source_reference = source->data;
	while (absolute_index < result->maximum_count)
	{
		if (source_reference->identifier)
		{
			*result_reference = *source_reference;
		}
		else if (result_reference->identifier)
		{
			datum_delete(result, absolute_index);
		}

		absolute_index++;
		source_reference++;
		result_reference++;
	}

	return;
}

#ifdef HALO_LINUX
/* (HALO_LIST_UNLINK_LOG=1: the census every 20000 unlinks) */
static void cluster_list_unlink_log(void)
{
	static int log_on = -1;

	if (log_on < 0)
		log_on = getenv("HALO_LIST_UNLINK_LOG") != NULL;
	if (log_on && (cluster_list_unlink_census[0] + cluster_list_unlink_census[1]) % 20000 == 0)
		platform_log("list unlink: %lu without the walk, %lu walked, %lu mismatches",
			cluster_list_unlink_census[0], cluster_list_unlink_census[1], cluster_list_unlink_census[2]);
}

/* (perf/vita-native) reference_list_remove for a cluster's list, without
the walk where the side tables know the datum's node and the node before
it (above); cluster_reference_index is the datum's reference to the cluster */
static void cluster_list_unlink(
	struct data_array *array,
	long *first_reference_index,
	long datum_index,
	long cluster_reference_index)
{
	int table = unlink_table_get(array, TRUE);
	unsigned long reference_absolute = (unsigned long)cluster_reference_index & 0xFFFF;

	if (table != NONE && reference_absolute < UNLINK_TABLE_ENTRIES)
	{
		struct unlink_node const *known = &unlink_tables[table].nodes[reference_absolute];
		long node_index = (long)(((unsigned long)known->node_identifier << 16) | known->node_absolute);

		if (known->reference_identifier && known->node_identifier &&
			known->reference_identifier == (unsigned short)((unsigned long)cluster_reference_index >> 16) &&
			known->node_absolute < UNLINK_TABLE_ENTRIES)
		{
			struct data_reference *node = (struct data_reference *)datum_try_and_get(array, node_index);
			struct unlink_previous const *before = &unlink_tables[table].previous[known->node_absolute];

			if (node && node->datum_index == datum_index && before->node_identifier == known->node_identifier)
			{
				long previous_index = before->previous_identifier ?
					(long)(((unsigned long)before->previous_identifier << 16) | before->previous_absolute) : NONE;
				long *link = NULL;

				if (previous_index == NONE)
				{
					if (*first_reference_index == node_index)
						link = first_reference_index;
				}
				else
				{
					struct data_reference *previous = (struct data_reference *)datum_try_and_get(array, previous_index);

					if (previous && previous->next_reference_index == node_index)
						link = &previous->next_reference_index;
				}
				if (link && unlink_mode == 2)
				{
					/* (the walk's answer: the first node of the list naming the datum) */
					long walk = *first_reference_index, walk_previous = NONE;

					while (walk != NONE)
					{
						struct data_reference *walked = (struct data_reference *)datum_get(array, walk);

						if (!walked || walked->datum_index == datum_index)
							break;
						walk_previous = walk;
						walk = walked->next_reference_index;
					}
					if (walk != node_index || walk_previous != previous_index)
					{
						if (cluster_list_unlink_census[2]++ < 8)
							platform_log("%s: unlink of 0x%08lx: tables say node 0x%08lx after 0x%08lx, the walk 0x%08lx after 0x%08lx",
								array->name, (unsigned long)datum_index, (unsigned long)node_index, (unsigned long)previous_index,
								(unsigned long)walk, (unsigned long)walk_previous);
						link = NULL;
					}
				}
				if (link)
				{
					/* (reference_list_remove's own steps, at the node) */
					unsigned long slot = list_tail_slot(first_reference_index);

					if (list_tails[slot].head == first_reference_index && list_tails[slot].tail == node_index)
					{
						if (previous_index != NONE && node->next_reference_index == NONE)
							list_tails[slot].tail = previous_index;
						else
							list_tails[slot].head = NULL;
					}
					if (node->next_reference_index != NONE)
						unlink_previous_set(table, node->next_reference_index, previous_index);
					datum_delete(array, node_index);
					*link = node->next_reference_index;
					cluster_list_unlink_census[0]++;
					cluster_list_unlink_log();
					return;
				}
			}
		}
	}
	cluster_list_unlink_census[1]++;
	reference_list_remove(array, first_reference_index, datum_index);
	cluster_list_unlink_log();
}
#endif

void cluster_partition_new(
	struct cluster_partition *partition,
	char const *name)
{
	char cluster_name[256];

#ifdef HALO_LINUX
	cluster_datums_changes++;
#endif

	partition->cluster_first_data_references = game_state_malloc(
		name,
		"cluster references",
		MAXIMUM_CLUSTERS_PER_STRUCTURE * sizeof(*partition->cluster_first_data_references));

	sprintf(cluster_name, "cluster %s", name);
#ifdef HALO_LINUX
	/* the native builds' longer reference lists (halo_port_capacity.h): an
	object or light that cannot be referenced drops out of its clusters */
	partition->data_reference_data = reference_list_new(cluster_name, HALO_PORT_MAXIMUM_CLUSTER_REFERENCES);
#else
	partition->data_reference_data = reference_list_new(cluster_name, 2048);
#endif

	sprintf(cluster_name, "%s cluster", name);
#ifdef HALO_LINUX
	partition->cluster_reference_data = reference_list_new(cluster_name, HALO_PORT_MAXIMUM_CLUSTER_REFERENCES);
#else
	partition->cluster_reference_data = reference_list_new(cluster_name, 2048);
#endif

	if (!partition->cluster_first_data_references ||
		!partition->cluster_reference_data ||
		!partition->data_reference_data)
	{
		error(_error_immediate, "couldn't allocate %s cluster partition globals", name);
	}

	return;
}

void cluster_partition_make_valid(
	struct cluster_partition *partition)
{
#ifdef HALO_LINUX
	cluster_datums_changes++;
#endif
#ifdef HALO_LINUX
	list_tail_generation++;
#endif
	csmemset(
		partition->cluster_first_data_references,
		NONE,
		MAXIMUM_CLUSTERS_PER_STRUCTURE * sizeof(*partition->cluster_first_data_references));
	data_make_valid(partition->cluster_reference_data);
	data_make_valid(partition->data_reference_data);

	return;
}

void cluster_partition_make_invalid(
	struct cluster_partition *partition)
{
#ifdef HALO_LINUX
	cluster_datums_changes++;
#endif
	if (partition->cluster_reference_data->valid)
		data_make_invalid(partition->cluster_reference_data);

	if (partition->data_reference_data->valid)
		data_make_invalid(partition->data_reference_data);

	return;
}

void cluster_partition_delete(
	struct cluster_partition *partition)
{
#ifdef HALO_LINUX
	cluster_datums_changes++;
#endif
	if (partition->cluster_first_data_references)
		partition->cluster_first_data_references = NULL;

	if (partition->cluster_reference_data)
		partition->cluster_reference_data = NULL;

	if (partition->data_reference_data)
		partition->data_reference_data = NULL;

	return;
}

void cluster_partition_copy(
	struct cluster_partition *result,
	struct cluster_partition const *source)
{
#ifdef HALO_LINUX
	cluster_datums_changes++;
#endif
#ifdef HALO_LINUX
	list_tail_generation++;
#endif
	/* port (from OpenCE, MrBruh's "Harden map and network input"): no
	more clusters than the partitions hold (a map's bsp may say it has
	more) */
	csmemcpy(
		result->cluster_first_data_references,
		source->cluster_first_data_references,
		PIN(global_structure_bsp_get()->clusters.count, 0, MAXIMUM_CLUSTERS_PER_STRUCTURE) *
			sizeof(*result->cluster_first_data_references));
	reference_list_copy(
		result->cluster_reference_data,
		source->cluster_reference_data);
	reference_list_copy(
		result->data_reference_data,
		source->data_reference_data);

	return;
}

long cluster_partition_get_next_datum(
	struct cluster_partition const *partition,
	long *reference_index)
{
#ifdef HALO_LINUX
	return cluster_partition_next_ready_datum(partition, reference_index);
#else
	return reference_list_get_next_datum_index(partition->data_reference_data, reference_index);
#endif
}

#ifdef HALO_LINUX
/* (port) the walk cluster_partition_get_first_datum and _get_next_datum make
of a cluster's datums, all of it into indices, in order: the tick's
collision queries walk ~6000 objects a tick (b30's beach fight), and a call
or two per object, each asking which thread it is on, cost more than the
tests most of them fail. A render walk that must skip the tick's new datums,
and a list longer than maximum, are left to those (NONE). */
unsigned long cluster_partition_changes(
	void)
{
	return cluster_datums_changes;
}

long cluster_partition_get_cluster_datums(
	struct cluster_partition const *partition,
	short cluster_index,
	long *indices,
	long maximum)
{
	long reference_index;
	long count = 0;
	boolean cached = halo_epoch_mutator_alone_inline();
	unsigned long slot;

	/* (the render's skip of the tick's new datums: those exist only while a
	tick's epoch is open, until its join) */
	if (partition->datum_data && halo_epoch_active && !halo_epoch_sees_tick_inline())
		return NONE;
	if (cached)
	{
		for (slot = 0; slot < CLUSTER_DATUMS_CACHE_ENTRIES; slot++)
		{
			if (cluster_datums_cache[slot].partition == partition &&
				cluster_datums_cache[slot].cluster_index == cluster_index &&
				cluster_datums_cache[slot].changes == cluster_datums_changes &&
				cluster_datums_cache[slot].map_generation == halo_map_generation)
			{
				if (cluster_datums_cache[slot].count > maximum)
					return NONE;
				csmemcpy(indices, cluster_datums_cache[slot].datums, cluster_datums_cache[slot].count * sizeof(*indices));
				return cluster_datums_cache[slot].count;
			}
		}
	}
	reference_index = *code_00180fa0((struct cluster_partition *)partition, cluster_index);
	while (reference_index != NONE)
	{
		long datum_index = reference_list_walk_next(partition->data_reference_data, &reference_index);

		if (datum_index == NONE)
			break;
		if (count >= maximum)
			return NONE;
		indices[count++] = datum_index;
	}
	if (cached && count <= CLUSTER_DATUMS_CACHE_LENGTH)
	{
		slot = cluster_datums_cache_next++ % CLUSTER_DATUMS_CACHE_ENTRIES;
		cluster_datums_cache[slot].partition = partition;
		cluster_datums_cache[slot].cluster_index = cluster_index;
		cluster_datums_cache[slot].changes = cluster_datums_changes;
		cluster_datums_cache[slot].map_generation = halo_map_generation;
		cluster_datums_cache[slot].count = count;
		csmemcpy(cluster_datums_cache[slot].datums, indices, count * sizeof(*indices));
	}
	return count;
}
#endif

long cluster_partition_get_first_cluster(
	struct cluster_partition const *partition,
	long *reference_index,
	long first_cluster_reference)
{
	*reference_index = first_cluster_reference;

#ifdef HALO_LINUX
	return reference_list_walk_next(partition->cluster_reference_data, reference_index);
#else
	return reference_list_get_next_datum_index(partition->cluster_reference_data, reference_index);
#endif
}

long cluster_partition_get_next_cluster(
	struct cluster_partition const *partition,
	long *reference_index)
{
#ifdef HALO_LINUX
	return reference_list_walk_next(partition->cluster_reference_data, reference_index);
#else
	return reference_list_get_next_datum_index(partition->cluster_reference_data, reference_index);
#endif
}

#ifdef HALO_LINUX
/* (port) cluster_partition_reconnect's two halves, so the lights can keep the
clusters of a sphere they asked for (object_lights.c,
light_reconnect_to_map): the clusters a sphere at position in location's
cluster spans, at most CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS (said in
the log past that, as before), which is a function of the structure bsp, the
cluster, the position and the radius alone; and the datum put in those
clusters' lists (the caller's objects phase: HALO_TICK_PROFILE=2) */
short cluster_partition_clusters_in_sphere(
	real_point3d const *position,
	float radius,
	struct location const *location,
	short *cluster_indices)
{
	short cluster_count;

	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x72, position);
	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x73, location);

	cluster_count = structure_clusters_in_sphere(
		location->cluster_index,
		position,
		radius,
		CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS,
		cluster_indices);

	if (cluster_count > CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS)
	{
		error(_error_silent, "an object or light spanned %d clusters.", cluster_count);
		cluster_count = CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS;
	}

	return cluster_count;
}

void cluster_partition_reconnect_to_clusters(
	struct cluster_partition *partition,
	long datum_index,
	long *first_cluster_reference,
	short cluster_count,
	short const *cluster_indices)
{
	short cluster_index_index;

	cluster_datums_changes++;

	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x6f, partition);
	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x70, first_cluster_reference);
	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x71, *first_cluster_reference==NONE);

	for (cluster_index_index = 0; cluster_index_index < cluster_count; cluster_index_index++)
	{
		short const cluster_index = cluster_indices[cluster_index_index];

		long reference_before = *first_cluster_reference;
		long node_index;

		reference_list_add(
			partition->cluster_reference_data,
			first_cluster_reference,
			cluster_index);
		node_index = cluster_list_add_last(
			partition->data_reference_data,
			code_00180fa0(partition, cluster_index),
			datum_index);
		/* (perf/vita-native: the datum's reference to the cluster and its
		node in the cluster's list, for cluster_list_unlink) */
		if (*first_cluster_reference != reference_before)
		{
			int table = unlink_table_get(partition->data_reference_data, TRUE);
			unsigned long reference_absolute = (unsigned long)*first_cluster_reference & 0xFFFF;

			if (table != NONE && reference_absolute < UNLINK_TABLE_ENTRIES)
			{
				struct unlink_node *known = &unlink_tables[table].nodes[reference_absolute];

				known->reference_identifier = (unsigned short)((unsigned long)*first_cluster_reference >> 16);
				known->node_absolute = (unsigned short)((unsigned long)node_index & 0xFFFF);
				known->node_identifier = node_index == NONE ? 0 : (unsigned short)((unsigned long)node_index >> 16);
			}
		}
	}

	return;
}
#endif

void cluster_partition_reconnect(
	struct cluster_partition *partition,
	long datum_index,
	long *first_cluster_reference,
	real_point3d const *position,
	float radius,
	struct location const *location)
{
#ifdef HALO_LINUX
	short cluster_indices[CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS];
	short cluster_count;

	HALO_OBJECTS_PHASE_PUSH(_objects_phase_map);
	cluster_count = cluster_partition_clusters_in_sphere(position, radius, location, cluster_indices);
	cluster_partition_reconnect_to_clusters(partition, datum_index, first_cluster_reference, cluster_count, cluster_indices);
	HALO_OBJECTS_PHASE_POP();
#else
	HALO_OBJECTS_PHASE_PUSH(_objects_phase_map);
	short cluster_indices[64];
	short cluster_count;
	short cluster_index_index;

	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x6f, partition);
	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x70, first_cluster_reference);
	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x71, *first_cluster_reference==NONE);
	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x72, position);
	match_assert("c:\\halo\\SOURCE\\structures\\cluster_partitions.c", 0x73, location);

	cluster_count = structure_clusters_in_sphere(
		location->cluster_index,
		position,
		radius,
		NUMBEROF(cluster_indices),
		cluster_indices);

	if (cluster_count > 64)
	{
		error(_error_silent, "an object or light spanned %d clusters.", cluster_count);
		cluster_count = NUMBEROF(cluster_indices);
	}

	for (cluster_index_index = 0; cluster_index_index < cluster_count; cluster_index_index++)
	{
		short const cluster_index = cluster_indices[cluster_index_index];

		reference_list_add(
			partition->cluster_reference_data,
			first_cluster_reference,
			cluster_index);

		reference_list_add(
			partition->data_reference_data,
			code_00180fa0(partition, cluster_index),
			datum_index);
	}

	HALO_OBJECTS_PHASE_POP();
#endif
	return;
}

void cluster_partition_disconnect(
	struct cluster_partition *partition,
	long datum_index,
	long *first_cluster_reference)
{
	HALO_OBJECTS_PHASE_PUSH(_objects_phase_map);
	long cluster_reference_index = *first_cluster_reference;

#ifdef HALO_LINUX
	cluster_datums_changes++;
#endif

	while (cluster_reference_index != NONE)
	{
		struct data_reference *cluster_reference = (struct data_reference *)datum_get(
			partition->cluster_reference_data,
			cluster_reference_index);
#ifdef HALO_LINUX
		if (!cluster_reference)
		{
			/* (port) the chain names a node the tick cannot see: which
			state it is in tells whether the chain was walked twice this
			epoch or the node vanished (render_epoch.h) */
			struct datum_header *raw = (struct datum_header *)((unsigned char *)partition->cluster_reference_data->data +
				partition->cluster_reference_data->size * (cluster_reference_index & 0xFFFF));
			platform_log("cluster partition %s: disconnecting datum 0x%08lx met node 0x%08lx (slot identifier 0x%04x, epoch state %d, head 0x%08lx): crashing for the dump",
				partition->cluster_reference_data->name, (unsigned long)datum_index, (unsigned long)cluster_reference_index,
				(unsigned)(unsigned short)raw->identifier, halo_epoch_datum_state(partition->cluster_reference_data, cluster_reference_index & 0xFFFF),
				(unsigned long)*first_cluster_reference);
			*(volatile int *)88 = 0;
		}
#endif
		short const cluster_index = (short)cluster_reference->datum_index;

		datum_delete(partition->cluster_reference_data, cluster_reference_index);

#ifdef HALO_LINUX
		cluster_list_unlink(
			partition->data_reference_data,
			code_00180fa0(partition, cluster_index),
			datum_index,
			cluster_reference_index);
#else
		reference_list_remove(
			partition->data_reference_data,
			code_00180fa0(partition, cluster_index),
			datum_index);
#endif

		cluster_reference_index = cluster_reference->next_reference_index;
	}

	*first_cluster_reference = NONE;

	HALO_OBJECTS_PHASE_POP();
	return;
}

#ifdef HALO_LINUX
/* (port) cluster_partition_get_first_datum and _get_next_datum's walk, a
batch at a time: the same references read in the same order, each datum
passed over as cluster_partition_next_ready_datum would (a render's walk
skips the datums the tick is still constructing), with which thread this is
asked once for the batch rather than for each datum (see the header) */
long cluster_partition_walk_datums(
	struct cluster_partition const *partition,
	short cluster_index,
	long *reference_index,
	long *indices,
	long *references_after,
	long maximum)
{
	boolean skip_constructing = partition->datum_data && !halo_epoch_sees_tick_inline();
	long count = 0;

	if (*reference_index == NONE && cluster_index != NONE)
	{
		*reference_index = *code_00180fa0((struct cluster_partition *)partition, cluster_index);
	}
	while (count < maximum)
	{
		long datum_index = reference_list_walk_next(partition->data_reference_data, reference_index);

		while (datum_index != NONE && skip_constructing &&
			halo_epoch_datum_state(partition->datum_data, datum_index & 0xFFFF) == _halo_epoch_datum_created)
		{
			datum_index = reference_list_walk_next(partition->data_reference_data, reference_index);
		}
		if (datum_index == NONE)
		{
			break;
		}
		indices[count] = datum_index;
		references_after[count] = *reference_index;
		count++;
	}
	return count;
}
#endif

long cluster_partition_get_first_datum(
	struct cluster_partition const *partition,
	long *reference_index,
	short cluster_index)
{
	*reference_index = *code_00180fa0((struct cluster_partition *)partition, cluster_index);

#ifdef HALO_LINUX
	return cluster_partition_next_ready_datum(partition, reference_index);
#else
	return reference_list_get_next_datum_index(partition->data_reference_data, reference_index);
#endif
}

/* ---------- private code */

static long *code_00180fa0(
	struct cluster_partition *partition,
	short cluster_index)
{
	match_assert(
		"c:\\halo\\SOURCE\\structures\\cluster_partitions.c",
		0xd5,
		cluster_index>=0 && cluster_index<global_structure_bsp_get()->clusters.count);

	/* port (from OpenCE, MrBruh's "Harden map and network input"): a
	cluster index that fits no cluster's list has an empty list (what is
	put in it is not kept), not one past the lists */
	if (cluster_index < 0 || cluster_index >= MAXIMUM_CLUSTERS_PER_STRUCTURE)
	{
		static long no_cluster_first_reference;

		no_cluster_first_reference = NONE;
		return &no_cluster_first_reference;
	}

	return &partition->cluster_first_data_references[cluster_index];
}
