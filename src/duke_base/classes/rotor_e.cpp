// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/rotor_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "plugins/p3_inl.h"

static const float def_speed = 50.0f;
static const bool def_clockwise = true;
static const bool def_start_running = false;
static const bool def_use_vector = false;
static const int def_axis = 1;
static const float def_start_rotation = 0.0f;
static const float def_ramp_time = 0.0f;
static const bool def_stop_at_start = false;
static const char *enum_axis[] = { "X axis", (const char *)0, "Y axis", (const char *)1, "Z axis", (const char *)2, 0 };
static vec3_t position_default(0.0f, 0.0f, 0.0f);
static vec3_t rot_vector_default(0.0f, 1.0f, 0.0f);

evalue_def_t rotor_e::evd_position = { class_145ea0::last_evalue_def(), "position", 0, &position_default, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t rotor_e::evd_speed = { &rotor_e::evd_position, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(rotor_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rotor_e::evd_clockwise = { &rotor_e::evd_speed, "clockwise", 0, &def_clockwise, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, clockwise), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t rotor_e::evd_start_running = { &rotor_e::evd_clockwise, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t rotor_e::evd_use_vector = { &rotor_e::evd_start_running, "use_vector", 0, &def_use_vector, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, use_vector), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t rotor_e::evd_rot_vector = { &rotor_e::evd_use_vector, "rot_vector", 0, &rot_vector_default, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(rotor_e, rot_vector), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rotor_e::evd_axis = { &rotor_e::evd_rot_vector, "axis", 0, &def_axis, ET_ENUM, 0x0, sizeof(int), -1, offsetof(rotor_e, axis), -1, -1, 0, ME_INT, (void *)enum_axis };
evalue_def_t rotor_e::evd_start_rotation = { &rotor_e::evd_axis, "start_rotation", 0, &def_start_rotation, ET_REAL, 0x0, 4, -1, offsetof(rotor_e, start_rotation), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rotor_e::evd_ramp_time = { &rotor_e::evd_start_rotation, "ramp_time", 0, &def_ramp_time, ET_REAL, 0x0, 4, -1, offsetof(rotor_e, ramp_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rotor_e::evd_stop_at_start = { &rotor_e::evd_ramp_time, "stop_at_start", 0, &def_stop_at_start, ET_BOOL, 0x0, 1, -1, offsetof(rotor_e, stop_at_start), -1, -1, 0, ME_BOOL, 0 };

rotor_e::rotor_e()
{
	regp(&running, "running");
	regp(&active, "active");
	running.assign(PA_output);
	start_running = false;
	rot_vector = vec3_t(0.0f, 0.0f, 0.0f);
	clockwise = true;
	start_rotation = def_start_rotation;
	ramp_time = def_ramp_time;
	type |= 4;
	stop_at_start = false;
	angle = 0.0f;
	spin = 0.0f;
	acceleration = 0.0f;
	run_level = 1;
	axis = 1;
	mass.physics = 1;
	use_vector = false;
	speed = 50.0f;
	rot_vector.set(0.0f, 1.0f, 0.0f);
}

rotor_e::~rotor_e()
{
}

void rotor_e::system()
{
	entity_t::system();
}

static inline float clamp_spin(float value, float low, float high)
{
	if (value < low)
		return low;
	if (value > high)
		return high;
	return value;
}

evalue_def_t *rotor_e::get_evalue_root()
{
	return &evd_stop_at_start;
}

const char *rotor_e::get_classname()
{
	return "rotor";
}

void rotor_e::handler()
{
	float delta = server->loc_tdelta;
	float last = angle;
	map_e::handler();
	bool on = active.value != 0;
	if (active.changed)
		active.reset();
	if (spin > 0.0f) {
		running.send(sid, uid, 1);
		angle = fmod(angle + delta * spin, 360.0);
		set_transforms_dirty();
	} else {
		running.send(sid, uid, 0);
		if (stop_at_start && angle != start_rotation) {
			angle = start_rotation;
			set_transforms_dirty();
		}
	}
	if (on) {
		if (acceleration <= 0.0f)
			acceleration = ramp_time > 0.0f ? speed / ramp_time : speed;
	} else if (acceleration > 0.0f) {
		if (stop_at_start) {
			float target;
			if (ramp_time > 0.0f) {
				float time = ramp_time;
				target = start_rotation - (time * time) * (spin / ramp_time) * 0.5f;
				while (target < 0.0f)
					target += 360.0f;
				target = fmod(target, 360.0);
			} else
				target = start_rotation;
			if (last <= angle && last <= target && target <= angle)
				acceleration = ramp_time > 0.0f ? -(spin / ramp_time) : 0.0f;
			else if (last >= angle && (target >= last || target <= angle))
				acceleration = ramp_time > 0.0f ? -(spin / ramp_time) : 0.0f;
		} else
			acceleration = ramp_time > 0.0f ? -(speed / ramp_time) : 0.0f;
	}
	if (ramp_time > 0.0f)
		spin += delta * acceleration;
	else
		spin = acceleration;
	spin = clamp_spin(spin, 0.0f, speed);
}

void rotor_e::init()
{
	object_e::init();
	angle = start_rotation;
	if (start_running)
		active.receive(sid, uid, start_running);
	if (!use_vector) {
		switch (axis) {
		case 2:
			if (clockwise)
				rot_vector.set(0.0f, 0.0f, 1.0f);
			else
				rot_vector.set(0.0f, 0.0f, -1.0f);
			break;
		case 1:
			if (clockwise)
				rot_vector.set(0.0f, 1.0f, 0.0f);
			else
				rot_vector.set(0.0f, -1.0f, 0.0f);
			break;
		case 0:
			if (clockwise)
				rot_vector.set(1.0f, 0.0f, 0.0f);
			else
				rot_vector.set(-1.0f, 0.0f, 0.0f);
			break;
		}
	}
}

// The linker folded this copy with mover_e::draw (0xfbca0).
void rotor_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	map_e::vf_106(pos);
	rend_pop();
}

void rotor_e::update_local_transforms()
{
	quat_t q;
	q.set(rot_vector, angle);
	matrix_t m;
	q.get_matrix(&m);
	matrix_t inverse = m;
	inverse.transpose();
	mass.axial.translate(mass.r_position);
	mass.axial.mult(&m, &inverse);
}
