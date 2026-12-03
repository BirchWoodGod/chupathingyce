/*
FORGE_NETWORK.INC

Multiplayer Forge (included by forge.c, after the other includes, for its
statics): a Forge game hosted over the network (system link, or the internet
through the game's own join), its players editing one layout together.
docs/delta/peer.md (Forge) has the messages; DUMP-style notes are in
docs/forge.md (Multiplayer).

The host decides everything. Its session is the ordinary one (forge_globals:
its layout, budget, palette, saves); what it holds is sent to every client
that agreed to Delta Peer's forge capability as a snapshot (FORGE_STATE, in
1 KB pieces): the layout as a layout file (the same writer SAVE uses,
forge_variant_capture and forge_file_encode, read back on the client by the
same validator every file goes through, forge_file_decode), each record's
Forge id and, for an object the game's netcode has at the same index
everywhere (a biped, vehicle, weapon or piece of equipment:
network_objects.c), the host's object, then the Skirmish layout's markers
(never a layout file's) and the answers to clients' placings. A snapshot is
taken ten times a second and sent when it changed, and every three seconds
whatever it is (a client that joins in the middle has the whole layout within
that).

A client mirrors it (forge_network_client_apply): the networked objects are
the host's own copies (its object bound to the record by index); scenery,
machines, controls and light fixtures, which no netcode sends, are made on
the client (in its own objects' indices, which the netcode never deletes),
moved and deleted to match the host's; the markers, effects, sky and fog
taken again when theirs changed. Nothing of the layout's life runs on a
client (respawns, AI, physics): the host's objects are the host's.

Its player edits as the host's does, with the monitor, the menu and the
same buttons; what would change the layout is asked of the host instead
(FORGE_EDIT): a placing (an object of the palette, or a marker), a move
(about ten a second while something is carried, the client's own copy moved
at once), a let go, a delete, a property step. The host checks each (the
palette, the budget, the map's bounds, finite numbers) and does it with its
own Forge code; the next snapshot shows everyone. A placing's answer names
the request, and the client takes what was placed in hand. Saving, loading,
undo, new round, the sky and the map's own objects stay the host's.

Hosting: "forge host <map> [seconds]" hosts a system link game of the Forge
variant on that map and starts it that many seconds later (a lobby others
can join first; any can join after too); the host's player is the monitor as
in a local Forge game.

SPDX-FileCopyrightText: 2026 BirchWoodGod
SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifdef HALO_GAME_BROWSER

#include "interface/player_ui.h"
#include "units/biped_definitions.h"
#include "networking/network_game_globals.h"
#include "networking/network_client_manager.h"
#include "networking/network_server_manager.h"
#include "../src/delta_wire.h"
#include "../src/delta_peer.h"

/* ---------- constants */

enum
{
	FORGE_NETWORK_BLOB_VERSION = 1,
	FORGE_NETWORK_BLOB_HEADER = 16,
	FORGE_NETWORK_ID_ENTRY = 8,
	FORGE_NETWORK_SKIRMISH_ENTRY = 36,
	FORGE_NETWORK_ACK_ENTRY = 8,
	FORGE_NETWORK_MAXIMUM_ACKS = 16,
	FORGE_NETWORK_MAXIMUM_SKIRMISH = 64,
	FORGE_NETWORK_BLOB_SIZE = DELTA_WIRE_FORGE_MAXIMUM_TOTAL,

	FORGE_NETWORK_EDIT_VERSION = 1,
	FORGE_NETWORK_EDIT_SIZE = 56,
	FORGE_NETWORK_MAXIMUM_EDITS = 64,
	FORGE_NETWORK_MAXIMUM_HOLDS = 16,

	/* milliseconds: how often the host takes a snapshot, sends it unchanged,
	lets go of a client's hold it hears nothing of; how often a client sends
	what it carries, and how long a client waits for its placing's answer */
	FORGE_NETWORK_CAPTURE_INTERVAL = 100,
	FORGE_NETWORK_RESEND_INTERVAL = 3000,
	FORGE_NETWORK_HOLD_EXPIRY = 1500,
	FORGE_NETWORK_MOVE_INTERVAL = 100,
	FORGE_NETWORK_PLACE_WAIT = 3000,
	/* ... a client forgets its host's Forge with no snapshot this long */
	FORGE_NETWORK_CLIENT_EXPIRY = 10000,
};


/* ---------- structures */

struct forge_network_edit
{
	short machine_index;
	unsigned char op;
	unsigned long request;
	long id;
	unsigned long argument;
	short row;
	short step;
	struct forge_transform transform;
};

struct forge_network_hold
{
	long id;
	short machine_index;
	struct forge_transform transform;
	unsigned long time;
};

/* ---------- globals */

static struct
{
	boolean registered;
	/* (host) the game asked for by "forge host": its map, the seconds until
	it starts, how far along */
	boolean hosting;
	short host_stage;
	real host_seconds;
	real host_start_delay;
	char host_map[128];
	/* (host) the snapshot: its bytes, revision, when taken and sent */
	unsigned char blob[FORGE_NETWORK_BLOB_SIZE];
	long blob_size;
	unsigned int blob_crc;
	unsigned long revision;
	unsigned long capture_time;
	unsigned long send_time;
	boolean capture_failed_said;
	/* (host) the ids of the records forge_variant_capture writes, and the
	host's objects (NONE for none), while capturing */
	boolean capturing;
	long capture_ids[FORGE_FILE_MAXIMUM_RECORDS];
	long capture_objects[FORGE_FILE_MAXIMUM_RECORDS];
	/* (host) placings answered: the request and the id placed */
	unsigned long ack_requests[FORGE_NETWORK_MAXIMUM_ACKS];
	long ack_ids[FORGE_NETWORK_MAXIMUM_ACKS];
	short ack_count;
	short ack_next;
	/* (host) the edits heard, done in forge_update; the clients' holds */
	struct forge_network_edit edits[FORGE_NETWORK_MAXIMUM_EDITS];
	short edit_count;
	struct forge_network_hold holds[FORGE_NETWORK_MAXIMUM_HOLDS];
	short hold_count;
	long edits_done;
	long edits_refused;

	/* (client) the snapshot coming in, piece by piece */
	unsigned char incoming[FORGE_NETWORK_BLOB_SIZE];
	unsigned long incoming_revision;
	long incoming_total;
	unsigned char incoming_have[DELTA_WIRE_FORGE_MAXIMUM_TOTAL / DELTA_WIRE_FORGE_CHUNK];
	short incoming_pieces;
	boolean incoming_session;
	/* (client) the newest whole one, not yet applied */
	unsigned char ready[FORGE_NETWORK_BLOB_SIZE];
	long ready_size;
	unsigned long ready_revision;
	boolean ready_session;
	boolean ready_pending;
	/* (client) applied: its revision, when the last came, the markers' and the
	sky's checksums (taken again only when they change) */
	boolean client;
	unsigned long applied_revision;
	unsigned long heard_time;
	unsigned int markers_crc;
	unsigned int environment_crc;
	/* (client) its requests' numbers (a random high half), its placing that
	waits for an answer (0 none), whether a marker, how far it is held; the
	last move sent */
	unsigned long request_base;
	unsigned long request_count;
	unsigned long place_request;
	boolean place_marker;
	real place_distance;
	unsigned long place_time;
	unsigned long move_time;
	long snapshots_applied;
} forge_network;

static struct forge_file_layout forge_network_layout;

/* ---------- bytes */

static void forge_network_put_u16(unsigned char *data, unsigned int value)
{
	data[0] = (unsigned char)(value & 0xFF);
	data[1] = (unsigned char)((value >> 8) & 0xFF);
}

static void forge_network_put_u32(unsigned char *data, unsigned long value)
{
	data[0] = (unsigned char)(value & 0xFF);
	data[1] = (unsigned char)((value >> 8) & 0xFF);
	data[2] = (unsigned char)((value >> 16) & 0xFF);
	data[3] = (unsigned char)((value >> 24) & 0xFF);
}

static unsigned int forge_network_u16(unsigned char const *data)
{
	return (unsigned int)data[0] | ((unsigned int)data[1] << 8);
}

static unsigned long forge_network_u32(unsigned char const *data)
{
	return (unsigned long)data[0] | ((unsigned long)data[1] << 8) | ((unsigned long)data[2] << 16) |
		((unsigned long)data[3] << 24);
}

static void forge_network_put_real(unsigned char *data, real value)
{
	float single = (float)value;
	unsigned int bits;

	csmemcpy(&bits, &single, sizeof(bits));
	forge_network_put_u32(data, bits);
}

static real forge_network_real(unsigned char const *data)
{
	unsigned int bits = (unsigned int)forge_network_u32(data);
	float single;

	csmemcpy(&single, &bits, sizeof(single));
	return single;
}

static void forge_network_put_transform(unsigned char *data, struct forge_transform const *transform)
{
	forge_network_put_real(data, transform->position.x);
	forge_network_put_real(data + 4, transform->position.y);
	forge_network_put_real(data + 8, transform->position.z);
	forge_network_put_real(data + 12, transform->forward.i);
	forge_network_put_real(data + 16, transform->forward.j);
	forge_network_put_real(data + 20, transform->forward.k);
	forge_network_put_real(data + 24, transform->up.i);
	forge_network_put_real(data + 28, transform->up.j);
	forge_network_put_real(data + 32, transform->up.k);
}

/* a transform read and checked: finite, within the files' bounds, its
facing made whole (a facing of nothing: along the ground, upright) */
static boolean forge_network_transform(unsigned char const *data, struct forge_transform *transform)
{
	real values[9];
	short index;

	for (index = 0; index < 9; index++)
	{
		values[index] = forge_network_real(data + index * 4);
		if (!(values[index] > -FORGE_FILE_MAXIMUM_COORDINATE && values[index] < FORGE_FILE_MAXIMUM_COORDINATE))
			return FALSE;
	}
	transform->position.x = values[0];
	transform->position.y = values[1];
	transform->position.z = values[2];
	transform->forward.i = values[3];
	transform->forward.j = values[4];
	transform->forward.k = values[5];
	transform->up.i = values[6];
	transform->up.j = values[7];
	transform->up.k = values[8];
	if (normalize3d(&transform->forward) < 0.0001f)
		transform->forward = *global_forward3d;
	if (normalize3d(&transform->up) < 0.0001f)
		transform->up = *global_up3d;
	return TRUE;
}

/* ---------- the session's connection */

/* whether this machine's game may be a Forge game: a local one, or the
network game this machine hosts as a Forge game ("forge host"), or a client's
whose host sends its Forge */
static boolean forge_network_connection_allowed(
	void)
{
	short connection = game_connection();

	return connection == _game_connection_local ||
		(connection == _game_connection_network_server && forge_network.hosting) ||
		(connection == _game_connection_network_client && forge_network.client);
}

static boolean forge_network_is_client(
	void)
{
	return forge_network.client && game_connection() == _game_connection_network_client;
}

static boolean forge_network_is_host(
	void)
{
	return forge_network.hosting && game_connection() == _game_connection_network_server;
}

/* ---------- (host) the snapshot */

/* (forge_variant_capture, forge_spawns_capture, forge_environment_capture:
the record about to be written) its id and the host's object */
static void forge_network_capture_id(
	struct forge_file_layout const *layout,
	long id,
	long object_index)
{
	short index = layout->record_count;

	if (!forge_network.capturing || index < 0 || index >= FORGE_FILE_MAXIMUM_RECORDS)
		return;
	forge_network.capture_ids[index] = id;
	forge_network.capture_objects[index] = object_index;
}

/* whether a group's objects are the netcode's (the same index everywhere,
the host's own: network_objects.c NETWORKED_OBJECT_TYPES), an AI character's
unit too */
static boolean forge_network_group_networked(
	unsigned long group_tag)
{
	return group_tag == VEHICLE_DEFINITION_TAG || group_tag == WEAPON_DEFINITION_TAG ||
		group_tag == EQUIPMENT_DEFINITION_TAG || group_tag == BIPED_DEFINITION_TAG ||
		group_tag == ACTOR_VARIANT_DEFINITION_TAG;
}

static long forge_network_capture(
	unsigned char *blob,
	long capacity)
{
	char why[FORGE_STORE_WHY_SIZE];
	char title[FORGE_FILE_TITLE_SIZE];
	int result = 0;
	int file_size;
	long offset;
	short index;
	short skirmish = 0;
	short record_count;

	forge_network.capturing = TRUE;
	for (index = 0; index < FORGE_FILE_MAXIMUM_RECORDS; index++)
	{
		forge_network.capture_ids[index] = 0;
		forge_network.capture_objects[index] = NONE;
	}
	snprintf(title, sizeof(title), "%s", forge_globals.variant_title[0] ? forge_globals.variant_title : "Forge");
	if (!forge_variant_capture(&forge_network_layout, title, NULL, TRUE, why, (int)sizeof(why)))
	{
		forge_network.capturing = FALSE;
		return 0;
	}
	forge_network.capturing = FALSE;
	/* (no date: the bytes change only when the layout does) */
	csmemset(forge_network_layout.date, 0, sizeof(forge_network_layout.date));
	record_count = forge_network_layout.record_count;
	file_size = forge_file_encode(&forge_network_layout, blob + FORGE_NETWORK_BLOB_HEADER,
		(int)(capacity - FORGE_NETWORK_BLOB_HEADER), &result);
	if (file_size <= 0)
	{
		if (!forge_network.capture_failed_said)
		{
			forge_network.capture_failed_said = TRUE;
			platform_log("forge network: the layout could not be written for the clients (%s)",
				forge_file_result_name(result));
		}
		return 0;
	}
	offset = FORGE_NETWORK_BLOB_HEADER + file_size;
	/* (the records' ids and objects) */
	if (offset + record_count * FORGE_NETWORK_ID_ENTRY > capacity)
		return 0;
	for (index = 0; index < record_count; index++)
	{
		forge_network_put_u32(blob + offset, (unsigned long)forge_network.capture_ids[index]);
		forge_network_put_u32(blob + offset + 4, (unsigned long)forge_network.capture_objects[index]);
		offset += FORGE_NETWORK_ID_ENTRY;
	}
	/* (the Skirmish layout's markers: forge_skirmish.inc's, never a layout
	file's) */
	for (index = 0; index < forge_globals.spawn_count && skirmish < FORGE_NETWORK_MAXIMUM_SKIRMISH; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];
		unsigned char *entry = blob + offset;
		float angles[3];

		if (!forge_spawn_is_skirmish(spawn))
			continue;
		if (offset + FORGE_NETWORK_SKIRMISH_ENTRY > capacity)
			return 0;
		csmemset(entry, 0, FORGE_NETWORK_SKIRMISH_ENTRY);
		forge_network_put_u32(entry, (unsigned long)spawn->id);
		entry[4] = (unsigned char)spawn->kind;
		entry[5] = (unsigned char)spawn->team;
		forge_network_put_u16(entry + 6, (unsigned int)(unsigned short)spawn->channel);
		forge_network_put_u16(entry + 8, (unsigned int)(unsigned short)spawn->option);
		entry[10] = spawn->volume_shape;
		entry[11] = spawn->volume_size[0];
		entry[12] = spawn->volume_size[1];
		entry[13] = spawn->volume_size[2];
		entry[14] = spawn->volume_amount;
		entry[15] = spawn->volume_target;
		forge_network_put_real(entry + 16, spawn->home.position.x);
		forge_network_put_real(entry + 20, spawn->home.position.y);
		forge_network_put_real(entry + 24, spawn->home.position.z);
		forge_angles_from_facing(&spawn->home.forward, global_up3d, angles);
		forge_network_put_real(entry + 28, angles[0]);
		offset += FORGE_NETWORK_SKIRMISH_ENTRY;
		skirmish++;
	}
	/* (the placings answered) */
	if (offset + forge_network.ack_count * FORGE_NETWORK_ACK_ENTRY > capacity)
		return 0;
	for (index = 0; index < forge_network.ack_count; index++)
	{
		forge_network_put_u32(blob + offset, forge_network.ack_requests[index]);
		forge_network_put_u32(blob + offset + 4, (unsigned long)forge_network.ack_ids[index]);
		offset += FORGE_NETWORK_ACK_ENTRY;
	}
	blob[0] = 'H';
	blob[1] = 'F';
	blob[2] = 'M';
	blob[3] = 'P';
	blob[4] = FORGE_NETWORK_BLOB_VERSION;
	blob[5] = 0;
	forge_network_put_u16(blob + 6, (unsigned int)record_count);
	forge_network_put_u32(blob + 8, (unsigned long)file_size);
	forge_network_put_u16(blob + 12, (unsigned int)skirmish);
	forge_network_put_u16(blob + 14, (unsigned int)forge_network.ack_count);
	return offset;
}

static void forge_network_send(
	int machine_index)
{
	struct delta_wire_forge_state state;
	long offset;

	if (forge_network.blob_size <= 0)
		return;
	for (offset = 0; offset < forge_network.blob_size; offset += DELTA_WIRE_FORGE_CHUNK)
	{
		csmemset(&state, 0, sizeof(state));
		state.revision = (delta_u32)forge_network.revision;
		state.total = (delta_u32)forge_network.blob_size;
		state.offset = (delta_u32)offset;
		state.length = (int)MIN((long)DELTA_WIRE_FORGE_CHUNK, forge_network.blob_size - offset);
		state.flags = DELTA_WIRE_FORGE_SESSION;
		state.data = forge_network.blob + offset;
		delta_peer_game_send_forge_state(machine_index, &state);
	}
}

static void forge_network_host_frame(
	void)
{
	unsigned long now = system_milliseconds();
	long size;
	unsigned int crc;

	if (!forge_network_is_host() || !forge_globals.game_active || forge_globals.playing || forge_globals.game_requested)
		return;
	if (!delta_peer_game_forge_clients())
		return;
	if ((long)(now - forge_network.capture_time) < FORGE_NETWORK_CAPTURE_INTERVAL)
		return;
	forge_network.capture_time = now;
	size = forge_network_capture(forge_network.blob, FORGE_NETWORK_BLOB_SIZE);
	if (size <= 0)
		return;
	crc = forge_file_crc32(0, forge_network.blob, (int)size);
	if (crc != forge_network.blob_crc || size != forge_network.blob_size || !forge_network.revision)
	{
		forge_network.blob_crc = crc;
		forge_network.blob_size = size;
		forge_network.revision++;
		if (!forge_network.revision)
			forge_network.revision = 1;
		forge_network_send(-1);
		forge_network.send_time = now;
		return;
	}
	if ((long)(now - forge_network.send_time) >= FORGE_NETWORK_RESEND_INTERVAL)
	{
		forge_network_send(-1);
		forge_network.send_time = now;
	}
}

/* ---------- (host) the edits */

static void forge_network_ack(
	unsigned long request,
	long id)
{
	forge_network.ack_requests[forge_network.ack_next] = request;
	forge_network.ack_ids[forge_network.ack_next] = id;
	forge_network.ack_next = (short)((forge_network.ack_next + 1) % FORGE_NETWORK_MAXIMUM_ACKS);
	if (forge_network.ack_count < FORGE_NETWORK_MAXIMUM_ACKS)
		forge_network.ack_count++;
}

static struct forge_placed *forge_network_placed_of_id(
	long id)
{
	short index;

	for (index = 0; id && index < forge_globals.placed_count && index < FORGE_MAXIMUM_OBJECTS; index++)
	{
		if (forge_globals.placed[index].id == id)
			return &forge_globals.placed[index];
	}
	return NULL;
}

static struct forge_network_hold *forge_network_hold_of_id(
	long id)
{
	short index;

	for (index = 0; index < forge_network.hold_count; index++)
	{
		if (forge_network.holds[index].id == id)
			return &forge_network.holds[index];
	}
	return NULL;
}

static void forge_network_hold_release(
	struct forge_network_hold *hold)
{
	struct forge_placed *placed = forge_network_placed_of_id(hold->id);
	short index = (short)(hold - forge_network.holds);

	if (placed && forge_object_alive(placed->object_index))
	{
		struct object_datum *object = object_get(placed->object_index);

		object_set_position(placed->object_index, &hold->transform.position, &hold->transform.forward,
			&hold->transform.up);
		SET_FLAG(object->object.flags, _object_at_rest_bit, FALSE);
		forge_item_unburied(placed->object_index);
		forge_settle(placed->object_index);
	}
	if (index >= 0 && index < forge_network.hold_count)
	{
		forge_network.holds[index] = forge_network.holds[forge_network.hold_count - 1];
		forge_network.hold_count--;
	}
}

static void forge_network_hold_set(
	short machine_index,
	long id,
	struct forge_transform const *transform)
{
	struct forge_network_hold *hold = forge_network_hold_of_id(id);

	if (!hold)
	{
		if (forge_network.hold_count >= FORGE_NETWORK_MAXIMUM_HOLDS)
			return;
		hold = &forge_network.holds[forge_network.hold_count++];
	}
	hold->id = id;
	hold->machine_index = machine_index;
	hold->transform = *transform;
	hold->time = system_milliseconds();
}

/* (each update) what the clients carry, where they carry it, as the host's
own hold is (forge_held_object_place); a hold not heard of for a while let
go */
static void forge_network_holds_update(
	void)
{
	unsigned long now = system_milliseconds();
	short index;

	for (index = forge_network.hold_count - 1; index >= 0; index--)
	{
		struct forge_network_hold *hold = &forge_network.holds[index];
		struct forge_placed *placed = forge_network_placed_of_id(hold->id);

		if (!placed || !forge_object_alive(placed->object_index))
		{
			forge_network.holds[index] = forge_network.holds[--forge_network.hold_count];
			continue;
		}
		if ((long)(now - hold->time) > FORGE_NETWORK_HOLD_EXPIRY)
		{
			forge_network_hold_release(hold);
			continue;
		}
		{
			struct object_datum *object = object_get(placed->object_index);

			object_set_position(placed->object_index, &hold->transform.position, &hold->transform.forward,
				&hold->transform.up);
			object->object.translational_velocity = *global_zero_vector3d;
			object->object.angular_velocity = *global_zero_vector3d;
			placed->home = hold->transform;
			placed->has_home = TRUE;
		}
	}
}

static boolean forge_network_marker_kind_allowed(
	short kind)
{
	return kind >= 0 && kind < NUMBER_OF_FORGE_MARKER_KINDS && kind != _forge_spawn_effect && kind != _forge_spawn_decal;
}

static boolean forge_network_within_map(
	real_point3d const *position)
{
	struct structure_bsp *structure = global_structure_bsp_get();

	return !structure || (position->x >= structure->world_bounds.x0 - FORGE_WORLD_BOUNDS_MARGIN &&
		position->x <= structure->world_bounds.x1 + FORGE_WORLD_BOUNDS_MARGIN &&
		position->y >= structure->world_bounds.y0 - FORGE_WORLD_BOUNDS_MARGIN &&
		position->y <= structure->world_bounds.y1 + FORGE_WORLD_BOUNDS_MARGIN &&
		position->z >= structure->world_bounds.z0 - FORGE_WORLD_BOUNDS_MARGIN &&
		position->z <= structure->world_bounds.z1 + FORGE_WORLD_BOUNDS_MARGIN);
}

static boolean forge_network_edit_do(
	struct forge_network_edit const *edit)
{
	struct forge_placed *placed = forge_network_placed_of_id(edit->id);
	struct forge_spawn *spawn = edit->id ? forge_spawn_of_id(edit->id) : NULL;

	switch (edit->op)
	{
	case _forge_edit_spawn_object:
	{
		long tag_index = (long)edit->argument;
		short refusal;
		long object_index;

		/* (a tag of the host's palette, never an AI character: their tags are
		brought in on a local game alone) */
		if (forge_palette_of_tag(tag_index) == NONE || tag_get_group_tag(tag_index) == ACTOR_VARIANT_DEFINITION_TAG ||
			!forge_network_within_map(&edit->transform.position))
		{
			return FALSE;
		}
		object_index = forge_place(tag_index, &edit->transform.position, &edit->transform.forward, &edit->transform.up,
			TRUE, &refusal);
		placed = forge_placed_of_object(object_index);
		if (!placed)
			return FALSE;
		forge_network_ack(edit->request, placed->id);
		forge_network_hold_set(edit->machine_index, placed->id, &edit->transform);
		platform_log("forge network: machine %d placed #%ld (%s)", edit->machine_index, placed->id,
			forge_tag_leaf(tag_index));
		return TRUE;
	}
	case _forge_edit_spawn_marker:
	{
		short kind = (short)edit->argument;

		if (!forge_network_marker_kind_allowed(kind) || !forge_network_within_map(&edit->transform.position) ||
			forge_objects_counted() >= forge_objects_budget())
		{
			return FALSE;
		}
		spawn = forge_spawn_add(0, kind, NONE, 0, forge_marker_new_index(kind), &edit->transform);
		if (!spawn)
			return FALSE;
		forge_network_ack(edit->request, spawn->id);
		forge_netgame_changed();
		forge_spawn_log("placed (network)", spawn);
		return TRUE;
	}
	case _forge_edit_move:
	case _forge_edit_drop:
		if (!forge_network_within_map(&edit->transform.position))
			return FALSE;
		if (spawn)
		{
			/* (the host's own hold of it wins) */
			if (forge_globals.held_marker_id == spawn->id)
				return FALSE;
			spawn->home.position = edit->transform.position;
			spawn->home.forward = edit->transform.forward;
			spawn->home.forward.k = 0.f;
			if (normalize3d(&spawn->home.forward) < 0.0001f)
				spawn->home.forward = *global_forward3d;
			spawn->home.up = *global_up3d;
			forge_netgame_changed();
			return TRUE;
		}
		if (!placed || !forge_object_alive(placed->object_index) ||
			placed->object_index == forge_globals.held_object_index)
		{
			return FALSE;
		}
		forge_network_hold_set(edit->machine_index, placed->id, &edit->transform);
		if (edit->op == _forge_edit_drop)
			forge_network_hold_release(forge_network_hold_of_id(placed->id));
		return TRUE;
	case _forge_edit_delete:
		if (spawn)
		{
			forge_spawn_delete(spawn->id);
			forge_netgame_changed();
			return TRUE;
		}
		if (!placed)
			return FALSE;
		if (placed->object_index != NONE && forge_object_alive(placed->object_index))
		{
			long object_index = placed->object_index;

			if (forge_object_is_players(object_index))
				return FALSE;
			if (object_index == forge_globals.held_object_index)
				forge_globals.held_object_index = NONE;
			forge_placed_forget_object(object_index);
			object_delete(object_index);
		}
		else
		{
			forge_placed_forget_id(placed->id);
		}
		forge_globals.deleted_count++;
		forge_placed_update();
		return TRUE;
	case _forge_edit_property:
	{
		long held_object_index = forge_globals.held_object_index;
		long held_marker_id = forge_globals.held_marker_id;
		long properties_object_index = forge_globals.properties_object_index;
		long properties_marker_id = forge_globals.properties_marker_id;
		short property = edit->row;

		if (!spawn && !(placed && forge_object_alive(placed->object_index)))
			return FALSE;
		if (edit->step < -1 || edit->step > 1 || property < 0 || property >= NUMBER_OF_FORGE_PROPERTIES)
			return FALSE;
		/* (the property stepped as the host's own menu steps it, of that
		object or marker, the host's own hold put aside meanwhile) */
		forge_globals.held_object_index = NONE;
		forge_globals.held_marker_id = 0;
		forge_globals.properties_object_index = spawn ? NONE : placed->object_index;
		forge_globals.properties_marker_id = spawn ? spawn->id : 0;
		forge_property_apply(property, edit->step);
		forge_globals.held_object_index = held_object_index;
		forge_globals.held_marker_id = held_marker_id;
		forge_globals.properties_object_index = properties_object_index;
		forge_globals.properties_marker_id = properties_marker_id;
		return TRUE;
	}
	}
	return FALSE;
}

/* (forge_update, before the tick) the edits heard since */
static void forge_network_host_update(
	void)
{
	short index;

	if (!forge_network_is_host() || !forge_globals.game_active || forge_globals.playing)
	{
		forge_network.edit_count = 0;
		forge_network.hold_count = 0;
		return;
	}
	for (index = 0; index < forge_network.edit_count; index++)
	{
		if (forge_network_edit_do(&forge_network.edits[index]))
		{
			forge_network.edits_done++;
		}
		else
		{
			forge_network.edits_refused++;
			platform_log("forge network: machine %d's edit %d of #%ld refused", forge_network.edits[index].machine_index,
				forge_network.edits[index].op, forge_network.edits[index].id);
		}
	}
	forge_network.edit_count = 0;
	forge_network_holds_update();
}

/* (Delta Peer) an edit from a client's machine: read and kept for
forge_update */
static void forge_network_edit_heard(
	void *context,
	int machine_index,
	unsigned char const *data,
	int size)
{
	struct forge_network_edit *edit;

	(void)context;
	if (!forge_network_is_host() || size < FORGE_NETWORK_EDIT_SIZE || data[0] != FORGE_NETWORK_EDIT_VERSION ||
		data[1] < _forge_edit_spawn_object || data[1] >= NUMBER_OF_FORGE_EDITS ||
		forge_network.edit_count >= FORGE_NETWORK_MAXIMUM_EDITS)
	{
		forge_network.edits_refused++;
		return;
	}
	edit = &forge_network.edits[forge_network.edit_count];
	csmemset(edit, 0, sizeof(*edit));
	edit->machine_index = (short)machine_index;
	edit->op = data[1];
	edit->request = forge_network_u32(data + 4);
	edit->id = (long)forge_network_u32(data + 8);
	edit->argument = forge_network_u32(data + 12);
	edit->row = (short)forge_network_u16(data + 16);
	edit->step = (short)forge_network_u16(data + 18);
	if (!forge_network_transform(data + 20, &edit->transform))
	{
		forge_network.edits_refused++;
		return;
	}
	/* (a move replaces the same thing's move still waiting) */
	if (edit->op == _forge_edit_move)
	{
		short index;

		for (index = 0; index < forge_network.edit_count; index++)
		{
			if (forge_network.edits[index].op == _forge_edit_move && forge_network.edits[index].id == edit->id)
			{
				forge_network.edits[index] = *edit;
				return;
			}
		}
	}
	forge_network.edit_count++;
}

/* ---------- (client) asking */

static boolean forge_network_ask(
	unsigned char op,
	long id,
	unsigned long argument,
	short row,
	short step,
	struct forge_transform const *transform,
	unsigned long *request)
{
	unsigned char data[FORGE_NETWORK_EDIT_SIZE];
	struct forge_transform none;
	unsigned long number;

	if (!forge_network.request_base)
		forge_network.request_base = ((unsigned long)(system_milliseconds() * 2654435761UL) & 0x7FFF0000UL) | 0x10000UL;
	number = forge_network.request_base | (++forge_network.request_count & 0xFFFF);
	if (!transform)
	{
		none.position = *global_origin3d;
		none.forward = *global_forward3d;
		none.up = *global_up3d;
		transform = &none;
	}
	csmemset(data, 0, sizeof(data));
	data[0] = FORGE_NETWORK_EDIT_VERSION;
	data[1] = op;
	forge_network_put_u32(data + 4, number);
	forge_network_put_u32(data + 8, (unsigned long)id);
	forge_network_put_u32(data + 12, argument);
	forge_network_put_u16(data + 16, (unsigned int)(unsigned short)row);
	forge_network_put_u16(data + 18, (unsigned int)(unsigned short)step);
	forge_network_put_transform(data + 20, transform);
	if (request)
		*request = number;
	if (!delta_peer_game_forge_edit(data, (int)sizeof(data)))
	{
		forge_notice("%s", "The host's Forge can't be reached.");
		return FALSE;
	}
	return TRUE;
}

/* (forge_place on a client) a palette tag's placing asked of the host;
forge_spawn holds it once the host says what it placed */
static void forge_network_ask_place(
	long tag_index,
	struct forge_transform const *transform,
	boolean marker)
{
	real_point3d camera;
	real_vector3d forward;
	unsigned long request = 0;

	if (!marker && tag_get_group_tag(tag_index) == ACTOR_VARIANT_DEFINITION_TAG)
	{
		forge_notice("%s", "AI characters are placed in a local Forge game only.");
		return;
	}
	if (!forge_network_ask(marker ? _forge_edit_spawn_marker : _forge_edit_spawn_object, 0, (unsigned long)tag_index, 0,
		0, transform, &request))
	{
		return;
	}
	forge_network.place_request = request;
	forge_network.place_marker = marker;
	forge_network.place_time = system_milliseconds();
	forge_network.place_distance = FORGE_MINIMUM_HOLD_DISTANCE + 2.f;
	if (forge_camera_get(&camera, &forward))
	{
		real_vector3d to;

		to.i = transform->position.x - camera.x;
		to.j = transform->position.y - camera.y;
		to.k = transform->position.z - camera.z;
		forge_network.place_distance = PIN(magnitude3d(&to), FORGE_MINIMUM_HOLD_DISTANCE, FORGE_MAXIMUM_HOLD_DISTANCE);
	}
}

/* (each update on a client) what it carries told to the host, ten times a
second */
static void forge_network_client_moves(
	void)
{
	unsigned long now = system_milliseconds();
	struct forge_transform transform;
	struct forge_placed *placed;

	if ((long)(now - forge_network.move_time) < FORGE_NETWORK_MOVE_INTERVAL)
		return;
	if (forge_globals.held_marker_id)
	{
		transform.position = forge_globals.held_marker_position;
		transform.forward = forge_globals.held_forward;
		transform.up = *global_up3d;
		forge_network_ask(_forge_edit_move, forge_globals.held_marker_id, 0, 0, 0, &transform, NULL);
		forge_network.move_time = now;
		return;
	}
	placed = forge_placed_of_object(forge_globals.held_object_index);
	if (placed && forge_object_alive(placed->object_index))
	{
		forge_transform_get(placed->object_index, &transform);
		forge_network_ask(_forge_edit_move, placed->id, 0, 0, 0, &transform, NULL);
		forge_network.move_time = now;
	}
}

/* ---------- (client) the snapshot */

static void forge_network_state_heard(
	void *context,
	struct delta_wire_forge_state const *state)
{
	long piece;

	(void)context;
	if (game_connection() != _game_connection_network_client)
		return;
	if (state->total > FORGE_NETWORK_BLOB_SIZE)
		return;
	if (state->revision != forge_network.incoming_revision || (long)state->total != forge_network.incoming_total)
	{
		forge_network.incoming_revision = state->revision;
		forge_network.incoming_total = (long)state->total;
		forge_network.incoming_pieces = 0;
		csmemset(forge_network.incoming_have, 0, sizeof(forge_network.incoming_have));
	}
	/* (any piece, a resent one too, says the host's Forge is there) */
	forge_network.heard_time = system_milliseconds();
	piece = (long)(state->offset / DELTA_WIRE_FORGE_CHUNK);
	if (piece < 0 || piece >= (long)sizeof(forge_network.incoming_have) || forge_network.incoming_have[piece])
		return;
	csmemcpy(forge_network.incoming + state->offset, state->data, (size_t)state->length);
	forge_network.incoming_have[piece] = 1;
	forge_network.incoming_pieces++;
	forge_network.incoming_session = (state->flags & DELTA_WIRE_FORGE_SESSION) != 0;
	forge_network.heard_time = system_milliseconds();
	if ((long)forge_network.incoming_pieces * DELTA_WIRE_FORGE_CHUNK >= forge_network.incoming_total &&
		state->revision != forge_network.applied_revision)
	{
		csmemcpy(forge_network.ready, forge_network.incoming, (size_t)forge_network.incoming_total);
		forge_network.ready_size = forge_network.incoming_total;
		forge_network.ready_revision = state->revision;
		forge_network.ready_session = forge_network.incoming_session;
		forge_network.ready_pending = TRUE;
	}
}

/* a client's own copy of a layout object no netcode sends (scenery,
machines, controls, light fixtures) made */
static long forge_network_local_object(
	long tag_index,
	struct forge_transform const *transform)
{
	struct object_placement_data placement;
	long object_index;

	object_placement_data_new(&placement, tag_index, NONE);
	SET_FLAG(placement.flags, _new_object_never_automatically_delete_bit, TRUE);
	placement.position = transform->position;
	placement.forward = transform->forward;
	placement.up = transform->up;
	forge_placing_exact = 1;
	object_index = object_new(&placement);
	forge_placing_exact = 0;
	return object_index;
}

static boolean forge_network_transforms_near(
	struct forge_transform const *a,
	struct forge_transform const *b)
{
	return fabsf((float)(a->position.x - b->position.x)) < 0.001f && fabsf((float)(a->position.y - b->position.y)) < 0.001f &&
		fabsf((float)(a->position.z - b->position.z)) < 0.001f && fabsf((float)(a->forward.i - b->forward.i)) < 0.001f &&
		fabsf((float)(a->forward.j - b->forward.j)) < 0.001f && fabsf((float)(a->forward.k - b->forward.k)) < 0.001f &&
		fabsf((float)(a->up.i - b->up.i)) < 0.001f && fabsf((float)(a->up.j - b->up.j)) < 0.001f &&
		fabsf((float)(a->up.k - b->up.k)) < 0.001f;
}

static boolean forge_network_record_is_marker(
	struct forge_file_record const *record)
{
	return record->kind != _forge_record_object && record->kind != _forge_record_environment;
}

/* the snapshot taken: the layout's objects, markers and sky as the host has
them */
static void forge_network_client_apply(
	unsigned char const *blob,
	long size)
{
	static struct forge_placed placed[FORGE_MAXIMUM_OBJECTS];
	char map_short[FORGE_FILE_MAP_NAME_SIZE];
	char why[128];
	long tags[FORGE_FILE_MAXIMUM_PATHS];
	unsigned char const *ids;
	unsigned char const *skirmish;
	unsigned char const *acks;
	long file_size;
	short record_count;
	short skirmish_count;
	short ack_count;
	short placed_count = 0;
	short index;
	unsigned int markers_crc = 0;
	unsigned int environment_crc = 0;
	short made = 0;
	short moved = 0;
	short deleted = 0;

	if (size < FORGE_NETWORK_BLOB_HEADER || blob[0] != 'H' || blob[1] != 'F' || blob[2] != 'M' || blob[3] != 'P' ||
		blob[4] != FORGE_NETWORK_BLOB_VERSION)
	{
		return;
	}
	record_count = (short)forge_network_u16(blob + 6);
	file_size = (long)forge_network_u32(blob + 8);
	skirmish_count = (short)forge_network_u16(blob + 12);
	ack_count = (short)forge_network_u16(blob + 14);
	if (file_size <= 0 || file_size > FORGE_FILE_MAXIMUM_SIZE || record_count < 0 ||
		record_count > FORGE_FILE_MAXIMUM_RECORDS || skirmish_count < 0 || skirmish_count > FORGE_NETWORK_MAXIMUM_SKIRMISH ||
		ack_count < 0 || ack_count > FORGE_NETWORK_MAXIMUM_ACKS ||
		size != FORGE_NETWORK_BLOB_HEADER + file_size + record_count * FORGE_NETWORK_ID_ENTRY +
			skirmish_count * FORGE_NETWORK_SKIRMISH_ENTRY + ack_count * FORGE_NETWORK_ACK_ENTRY)
	{
		platform_log("forge network: a snapshot of the wrong shape (%ld bytes) dropped", size);
		return;
	}
	if (global_scenario_index == NONE ||
		!forge_map_short_name(tag_get_name(global_scenario_index), map_short, sizeof(map_short)))
	{
		return;
	}
	why[0] = 0;
	if (forge_file_decode(blob + FORGE_NETWORK_BLOB_HEADER, (int)file_size, map_short, &forge_network_layout, why,
		(int)sizeof(why)) != _forge_file_ok || forge_network_layout.record_count != record_count)
	{
		platform_log("forge network: the host's layout was refused: %s", why);
		return;
	}
	ids = blob + FORGE_NETWORK_BLOB_HEADER + file_size;
	skirmish = ids + record_count * FORGE_NETWORK_ID_ENTRY;
	acks = skirmish + skirmish_count * FORGE_NETWORK_SKIRMISH_ENTRY;
	forge_palette_ready();
	for (index = 0; index < forge_network_layout.path_count; index++)
	{
		tags[index] = forge_file_group_allowed(forge_network_layout.paths[index].group_tag) ?
			tag_loaded((long)forge_network_layout.paths[index].group_tag, forge_network_layout.paths[index].path) : NONE;
	}

	/* (the objects) */
	for (index = 0; index < record_count; index++)
	{
		struct forge_file_record const *record = &forge_network_layout.records[index];
		long id = (long)forge_network_u32(ids + index * FORGE_NETWORK_ID_ENTRY);
		long host_object = (long)forge_network_u32(ids + index * FORGE_NETWORK_ID_ENTRY + 4);
		struct forge_placed *old;
		struct forge_placed *entry;
		long tag_index;
		unsigned long group_tag;

		if (forge_network_record_is_marker(record))
		{
			markers_crc = forge_file_crc32(markers_crc, (unsigned char const *)record, (int)sizeof(*record));
			markers_crc = forge_file_crc32(markers_crc, ids + index * FORGE_NETWORK_ID_ENTRY, 4);
			continue;
		}
		if (record->kind == _forge_record_environment)
		{
			environment_crc = forge_file_crc32(environment_crc, (unsigned char const *)record, (int)sizeof(*record));
			continue;
		}
		if (record->path_index >= forge_network_layout.path_count || tags[record->path_index] == NONE || !id ||
			placed_count >= FORGE_MAXIMUM_OBJECTS)
		{
			continue;
		}
		tag_index = tags[record->path_index];
		group_tag = (unsigned long)tag_get_group_tag(tag_index);
		old = forge_network_placed_of_id(id);
		entry = &placed[placed_count++];
		if (old)
			*entry = *old;
		else
			csmemset(entry, 0, sizeof(*entry));
		entry->id = id;
		entry->tag_index = tag_index;
		entry->ai = group_tag == ACTOR_VARIANT_DEFINITION_TAG;
		entry->team = record->team;
		entry->flags = record->flags;
		entry->respawn_seconds = record->respawn_seconds;
		entry->ai_team = (unsigned char)(record->ai_team % NUMBER_OF_FORGE_AI_TEAMS);
		entry->home.position.x = record->position[0];
		entry->home.position.y = record->position[1];
		entry->home.position.z = record->position[2];
		forge_facing_from_angles(record->angles, &entry->home.forward, &entry->home.up);
		entry->has_home = TRUE;
		if (forge_network_group_networked(group_tag))
		{
			/* (the host's object, the same here once the netcode made it) */
			entry->object_index = host_object != NONE && forge_object_alive(host_object) ? host_object : NONE;
			continue;
		}
		if (old && forge_object_alive(old->object_index) && old->tag_index == tag_index)
		{
			struct forge_transform now;

			entry->object_index = old->object_index;
			if (entry->object_index == forge_globals.held_object_index)
				continue;
			forge_transform_get(entry->object_index, &now);
			if (!forge_network_transforms_near(&now, &entry->home))
			{
				object_set_position(entry->object_index, &entry->home.position, &entry->home.forward, &entry->home.up);
				moved++;
			}
			continue;
		}
		if (old && forge_object_alive(old->object_index))
		{
			object_delete(old->object_index);
			deleted++;
		}
		entry->object_index = forge_network_local_object(tag_index, &entry->home);
		if (entry->object_index != NONE)
			made++;
	}
	/* (the client's own copies the host has no more) */
	for (index = 0; index < forge_globals.placed_count && index < FORGE_MAXIMUM_OBJECTS; index++)
	{
		struct forge_placed const *old = &forge_globals.placed[index];
		short kept;

		for (kept = 0; kept < placed_count && placed[kept].id != old->id; kept++)
			;
		if (kept < placed_count || !forge_object_alive(old->object_index) ||
			forge_network_group_networked((unsigned long)tag_get_group_tag(old->tag_index)))
		{
			continue;
		}
		if (old->object_index == forge_globals.held_object_index)
			forge_globals.held_object_index = NONE;
		object_delete(old->object_index);
		deleted++;
	}
	if (object_try_and_get(forge_globals.held_object_index))
	{
		short held;

		for (held = 0; held < placed_count && placed[held].object_index != forge_globals.held_object_index; held++)
			;
		if (held == placed_count)
			forge_globals.held_object_index = NONE;
	}
	csmemcpy(forge_globals.placed, placed, sizeof(placed[0]) * (size_t)placed_count);
	forge_globals.placed_count = placed_count;
	for (index = 0; index < placed_count; index++)
	{
		if (!forge_network_group_networked((unsigned long)tag_get_group_tag(forge_globals.placed[index].tag_index)))
			forge_physics_apply(&forge_globals.placed[index]);
	}
	forge_ai_count();

	/* (the markers, when they changed: the layout's, then Skirmish's) */
	markers_crc = forge_file_crc32(markers_crc, skirmish, skirmish_count * FORGE_NETWORK_SKIRMISH_ENTRY);
	if (markers_crc != forge_network.markers_crc || !forge_network.snapshots_applied)
	{
		long held_marker_id = forge_globals.held_marker_id;
		short spawn = 0;

		forge_network.markers_crc = markers_crc;
		for (index = 0; index < forge_globals.spawn_count; index++)
		{
			if (forge_spawn_is_effect(&forge_globals.spawns[index]))
				forge_effect_release(&forge_globals.spawns[index]);
		}
		forge_spawns_clear();
		forge_spawns_from_layout(&forge_network_layout);
		/* (their ids the host's, in the records' order) */
		for (index = 0; index < record_count && spawn < forge_globals.spawn_count; index++)
		{
			if (!forge_network_record_is_marker(&forge_network_layout.records[index]))
				continue;
			forge_globals.spawns[spawn++].id = (long)forge_network_u32(ids + index * FORGE_NETWORK_ID_ENTRY);
		}
		for (index = 0; index < skirmish_count; index++)
		{
			unsigned char const *entry = skirmish + index * FORGE_NETWORK_SKIRMISH_ENTRY;
			short kind = (short)entry[4];
			struct forge_transform home;
			float angles[3];
			struct forge_spawn *marker;

			if (kind < _forge_spawn_skirmish_point || kind > _forge_spawn_skirmish_blocker)
				continue;
			home.position.x = forge_network_real(entry + 16);
			home.position.y = forge_network_real(entry + 20);
			home.position.z = forge_network_real(entry + 24);
			angles[0] = forge_network_real(entry + 28);
			angles[1] = angles[2] = 0.f;
			if (!(home.position.x > -FORGE_FILE_MAXIMUM_COORDINATE && home.position.x < FORGE_FILE_MAXIMUM_COORDINATE &&
				home.position.y > -FORGE_FILE_MAXIMUM_COORDINATE && home.position.y < FORGE_FILE_MAXIMUM_COORDINATE &&
				home.position.z > -FORGE_FILE_MAXIMUM_COORDINATE && home.position.z < FORGE_FILE_MAXIMUM_COORDINATE &&
				angles[0] >= -4.f && angles[0] <= 4.f))
			{
				continue;
			}
			forge_facing_from_angles(angles, &home.forward, &home.up);
			marker = forge_spawn_add((long)forge_network_u32(entry), kind, (signed char)entry[5], 0,
				(short)forge_network_u16(entry + 6), &home);
			if (!marker)
				continue;
			marker->option = (short)forge_network_u16(entry + 8);
			marker->volume_shape = (unsigned char)MIN(entry[10], NUMBER_OF_FORGE_FILE_VOLUME_SHAPES - 1);
			marker->volume_size[0] = entry[11];
			marker->volume_size[1] = entry[12];
			marker->volume_size[2] = entry[13];
			marker->volume_amount = entry[14];
			marker->volume_target = (unsigned char)MIN(entry[15], NUMBER_OF_FORGE_FILE_VOLUME_TARGETS - 1);
		}
		forge_globals.held_marker_id = forge_spawn_of_id(held_marker_id) ? held_marker_id : 0;
		forge_netgame_changed();
	}
	/* (the sky and fog, when they changed) */
	if (environment_crc != forge_network.environment_crc)
	{
		forge_network.environment_crc = environment_crc;
		forge_environment_clear();
		forge_environment_from_layout(&forge_network_layout);
	}
	/* (the placing asked for, answered: taken in hand) */
	for (index = 0; forge_network.place_request && index < ack_count; index++)
	{
		unsigned long request = forge_network_u32(acks + index * FORGE_NETWORK_ACK_ENTRY);
		long id = (long)forge_network_u32(acks + index * FORGE_NETWORK_ACK_ENTRY + 4);

		if (request != forge_network.place_request)
			continue;
		if (forge_network.place_marker)
		{
			if (forge_spawn_of_id(id))
			{
				forge_network.place_request = 0;
				forge_marker_grab(id, forge_network.place_distance - FORGE_MARKER_PICK_RADIUS);
			}
		}
		else
		{
			struct forge_placed *entry = forge_network_placed_of_id(id);

			/* (a networked object waits for the netcode's copy) */
			if (entry && forge_object_alive(entry->object_index))
			{
				forge_network.place_request = 0;
				if (forge_globals.held_marker_id)
					forge_marker_drop();
				if (object_try_and_get(forge_globals.held_object_index))
					forge_drop();
				forge_grab_local(entry->object_index);
				forge_globals.held_distance = forge_network.place_distance;
				forge_globals.held_spawned = TRUE;
			}
		}
		break;
	}
	if (forge_network.place_request &&
		(long)(system_milliseconds() - forge_network.place_time) > FORGE_NETWORK_PLACE_WAIT)
	{
		forge_network.place_request = 0;
	}
	forge_network.snapshots_applied++;
	if (made || deleted || forge_network.snapshots_applied == 1)
	{
		platform_log("forge network: snapshot %lu applied: %d objects (%d made here, %d moved, %d deleted), %d markers",
			forge_network.ready_revision, placed_count, made, moved, deleted, forge_globals.spawn_count);
	}
}

/* (forge_update, before anything else of it, on a client) the host's newest
snapshot taken; the session begun with the first, ended with the host's
Forge */
static void forge_network_client_update(
	void)
{
	if (game_connection() != _game_connection_network_client)
	{
		if (forge_network.client)
		{
			forge_network.client = FALSE;
			forge_network.applied_revision = 0;
			forge_network.ready_pending = FALSE;
		}
		return;
	}
	if (forge_network.client && forge_globals.game_active &&
		(long)(system_milliseconds() - forge_network.heard_time) > FORGE_NETWORK_CLIENT_EXPIRY)
	{
		platform_log("forge network: the host's Forge is gone (nothing heard for %d s)", FORGE_NETWORK_CLIENT_EXPIRY / 1000);
		forge_network.ready_pending = FALSE;
		forge_network.ready_session = FALSE;
		forge_network.ready_size = 0;
		forge_network.ready_pending = TRUE;
	}
	if (!forge_network.ready_pending)
		return;
	forge_network.ready_pending = FALSE;
	if (!forge_network.ready_session)
	{
		if (forge_network.client)
		{
			if (forge_globals.active)
				forge_end();
			forge_globals.game_active = FALSE;
			forge_globals.game_requested = FALSE;
			forge_network.client = FALSE;
			platform_log("forge network: the host's game is no Forge game now");
		}
		return;
	}
	if (!forge_network.client || !forge_globals.game_active)
	{
		char map_short[FORGE_FILE_MAP_NAME_SIZE];
		char const *scenario_name = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;

		/* (a Forge map's game only: never the menus' map while the host's
		loads. The snapshot is kept for once it has loaded: the host's
		resends of the same revision are not taken again, so a game with no
		edit yet, whose first snapshot came during the load, was never
		joined as a Forge game until the layout changed) */
		if (!scenario_name || forge_map_of_level(scenario_name) == NONE ||
			!forge_map_short_name(scenario_name, map_short, sizeof(map_short)) ||
			forge_network.ready_size < FORGE_NETWORK_BLOB_HEADER + FORGE_FILE_HEADER_SIZE)
		{
			forge_network.ready_pending = TRUE;
			return;
		}
		forge_network.client = TRUE;
		forge_network.markers_crc = 0;
		forge_network.environment_crc = 0;
		forge_network.snapshots_applied = 0;
		csstrncpy(forge_globals.game_map, scenario_name, sizeof(forge_globals.game_map) - 1);
		forge_globals.game_map[sizeof(forge_globals.game_map) - 1] = 0;
		forge_globals.playing = FALSE;
		forge_globals.variant_pending = FALSE;
		forge_globals.game_requested = TRUE;
		forge_globals.game_active = TRUE;
		forge_globals.palette_built = FALSE;
		forge_limits_read();
		platform_log("forge network: joined the host's Forge game of %s", scenario_name);
	}
	forge_network.applied_revision = forge_network.ready_revision;
	forge_network_client_apply(forge_network.ready, forge_network.ready_size);
}

/* ---------- hosting */

static boolean forge_network_host_start(
	short map_index,
	real delay)
{
	if (map_index < 0 || map_index >= forge_map_count() || forge_maps[map_index].campaign)
		return FALSE;
	csstrncpy(forge_network.host_map, forge_maps[map_index].path, sizeof(forge_network.host_map) - 1);
	forge_network.host_map[sizeof(forge_network.host_map) - 1] = 0;
	forge_network.host_stage = 1;
	forge_network.host_seconds = 0.f;
	forge_network.host_start_delay = PIN(delay, 2.f, 600.f);
	forge_network.hosting = TRUE;
	forge_network.revision = 0;
	forge_network.blob_size = 0;
	forge_network.ack_count = 0;
	forge_network.hold_count = 0;
	forge_network.edit_count = 0;
	forge_globals.playing = FALSE;
	forge_globals.variant_pending = FALSE;
	forge_globals.variant_title[0] = 0;
	forge_globals.variant_file[0] = 0;
	platform_log("forge network: hosting a Forge game of %s, starting in %.0f s", forge_network.host_map,
		forge_network.host_start_delay);
	return TRUE;
}

/* (each frame, menus or game: network_test_update) the hosting's steps, as
the pregame's fast setup does them (network_test.c's host) */
static void forge_network_host_steps(
	boolean main_menu_loaded,
	real seconds)
{
	struct network_game_server *server = global_network_game_server_get();
	struct network_game_client *client = global_network_game_client_get();

	switch (forge_network.host_stage)
	{
	case 1:
		/* (from the main menu, settled: a game left first) */
		forge_network.host_seconds += seconds;
		if (!main_menu_loaded || forge_network.host_seconds < 2.f)
		{
			if (!main_menu_loaded && game_connection() == _game_connection_local && forge_network.host_seconds > 1.f &&
				forge_network.host_seconds < 1.5f)
			{
				main_goto_main_menu();
			}
			return;
		}
		/* (the game listed as "Forge": a party member's PARTY says JOIN FORGE;
		hosted on the internet too when internet play is on, as the menus'
		ONLINE GAMES host does, so a party can follow its leader) */
		network_game_server_port_set_settings(L"Forge", 0);
		{
			extern void p2p_set_hosting_allowed(int allowed);
			extern int config_boolean(char const *name);

			p2p_set_hosting_allowed(config_boolean("network.online") ? 1 : 0);
		}
		main_set_multiplayer_map_name(forge_network.host_map);
		player_ui_fast_setup_network_server();
		if (!global_network_game_server_get())
		{
			platform_log("forge network: not hosted: the server could not be made (the port taken?)");
			forge_globals.game_requested = FALSE;
			forge_network.hosting = FALSE;
			forge_network.host_stage = 0;
			return;
		}
		forge_network.host_stage = 2;
		forge_network.host_seconds = 0.f;
		return;
	case 2:
		forge_network.host_seconds += seconds;
		if (forge_network.host_seconds < 1.f || !server)
			return;
		{
			struct game_variant variant;

			/* (the Forge game asked for before the lobby loads its map) */
			csstrncpy(forge_globals.game_map, forge_network.host_map, sizeof(forge_globals.game_map) - 1);
			forge_globals.game_map[sizeof(forge_globals.game_map) - 1] = 0;
			forge_globals.game_requested = TRUE;
			forge_globals.playing = FALSE;
			forge_globals.reload_pending = FALSE;
			network_game_server_change_map_name(server, forge_network.host_map);
			forge_variant_build(&variant);
			player_ui_set_game_variant(&variant);
			network_game_server_change_game_variant(server, &variant);
		}
		forge_network.host_stage = 3;
		return;
	case 3:
		forge_network.host_seconds += seconds;
		if (forge_network.host_seconds < 2.f || !client)
			return;
		if (network_game_client_add_player(client, 0))
			forge_network.host_stage = 4;
		return;
	case 4:
		forge_network.host_seconds += seconds;
		if (forge_network.host_seconds < forge_network.host_start_delay)
			return;
		if (!forge_globals.game_active)
		{
			csstrncpy(forge_globals.game_map, forge_network.host_map, sizeof(forge_globals.game_map) - 1);
			forge_globals.game_map[sizeof(forge_globals.game_map) - 1] = 0;
			forge_globals.game_requested = TRUE;
			forge_globals.playing = FALSE;
		}
		network_game_server_pause_countdown(server, FALSE);
		network_game_client_request_immediate_start();
		platform_log("forge network: the Forge game starts (%d machines)",
			server ? network_game_server_machine_count(server) : 0);
		forge_network.host_stage = 5;
		forge_network.host_seconds = 0.f;
		return;
	case 5:
		/* (a start the lobby held - a machine's Delta handshake under way - is
		asked again, as a player presses it again, until the game is up) */
		if (!main_menu_loaded || !server)
		{
			forge_network.host_stage = 0;
			return;
		}
		forge_network.host_seconds += seconds;
		if (forge_network.host_seconds >= 5.f)
		{
			forge_network.host_seconds = 0.f;
			network_game_server_pause_countdown(server, FALSE);
			network_game_client_request_immediate_start();
			platform_log("forge network: the start asked again");
		}
		return;
	}
}

/* ---------- the hooks */

static struct delta_peer_forge const forge_network_callbacks =
{
	NULL,
	forge_network_state_heard,
	forge_network_edit_heard,
};

void forge_network_frame(
	boolean main_menu_loaded,
	real seconds)
{
	(void)main_menu_loaded;
	if (!forge_enabled())
		return;
	if (!forge_network.registered)
	{
		forge_network.registered = TRUE;
		delta_peer_game_set_forge(&forge_network_callbacks);
	}
	if (forge_network.host_stage)
		forge_network_host_steps(main_menu_loaded, seconds);
	/* (out of a network game: the host's pieces heard forgotten, so a copy
	that left and joins again takes the same revision again; else its
	pieces read as had and the game rejoined was never a Forge game) */
	if (game_connection() != _game_connection_network_client && forge_network.incoming_total)
	{
		forge_network.incoming_revision = 0;
		forge_network.incoming_total = 0;
		forge_network.incoming_pieces = 0;
		csmemset(forge_network.incoming_have, 0, sizeof(forge_network.incoming_have));
		forge_network.ready_pending = FALSE;
		forge_network.applied_revision = 0;
	}
	/* (the hosting over once its game is gone: back in the menus, a local game) */
	if (forge_network.hosting && !forge_network.host_stage && game_connection() != _game_connection_network_server &&
		!global_network_game_server_get())
	{
		forge_network.hosting = FALSE;
		platform_log("forge network: no longer hosting");
	}
	if (forge_network.hosting && !forge_network.host_stage && !forge_globals.game_active)
	{
		static unsigned long said;

		if ((long)(system_milliseconds() - said) > 10000)
		{
			said = system_milliseconds();
			platform_log("forge network: (waiting) menu %d requested %d connection %d scenario %s map %s", main_menu_loaded,
				forge_globals.game_requested, game_connection(), global_scenario_index != NONE ?
				tag_get_name(global_scenario_index) : "none", forge_globals.game_map);
		}
	}
	/* (the host's game begun on the map its lobby loaded already: no load of
	its own then, so the session is begun here, as a map's load does) */
	if (forge_network.hosting && !forge_network.host_stage && !main_menu_loaded && forge_globals.game_requested &&
		!forge_globals.game_active && game_connection() == _game_connection_network_server &&
		global_scenario_index != NONE && !_stricmp(tag_get_name(global_scenario_index), forge_globals.game_map))
	{
		platform_log("forge network: the host's game is on its map: the Forge session begins");
		forge_map_loaded(tag_get_name(global_scenario_index));
	}
	forge_network_host_frame();
}

static void forge_network_log(
	void)
{
	platform_log("forge network: %s; revision %lu (%ld bytes), %d clients; edits %ld done, %ld refused; %d held by "
		"clients; client: applied %lu, %ld snapshots", forge_network_is_host() ? "hosting" : forge_network_is_client() ?
		"a client" : "off", forge_network.revision ? forge_network.revision : forge_network.applied_revision,
		forge_network.blob_size, delta_peer_game_forge_clients(), forge_network.edits_done, forge_network.edits_refused,
		forge_network.hold_count, forge_network.applied_revision, forge_network.snapshots_applied);
}

/* (guide.c) this copy hosts a network Forge game, its lobby before the
start too: the party's go, told as the lobby comes up, says "Forge" */
boolean forge_network_hosting(
	void)
{
	return forge_network_is_host();
}

/* (forge.c's "forge leave") this copy, a network Forge game's client,
leaves it as the pause menu's QUIT does (its first local player quits) */
static boolean forge_network_leave(
	void)
{
	if (!forge_network_is_client() || !global_network_game_client_get())
	{
		platform_log("forge network: leave: not a network Forge game's client");
		return FALSE;
	}
	platform_log("forge network: leaving the host's Forge game");
	network_game_client_local_player_quit(0);
	return TRUE;
}

#else /* HALO_GAME_BROWSER */

boolean forge_network_hosting(void) { return FALSE; }
static boolean forge_network_leave(void) { return FALSE; }

/* (a build without Delta Peer: Forge is local only) */
static boolean forge_network_connection_allowed(void) { return game_connection() == _game_connection_local; }
static boolean forge_network_is_client(void) { return FALSE; }
static boolean forge_network_is_host(void) { return FALSE; }
static void forge_network_capture_id(struct forge_file_layout const *layout, long id, long object_index)
{
	(void)layout; (void)id; (void)object_index;
}
static void forge_network_host_update(void) {}
static void forge_network_client_update(void) {}
static void forge_network_client_moves(void) {}
static boolean forge_network_ask(unsigned char op, long id, unsigned long argument, short row, short step,
	struct forge_transform const *transform, unsigned long *request)
{
	(void)op; (void)id; (void)argument; (void)row; (void)step; (void)transform; (void)request;
	return FALSE;
}
static void forge_network_ask_place(long tag_index, struct forge_transform const *transform, boolean marker)
{
	(void)tag_index; (void)transform; (void)marker;
}
static boolean forge_network_host_start(short map_index, real delay) { (void)map_index; (void)delay; return FALSE; }
static void forge_network_log(void) {}
void forge_network_frame(boolean main_menu_loaded, real seconds) { (void)main_menu_loaded; (void)seconds; }

#endif /* HALO_GAME_BROWSER */
