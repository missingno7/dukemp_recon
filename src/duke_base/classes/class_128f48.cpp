// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_128f48.h"
#include "game/gen/game_module_t.h"
#include "game/gen/particles_e.h"

#include "game/gen/actor_player_e.h"
#include "game/game_state.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/class_138490.h"
#include "game/kill_stats.h"
extern const char *classname_actor_proj_glopp;

monst_anim_set_t class_128f48::anims;
static const char *drool_class = "particles";	// name ours

class_128f48::class_128f48()
{
	field_bdc = 0;
	field_eec = false;
	monst_type = 9;
	flags.can_morph = true;
	flags.bit_14 = true;
	drool = 0;
}

class_128f48::~class_128f48()
{
}

void class_128f48::init()
{
	class_12b838::init();
	attack_sound = snd_new("sounds/e04/monst/gloppoid_attack.ogg", 1, server);
	if (attack_sound)
		snd_distances(attack_sound, 500.0f, 1500.0f);
	ambient_sound = snd_new("sounds/e04/monst/gloppoid_ambient.ogg", 5, server);
	sounds.voice[MSND_PAIN].set("sounds/e04/monst/gloppoid_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_DEATH].set("sounds/e04/monst/gloppoid_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_NOTICE].set("sounds/e04/monst/gloppoid_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;
	visited = false;
	passing = false;
	pass_blocked = false;
	visiting = false;
	gravity_disabled = true;
	attack_rate = 2.0f;
	idle_delay = 0.5f;
	pass_dist = 300.0f;
	charge = 0.0f;
	charged = true;
	last_dist = 0.0f;
	next_pass_time = 0.0f;
	if (get_classname() == classname_monst_gloppoid1)
		skmod_set_part_visible_by_name(model_inst, "gloppoid_extras", false);

	drool = (particles_e *)game_module->sub_e9120(server, drool_class, 0);
	drool->rate_min = 3.0f;
	drool->rate_max = 4.0f;
	drool->spawn_min = 1;
	drool->spawn_max = 1;
	drool->life_span_max = 1.5f;
	drool->life_span_min = 1.2f;
	drool->scale_min = 15;
	drool->scale_max = 25;
	drool->radius = 5.0f;
	drool->max_particles = 30;
	drool->acceleration_min.set(0.0f, -10.0f, 0.0f);
	drool->acceleration_max.set(0.0f, -20.0f, 0.0f);
	drool->set_value("alpha_delta_graph", "0,-100");
	drool->set_value("scale_delta_graph", "0,100");
	drool->velocity_min = 0.0f;
	drool->velocity_max = 0.0f;
	drool->velocity_dir.set(0.0f, -10.0f, 0.0f);
	drool->set_value("bitmap", "shaders/particles/glopptest.shd");
	drool->mass.r_position.set(0.0f, 0.0f, 0.0f);
	drool->collide = false;
	drool->alpha_type = 1;
	strcpy(drool->name, "gloppoid drool");
	drool->init();
	drool->rate_max = 0.0f;
	drool->rate_min = 0.0f;

	// load the resources of the projectile
	entity_t *proj = srv_spawn_entity(server, classname_actor_proj_glopp, 0);
	if (proj) {
		proj->init();
		srv_kill(server, proj);
	}
}

void class_128f48::destroy()
{
	if (attack_sound) {
		snd_delete(attack_sound);
		attack_sound = 0;
	}
	if (ambient_sound) {
		snd_delete(ambient_sound);
		ambient_sound = 0;
	}
	if (drool) {
		srv_kill(server, drool);
		drool = 0;
	}
	class_12b838::destroy();
}

void class_128f48::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	sub_20130();
	if (flags.dead == true)
		return;
	if (flags.alert)
		visited = false;
	if (charged) {
		charge -= (float)server->loc_tdelta * 10.0f;
		if (charge < 0.0f) {
			charge = 0.0f;
			charged = false;
			sub_206b0();
		}
	}
	if (ambient_sound)
		snd_position(ambient_sound, get_world_pos());
	last_dist = get_world_pos().dist_squared(destination);
}

void class_128f48::vf_107(double a1, unsigned char a2)
{
	class_12b838::vf_107(a1, a2);
	if (!flags.dead && ambient_sound) {
		if (!snd_playing(ambient_sound)) {
			snd_play(ambient_sound);
		}
	}
}

void class_128f48::vf_154()
{
	if (!charged && !visited && !visiting && (rand() & 255) == 255) {
		object_e *target = game_module->sub_e6cf0(server)->sub_c5350(this);
		if (target && target->get_world_pos().dist_squared(get_world_pos()) < 500.0f * 500.0f) {
			vec3_t to = target->get_world_pos();
			to[1] += mass.dimensions[1];
			vf_182(to);
			visiting = true;
		}
	}
	if (!visited && visiting) {
		if (vf_181(&destination)) {
			visited = true;
			state = 1;
			mass.c_rotation[0] = mass.c_rotation[2] = 0.0f;
			set_transforms_dirty();
			return;
		}
		if (last_dist <= get_world_pos().dist_squared(destination)) {
			visiting = false;
			return;
		}
		state = 6;
		return;
	}
	if (charged) {
		if (state == 3)
			state = 1;
		else if (state == 6)
			state = 5;
		else if (state == 13)
			state = 12;
	}
	if (!visiting)
		class_12b838::vf_154();
	if (visited)
		state = 1;
	if (charged) {
		if (state == 1)
			state = 3;
		else if (state == 5)
			state = 6;
		else if (state == 12)
			state = 13;
	}
}

void class_128f48::vf_152()
{
	float now = server->loc_time;
	if (anim >= 24 && anim <= 40)
		return;
	if (state == 14)
		return;
	if (passing && ((vf_181(&destination) && now > next_attack_time) || last_dist <= get_world_pos().dist_squared(destination))) {
		if (!vf_158(player->mass.r_position) && anim != 13 && anim != 14 && state != 12 && state != 13) {
			flags.want_turn = true;
			return;
		}
		if (anim != 13 && anim != 14 && state != 12 && state != 13) {
			pass_blocked = false;
			passing = false;
			state = 14;
			next_pass_time = now + 5.0f - game_module->state->difficulty;
			mass.c_rotation[0] = mass.c_rotation[2] = 0.0f;
		}
		return;
	}
	if (next_pass_time > now) {
		state = 3;
		return;
	}
	if (!passing)
		sub_1fe90();
	else
		state = 6;
}

void class_128f48::vf_153()
{
	if (passing)
		vf_152();
	else if (flags.turn_clear)
		flags.want_turn = true;
}

void class_128f48::vf_151()
{
	if (passing) {
		vf_152();
		return;
	}
	vec3_t to = mass.r_position;
	if (vf_156()) {
		to[1] += 30.0f;
	} else if (vf_157()) {
		to[1] -= 30.0f;
	} else {
		if (!flags.sees_player && (!player || player->field_b20 != field_b20)) {
			if (vf_181(0) || (float)server->loc_time > next_state_time) {
				if (rand() & 1)
					vf_182(vf_184(-1));
				else
					state = 3;
				next_state_time = (float)server->loc_time + 4.0f;
			}
		} else {
			sub_1fe90();
		}
		return;
	}
	if (vec3_cmp(to, mass.r_position) == 1)
		state = 6;
	else
		state = 3;
	vf_182(to);
}

void class_128f48::vf_170()
{
	if (visited && anim != 8) {
		next_anim = 8;
	} else {
		class_12b838::vf_170();
	}
}

void class_128f48::sub_1fe90()
{
	if ((float)server->loc_time < next_pass_time)
		return;
	vec3_t to;
	to = mass.r_position - player->mass.r_position;
	to[1] = 0.0f;
	vec3_normalize_fast(&to, to);
	to *= pass_dist;
	to += player->mass.r_position;
	flags.turn_clear = false;
	vec3_t rotation = mass.c_rotation;
	to[1] += 60.0f;
	state = 6;
	vf_182(to);
	mass.c_rotation = rotation;
	set_transforms_dirty();
	if (!vf_158(to))
		pass_blocked = true;
	last_dist = get_world_pos().dist_squared(destination) + 0.1f;
	passing = true;
}

void class_128f48::vf_166()
{
	if (!passing) {
		class_12b838::vf_166();
	}
}

bool class_128f48::vf_157()
{
	if (!player)
		return false;
	bool result = false;
	float height = mass.r_position[1] - player->mass.r_position[1];
	if (!flags.alert) {
		if (player->on_ground && height > 150.0f)
			result = true;
	} else {
		if (player->on_ground && height > 300.0f)
			result = true;
	}
	return result;
}

bool class_128f48::vf_158(const vec3_t &a1)
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	vec3_t to;
	to = a1 - get_world_pos();
	vec3_normalize_fast(&to, to);
	if ((to ^ direction) < 0.0f)
		return false;
	return true;
}

void class_128f48::vf_186()
{
	for (int angle = 30; angle > -15; angle -= 15) {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		direction = direction.rotate_delta(vec3_t((float)angle, 0.0f, 0.0f));
		actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)srv_spawn_entity(server, classname_actor_proj_glopp, 0);
		if (glopp) {
			glopp->mass.r_position = get_world_pos();
			cartes_2_ypr(&glopp->mass.c_rotation, direction);
			glopp->field_c38 = 500.0f;
			glopp->field_c3c = 500.0f;
			glopp->field_c34 = 0.0f;
			glopp->init();
			glopp->damage = damage_ranged;
			if (charged)
				glopp->damage *= 2.0f;
			glopp->sub_39000(this, 10.0f, true, false);
		}
	}
	if (attack_sound) {
		snd_position(attack_sound, mass.r_position);
		snd_play(attack_sound);
	}
}

void class_128f48::vf_192(bool a1, bool a2, int a3, int a4)
{
	charge = 0.0f;
	charged = false;
	sub_206b0();
	mass.c_rotation[2] = 0.0f;
	mass.c_rotation[0] = 0.0f;
	class_12b838::vf_192(a1, a2, a3, a4);
	if (ambient_sound) {
		if (snd_playing(ambient_sound)) {
			snd_stop(ambient_sound);
		}
	}
	if (attack_sound) {
		if (snd_playing(attack_sound)) {
			snd_stop(attack_sound);
		}
	}
}

void class_128f48::vf_199(int a1)
{
	class_12b838::vf_199(a1);
	if (charged) {
		anim_speed += anim_speed;
	}
}

void class_128f48::vf_201(int a1)
{
	if (a1 != 8) {
		class_12b838::vf_201(a1);
		if (a1 == 27)
			state = 3;
	} else {
		visited = false;
		visiting = false;
		if (charge == 0.0f)
			sub_20630();
		charge += 100.0f;
		charged = true;
	}
}

void class_128f48::store_user_state(void *file)
{
	int version = 1;
	double now = server->loc_time;
	float time;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &charge, sizeof(charge));
	vfs_write(file, &last_dist, sizeof(last_dist));
	float t = now;
	time = next_pass_time - t;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &pass_blocked, sizeof(pass_blocked));
	vfs_write(file, &passing, sizeof(passing));
	vfs_write(file, &visiting, sizeof(visiting));
	vfs_write(file, &visited, sizeof(visited));
	vfs_write(file, &charged, sizeof(charged));
	class_12c288::store_user_state(file);
}

void class_128f48::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &charge, sizeof(charge));
	vfs_read(file, &last_dist, sizeof(last_dist));
	vfs_read(file, &next_pass_time, sizeof(next_pass_time));
	vfs_read(file, &pass_blocked, sizeof(pass_blocked));
	vfs_read(file, &passing, sizeof(passing));
	vfs_read(file, &visiting, sizeof(visiting));
	vfs_read(file, &visited, sizeof(visited));
	vfs_read(file, &charged, sizeof(charged));
	class_12c288::restore_user_state(file);
}

void class_128f48::vf_205()
{
	next_pass_time += (float)server->loc_time;
	class_12b838::vf_205();
}

void class_128f48::draw(const vec3_t &a1)
{
	class_12b838::draw(a1);
}

void class_128f48::sub_20630()
{
	const char *skin;
	if (get_classname() == classname_monst_gloppoid1)
		skin = "models/e04/monst/gloppoid1_charge_fx.shd";
	else if (get_classname() == classname_monst_gloppoid2)
		skin = "models/e04/monst/gloppoid2_charge_fx.shd";
	else
		skin = "models/e04/monst/gloppoid3_charge_fx.shd";
	set_part_skin_by_name("gloppoid", skin);
	set_part_skin_by_name("armor", skin);
	set_part_skin_by_name("spines", skin);
	set_part_skin_by_name("gloppoid_extras", skin);
}

void class_128f48::sub_206b0()
{
	skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_spines.shd", "spines");
	skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_extras.shd", "gloppoid_extras");
	skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_wing.shd", "wings");
	if (get_classname() == classname_monst_gloppoid1) {
		skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid1.shd", "gloppoid");
		skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid1.shd", "armor");
	} else {
		if (get_classname() == classname_monst_gloppoid2) {
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid2.shd", "gloppoid");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid2.shd", "armor");
		} else {
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3.shd", "gloppoid");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3.shd", "armor");
		}
	}
}

void class_128f48::sub_20130()
{
	if (drool) {
		if (!flags.dead) {
			drool->mass.r_position.set(0.0f, -10.0f, 20.0f);
			mult_point_matrix(&drool->mass.r_position, &drool->mass.r_position, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			drool->set_transforms_dirty();
			drool->rate_max = 4.0f;
			drool->rate_min = 3.0f;
		} else {
			drool->rate_max = 0.0f;
			drool->rate_min = 0.0f;
		}
	}
}
