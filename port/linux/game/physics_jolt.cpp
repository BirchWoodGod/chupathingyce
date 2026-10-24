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
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/GroupFilterTable.h>
#include <Jolt/Physics/Constraints/SwingTwistConstraint.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Ragdoll/Ragdoll.h>
#include <Jolt/Skeleton/Skeleton.h>

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "physics_jolt.h"

extern "C" void platform_log(const char *format, ...);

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
	memory.now += delta;
	if (memory.now > memory.peak)
		memory.peak = memory.now;
	if (delta > 0)
		memory.allocations++;
}

void *counted_allocate(size_t size)
{
	unsigned char *block = (unsigned char *)std::malloc(size + HEADER);

	if (!block)
		return nullptr;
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
	std::free(block);
}

void *counted_reallocate(void *pointer, size_t old_size, size_t new_size)
{
	void *result = counted_allocate(new_size);

	if (result && pointer)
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
	unsigned char *block = (unsigned char *)std::malloc(size + alignment + 2 * sizeof(void *));

	if (!block)
		return nullptr;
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
	std::free(((void **)pointer)[-1]);
}

/* ---------- layers */

namespace layers
{
	const ObjectLayer STATIC = 0;
	const ObjectLayer MOVING = 1;
	const ObjectLayer UNIT = 2;
	const ObjectLayer RAGDOLL = 3;
	const uint COUNT = 4;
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
		if (layer == layers::UNIT)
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
		units only those) */
		return a == layers::MOVING || b == layers::MOVING || a == layers::RAGDOLL || b == layers::RAGDOLL;
	}
};

/* a ragdoll (only the picture) meets the props as though they were fixed:
it never moves them, so it never changes the game's state */
class contacts final : public ContactListener
{
	static void one_way(const Body &a, const Body &b, ContactSettings &settings)
	{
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
	void OnContactAdded(const Body &a, const Body &b, const ContactManifold &, ContactSettings &settings) override
	{
		one_way(a, b, settings);
	}
	void OnContactPersisted(const Body &a, const Body &b, const ContactManifold &, ContactSettings &settings) override
	{
		one_way(a, b, settings);
	}
};

struct world
{
	contacts contact_listener;
	std::vector<Ref<Ragdoll>> ragdolls;
	unsigned int ragdoll_groups = 0;
	layer_interface layer_map;
	object_vs_broad broad_filter;
	object_vs_object pair_filter;
	PhysicsSystem system;
	TempAllocatorImplWithMallocFallback temporary { 512 * 1024 };
	JobSystemSingleThreaded jobs { cMaxPhysicsJobs };
	std::vector<BodyID> bodies;
	std::vector<bool> added;
	unsigned long long step_us = 0;
	unsigned long steps = 0;
};

world *the_world = nullptr;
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
	the_world = new world();
	world_generation++;
	/* (pairs and contacts: what a few awake props and ragdolls need, not
	what every body at once might - the contacts' room is taken from the
	temporary allocator each step) */
	the_world->system.Init((uint)maximum_bodies, 0, 4096, 1024,
		the_world->layer_map, the_world->broad_filter, the_world->pair_filter);
	the_world->system.SetGravity(vec(gravity));
	the_world->system.SetContactListener(&the_world->contact_listener);
	if (getenv("HALO_JOLT_VELOCITY_STEPS"))
	{
		PhysicsSettings settings = the_world->system.GetPhysicsSettings();

		settings.mNumVelocitySteps = (uint)atoi(getenv("HALO_JOLT_VELOCITY_STEPS"));
		settings.mNumPositionSteps = 1;
		the_world->system.SetPhysicsSettings(settings);
	}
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
	BodyInterface &bodies = the_world->system.GetBodyInterface();
	for (size_t index = 0; index < the_world->bodies.size(); index++)
	{
		if (the_world->bodies[index].IsInvalid())
			continue;
		if (the_world->added[index])
			bodies.RemoveBody(the_world->bodies[index]);
		bodies.DestroyBody(the_world->bodies[index]);
	}
	delete the_world;
	the_world = nullptr;
}

unsigned long physics_jolt_generation(void)
{
	return world_generation;
}

int physics_jolt_exists(void)
{
	return the_world != nullptr;
}

int physics_jolt_add_mesh(float const *vertices, int vertex_count, int const *triangles, int triangle_count)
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
		trace("mesh: %s", shape.GetError().c_str());
		return -1;
	}
	BodyCreationSettings body(shape.Get(), RVec3::sZero(), Quat::sIdentity(), EMotionType::Static, layers::STATIC);
	BodyID id = the_world->system.GetBodyInterface().CreateAndAddBody(body, EActivation::DontActivate);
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
		desc->motion == PHYSICS_JOLT_KINEMATIC ? EMotionType::Kinematic : EMotionType::Static;
	ObjectLayer layer = desc->motion == PHYSICS_JOLT_DYNAMIC ? layers::MOVING :
		desc->motion == PHYSICS_JOLT_KINEMATIC ? layers::UNIT : layers::STATIC;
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
	BodyID id = the_world->system.GetBodyInterface().CreateAndAddBody(body,
		desc->start_active ? EActivation::Activate : EActivation::DontActivate);
	if (id.IsInvalid())
	{
		trace("no body (%d of at most %d)", (int)the_world->system.GetNumBodies(), (int)the_world->system.GetMaxBodies());
		return -1;
	}
	return keep(id, true);
}

void physics_jolt_remove_body(int body)
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	BodyInterface &bodies = the_world->system.GetBodyInterface();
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
		the_world->system.GetBodyInterface().SetPositionAndRotation(id, RVec3(vec(position)), quat(rotation),
			activate ? EActivation::Activate : EActivation::DontActivate);
}

void physics_jolt_move_kinematic(int body, float const position[3], float const rotation[4], float dt)
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterface().MoveKinematic(id, RVec3(vec(position)), quat(rotation), dt);
}

void physics_jolt_get_transform(int body, float position[3], float rotation[4])
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	RVec3 p;
	Quat q;
	the_world->system.GetBodyInterface().GetPositionAndRotation(id, p, q);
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
	the_world->system.GetBodyInterface().GetLinearAndAngularVelocity(id, l, a);
	if (linear)
		l.StoreFloat3((Float3 *)linear);
	if (angular)
		a.StoreFloat3((Float3 *)angular);
}

void physics_jolt_set_velocity(int body, float const linear[3], float const angular[3])
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterface().SetLinearAndAngularVelocity(id, vec(linear), vec(angular));
}

void physics_jolt_add_impulse(int body, float const impulse[3], float const point[3])
{
	BodyID id = body_id(body);
	if (id.IsInvalid())
		return;
	if (point)
		the_world->system.GetBodyInterface().AddImpulse(id, vec(impulse), RVec3(vec(point)));
	else
		the_world->system.GetBodyInterface().AddImpulse(id, vec(impulse));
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
		the_world->system.GetBodyInterface().ActivateBody(id);
}

void physics_jolt_deactivate(int body)
{
	BodyID id = body_id(body);
	if (!id.IsInvalid())
		the_world->system.GetBodyInterface().DeactivateBody(id);
}

int physics_jolt_active(int body)
{
	BodyID id = body_id(body);
	return !id.IsInvalid() && the_world->system.GetBodyInterface().IsActive(id);
}

void physics_jolt_set_enabled(int body, int enabled)
{
	BodyID id = body_id(body);
	if (id.IsInvalid() || (bool)enabled == the_world->added[body])
		return;
	if (enabled)
		the_world->system.GetBodyInterface().AddBody(id, EActivation::DontActivate);
	else
		the_world->system.GetBodyInterface().RemoveBody(id);
	the_world->added[body] = enabled != 0;
}

void physics_jolt_step(float dt, int collision_steps)
{
	if (!the_world)
		return;
	auto started = std::chrono::steady_clock::now();
	the_world->system.Update(dt, collision_steps, &the_world->temporary, &the_world->jobs);
	the_world->step_us += (unsigned long long)std::chrono::duration_cast<std::chrono::microseconds>(
		std::chrono::steady_clock::now() - started).count();
	the_world->steps++;
}

/* ---------- ragdolls */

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

int physics_jolt_ragdoll_create(struct physics_jolt_ragdoll_part const *parts, int count,
	struct physics_jolt_ragdoll_tuning const *tuning)
{
	if (!the_world || count <= 0)
		return -1;
	Ref<Skeleton> skeleton = new Skeleton;
	Ref<RagdollSettings> settings = new RagdollSettings;
	char name[16];

	for (int index = 0; index < count; index++)
	{
		snprintf(name, sizeof(name), "p%d", index);
		if (parts[index].parent >= index)
			return -1;
		skeleton->AddJoint(name, parts[index].parent);
	}
	settings->mSkeleton = skeleton;
	settings->mParts.resize(count);
	for (int index = 0; index < count; index++)
	{
		struct physics_jolt_ragdoll_part const *in = &parts[index];
		RagdollSettings::Part &part = settings->mParts[index];
		Vec3 origin = vec(in->position);
		RefConst<Shape> shape;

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
		part.SetShape(shape);
		part.mPosition = RVec3(origin);
		part.mRotation = Quat::sIdentity();
		part.mMotionType = EMotionType::Dynamic;
		part.mObjectLayer = layers::RAGDOLL;
		part.mFriction = tuning->friction;
		part.mRestitution = 0.f;
		part.mLinearDamping = tuning->linear_damping;
		part.mAngularDamping = tuning->angular_damping;
		part.mMotionQuality = tuning->linear_cast ? EMotionQuality::LinearCast : EMotionQuality::Discrete;
		part.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
		part.mMassPropertiesOverride.mMass = in->mass > 0.f ? in->mass : 1.f;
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
		Array<Mat44> joints(count);
		for (int index = 0; index < count; index++)
			joints[index] = Mat44::sTranslation(vec(parts[index].position));
		settings->DisableParentChildCollisions(joints.data(), tuning->separation);
	}
	settings->CalculateBodyIndexToConstraintIndex();
	settings->CalculateConstraintIndexToBodyIdxPair();
	Ref<Ragdoll> ragdoll = settings->CreateRagdoll(++the_world->ragdoll_groups, 0, &the_world->system);
	if (!ragdoll)
		return -1;
	ragdoll->AddToPhysicsSystem(EActivation::Activate);
	BodyInterface &bodies = the_world->system.GetBodyInterface();
	for (int index = 0; index < count; index++)
		bodies.SetLinearVelocity(ragdoll->GetBodyID(index), vec(parts[index].velocity));
	for (size_t slot = 0; slot < the_world->ragdolls.size(); slot++)
	{
		if (!the_world->ragdolls[slot])
		{
			the_world->ragdolls[slot] = ragdoll;
			return (int)slot;
		}
	}
	the_world->ragdolls.push_back(ragdoll);
	return (int)the_world->ragdolls.size() - 1;
}

void physics_jolt_ragdoll_destroy(int ragdoll)
{
	Ragdoll *r = ragdoll_get(ragdoll);
	if (!r)
		return;
	r->RemoveFromPhysicsSystem();
	the_world->ragdolls[ragdoll] = nullptr;
}

void physics_jolt_ragdoll_get_part(int ragdoll, int part, float position[3], float rotation[4])
{
	Ragdoll *r = ragdoll_get(ragdoll);
	if (!r || part < 0 || part >= (int)r->GetBodyCount())
		return;
	RVec3 p;
	Quat q;
	the_world->system.GetBodyInterface().GetPositionAndRotation(r->GetBodyID(part), p, q);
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
	Ragdoll *r = ragdoll_get(ragdoll);
	if (!r || part < 0 || part >= (int)r->GetBodyCount())
		return;
	BodyInterface &bodies = the_world->system.GetBodyInterface();
	BodyID id = r->GetBodyID(part);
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
		BodyInterface &bodies = the_world->system.GetBodyInterface();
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
