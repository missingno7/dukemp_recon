// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "plugins/basedefs.h"
#include "game/boss_types.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/gen/boss_mechnukem_e.h"
#include "game/gen/actor_proj_mduke_ray_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/utility_track_e.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include <float.h>
#include <stddef.h>
#include <string.h>

const char *classname_boss_mechnukem = "boss_mechnukem";

static const double FOREVER = FLT_MAX;	// name ours; an object in the read-only data of the original

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_mechnukem_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t boss_mechnukem_e::evd_final_track = { &boss_mechnukem_e::evd_rotation, "final_track", 0, "", ET_STRING, 0x0, 4, -1, offsetof(boss_mechnukem_e, final_track), -1, -1, 0, ME_DSTRING, 0 };

boss_mechnukem_e::boss_mechnukem_e()
{
	if (game_module->sub_e6d10(DEF_BOSSES))
		def = game_module->sub_e6d10(DEF_BOSSES)->find(classname_boss_mechnukem, -1);
	CHECK_DEF();
	strcpy(name, classname_boss_mechnukem);
	vf_98(def->get_anglepoint("dimensions", -1));
	type_user |= 0x800000;
	exact_collision_enabled = true;
	field_a15 = true;
	mass.coll_exact = true;
	gravity_disabled = true;
	mass.physics = false;
	start_final_trans.assign(PA_input);
	start_final_trans.set_type(PT_logical);
	regp(&start_final_trans, "start_final_trans");
	have_pre_draw = true;
	arrived = false;
	track_point = 0;
	track_time = 0.0f;
	attack_anim = 0;
	idle_anim = 0;
	attack_data = 0;
	idle_data = 0;
	ray = 0;
	track_start = 0.0f;
	hand_part = 0;
	track_step = 1;
}

boss_mechnukem_e::~boss_mechnukem_e()
{
}

// The linker folded this copy with boss_mechnukem_head_e::edit_draw (0x5a10).
int boss_mechnukem_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &here = mass.r_position;
	points[point_count] += here;
	points[point_count + 1] = here;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff0000ff;
	point_count += 2;
	command_count++;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff0000ff);
	return command_count;
}

// The linker folded this copy with boss_mechnukem_head_e::edit_draw_3d (0x5b70).
void boss_mechnukem_e::edit_draw_3d(edit_draw_state_t, const vec3_t &pos, const vec3_t &)
{
	if (!model_inst)
		load_model();
	mass.r_position = pos;
	set_transforms_dirty();
	update_transforms();
	draw(get_world_pos());
}

void boss_mechnukem_e::init()
{
	actor_model_e::init();
	load_model();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_any(0x100, 0, false);
	mass.coll_matcher.deny_any(2, 0, false);
	mass.stop_matcher.deny_any(0x100, 0, false);
	mass.stop_matcher.deny_any(2, 0, false);
	spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 128, final_track.get_text());
	track = (utility_track_e *)spawn_search_get();
	spawn_search_stop();
	attack_data = skmod_load_animation("models/e08/monst/mechnukem_hand_attack.grn");
	idle_data = skmod_load_animation("models/e08/monst/mechnukem_idle2.grn");
	ray = (actor_proj_mduke_ray_e *)game_module->sub_e9120(server, classname_actor_proj_mduke_ray, 0);
	ray->init();
	if (model_inst)
		hand_part = skmod_get_part_index(model_inst, "mechnukem_hand");
}

void boss_mechnukem_e::destroy()
{
	actor_model_e::destroy();
	if (attack_data) {
		skmod_unload_animation(attack_data);
	}
	attack_data = 0;
	if (idle_data) {
		skmod_unload_animation(idle_data);
	}
	idle_data = 0;
}

// A `skin_path' of the definition is "shader;part".
void boss_mechnukem_e::load_model()
{
	char shader[256];
	set_model_skin(def->get_value("model_path", -1), 0);
	for (int i = 0; *def->get_value("skin_path", i); i++) {
		const char *skin = def->get_value("skin_path", i);
		const char *part = strchr(skin, ';') + 1;
		v_strncpy(shader, skin, sizeof(shader));
		shader[part - skin - 1] = 0;
		set_part_skin_by_name(shader, part);
	}
	if (model_inst)
		skmod_set_light_limit(model_inst, 8);
}

void boss_mechnukem_e::s_handler()
{
	entity_t::s_handler();
}

// Leaves on its track when the final begins and reports when it has stopped.
void boss_mechnukem_e::c_handler()
{
	vec3_t pos = mass.r_position;
	float speed = 1.0f;
	vec3_t direction;
	actor_mover_e::c_handler();
	if (track && !arrived && start_final_trans.get_value()) {
		if (start_final_trans.changed) {
			start_final_trans.reset();
			track_start = (float)server->loc_time;
		}
		mass.physics = false;
		track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x61, &speed, &direction);
		set_transforms_dirty();
		if ((float)server->loc_time - track_start > 5.0)
			mass.physics = true;
		if (pos.dist_squared(mass.r_position) < 0.001f) {
			arrived = true;
			start_final_trans.receive(sid, uid, 0);
		}
	}
}

void boss_mechnukem_e::pre_draw()
{
	entity_t::pre_draw();
	update_ray();
}

void boss_mechnukem_e::start_idle()
{
	if (model_inst && idle_data) {
		if (idle_anim)
			skmod_remove_anim(model_inst, idle_anim);
		idle_anim = skmod_add_animation(model_inst, idle_data);
		if (idle_anim)
			skmod_set_anim_parm(model_inst, idle_anim, 3, FOREVER);
	}
}

void boss_mechnukem_e::start_attack()
{
	if (model_inst && attack_data) {
		if (attack_anim)
			skmod_remove_anim(model_inst, attack_anim);
		attack_anim = skmod_add_animation(model_inst, attack_data);
		if (attack_anim)
			skmod_anim_priority(model_inst, attack_anim, 100.0);
	}
}

bool boss_mechnukem_e::attack_finished()
{
	if (attack_anim && !skmod_anim_finished(model_inst, attack_anim))
		return false;
	if (attack_anim)
		skmod_remove_anim(model_inst, attack_anim);
	attack_anim = 0;
	if (ray)
		ray->sub_4a240(0);
	return true;
}

// The ray leaves the finger during the middle part of the attack.
void boss_mechnukem_e::update_ray()
{
	if (attack_anim && model_inst && ray) {
		float time = (float)(skmod_get_time() - skmod_get_anim_parm(model_inst, attack_anim, 0));
		if (time > 0.5 && time < 2.5f) {
			matrix_t finger;
			ray->sub_4a240(1);
			ray->damaging = true;
			int bone = skmod_get_bone_index(model_inst, "Bip01 R Finger11");
			skmod_get_bone_transform(model_inst, bone, &finger);
			finger.mult_point(&ray->ray_start, vec3_t(0.0f, 0.0f, 0.0f));
			ray->ray_start[0] -= 100.0f;
			ray->ray_start[1] += 50.0f;
			ray->ray_start[2] -= 100.0f;
			ray->ray_target = ray->ray_start - vec3_t(2000.0f, 0.0f, 0.0f);
			mass.axial.matrix.mult_point(&ray->ray_start, ray->ray_start);
			mass.axial.matrix.mult_point(&ray->ray_target, ray->ray_target);
			ray->mass.r_position = ray->ray_start;
			ray->set_transforms_dirty();
		} else
			ray->sub_4a240(0);
	}
}

void boss_mechnukem_e::store_user_state(void *file)
{
	int version = 1;
	actor_mover_e::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &track_start, sizeof(track_start));
	vfs_write(file, &arrived, sizeof(arrived));
	vfs_write(file, &track_point, sizeof(track_point));
	vfs_write(file, &track_time, sizeof(track_time));
	vfs_write(file, &track_step, sizeof(track_step));
}

void boss_mechnukem_e::restore_user_state(void *file)
{
	int version;
	actor_mover_e::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &track_start, sizeof(track_start));
	vfs_read(file, &arrived, sizeof(arrived));
	vfs_read(file, &track_point, sizeof(track_point));
	vfs_read(file, &track_time, sizeof(track_time));
	vfs_read(file, &track_step, sizeof(track_step));
}
