// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/gen/area_force_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/game_types.h"
#include "p3/if_rend.h"
#include <math.h>
#include <stddef.h>

const char *classname_area_force = "area_force";

static const int def_power = 10;
static const int def_falloff_dist = 0;
static const int def_ground_factor = 100;
static const int def_air_factor = 100;
static const bool def_affect_player = true;
static const bool def_affect_monsters = true;
static const bool def_affect_particles = false;
static const bool def_affect_debris = false;
static const bool def_affect_decals = false;
static const int def_force_type = 0;
static const char *enum_force_type[] = { "Direct Movement", (const char *)0, "Natural Force", (const char *)1, 0 };
static vec3_t def_direction(0.0f, 0.0f, 0.0f);

evalue_def_t area_force_e::evd_direction = { class_1379c8::last_evalue_def(), "direction", 0, &def_direction, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t area_force_e::evd_power = { &area_force_e::evd_direction, "power", 0, &def_power, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, power), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_force_type = { &area_force_e::evd_power, "force_type", 0, &def_force_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_force_e, force_type), -1, -1, 0, ME_INT, (void *)enum_force_type };
evalue_def_t area_force_e::evd_ground_factor = { &area_force_e::evd_force_type, "ground_factor", 0, &def_ground_factor, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, ground_factor), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_air_factor = { &area_force_e::evd_ground_factor, "air_factor", 0, &def_air_factor, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, air_factor), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_force_e::evd_affect_player = { &area_force_e::evd_air_factor, "affect_player", 0, &def_affect_player, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_player), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_monsters = { &area_force_e::evd_affect_player, "affect_monsters", 0, &def_affect_monsters, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_monsters), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_particles = { &area_force_e::evd_affect_monsters, "affect_particles", 0, &def_affect_particles, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_particles), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_debris = { &area_force_e::evd_affect_particles, "affect_debris", 0, &def_affect_debris, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_debris), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_affect_decals = { &area_force_e::evd_affect_debris, "affect_decals", 0, &def_affect_decals, ET_BOOL, 0x0, 1, -1, offsetof(area_force_e, affect_decals), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_force_e::evd_falloff_dist = { &area_force_e::evd_affect_decals, "falloff_dist", 0, &def_falloff_dist, ET_INT, 0x0, sizeof(int), -1, offsetof(area_force_e, falloff_dist), -1, -1, 0, ME_INT, 0 };

area_force_e::area_force_e()
{
	multiplier.assign(PA_input);
	multiplier.set_type(PT_analog);
	multiplier.value = 100;
	regp(&multiplier, "multiplier");
	force_type = 0;
	falloff_dist = 0;
	affect_particles = false;
	affect_debris = false;
	affect_decals = false;
	power = 10;
	ground_factor = 100;
	air_factor = 100;
	affect_player = true;
	affect_monsters = true;
}

area_force_e::~area_force_e()
{
}

void area_force_e::handler()
{
	int mask = 0;
	entity_t *entity;
	world_e::handler();
	if (area_active.value) {
		if (affect_player | affect_monsters | affect_debris) {
			if (affect_player) {
				mask = 0x100;
			}
			if (affect_monsters) {
				mask |= 0x20;
			}
			if (affect_debris) {
				mask |= 0x180400;
			}
			spawn_search("s=%d?t=%d?g=%d", sid, 2, mask);
			while ((entity = spawn_search_get()) != 0) {
				if ((entity->type & 2) && (entity->type_user & 0x100)) {
					push_object((object_e *)entity);
				} else if ((entity->type & 2) && (entity->type_user & 0x20)) {
					push_object((object_e *)entity);
				} else if ((entity->type & 2) && (entity->type_user & 0x400)) {
					push_object((object_e *)entity);
				} else if ((entity->type & 2) && (entity->type_user & 0x80000)) {
					push_debris((actor_debris_e *)entity);
				} else if ((entity->type & 2) && (entity->type_user & 0x100000)) {
					push_gibs((actor_gibs_e *)entity);
				}
			}
			spawn_search_stop();
		}
		if (affect_particles) {
			spawn_search("s=%d?t=%d", sid, 0x400000);
			while ((entity = spawn_search_get()) != 0) {
				if (entity->type & 0x400000) {
					push_particles((particle_e *)entity);
				}
			}
			spawn_search_stop();
		}
		if (affect_decals) {
			spawn_search("s=%d?t=%d", sid, 0x4000);
			while ((entity = spawn_search_get()) != 0) {
				if (entity->type & 0x4000) {
					push_object((object_e *)entity);
				}
			}
			spawn_search_stop();
		}
	}
}

// The same as vec3_dist, but with the macro: the original expands it here.
static inline float vec3_distance(const vec3_t &a, const vec3_t &b)
{
	vec3_t d;
	float l;
	V3_SUB(d.dp(), a.dp(), b.dp());
	vec3_mag(&l, d);
	return l;
}

void area_force_e::push_particles(particle_e *emitter)
{
	vec3_t force;
	float factor = (air_factor * 0.01f);
	double dt = server->loc_tdelta;
	if (rend_sphere_visible(emitter->get_world_pos(), emitter->mass.bound_radius)) {
		if (vec3_distance(emitter->get_world_pos(), get_world_pos()) <= mass.bound_radius + emitter->mass.bound_radius) {
			for (particle_t *particle = emitter->used; particle; particle = particle->next) {
				if (inside(particle->sprite->pos)) {
					float strength = (float)power;
					if (falloff_dist > 0) {
						float z = particle->sprite->pos[2] - mass.r_position[2];
						float y = particle->sprite->pos[1] - mass.r_position[1];
						float x = particle->sprite->pos[0] - mass.r_position[0];
						strength *= 1.0f - (float)sqrt(x * x + y * y + z * z) / (falloff_dist * 0.01f);
						if (strength < 0.0f) {
							strength = 0.0f;
						}
					}
					float scale = multiplier.value * 0.01f;
					force.set(0.0f, 0.0f, scale * strength * factor);
					force.rotate(mass.c_rotation);
					if (vec3_dot(force, force) > 0.0001) {
						particle->acceleration += force / emitter->mass.weight * (float)dt;
					}
				}
			}
		}
	}
}

void area_force_e::push_debris(actor_debris_e *debris)
{
	float factor = air_factor * 0.01f;
	vec3_t center;
	vec3_t force;
	float radius;
	debris->get_position(&center);
	debris->get_radius(&radius);
	if (vec3_distance(center, get_world_pos()) <= mass.bound_radius + radius) {
		for (psys_particle_t *particle = debris->particles.first; particle; particle = particle->next) {
			if (inside(particle->pos)) {
				float strength = (float)power;
				if (falloff_dist > 0) {
					float z = particle->pos[2] - mass.r_position[2];
					float y = particle->pos[1] - mass.r_position[1];
					float x = particle->pos[0] - mass.r_position[0];
					strength *= 1.0f - (float)sqrt(x * x + y * y + z * z) / (falloff_dist * 0.01f);
					if (strength < 0.0f) {
						strength = 0.0f;
					}
				}
				float scale = multiplier.value * 0.01f;
				force.set(0.0f, 0.0f, scale * strength * factor);
				force.rotate(mass.c_rotation);
				if (vec3_dot(force, force) > 0.0001) {
					particle->velocity += force;
				}
			}
		}
		for (psys_debris_t *piece = debris->particles.first_debris; piece; piece = piece->next) {
			const vec3_t &position = piece->position;
			if (inside(position)) {
				float strength = (float)power;
				if (falloff_dist > 0) {
					float z = position[2] - mass.r_position[2];
					float y = position[1] - mass.r_position[1];
					float x = position[0] - mass.r_position[0];
					strength *= 1.0f - (float)sqrt(x * x + y * y + z * z) / (falloff_dist * 0.01f);
					if (strength < 0.0f) {
						strength = 0.0f;
					}
				}
				float scale = multiplier.value * 0.01f;
				force.set(0.0f, 0.0f, scale * strength * factor);
				force.rotate(mass.c_rotation);
				if (vec3_dot(force, force) > 0.0001) {
					piece->velocity += force;
				}
			}
		}
	}
}

void area_force_e::push_gibs(actor_gibs_e *gibs)
{
	float factor = air_factor * 0.01f;
	vec3_t center;
	vec3_t force;
	float radius;
	gibs->get_position(&center);
	gibs->get_radius(&radius);
	if (vec3_distance(center, get_world_pos()) <= mass.bound_radius + radius) {
		for (psys_particle_t *particle = gibs->particles.first; particle; particle = particle->next) {
			if (inside(particle->pos)) {
				float strength = (float)power;
				if (falloff_dist > 0) {
					float z = particle->pos[2] - mass.r_position[2];
					float y = particle->pos[1] - mass.r_position[1];
					float x = particle->pos[0] - mass.r_position[0];
					strength *= 1.0f - (float)sqrt(x * x + y * y + z * z) / (falloff_dist * 0.01f);
					if (strength < 0.0f) {
						strength = 0.0f;
					}
				}
				float scale = multiplier.value * 0.01f;
				force.set(0.0f, 0.0f, scale * strength * factor);
				force.rotate(mass.c_rotation);
				if (vec3_dot(force, force) > 0.0001) {
					particle->velocity += force;
				}
			}
		}
		for (psys_debris_t *piece = gibs->particles.first_debris; piece; piece = piece->next) {
			const vec3_t &position = piece->position;
			if (inside(position)) {
				float strength = (float)power;
				if (falloff_dist > 0) {
					float z = position[2] - mass.r_position[2];
					float y = position[1] - mass.r_position[1];
					float x = position[0] - mass.r_position[0];
					strength *= 1.0f - (float)sqrt(x * x + y * y + z * z) / (falloff_dist * 0.01f);
					if (strength < 0.0f) {
						strength = 0.0f;
					}
				}
				float scale = multiplier.value * 0.01f;
				force.set(0.0f, 0.0f, scale * strength * factor);
				force.rotate(mass.c_rotation);
				if (vec3_dot(force, force) > 0.0001) {
					piece->velocity += force;
				}
			}
		}
	}
}

// The compiler gives two results for this function from the same source; about four of five runs give the original (docs/idioms.md).
void area_force_e::push_object(object_e *object)
{
	float strength = (float)power;
	float factor = 1.0f;
	if (vf_110(object)) {
		if (object->type_user & 4) {
			factor = ((actor_mover_e *)object)->on_ground ? ground_factor * 0.01f : air_factor * 0.01f;
		}
		if (falloff_dist > 0) {
			float z = object->mass.r_position[2] - mass.r_position[2];
			float y = object->mass.r_position[1] - mass.r_position[1];
			float x = object->mass.r_position[0] - mass.r_position[0];
			strength *= 1.0f - (float)sqrt(x * x + y * y + z * z) / falloff_dist;
			if (strength < 0.0f) {
				strength = 0.0f;
			}
		}
		float scale = multiplier.value * 0.01f;
		vec3_t force(0.0f, 0.0f, scale * factor * strength);
		force.rotate(mass.c_rotation);
		limit_force(&force, object);
		if (vec3_dot(force, force) > 0.0001) {
			if (!object->mass.physics) {
				if (object->get_classname() == classname_actor_proj_glopp) {
					glopp_glob_t *glopp = ((actor_proj_glopp_e *)object)->first;
					if (glopp) {
						glopp->position += force * (float)server->loc_tdelta;
					}
				} else {
					object->mass.r_position += force * (float)server->loc_tdelta;
					object->set_transforms_dirty();
				}
			} else {
				switch (force_type) {
				case 0:
					object->set_delta(force * (float)server->loc_tdelta);
					break;
				case 1:
					force *= mass.weight;
					object->force_insert(force, (float)server->loc_tdelta);
					break;
				}
			}
		}
	}
}

// Keeps a player on the wire or ladder.
void area_force_e::limit_force(vec3_t *force, object_e *object)
{
	if ((object->type & 2) && (object->type_user & 0x100)) {
		actor_player_e *player = (actor_player_e *)object;
		if (player->field_b7c == 10) {
			*force = vec3_t(0.0f, 0.0f, 0.0f);
		}
		if (player->field_b7c == 8 || player->field_b7c == 9) {
			(*force)[1] = (*force)[1] < 0.0f ? 0.0f : (*force)[1];
		}
		player->sub_7e370(force);
	}
}
