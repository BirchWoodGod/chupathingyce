/*
PHYSICS_JOLT.CPP

physics_jolt.h's C face on Jolt Physics 5.5.0 (port/third_party/jolt, MIT,
its LICENSE beside it). Three layers: the level (static), the props (they
meet everything), the units (kinematic: they meet the props only). Jolt's
memory goes through counting hooks (physics_jolt_get_stats), its jobs run on
the caller's thread.
*/

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <Jolt/Physics/Collision/GroupFilterTable.h>
#include <Jolt/Physics/Constraints/SwingTwistConstraint.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Constraints/SixDOFConstraint.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Ragdoll/Ragdoll.h>
#include <Jolt/Skeleton/Skeleton.h>

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "physics_jolt.h"

extern "C" void platform_log(const char *format, ...);
extern "C" volatile unsigned long halo_settings_generation;
/* (h2_build_heap.c) a user RAM block of its own, and given back (0: not one) */
extern "C" void *h2_any_block_alloc_named(char const *name, unsigned long size, int *where);
extern "C" int h2_user_block_free(void *data);
#ifdef JPH_PLATFORM_BLUE
#include <psp2/kernel/threadmgr.h>
/* (a Jolt worker on one of the game's cores, 0-2, or the fourth (3) when a
plugin lets it: refused, it stays where the kernel put it) */
static void vita_jolt_pin(int core)
{
	static const int masks[4] = { 0x10000, 0x20000, 0x40000, 0x80000 };

	if (core >= 0 && core < 4)
		sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), masks[core]);
}
#endif

using namespace JPH;

namespace
{

/* ---------- memory: counted (a header before each block) */

struct counters
{
	unsigned long now, peak, allocations;
} memory;

const size_t HEADER = 16;

void note(long delta)
{
	/* (atomic: Jolt's workers, HALO_JOLT_THREADS, allocate too; the peak
	is near enough) */
	unsigned long now = __atomic_add_fetch(&memory.now, (unsigned long)delta, __ATOMIC_RELAXED);
	if (now > memory.peak)
		memory.peak = now;
	if (delta > 0)
		__atomic_add_fetch(&memory.allocations, 1ul, __ATOMIC_RELAXED);
}

/* the C heap's, else - a large one - a block of its own: user RAM, else
the contiguous main memory, else video memory (h2_any_block_alloc_named).
Jolt's level mesh is sanitized through a hash table of several MB
(MeshShape.cpp), which the Vita's 48 MB newlib heap, in pieces after a
level, may have no room for (Vita3K 07a -> 08b: the table written at NULL
plus 2.5 MB, the emulator down); a real Vita in a campaign level had 8 MB
of user RAM free and no contiguous main memory, and 05a's packed tree's
reserve stopped the game (Nov 6) - video memory had 57 MB free. Jolt does
not check what it is given: an allocation nothing could give is said and
the game stops there, not a wild write. (From 16 KB, not 64: the dev
Vita's 01b, Nov 9, stopped on 64912 bytes the C heap refused with 22 MB of
user RAM free - a block's page rounding costs at most a quarter of one so
small, and only when the C heap has said no) */
const size_t OWN_BLOCK_FROM = 16 * 1024;

void *raw_allocate(size_t bytes)
{
	void *block = std::malloc(bytes);

	if (!block && bytes >= OWN_BLOCK_FROM)
	{
		int where = 0;
		static unsigned long said;

		block = h2_any_block_alloc_named("halo_jolt", (unsigned long)bytes, &where);
		if (block && said++ < 8)
			platform_log("jolt: %lu KB in %s: the C heap had no room", (unsigned long)bytes / 1024,
				where == 0 ? "a user RAM block of its own" : where == 1 ? "contiguous main memory" : "video memory");
	}
	if (!block)
	{
		/* ("crash" in the line: the Vita's log writes it at once, not
		through its thread's ring, which the abort leaves unwritten - the
		owner's 03a revert ended on the line before it) */
		platform_log("jolt: no memory for %lu bytes (the C heap's, user RAM, contiguous main memory nor video memory): "
			"the game stops here (a crash)", (unsigned long)bytes);
		std::abort();
	}
	return block;
}

void raw_free(void *block)
{
	/* (a block of its own starts a page: the C heap's rarely do - its table
	looked at only for those) */
	if (((uintptr_t)block & 4095) || !h2_user_block_free(block))
		std::free(block);
}

void *counted_allocate(size_t size)
{
	unsigned char *block = (unsigned char *)raw_allocate(size + HEADER);

	*(size_t *)block = size;
	note((long)size);
	return block + HEADER;
}

void counted_free(void *pointer)
{
	if (!pointer)
		return;
	unsigned char *block = (unsigned char *)pointer - HEADER;
	note(-(long)*(size_t *)block);
	raw_free(block);
}

void *counted_reallocate(void *pointer, size_t old_size, size_t new_size)
{
	void *result = counted_allocate(new_size);

	if (pointer)
		std::memcpy(result, pointer, old_size < new_size ? old_size : new_size);
	counted_free(pointer);
	return result;
}

/* (aligned: the block's start and size kept just before the aligned
pointer) */
void *counted_aligned_allocate(size_t size, size_t alignment)
{
	if (alignment < sizeof(void *) * 2)
		alignment = sizeof(void *) * 2;
	unsigned char *block = (unsigned char *)raw_allocate(size + alignment + 2 * sizeof(void *));

	uintptr_t aligned = ((uintptr_t)block + 2 * sizeof(void *) + alignment - 1) & ~(uintptr_t)(alignment - 1);
	((void **)aligned)[-1] = block;
	((size_t *)aligned)[-2] = size;
	note((long)size);
	return (void *)aligned;
}

void counted_aligned_free(void *pointer)
{
	if (!pointer)
		return;
	note(-(long)((size_t *)pointer)[-2]);
	raw_free(((void **)pointer)[-1]);
}

/* ---------- layers */

namespace layers
{
	const ObjectLayer STATIC = 0;
	const ObjectLayer MOVING = 1;
	const ObjectLayer UNIT = 2;
	const ObjectLayer RAGDOLL = 3;
	const ObjectLayer PROXY = 4;
	const uint COUNT = 5;
}

namespace broad
{
	const BroadPhaseLayer STATIC(0);
	const BroadPhaseLayer MOVING(1);
	const uint COUNT = 2;
}

class layer_interface final : public BroadPhaseLayerInterface
{
public:
	uint GetNumBroadPhaseLayers() const override { return broad::COUNT; }
	BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer layer) const override
	{
		return layer == layers::STATIC ? broad::STATIC : broad::MOVING;
	}
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
	const char *GetBroadPhaseLayerName(BroadPhaseLayer layer) const override { return "layer"; }
#endif
};

class object_vs_broad final : public ObjectVsBroadPhaseLayerFilter
{
public:
	bool ShouldCollide(ObjectLayer layer, BroadPhaseLayer broad_layer) const override
	{
		if (layer == layers::MOVING || layer == layers::RAGDOLL)
			return true;
		if (layer == layers::UNIT || layer == layers::PROXY)
			return broad_layer == broad::MOVING;
		return broad_layer == broad::MOVING;
	}
};

class object_vs_object final : public ObjectLayerPairFilter
{
public:
	bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override
	{
		/* (the props and the ragdolls meet everything; the level and the
		units only those; a ragdoll not another: Halo 2's characters' bodies
		have the flags "no collisions w/self" and "only collide w/env") */
		if (a == layers::RAGDOLL && b == layers::RAGDOLL)
			return false;
		if (a == layers::PROXY || b == layers::PROXY)
			return a == layers::RAGDOLL || b == layers::RAGDOLL;
		return a == layers::MOVING || b == layers::MOVING || a == layers::RAGDOLL || b == layers::RAGDOLL;
	}
};

/* a ragdoll (only the picture) meets the props as though they were fixed:
it never moves them, so it never changes the game's state */
/* (the hulls' contact notes, one step's; a hull body's user data is its slot
+ 1) */
struct hull_notes
{
	physics_jolt_contact contacts[256];
	int count;
	unsigned int touching[2];
	float level_friction = 0.6f, level_restitution = 0.f;
} hull;

/* a Halo 2 prop's shape's material: its own friction and restitution; the
level's as the props see it */
class prop_material final : public PhysicsMaterial
{
public:
	float friction, restitution;
	prop_material(float f, float r) : friction(f), restitution(r) {}
};

struct prop_notes
{
	float level_friction = 0.9f, level_restitution = 0.2f;
	unsigned long bodies = 0, shapes = 0;
} props;

/* (a prop body's user data: this bit) */
const uint64 PROP_BODY = 1ull << 40;

class contacts final : public ContactListener
{
	/* one side's friction and restitution: a prop's shape's own, the level's,
	else the body's */
	static void side_material(const Body &body, const SubShapeID &part, float &friction, float &restitution)
	{
		if (body.GetUserData() & PROP_BODY)
		{
			const prop_material *material = static_cast<const prop_material *>(body.GetShape()->GetMaterial(part));
			if (material && material != PhysicsMaterial::sDefault)
			{
				friction = material->friction;
				restitution = material->restitution;
				return;
			}
		}
		if (body.GetObjectLayer() == layers::STATIC)
		{
			friction = props.level_friction;
			restitution = props.level_restitution;
			return;
		}
		friction = body.GetFriction();
		restitution = body.GetRestitution();
	}
	/* (a prop: Havok's combination, the square root of the products) */
	static void prop_contact(const Body &a, const Body &b, const ContactManifold &manifold, ContactSettings &settings)
	{
		if (!((a.GetUserData() | b.GetUserData()) & PROP_BODY))
			return;
		float fa, ra, fb, rb;
		side_material(a, manifold.mSubShapeID1, fa, ra);
		side_material(b, manifold.mSubShapeID2, fb, rb);
		settings.mCombinedFriction = sqrtf(fa * fb);
		settings.mCombinedRestitution = sqrtf(ra * rb);
	}
	static void hull_contact(const Body &a, const Body &b, const ContactManifold &manifold, ContactSettings &settings, bool added)
	{
		/* (a ragdoll's body is only the picture: no note, no damage) */
		if (a.GetObjectLayer() == layers::RAGDOLL || b.GetObjectLayer() == layers::RAGDOLL)
			return;
		int slot_a = (int)a.GetUserData() - 1, slot_b = (int)b.GetUserData() - 1;
		bool hull_a = a.GetObjectLayer() == layers::MOVING && slot_a >= 0, hull_b = b.GetObjectLayer() == layers::MOVING && slot_b >= 0;

		if (!hull_a && !hull_b)
			return;
		/* (hull against level: Halo 2's shape's friction and restitution
		with the level's, the square root of the product) */
		if (hull_a != hull_b && !((a.GetUserData() | b.GetUserData()) & PROP_BODY))
		{
			const Body &one = hull_a ? a : b;

			settings.mCombinedFriction = sqrtf(one.GetFriction() * hull.level_friction);
			settings.mCombinedRestitution = sqrtf(one.GetRestitution() * hull.level_restitution);
		}
		if (hull_a)
			__atomic_fetch_or(&hull.touching[slot_a >> 5], 1u << (slot_a & 31), __ATOMIC_RELAXED);
		if (hull_b)
			__atomic_fetch_or(&hull.touching[slot_b >> 5], 1u << (slot_b & 31), __ATOMIC_RELAXED);
		if (added)
		{
			RVec3 at = manifold.GetWorldSpaceContactPointOn1(0);
			float closing = (a.GetPointVelocity(at) - b.GetPointVelocity(at)).Dot(manifold.mWorldSpaceNormal);

			for (int side = 0; side < 2; side++)
			{
				if (!(side ? hull_b : hull_a) || closing <= 0.f)
					continue;
				int index = __atomic_fetch_add(&hull.count, 1, __ATOMIC_RELAXED);

				if (index < (int)(sizeof(hull.contacts) / sizeof(hull.contacts[0])))
				{
					hull.contacts[index].slot = side ? slot_b : slot_a;
					hull.contacts[index].other = (side ? hull_a : hull_b) ? (side ? slot_a : slot_b) : -1;
					hull.contacts[index].speed = closing;
					Vec3 point(at), normal = side ? -manifold.mWorldSpaceNormal : manifold.mWorldSpaceNormal;

					point.StoreFloat3((Float3 *)hull.contacts[index].point);
					normal.StoreFloat3((Float3 *)hull.contacts[index].normal);
				}
			}
		}
	}
	static void one_way(const Body &a, const Body &b, ContactSettings &settings)
	{
		/* (a part against the level: its shape's material with the level's,
		the square root of the product, as the hulls) */
		if ((a.GetObjectLayer() == layers::RAGDOLL) != (b.GetObjectLayer() == layers::RAGDOLL))
		{
			const Body &part = a.GetObjectLayer() == layers::RAGDOLL ? a : b;

			settings.mCombinedFriction = sqrtf(part.GetFriction() * hull.level_friction);
			settings.mCombinedRestitution = sqrtf(part.GetRestitution() * hull.level_restitution);
		}
		if (a.GetObjectLayer() == layers::RAGDOLL && b.GetObjectLayer() == layers::MOVING)
		{
			settings.mInvMassScale2 = 0.f;
			settings.mInvInertiaScale2 = 0.f;
		}
		else if (b.GetObjectLayer() == layers::RAGDOLL && a.GetObjectLayer() == layers::MOVING)
		{
			settings.mInvMassScale1 = 0.f;
			settings.mInvInertiaScale1 = 0.f;
		}
	}
public:
	void OnContactAdded(const Body &a, const Body &b, const ContactManifold &manifold, ContactSettings &settings) override
	{
		prop_contact(a, b, manifold, settings);
		one_way(a, b, settings);
		hull_contact(a, b, manifold, settings, true);
	}
	void OnContactPersisted(const Body &a, const Body &b, const ContactManifold &manifold, ContactSettings &settings) override
	{
		prop_contact(a, b, manifold, settings);
		one_way(a, b, settings);
		hull_contact(a, b, manifold, settings, false);
	}
};

/* ---------- the knobs (read once, at the world's making; env.txt on the
Vita): HALO_JOLT_STEPS collision steps a tick (the game's 30 a second),
HALO_JOLT_VELOCITY_STEPS / HALO_JOLT_POSITION_STEPS the solver's iterations,
HALO_JOLT_RECORD a file the level's mesh and each ragdoll go to (the bench's
input, ~/halo-test-out/jolt-vita) */

struct knobs
{
	int collision_steps = 1;
	int velocity_steps = 6;
	int position_steps = 1;
	float sleep_velocity = 0.06f;
	float sleep_time = 0.5f;
	/* (2 workers beside the caller by default (owner, Nov 8): exact since
	b9b5919f6 - the same results as none -, Turf with 15 bots +9-12% ticks a
	second on the dev Vita (perf/h2-vita-speed-3); HALO_JOLT_THREADS=0 none) */
	int threads = 2;
	int thread_core = -1;
	bool merge_leaves = true;
	bool self_collide = true;
	/* (continuous collision: 2 every part, 1 the root and the parts on it
	- the pelvis and the torso: a limb that passes through a thin wall is
	pulled back by its joint, a body that does is lost -, 0 none) */
	int ragdoll_linear_cast = 1;
	bool read = false;
} knob;

int knob_int(const char *name, int fallback, int low, int high)
{
	const char *value = getenv(name);
	int number;

	if (!value || !*value)
		return fallback;
	number = atoi(value);
	return number < low ? low : number > high ? high : number;
}

void knobs_read(void)
{
	knob.collision_steps = knob_int("HALO_JOLT_STEPS", knob.collision_steps, 1, 8);
	knob.velocity_steps = knob_int("HALO_JOLT_VELOCITY_STEPS", knob.velocity_steps, 1, 30);
	knob.position_steps = knob_int("HALO_JOLT_POSITION_STEPS", knob.position_steps, 0, 10);
	if (getenv("HALO_JOLT_SLEEP_VELOCITY"))
		knob.sleep_velocity = (float)atof(getenv("HALO_JOLT_SLEEP_VELOCITY"));
	if (getenv("HALO_JOLT_SLEEP_TIME"))
		knob.sleep_time = (float)atof(getenv("HALO_JOLT_SLEEP_TIME"));
	knob.threads = knob_int("HALO_JOLT_THREADS", knob.threads, 0, 3);
	knob.thread_core = knob_int("HALO_JOLT_CORE", knob.thread_core, -1, 3);
	knob.merge_leaves = knob_int("HALO_JOLT_MERGE_LEAVES", knob.merge_leaves, 0, 1) != 0;
	knob.self_collide = knob_int("HALO_JOLT_SELF_COLLIDE", knob.self_collide, 0, 1) != 0;
	knob.ragdoll_linear_cast = knob_int("HALO_JOLT_RAGDOLL_LINEAR_CAST", knob.ragdoll_linear_cast, 0, 2);
	knob.read = true;
}

FILE *recording = nullptr;

/* (physics_jolt_add_mesh) the last level mesh made, and what it was made
from (mesh_key); physics_jolt_forget_meshes lets it go */
ShapeRefC level_kept;
unsigned long long level_kept_key;

unsigned long long mesh_key(float const *vertices, int vertex_count, int const *triangles, int triangle_count)
{
	unsigned long long key = 1469598103934665603ULL ^ ((unsigned long long)vertex_count << 32) ^ (unsigned)triangle_count;
	uint32 word;

	for (int k = 0; k < 3 * vertex_count; k++)
	{
		std::memcpy(&word, &vertices[k], 4);
		key = (key ^ word) * 1099511628211ULL;
	}
	for (int k = 0; k < 3 * triangle_count; k++)
		key = (key ^ (uint32)triangles[k]) * 1099511628211ULL;
	return key;
}

/* (physics_jolt_add_mesh) the most triangles in one piece of a large mesh
(HALO_JOLT_MESH_PIECE, 512 to 1000000) */
int mesh_piece_triangles(void)
{
	static int most;

	if (!most)
		most = knob_int("HALO_JOLT_MESH_PIECE", 4096, 512, 1000000);
	return most;
}

void record(char kind, const void *data, unsigned int size)
{
	if (!recording)
		return;
	fputc(kind, recording);
	fwrite(&size, sizeof(size), 1, recording);
	fwrite(data, 1, size, recording);
	fflush(recording);
}

/* ---------- the step's cost: since the last report (frame_timing.c's
HALO_FRAME_TIMING lines), and in all */

struct step_window
{
	unsigned long long us = 0, max_us = 0;
	unsigned long steps = 0;
	unsigned long long active_sum = 0;
	int active_max = 0;
	int ragdolls_max = 0;
	unsigned long long active_layer[5] = { 0, 0, 0, 0, 0 };
	/* (steps whose awake bodies were all ragdoll parts) */
	unsigned long ragdoll_only_steps = 0;
	/* (with worker threads: steps whose hull contacts could depend on their
	order - a hull met by two other hulls - and steps past the notes' room) */
	unsigned long order_steps = 0, overflow_steps = 0;
	/* (steps on the workers) */
	unsigned long threaded_steps = 0;
	/* (perf/h2-tick-gap) steps with no body awake, Jolt's update not run */
	unsigned long idle_steps = 0;
} window;

/* (HALO_JOLT_HASH=1: every body's position, rotation and velocities after
each step folded into one hash since the world was made, in the report -
two runs or two settings that simulate alike agree) */
int jolt_hash_on = -1;
unsigned long long jolt_state_hash = 1469598103934665603ULL;


struct ragdoll_map
{
	int body = -1;
	Float3 offset { 0.f, 0.f, 0.f };
	bool merged = false;
};

/* (a rigid ragdoll's joint: the tag's limits and friction, the settle schedule's
base) */
struct rig_joint
{
	Constraint *constraint;
	bool hinge;
	float limits[6];
	float friction;
};

/* the step's temporary memory: a fixed 512 KB, then a spill kept from step
to step, grown to what the busiest step needed (raw_allocate's: the C
heap, else a block of its own), not an allocation of each step's overflow:
on the dev Vita in 01b's opening (86 props awake) every step's 840 KB went
past the 512 KB, the C heap was full, and each step took a block of video
memory and read its contacts from it - ticks of 470 ms */
class step_temporary final : public TempAllocator
{
public:
	JPH_OVERRIDE_NEW_DELETE

	explicit step_temporary(uint size) : primary(size) {}
	~step_temporary() override { delete spill; }

	void *Allocate(uint size) override
	{
		if (size == 0)
			return nullptr;
		if (primary.CanAllocate(size))
			return primary.Allocate(size);
		if (spill && spill->CanAllocate(size))
			return spill->Allocate(size);
		if (!spill || spill->IsEmpty())
		{
			size_t want = std::max<size_t>((size_t)size + JPH_RVECTOR_ALIGNMENT, spill ? 2 * spill->GetSize() : primary.GetSize());
			want = (want + 0xFFFF) & ~(size_t)0xFFFF;
			delete spill;
			spill = new TempAllocatorImpl((uint)want);
			if (grown++ < 8)
				platform_log("jolt: the step's temporary memory: %u KB past its %u KB kept for the steps to come",
					(unsigned)(want / 1024), (unsigned)(primary.GetSize() / 1024));
			if (spill->CanAllocate(size))
				return spill->Allocate(size);
		}
		/* (the spill in use and too small: this one alone) */
		return AlignedAllocate(size, JPH_RVECTOR_ALIGNMENT);
	}

	void Free(void *address, uint size) override
	{
		if (!address)
			return;
		if (primary.OwnsMemory(address))
			primary.Free(address, size);
		else if (spill && spill->OwnsMemory(address))
			spill->Free(address, size);
		else
			AlignedFree(address);
	}

private:
	TempAllocatorImpl primary;
	TempAllocatorImpl *spill = nullptr;
	unsigned grown = 0;
};

struct world
{
	contacts contact_listener;
	std::vector<Ref<Ragdoll>> ragdolls;
	std::vector<std::vector<ragdoll_map>> ragdoll_maps;
	std::vector<std::vector<rig_joint>> rig_joints;
	unsigned int ragdoll_groups = 0;
	layer_interface layer_map;
	object_vs_broad broad_filter;
	object_vs_object pair_filter;
	PhysicsSystem system;
	step_temporary temporary { 512 * 1024 };
	JobSystemSingleThreaded jobs { cMaxPhysicsJobs };
	/* (HALO_JOLT_THREADS=N: N workers beside the caller, which helps too) */
	JobSystemThreadPool *pool = nullptr;
	std::vector<BodyID> bodies;
	std::vector<bool> added;
	unsigned long long step_us = 0;
	unsigned long steps = 0;
};

world *the_world = nullptr;

void jolt_hash_step(void)
{
	BodyIDVector ids;
	the_world->system.GetBodies(ids);
	const BodyLockInterfaceNoLock &locks = the_world->system.GetBodyLockInterfaceNoLock();
	for (const BodyID &id : ids)
	{
		BodyLockRead lock(locks, id);
		if (!lock.Succeeded())
			continue;
		const Body &body = lock.GetBody();
		float values[14];
		RVec3 position = body.GetPosition();
		Quat rotation = body.GetRotation();
		Vec3 linear = body.GetLinearVelocity(), angular = body.GetAngularVelocity();
		values[0] = (float)position.GetX(); values[1] = (float)position.GetY(); values[2] = (float)position.GetZ();
		values[3] = rotation.GetX(); values[4] = rotation.GetY(); values[5] = rotation.GetZ(); values[6] = rotation.GetW();
		values[7] = linear.GetX(); values[8] = linear.GetY(); values[9] = linear.GetZ();
		values[10] = angular.GetX(); values[11] = angular.GetY(); values[12] = angular.GetZ();
		values[13] = body.IsActive() ? 1.f : 0.f;
		jolt_state_hash = (jolt_state_hash ^ id.GetIndexAndSequenceNumber()) * 1099511628211ULL;
		for (float value : values)
		{
			uint32 word;
			std::memcpy(&word, &value, 4);
			jolt_state_hash = (jolt_state_hash ^ word) * 1099511628211ULL;
		}
	}
}
unsigned long world_generation = 0;
bool registered = false;

inline Vec3 vec(float const *v) { return Vec3(v[0], v[1], v[2]); }
inline Quat quat(float const *q) { return Quat(q[0], q[1], q[2], q[3]).Normalized(); }

BodyID body_id(int body)
{
	if (!the_world || body < 0 || body >= (int)the_world->bodies.size())
		return BodyID();
	return the_world->bodies[body];
}

int keep(BodyID id, bool added)
{
	the_world->bodies.push_back(id);
	the_world->added.push_back(added);
	return (int)the_world->bodies.size() - 1;
}

void trace(const char *format, ...)
{
	char line[512];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(line, sizeof(line), format, arguments);
	va_end(arguments);
	platform_log("jolt: %s", line);
}

}

extern "C" {

int physics_jolt_create(int maximum_bodies, float const gravity[3])
{
	physics_jolt_destroy();
	if (!registered)
	{
		Allocate = counted_allocate;
		Reallocate = counted_reallocate;
		Free = counted_free;
		AlignedAllocate = counted_aligned_allocate;
		AlignedFree = counted_aligned_free;
		Trace = trace;
		Factory::sInstance = new Factory();
		RegisterTypes();
		registered = true;
	}
	if (!knob.read)
	{
		knobs_read();
		const char *path = getenv("HALO_JOLT_RECORD");
		if (path && *path)
			recording = fopen(path, "wb");
	}
	the_world = new world();
	world_generation++;
	/* (pairs and contacts: what a few awake props and ragdolls need, not
	what every body at once might - the contacts' room is taken from the
	temporary allocator each step) */
	the_world->system.Init((uint)maximum_bodies, 0, 4096, 1024,
		the_world->layer_map, the_world->broad_filter, the_world->pair_filter);
	the_world->system.SetGravity(vec(gravity));
	the_world->system.SetContactListener(&the_world->contact_listener);
	{
		PhysicsSettings settings = the_world->system.GetPhysicsSettings();

		settings.mNumVelocitySteps = (uint)knob.velocity_steps;
		settings.mNumPositionSteps = (uint)knob.position_steps;
		settings.mPointVelocitySleepThreshold = knob.sleep_velocity;
		settings.mTimeBeforeSleep = knob.sleep_time;
		the_world->system.SetPhysicsSettings(settings);
	}
	if (knob.threads > 0)
	{
		the_world->pool = new JobSystemThreadPool(cMaxPhysicsJobs, cMaxPhysicsBarriers, knob.threads);
#ifdef JPH_PLATFORM_BLUE
		if (knob.thread_core >= 0)
		{
			int core = knob.thread_core;
			the_world->pool->SetThreadInitFunction([core](int) { vita_jolt_pin(core); });
		}
#endif
	}
	platform_log("jolt: world for %d bodies: %d collision steps a tick, %d velocity and %d position iterations, "
		"%d worker threads%s, leaves %s, self-collision %s, sleep under %.3f m/s for %.2f s",
		maximum_bodies, knob.collision_steps, knob.velocity_steps, knob.position_steps, knob.threads,
		knob.threads && knob.thread_core >= 0 ? " (pinned)" : "", knob.merge_leaves ? "merged" : "bodies",
		knob.self_collide ? "on" : "off", (double)knob.sleep_velocity, (double)knob.sleep_time);
	return 1;
}

void physics_jolt_destroy(void)
{
	if (!the_world)
		return;
	for (Ref<Ragdoll> &ragdoll : the_world->ragdolls)
	{
		if (ragdoll)
			ragdoll->RemoveFromPhysicsSystem();
	}
	the_world->ragdolls.clear();
	BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
	for (size_t index = 0; index < the_world->bodies.size(); index++)
	{
		if (the_world->bodies[index].IsInvalid())
			continue;
		if (the_world->added[index])
			bodies.RemoveBody(the_world->bodies[index]);
		bodies.DestroyBody(the_world->bodies[index]);
	}
	delete the_world->pool;
	delete the_world;
	the_world = nullptr;
}

unsigned long physics_jolt_generation(void)
{
	return world_generation;
}

void physics_jolt_forget_meshes(void)
{
	level_kept = nullptr;
	level_kept_key = 0;
}

int physics_jolt_exists(void)
{
	return the_world != nullptr;
}

int physics_jolt_add_mesh(float const *vertices, int vertex_count, int const *triangles, int triangle_count)
{
	if (!the_world || triangle_count <= 0)
		return -1;
	if (recording)
	{
		std::vector<unsigned char> blob(8 + 12 * (size_t)vertex_count + 12 * (size_t)triangle_count);
		std::memcpy(&blob[0], &vertex_count, 4);
		std::memcpy(&blob[4], &triangle_count, 4);
		std::memcpy(&blob[8], vertices, 12 * (size_t)vertex_count);
		std::memcpy(&blob[8 + 12 * (size_t)vertex_count], triangles, 12 * (size_t)triangle_count);
		record('M', blob.data(), (unsigned int)blob.size());
	}
	/* (a large mesh - a campaign level's structure and scenery, 78000
	triangles on 01b - made in spatial pieces of MESH_PIECE_TRIANGLES, one
	after another, under one static compound: Jolt's build of a mesh holds
	some 250 bytes a triangle at once (its sanitizing hash table, the tree's
	nodes, the packed tree), 20 MB for 01b's whole, which a real Vita in a
	campaign level - 8-15 MB of user RAM free, the C heap in pieces - did
	not have: 05a's static mesh stopped the game, Nov 6. Each piece's build
	is about 1 MB; every triangle is kept. The props and hulls remove the
	pieces' seams' edges as they do the triangles' (mEnhancedInternalEdgeRemoval)) */
	/* (the same level mesh as the last one made - the world made again
	after a revert, a death's: the props are the game state's, the level's
	mesh is not - kept, not made again: 3.2 s on the Vita for 01b's) */
	unsigned long long key = mesh_key(vertices, vertex_count, triangles, triangle_count);
	if (level_kept && key == level_kept_key)
	{
		trace("mesh: %d triangles: the level's kept from before", triangle_count);
		BodyCreationSettings body(level_kept, RVec3::sZero(), Quat::sIdentity(), EMotionType::Static, layers::STATIC);
		BodyID id = the_world->system.GetBodyInterfaceNoLock().CreateAndAddBody(body, EActivation::DontActivate);
		if (id.IsInvalid())
			return -1;
		return keep(id, true);
	}
	/* (another level mesh - a revert or a switch to another structure BSP
	of the level -: the kept one let go before this one is built, not held
	beside its build. Its world, and with it its body, is gone (a revert)
	or its body taken out (a switch); a small one - a pane - is no level's
	and keeps it: 03a's revert in the tunnel, a level
	mesh made again with the last one's 3 MB still held, had 7 MB of user
	RAM left and stopped the owner's Vita) */
	if (level_kept && key != level_kept_key && triangle_count > mesh_piece_triangles())
	{
		level_kept = nullptr;
		level_kept_key = 0;
	}
	std::vector<int> order((size_t)triangle_count);
	std::vector<std::pair<int, int>> pieces;
	for (int index = 0; index < triangle_count; index++)
		order[(size_t)index] = index;
	{
		int piece_most = mesh_piece_triangles();
		std::vector<std::pair<int, int>> stack;

		stack.push_back(std::make_pair(0, triangle_count));
		while (!stack.empty())
		{
			std::pair<int, int> range = stack.back();
			stack.pop_back();
			if (range.second - range.first <= piece_most)
			{
				pieces.push_back(range);
				continue;
			}
			/* (split at the median of the triangles' centres along the
			range's longest side) */
			float low[3] = { 1e30f, 1e30f, 1e30f }, high[3] = { -1e30f, -1e30f, -1e30f };
			for (int k = range.first; k < range.second; k++)
			{
				int const *t = &triangles[3 * order[(size_t)k]];
				for (int axis = 0; axis < 3; axis++)
				{
					float centre = vertices[3 * t[0] + axis] + vertices[3 * t[1] + axis] + vertices[3 * t[2] + axis];
					low[axis] = std::min(low[axis], centre);
					high[axis] = std::max(high[axis], centre);
				}
			}
			int axis = 0;
			for (int a = 1; a < 3; a++)
			{
				if (high[a] - low[a] > high[axis] - low[axis])
					axis = a;
			}
			int middle = range.first + (range.second - range.first) / 2;
			std::nth_element(order.begin() + range.first, order.begin() + middle, order.begin() + range.second,
				[&](int a, int b)
				{
					int const *ta = &triangles[3 * a], *tb = &triangles[3 * b];
					float ca = vertices[3 * ta[0] + axis] + vertices[3 * ta[1] + axis] + vertices[3 * ta[2] + axis];
					float cb = vertices[3 * tb[0] + axis] + vertices[3 * tb[1] + axis] + vertices[3 * tb[2] + axis];
					return ca < cb || (ca == cb && a < b);
				});
			stack.push_back(std::make_pair(middle, range.second));
			stack.push_back(std::make_pair(range.first, middle));
		}
	}
	std::vector<int> remap((size_t)vertex_count, -1);
	StaticCompoundShapeSettings compound;
	ShapeRefC whole;
	for (std::pair<int, int> const &piece : pieces)
	{
		VertexList points;
		IndexedTriangleList list;

		list.reserve((size_t)(piece.second - piece.first));
		for (int k = piece.first; k < piece.second; k++)
		{
			int const *t = &triangles[3 * order[(size_t)k]];
			int corner[3];
			for (int c = 0; c < 3; c++)
			{
				int v = t[c];
				if (v < 0 || v >= vertex_count)
					v = 0;
				if (remap[(size_t)v] < 0)
				{
					remap[(size_t)v] = (int)points.size();
					points.push_back(Float3(vertices[3 * v], vertices[3 * v + 1], vertices[3 * v + 2]));
				}
				corner[c] = remap[(size_t)v];
			}
			list.push_back(IndexedTriangle((uint32)corner[0], (uint32)corner[1], (uint32)corner[2], 0));
		}
		/* (the remap made ready for the next piece) */
		for (int k = piece.first; k < piece.second; k++)
		{
			int const *t = &triangles[3 * order[(size_t)k]];
			for (int c = 0; c < 3; c++)
				remap[(size_t)(t[c] >= 0 && t[c] < vertex_count ? t[c] : 0)] = -1;
		}
		MeshShapeSettings settings(std::move(points), std::move(list));
		Shape::ShapeResult shape = settings.Create();
		if (shape.HasError())
		{
			/* (a piece all of degenerate triangles has none to keep) */
			trace("mesh: %s", shape.GetError().c_str());
			continue;
		}
		if (pieces.size() == 1)
			whole = shape.Get();
		else
			compound.AddShape(Vec3::sZero(), Quat::sIdentity(), shape.Get());
	}
	if (pieces.size() > 1)
	{
		if (compound.mSubShapes.empty())
			return -1;
		if (compound.mSubShapes.size() == 1)
			whole = compound.mSubShapes[0].mShapePtr;
		else
		{
			Shape::ShapeResult shape = compound.Create();
			if (shape.HasError())
			{
				trace("mesh: %s", shape.GetError().c_str());
				return -1;
			}
			whole = shape.Get();
		}
		trace("mesh: %d triangles made in %d pieces of %d at most", triangle_count, (int)compound.mSubShapes.size(),
				mesh_piece_triangles());
	}
	if (!whole)
		return -1;
	/* (a level's, in pieces: kept for the next world of this map) */
	if (pieces.size() > 1)
	{
		level_kept = whole;
		level_kept_key = key;
	}
	BodyCreationSettings body(whole, RVec3::sZero(), Quat::sIdentity(), EMotionType::Static, layers::STATIC);
	BodyID id = the_world->system.GetBodyInterfaceNoLock().CreateAndAddBody(body, EActivation::DontActivate);
	if (id.IsInvalid())
		return -1;
	return keep(id, true);
}

int physics_jolt_add_proxy_mesh(float const *vertices, int vertex_count, int const *triangles, int triangle_count,
	float const position[3], float const rotation[4])
{
	if (!the_world || triangle_count <= 0)
		return -1;
	VertexList points;
	IndexedTriangleList list;

	points.reserve(vertex_count);
	for (int index = 0; index < vertex_count; index++)
		points.push_back(Float3(vertices[3 * index], vertices[3 * index + 1], vertices[3 * index + 2]));
	list.reserve(triangle_count);
	for (int index = 0; index < triangle_count; index++)
		list.push_back(IndexedTriangle(triangles[3 * index], triangles[3 * index + 1], triangles[3 * index + 2], 0));
	MeshShapeSettings settings(std::move(points), std::move(list));
	Shape::ShapeResult shape = settings.Create();
	if (shape.HasError())
	{
		trace("proxy mesh: %s", shape.GetError().c_str());
		return -1;
	}
	BodyCreationSettings body(shape.Get(), RVec3(vec(position)), quat(rotation), EMotionType::Kinematic, layers::PROXY);
	/* (a mesh has no mass of its own) */
	body.mOverrideMassProperties = EOverrideMassProperties::MassAndInertiaProvided;
	body.mMassPropertiesOverride.mMass = 1.f;
	body.mMassPropertiesOverride.mInertia = Mat44::sIdentity();
	body.mCollideKinematicVsNonDynamic = false;
	BodyID id = the_world->system.GetBodyInterfaceNoLock().CreateAndAddBody(body, EActivation::DontActivate);
	if (id.IsInvalid())
		return -1;
	return keep(id, true);
}

int physics_jolt_add_body(struct physics_jolt_body_desc const *desc)
{
	if (!the_world)
		return -1;
	RefConst<Shape> shape;
	if (desc->point_count >= 4)
	{
		Array<Vec3> points;
		for (int index = 0; index < desc->point_count; index++)
			points.push_back(vec(desc->points + 3 * index));
		ConvexHullShapeSettings settings(points, desc->convex_radius);
		Shape::ShapeResult result = settings.Create();
		if (result.HasError())
		{
			trace("hull: %s", result.GetError().c_str());
			return -1;
		}
		shape = result.Get();
	}
	else if (desc->radius > 0.f && desc->half_height > 0.f)
	{
		Quat turn = Quat::sIdentity();
		RefConst<Shape> inner;
		if (desc->cylinder_axis >= 0)
		{
			/* (Jolt's cylinder stands along Y) */
			if (desc->cylinder_axis == 0)
				turn = Quat::sRotation(Vec3::sAxisZ(), -0.5f * JPH_PI);
			else if (desc->cylinder_axis == 2)
				turn = Quat::sRotation(Vec3::sAxisX(), 0.5f * JPH_PI);
			inner = new CylinderShape(desc->half_height, desc->radius,
				desc->convex_radius < desc->radius ? desc->convex_radius : 0.5f * desc->radius);
		}
		else
		{
			/* (a capsule upright: along Z, the game's up) */
			turn = Quat::sRotation(Vec3::sAxisX(), 0.5f * JPH_PI);
			inner = new CapsuleShape(desc->half_height, desc->radius);
		}
		shape = new RotatedTranslatedShape(vec(desc->centre), turn, inner);
	}
	else
	{
		trace("no shape: %d points, radius %g, half height %g", desc->point_count, desc->radius, desc->half_height);
		return -1;
	}
	EMotionType motion = desc->motion == PHYSICS_JOLT_DYNAMIC ? EMotionType::Dynamic :
		desc->motion == PHYSICS_JOLT_KINEMATIC || desc->motion == PHYSICS_JOLT_PROXY ? EMotionType::Kinematic : EMotionType::Static;
	ObjectLayer layer = desc->motion == PHYSICS_JOLT_DYNAMIC ? layers::MOVING :
		desc->motion == PHYSICS_JOLT_KINEMATIC ? layers::UNIT : desc->motion == PHYSICS_JOLT_PROXY ? layers::PROXY : layers::STATIC;
	BodyCreationSettings body(shape, RVec3(vec(desc->position)), quat(desc->rotation), motion, layer);
	body.mFriction = desc->friction;
	body.mRestitution = desc->restitution;
	body.mLinearDamping = desc->linear_damping;
	body.mAngularDamping = desc->angular_damping;
	if (desc->motion == PHYSICS_JOLT_DYNAMIC)
	{
		body.mMotionQuality = EMotionQuality::LinearCast;
		if (desc->mass > 0.f)
		{
			body.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
			body.mMassPropertiesOverride.mMass = desc->mass;
		}
	}
	if (desc->motion == PHYSICS_JOLT_KINEMATIC)
		body.mCollideKinematicVsNonDynamic = false;
	BodyID id = the_world->system.GetBodyInterfaceNoLock().CreateAndAddBody(body,
		desc->start_active ? EActivation::Activate : EActivation::DontActivate);
	if (id.IsInvalid())
	{
		trace("no body (%d of at most %d)", (int)the_world->system.GetNumBodies(), (int)the_world->system.GetMaxBodies());
		return -1;
	}
	return keep(id, true);
}

int physics_jolt_add_hull(struct physics_jolt_hull_desc const *desc)
{
	if (!the_world || desc->shape_count < 1 || desc->shape_count > PHYSICS_JOLT_HULL_SHAPES)
		return -1;
	StaticCompoundShapeSettings compound;
	for (int shape = 0; shape < desc->shape_count; shape++)
	{
		Array<Vec3> points;
		for (int index = 0; index < desc->count[shape]; index++)
			points.push_back(vec(desc->vertices + 3 * (desc->first[shape] + index)));
		ConvexHullShapeSettings settings(points, desc->convex_radius);
		Shape::ShapeResult result = settings.Create();
		if (result.HasError())
		{
			trace("hull shape %d: %s", shape, result.GetError().c_str());
			return -1;
		}
		compound.AddShape(Vec3::sZero(), Quat::sIdentity(), result.Get());
	}
	Shape::ShapeResult whole = compound.Create();
	if (whole.HasError())
	{
		trace("hull: %s", whole.GetError().c_str());
		return -1;
	}
	/* (Halo 2's centre of mass: the shapes' own moved to it, the body's
	origin - the object's position - where it was) */
	OffsetCenterOfMassShapeSettings offset(vec(desc->centre) - whole.Get()->GetCenterOfMass(), whole.Get());
	Shape::ShapeResult shape = offset.Create();
	if (shape.HasError())
	{
		trace("hull centre: %s", shape.GetError().c_str());
		return -1;
	}
	BodyCreationSettings body(shape.Get(), RVec3(vec(desc->position)), quat(desc->rotation), EMotionType::Dynamic, layers::MOVING);
	body.mFriction = desc->friction;
	body.mRestitution = desc->restitution;
	body.mLinearDamping = desc->linear_damping;
	body.mAngularDamping = desc->angular_damping;
	body.mGravityFactor = desc->gravity_factor;
	body.mMotionQuality = EMotionQuality::LinearCast;
	body.mAllowSleeping = false;
	body.mEnhancedInternalEdgeRemoval = true;
	body.mUserData = (uint64)(desc->slot + 1);
	body.mOverrideMassProperties = EOverrideMassProperties::MassAndInertiaProvided;
	body.mMassPropertiesOverride.mMass = desc->mass;
	{
		float const *i = desc->inertia;
		Mat44 inertia = Mat44::sIdentity();

		inertia.SetColumn3(0, Vec3(i[0], i[3], i[6]));
		inertia.SetColumn3(1, Vec3(i[1], i[4], i[7]));
		inertia.SetColumn3(2, Vec3(i[2], i[5], i[8]));
		body.mMassPropertiesOverride.mInertia = inertia;
	}
	BodyID id = the_world->system.GetBodyInterfaceNoLock().CreateAndAddBody(body, EActivation::Activate);
	if (id.IsInvalid())
	{
		trace("no hull body (%d of at most %d)", (int)the_world->system.GetNumBodies(), (int)the_world->system.GetMaxBodies());
		return -1;
	}
	return keep(id, true);
}

int physics_jolt_add_prop(struct physics_jolt_prop_desc const *desc)
{
	if (!the_world || desc->shape_count < 1 || !(desc->mass > 0.f))
		return -1;
	StaticCompoundShapeSettings compound;
	RefConst<Shape> single;
	Vec3 single_at = Vec3::sZero();
	Quat single_turn = Quat::sIdentity();
	for (int index = 0; index < desc->shape_count; index++)
	{
		physics_jolt_shape const *in = &desc->shapes[index];
		RefConst<PhysicsMaterial> material = new prop_material(in->friction, in->restitution);
		RefConst<Shape> shape;
		Vec3 at = Vec3::sZero();
		Quat turn = Quat::sIdentity();
		switch (in->type)
		{
		case PHYSICS_JOLT_SHAPE_SPHERE:
			if (!(in->radius > 0.f))
				continue;
			shape = new SphereShape(in->radius, material);
			at = vec(in->a);
			break;
		case PHYSICS_JOLT_SHAPE_PILL:
		{
			Vec3 a = vec(in->a), b = vec(in->b), axis = b - a;
			float length = axis.Length();
			if (!(in->radius > 0.f))
				continue;
			if (length < 1.0e-4f)
			{
				shape = new SphereShape(in->radius, material);
				at = 0.5f * (a + b);
				break;
			}
			/* (Jolt's capsule stands along Y) */
			shape = new CapsuleShape(0.5f * length, in->radius, material);
			at = 0.5f * (a + b);
			turn = Quat::sFromTo(Vec3::sAxisY(), axis / length);
			break;
		}
		case PHYSICS_JOLT_SHAPE_BOX:
		{
			/* (Havok's box its half extents, its radius about them: Jolt's
			its outside, rounded inside by the radius - the same solid) */
			Vec3 half = vec(in->half) + Vec3::sReplicate(in->radius);
			float least = half.ReduceMin();
			if (!(least > 0.f))
				continue;
			float rounding = in->radius > 0.f ? in->radius : std::min(cDefaultConvexRadius, 0.5f * least);
			shape = new BoxShape(half, std::min(rounding, 0.5f * least), material);
			at = vec(in->centre);
			turn = quat(in->rotation);
			break;
		}
		case PHYSICS_JOLT_SHAPE_HULL:
		{
			if (in->point_count < 4)
				continue;
			Array<Vec3> points;
			for (int k = 0; k < in->point_count; k++)
				points.push_back(vec(in->points + 3 * k));
			/* (the points are the hull's outside; Havok's radius, when there is
			one, already put out from them by the caller) */
			ConvexHullShapeSettings settings(points, in->radius > 0.f ? in->radius : 0.02f, material);
			Shape::ShapeResult result = settings.Create();
			if (result.HasError())
			{
				trace("prop hull: %s", result.GetError().c_str());
				continue;
			}
			shape = result.Get();
			break;
		}
		default:
			continue;
		}
		props.shapes++;
		if (desc->shape_count == 1)
		{
			single = shape;
			single_at = at;
			single_turn = turn;
		}
		else
			compound.AddShape(at, turn, shape);
	}
	RefConst<Shape> whole;
	if (single)
	{
		if (single_at.IsNearZero(1.0e-12f) && single_turn.IsClose(Quat::sIdentity()))
			whole = single;
		else
			whole = new RotatedTranslatedShape(single_at, single_turn, single);
	}
	else
	{
		if (compound.mSubShapes.empty())
			return -1;
		Shape::ShapeResult result = compound.Create();
		if (result.HasError())
		{
			trace("prop compound: %s", result.GetError().c_str());
			return -1;
		}
		whole = result.Get();
	}
	/* (Halo 2's centre of mass) */
	OffsetCenterOfMassShapeSettings offset(vec(desc->centre) - whole->GetCenterOfMass(), whole);
	Shape::ShapeResult shape = offset.Create();
	if (shape.HasError())
	{
		trace("prop centre: %s", shape.GetError().c_str());
		return -1;
	}
	BodyCreationSettings body(shape.Get(), RVec3(vec(desc->position)), quat(desc->rotation), EMotionType::Dynamic, layers::MOVING);
	/* (the body's own: what a contact the listener does not see takes) */
	body.mFriction = desc->shapes[0].friction;
	body.mRestitution = desc->shapes[0].restitution;
	body.mLinearDamping = desc->linear_damping;
	body.mAngularDamping = desc->angular_damping;
	body.mMotionQuality = EMotionQuality::LinearCast;
	body.mEnhancedInternalEdgeRemoval = true;
	body.mUserData = PROP_BODY;
	body.mOverrideMassProperties = EOverrideMassProperties::MassAndInertiaProvided;
	body.mMassPropertiesOverride.mMass = desc->mass;
	{
		float const *i = desc->inertia;
		Mat44 inertia = Mat44::sIdentity();

		inertia.SetColumn3(0, Vec3(i[0], i[3], i[6]));
		inertia.SetColumn3(1, Vec3(i[1], i[4], i[7]));
		inertia.SetColumn3(2, Vec3(i[2], i[5], i[8]));
		/* (no tensor in the tag: the shapes' own at Halo 2's mass) */
		if (!(i[0] > 0.f && i[4] > 0.f && i[8] > 0.f))
		{
			MassProperties own = shape.Get()->GetMassProperties();
			own.ScaleToMass(desc->mass);
			inertia = own.mInertia;
		}
		body.mMassPropertiesOverride.mInertia = inertia;
	}
	BodyID id = the_world->system.GetBodyInterfaceNoLock().CreateAndAddBody(body, EActivation::DontActivate);
	if (id.IsInvalid())
	{
		trace("no prop body (%d of at most %d)", (int)the_world->system.GetNumBodies(), (int)the_world->system.GetMaxBodies());
		return -1;
	}
	props.bodies++;
	return keep(id, true);
}

void physics_jolt_prop_material(float friction, float restitution)
{
	props.level_friction = friction;
	props.level_restitution = restitution;
}

void physics_jolt_hull_material(float friction, float restitution)
{
	hull.level_friction = friction;
	hull.level_restitution = restitution;
}

void physics_jolt_add_angular_impulse(int body, float const impulse[3])
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterfaceNoLock().AddAngularImpulse(id, vec(impulse));
}

float physics_jolt_ray(float const origin[3], float const direction[3])
{
	if (!the_world)
		return -1.f;
	RRayCast ray { RVec3(vec(origin)), vec(direction) };
	RayCastResult hit;
	return the_world->system.GetNarrowPhaseQuery().CastRay(ray, hit) ? hit.mFraction : -1.f;
}

int physics_jolt_take_contacts(struct physics_jolt_contact *contacts, int most)
{
	int count = hull.count < (int)(sizeof(hull.contacts) / sizeof(hull.contacts[0])) ? hull.count :
		(int)(sizeof(hull.contacts) / sizeof(hull.contacts[0]));

	if (count > most)
		count = most;
	memcpy(contacts, hull.contacts, sizeof(contacts[0]) * (size_t)count);
	return count;
}

int physics_jolt_hull_touching(int slot)
{
	return slot >= 0 && slot < PHYSICS_JOLT_HULLS && (hull.touching[slot >> 5] >> (slot & 31)) & 1;
}

void physics_jolt_remove_body(int body)
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
	if (the_world->added[body])
		bodies.RemoveBody(id);
	bodies.DestroyBody(id);
	the_world->bodies[body] = BodyID();
	the_world->added[body] = false;
}

void physics_jolt_optimize(void)
{
	if (the_world)
		the_world->system.OptimizeBroadPhase();
}

void physics_jolt_set_transform(int body, float const position[3], float const rotation[4], int activate)
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterfaceNoLock().SetPositionAndRotation(id, RVec3(vec(position)), quat(rotation),
			activate ? EActivation::Activate : EActivation::DontActivate);
}

void physics_jolt_move_kinematic(int body, float const position[3], float const rotation[4], float dt)
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
	RVec3 to(vec(position));
	Quat turn = quat(rotation);
	/* (a parked vehicle - within 2 mm and about a tenth of a degree of
	where its body is, the game's own settling -: left where it is, so it
	sleeps; a kinematic body moved each tick stays awake, and one awake body
	costs a whole step's work) */
	RVec3 at;
	Quat was;
	bodies.GetPositionAndRotation(id, at, was);
	if (Vec3(at - to).LengthSq() < 0.002f * 0.002f && was.IsClose(turn, 1e-6f))
	{
		if (bodies.IsActive(id))
			bodies.SetLinearAndAngularVelocity(id, Vec3::sZero(), Vec3::sZero());
		return;
	}
	bodies.MoveKinematic(id, to, turn, dt);
}

void physics_jolt_get_transform(int body, float position[3], float rotation[4])
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	RVec3 p;
	Quat q;
	the_world->system.GetBodyInterfaceNoLock().GetPositionAndRotation(id, p, q);
	position[0] = (float)p.GetX();
	position[1] = (float)p.GetY();
	position[2] = (float)p.GetZ();
	rotation[0] = q.GetX();
	rotation[1] = q.GetY();
	rotation[2] = q.GetZ();
	rotation[3] = q.GetW();
}

void physics_jolt_get_velocity(int body, float linear[3], float angular[3])
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	Vec3 l, a;
	the_world->system.GetBodyInterfaceNoLock().GetLinearAndAngularVelocity(id, l, a);
	if (linear)
		l.StoreFloat3((Float3 *)linear);
	if (angular)
		a.StoreFloat3((Float3 *)angular);
}

void physics_jolt_set_velocity(int body, float const linear[3], float const angular[3])
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterfaceNoLock().SetLinearAndAngularVelocity(id, vec(linear), vec(angular));
}

void physics_jolt_add_impulse(int body, float const impulse[3], float const point[3])
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	if (point)
		the_world->system.GetBodyInterfaceNoLock().AddImpulse(id, vec(impulse), RVec3(vec(point)));
	else
		the_world->system.GetBodyInterfaceNoLock().AddImpulse(id, vec(impulse));
}

float physics_jolt_mass(int body)
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return 0.f;
	BodyLockRead lock(the_world->system.GetBodyLockInterface(), id);
	if (!lock.Succeeded() || !lock.GetBody().IsDynamic())
		return 0.f;
	return 1.f / lock.GetBody().GetMotionProperties()->GetInverseMass();
}

void physics_jolt_activate(int body)
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterfaceNoLock().ActivateBody(id);
}

void physics_jolt_deactivate(int body)
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterfaceNoLock().DeactivateBody(id);
}

int physics_jolt_active(int body)
{
	BodyID id = body_id(body);
	return !id.IsInvalid() && the_world->system.GetBodyInterfaceNoLock().IsActive(id);
}

void physics_jolt_set_enabled(int body, int enabled)
{
	BodyID id = body_id(body);
	if (id.IsInvalid() || (bool)enabled == the_world->added[body])
		return;
	if (enabled)
		the_world->system.GetBodyInterfaceNoLock().AddBody(id, EActivation::DontActivate);
	else
		the_world->system.GetBodyInterfaceNoLock().RemoveBody(id);
	the_world->added[body] = enabled != 0;
}

void physics_jolt_step(float dt, int collision_steps)
{
	if (!the_world)
		return;
	if (collision_steps <= 0)
		collision_steps = knob.collision_steps;
	hull.count = 0;
	hull.touching[0] = hull.touching[1] = 0;
	int active = (int)the_world->system.GetNumActiveBodies(EBodyType::RigidBody);
	bool ragdolls_only = true;
	{
		/* (the awake bodies by layer: the props, the units, the ragdolls) */
		const BodyID *ids = the_world->system.GetActiveBodiesUnsafe(EBodyType::RigidBody);
		BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
		for (int index = 0; index < active; index++)
		{
			ObjectLayer layer = bodies.GetObjectLayer(ids[index]);
			if (layer < layers::COUNT)
				window.active_layer[layer]++;
			if (layer != layers::RAGDOLL)
				ragdolls_only = false;
		}
	}
	if (ragdolls_only && active > 0)
		window.ragdoll_only_steps++;
	/* (perf/h2-tick-gap) no body awake: nothing a step could move. Jolt's
	update then only runs its job system and the broad phase's upkeep (on
	the dev Vita 0.17-0.19 ms every quiet tick, 0.003 on a PC), and leaves
	every body as it is - a body added, moved or given a velocity asleep
	stays asleep until something activates it, in the update or not; a
	contact only ends on an awake body's step. So the step is left out
	(HALO_JOLT_IDLE_STEP=1 runs it as before; HALO_JOLT_HASH shows the
	state the same either way). The hulls' notes are cleared above as
	for any step, the counters count it */
	static int idle_step = -1;
	if (idle_step < 0)
		idle_step = getenv("HALO_JOLT_IDLE_STEP") && atoi(getenv("HALO_JOLT_IDLE_STEP"));
	if (active == 0 && !idle_step)
	{
		window.idle_steps++;
		window.steps++;
		the_world->steps++;
		if (jolt_hash_on < 0)
			jolt_hash_on = getenv("HALO_JOLT_HASH") && atoi(getenv("HALO_JOLT_HASH"));
		if (jolt_hash_on)
			jolt_hash_step();
		return;
	}
	/* (tests: a run begun with workers stops using them at "@set
	HALO_JOLT_THREADS 0" and uses them again at a nonzero value - the whole
	frame's A/B within one run; the workers are made only with the world) */
	static unsigned long threads_seen = ~0UL;
	static bool threads_wanted = true;
	if (threads_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_JOLT_THREADS");

		threads_seen = halo_settings_generation;
		threads_wanted = !setting || atoi(setting) != 0;
	}
	bool threaded = the_world->pool && threads_wanted;
	/* (perf/cairo-30fps-2) HALO_JOLT_AB=1: the steps made on the workers and
	on the tick alone in turn (the simulation the same either way, above),
	each way timed - the workers' worth on this machine, in one run */
	static int jolt_ab = -1;
	static unsigned long ab_steps, ab_count[2];
	static unsigned long long ab_us[2];
	if (jolt_ab < 0)
		jolt_ab = getenv("HALO_JOLT_AB") && atoi(getenv("HALO_JOLT_AB"));
	if (jolt_ab > 0 && the_world->pool)
		threaded = (ab_steps++ & 1) != 0;
	if (threaded)
		window.threaded_steps++;
	auto started = std::chrono::steady_clock::now();
	the_world->system.Update(dt, collision_steps, &the_world->temporary,
		threaded ? (JobSystem *)the_world->pool : (JobSystem *)&the_world->jobs);
	unsigned long long us = (unsigned long long)std::chrono::duration_cast<std::chrono::microseconds>(
		std::chrono::steady_clock::now() - started).count();
	if (threaded && hull.count > 1)
	{
		/* (HALO_JOLT_THREADS: the workers note the hulls' new contacts in the
		order they find them, which is not the one thread's: put in one order
		of their own (Jolt's simulation itself is the same with any number of
		threads). h2_jolt_hull.c keeps of them the greatest closing speeds -
		the same whatever their order - and with them the other hull met
		fastest, which on an exact tie is the first: a hull met by two other
		hulls in one step is counted, the one case the order could change) */
		int count = hull.count < (int)(sizeof(hull.contacts) / sizeof(hull.contacts[0])) ? hull.count :
			(int)(sizeof(hull.contacts) / sizeof(hull.contacts[0]));
		bool order_matters = false;

		if (hull.count > count)
			window.overflow_steps++;
		std::sort(hull.contacts, hull.contacts + count, [](const physics_jolt_contact &a, const physics_jolt_contact &b)
		{
			if (a.slot != b.slot)
				return a.slot < b.slot;
			if (a.other != b.other)
				return a.other < b.other;
			return std::memcmp(&a.speed, &b.speed, sizeof(physics_jolt_contact) - offsetof(physics_jolt_contact, speed)) < 0;
		});
		for (int index = 1; index < count && !order_matters; index++)
			for (int earlier = index - 1; earlier >= 0 && hull.contacts[earlier].slot == hull.contacts[index].slot; earlier--)
				if (hull.contacts[earlier].other >= 0 && hull.contacts[index].other >= 0 &&
					hull.contacts[earlier].other != hull.contacts[index].other)
					order_matters = true;
		if (order_matters)
			window.order_steps++;
	}
	if (jolt_ab > 0 && the_world->pool)
	{
		ab_us[threaded ? 1 : 0] += us;
		ab_count[threaded ? 1 : 0]++;
		if (ab_steps % 600 == 0)
			platform_log("jolt A/B: one thread %.3f ms a step (%lu), workers %.3f ms (%lu)",
				ab_count[0] ? (double)ab_us[0] / 1000.0 / (double)ab_count[0] : 0.0, ab_count[0],
				ab_count[1] ? (double)ab_us[1] / 1000.0 / (double)ab_count[1] : 0.0, ab_count[1]);
	}
	the_world->step_us += us;
	the_world->steps++;
	window.us += us;
	if (us > window.max_us)
		window.max_us = us;
	window.steps++;
	window.active_sum += (unsigned long long)active;
	if (active > window.active_max)
		window.active_max = active;
	if (jolt_hash_on < 0)
		jolt_hash_on = getenv("HALO_JOLT_HASH") && atoi(getenv("HALO_JOLT_HASH"));
	if (jolt_hash_on)
		jolt_hash_step();
	int ragdolls = 0;
	for (Ref<Ragdoll> &ragdoll : the_world->ragdolls)
		ragdolls += ragdoll != nullptr;
	if (ragdolls > window.ragdolls_max)
		window.ragdolls_max = ragdolls;
}

/* (frame_timing.c, each HALO_FRAME_TIMING line: Jolt's step since the last) */
void halo_jolt_timing_report(void)
{
	if (!the_world)
		return;
	if (!window.steps)
	{
		platform_log("jolt-timing: no steps | bodies %d, %d active", (int)the_world->system.GetNumBodies(),
			(int)the_world->system.GetNumActiveBodies(EBodyType::RigidBody));
		return;
	}
	platform_log("jolt-timing: %lu steps, %.3f ms a step (max %.3f) | bodies %d, active %.1f on average (most %d: "
		"props %.1f, units %.1f, ragdoll parts %.1f) | ragdolls most %d | heap %.2f MB (peak %.2f) | %d collision steps, "
		"%d+%d iterations",
		window.steps, (double)window.us / 1000.0 / (double)window.steps, (double)window.max_us / 1000.0,
		(int)the_world->system.GetNumBodies(), (double)window.active_sum / (double)window.steps, window.active_max,
		(double)window.active_layer[layers::MOVING] / (double)window.steps,
		(double)window.active_layer[layers::UNIT] / (double)window.steps,
		(double)window.active_layer[layers::RAGDOLL] / (double)window.steps,
		window.ragdolls_max, (double)memory.now / 1048576.0, (double)memory.peak / 1048576.0, knob.collision_steps,
		knob.velocity_steps, knob.position_steps);
	platform_log("jolt-steps: %lu of %lu with only ragdoll parts awake, %lu idle (no body awake, not run) | %d worker threads, %lu steps on them (hull contacts whose order could "
		"matter %lu, past the room %lu) | state hash %016llx (%lu steps)",
		window.ragdoll_only_steps, window.steps, window.idle_steps, knob.threads, window.threaded_steps, window.order_steps, window.overflow_steps,
		jolt_hash_on > 0 ? jolt_state_hash : 0ULL,
		(unsigned long)the_world->steps);
	window = step_window();
}

/* ---------- ragdolls

(HALO_JOLT_MERGE_LEAVES, on by default: a leaf sphere - a hand, a foot, a toe -
is no body of its own but a second shape on its parent's, moved with it; the
game still asks for every part, so each keeps its place on its body) */

static Vec3 perpendicular(Vec3 v)
{
	Vec3 other = fabsf(v.GetZ()) < 0.9f ? Vec3::sAxisZ() : Vec3::sAxisX();
	return v.Cross(other).Normalized();
}

static Ragdoll *ragdoll_get(int ragdoll)
{
	if (!the_world || ragdoll < 0 || ragdoll >= (int)the_world->ragdolls.size())
		return nullptr;
	return the_world->ragdolls[ragdoll].GetPtr();
}

static ragdoll_map const *ragdoll_map_get(int ragdoll, int part)
{
	if (!ragdoll_get(ragdoll) || part < 0 || part >= (int)the_world->ragdoll_maps[ragdoll].size())
		return nullptr;
	return &the_world->ragdoll_maps[ragdoll][part];
}

int physics_jolt_ragdoll_create(struct physics_jolt_ragdoll_part const *parts, int count,
	struct physics_jolt_ragdoll_tuning const *tuning)
{
	if (!the_world || count <= 0)
		return -1;
	if (recording)
	{
		std::vector<unsigned char> blob(4 + sizeof(*tuning) + sizeof(*parts) * (size_t)count);
		std::memcpy(&blob[0], &count, 4);
		std::memcpy(&blob[4], tuning, sizeof(*tuning));
		std::memcpy(&blob[4 + sizeof(*tuning)], parts, sizeof(*parts) * (size_t)count);
		record('R', blob.data(), (unsigned int)blob.size());
	}
	/* (the parts that are bodies, and each part's body) */
	std::vector<ragdoll_map> map(count);
	std::vector<int> kept;
	std::vector<bool> has_child(count, false);
	for (int index = 0; index < count; index++)
	{
		if (parts[index].parent >= index)
			return -1;
		if (parts[index].parent >= 0)
			has_child[parts[index].parent] = true;
	}
	for (int index = 0; index < count; index++)
	{
		struct physics_jolt_ragdoll_part const *in = &parts[index];

		if (knob.merge_leaves && in->parent >= 0 && !has_child[index] && !in->capsule &&
			map[in->parent].body >= 0 && !map[in->parent].merged)
		{
			map[index].body = map[in->parent].body;
			(vec(in->position) - vec(parts[in->parent].position)).StoreFloat3(&map[index].offset);
			map[index].merged = true;
			continue;
		}
		map[index].body = (int)kept.size();
		kept.push_back(index);
	}
	int bodies_count = (int)kept.size();
	Ref<Skeleton> skeleton = new Skeleton;
	Ref<RagdollSettings> settings = new RagdollSettings;
	char name[16];

	for (int body = 0; body < bodies_count; body++)
	{
		int parent = parts[kept[body]].parent;
		snprintf(name, sizeof(name), "p%d", body);
		skeleton->AddJoint(name, parent >= 0 ? map[parent].body : -1);
	}
	settings->mSkeleton = skeleton;
	settings->mParts.resize(bodies_count);
	for (int body = 0; body < bodies_count; body++)
	{
		int index = kept[body];
		struct physics_jolt_ragdoll_part const *in = &parts[index];
		RagdollSettings::Part &part = settings->mParts[body];
		Vec3 origin = vec(in->position);
		RefConst<Shape> shape;
		float mass = in->mass > 0.f ? in->mass : 1.f;

		if (in->capsule)
		{
			Vec3 along = vec(in->end) - origin;
			float length = along.Length();
			float half = length * 0.5f - in->radius * tuning->capsule_inset;

			if (half < 0.005f)
				half = 0.005f;
			shape = new RotatedTranslatedShape(along * 0.5f, Quat::sFromTo(Vec3::sAxisY(), along / length),
				new CapsuleShape(half, in->radius));
		}
		else
			shape = new SphereShape(in->radius);
		/* (its merged leaves: their spheres on its shape, their mass on its) */
		{
			StaticCompoundShapeSettings compound;
			int leaves = 0;

			for (int other = index + 1; other < count; other++)
			{
				if (!map[other].merged || map[other].body != body)
					continue;
				if (!leaves)
					compound.AddShape(Vec3::sZero(), Quat::sIdentity(), shape);
				compound.AddShape(Vec3(map[other].offset), Quat::sIdentity(), new SphereShape(parts[other].radius));
				mass += parts[other].mass > 0.f ? parts[other].mass : 1.f;
				leaves++;
			}
			if (leaves)
			{
				Shape::ShapeResult result = compound.Create();
				if (result.HasError())
				{
					trace("ragdoll compound: %s", result.GetError().c_str());
					return -1;
				}
				shape = result.Get();
			}
		}
		part.SetShape(shape);
		part.mPosition = RVec3(origin);
		part.mRotation = Quat::sIdentity();
		part.mMotionType = EMotionType::Dynamic;
		part.mObjectLayer = layers::RAGDOLL;
		part.mFriction = tuning->friction;
		part.mRestitution = 0.f;
		part.mLinearDamping = tuning->linear_damping;
		part.mAngularDamping = tuning->angular_damping;
		part.mMotionQuality = tuning->linear_cast && (knob.ragdoll_linear_cast == 2 ||
			(knob.ragdoll_linear_cast == 1 && (in->parent < 0 || parts[in->parent].parent < 0))) ?
			EMotionQuality::LinearCast : EMotionQuality::Discrete;
		part.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
		part.mMassPropertiesOverride.mMass = mass;
		if (in->parent < 0)
			continue;
		Vec3 pivot = origin;
		if (in->hinge)
		{
			Ref<HingeConstraintSettings> hinge = new HingeConstraintSettings;
			Vec3 axis = vec(in->axis).Normalized();
			Vec3 above = vec(in->reference).Normalized();
			Vec3 below = vec(in->direction).Normalized();
			Vec3 n1 = (above - axis * axis.Dot(above));
			Vec3 n2 = (below - axis * axis.Dot(below));

			n1 = n1.LengthSq() > 1e-6f ? n1.Normalized() : perpendicular(axis);
			n2 = n2.LengthSq() > 1e-6f ? n2.Normalized() : n1;
			hinge->mPoint1 = hinge->mPoint2 = RVec3(pivot);
			hinge->mHingeAxis1 = hinge->mHingeAxis2 = axis;
			hinge->mNormalAxis1 = n1;
			hinge->mNormalAxis2 = n2;
			hinge->mLimitsMin = in->minimum < 0.f ? in->minimum : 0.f;
			hinge->mLimitsMax = in->maximum > 0.f ? in->maximum : 0.f;
			hinge->mMaxFrictionTorque = tuning->joint_friction;
			part.mToParent = hinge;
		}
		else
		{
			Ref<SwingTwistConstraintSettings> joint = new SwingTwistConstraintSettings;
			/* (the cone about the bone's way in the model's default pose,
			carried by the part above; the bone's way at the death) */
			Vec3 t1 = vec(in->reference).Normalized();
			Vec3 t2 = vec(in->direction).Normalized();
			Vec3 plane2 = perpendicular(t2);
			Vec3 plane1 = (Quat::sFromTo(t2, t1) * plane2).Normalized();

			joint->mPosition1 = joint->mPosition2 = RVec3(pivot);
			joint->mTwistAxis1 = t1;
			joint->mTwistAxis2 = t2;
			joint->mPlaneAxis1 = plane1;
			joint->mPlaneAxis2 = plane2;
			joint->mNormalHalfConeAngle = in->maximum;
			joint->mPlaneHalfConeAngle = in->maximum;
			joint->mTwistMinAngle = -in->twist;
			joint->mTwistMaxAngle = in->twist;
			joint->mMaxFrictionTorque = tuning->joint_friction;
			part.mToParent = joint;
		}
	}
	settings->Stabilize();
	{
		Array<Mat44> joints(bodies_count);
		for (int body = 0; body < bodies_count; body++)
			joints[body] = Mat44::sTranslation(vec(parts[kept[body]].position));
		settings->DisableParentChildCollisions(joints.data(), tuning->separation);
	}
	/* (HALO_JOLT_SELF_COLLIDE=0: a ragdoll's parts never meet each other) */
	if (!knob.self_collide && bodies_count > 0)
	{
		GroupFilterTable *table = const_cast<GroupFilterTable *>(
			static_cast<GroupFilterTable const *>(settings->mParts[0].mCollisionGroup.GetGroupFilter()));
		if (table)
		{
			for (int a = 0; a < bodies_count; a++)
				for (int b = a + 1; b < bodies_count; b++)
					table->DisableCollision(a, b);
		}
	}
	settings->CalculateBodyIndexToConstraintIndex();
	settings->CalculateConstraintIndexToBodyIdxPair();
	Ref<Ragdoll> ragdoll = settings->CreateRagdoll(++the_world->ragdoll_groups, 0, &the_world->system);
	if (!ragdoll)
		return -1;
	ragdoll->AddToPhysicsSystem(EActivation::Activate);
	BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
	for (int body = 0; body < bodies_count; body++)
		bodies.SetLinearVelocity(ragdoll->GetBodyID(body), vec(parts[kept[body]].velocity));
	for (size_t slot = 0; slot < the_world->ragdolls.size(); slot++)
	{
		if (!the_world->ragdolls[slot])
		{
			the_world->ragdolls[slot] = ragdoll;
			the_world->ragdoll_maps[slot] = std::move(map);
			return (int)slot;
		}
	}
	the_world->ragdolls.push_back(ragdoll);
	the_world->ragdoll_maps.push_back(std::move(map));
	the_world->rig_joints.emplace_back();
	return (int)the_world->ragdolls.size() - 1;
}

/* ---------- a character's rigid ragdoll */

static Quat quat_of_row(float const *q) { return Quat(q[0], q[1], q[2], q[3]).Normalized(); }

static inline float pin_angle(float value)
{
	const float most = 3.05f;
	return value > most ? most : (value < -most ? -most : value);
}

int physics_jolt_rig_create(struct physics_jolt_rig_body const *in, int count)
{
	if (!the_world || count <= 0)
		return -1;
	Ref<Skeleton> skeleton = new Skeleton;
	Ref<RagdollSettings> settings = new RagdollSettings;
	char name[16];

	for (int body = 0; body < count; body++)
	{
		if (in[body].parent >= body)
			return -1;
		snprintf(name, sizeof(name), "p%d", body);
		skeleton->AddJoint(name, in[body].parent);
	}
	settings->mSkeleton = skeleton;
	settings->mParts.resize(count);
	std::vector<ragdoll_map> map(count);
	for (int body = 0; body < count; body++)
	{
		struct physics_jolt_rig_body const *b = &in[body];
		RagdollSettings::Part &part = settings->mParts[body];
		RefConst<Shape> shape;

		map[body].body = body;
		if (b->box)
		{
			float small = std::min(b->half[0], std::min(b->half[1], b->half[2]));
			shape = new RotatedTranslatedShape(vec(b->box_centre), quat_of_row(b->box_rotation),
				new BoxShape(vec(b->half), small < 0.04f ? small * 0.5f : 0.02f));
		}
		else
		{
			Vec3 low = vec(b->bottom), high = vec(b->top), along = high - low;
			float length = along.Length();

			if (length < 0.002f)
				shape = new RotatedTranslatedShape(low, Quat::sIdentity(), new SphereShape(b->radius));
			else
				shape = new RotatedTranslatedShape((low + high) * 0.5f, Quat::sFromTo(Vec3::sAxisY(), along / length),
					new CapsuleShape(length * 0.5f, b->radius));
		}
		part.SetShape(shape);
		part.mPosition = RVec3(vec(b->position));
		part.mRotation = quat_of_row(b->rotation);
		part.mMotionType = EMotionType::Dynamic;
		part.mObjectLayer = layers::RAGDOLL;
		part.mFriction = b->friction;
		part.mRestitution = b->restitution;
		part.mLinearDamping = b->linear_damping;
		part.mAngularDamping = b->angular_damping;
		part.mMaxLinearVelocity = 60.f;
		part.mMotionQuality = b->linear_cast ? EMotionQuality::LinearCast : EMotionQuality::Discrete;
		part.mOverrideMassProperties = EOverrideMassProperties::MassAndInertiaProvided;
		part.mMassPropertiesOverride.mMass = b->mass;
		{
			Mat44 inertia = Mat44::sIdentity();
			for (int c = 0; c < 3; c++)
				inertia.SetColumn3(c, Vec3(b->inertia[c], b->inertia[3 + c], b->inertia[6 + c]));
			part.mMassPropertiesOverride.mInertia = inertia;
		}
		if (b->parent < 0 || b->joint == PHYSICS_JOLT_RIG_JOINT_NONE)
			continue;
		Quat turn_parent = quat_of_row(in[b->parent].rotation), turn = quat_of_row(b->rotation);
		Vec3 pivot = vec(b->position);
		if (b->joint == PHYSICS_JOLT_RIG_JOINT_HINGE)
		{
			Ref<HingeConstraintSettings> hinge = new HingeConstraintSettings;
			Vec3 axis1 = (turn_parent * vec(&b->parent_axes[0])).Normalized();
			Vec3 axis2 = (turn * vec(&b->axes[0])).Normalized();
			Vec3 normal1 = turn_parent * vec(&b->parent_axes[3]);
			Vec3 normal2 = turn * vec(&b->axes[3]);

			normal1 = (normal1 - axis1 * axis1.Dot(normal1)).Normalized();
			normal2 = (normal2 - axis2 * axis2.Dot(normal2)).Normalized();
			hinge->mPoint1 = hinge->mPoint2 = RVec3(pivot);
			hinge->mHingeAxis1 = axis1;
			hinge->mHingeAxis2 = axis2;
			hinge->mNormalAxis1 = normal1;
			hinge->mNormalAxis2 = normal2;
			hinge->mLimitsMin = std::min(0.f, pin_angle(b->limits[0]));
			hinge->mLimitsMax = std::max(0.f, pin_angle(b->limits[1]));
			hinge->mMaxFrictionTorque = b->joint_friction;
			part.mToParent = hinge;
		}
		else
		{
			Ref<SixDOFConstraintSettings> joint = new SixDOFConstraintSettings;
			Vec3 x1 = (turn_parent * vec(&b->parent_axes[0])).Normalized();
			Vec3 x2 = (turn * vec(&b->axes[0])).Normalized();
			Vec3 y1 = turn_parent * vec(&b->parent_axes[3]);
			Vec3 y2 = turn * vec(&b->axes[3]);

			y1 = (y1 - x1 * x1.Dot(y1)).Normalized();
			y2 = (y2 - x2 * x2.Dot(y2)).Normalized();
			joint->mPosition1 = joint->mPosition2 = RVec3(pivot);
			joint->mAxisX1 = x1;
			joint->mAxisY1 = y1;
			joint->mAxisX2 = x2;
			joint->mAxisY2 = y2;
			joint->mSwingType = ESwingType::Pyramid;
			joint->MakeFixedAxis(SixDOFConstraintSettings::TranslationX);
			joint->MakeFixedAxis(SixDOFConstraintSettings::TranslationY);
			joint->MakeFixedAxis(SixDOFConstraintSettings::TranslationZ);
			for (int axis = 0; axis < 3; axis++)
			{
				SixDOFConstraintSettings::EAxis which = (SixDOFConstraintSettings::EAxis)(SixDOFConstraintSettings::RotationX + axis);
				joint->SetLimitedAxis(which, pin_angle(b->limits[2 * axis]), pin_angle(b->limits[2 * axis + 1]));
				joint->mMaxFriction[which] = b->joint_friction;
			}
			part.mToParent = joint;
		}
	}
	{
		Array<Mat44> joints(count);
		for (int body = 0; body < count; body++)
			joints[body] = Mat44::sTranslation(vec(in[body].position));
		settings->DisableParentChildCollisions(joints.data(), 0.f);
		/* (Halo 2's flag on these bodies, "no collisions w/self") */
		GroupFilterTable *table = const_cast<GroupFilterTable *>(
			static_cast<GroupFilterTable const *>(settings->mParts[0].mCollisionGroup.GetGroupFilter()));
		if (table)
		{
			for (int a = 0; a < count; a++)
				for (int b = a + 1; b < count; b++)
					table->DisableCollision(a, b);
		}
	}
	settings->CalculateBodyIndexToConstraintIndex();
	settings->CalculateConstraintIndexToBodyIdxPair();
	Ref<Ragdoll> ragdoll = settings->CreateRagdoll(++the_world->ragdoll_groups, 0, &the_world->system);
	if (!ragdoll)
		return -1;
	ragdoll->AddToPhysicsSystem(EActivation::Activate);
	BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
	for (int body = 0; body < count; body++)
		bodies.SetLinearVelocity(ragdoll->GetBodyID(body), vec(in[body].velocity));
	/* (the limits as the tag has them, for the settle schedule) */
	std::vector<rig_joint> joints;
	for (int body = 0; body < count; body++)
	{
		if (in[body].parent < 0 || in[body].joint == PHYSICS_JOLT_RIG_JOINT_NONE)
			continue;
		rig_joint joint;
		joint.hinge = in[body].joint == PHYSICS_JOLT_RIG_JOINT_HINGE;
		std::memcpy(joint.limits, in[body].limits, sizeof(joint.limits));
		joint.friction = in[body].joint_friction;
		joint.constraint = ragdoll->GetConstraint((int)joints.size());
		joints.push_back(joint);
	}
	for (size_t slot = 0; slot < the_world->ragdolls.size(); slot++)
	{
		if (!the_world->ragdolls[slot])
		{
			the_world->ragdolls[slot] = ragdoll;
			the_world->ragdoll_maps[slot] = std::move(map);
			the_world->rig_joints[slot] = std::move(joints);
			return (int)slot;
		}
	}
	the_world->ragdolls.push_back(ragdoll);
	the_world->ragdoll_maps.push_back(std::move(map));
	the_world->rig_joints.push_back(std::move(joints));
	return (int)the_world->ragdolls.size() - 1;
}

void physics_jolt_rig_settle(int ragdoll, float scale)
{
	if (!ragdoll_get(ragdoll))
		return;
	for (rig_joint &joint : the_world->rig_joints[ragdoll])
	{
		if (joint.hinge)
		{
			HingeConstraint *hinge = static_cast<HingeConstraint *>(joint.constraint);

			hinge->SetLimits(std::min(0.f, pin_angle(joint.limits[0] * scale)), std::max(0.f, pin_angle(joint.limits[1] * scale)));
			hinge->SetMaxFrictionTorque(joint.friction * scale);
		}
		else
		{
			SixDOFConstraint *six = static_cast<SixDOFConstraint *>(joint.constraint);

			six->SetRotationLimits(
				Vec3(pin_angle(joint.limits[0] * scale), pin_angle(joint.limits[2] * scale), pin_angle(joint.limits[4] * scale)),
				Vec3(pin_angle(joint.limits[1] * scale), pin_angle(joint.limits[3] * scale), pin_angle(joint.limits[5] * scale)));
			for (int axis = 0; axis < 3; axis++)
				six->SetMaxFriction((SixDOFConstraintSettings::EAxis)(SixDOFConstraintSettings::RotationX + axis), joint.friction * scale);
		}
	}
}

void physics_jolt_ragdoll_destroy(int ragdoll)
{
	Ragdoll *r = ragdoll_get(ragdoll);
	if (!r)
		return;
	r->RemoveFromPhysicsSystem();
	the_world->ragdolls[ragdoll] = nullptr;
	the_world->ragdoll_maps[ragdoll].clear();
	the_world->rig_joints[ragdoll].clear();
}

void physics_jolt_ragdoll_get_part(int ragdoll, int part, float position[3], float rotation[4])
{
	ragdoll_map const *map = ragdoll_map_get(ragdoll, part);
	if (!map)
		return;
	RVec3 p;
	Quat q;
	the_world->system.GetBodyInterfaceNoLock().GetPositionAndRotation(the_world->ragdolls[ragdoll]->GetBodyID(map->body),
		p, q);
	if (map->merged)
		p += q * Vec3(map->offset);
	position[0] = (float)p.GetX();
	position[1] = (float)p.GetY();
	position[2] = (float)p.GetZ();
	rotation[0] = q.GetX();
	rotation[1] = q.GetY();
	rotation[2] = q.GetZ();
	rotation[3] = q.GetW();
}

void physics_jolt_ragdoll_add_velocity(int ragdoll, int part, float const velocity[3])
{
	ragdoll_map const *map = ragdoll_map_get(ragdoll, part);
	/* (a merged leaf's blow is its body's: that part's own is given it) */
	if (!map || map->merged)
		return;
	BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
	BodyID id = the_world->ragdolls[ragdoll]->GetBodyID(map->body);
	bodies.SetLinearVelocity(id, bodies.GetLinearVelocity(id) + vec(velocity));
	bodies.ActivateBody(id);
}

int physics_jolt_ragdoll_active(int ragdoll)
{
	Ragdoll *r = ragdoll_get(ragdoll);
	return r && r->IsActive();
}

void physics_jolt_ragdoll_set_active(int ragdoll, int active)
{
	Ragdoll *r = ragdoll_get(ragdoll);
	if (!r)
		return;
	if (active)
		r->Activate();
	else
	{
		BodyInterface &bodies = the_world->system.GetBodyInterfaceNoLock();
		for (BodyID id : r->GetBodyIDs())
			bodies.DeactivateBody(id);
	}
}

void physics_jolt_get_stats(struct physics_jolt_stats *stats)
{
	std::memset(stats, 0, sizeof(*stats));
	stats->bytes_now = memory.now;
	stats->bytes_peak = memory.peak;
	stats->allocations = memory.allocations;
	if (!the_world)
		return;
	stats->bodies = (int)the_world->system.GetNumBodies();
	stats->active_bodies = (int)the_world->system.GetNumActiveBodies(EBodyType::RigidBody);
	stats->step_ms_total = (float)(the_world->step_us / 1000.0);
	stats->steps = the_world->steps;
}

}
