/*
H3_GIANT_RIG.INC

port (vehphys3, clean-room builder, 2026-12-15): a Halo 3 giant - the Scarab - posed on its own nodes from the disc's own
animations. Written from work/spec/h3/campaign-giants.md section 6 (GI-17..GI-22) and the disc's tags alone (the giant's
render model nodes, its animation graph through h3_animation.h's source and h2_animation.h's decoder).

What it does:
- giant_rig_read: the giant's render model nodes (names, parents, places at rest) and every animation of its graph,
  decoded once a level into poses of the MODEL's nodes (GI-18: idle, the move and turn cycles, buckle, buckle_death,
  buckle_wobble, the aim and fire overlays).
- giant_rig_step (each update, giants_update): the walk controller of GI-19 - the cycle played at the speed scale
  (0.5..1.0 frames an update, ramped 0.0044 an update), the root moved by the cycle's measured travel (0.0634 wu a frame
  walking; turning 0.76 deg a frame with 0.010 / 0.034 wu), cycles chained at their ends; the origin follows the ground
  at most 0.08 wu an update.
- giant_rig_pose: the pose of the update - the base cycle (or idle), the buckle pose scrubbed by the buckle amount
  (GI-20: frame = amount x 6.94) with the hull lowered, the wobble overlay (GI-21), the head turret's aim, then each leg
  solved as a two-bone chain (thigh -> shin -> toe hinge) so its toe stays on its ground point (GI-22; walking: on the
  ground under it, within the disc's 6 wu reach, at 0.15 an update).
- h3_giant_node_matrices (h2_cinematics.c's node matrices hook): the object's node matrices from that pose.

Switches: HALO_H3_GIANT_NODES=0: one rigid piece, as before (h3_level.c makes no nodes, nothing here acts).
HALO_H3_GIANT_IK=0: no leg solve (the animations' own legs). HALO_H3_GIANT_AIM=0: the head turret not aimed.
HALO_H3_GIANT_RIG_LOG=1: the rig and each animation logged at the read; 2: a line a second for each posed giant.
Marked INFERRED below: what the spec does not give.
*/

#include "h3_animation.h"
#include "h2_animation.h"

enum
{
	GR_NODES_MOST = 44,
	GR_ANIMATIONS_MOST = 32,
	GR_LEGS = 4,
};

/* (the cycles and poses the controller uses, by GI-18's names) */
enum
{
	GR_IDLE, GR_MOVE_FRONT, GR_MOVE_BACK, GR_MOVE_LEFT, GR_MOVE_RIGHT, GR_TURN_LEFT, GR_TURN_RIGHT, GR_MARCH,
	GR_BUCKLE, GR_BUCKLE_FRONT, GR_BUCKLE_DEATH, GR_WOBBLE, GR_AIM_STILL, GR_AIM_MOVE, GR_FIRE_STILL, GR_FIRE_MOVE, GR_HEAD_FIRING,
	GR_USES,
};

static char const *const giant_rig_use_names[GR_USES] =
{
	"idle", "move_front", "move_back", "move_left", "move_right", "turn_left_45", "turn_right_45", "stationary_march",
	"buckle", "buckle_front", "buckle_death", "buckle_wobble", "aim_still_up", "aim_move_up", "fire_still", "fire_move", "head_firing",
};

struct giant_rig_animation
{
	char name[64];
	short frames;
	struct h2_animation_pose *poses;        /* frames x the rig's node_count, the model's nodes' order */
	unsigned char sets[GR_NODES_MOST];      /* (which of a node's rotation 1 / translation 2 / scale 4 the animation holds) */
};

struct giant_rig
{
	boolean made;
	short node_count;
	char names[GR_NODES_MOST][32];
	short parents[GR_NODES_MOST];
	struct h2_animation_pose rest[GR_NODES_MOST];
	struct giant_rig_animation animations[GR_ANIMATIONS_MOST];
	short animation_count;
	short uses[GR_USES];                    /* (an animation's index, NONE none) */
	short hull, head;
	/* (a leg: its thigh hinge, thigh, shin, toe hinge, toe; lf rf lb rb) */
	short legs[GR_LEGS][5];
};

static struct giant_rig giant_rigs[H3SV_MAXIMUM_GIANTS];

/* a posed giant: its nodes' frames in the object's frame (the place, the turn i j k w), by its object */
struct giant_posed
{
	long object;
	long tick;
	short node_count;
	float frames[GR_NODES_MOST][7];
};
static struct giant_posed giants_posed[H3SV_MAXIMUM_GIANTS];
boolean h3_giant_pose_wanted;

static int giant_rig_log_level(void)
{
	static int level = -1;

	if (level < 0)
		level = getenv("HALO_H3_GIANT_RIG_LOG") ? atoi(getenv("HALO_H3_GIANT_RIG_LOG")) : 0;
	return level;
}

static boolean giant_rig_setting(char const *name)
{
	char const *value = getenv(name);

	return !(value && !atoi(value));
}

/* ---------- quaternions (x y z w), Halo 3's own convention: v' = q v q^-1 (h3sv_quaternion_rotate) */

static void gr_normalize(float *q)
{
	float n = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);

	if (n > 1e-6f)
		q[0] /= n, q[1] /= n, q[2] /= n, q[3] /= n;
	else
		q[0] = q[1] = q[2] = 0.0f, q[3] = 1.0f;
}

static void gr_conjugate(float const *q, float *out)
{
	out[0] = -q[0], out[1] = -q[1], out[2] = -q[2], out[3] = q[3];
}

/* a toward b by t (the shorter way), unit */
static void gr_nlerp(float const *a, float const *b, float t, float *out)
{
	float sign = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0.0f ? -1.0f : 1.0f;
	int k;

	for (k = 0; k < 4; k++)
		out[k] = a[k] + (sign * b[k] - a[k]) * t;
	gr_normalize(out);
}

/* the shortest turn taking unit a to unit b */
static void gr_between(float const *a, float const *b, float *q)
{
	float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];

	if (d < -0.9999f)
	{
		/* (opposite: half a turn about any axis across a) */
		float axis[3] = { 0.0f, -a[2], a[1] };

		if (fabsf(a[0]) > 0.9f)
			axis[0] = -a[2], axis[1] = 0.0f, axis[2] = a[0];
		q[0] = axis[0], q[1] = axis[1], q[2] = axis[2], q[3] = 0.0f;
	}
	else
	{
		q[0] = a[1] * b[2] - a[2] * b[1];
		q[1] = a[2] * b[0] - a[0] * b[2];
		q[2] = a[0] * b[1] - a[1] * b[0];
		q[3] = 1.0f + d;
	}
	gr_normalize(q);
}

static float gr_length(float const *v)
{
	return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

/* ---------- the read */

static boolean gr_name_ends(char const *name, char const *suffix)
{
	char const *colon = strrchr(name, ':');

	return !strcmp(colon ? colon + 1 : name, suffix);
}

static short gr_node_named(struct giant_rig const *r, char const *name)
{
	short n;

	for (n = 0; n < r->node_count; n++)
		if (!_stricmp(r->names[n], name))
			return n;
	return NONE;
}

static void giant_rig_free(struct giant_rig *r)
{
	short i;

	for (i = 0; i < r->animation_count; i++)
		free(r->animations[i].poses);
	memset(r, 0, sizeof(*r));
}

/* an animation's pose of the model's nodes at a frame (between two frames; held at its ends, or wrapped when loop) */
static void giant_rig_sample(struct giant_rig const *r, short animation, float frame, boolean loop, struct h2_animation_pose *out)
{
	struct giant_rig_animation const *a;
	long f0, f1;
	float t;
	short n;

	if (animation < 0 || animation >= r->animation_count || r->animations[animation].frames < 1)
	{
		memcpy(out, r->rest, (size_t)r->node_count * sizeof(*out));
		return;
	}
	a = &r->animations[animation];
	if (loop)
	{
		frame = fmodf(frame, (float)a->frames);
		if (frame < 0.0f)
			frame += (float)a->frames;
	}
	else if (frame < 0.0f)
		frame = 0.0f;
	else if (frame > (float)(a->frames - 1))
		frame = (float)(a->frames - 1);
	f0 = (long)floorf(frame);
	t = frame - (float)f0;
	f1 = f0 + 1;
	if (f0 >= a->frames)
		f0 = a->frames - 1;
	if (f1 >= a->frames)
		f1 = loop ? 0 : a->frames - 1;
	for (n = 0; n < r->node_count; n++)
	{
		struct h2_animation_pose const *p0 = &a->poses[f0 * r->node_count + n], *p1 = &a->poses[f1 * r->node_count + n];
		int k;

		gr_nlerp(p0->rotation, p1->rotation, t, out[n].rotation);
		for (k = 0; k < 3; k++)
			out[n].translation[k] = p0->translation[k] + (p1->translation[k] - p0->translation[k]) * t;
		out[n].scale = 1.0f;
	}
}

/* local poses -> the nodes' frames in the model (parents before children: Halo 3's node order) */
static void giant_rig_forward(struct giant_rig const *r, struct h2_animation_pose const *local, float frames[][7])
{
	short n;

	for (n = 0; n < r->node_count; n++)
	{
		short parent = r->parents[n];

		if (parent >= 0 && parent < n)
		{
			float moved[3];

			h3sv_quaternion_rotate(frames[parent] + 3, local[n].translation, moved);
			frames[n][0] = frames[parent][0] + moved[0], frames[n][1] = frames[parent][1] + moved[1], frames[n][2] = frames[parent][2] + moved[2];
			h3sv_quaternion_multiply(frames[parent] + 3, local[n].rotation, frames[n] + 3);
			gr_normalize(frames[n] + 3);
		}
		else
		{
			memcpy(frames[n], local[n].translation, 12);
			memcpy(frames[n] + 3, local[n].rotation, 16);
		}
	}
}

/* (giant_core_read) a giant kind's rig read: its render model's nodes and its graph's animations */
static void giant_rig_read(struct h3_cache *cache, long g, long render_model, long jmad)
{
	struct giant_rig *r = &giant_rigs[g];
	struct h3_cache_tag t;
	struct h2_graph_source source;
	struct h3_animation_source *opened = NULL;
	long node_count = 0, graph_node_count = 0, animation_count = 0, i, n;
	unsigned long nodes = 0, graph_nodes = 0, animations = 0, group_tag, address;
	struct h2_animation_pose *poses = NULL;
	short *model_of = NULL;
	unsigned char *sets = NULL;
	char why[160];
	static char const *const leg_names[GR_LEGS] = { "lf", "rf", "lb", "rb" };
	static char const *const part_names[5] = { "thigh_hinge", "thigh", "shin", "toe_hinge", "toe" };

	giant_rig_free(r);
	why[0] = 0;
	if ((getenv("HALO_H3_GIANT_NODES") && !atoi(getenv("HALO_H3_GIANT_NODES"))) || render_model == NONE || jmad == NONE ||
		!h3_cache_tag_get(cache, render_model, &t) || !h3_cache_block(cache, t.address + 0x30, 0x60, &node_count, &nodes) ||
		node_count < 2 || node_count > GR_NODES_MOST)
	{
		platform_log("h3 campaign: giants: %s: no rig (model %ld, graph %ld, %ld nodes): one rigid piece", h3sv.giants[g].name, render_model, jmad,
			node_count);
		return;
	}
	r->node_count = (short)node_count;
	for (n = 0; n < node_count; n++)
	{
		unsigned long node = nodes + 0x60 * (unsigned long)n;
		char const *name = h3_cache_string(cache, h3_cache_read32(cache, node));
		int c;

		snprintf(r->names[n], sizeof(r->names[n]), "%s", name ? name : "");
		r->parents[n] = (short)h3_cache_read16(cache, node + 4);
		if (r->parents[n] < -1 || r->parents[n] >= n)
			r->parents[n] = -1;
		for (c = 0; c < 3; c++)
			r->rest[n].translation[c] = h3_cache_readf(cache, node + 0xC + 4 * (unsigned long)c);
		for (c = 0; c < 4; c++)
			r->rest[n].rotation[c] = h3_cache_readf(cache, node + 0x18 + 4 * (unsigned long)c);
		r->rest[n].scale = 1.0f;
	}
	r->hull = 0;
	r->head = gr_node_named(r, "head");
	for (i = 0; i < GR_LEGS; i++)
	{
		int k;

		for (k = 0; k < 5; k++)
		{
			char name[32];

			snprintf(name, sizeof(name), "%s_%s", leg_names[i], part_names[k]);
			r->legs[i][k] = gr_node_named(r, name);
		}
	}
	for (i = 0; i < GR_USES; i++)
		r->uses[i] = NONE;
	if (!(opened = h3_animation_source_open(cache, jmad, &source, why, sizeof(why))))
	{
		platform_log("h3 campaign: giants: %s: its graph cannot be opened (%s): its nodes stay at rest", h3sv.giants[g].name, why);
		r->made = TRUE;
		return;
	}
	if (!source.tag_get(source.context, jmad, &group_tag, &address) ||
		!source.block(source.context, address + source.layout->nodes, source.layout->node_size, &graph_node_count, &graph_nodes) ||
		!source.block(source.context, address + source.layout->animations, source.layout->animation_size, &animation_count, &animations) ||
		graph_node_count < 1 || graph_node_count > 255 || animation_count < 1)
	{
		platform_log("h3 campaign: giants: %s: its graph has no nodes or animations: its nodes stay at rest", h3sv.giants[g].name);
		goto done;
	}
	model_of = calloc((size_t)graph_node_count, sizeof(short));
	sets = calloc((size_t)graph_node_count + 1, 1);
	if (!model_of || !sets)
		goto done;
	for (i = 0; i < graph_node_count; i++)
	{
		unsigned char const *e = source.at(source.context, graph_nodes + source.layout->node_size * (unsigned long)i, source.layout->node_size);
		char text[64] = "";
		unsigned long id = 0;

		model_of[i] = NONE;
		if (!e)
			continue;
		memcpy(&id, e, 4);
		source.string(source.context, id, text, sizeof(text));
		model_of[i] = gr_node_named(r, text);
	}
	for (i = 0; i < animation_count && r->animation_count < GR_ANIMATIONS_MOST; i++)
	{
		unsigned long entry = animations + source.layout->animation_size * (unsigned long)i;
		unsigned char const *e = source.at(source.context, entry, source.layout->animation_size);
		struct giant_rig_animation *a = &r->animations[r->animation_count];
		struct h2_animation_data d;
		char text[64] = "";
		unsigned long id = 0;
		short frames = 0;
		long f;
		int u;

		if (!e)
			continue;
		memcpy(&id, e, 4);
		memcpy(&frames, e + source.layout->a_frames, 2);
		source.string(source.context, id, text, sizeof(text));
		if (frames < 1 || frames > 1000 || !text[0])
			continue;
		free(poses);
		if (!(poses = calloc((size_t)frames * (size_t)graph_node_count, sizeof(*poses))))
			break;
		for (n = 0; n < graph_node_count; n++)
		{
			struct h2_animation_pose at_rest = { { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 1.0f };

			if (model_of[n] != NONE)
				at_rest = r->rest[model_of[n]];
			for (f = 0; f < frames; f++)
				poses[f * graph_node_count + n] = at_rest;
		}
		memset(sets, 0, (size_t)graph_node_count + 1);
		if (!source.animation_data(source.context, entry, &d) || !d.bytes ||
			!h2_animation_blocks_decode(poses, sets, (short)graph_node_count, frames, d.bytes, d.static_size, d.animated_size, d.static_flags,
				d.animated_flags))
		{
			platform_log("h3 campaign: giants: %s: animation %s (%d frames) not decoded", h3sv.giants[g].name, text, (int)frames);
			continue;
		}
		if (!(a->poses = calloc((size_t)frames * (size_t)node_count, sizeof(*a->poses))))
			break;
		for (f = 0; f < frames; f++)
		{
			for (n = 0; n < node_count; n++)
				a->poses[f * node_count + n] = r->rest[n];
			for (n = 0; n < graph_node_count; n++)
				if (model_of[n] != NONE)
				{
					a->poses[f * node_count + model_of[n]] = poses[f * graph_node_count + n];
					gr_normalize(a->poses[f * node_count + model_of[n]].rotation);
				}
		}
		for (n = 0; n < graph_node_count; n++)
			if (model_of[n] != NONE)
				a->sets[model_of[n]] = sets[n];
		snprintf(a->name, sizeof(a->name), "%s", text);
		a->frames = frames;
		for (u = 0; u < GR_USES; u++)
			if (r->uses[u] == NONE && gr_name_ends(text, giant_rig_use_names[u]))
				r->uses[u] = r->animation_count;
		if (giant_rig_log_level())
		{
			char moved[600];
			int m = 0;

			moved[0] = 0;
			for (n = 0; n < node_count && m < 560; n++)
				if (a->sets[n])
					m += snprintf(moved + m, sizeof(moved) - (size_t)m, " %s/%s%s%s", r->names[n], (a->sets[n] & 1) ? "r" : "", (a->sets[n] & 2) ? "t" : "",
						(a->sets[n] & 4) ? "s" : "");
			platform_log("h3 campaign: giants: rig: animation %d %s, %d frames, moves%s", (int)r->animation_count, text, (int)frames, moved);
			/* (the hull's and the head's poses and the toes' places in the model along it) */
			for (f = 0; f < frames; f += (frames > 12 ? frames / 12 : 1))
			{
				float frames_model[GR_NODES_MOST][7];
				struct h2_animation_pose const *h = &a->poses[f * node_count + r->hull];
				char toes[200];
				int tm = 0, leg;

				giant_rig_forward(r, &a->poses[f * node_count], frames_model);
				toes[0] = 0;
				for (leg = 0; leg < GR_LEGS; leg++)
					if (r->legs[leg][4] != NONE)
						tm += snprintf(toes + tm, sizeof(toes) - (size_t)tm, " %s %.2f %.2f %.2f", leg_names[leg], frames_model[r->legs[leg][4]][0],
							frames_model[r->legs[leg][4]][1], frames_model[r->legs[leg][4]][2]);
				platform_log("h3 campaign: giants: rig:   f%ld hull t %.3f %.3f %.3f q %.4f %.4f %.4f %.4f | head q %.4f %.4f %.4f %.4f | toes%s", f,
					h->translation[0], h->translation[1], h->translation[2], h->rotation[0], h->rotation[1], h->rotation[2], h->rotation[3],
					r->head != NONE ? a->poses[f * node_count + r->head].rotation[0] : 0.0f, r->head != NONE ? a->poses[f * node_count + r->head].rotation[1] : 0.0f,
					r->head != NONE ? a->poses[f * node_count + r->head].rotation[2] : 0.0f, r->head != NONE ? a->poses[f * node_count + r->head].rotation[3] : 0.0f,
					toes);
			}
		}
		r->animation_count++;
	}
	{
		char list[512];
		int used = 0, u;

		list[0] = 0;
		for (u = 0; u < GR_USES && used < 480; u++)
			used += snprintf(list + used, sizeof(list) - (size_t)used, "%s%s %d", u ? ", " : "", giant_rig_use_names[u],
				r->uses[u] != NONE ? (int)r->animations[r->uses[u]].frames : 0);
		platform_log("h3 campaign: giants: %s: rig of %d nodes (hull %s, head %d, legs lf %d rf %d lb %d rb %d), %d of %ld animations decoded (frames: %s)",
			h3sv.giants[g].name, (int)r->node_count, r->names[0], (int)r->head, (int)r->legs[0][4], (int)r->legs[1][4], (int)r->legs[2][4],
			(int)r->legs[3][4], (int)r->animation_count, animation_count, list);
	}
	if (giant_rig_log_level())
	{
		float frames_model[GR_NODES_MOST][7];

		giant_rig_forward(r, r->rest, frames_model);
		for (n = 0; n < node_count; n++)
			platform_log("h3 campaign: giants: rig: node %ld %s parent %d rest t %.3f %.3f %.3f q %.4f %.4f %.4f %.4f | model %.2f %.2f %.2f", n, r->names[n],
				(int)r->parents[n], r->rest[n].translation[0], r->rest[n].translation[1], r->rest[n].translation[2], r->rest[n].rotation[0],
				r->rest[n].rotation[1], r->rest[n].rotation[2], r->rest[n].rotation[3], frames_model[n][0], frames_model[n][1], frames_model[n][2]);
	}
done:
	r->made = TRUE;
	free(poses);
	free(model_of);
	free(sets);
	h3_animation_source_close(opened);
}

/* ---------- the walk (GI-19) and the pose (GI-20..GI-22) */

/* (GI-19, measured) */
#define GR_RATE_MINIMUM 0.5f
#define GR_RATE_MAXIMUM 1.0f
#define GR_RATE_RAMP 0.0044f
#define GR_WALK_TRAVEL 0.0634f
#define GR_TURN_RADIANS (0.76f * 3.14159265f / 180.0f)
#define GR_TURN_TRAVEL_LEFT 0.010f
#define GR_TURN_TRAVEL_RIGHT 0.034f
#define GR_GROUND_RATE 0.08f
/* (GI-19, disc: a leg's reach up or down from the ground under the giant, its elevation change rate) */
#define GR_FOOT_REACH 6.0f
#define GR_FOOT_RATE 0.15f
/* (GI-20: the buckle pose's frame at the full amount, the hull's drop and its nose-down tilt there) */
#define GR_BUCKLE_FRAME 6.94f

static long giant_kind(struct h3sv_vehicle const *v);

/* a giant's rig, NULL none (one rigid piece) */
static struct giant_rig const *giant_rig_of(struct h3sv_vehicle const *v)
{
	long g;

	if (!v->live || v->palette < H3SV_GIANT_FIRST || (g = giant_kind(v)) == NONE || !giant_rigs[g].made || giant_rigs[g].node_count < 2)
		return NULL;
	return &giant_rigs[g];
}

/* the ground's height under a point, looking reach up and down from z: FALSE none */
static boolean gr_ground(float x, float y, float z, float reach, float *ground)
{
	real_point3d from;
	real_vector3d down = { 0.0f, 0.0f, 0.0f };
	struct collision_result hit;

	from.x = x, from.y = y, from.z = z + reach;
	down.k = -2.0f * reach;
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &from, &down, NONE, &hit))
		return FALSE;
	*ground = from.z + down.k * hit.t;
	return TRUE;
}

static float gr_wrap(float a)
{
	while (a > 3.14159265f)
		a -= 6.2831853f;
	while (a < -3.14159265f)
		a += 6.2831853f;
	return a;
}

/* the next cycle at a cycle's end (or from standing): a turn on the spot while the way is more than half a turn cycle
(22.85 deg) off its facing, else the walk; standing when it has nowhere to go */
static void giant_rig_next_cycle(struct h3sv_vehicle *v, boolean walking)
{
	struct h3sv_giant_state *s = &v->gs;
	float dx = v->target[0] - v->position[0], dy = v->target[1] - v->position[1], distance = sqrtf(dx * dx + dy * dy), error;
	short was = s->cycle;

	s->cycle_frame = 0.0f;
	if (!walking || distance <= 0.5f)
	{
		s->cycle = GR_IDLE;
		s->rate = GR_RATE_MINIMUM;
		return;
	}
	error = gr_wrap(atan2f(dy, dx) - v->facing);
	if (fabsf(error) > 0.5f * 60.0f * GR_TURN_RADIANS)
	{
		s->cycle = error > 0.0f ? GR_TURN_LEFT : GR_TURN_RIGHT;
		/* (GI-13's ride: ~50 deg in 150 updates - the turn cycle at the minimum scale; "it starts each move at 0.5 after a
		stop or turn") */
		s->rate = GR_RATE_MINIMUM;
	}
	else
	{
		s->cycle = GR_MOVE_FRONT;
		if (was != GR_MOVE_FRONT)
			s->rate = GR_RATE_MINIMUM;
	}
}

/* (the vehicles' update) a giant's walk this update: its cycle advanced at its speed scale, its root moved by the cycle's
travel and turn, its origin kept on the ground */
static void giant_rig_step(struct h3sv_vehicle *v, struct giant_rig const *r)
{
	struct h3sv_giant_state *s = &v->gs;
	boolean walking = v->flying && (s->buckle_phase == 0 || s->buckle_phase == 5) && !s->destroyed;
	float dx = v->target[0] - v->position[0], dy = v->target[1] - v->position[1], distance = sqrtf(dx * dx + dy * dy), ground;
	short frames;

	if (s->rate < GR_RATE_MINIMUM)
		s->rate = GR_RATE_MINIMUM;
	/* (kneeling, down, rising, dying: no cycle - the pose is the buckle's) */
	if (s->buckle_phase >= 1 && s->buckle_phase <= 4)
	{
		s->cycle = GR_IDLE;
		return;
	}
	if (s->cycle == GR_IDLE)
	{
		s->idle_frame += 1.0f;
		/* (a kneel waiting for the cycle's end: it stands, so now) */
		if (s->buckle_phase == 5)
			s->buckle_since = h3s.clock;
		else if (walking && distance > 0.5f)
			giant_rig_next_cycle(v, TRUE);
		else if (walking && v->vignette)
			v->flying = v->vignette = FALSE;
		return;
	}
	frames = s->cycle >= 0 && s->cycle < GR_USES && r->uses[s->cycle] != NONE ? r->animations[r->uses[s->cycle]].frames : 60;
	if (s->cycle == GR_MOVE_FRONT)
	{
		float step = GR_WALK_TRAVEL * s->rate, slow;

		if (walking && distance > 0.001f)
		{
			if (step > distance)
				step = distance;
			v->position[0] += dx / distance * step;
			v->position[1] += dy / distance * step;
		}
		/* (the scale up to 1.0 and back down to 0.5 by where it stops: the way it covers while the scale comes down) */
		slow = (s->rate - GR_RATE_MINIMUM) / GR_RATE_RAMP * 0.5f * (s->rate + GR_RATE_MINIMUM) * GR_WALK_TRAVEL;
		s->rate += walking && distance > slow + 1.0f && s->buckle_phase == 0 ? GR_RATE_RAMP : -GR_RATE_RAMP;
	}
	else if (s->cycle == GR_TURN_LEFT || s->cycle == GR_TURN_RIGHT)
	{
		float travel = (s->cycle == GR_TURN_LEFT ? GR_TURN_TRAVEL_LEFT : GR_TURN_TRAVEL_RIGHT) * s->rate;

		v->facing = gr_wrap(v->facing + (s->cycle == GR_TURN_LEFT ? 1.0f : -1.0f) * GR_TURN_RADIANS * s->rate);
		v->position[0] += cosf(v->facing) * travel;
		v->position[1] += sinf(v->facing) * travel;
	}
	if (s->rate < GR_RATE_MINIMUM)
		s->rate = GR_RATE_MINIMUM;
	if (s->rate > GR_RATE_MAXIMUM)
		s->rate = GR_RATE_MAXIMUM;
	/* (GI-19: the origin follows the ground, at most 0.08 wu an update) */
	if (gr_ground(v->position[0], v->position[1], v->position[2], 8.0f, &ground))
	{
		float move = ground - v->position[2];

		v->position[2] += move > GR_GROUND_RATE ? GR_GROUND_RATE : move < -GR_GROUND_RATE ? -GR_GROUND_RATE : move;
	}
	s->cycle_frame += s->rate;
	if (s->cycle_frame >= (float)frames)
	{
		/* (GI-20: a broken leg's kneel starts at the cycle's end) */
		if (s->buckle_phase == 5)
		{
			s->buckle_since = h3s.clock;
			giant_rig_next_cycle(v, FALSE);
		}
		else
		{
			if (walking && v->vignette && (distance <= 0.5f || h3s.clock - v->fly_since > 150 * 30))
				v->flying = v->vignette = FALSE, walking = FALSE;
			giant_rig_next_cycle(v, walking);
		}
	}
}

/* a leg solved as a two-bone chain (GI-22): its thigh and shin turned so its toe node comes to toe_target (the object's
frame), the foot (toe hinge, toe) keeping its own turn; every node under the thigh goes with its bone */
static void gr_leg_solve(struct giant_rig const *r, int leg, float frames[][7], float const *toe_target)
{
	short hip = r->legs[leg][1], knee = r->legs[leg][2], ankle = r->legs[leg][3], toe = r->legs[leg][4], n;
	float A[3], B[3], C[3], T[3], d[3], ab[3], cb[3], pole[3], Bn[3], Cn[3], q1[4], q2[4], q21[4], C1[3], u[3], w[3];
	float la, lb, distance, along, high, dot;
	int k;

	if (hip == NONE || knee == NONE || ankle == NONE || toe == NONE)
		return;
	for (k = 0; k < 3; k++)
	{
		A[k] = frames[hip][k], B[k] = frames[knee][k], C[k] = frames[ankle][k];
		T[k] = C[k] + toe_target[k] - frames[toe][k];
		ab[k] = B[k] - A[k], cb[k] = C[k] - B[k], d[k] = T[k] - A[k];
	}
	la = gr_length(ab), lb = gr_length(cb), distance = gr_length(d);
	if (la < 0.01f || lb < 0.01f || distance < 0.01f)
		return;
	for (k = 0; k < 3; k++)
		d[k] /= distance;
	if (distance > la + lb - 0.01f)
		distance = la + lb - 0.01f;
	if (distance < fabsf(la - lb) + 0.01f)
		distance = fabsf(la - lb) + 0.01f;
	/* (the knee's side: where it bends in the animation's pose, across the new hip-to-ankle line) */
	{
		float ac[3], acl;

		for (k = 0; k < 3; k++)
			ac[k] = C[k] - A[k];
		acl = gr_length(ac);
		dot = acl > 0.001f ? (ab[0] * ac[0] + ab[1] * ac[1] + ab[2] * ac[2]) / (acl * acl) : 0.0f;
		for (k = 0; k < 3; k++)
			pole[k] = ab[k] - ac[k] * dot;
		dot = pole[0] * d[0] + pole[1] * d[1] + pole[2] * d[2];
		for (k = 0; k < 3; k++)
			pole[k] -= d[k] * dot;
		if (gr_length(pole) < 0.001f)
		{
			pole[0] = 0.0f, pole[1] = 0.0f, pole[2] = 1.0f;
			dot = d[2];
			for (k = 0; k < 3; k++)
				pole[k] -= d[k] * dot;
		}
		acl = gr_length(pole);
		for (k = 0; k < 3; k++)
			pole[k] /= acl > 0.0001f ? acl : 1.0f;
	}
	along = (la * la - lb * lb + distance * distance) / (2.0f * distance);
	high = la * la - along * along;
	high = high > 0.0f ? sqrtf(high) : 0.0f;
	for (k = 0; k < 3; k++)
	{
		Bn[k] = A[k] + d[k] * along + pole[k] * high;
		Cn[k] = A[k] + d[k] * distance;
	}
	/* (the thigh: its bone onto the new knee) */
	for (k = 0; k < 3; k++)
		u[k] = ab[k] / la, w[k] = (Bn[k] - A[k]) / la;
	gr_between(u, w, q1);
	/* (the shin: its bone, as the thigh's turn left it, onto the new ankle) */
	h3sv_quaternion_rotate(q1, cb, C1);
	for (k = 0; k < 3; k++)
		u[k] = C1[k] / lb, w[k] = (Cn[k] - Bn[k]) / lb;
	gr_between(u, w, q2);
	h3sv_quaternion_multiply(q2, q1, q21);
	for (n = hip; n < r->node_count; n++)
	{
		short up = n;
		int under = 0;      /* (1 the thigh's, 2 the shin's, 3 the foot's) */
		float p[3], moved[3], turned[4];

		while (up != NONE && up >= hip)
		{
			if (up == ankle)
				under = 3;
			else if (up == knee && under < 2)
				under = 2;
			else if (up == hip && under < 1)
				under = 1;
			if (up == hip)
				break;
			up = r->parents[up];
		}
		if (up != hip || !under)
			continue;
		if (under == 3)
		{
			for (k = 0; k < 3; k++)
				frames[n][k] += Cn[k] - C[k];
			continue;
		}
		for (k = 0; k < 3; k++)
			p[k] = frames[n][k] - A[k];
		h3sv_quaternion_rotate(q1, p, moved);
		if (under == 2)
		{
			for (k = 0; k < 3; k++)
				p[k] = A[k] + moved[k] - (A[k] + (Bn[k] - A[k]));
			/* (about the new knee: the thigh's turn put the old knee there) */
			h3sv_quaternion_rotate(q2, p, moved);
			for (k = 0; k < 3; k++)
				frames[n][k] = Bn[k] + moved[k];
			h3sv_quaternion_multiply(q21, frames[n] + 3, turned);
		}
		else
		{
			for (k = 0; k < 3; k++)
				frames[n][k] = A[k] + moved[k];
			h3sv_quaternion_multiply(q1, frames[n] + 3, turned);
		}
		memcpy(frames[n] + 3, turned, sizeof(turned));
		gr_normalize(frames[n] + 3);
	}
}

/* a point of the object's frame in the world, and back (the giant's place and facing, level) */
static void gr_to_world(struct h3sv_vehicle const *v, float const *local, float *world)
{
	float c = cosf(v->facing), s = sinf(v->facing);

	world[0] = v->position[0] + c * local[0] - s * local[1];
	world[1] = v->position[1] + s * local[0] + c * local[1];
	world[2] = v->position[2] + local[2];
}

static void gr_to_local(struct h3sv_vehicle const *v, float const *world, float *local)
{
	float c = cosf(v->facing), s = sinf(v->facing), x = world[0] - v->position[0], y = world[1] - v->position[1];

	local[0] = c * x + s * y;
	local[1] = -s * x + c * y;
	local[2] = world[2] - v->position[2];
}

/* an overlay's pose laid over a pose by a weight: each node the overlay holds turned and moved by the overlay's own
values - Halo 3's overlays are stored as differences already (the dump: buckle_wobble's hull within 0.03 of no turn and 0.09
wu of no move, the aim overlays' middle frame within 3 deg of none), a node's turn laid on in its own frame. (vehphys3's
first build took the difference from the overlay's first frame: wrong for these.) */
static void gr_overlay_pose(struct giant_rig const *r, short animation, struct h2_animation_pose const *now, float weight,
	struct h2_animation_pose *local)
{
	struct giant_rig_animation const *a = &r->animations[animation];
	short n;

	for (n = 0; n < r->node_count; n++)
	{
		int k;

		if (a->sets[n] & 1)
		{
			float identity[4] = { 0.0f, 0.0f, 0.0f, 1.0f }, weighted[4], out[4];

			gr_nlerp(identity, now[n].rotation, weight, weighted);
			h3sv_quaternion_multiply(local[n].rotation, weighted, out);
			memcpy(local[n].rotation, out, sizeof(out));
			gr_normalize(local[n].rotation);
		}
		if (a->sets[n] & 2)
			for (k = 0; k < 3; k++)
				local[n].translation[k] += now[n].translation[k] * weight;
	}
}

static void gr_overlay(struct giant_rig const *r, short animation, float frame, boolean loop, float weight, struct h2_animation_pose *local)
{
	struct h2_animation_pose now[GR_NODES_MOST];

	if (animation == NONE || weight <= 0.0f)
		return;
	giant_rig_sample(r, animation, frame, loop, now);
	gr_overlay_pose(r, animation, now, weight, local);
}

/* the head turret's aim (GI-18: aim_still_up / aim_move_up, 9 frames). The disc's frames are a 3 x 3 grid - frame = 3 x
row + column -; where each points is measured here from the data itself (the head's forward with the frame laid over the
standing pose): its columns' yaws and its rows' pitches, read once a rig. The aim is laid on as the four frames round the
wanted direction, weighed by it (INFERRED from the grid's layout: the spec names the overlays, not their blend).
STAND-INS, on HALO_H3_GIANT_AIM (0 off), Q-VP3-4: what it aims at (the player's unit), and how fast the aim moves
(GR_AIM_RATE a second) - the spec gives neither. */
#define GR_AIM_RATE (30.0f * 3.14159265f / 180.0f)
static struct
{
	void const *measured;       /* (the animation's poses it was measured from: a rig read again is measured again) */
	float yaw[3], pitch[3];
} gr_aim_grid[H3SV_MAXIMUM_GIANTS];

static void gr_aim_measure(struct giant_rig const *r, long g)
{
	short use = r->uses[GR_AIM_STILL] != NONE ? r->uses[GR_AIM_STILL] : r->uses[GR_AIM_MOVE];
	struct h2_animation_pose base[GR_NODES_MOST], local[GR_NODES_MOST];
	float frames[GR_NODES_MOST][7], forward0[3], axis[3] = { 1.0f, 0.0f, 0.0f }, back[4];
	int f;

	gr_aim_grid[g].measured = use != NONE ? (void const *)r->animations[use].poses : (void const *)r;
	memset(gr_aim_grid[g].yaw, 0, sizeof(gr_aim_grid[g].yaw));
	memset(gr_aim_grid[g].pitch, 0, sizeof(gr_aim_grid[g].pitch));
	if (use == NONE || r->head == NONE || r->animations[use].frames < 9)
		return;
	giant_rig_sample(r, r->uses[GR_IDLE], 0.0f, FALSE, base);
	giant_rig_forward(r, base, frames);
	gr_conjugate(frames[r->head] + 3, back);
	(void)forward0;
	for (f = 0; f < 9; f++)
	{
		float delta[4], turned[3];

		memcpy(local, base, (size_t)r->node_count * sizeof(*local));
		gr_overlay(r, use, (float)f, FALSE, 1.0f, local);
		giant_rig_forward(r, local, frames);
		/* (the head's turn in the object's frame against the standing pose's: where the object's forward goes by it) */
		h3sv_quaternion_multiply(frames[r->head] + 3, back, delta);
		gr_normalize(delta);
		h3sv_quaternion_rotate(delta, axis, turned);
		gr_aim_grid[g].yaw[f % 3] += atan2f(turned[1], turned[0]) / 3.0f;
		gr_aim_grid[g].pitch[f / 3] += asinf(turned[2] > 1.0f ? 1.0f : turned[2] < -1.0f ? -1.0f : turned[2]) / 3.0f;
	}
	platform_log("h3 campaign: giants: rig: aim grid: columns' yaw %.1f %.1f %.1f deg, rows' pitch %.1f %.1f %.1f deg",
		gr_aim_grid[g].yaw[0] * 57.29578f, gr_aim_grid[g].yaw[1] * 57.29578f, gr_aim_grid[g].yaw[2] * 57.29578f,
		gr_aim_grid[g].pitch[0] * 57.29578f, gr_aim_grid[g].pitch[1] * 57.29578f, gr_aim_grid[g].pitch[2] * 57.29578f);
}

/* where a value lies among a grid's three places (any order, the middle one between): the two places it lies between and
its share of the second; held at the ends */
static void gr_aim_between(float const *places, float value, int *a, int *b, float *t)
{
	int low = places[0] < places[2] ? 0 : 2, high = 2 - low;

	if (value <= places[low])
		*a = *b = low, *t = 0.0f;
	else if (value >= places[high])
		*a = *b = high, *t = 0.0f;
	else if (value < places[1])
		*a = low, *b = 1, *t = (value - places[low]) / (places[1] - places[low]);
	else
		*a = 1, *b = high, *t = places[high] - places[1] > 0.0001f ? (value - places[1]) / (places[high] - places[1]) : 0.0f;
}

static void gr_aim(struct h3sv_vehicle *v, struct giant_rig const *r, long g, struct h2_animation_pose *local, float const *head_place)
{
	struct h3sv_giant_state *s = &v->gs;
	short use = s->cycle > GR_IDLE && r->uses[GR_AIM_MOVE] != NONE ? r->uses[GR_AIM_MOVE] : r->uses[GR_AIM_STILL];
	float wanted[2] = { 0.0f, 0.0f }, tu, tv;
	struct h2_animation_pose corner[4][GR_NODES_MOST];
	int ya, yb, pa, pb, k;
	short n;

	if (use == NONE || r->head == NONE || r->animations[use].frames < 9 || !giant_rig_setting("HALO_H3_GIANT_AIM"))
		return;
	if (gr_aim_grid[g].measured != (void const *)r->animations[r->uses[GR_AIM_STILL] != NONE ? r->uses[GR_AIM_STILL] : r->uses[GR_AIM_MOVE]].poses)
		gr_aim_measure(r, g);
	/* (STAND-IN: at the player's unit while the giant lives, straight ahead otherwise) */
	if (!s->destroyed && s->buckle_phase != 4)
	{
		long player = local_player_get_player_index(0);
		long unit = player != NONE ? player_get(player)->unit_index : NONE;
		struct object_datum *target = unit != NONE ? object_try_and_get(unit) : NULL;

		if (target)
		{
			float world[3], to[3], flat;

			gr_to_world(v, head_place, world);
			to[0] = target->object.position.x - world[0], to[1] = target->object.position.y - world[1];
			to[2] = target->object.position.z + 0.5f - world[2];
			flat = sqrtf(to[0] * to[0] + to[1] * to[1]);
			wanted[0] = gr_wrap(atan2f(to[1], to[0]) - v->facing);
			wanted[1] = atan2f(to[2], flat > 0.01f ? flat : 0.01f);
		}
	}
	for (k = 0; k < 2; k++)
	{
		float const *places = k == 0 ? gr_aim_grid[g].yaw : gr_aim_grid[g].pitch;
		float low = places[0] < places[2] ? places[0] : places[2], high = places[0] < places[2] ? places[2] : places[0];
		float move, step = GR_AIM_RATE / 30.0f;

		wanted[k] = wanted[k] < low ? low : wanted[k] > high ? high : wanted[k];
		move = wanted[k] - s->aim[k];
		s->aim[k] += move > step ? step : move < -step ? -step : move;
	}
	gr_aim_between(gr_aim_grid[g].yaw, s->aim[0], &ya, &yb, &tu);
	gr_aim_between(gr_aim_grid[g].pitch, s->aim[1], &pa, &pb, &tv);
	giant_rig_sample(r, use, (float)(3 * pa + ya), FALSE, corner[0]);
	giant_rig_sample(r, use, (float)(3 * pa + yb), FALSE, corner[1]);
	giant_rig_sample(r, use, (float)(3 * pb + ya), FALSE, corner[2]);
	giant_rig_sample(r, use, (float)(3 * pb + yb), FALSE, corner[3]);
	for (n = 0; n < r->node_count; n++)
	{
		float top[4], bottom[4];

		gr_nlerp(corner[0][n].rotation, corner[1][n].rotation, tu, top);
		gr_nlerp(corner[2][n].rotation, corner[3][n].rotation, tu, bottom);
		gr_nlerp(top, bottom, tv, corner[0][n].rotation);
		for (k = 0; k < 3; k++)
		{
			float t0 = corner[0][n].translation[k] + (corner[1][n].translation[k] - corner[0][n].translation[k]) * tu;
			float t1 = corner[2][n].translation[k] + (corner[3][n].translation[k] - corner[2][n].translation[k]) * tu;

			corner[0][n].translation[k] = t0 + (t1 - t0) * tv;
		}
	}
	gr_overlay_pose(r, use, corner[0], 1.0f, local);
}

static struct giant_posed *giant_posed_of(long object)
{
	int i;

	for (i = 0; i < H3SV_MAXIMUM_GIANTS; i++)
		if (giants_posed[i].node_count > 0 && giants_posed[i].object == object)
			return &giants_posed[i];
	return NULL;
}

/* (giants_update, each update) a giant's pose now, kept for its object's node matrices */
static void giant_rig_pose(struct h3sv_vehicle *v, struct giant_rig const *r, long slot)
{
	struct h3sv_giant_state *s = &v->gs;
	struct h2_animation_pose local[GR_NODES_MOST];
	struct giant_posed *posed = &giants_posed[slot % H3SV_MAXIMUM_GIANTS];
	boolean buckled = s->buckle_phase >= 1 && s->buckle_phase <= 4;
	int leg;
	short n;

	/* the base: its cycle, or the idle */
	if (s->cycle > GR_IDLE && s->cycle < GR_USES && r->uses[s->cycle] != NONE)
		giant_rig_sample(r, r->uses[s->cycle], s->cycle_frame, TRUE, local);
	else
		giant_rig_sample(r, r->uses[GR_IDLE], s->idle_frame, TRUE, local);
	/* (GI-20: the buckle pose at frame = amount x 6.94; the death sink buckle_death the same way (GI-9, GI-22). Laid in over
	the buckle's first frame - INFERRED: the spec gives no blend time, the cycle has ended by then) */
	if (buckled)
	{
		short use = s->buckle_phase == 4 && r->uses[GR_BUCKLE_DEATH] != NONE ? r->uses[GR_BUCKLE_DEATH] : r->uses[GR_BUCKLE];

		if (use != NONE)
		{
			struct h2_animation_pose down[GR_NODES_MOST];
			float frame = s->buckle * GR_BUCKLE_FRAME, weight = frame < 1.0f ? frame : 1.0f;

			giant_rig_sample(r, use, frame, FALSE, down);
			for (n = 0; n < r->node_count; n++)
			{
				float q[4];
				int k;

				gr_nlerp(local[n].rotation, down[n].rotation, weight, q);
				memcpy(local[n].rotation, q, sizeof(q));
				for (k = 0; k < 3; k++)
					local[n].translation[k] += (down[n].translation[k] - local[n].translation[k]) * weight;
			}
		}
	}
	/* (GI-21: the wobble overlay, a frame an update from 2 updates after the leg breaks until the rise starts: weight 1.0
	lowering, 0.2 down) */
	if ((s->buckle_phase == 5 || s->buckle_phase == 1 || s->buckle_phase == 2) && r->uses[GR_WOBBLE] != NONE)
	{
		s->wobble_frame += 1.0f;
		if (s->wobble_frame >= 2.0f)
			gr_overlay(r, r->uses[GR_WOBBLE], s->wobble_frame - 2.0f, TRUE, s->buckle_phase == 2 ? 0.2f : 1.0f, local);
	}
	else
		s->wobble_frame = 0.0f;
	/* (the head turret's aim, from where its head stood last update) */
	if (r->head != NONE && posed->node_count == r->node_count)
		gr_aim(v, r, (long)(r - giant_rigs), local, posed->frames[r->head]);
	giant_rig_forward(r, local, posed->frames);
	/* the legs (GI-22). Down: each toe on the ground point it stood on when the kneel began. Walking: each toe lifted or
	lowered by the ground under it against the ground under the giant (the disc's reach 6 wu, 0.15 an update) */
	if (giant_rig_setting("HALO_H3_GIANT_IK"))
	{
		if (!buckled)
			s->planted = FALSE;
		for (leg = 0; leg < GR_LEGS; leg++)
		{
			short toe = r->legs[leg][4];
			float target[3], world[3], ground;

			if (toe == NONE)
				continue;
			if (buckled)
			{
				if (!s->planted)
				{
					/* (where the cycle's end left it, its lift kept) */
					memcpy(target, posed->frames[toe], sizeof(target));
					target[2] += s->lift[leg];
					gr_to_world(v, target, s->plant[leg]);
				}
				gr_to_local(v, s->plant[leg], target);
				/* (the last of the rise: the toe eased from its ground point to the standing pose's - GI-20: "after the rise
				every node is back at its walking place" within 0.1-0.6 wu) */
				if (s->buckle_phase == 3 && s->buckle < 0.2f)
				{
					int k;

					for (k = 0; k < 3; k++)
						target[k] = posed->frames[toe][k] + (target[k] - posed->frames[toe][k]) * s->buckle * 5.0f;
				}
				gr_leg_solve(r, leg, posed->frames, target);
				continue;
			}
			gr_to_world(v, posed->frames[toe], world);
			if (gr_ground(world[0], world[1], v->position[2], GR_FOOT_REACH + 2.0f, &ground))
			{
				float wanted = ground - v->position[2], move;

				wanted = wanted > GR_FOOT_REACH ? GR_FOOT_REACH : wanted < -GR_FOOT_REACH ? -GR_FOOT_REACH : wanted;
				move = wanted - s->lift[leg];
				s->lift[leg] += move > GR_FOOT_RATE ? GR_FOOT_RATE : move < -GR_FOOT_RATE ? -GR_FOOT_RATE : move;
			}
			if (fabsf(s->lift[leg]) > 0.01f)
			{
				memcpy(target, posed->frames[toe], sizeof(target));
				target[2] += s->lift[leg];
				gr_leg_solve(r, leg, posed->frames, target);
			}
		}
		if (buckled)
			s->planted = TRUE;
	}
	posed->object = v->object;
	posed->tick = h3s.clock;
	posed->node_count = r->node_count;
	if (giant_rig_log_level() >= 2 && h3s.clock % 30 == 0)
	{
		short t0 = r->legs[0][4], t3 = r->legs[3][4];

		platform_log("giant rig t%ld: %s cycle %d frame %.1f rate %.3f at %.1f %.1f %.2f facing %.0f phase %d buckle %.2f | hull %.2f %.2f %.2f | lf toe %.2f %.2f %.2f rb toe %.2f %.2f %.2f lift %.2f %.2f %.2f %.2f",
			h3s.clock, v->squad != NONE ? h3s.squads[v->squad].name : "?", (int)s->cycle, s->cycle_frame, s->rate, v->position[0], v->position[1],
			v->position[2], v->facing * 57.29578f, (int)s->buckle_phase, s->buckle, posed->frames[0][0], posed->frames[0][1], posed->frames[0][2],
			t0 != NONE ? posed->frames[t0][0] : 0.0f, t0 != NONE ? posed->frames[t0][1] : 0.0f, t0 != NONE ? posed->frames[t0][2] : 0.0f,
			t3 != NONE ? posed->frames[t3][0] : 0.0f, t3 != NONE ? posed->frames[t3][1] : 0.0f, t3 != NONE ? posed->frames[t3][2] : 0.0f,
			s->lift[0], s->lift[1], s->lift[2], s->lift[3]);
	}
}

/* (h2_cinematics.c's hook in the engine's node matrices) a posed giant's object's node matrices: its object's frame times
each node's posed frame */
void h3_giant_node_matrices(long object_index, real_matrix4x3 *matrices, short matrix_count)
{
	struct giant_posed const *posed = giant_posed_of(object_index);
	struct object_datum *o;
	real_vector3d left, const *f, *u;
	real_point3d origin;
	short n;

	if (!posed || !(o = object_try_and_get(object_index)))
		return;
	f = &o->object.forward, u = &o->object.up;
	left.i = u->j * f->k - u->k * f->j;
	left.j = u->k * f->i - u->i * f->k;
	left.k = u->i * f->j - u->j * f->i;
	origin = o->object.position;
	for (n = 0; n < posed->node_count && n < matrix_count; n++)
	{
		float const *w = posed->frames[n];
		int k;

		matrices[n].scale = 1.0f;
		matrices[n].position.x = origin.x + f->i * w[0] + left.i * w[1] + u->i * w[2];
		matrices[n].position.y = origin.y + f->j * w[0] + left.j * w[1] + u->j * w[2];
		matrices[n].position.z = origin.z + f->k * w[0] + left.k * w[1] + u->k * w[2];
		for (k = 0; k < 3; k++)
		{
			real_vector3d *out = k == 0 ? &matrices[n].forward : k == 1 ? &matrices[n].left : &matrices[n].up;
			float axis[3] = { k == 0, k == 1, k == 2 }, turned[3];

			h3sv_quaternion_rotate(w + 3, axis, turned);
			out->i = f->i * turned[0] + left.i * turned[1] + u->i * turned[2];
			out->j = f->j * turned[0] + left.j * turned[1] + u->j * turned[2];
			out->k = f->k * turned[0] + left.k * turned[1] + u->k * turned[2];
		}
	}
}
