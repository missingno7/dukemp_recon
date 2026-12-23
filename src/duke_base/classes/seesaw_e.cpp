// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/seesaw_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include <math.h>
#include <stddef.h>

const char *classname_seesaw = "seesaw";

static const float def_cycle_time = 1.0f;
static const int def_rot_type = 1;
static const bool def_start_active = true;
static const bool def_outside_lit = true;
static const char *enum_rot_type[] = { "Linear", (const char *)0, "Smooth", (const char *)1, 0 };
static vec3_t rot_begin_default(0.0f, 0.0f, 0.0f);
static vec3_t rot_end_default(0.0f, 0.0f, 0.0f);

evalue_def_t seesaw_e::evd_rot_begin = { class_145ea0::last_evalue_def(), "rot_begin", 0, &rot_begin_default, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(seesaw_e, rot_begin), -1, -1, 0, ME_POINT, 0 };
evalue_def_t seesaw_e::evd_rot_end = { &seesaw_e::evd_rot_begin, "rot_end", 0, &rot_end_default, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(seesaw_e, rot_end), -1, -1, 0, ME_POINT, 0 };
evalue_def_t seesaw_e::evd_cycle_time = { &seesaw_e::evd_rot_end, "cycle_time", 0, &def_cycle_time, ET_REAL, 0x0, 4, -1, offsetof(seesaw_e, cycle_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t seesaw_e::evd_rot_type = { &seesaw_e::evd_cycle_time, "rot_type", 0, &def_rot_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(seesaw_e, rot_type), -1, -1, 0, ME_INT, (void *)enum_rot_type };
evalue_def_t seesaw_e::evd_start_active = { &seesaw_e::evd_rot_type, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(seesaw_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t seesaw_e::evd_outside_lit = { &seesaw_e::evd_start_active, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(seesaw_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

seesaw_e::seesaw_e()
{
	type |= 0x200000;
	rot_begin = rot_begin_default;
	rot_end = rot_end_default;
	cycle_time = def_cycle_time;
	rot_type = def_rot_type;
	start_active = def_start_active;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	to_begin.assign(PA_input);
	to_begin.set_type(PT_logical);
	regp(&to_begin, "to_begin");
	to_end.assign(PA_input);
	to_end.set_type(PT_logical);
	regp(&to_end, "to_end");
	to_middle.assign(PA_input);
	to_middle.set_type(PT_logical);
	regp(&to_middle, "to_middle");
	cycling.assign(PA_output);
	cycling.set_type(PT_logical);
	regp(&cycling, "cycling");
	on_begin.assign(PA_output);
	on_begin.set_type(PT_logical);
	regp(&on_begin, "on_begin");
	on_end.assign(PA_output);
	on_end.set_type(PT_logical);
	regp(&on_end, "on_end");
	on_middle.assign(PA_output);
	on_middle.set_type(PT_logical);
	regp(&on_middle, "on_middle");
	start_time = 0.0f;
	from = 0;
	to = 0;
	mass.physics = 1;
	outside_lit = true;
}

seesaw_e::~seesaw_e()
{
}

void seesaw_e::pre_init()
{
	class_145ea0::pre_init();
	vec3_lerp(&rot_middle, &rot_begin, &rot_end, 0.5f);
	active.receive(sid, uid, start_active);
}

void seesaw_e::pre_destroy()
{
	object_e::pre_destroy();
}

void seesaw_e::set_rotation(const vec3_t &rotation)
{
	mass.c_rotation = rotation;
	set_transforms_dirty();
}

void seesaw_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}

void seesaw_e::start(int target)
{
	start_time = (float)server->loc_time;
	switch (target) {
	case SEESAW_OTHER_END:
		if ((mass.c_rotation - rot_end).length_squared() < (mass.c_rotation - rot_begin).length_squared()) {
			from = &rot_end;
			to = &rot_begin;
		} else {
			from = &rot_begin;
			to = &rot_end;
		}
		break;
	case SEESAW_BEGIN:
		rot_start = mass.c_rotation;
		from = &rot_start;
		to = &rot_begin;
		break;
	case SEESAW_END:
		rot_start = mass.c_rotation;
		from = &rot_start;
		to = &rot_end;
		break;
	case SEESAW_MIDDLE:
		rot_start = mass.c_rotation;
		from = &rot_start;
		to = &rot_middle;
		break;
	}
}

// The assignments are in the original: it always reports the begin.
void seesaw_e::arrived()
{
	if (to = &rot_begin)
		on_begin.send(sid, uid, 1);
	else if (to = &rot_end)
		on_end.send(sid, uid, 1);
	else if (to = &rot_middle)
		on_middle.send(sid, uid, 1);
}

void seesaw_e::handler()
{
	class_145ea0::handler();
	if (from && to) {
		if (!cycling.value)
			cycling.send(sid, uid, 1);
		float t = (float)server->loc_time - start_time;
		if (t > cycle_time) {
			set_rotation(*to);
			arrived();
			if (active.value) {
				start(SEESAW_OTHER_END);
			} else {
				to = 0;
				from = 0;
			}
		} else {
			if (rot_type == 0)
				t = t / cycle_time;
			else if (rot_type == 1)
				t = 1.0f - ((float)cos(t / cycle_time * 3.1415927f) + 1.0f) * 0.5f;
			vec3_t rotation;
			vec3_lerp(&rotation, from, to, t);
			set_rotation(rotation);
		}
	}
	if (active.changed) {
		active.reset();
		if (active.value)
			start(SEESAW_OTHER_END);
	}
	if (to_begin.changed) {
		to_begin.reset();
		if (to_begin.value)
			start(SEESAW_BEGIN);
	}
	if (to_end.changed) {
		to_end.reset();
		if (to_end.value)
			start(SEESAW_END);
	}
	if (to_middle.changed) {
		to_middle.reset();
		if (to_middle.value)
			start(SEESAW_MIDDLE);
	}
	if (from && to && !cycling.value)
		cycling.send(sid, uid, 1);
	else if ((!from || !to) && cycling.value)
		cycling.send(sid, uid, 0);
}

int seesaw_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &pos)
{
	int count = 0;
	if (state == DSE_SELECTED || state == DSE_GHOST) {
		points[0] = mass.r_position;
		points[1] = mass.r_position + vec3_t(0.0f, 0.0f, 100.0f);
		commands[0].type = DTE_LINE;
		commands[0].offset = 0;
		commands[0].count = 1;
		commands[0].color = 0xffffffff;
		count = 1;
	}
	return count;
}
