// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/pendulum_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <math.h>
#include "plugins/p3_inl.h"

static const int def_direction = 0;
static const float def_speed = 50.0f;
static const bool def_start_running = false;
static const float def_max_angle = 0.0f;
static const bool def_collision = false;
static const char *enum_direction[] = { "around X", (const char *)0, "around Y", (const char *)1, "around Z", (const char *)2, 0 };

evalue_def_t pendulum_e::evd_direction = { class_145ea0::last_evalue_def(), "direction", 0, &def_direction, ET_ENUM, 0x0, sizeof(int), -1, offsetof(pendulum_e, direction), -1, -1, 0, ME_INT, (void *)enum_direction };
evalue_def_t pendulum_e::evd_speed = { &pendulum_e::evd_direction, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(pendulum_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t pendulum_e::evd_start_running = { &pendulum_e::evd_speed, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(pendulum_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t pendulum_e::evd_max_angle = { &pendulum_e::evd_start_running, "max_angle", 0, &def_max_angle, ET_REAL, 0x0, 4, -1, offsetof(pendulum_e, max_angle), -1, -1, 0, ME_REAL, 0 };
evalue_def_t pendulum_e::evd_collision = { &pendulum_e::evd_max_angle, "collision", 0, &def_collision, ET_BOOL, 0x0, 1, -1, offsetof(pendulum_e, collision), -1, -1, 0, ME_BOOL, 0 };

pendulum_e::pendulum_e()
{
	regp(&active, "active");
	regp(&running, "running");
	running.assign((pin_assign_t)2);
	speed = def_speed;
	start_running = false;
	max_angle = def_max_angle;
	direction = 0;
	collision = false;
	type |= 4;
	run_level = 1;
	axis.set(1.0f, 0.0f, 0.0f);
	swing.set(axis, 0.0f);
}

pendulum_e::~pendulum_e()
{
}

evalue_def_t *pendulum_e::get_evalue_root()
{
	return &evd_collision;
}

const char *pendulum_e::get_classname()
{
	return "pendulum";
}

void pendulum_e::init()
{
	object_e::init();
	switch (direction) {
	case 0:
		axis.set(1.0f, 0.0f, 0.0f);
		break;
	case 1:
		axis.set(0.0f, 1.0f, 0.0f);
		break;
	case 2:
		axis.set(0.0f, 0.0f, 1.0f);
		break;
	}
	if (start_running != 0.0f)
		active.receive(sid, uid, start_running);
	mass.physics = collision;
}

// The linker folded this copy with mover_e::draw (0xfbca0).
void pendulum_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	map_e::vf_106(pos);
	rend_pop();
}

void pendulum_e::handler()
{
	float time = (float)server->loc_time;
	class_145ea0::handler();
	if (active.changed) {
		active.reset();
		if (active.value)
			running.send(sid, uid, 1);
		else
			running.send(sid, uid, 0);
	}
	if (active.value) {
		swing.set(axis, (float)sin(DEG2RAD(speed) * time) * max_angle);
		set_transforms_dirty();
	}
}

void pendulum_e::update_local_transforms()
{
	matrix_t m;
	swing.get_matrix(&m);
	matrix_t inverse = m;
	inverse.transpose();
	mass.axial.translate(mass.r_position);
	mass.axial.mult(&m, &inverse);
}

void pendulum_e::system()
{
	entity_t::system();
}
