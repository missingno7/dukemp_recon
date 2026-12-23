// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/particle_damage_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_debris_e.h"
#include "game/ai_server.h"
#include "game/game_state.h"
#include "p3/if_rend.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "p3/if_decal.h"

#define PACK_COLOR(r, g, b, a) (((((((a) << 8) | (r)) << 8) | (g)) << 8) | (b))	// name ours

const char *classname_particle_damage = "particle_damage";

static const bool def_face_velocity = false;
static const bool def_smoke = false;
static const float def_scale = 1.0f;
static const int def_min = 3;
static const int def_max = 10;
static vec3_t def_color(1.0f, 1.0f, 1.0f);

evalue_def_t particle_damage_e::evd_sound = { &particle_e::evd_max_particles, "sound", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(particle_damage_e, sound), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t particle_damage_e::evd_spray_decal = { &particle_damage_e::evd_sound, "spray_decal", 0, "", ET_STRING, 0x2, sizeof(dstring_t), 4, offsetof(particle_damage_e, spray_decal), -1, offsetof(particle_damage_e, spray_decal_count), 0, ME_DSTRING, 0 };
evalue_def_t particle_damage_e::evd_face_velocity = { &particle_damage_e::evd_spray_decal, "face_velocity", 0, &def_face_velocity, ET_BOOL, 0x0, 1, -1, offsetof(particle_damage_e, face_velocity), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particle_damage_e::evd_smoke = { &particle_damage_e::evd_face_velocity, "smoke", 0, &def_smoke, ET_BOOL, 0x0, 1, -1, offsetof(particle_damage_e, smoke), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particle_damage_e::evd_scale = { &particle_damage_e::evd_smoke, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, offsetof(particle_damage_e, scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_damage_e::evd_min = { &particle_damage_e::evd_scale, "min", 0, &def_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_damage_e, min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_damage_e::evd_max = { &particle_damage_e::evd_min, "max", 0, &def_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_damage_e, max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_damage_e::evd_color = { &particle_damage_e::evd_max, "color", 0, &def_color, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particle_damage_e, color), -1, -1, 0, ME_POINT, 0 };

particle_damage_e::particle_damage_e()
{
	spray_decal = 0;
	spray_decal_count = 0;
	face_velocity = def_face_velocity;
	smoke = def_smoke;
	type |= 0x200000;
	type_user |= 0x1004;
	scale = def_scale;
	min = def_min;
	max = def_max;
	color = def_color;
	sound_element = 0;
	mass.weight = 0.2f;
}

particle_damage_e::~particle_damage_e()
{
}

// low to high (excluded) in hundredths. Name ours; built like random_fraction_of_one of actor_debris_e.cpp, no copy of its own.
static inline float random_percent(int low, int high)
{
	float fraction = (float)((rand() % (high - low) + low) * 0.01f);
	return fraction;
}

void particle_damage_e::init()
{
	particle_e::init();
}

void particle_damage_e::destroy()
{
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		free_particle(p);
	}
	if (sound_element) {
		if (game_module->sub_e6cf0(0))
			game_module->sub_e6cf0(0)->sounds->remove(sound.get_text());
		snd_delete(sound_element);
		sound_element = 0;
	}
	particle_e::destroy();
}

void particle_damage_e::handler()
{
	int count = min;
	particle_e::handler();
	if (max > min)
		count += rand() % (max - min);
	count = (int)(game_module->sub_e7f40() * count);
	if (!count)
		count = 1;
	vec3_t gravity, v;
	game_module->sub_e7e00(this, &gravity);
	unsigned long rgb = PACK_COLOR((unsigned char)(color[0] * 255.0f), (unsigned char)(color[1] * 255.0f), (unsigned char)(color[2] * 255.0f), 0);
	if (!used) {
		if (item) {
			for (int i = 0; i < count; i++) {
				particle_t *p = get_particle();
				if (p) {
					float age = (rand() % 100) * 0.01f;
					p->sprite->rotation = (float)(rand() % 360);
					p->sprite->pos = get_world_pos() + vec3_t((float)(rand() % 5), (float)(rand() % 5), (float)(rand() % 5));
					p->sprite->size = ((rand() % 75) * 0.01f + 0.25f) * scale * 2.0f;
					p->velocity = mass.c_rotation;
					ypr_2_cartes(&p->velocity, p->velocity);
					p->velocity.rotate_delta(vec3_t((float)(rand() % 90 - 45), (float)(rand() % 90 - 45), 0.0f));
					p->velocity *= (1.0f - age) * 250.0f;
					p->sprite->uv0.set(0.0f, 0.0f);
					age *= 0.8f;
					p->sprite->uv1.set(1.0f, 1.0f);
					p->life = 1.0f - age;
					p->sprite->color = rgb | 0xff000000;
				}
			}
		}
		if (sound.get_length() > 0 && game_module->sub_e6cf0(0) && game_module->sub_e6cf0(0)->sounds->expired(sound.get_text(), get_time())) {
			sound_element = snd_new(sound.get_text(), 1, server);
			snd_position(sound_element, get_world_pos());
			snd_play(sound_element);
			game_module->sub_e6cf0(0)->sounds->add(sound.get_text(), get_time());
		}
		if (smoke) {
			actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			if (debris) {
				if (!memcmp("actor_debris", debris->get_classname(), sizeof("actor_debris"))) {
					debris->sub_655b0("smoke");
					debris->sub_65780("amount_min", 2.0f);
					debris->sub_65780("amount_max", 5.0f);
					debris->sub_65780("scale_min", 1.5f);
					debris->sub_65780("scale_max", 2.0f);
					debris->sub_65780("flare_deg", 30.0f);
					debris->sub_65780("color_r", color[0]);
					debris->sub_65780("color_g", color[1]);
					debris->sub_65780("color_b", color[2]);
					vec3_t &pos = debris->mass.r_position;
					ypr_2_cartes(&pos, mass.c_rotation);
					pos += get_world_pos();
				}
				debris->init();
			}
		}
		if (spray_decal_count > 0)
			spray();
	}
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		if (p->life < 0.0f) {
			free_particle(p);
		} else {
			float fade = p->life > 1.0f ? 1.0f : p->life;
			p->sprite->pos += (p->velocity + mass.position_velocity) * (float)get_tdelta();
			p->sprite->color = PACK_COLOR((unsigned char)((unsigned char)(rgb >> 16) * fade), (unsigned char)((unsigned char)(rgb >> 8) * fade), (unsigned char)((unsigned char)rgb * fade), (unsigned char)(255.0f * fade));
			p->velocity += gravity * (float)get_tdelta();
			if (face_velocity) {
				mult_vector_matrixf(&v, &p->velocity, rend_camera_matrix(), 1, sizeof(vec3_t), sizeof(vec3_t));
				p->sprite->rotation = (float)RAD2DEG(atan2(v[1], v[0])) - 90.0f;
			}
		}
		p->life -= (float)get_tdelta();
	}
	if (!used && !replicated)
		srv_kill(server, this);
}

void particle_damage_e::spray()
{
	if (spray_decal_count > 0) {
		tmatcher_t matcher;
		vec3_t dir;
		ypr_2_cartes(&dir, mass.c_rotation);
		dir.negate();
		dir.rotate_yaw((float)(rand() % 40 - 20));
		dir.rotate_delta(vec3_t((float)(rand() % 20 - 40), 0.0f, 0.0f));
		decal_params_t params;
		params.color_2 = params.color_1 = 0xffffffff;
		float size = random_percent(75, 150);
		params.height = params.width = size;
		params.rotation = (float)(rand() % 360);
		game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
		matcher.reset_rules(false);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		matcher.deny_superset(0x200000, 0x400, false);
		matcher.accept_superset(0x100, 0, true);
		const char *name = spray_decal[rand() % spray_decal_count].get_text();
		vec3_t to = get_world_pos() + dir * 150.0f;
		decal_place(server, get_world_pos(), to, &matcher, name, &params, 0, -1.0f);
	}
}
