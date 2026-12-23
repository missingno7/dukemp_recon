// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/monkey_bar_e.h"
#include "p3/if_rend.h"
#include <string.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_monkey_bar = "monkey_bar";

static vec3_t def_bar_end(0.0f, 0.0f, 0.0f);
static vec3_t def_bar_curve(0.0f, 0.0f, 0.0f);

evalue_def_t monkey_bar_e::evd_bar_curve = { &object_e::evd_useable, "bar_curve", 0, &def_bar_curve, ET_POINT, 0x820, sizeof(vec3_t), -1, offsetof(monkey_bar_e, bar_curve), -1, -1, 0, ME_POINT, 0 };
evalue_def_t monkey_bar_e::evd_bar_end = { &monkey_bar_e::evd_bar_curve, "bar_end", 0, &def_bar_end, ET_POINT, 0x880, sizeof(vec3_t), -1, offsetof(monkey_bar_e, bar_end), -1, -1, 0, ME_POINT, 0 };

monkey_bar_e::monkey_bar_e()
{
	type |= 0x200000;
	type_user |= 1;
	bar_end = def_bar_end;
	bar_curve = def_bar_curve;
	tangents_dirty = true;
	field_a45 = false;
	memset(tangents, 0, sizeof(tangents));
	field_a48 = 0.0f;
	old_pos.set(0.0f, 0.0f, 0.0f);
	velocity.set(0.0f, 0.0f, 0.0f);
	s_role = (ent_role_t)3;
	c_role = (ent_role_t)2;
}

monkey_bar_e::~monkey_bar_e()
{
}

void monkey_bar_e::edit_init()
{
	entity_base_t::edit_init();
	field_a45 = true;
}

void monkey_bar_e::update_local_transforms()
{
	object_e::update_local_transforms();
	tangents_dirty = true;
}

void monkey_bar_e::vf_94(vec3_t *start, vec3_t *end)
{
	update_transforms();
	*start = get_world_pos();
	mass.axial.matrix.mult_point(end, bar_end);
}

void monkey_bar_e::vf_95(vec3_t *start, vec3_t *end)
{
	if (tangents_dirty) {
		vec3_t ends[2], curves[2];
		vf_94(&ends[0], &ends[1]);
		vec3_t delta = ends[1] - ends[0];
		mass.axial.matrix.mult_point(&curves[0], bar_curve);
		curves[0] = curves[0] - ends[0];
		if (curves[0].length() > delta.length() * 0.5f) {
			curves[0].normalize();
			curves[0] *= 0.5f * delta.length();
		}
		curves[1] = curves[0];
		curves[1].normalize();
		cartes_2_ypr(&curves[1], curves[1]);
		curves[0].rotate_yaw(-curves[1][1]);
		curves[1] = ends[1] - ends[0];
		curves[1][1] = 0.0f;
		curves[1].normalize();
		cartes_2_ypr(&curves[1], curves[1]);
		curves[0].rotate_yaw(curves[1][1]);
		tangents[0] = curves[0];
		tangents[1] = ends[1] + tangents[0];
		get_line_point_squaredist(ends[0], ends[1], tangents[1], &curves[0]);
		curves[0] = curves[0] - tangents[1];
		curves[0] *= 2.0f;
		tangents[1] = tangents[1] + curves[0] - ends[1];
		tangents_dirty = false;
	}
	*start = tangents[0];
	*end = tangents[1];
}

void monkey_bar_e::c_handler()
{
	entity_t::c_handler();
	if ((float)server->loc_tdelta > 0.0f) {
		vec3_t ends[2];
		vf_94(&ends[0], &ends[1]);
		if (old_pos.length_squared() > 0.0001f)
			velocity = (ends[0] - old_pos) / (float)server->loc_tdelta;
		old_pos = ends[0];
	}
}

void monkey_bar_e::draw(const vec3_t &view)
{
	if (game_module->sub_e6eb0()) {
		vec3_t ends[2], end_tangents[2], cross[2], points[17], tangent;
		vf_94(&ends[0], &ends[1]);
		vf_95(&end_tangents[0], &end_tangents[1]);
		rend_set_projection_type(PM_FRUSTUM);
		for (int i = 0; i < 17; i++)
			smooth_curve(ends[0], end_tangents[0], ends[1], end_tangents[1], i * 0.0625f, &points[i], &tangent);
		rend_line_strip(0xafaf, points, 17);
		cross[0] = ends[0] + vec3_t(0.0f, 5.0f, 0.0f);
		cross[1] = ends[0] - vec3_t(0.0f, 5.0f, 0.0f);
		rend_line_plain(0xffff, cross[0], cross[1]);
		cross[0] = ends[1] + vec3_t(0.0f, 5.0f, 0.0f);
		cross[1] = ends[1] - vec3_t(0.0f, 5.0f, 0.0f);
		rend_line_plain(0xffff, cross[0], cross[1]);
	}
}

bool monkey_bar_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	if (stricmp(name, "bar_end") == 0 && bar_curve.length_squared() > 0.001) {
		bar_curve = bar_end - mass.r_position;
		bar_curve *= 0.25f;
		bar_curve += mass.r_position;
	}
	set_transforms_dirty();
	return false;
}

int monkey_bar_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	vec3_t saved[2], ends[2], end_tangents[2], tangent;
	saved[0] = bar_end;
	saved[1] = bar_curve;
	bar_end -= get_world_pos();
	bar_curve -= get_world_pos();
	tangents_dirty = true;
	vf_95(&end_tangents[0], &end_tangents[1]);
	vf_94(&ends[0], &ends[1]);
	int i;
	vec3_t *point;
	for (i = 0, point = points; i < 17; i++)
		smooth_curve(ends[0], end_tangents[0], ends[1], end_tangents[1], i * 0.0625f, point++, &tangent);
	commands[0].type = DTE_LINE_STRIP;
	commands[0].offset = 0;
	commands[0].count = 17;
	commands[0].color = 0xff00ffff;
	points[17] = ends[1];
	commands[1].type = DTE_POINT;
	commands[1].offset = 17;
	commands[1].count = 1;
	commands[1].color = 0xff00ffff;
	bar_end = saved[0];
	bar_curve = saved[1];
	return 2;
}

void monkey_bar_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &mass.r_position, sizeof(vec3_t));
	vfs_write(file, tangents, sizeof(tangents));
	vfs_write(file, &old_pos, sizeof(vec3_t));
	vfs_write(file, &velocity, sizeof(vec3_t));
}

void monkey_bar_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &mass.r_position, sizeof(vec3_t));
	vfs_read(file, tangents, sizeof(tangents));
	vfs_read(file, &old_pos, sizeof(vec3_t));
	vfs_read(file, &velocity, sizeof(vec3_t));
	set_transforms_dirty();
}
