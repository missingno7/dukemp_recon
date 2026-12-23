// Damage that covers a body, with its light and sound (0xcc2c0..0xcca90). The file name and all names are ours.
#include "game/menu_command.h"
#include <math.h>
#include "game/effects.h"
#include "game/model_effect.h"
#include "game/monst_types.h"
#include "game/gen/actor_model_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/game_module_t.h"

extern const char *classname_flashlight;

#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

damage_effect_t::damage_effect_t()
{
	type = 0;
	owner = 0;
	time = 0.0f;
	active = true;
	effect = 0;
	sound = 0;
	light = 0;
	next_flicker = 0.0f;
	dark = false;
	light_color[0] = 0.0f;
	light_color[1] = 0.0f;
	light_color[2] = 0.0f;
}

damage_effect_t::~damage_effect_t()
{
	if (effect) {
		delete effect;
		effect = 0;
	}
	if (sound)
		snd_delete(sound);
	if (light)
		srv_kill(light->server, light);
	light = 0;
}

bool damage_effect_t::sub_cc360(int type)
{
	switch (type) {
	case 2:
	case 3:
	case 4:
	case 7:
	case 8:
		return true;
	}
	return false;
}

// Loads everything that a kind of damage needs.
void precache_damage_effect(entity_proc_t *server, int type)
{
	entity_t *actor = srv_spawn_entity(server, classname_actor_model, 0);
	if (actor) {
		actor->set_value("model_path", "models/e01/player/duke.grn");
		actor->init();
		damage_effect_t *effect = new damage_effect_t;
		effect->sub_cc420(actor, type, 0.0f);
		if (effect)
			delete effect;
		srv_kill(actor->server, actor);
	}
}

void damage_effect_t::sub_cc420(entity_t *entity, int type, float time)
{
	if (effect)
		return;
	actor_model_e *actor = (actor_model_e *)entity;
	this->time = time;
	this->type = type;
	owner = actor;
	if (!actor || !actor->model_inst)
		return;
	switch (type) {
	case 7:
		effect = new model_electric_t;
		effect->set_model(owner->model_inst);
		sound = snd_new("sounds/e01/player/im_burn_elect.ogg", 4, actor->server);
		light_color.set(2.0f, 37.0f, 62.0f);
		break;
	case 4: {
		model_electric_t *electric = new model_electric_t;
		electric->finger_shader.set("shaders/particles/proj_gray.shd");
		electric->flash_shader.set("shaders/particles/glopptest.shd");
		electric->spark_shader.set("shaders/particles/spark.shd");
		electric->sparks = false;
		sound = snd_new("sounds/e01/player/im_burn_glopp.ogg", 4, actor->server);
		effect = electric;
		electric->set_model(owner->model_inst);
		light_color.set(0.0f, 255.0f, 0.0f);
		break;
	}
	case 8:
		effect = new model_fire_t;
		effect->set_model(owner->model_inst);
		sound = snd_new("sounds/e01/player/im_burn_fire.ogg", 4, actor->server);
		light_color.set(200.0f, 100.0f, 0.0f);
		break;
	case 3:
		effect = new model_glow_t;
		effect->set_model(owner->model_inst);
		sound = snd_new("sounds/e01/player/im_burn_glopp.ogg", 4, actor->server);
		light_color.set(0.0f, 255.0f, 0.0f);
		break;
	case 5:
	case 6:
		break;
	}
	if (light_color.length_squared() > 0.001f) {
		if (light)
			srv_kill(light->server, light);
		light = (free_light_e *)game_module->sub_e9120(owner->server, classname_flashlight, 0);
		if (light) {
			light->mass.distance = 40.0f;
			light->mass.luminance = 255.0f;
			light->mass.enlight_object = true;
			light->mass.cast_shadow = false;
			light->mass.light_envelope = 0;
			light->init();
			light->activate.send(owner->sid, owner->uid, 1);
		}
	}
}

int damage_effect_t::sub_cc770()
{
	return type;
}

bool damage_effect_t::sub_cc780()
{
	if (active)
		return true;
	if (effect) {
		effect->stop();
		if (effect->active())
			return true;
	}
	return false;
}

void damage_effect_t::sub_cc7b0(entity_proc_t *server)
{
	if (active) {
		if (sound) {
			if (!snd_playing(sound))
				snd_play(sound);
			if (time < 0.5f)
				snd_volume(sound, max(0.0f, time * 2.0f));
			else
				snd_volume(sound, 1.0f);
			if (time < 0.2f && effect)
				effect->stop();
		}
		time -= (float)server->loc_tdelta;
		if (time <= 0.0f)
			active = false;
	}
	if (!owner)
		return;
	if (effect)
		effect->update(server);
	if (light && (float)owner->server->loc_time > next_flicker) {
		light->mass.r_position = owner->get_world_pos() + vec3_t(0.0f, 20.0f, 0.0f);
		light->set_transforms_dirty();
		if (light)
			light->mass.color = light_color * min(1.0f, max(0.0f, time));
		if (dark) {
			light->mass.scale = 0xbfff;
			light->change++;
			double now = owner->server->loc_time;
			next_flicker = (float)(now + (rand() % 50 * 0.001f + 0.03f));
			dark = false;
		} else {
			light->mass.scale = 0xffff;
			light->change++;
			double now = owner->server->loc_time;
			next_flicker = (float)(now + (rand() % 10 * 0.01f + 0.1f));
			dark = true;
		}
	}
}

void damage_effect_t::sub_cca40(const vec3_t &camera, float frame_time)
{
	if (effect)
		effect->draw(camera, frame_time);
}

model_effect_t::model_effect_t()
{
}

model_effect_t::~model_effect_t()
{
}
