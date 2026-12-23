// First draft by tools/classgen.py, maintained by hand; names: see the headers.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/gen/particles_e.h"
#include "game/menu_command.h"
#include "game/gen/class_128f48.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/game_state.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/class_138490.h"
#include "game/ai_server.h"
#include "game/gen/monst_gloppoid1_e.h"
#include "game/gen/monst_gloppoid2_e.h"
#include "game/gen/monst_gloppoid3_e.h"
#include "p3/if_rend.h"
#include "game/gen/monst_gloppoidB_e.h"

extern const char *classname_actor_proj_glopp;

const char *classname_monst_gloppoid1 = "monst_gloppoid1";
const char *classname_monst_gloppoid2 = "monst_gloppoid2";
const char *classname_monst_gloppoid3 = "monst_gloppoid3";
const char *classname_monst_gloppoidB = "monst_gloppoidB";

monst_anim_set_t class_128f48::anims;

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

	drool = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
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

void class_128f48::vf_107(double time, unsigned char type)
{
	class_12b838::vf_107(time, type);
	if (!flags.dead && ambient_sound) {
		if (!snd_playing(ambient_sound)) {
			snd_play(ambient_sound);
		}
	}
}

void class_128f48::vf_154()
{
	if (!charged && !visited && !visiting && (rand() & 255) == 255) {
		object_e *target = game_module->sub_e6cf0(server)->nearest_target(this);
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

bool class_128f48::vf_158(const vec3_t &point)
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	vec3_t to;
	to = point - get_world_pos();
	vec3_normalize_fast(&to, to);
	if ((to ^ direction) < 0.0f)
		return false;
	return true;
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

// Direction of view for a rotation. The helper is an assumption: with it the bytes agree, with the call written in place
// another imported function is kept in a register.
static inline void get_direction(vec3_t *direction, const vec3_t &rotation)
{
	ypr_2_cartes(direction, rotation);
}

// Three shots: 30, 15 and 0 degrees beside the direction of view.
void class_128f48::vf_186()
{
	for (int i = 2; i > -1; i--) {
		vec3_t direction;

		get_direction(&direction, mass.c_rotation);
		direction = direction.rotate_delta(vec3_t((float)(i * 15), 0.0f, 0.0f));

		actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)srv_spawn_entity(server, classname_actor_proj_glopp, 0);

		if (glopp) {
			glopp->mass.r_position = get_world_pos();
			cartes_2_ypr(&glopp->mass.c_rotation, direction);
			glopp->min_speed = 500.0f;
			glopp->max_speed = 500.0f;
			glopp->spread = 0.0f;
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

void class_128f48::vf_192(bool gib, bool in_front, int chance, int type)
{
	charge = 0.0f;
	charged = false;
	sub_206b0();
	mass.c_rotation[2] = 0.0f;
	mass.c_rotation[0] = 0.0f;
	class_12b838::vf_192(gib, in_front, chance, type);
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

void class_128f48::vf_199(int anim)
{
	class_12b838::vf_199(anim);
	if (charged) {
		anim_speed += anim_speed;
	}
}

// 8 charges the gloppoid and does not reach the base class.
void class_128f48::vf_201(int anim)
{
	if (anim != 8)
		class_12b838::vf_201(anim);

	if (anim == 8) {
		visited = false;
		visiting = false;
		if (charge == 0.0f)
			sub_20630();
		charge += 100.0f;
		charged = true;
	} else if (anim == 27) {
		state = 3;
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

void class_128f48::draw(const vec3_t &camera)
{
	class_12b838::draw(camera);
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
	} else if (get_classname() == classname_monst_gloppoid2) {
		skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid2.shd", "gloppoid");
		skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid2.shd", "armor");
	} else {
		skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3.shd", "gloppoid");
		skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3.shd", "armor");
	}
}

void monst_gloppoid3_e::init()
{
	class_128f48::init();
	full_health = health;
	cloaked = false;
	cloak_time = 0.0f;
	uncloak_time = 0.0f;
	cloak_rate = 100.0f;
	cloak_shader = false;
	fading_in = true;
}

void monst_gloppoid3_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_128f48::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (flags.dead)
		return;
	float now = server->loc_time;
	float ratio = 1.0f;
	if (health > 0.0f)
		ratio = full_health / health;
	int chance = rand() % 100;
	if (cloaked) {
		if (now > uncloak_time) {
			cloaked = false;
			uncloak_time = now;
		}
	} else if (chance * ratio > 75.0f && cloak_alpha >= 0.9f) {
		cloaked = true;
		cloak_time = now;
		float delay = (rand() % 100) * 0.01f;
		uncloak_time = delay * ratio * 30.0f + now;
	}
	sub_20940();
}

void monst_gloppoid3_e::sub_20940()
{
	float now = server->loc_time;
	float alpha;
	if (cloaked) {
		alpha = 1.0f - (1.0f - cloak_time / now) * cloak_rate;
		if (alpha > 0.01f && !cloak_shader && cloak_alpha > 0.01f) {
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
			uncloak_time += (float)server->loc_tdelta;
			return;
		}
		if (!cloak_shader && cloak_alpha > 0.01f) {
			alpha = cloak_alpha - (rand() % 200) * 0.0001f;
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
			return;
		}
		if (!cloak_shader) {
			cloak_shader = true;
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3_cloak.shd", "gloppoid");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_spines_cloak.shd", "spines");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3_cloak.shd", "armor");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_extras_cloak.shd", "gloppoid_extras");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_wing_cloak.shd", "wings");
			set_alpha(0.0f);
			fading_in = true;
			cloak_alpha = 0.0f;
			return;
		}
		if (fading_in) {
			cloak_alpha += (rand() % 200) * 0.0001f;
			alpha = cloak_alpha;
			if (alpha > 1.0f) {
				fading_in = false;
				cloak_alpha = 1.0f;
				alpha = 1.0f;
			}
		} else {
			cloak_alpha -= (rand() % 200) * 0.0001f;
			alpha = cloak_alpha;
			if (alpha <= 0.0f) {
				fading_in = true;
				cloak_alpha = 0.0f;
				alpha = 0.0f;
			}
		}
		field_b64 = alpha;
		set_alpha(alpha);
	} else {
		if (!cloak_shader) {
			alpha = -((1.0f - now / uncloak_time) * cloak_rate);
			if (alpha > 0.01f) {
				if (alpha <= 1.0f && alpha - cloak_alpha < 0.01) {
					cloak_alpha = alpha;
					field_b64 = alpha;
					set_alpha(alpha);
					cloak_time += (float)server->loc_tdelta;
					return;
				}
				if (!(cloak_alpha < 0.01f)) {
					if (alpha >= 1.0f && cloak_alpha >= 1.0f) {
						alpha = 1.0f;
						cloak_alpha = alpha;
						field_b64 = alpha;
						set_alpha(alpha);
						return;
					}
					if (cloak_alpha < 1.0f) {
						alpha = cloak_alpha + (rand() % 400) * 0.0001f;
						cloak_alpha = alpha;
						field_b64 = alpha;
						set_alpha(alpha);
					}
					return;
				}
			}
			alpha = 0.01f;
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
			cloak_time += (float)server->loc_tdelta;
			return;
		}
		alpha = 1.0f - (1.0f - cloak_time / now) * cloak_rate;
		if (alpha > 0.01f && cloak_alpha > 0.01f) {
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
		} else if (cloak_alpha > 0.01f) {
			alpha = cloak_alpha - (rand() % 200) * 0.0001f;
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
		} else {
			cloak_shader = false;
			sub_206b0();
			set_alpha(0.0f);
		}
	}
}

void monst_gloppoid3_e::store_user_state(void *file)
{
	int version = 1;
	float now = server->loc_time;
	float time;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &cloaked, sizeof(cloaked));
	vfs_write(file, &cloak_shader, sizeof(cloak_shader));
	vfs_write(file, &fading_in, sizeof(fading_in));
	vfs_write(file, &full_health, sizeof(full_health));
	vfs_write(file, &cloak_alpha, sizeof(cloak_alpha));
	time = cloak_time - now;
	vfs_write(file, &time, sizeof(time));
	time = uncloak_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &cloak_rate, sizeof(cloak_rate));
	class_128f48::store_user_state(file);
}

void monst_gloppoid3_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &cloaked, sizeof(cloaked));
	vfs_read(file, &cloak_shader, sizeof(cloak_shader));
	vfs_read(file, &fading_in, sizeof(fading_in));
	vfs_read(file, &full_health, sizeof(full_health));
	vfs_read(file, &cloak_alpha, sizeof(cloak_alpha));
	vfs_read(file, &cloak_time, sizeof(cloak_time));
	vfs_read(file, &uncloak_time, sizeof(uncloak_time));
	vfs_read(file, &cloak_rate, sizeof(cloak_rate));
	class_128f48::restore_user_state(file);
}

void monst_gloppoid3_e::vf_205()
{
	float now = server->loc_time;
	cloak_time += now;
	uncloak_time += now;
	class_128f48::vf_205();
}

monst_gloppoidB_e::monst_gloppoidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_gloppoidB_e::init()
{
	monst_gloppoid3_e::init();
}

monst_gloppoidB_e::~monst_gloppoidB_e()
{
}

void monst_gloppoidB_e::destroy()
{
	class_128f48::destroy();
}

void monst_gloppoidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
	} else {
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
	}
}
