// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/loop_forever.h"
#include "game/gen/roach_pod_e.h"
#include <float.h>
#include "game/gen/spawner_entity_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/game_module_t.h"

const char *classname_roach_pod = "roach_pod";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);


evalue_def_t roach_pod_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

roach_pod_e::roach_pod_e()
{
	type_user |= 0x10000000;
	hatch.assign(PA_input);
	hatch.set_type(PT_logical);
	regp(&hatch, "hatch");
	hatched.assign(PA_output);
	hatched.set_type(PT_logical);
	regp(&hatched, "hatched");
	gibbed.assign(PA_output);
	gibbed.set_type(PT_logical);
	regp(&gibbed, "gibbed");
	hatch_data = 0;
	hatched_data = 0;
	mass.physics = 1;
	is_hatched = false;
	health = 25.0f;
	spawner_uid = -1;
	spawner = 0;
	vf_98(vec3_t(15.0f, 23.5f, 15.0f));
	field_c38 = 0.0f;
	hatched_anim = 0;
	field_c58 = -1;
	s_role = NET_authority;
	c_role = NET_simulated;
}

roach_pod_e::~roach_pod_e()
{
}

void roach_pod_e::init()
{
	actor_model_e::init();
	set_model_skin("models/e04/world/roach_egg.grn", "models/e04/world/roach_egg.shd");
	hatch_data = skmod_load_animation("models/e04/world/roach_egg_hatch.grn");
	hatched_data = skmod_load_animation("models/e04/world/roach_egg_hatched.grn");
	(&hatch)->receive(sid, uid, 0);
}

void roach_pod_e::destroy()
{
	if (hatched_anim && model_inst)
		skmod_remove_anim(model_inst, hatched_anim);
	hatched_anim = 0;
	if (hatch_data)
		skmod_unload_animation(hatch_data);
	hatch_data = 0;
	if (hatched_data)
		skmod_unload_animation(hatched_data);
	hatched_data = 0;
	if (spawner)
		spawner->refs--;
	spawner = 0;
	actor_model_e::destroy();
}

void roach_pod_e::sub_72570()
{
	spawn_search("s=%d?u=%d", sid, spawner_uid);
	spawner_entity_e *entity = (spawner_entity_e *)spawn_search_get();
	spawn_search_stop();
	if (!entity || entity->get_classname() != classname_spawner_entity) {
		entity = (spawner_entity_e *)srv_spawn_entity(server, classname_spawner_entity, "roach_pod");
		if (entity) {
			entity->mass.r_position = mass.r_position;
			entity->set_value_size("spawnscript", 1);
			entity->set_value("spawnscript", 0, "scripts/monst/roach.sc");
			entity->spawn_speed = 500.0f;
			entity->spawn_dir = mass.r_position + vec3_t(0.0f, 1.0f, 0.0f);
			entity->init();
		}
	}
	spawner = entity;
	if (entity) {
		spawner_uid = entity->uid;
		entity->refs++;
	}
}

void roach_pod_e::s_handler()
{
	entity_t::s_handler();
	if (!is_hatched && hatch.changed && hatch.value) {
		is_hatched = true;
		net_send_u8(2, true);
	}
}

void roach_pod_e::c_handler()
{
	actor_model_e::c_handler();
	if (!spawner)
		sub_72570();
	field_c38 += (float)server->loc_tdelta;
	if (field_c38 > 5.0f && model_inst && is_hatched && hatched_anim) {
		skmod_remove_anim(model_inst, hatched_anim);
		hatched_anim = 0;
	}
	if (field_c58 > -1) {
		if (field_c58 == 0)
			srv_kill(server, this);
		field_c58--;
	}
}

void roach_pod_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (type == 3 || type == 4)
		return;
	if (!(server->flags & 8))
		return;
	health -= damage;
	if (health <= 0.0f && draw_enabled) {
		draw_enabled = false;
		net_send_u8(1, true);
	}
}

void roach_pod_e::sub_727e0()
{
	sub_72950(get_world_pos() + vec3_t(0.0f, mass.dimensions[1] + 5.0f, 0.0f), false);
	if (model_inst && hatch_data) {
		skmod_anim_t *anim = skmod_add_animation(model_inst, hatch_data);
		if (anim)
			skmod_release_anim(model_inst, anim);
	}
	if (spawner)
		spawner->active.send(sid, uid, 1);
	hatched.send(sid, uid, 1);
	is_hatched = true;
}

void roach_pod_e::sub_728b0()
{
	mass.physics = 0;
	sub_72950(get_world_pos(), true);
	if (!replicated)
		field_c58 = 1;
	gibbed.send(sid, uid, 1);
	if (!is_hatched && game_module->sub_e7060(0))
		game_module->sub_e7060(0)->sub_792f0(1, 0, 1, 1, 0);
}

void roach_pod_e::sub_72950(vec3_t position, bool large)
{
	actor_gibs_e *gibs = (actor_gibs_e *)game_module->sub_e9120(server, classname_actor_gibs, 0);
	if (gibs) {
		gibs->sub_6b5c0("chunks");
		gibs->puss = true;
		gibs->spread = true;
		gibs->force_multiplier = 1.0f;
		if (large) {
			gibs->amount_min = 5;
			gibs->amount_max = 5;
			gibs->size_min = 1.0f;
			gibs->size_max = 1.0f;
			V3_COPY(gibs->space.dp(), mass.dimensions);
			gibs->flare_degree = 180.0f;
		} else {
			gibs->amount_min = 3;
			gibs->amount_max = 3;
			gibs->size_min = 0.5f;
			gibs->size_max = 0.5f;
			gibs->space.mulm(mass.dimensions, 0.2f);
			gibs->flare_degree = 180.0f;
		}
		gibs->mass.r_position = position;
		gibs->init();
	}
}

void roach_pod_e::store_user_state(void *file)
{
	int version = 1;
	actor_model_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &is_hatched, 1);
	vfs_write(file, &health, 4);
	vfs_write(file, &spawner_uid, 4);
}

void roach_pod_e::restore_user_state(void *file)
{
	actor_model_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &is_hatched, 1);
	vfs_read(file, &health, 4);
	vfs_read(file, &spawner_uid, 4);
	if (is_hatched && model_inst && hatched_data) {
		hatched_anim = skmod_add_animation(model_inst, hatched_data);
		if (hatched_anim) {
			skmod_set_anim_parm(model_inst, hatched_anim, 3, loop_forever);
			skmod_release_anim(model_inst, hatched_anim);
		}
	}
}

void roach_pod_e::vf_106(unsigned char message)
{
	switch (message) {
	case 1:
		sub_728b0();
		return;
	case 2:
		sub_727e0();
		return;
	default:
		return;
	}
}

int roach_pod_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &pos = mass.r_position;
	points[point_count] += pos;
	points[point_count + 1] = pos;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff008080;
	point_count += 2;
	command_count++;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff008080);
	return command_count;
}
