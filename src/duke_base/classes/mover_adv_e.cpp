// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/mover_adv_e.h"
#include "game/gen/class_137000.h"
#include "pmd/engine_inline.h"
#include "game/game_types.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include "game/api.h"
#include "p3/if_rend.h"
#include "game/map_resources.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <windows.h>

const char *classname_mover_adv = "mover_adv";

static const int def_damage = 0;
static const int def_damage_type = 1;
static const int def_when_blocked = 2;
static const float def_min_dist = 128.0f;
static const float def_max_dist = 512.0f;
static const bool def_always_collide = false;
static const bool def_no_grab = false;
static const char *enum_damage_type[] = { "Pushing Contact", (const char *)0, "Any Contact", (const char *)1, 0 };
static const char *enum_when_blocked[] = { "Kill", (const char *)0, "Reverse", (const char *)1, "Wait", (const char *)2, 0 };

evalue_def_t mover_adv_e::evd_stop_sound = { mover_e::last_evalue_def(), "stop_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_adv_e, stop_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_run_sound = { &mover_adv_e::evd_stop_sound, "run_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_adv_e, run_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_start_sound = { &mover_adv_e::evd_run_sound, "start_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_adv_e, start_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_min_dist = { &mover_adv_e::evd_start_sound, "min_dist", 0, &def_min_dist, ET_REAL, 0x10, 4, -1, offsetof(mover_adv_e, min_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_adv_e::evd_max_dist = { &mover_adv_e::evd_min_dist, "max_dist", 0, &def_max_dist, ET_REAL, 0x10, 4, -1, offsetof(mover_adv_e, max_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_adv_e::evd_always_collide = { &mover_adv_e::evd_max_dist, "always_collide", 0, &def_always_collide, ET_BOOL, 0x0, 1, -1, offsetof(mover_adv_e, always_collide), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_adv_e::evd_no_grab = { &mover_adv_e::evd_always_collide, "no_grab", 0, &def_no_grab, ET_BOOL, 0x0, 1, -1, offsetof(mover_adv_e, no_grab), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_adv_e::evd_damage = { &mover_adv_e::evd_no_grab, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_adv_e, damage_), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_adv_e::evd_damage_type = { &mover_adv_e::evd_damage, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_adv_e, damage_type), -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t mover_adv_e::evd_when_blocked = { &mover_adv_e::evd_damage_type, "when_blocked", 0, &def_when_blocked, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_adv_e, when_blocked), -1, -1, 0, ME_INT, (void *)enum_when_blocked };
evalue_def_t mover_adv_e::evd_way_sound = { &mover_adv_e::evd_when_blocked, "way_sound", 0, "", ET_SOUND, 0x2, 64, 8, offsetof(mover_adv_e, way_sound), -1, offsetof(mover_adv_e, way_sound_count), 0, ME_STRING, 0 };
evalue_def_t mover_adv_e::evd_path_struct = { &mover_adv_e::evd_way_sound, "path_struct", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"way_point way_rot way_curve way_factor way_pause way_speed way_loop way_loop_on way_ramp_time way_sound" };

mover_adv_e::mover_adv_e()
{
	type |= 0x200000;
	type_user |= 8;
	damage_ = def_damage;
	damage_type = def_damage_type;
	when_blocked = def_when_blocked;
	min_dist = def_min_dist;
	max_dist = def_max_dist;
	always_collide = def_always_collide;
	no_grab = def_no_grab;
	run_element = 0;
	start_element = 0;
	stop_element = 0;
	way_elements = 0;
	start_sound[0] = 0;
	run_sound[0] = 0;
	stop_sound[0] = 0;
	touch_time = 0.0f;
	way_sound = 0;
	way_sound_count = 0;
	mass.physics = true;
}

mover_adv_e::~mover_adv_e()
{
	mem_sys_free(way_sound);
}

void mover_adv_e::pre_init()
{
	mover_e::pre_init();
	max_dist = max(max_dist, min_dist + 1.0f);
	if (run_sound[0])
		run_element = snd_new(run_sound, 5, server);
	if (start_sound[0])
		start_element = snd_new(start_sound, 1, server);
	if (stop_sound[0])
		stop_element = snd_new(stop_sound, 1, server);
	way_elements = (snd_element_t **)mem_sys_alloc(((mover_adv_e *)path)->way_sound_count * sizeof(snd_element_t *));
	for (unsigned int i = 0; i < ((mover_adv_e *)path)->way_sound_count; i++) {
		way_elements[i] = 0;
		if (((mover_adv_e *)path)->way_sound[i][0])
			way_elements[i] = snd_new(((mover_adv_e *)path)->way_sound[i], 1, server);
	}
	if (mesh_item) {
		vec3_t start(-99999.0f, -99999.0f, -99999.0f);
		vec3_t end(99999.0f, 99999.0f, 99999.0f);
		find_boxes(start, end);
		mesh_table_t *model = (mesh_table_t *)mesh_item->get_mem_fix();
		vec3_t points[3];
		int material;
		if (model->count <= 0 || !next_triangle(&points[0], &points[1], &points[2], &material))
			mass.physics = false;
		mesh_item->unfix(1);
	}
}

void mover_adv_e::pre_destroy()
{
	mover_e::pre_destroy();
	if (run_element)
		snd_delete(run_element);
	if (start_element)
		snd_delete(start_element);
	if (stop_element)
		snd_delete(stop_element);
	for (unsigned int i = 0; i < ((mover_adv_e *)path)->way_sound_count; i++) {
		if (way_elements[i])
			snd_delete(way_elements[i]);
	}
	mem_sys_free(way_elements);
	way_elements = 0;
}

void mover_adv_e::handler()
{
	float previous = ramp;
	mover_e::handler();
	if (ramp > 0.0f && run_element) {
		update_sound(&run_element, -1);
		if (!snd_playing(run_element))
			snd_play(run_element);
	} else if (run_element && snd_playing(run_element)) {
		snd_stop(run_element);
	}
	if (previous != ramp) {
		if (ramp > 0.0f && previous == 0.0f && start_element) {
			update_sound(&start_element, -1);
			snd_play(start_element);
		}
		if (ramp == 0.0f && previous > 0.0f && stop_element) {
			update_sound(&stop_element, -1);
			snd_play(stop_element);
		}
	}
	for (unsigned int i = 0; i < ((mover_adv_e *)path)->way_sound_count; i++)
		update_sound(&way_elements[i], i);
}

void mover_adv_e::physics()
{
	mover_e::physics();
}

void mover_adv_e::update_sound(snd_element_t **element, int point)
{
	if (*element) {
		if (point == -1)
			snd_position(*element, get_world_pos());
		else
			snd_position(*element, path->way_point[point]);
		snd_distances(*element, min_dist, max_dist);
	}
}

void mover_adv_e::vf_118(int point)
{
	mover_e::vf_118(point);
	if (((mover_adv_e *)path)->way_sound_count > (unsigned int)point && ((mover_adv_e *)path)->way_sound[point][0])
		snd_play(way_elements[point]);
}

void mover_adv_e::vf_116()
{
	mover_e::vf_116();
}

void mover_adv_e::touch(colldesc_t *desc)
{
	object_e::touch(desc);
	if (desc && desc->entity && desc->entity->type & 2)
		touch_time = (float)server->loc_time;
	if (damage_type == 1 || (damage_type == 0 && desc->field_34)) {
		float amount = (float)damage_;
		if (damage_ > 0 && desc->entity->type & 2)
			((class_137000 *)desc->entity)->vf_102(2, amount, velocity, this, this);
	}
}

int mover_adv_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	return mover_e::edit_draw(commands, points, state, view);
}

void mover_adv_e::edit_set_initial(evalue_def_t *def, int index)
{
	mover_e::edit_set_initial(def, index);
}

bool mover_adv_e::edit_evalue_valid(evalue_def_t *def)
{
	char valid = 0;
	if (!strcmp(def->name, "min_dist") || !strcmp(def->name, "max_dist")) {
		if (run_sound[0])
			valid = true;
		if (stop_sound[0])
			valid = true;
		if (start_sound[0])
			valid = true;
		for (unsigned int i = 0; i < way_sound_count; i++) {
			if (way_sound[i][0])
				valid = true;
		}
		return valid;
	}
	return mover_e::edit_evalue_valid(def);
}

void mover_adv_e::draw(const vec3_t &camera)
{
	update_transforms();
	mover_e::draw(camera);
	if (!mesh_item)
		return;
	mesh_table_t *model = (mesh_table_t *)mesh_item->get_mem_fix();
	if (!model)
		return;
	mass.physics = always_collide;
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	for (int i = 0; i < (int)model->count; i++) {
		mesh_t *mesh = model->meshes[i];
		if (mesh) {
			if ((mesh->max_dist && rend_sphere_visible_dist(mesh->center, mesh->radius, (float)mesh->max_dist)) || rend_sphere_visible(mesh->center, mesh->radius))
				mass.physics = true;
		}
	}
	rend_pop();
	if (touch_time > 0.0f && (float)server->loc_time - touch_time < 1.0)
		mass.physics = true;
	mesh_item->unfix(1);
}
