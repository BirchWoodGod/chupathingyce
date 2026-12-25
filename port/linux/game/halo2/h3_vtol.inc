/*
H3_VTOL.INC

port: the Hornet's flight on a Halo 3 level, written clean-room from its
own vehicle tag's vtol values (h2_vehicle_physics.h, vtol[]) and from
written behaviour notes on the original game (speeds and times measured
there), not from the game's code. Included by h2_vehicle_physics.c after
h2_vehphys1.inc (it uses that file's step state, helpers and switches).

What the original's Hornet does, and how it is made here:
- it hovers: with the sticks released it holds its height, and its speed
  eases out (8.1 -> 4.9 -> 2.9 -> 1.8 -> 1.1 -> 0.6 wu/s every half second:
  x0.36 a second). Here: lift equal to its weight while it has power, and
  a drag on its level speed of the tag's deceleration value, 1 a second;
- the left stick flies it level, forward, backward and sideways alike:
  5.68 / 7.80 / 8.57 / 8.94 / 9.00 wu/s after 1 / 2 / 3 / 5 / 8 s forward,
  9.00 at most, 8.85 backward; a full stick back at 8.7 stops it in 0.56 -
  0.67 s. Here: the stick's push is the tag's maximum forward (9) and left
  (6) accelerations against that drag: 9 (1 - e^-t) gives 5.69 / 7.78 / 8.55
  / 8.94 / 9.00, and stops from 8.7 in 0.68 s;
- its height is the look stick's: the look held up climbs at 2.65 wu/s
  (2.39 after 10 updates), held down descends (-1.2 after 30 updates, -2.9
  after 60); released, the climb dies away over 40 updates (1.85 / 1.10 /
  0.58 / 0.28 / 0 at 10-update steps). A camera pitched 29 degrees down with
  the stick released does not descend. Here: the tag's lift angles - the
  pilot's look within its dead angles (8 degrees up, 32 down) asks nothing;
  past them, up to its full angles (10 up, 35 down: the seat's pitch limits),
  it asks the climb or the descent. The asked rate is followed with the
  tag's rise target lag (0.15 s rising, 1 s falling) and the tag's up
  acceleration (19);
- the look let go leaves the lift band (INFERRED: the measured climb ends
  on release though the look stick only stopped): here a local pilot's look
  drifts back to the dead angle at VTOL_SETTLE_RATE while it is past it and
  his look is not being pushed that way, so a held stick or a mouse still
  moving keeps the lift and a released one loses it;
- it turns to the camera, at most 100 degrees a second (92 measured while
  flying at 8 wu/s); here by the tag's maximum turn acceleration (6);
- its hull stays near level (pitch -2..-8 degrees while it climbs) and
  rights itself. Here a spring toward level, the nose a little down with
  the stick forward, banked a little into a strafe (INFERRED amounts);
- without power (nobody flying it, or stalled) it falls.
- its engines swivel and its propellers turn, from its own data: the hull's
  graph has an aim overlay for each engine ("l_lift_aim", "r_lift_aim": a
  3 x 3 screen, the engine tilted up to 30 degrees forward or back and its
  nozzle leant up to 15 degrees to a side) and an object overlay turning
  the two propellers once round, played by the vehicle's "gear_position";
  the tag block gives the two lift markers the engines stand at, how fast
  the drawn lift angles may change (360 degrees a second a second) and the
  propellers' turns a second, idle to full throttle (5 .. 27). Here each
  engine is aimed along the push it has to give in this flight - half the
  stick's push and half the lift, and its share of the turn: the two
  engines' pushes apart, forward on one side and back on the other, at the
  lift markers' distance, for the hull's inertia about its up - within the
  screens' bounds, followed at the tag's rate; the propellers turn at the
  tag's idle rate with a pilot's power, up to its full rate with the larger
  of the stick and the asked lift (STAND-INS, not measured: what the
  original aims each engine by, and what it takes for the throttle);
- without power its propellers stand and its engines go back to rest.
Not made: its engine sound's pitch.
An AI pilot's Hornet flies the same way, on the same tag values: the stick is
the throttle his driving gives, along the level part of the facing he asks
(in the hull's frame: it slides toward a point beside it while it turns to
it), the turn is toward that facing, and
his look is that facing too - the direction he means to fly -, through the
same dead and full lift angles, so he climbs toward a point more than the
dead angle above him and descends toward one more than the dead angle below
(STAND-INS: how the original's AI pilots steer and how they hold and change
their height is not measured). How the AI drives it is the tag's own flags
(h2_vehicles.c: AI driver enable, flying, can sidestep). Before, his Hornet
was the engine's fighter with speeds read from the wrong fields of the block
(19 wu/s forward - its up acceleration), driven as the stand-in's Ghost: it
fell to the ground and stayed there.

Switches: HALO_H3_VTOL=0 the Hornet on the engine's fighter as before;
HALO_H3_VTOL_AI=0 an AI pilot's alone on the engine's fighter as before;
HALO_H3_VTOL_PARTS=0 its engines and propellers not posed, as before;
HALO_H3_VTOL_KEYS=1 the jump button also climbs and the crouch button also
descends (not the original's: for a keyboard); HALO_VEHPHYS1_LOG=1 logs it every 5 updates, 3 every update.
*/

/* (measured: the climb's and the descent's rates, wu/s - the descent's the rate whose lagged approach gives
-1.2 and -2.9 at the measured times; and what the asked climb loses each second once the look is let go, fitted to
the measured release) */
#define VTOL_CLIMB_SPEED 2.65f
#define VTOL_DESCENT_SPEED 3.7f
#define VTOL_RELEASE_RATE 0.6f
/* (measured: backward as fast as 8.85 against 9.00 forward) */
#define VTOL_REVERSE_SHARE (8.85f / 9.0f)
/* (measured: the hull's turn toward the camera, degrees a second, settled) */
#define VTOL_YAW_LIMIT (100.0f * VP1_DEG)
/* (INFERRED: how fast a let-go look past a dead angle drifts back to it, radians a second - out of the band in
a twelfth of a second; with the release rate above
the released climb comes out 1.81 / 1.12 / 0.63 / 0.28 / 0.03 at the measured steps) */
#define VTOL_SETTLE_RATE (24.0f * VP1_DEG)
/* (INFERRED: the hull's attitude - level with the nose 2 degrees down, 6 more at a full stick forward, as
much up at a full stick back, 6 banked into a full strafe; the spring and its damping the Ghost's bank's) */
#define VTOL_PITCH_REST (-2.0f * VP1_DEG)
#define VTOL_PITCH_STICK (6.0f * VP1_DEG)
#define VTOL_BANK_STICK (6.0f * VP1_DEG)
#define VTOL_LEVEL_SPRING 40.0f
#define VTOL_LEVEL_DAMPING 9.0f

struct player_control *player_control_get(short local_player_index);
void player_control_get_debug_camera_input(short local_player_index, real_vector2d *throttle, real_euler_angles2d *facing_delta);

/* (vp1_ai_driven) whether an AI pilot's Hornet is this file's too */
static int vtol_ai_switch(void)
{
	static int on = -1;

	if (on < 0)
	{
		char const *value = getenv("HALO_H3_VTOL_AI");

		on = !(value && !atoi(value));
	}
	return on;
}

static int vtol_switch(void)
{
	static int on = -1;

	if (on < 0)
	{
		char const *value = getenv("HALO_H3_VTOL");

		on = !(value && !atoi(value));
		platform_log("h3 vtol: the Hornet's own flight %s", on ? "ON" : "OFF (the engine's fighter)");
	}
	return on;
}

/* a tag value where it is a sane one, else the value it has on the Hornet */
static real vtol_value(struct h2vp_definition const *d, int which, real low, real high, real otherwise)
{
	real value = d->vtol[which];

	return value >= low && value <= high ? value : otherwise;
}

/* whether the Hornet's pilot is an AI's unit (no player's) */
static boolean vp1_pilot_is_ai(struct vehicle_datum const *vehicle)
{
	struct unit_datum *driver = vehicle->unit.driver_object_index != NONE ? (struct unit_datum *)object_try_and_get(vehicle->unit.driver_object_index) : NULL;

	return driver && driver->unit.player_index == NONE;
}

/* what the pilot's look asks of the lift, -1 (full descent) .. 1 (full climb): his look's angle off the hull's
level, through the tag's dead and full lift angles. A local pilot's look past a dead angle drifts back to it */
static real vtol_lift_asked(struct h2vp_definition const *d, struct vehicle_datum const *vehicle, struct h2vp_step const *step, real *look)
{
	real full_up = vtol_value(d, 6, 0.01f, 1.5f, 0.1745f), dead_up = vtol_value(d, 7, 0.0f, 1.5f, 0.1396f);
	real full_down = vtol_value(d, 8, -1.5f, -0.01f, -0.6109f), dead_down = vtol_value(d, 9, -1.5f, 0.0f, -0.5585f);
	real_vector3d aim = vehicle->unit.desired_aiming_vector;
	struct unit_datum *driver;
	real angle, asked = 0.0f, back = 0.0f;
	static int keys = -1;

	if (keys < 0)
		keys = getenv("HALO_H3_VTOL_KEYS") && atoi(getenv("HALO_H3_VTOL_KEYS"));
	if (vehicle->unit.driver_object_index == NONE || !(driver = (struct unit_datum *)object_try_and_get(vehicle->unit.driver_object_index)))
		return 0.0f;
	/* (an AI pilot's look: the facing he asks, where he means to fly - his aim is his target's) */
	if (vp1_pilot_is_ai(vehicle))
		aim = vehicle->unit.desired_facing_vector;
	if (h2vp_normalize(&aim) <= 0.0f)
		return 0.0f;
	if (dead_up > full_up)
		dead_up = full_up;
	if (dead_down < full_down)
		dead_down = full_down;
	angle = (real)asin(PIN(h2vp_dot(&aim, &step->up), -1.0f, 1.0f));
	*look = angle;
	if (angle > dead_up)
	{
		asked = full_up > dead_up ? MIN((angle - dead_up) / (full_up - dead_up), 1.0f) : 1.0f;
		back = -MIN(VTOL_SETTLE_RATE * H2VP_DT, angle - dead_up);
	}
	else if (angle < dead_down)
	{
		asked = full_down < dead_down ? -MIN((dead_down - angle) / (dead_down - full_down), 1.0f) : -1.0f;
		back = MIN(VTOL_SETTLE_RATE * H2VP_DT, dead_down - angle);
	}
	if (back != 0.0f)
	{
		short local_player_index = unit_get_local_player_index(vehicle->unit.driver_object_index);
		struct player_control *control;

		if (local_player_index != NONE && (control = player_control_get(local_player_index)) != NULL &&
			control->unit_index == vehicle->unit.driver_object_index)
		{
			/* (not while his look is still pushed that way - the stick held, the mouse moving: his last look change, kept
			between frames) */
			real_vector2d throttle;
			real_euler_angles2d change;

			player_control_get_debug_camera_input(local_player_index, &throttle, &change);
			if (back < 0.0f ? !(change.pitch > 0.0001f) : !(change.pitch < -0.0001f))
				control->desired_angles.pitch += back;
		}
	}
	if (keys)
	{
		if (TEST_FLAG(driver->unit.control_flags, _unit_control_jump_bit))
			asked = 1.0f;
		else if (TEST_FLAG(driver->unit.control_flags, _unit_control_crouch_modifier_bit))
			asked = -1.0f;
	}
	return asked;
}

static int vtol_parts_switch(void)
{
	static int on = -1;

	if (on < 0)
	{
		char const *value = getenv("HALO_H3_VTOL_PARTS");

		on = !(value && !atoi(value));
	}
	return on;
}

/* an angle toward its target, its rate changing no faster than the acceleration: the rate that can still stop there */
static void vtol_angle_follow(real *angle, real *rate, real target, real acceleration)
{
	real error = target - *angle, step = acceleration * H2VP_DT;
	real wanted = (real)sqrt(2.0f * acceleration * (real)fabs(error));

	if (error < 0.0f)
		wanted = -wanted;
	/* (there within this update: it stops there) */
	if ((real)fabs(error) <= (real)fabs(*rate) * H2VP_DT + 0.5f * step * H2VP_DT && (real)fabs(*rate) <= 2.0f * step)
	{
		*angle = target;
		*rate = 0.0f;
		return;
	}
	*rate += PIN(wanted - *rate, -step, step);
	*angle += *rate * H2VP_DT;
}

/* the Hornet's engines and propellers as they are drawn (h3_vtol_node_orientations poses them): each engine aimed
along the push it gives - push: the engines' whole push, a mass's, in the world; yaw_acceleration: the turn they
give about the hull's up -, the propellers turned by the throttle, 0..1 */
static void vtol_parts_update(struct h2vp_vehicle *s, struct h2vp_definition const *d, struct h2vp_step const *step, real_vector3d const *push,
	real yaw_acceleration, real power, real throttle)
{
	real acceleration = vtol_value(d, 26, 0.1f, 100.0f, 6.2832f);
	real idle = vtol_value(d, 27, 0.0f, 200.0f, 5.0f), full = vtol_value(d, 28, 0.0f, 200.0f, 27.0f);
	real forward = h2vp_dot(push, &step->forward), left = h2vp_dot(push, &step->left), up = h2vp_dot(push, &step->up);
	/* (the engines' distance to a side of the hull's middle: half the lift markers' distance apart) */
	real arm = 0.5f * (d->vtol_lift_place[0][1] - d->vtol_lift_place[1][1]), turn = 0.0f;
	int side;

	if ((real)fabs(arm) > 0.05f && d->hull_shape_count > 0 && d->hull_mass > 0.0f)
		turn = yaw_acceleration * (d->hull_inertia[8] / d->hull_mass) / (2.0f * arm);
	for (side = 0; side < 2; side++)
	{
		struct animation_aiming_screen_bounds bounds;
		real lean = 0.0f, tilt = 0.0f;

		memcpy(&bounds, d->vtol_screens[side], sizeof(bounds));
		if (power > 0.0f)
		{
			/* (a turn to the left: the right engine pushes forward, the left one back) */
			real engine_forward = 0.5f * forward + (side ? turn : -turn), engine_up = MAX(0.5f * up, 0.05f);

			tilt = (real)atan2(engine_forward, engine_up);
			lean = (real)atan2(0.5f * left, engine_up);
		}
		lean = PIN(lean, -bounds.negative_yaw_delta * bounds.negative_yaw_frame_count, bounds.positive_yaw_delta * bounds.positive_yaw_frame_count);
		tilt = PIN(tilt, -bounds.negative_pitch_delta * bounds.negative_pitch_frame_count, bounds.positive_pitch_delta * bounds.positive_pitch_frame_count);
		vtol_angle_follow(&s->vtol_pod[side][0], &s->vtol_pod_rate[side][0], lean, acceleration);
		vtol_angle_follow(&s->vtol_pod[side][1], &s->vtol_pod_rate[side][1], tilt, acceleration);
	}
	if (full < idle)
		full = idle;
	s->vtol_fan += PIN(power, 0.0f, 1.0f) * (idle + (full - idle) * PIN(throttle, 0.0f, 1.0f)) * H2VP_DT;
	s->vtol_fan -= (real)floor(s->vtol_fan);
}

/* (vehicles.c, a vehicle's nodes posed) a Halo 3 vtol's engines turned by its lift aim overlays and its
propellers by their turn overlay */
void h3_vtol_node_orientations(long vehicle_index, struct real_orientation *node_orientations)
{
	struct object_datum *object;
	struct h2vp_definition const *d;
	struct h2vp_vehicle const *s = NULL;
	struct object_definition *definition;
	struct animation_graph *graph;
	struct animation *animation;
	short model_node_count;
	long i;
	int side;

	h2vp_level();
	if (!h2vp.halo3 || !vtol_parts_switch() || !(object = object_try_and_get(vehicle_index)) || object->object.type != _object_type_vehicle ||
		!(d = h2_vehicle_physics_definition_made(object->definition_index)) || !d->has_vtol)
	{
		return;
	}
	for (i = 0; i < H2VP_MAXIMUM_VEHICLES && !s; i++)
	{
		if (h2vp.vehicles[i].vehicle == vehicle_index)
			s = &h2vp.vehicles[i];
	}
	definition = object_definition_get(object->definition_index);
	if (!s || definition->object.animation_graph.index == NONE)
		return;
	graph = animation_graph_definition_get(definition->object.animation_graph.index);
	model_node_count = unit_animation_model_node_count(vehicle_index);
	for (side = 0; side < 2; side++)
	{
		if ((animation = unit_animation_get_fitting(graph, d->vtol_animations[side], model_node_count)) != NULL)
		{
			struct animation_aiming_screen_bounds bounds;

			memcpy(&bounds, d->vtol_screens[side], sizeof(bounds));
			aiming_screen_apply(animation, &bounds, s->vtol_pod[side][0], s->vtol_pod[side][1], node_orientations);
		}
	}
	if ((animation = unit_animation_get_fitting(graph, d->vtol_animations[2], model_node_count)) != NULL && animation->type == _animation_overlay &&
		animation->frame_count > 1)
	{
		/* (its last frame is its first again, a whole turn on) */
		overlay_animation_apply_continuous(animation, s->vtol_fan * (real)(animation->frame_count - 1), node_orientations);
	}
}

/* the Hornet's controller: its forces and turns for this update */
static void vtol_fly(struct h2vp_vehicle *s, struct vehicle_datum *vehicle, struct h2vp_step *step, long vehicle_index, real body_gravity_scale)
{
	struct h2vp_definition const *d = s->definition;
	real gravity = global_gravity * TICKS_PER_SECOND * TICKS_PER_SECOND;
	real power = PIN(vehicle->unit.seat_power[0], 0.0f, 1.0f);
	real forward_acceleration = vtol_value(d, 18, 0.5f, 60.0f, 9.0f), left_acceleration = vtol_value(d, 17, 0.5f, 60.0f, 6.0f);
	real drag = vtol_value(d, 21, 0.1f, 10.0f, 1.0f), up_acceleration = vtol_value(d, 13, 1.0f, 200.0f, 19.0f);
	real lag_rising = vtol_value(d, 10, 0.01f, 5.0f, 0.15f), lag_falling = vtol_value(d, 11, 0.01f, 5.0f, 1.0f);
	real turn_acceleration = vtol_value(d, 14, 0.5f, 60.0f, 6.0f), turn_gain = vtol_value(d, 15, 0.5f, 60.0f, 10.0f);
	real_vector3d heading = step->forward, side, level_velocity = step->velocity;
	real stick_forward = PIN(vehicle->unit.throttle.i, -1.0f, 1.0f), stick_left = PIN(vehicle->unit.throttle.j, -1.0f, 1.0f);
	real asked, wanted, lag, climb, angle, yaw_rate, yaw_target, pitch, roll, pitch_rate, roll_rate, look = 0.0f;
	/* (what its engines give, for how they are drawn: their push, a mass's, their turn about its up, the throttle) */
	real_vector3d engines = { 0.0f, 0.0f, 0.0f };
	real engines_turn, throttle;

	if (power <= 0.0f)
	{
		real_vector3d none = { 0.0f, 0.0f, 0.0f };

		/* (no power: it falls; what it was asked is forgotten, its engines go to rest and its propellers stand) */
		s->vtol_rise = 0.0f;
		vtol_parts_update(s, d, step, &none, 0.0f, 0.0f, 0.0f);
		return;
	}
	/* (its level frame: its nose's heading over the ground, and its left) */
	heading.k = 0.0f;
	if (h2vp_normalize(&heading) <= 0.0f)
		set_real_vector3d(&heading, 1.0f, 0.0f, 0.0f);
	set_real_vector3d(&side, -heading.j, heading.i, 0.0f);
	level_velocity.k = 0.0f;
	if (vehicle->unit.driver_object_index == NONE)
		stick_forward = stick_left = 0.0f;
	else if (vp1_pilot_is_ai(vehicle))
	{
		/* (an AI pilot's stick: the engine's flying driver gives a throttle along the facing it asks - a fighter's
		driving, nose first. The Hornet moves any way over the ground, so the throttle is taken along that facing's
		level part, in the hull's frame: toward a point beside it it slides there while it turns, where nose first
		at full throttle it circled the point at its turn rate's radius) */
		real_vector3d want = vehicle->unit.desired_facing_vector;
		real along, across;

		if (h2vp_normalize(&want) > 0.0f)
		{
			along = want.i * heading.i + want.j * heading.j;
			across = want.i * side.i + want.j * side.j;
			want.i = stick_forward * along - stick_left * across;
			want.j = stick_forward * across + stick_left * along;
			stick_forward = want.i, stick_left = want.j;
		}
	}

	/* the left stick's push, against the drag */
	{
		real length = (real)sqrt(stick_forward * stick_forward + stick_left * stick_left);

		if (length > 1.0f)
			stick_forward /= length, stick_left /= length;
		throttle = MIN(length, 1.0f);
		if (stick_forward < 0.0f)
			stick_forward *= VTOL_REVERSE_SHARE;
		h2vp_add_scaled(&step->force, &heading, stick_forward * forward_acceleration * power);
		h2vp_add_scaled(&step->force, &side, stick_left * left_acceleration * power);
		h2vp_add_scaled(&step->force, &level_velocity, -drag * power);
		h2vp_add_scaled(&engines, &heading, stick_forward * forward_acceleration * power);
		h2vp_add_scaled(&engines, &side, stick_left * left_acceleration * power);
	}

	/* its height: the asked rate lagged, followed at its up acceleration, on lift equal to its weight */
	asked = vtol_lift_asked(d, vehicle, step, &look);
	wanted = asked > 0.0f ? asked * VTOL_CLIMB_SPEED : asked * VTOL_DESCENT_SPEED;
	lag = wanted > s->vtol_rise ? lag_rising : lag_falling;
	s->vtol_rise += (wanted - s->vtol_rise) * (1.0f - (real)exp(-H2VP_DT / lag));
	if (asked == 0.0f)
	{
		if (s->vtol_rise > 0.0f)
			s->vtol_rise = MAX(s->vtol_rise - VTOL_RELEASE_RATE * H2VP_DT, 0.0f);
		else
			s->vtol_rise = MIN(s->vtol_rise + VTOL_RELEASE_RATE * H2VP_DT, 0.0f);
	}
	climb = PIN((s->vtol_rise - step->velocity.k) / H2VP_DT, -up_acceleration, up_acceleration);
	/* (standing on something: it is not pressed down into it) */
	if (s->touching && climb < 0.0f && step->velocity.k > -0.5f)
		climb = 0.0f;
	step->force.k += (climb + body_gravity_scale * gravity) * power;
	engines.k += (climb + body_gravity_scale * gravity) * power;
	throttle = MAX(throttle, (real)fabs(asked));

	/* its turn to the camera, about the vertical: a rate the turn acceleration can still stop */
	angle = vp1_camera_angle(vehicle, step);
	yaw_rate = step->angular_velocity.k;
	yaw_target = MIN(MIN(turn_gain * (real)fabs(angle), (real)sqrt(2.0f * turn_acceleration * (real)fabs(angle))), VTOL_YAW_LIMIT);
	if (angle < 0.0f)
		yaw_target = -yaw_target;
	engines_turn = PIN((yaw_target - yaw_rate) / H2VP_DT, -turn_acceleration, turn_acceleration) * power;
	step->angular_acceleration.k += engines_turn;
	vtol_parts_update(s, d, step, &engines, engines_turn, power, throttle);

	/* its hull toward level: the nose a little down with the stick forward, banked a little into a strafe */
	pitch = (real)asin(PIN(step->forward.k, -1.0f, 1.0f));
	roll = (real)atan2(step->left.k, step->up.k);
	/* (a turn about its left lowers the nose; one about its forward lifts its left side) */
	pitch_rate = -h2vp_dot(&step->angular_velocity, &step->left);
	roll_rate = h2vp_dot(&step->angular_velocity, &step->forward);
	h2vp_add_scaled(&step->angular_acceleration, &step->left,
		-((VTOL_PITCH_REST - VTOL_PITCH_STICK * stick_forward - pitch) * VTOL_LEVEL_SPRING - pitch_rate * VTOL_LEVEL_DAMPING) * power);
	h2vp_add_scaled(&step->angular_acceleration, &step->forward,
		((-VTOL_BANK_STICK * stick_left - roll) * VTOL_LEVEL_SPRING - roll_rate * VTOL_LEVEL_DAMPING) * power);

	if (vp1_log_level() && (vp1_log_level() >= 3 || (game_time_get() % 5) == 0) && vehicle->unit.driver_object_index != NONE)
	{
		platform_log("h3 vtol %lx%s t%ld at %.2f %.2f %.2f level %.2f fwd %.2f side %.2f up %.2f | stick %.2f %.2f look %.2f lift %.2f rise %.2f | cam %.1f yaw %.1f pitch %.1f roll %.1f power %.2f | engines l %.1f %.1f r %.1f %.1f fan %.2f",
			(unsigned long)vehicle_index, vp1_pilot_is_ai(vehicle) ? " ai" : "", (long)game_time_get(), vehicle->object.position.x, vehicle->object.position.y, vehicle->object.position.z,
			h2vp_length(&level_velocity), h2vp_dot(&step->velocity, &heading), h2vp_dot(&step->velocity, &side), step->velocity.k,
			stick_forward, stick_left, RADIANS_TO_DEGREES(look), asked, s->vtol_rise, RADIANS_TO_DEGREES(angle), RADIANS_TO_DEGREES(yaw_rate), RADIANS_TO_DEGREES(pitch),
			RADIANS_TO_DEGREES(roll), power, RADIANS_TO_DEGREES(s->vtol_pod[0][0]), RADIANS_TO_DEGREES(s->vtol_pod[0][1]),
			RADIANS_TO_DEGREES(s->vtol_pod[1][0]), RADIANS_TO_DEGREES(s->vtol_pod[1][1]), s->vtol_fan);
	}
}
