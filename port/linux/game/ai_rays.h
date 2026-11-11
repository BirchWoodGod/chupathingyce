/* ai_rays.h

(perf/parallel-tick-2) The AI's lines of sight cast ahead, during ai_update,
by the tick's spinning helpers (mt_spin.h), HALO_PTICK_AI_LOS=1 (OFF by
default; =2 the check mode: every answer taken from a helper is cast again
by the tick and compared).

A line of sight (ai.c ai_test_line_of_sight_unless_moot) is a pure function
of its query - the two points, their clusters, the mode, the flags, the
object ignored - and of the collision world (the level, the objects'
positions, node matrices and collision states, the breakable surfaces),
none of which ai_update changes: the units move in objects_update, later in
the tick. So an answer computed by a helper at any moment of the AI phase,
for exactly the query the tick later asks, is the answer the serial tick
computes - the tick hash is the judge (tools/tick_hash_compare.py). What a
ray leaves behind is the collision tests' marker stamps (masked scratch)
and the profile meters (not game state).

The phase opens at actors_update's start with the rays PREDICTED from the
state then (the one prop status refresh each actor is due this tick, the
same arithmetic as actor_perception_update's, the actor's own sense position
and the prop's head), closes at its end. The tick asks for an answer when it
reaches the cast: a slot with the identical query bytes, done by a helper, is
taken; one not begun is claimed and cast by the tick; one under way is cast
again by the tick (a helper may be preempted for long on its core: the tick
never waits for one). A prediction that misses costs a helper's time only. */

#ifndef __HALO_AI_RAYS_H
#define __HALO_AI_RAYS_H

#include "cseries.h"
#include "math/real_math.h"

struct ai_ray_query
{
	real_point3d p0, p1;
	long ignore_object_index;
	short p0_cluster_index, p1_cluster_index;
	short mode;
	boolean test_line_of_fire;
	boolean ignore_vehicles;
};

/* the switch's value (0 off, 1 on, 2 check), read again at each "@set" */
int ai_rays_setting(void);

/* (actors_update) the phase around the actors' loop */
void ai_rays_phase_begin(void);
void ai_rays_phase_end(void);

/* (game.c, a tick's end) the NEXT tick's perception rays predicted from the
state now - the units' poses after objects_update are the ones its ai_update
reads - and the phase opened for the helpers to cast them in the frame's idle
time (the render worker's core from ~12 ms into the frame, the game thread's
from ~23; the whole second tick of a two-tick frame); it stays open across
the join (the helpers paused for the epoch's sweep) until that ai_update ends.
HALO_PTICK_AI_LOS_AHEAD=0 turns it off (the rays then begin at ai_update) */
void ai_rays_prefetch(void);

/* (render_epoch.c halo_epoch_discard) the game state replaced: every slot
dropped */
void ai_rays_discard(void);

/* (ai.c, the tick) an answer for exactly this query from a helper's slot:
1 and the answers when one is done, 0 when the tick must cast it itself.
Besides the full answer: the first ray's classification alone and whether
the cast reached the moot question (ai.c: the expand-source mode past the
fog gates), for the moot variant's callers */
int ai_rays_lookup(struct ai_ray_query const *query, short *answer, short *first_answer, short *moot_reached);

/* (ai.c, a helper's cast) the two side answers of the cast under way */
extern __thread short ai_rays_cast_first_answer, ai_rays_cast_moot_reached;

/* (objects.c: object_disconnect_from_map, object_reconnect_to_map,
object_compute_node_matrices, object_delete) the collision world changes
during the phase: every answer so far is dropped and the helpers stop for
the rest of it (none of these runs in ai_update as a rule: a census counts
them) */
extern int ai_rays_phase_open;
void ai_rays_world_changed_slow(int site);
/* the sites: 0 disconnect, 1 reconnect, 2 node matrices, 3 delete */
static __inline__ void ai_rays_world_changed_at(int site)
{
	if (ai_rays_phase_open)
		ai_rays_world_changed_slow(site);
}
#define ai_rays_world_changed() ai_rays_world_changed_at(0)

/* (the tick, during the phase) a request the helpers may take: a query
the actor is about to ask (a firing position's lines) */
void ai_rays_push(long actor_index, struct ai_ray_query const *query);

/* nonzero on a helper casting a slot's ray (ai.c leaves the profile meters
and the port's statistics to the tick) */
extern __thread int ai_rays_helper_casting;
/* (perf/engine-cleanup) the flag read only when some thread casts (ai_rays.c) */
extern volatile int ai_rays_helper_casting_threads;
int ai_rays_helper_casting_read(void);
void ai_rays_note_first_answer(short answer);
#define AI_RAYS_HELPER_CASTING() (ai_rays_helper_casting_threads && ai_rays_helper_casting_read())

#endif
