// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_plasma_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/api.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include <stdlib.h>
#include <string.h>
#include "p3/p3_containers.h"
#include "p3/p3_math.h"
#include "game/game_types.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_plasma = "actor_proj_plasma";

// Moves the sparks of the trail and starts new ones at the position of the projectile.
#include "game/pack_color.h"

actor_proj_plasma_e::actor_proj_plasma_e()
{
	rand();
	particle_shader = 0;
	damage = 5.0f;
	scale = 0.0f;
	stage = 0;
	core.shader = 0;
	heat.shader = 0;
	decal_done = false;
	sound = 0;
	for (int j = 0; j < 1; j++)
		hit_entities[j] = 0;
	hit_count = 0;
	vec3_t angle;
	angle[1] = 0.0f;
	memset(particles, 0, sizeof(particles));
	trail_shader = 0;
	trail_time = 0.0f;
	light = 0;
	heat_visible = true;
	for (int i = 0; i < 3; i++) {
		fingers[i].active = false;
		fingers[i].flash.shader = 0;
		fingers[i].angles.set(rand() % 80 - 40.0f, rand() % 80 - 40.0f, rand() % 80 - 40.0f);
		angle[1] += 100.0f;
		fingers[i].next_spark_time = 0.0;
		fingers[i].finger.fixed_end = true;
		fingers[i].finger.width = 9.0f;
		fingers[i].finger.face_camera = true;
		fingers[i].finger.waves.reset();
		float speed = rand() % 50 * 0.1f + 1.0f;
		fingers[i].finger.waves.add(10.0f, speed, 80.0f, 0.0f);
		fingers[i].finger.waves.add(2.0f, 10.0f, 20.0f, 0.0f);
		fingers[i].finger.init(20);
	}
	finger_count = 0;
	hit_sound = 0;
	exploded = false;
	kill_pending = 0;
}

actor_proj_plasma_e::~actor_proj_plasma_e()
{
}

// A square of two triangles and its picture.
#define SET_QUAD(corners, uv, colors) \
	corners[0][0] = -1.0f; \
	corners[0][1] = 1.0f; \
	corners[0][2] = 0.0f; \
	((vec2_t *)uv)[0].set(0.0f, 0.0f); \
	colors[0] = 0xffffffff; \
	corners[1][0] = 1.0f; \
	corners[1][1] = 1.0f; \
	corners[1][2] = 0.0f; \
	((vec2_t *)uv)[1].set(1.0f, 0.0f); \
	colors[1] = 0xffffffff; \
	corners[2][0] = -1.0f; \
	corners[2][1] = -1.0f; \
	corners[2][2] = 0.0f; \
	((vec2_t *)uv)[2].set(0.0f, 1.0f); \
	colors[2] = 0xffffffff; \
	corners[3][0] = 1.0f; \
	corners[3][1] = 1.0f; \
	corners[3][2] = 0.0f; \
	((vec2_t *)uv)[3].set(1.0f, 0.0f); \
	colors[3] = 0xffffffff; \
	corners[4][0] = 1.0f; \
	corners[4][1] = -1.0f; \
	corners[4][2] = 0.0f; \
	((vec2_t *)uv)[4].set(1.0f, 1.0f); \
	colors[4] = 0xffffffff; \
	corners[5][0] = -1.0f; \
	corners[5][1] = -1.0f; \
	corners[5][2] = 0.0f; \
	((vec2_t *)uv)[5].set(0.0f, 1.0f); \
	colors[5] = 0xffffffff;

void actor_proj_plasma_e::init()
{
	class_12da78::init();
	particle_shader = (c_item_t *)mm_precache("shaders/particles/proj_plasma.shd");
	expire_time = (float)get_time() + 5.0f;
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.accept_superset(2, 0x400000, true);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.accept_superset(2, 0x400000, true);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	hit_sound = snd_new("sounds/e01/weap/plasma_hit.ogg", 1, server);
	core.shader = (c_item_t *)mm_precache("shaders/particles/proj_plasma_explo.shd");
	core.size = 20.0f;
	core.alpha = 1.0f;
	core.position.set(0.0f, 0.0f, 0.0f);
	SET_QUAD(core.shape, core.uv, core.color)
	heat.shader = (c_item_t *)mm_precache("shaders/particles/proj_plasma_heat.shd");
	heat.size = 20.0f;
	heat.alpha = 1.0f;
	heat.position.set(0.0f, 0.0f, 0.0f);
	SET_QUAD(heat.shape, heat.uv, heat.color)
	for (int i = 0; i < 3; i++) {
		fingers[i].flash.shader = (c_item_t *)mm_precache("shaders/particles/proj_plasma_explo.shd");
		fingers[i].flash.size = 15.0f;
		fingers[i].flash.alpha = 1.0f;
		fingers[i].flash.position.set(0.0f, 0.0f, 0.0f);
		SET_QUAD(fingers[i].flash.shape, fingers[i].flash.uv, fingers[i].flash.color)
	}
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if ((child->type & 0x40) && stricmp(child->name, "light") == 0) {
			light = (object_e *)child;
			break;
		}
	}
	sound = snd_new("sounds/e05/weap/pc_charge_loop.ogg", 5, server);
	if (sound) {
		snd_position(sound, get_world_pos());
		snd_volume(sound, 0.0f);
		snd_play(sound);
	}
	trail_shader = (c_item_t *)mm_precache("shaders/particles/proj_plasma_trail.shd");
}

void actor_proj_plasma_e::destroy()
{
	class_12da78::destroy();
	if (particle_shader)
		ci_dec_refs(particle_shader);
	particle_shader = 0;
	if (core.shader)
		ci_dec_refs(core.shader);
	core.shader = 0;
	if (heat.shader)
		ci_dec_refs(heat.shader);
	heat.shader = 0;
	if (hit_sound)
		snd_delete(hit_sound);
	hit_sound = 0;
	if (trail_shader)
		ci_dec_refs(trail_shader);
	for (int i = 0; i < 3; i++) {
		if (fingers[i].flash.shader)
			ci_dec_refs(fingers[i].flash.shader);
		fingers[i].flash.shader = 0;
		fingers[i].finger.release();
	}
	if (sound)
		snd_delete(sound);
	sound = 0;
}

void actor_proj_plasma_e::c_handler()
{
	class_12da78::c_handler();
	if (!weapon && is_expired())
		vf_136();
	if (sound)
		snd_position(sound, get_world_pos());
	sub_4de20();
	switch (stage) {
	case 0: {
		for (int i = 0; i < finger_count; i++)
			sub_4d0a0(&fingers[i]);
		break;
	}
	case 1:
		sub_4e110();
		sub_4dfe0();
		break;
	case 2:
		sub_4e110();
		break;
	default:
		vf_136();
		break;
	}
	if (mass.position_velocity.length_squared() > 0.001f) {
		vec3_t next = mass.r_position + mass.position_velocity * (float)server->loc_tdelta;
		colldesc_t *c = phys_ray_test(server, mass.r_position, next, &mass.coll_matcher, &mass.stop_matcher);
		if (c) {
			entity_t *entity = c->entity;
			if ((entity->type & 2) && (entity->type_user & 2) && ((actor_model_e *)entity)->exact_collision_enabled) {
				c->field_34 = 1;
				touch(c);
			}
		}
	}
	if (kill_pending) {
		srv_kill(server, this);
		kill_pending = 0;
	}
}

// Looks for a wall from the middle of the ball in one direction, for one finger. A macro, not a function: the original repeats the code six times and
// runs out of inline budget in the sixth. Name and form of the macro are ours.
#define PLASMA_PROBE(x, y, z) \
	do { \
		dir[0] = x; \
		dir[1] = y; \
		dir[2] = z; \
		dir.rotate(rotation); \
		to = from + dir * 300.0f; \
		if (phys_ray_collide(server, from, to, &hit, &stop, &coll)) { \
			vdatalist_t::node_t *node = phys_collide_history(server)->get_first(); \
			if (node) { \
				if (vdatalist_t::get_data(node)) \
					entity = ((colldesc_t *)vdatalist_t::get_data(node))->entity; \
				if (entity) { \
					game_module->sub_e7780((object_e *)entity, &n); \
					normal += n; \
					count++; \
					vec3_t diff = hit - from; \
					if (range > diff.length()) { \
						range = diff.length() - 15.0f; \
						best = hit; \
						f->hit_angles = n; \
						f->flash_on = (entity->type & 0x100) == 0x100; \
					} \
				} \
			} \
		} \
	} while (0)

// Turns the finger, lets it strike the nearest surface in six directions and throws a spark there.
void actor_proj_plasma_e::sub_4d0a0(plasma_finger_t *f)
{
	float dt = (float)server->loc_tdelta;
	electric_finger_t &finger = f->finger;
	plasma_flash_t &flash = f->flash;
	tmatcher_t stop;
	stop.reset_rules(true);
	stop.deny_superset(0x100, 0x10000, false);
	stop.deny_superset(0x100, 0x20000, false);
	tmatcher_t coll;
	coll.reset_rules(false);
	sub_38fc0(&coll);
	sub_38fc0(&stop);
	entity_base_t *o = sub_39920();
	if (o) {
		stop.deny_ptr(o);
		coll.deny_ptr(o);
	}
	stop.deny_ptr(this);
	coll.deny_ptr(this);
	vec3_t from = get_world_pos();
	entity_t *entity = 0;
	int count = 0;
	vec3_t normal(0.0f, 0.0f, 0.0f);
	rand();
	f->flash_on = false;
	float range = 600.0f;
	vec3_t rotation = f->angles;
	f->angles[0] += dt * 90.0f;
	f->angles[1] += dt * 45.0f;
	f->angles[2] += dt * 30.0f;
	vec3_t dir;
	vec3_t to;
	vec3_t hit;
	vec3_t n;
	vec3_t best;
	PLASMA_PROBE(0.0f, -1.0f, 0.0f);
	PLASMA_PROBE(-1.0f, 0.0f, 0.0f);
	PLASMA_PROBE(1.0f, 0.0f, 0.0f);
	PLASMA_PROBE(0.0f, 0.0f, 1.0f);
	PLASMA_PROBE(0.0f, 0.0f, -1.0f);
	PLASMA_PROBE(0.0f, 1.0f, 0.0f);
	if (count > 0) {
		f->active = true;
		f->hit_point = best;
		cartes_2_ypr(&f->hit_angles, f->hit_angles);
		if (f->next_spark_time == 0.0 || server->loc_time >= f->next_spark_time) {
			actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
			if (debris) {
				if (strcmp("actor_debris", debris->get_classname()) == 0) {
					debris->sub_655b0("sparks");
					debris->sub_65780("amount_min", 1.0f);
					debris->sub_65780("amount_max", 1.0f);
					debris->sub_65780("scale_min", 0.5f);
					debris->sub_65780("scale_max", 0.5f);
					debris->sub_65780("flare_deg", 30.0f);
					debris->mass.r_position = best;
					debris->field_c18 = 3;
				}
				debris->init();
			}
			double now = server->loc_time;
			f->next_spark_time = now + (rand() % 25) * 0.01 + 0.25;
		}
	} else {
		f->active = false;
	}
	flash.alpha = 1.0f;
	finger.end.set(0.0f, 0.0f, 0.0f);
	finger.start = f->hit_point - get_world_pos();
	finger.update(server);
}

void actor_proj_plasma_e::sub_4de20()
{
	trail_time -= (float)server->loc_tdelta;
	for (int i = 0; i < 64; i++) {
		if (!finger_count && trail_time <= 0.0f && !particles[i].color) {
			particles[i].pos = get_world_pos() + vec3_t(0.0f, (float)(rand() % 10 - 5), 0.0f);
			particles[i].size = (rand() % 100) * 0.01f + 2.5f;
			particles[i].color = 0xffffffff;
			particles[i].uv0.set(0.0f, 0.0f);
			particles[i].uv1.set(1.0f, 1.0f);
			if (game_module->sub_e8030() >= 2)
				trail_time = 0.012f;
			else if (game_module->sub_e8030() >= 1)
				trail_time = 0.025f;
			else
				trail_time = 0.05f;
		} else {
			particles[i].pos[1] += (float)server->loc_tdelta * 25.0f;
			particles[i].size -= (float)server->loc_tdelta * 1.6f;
			if (particles[i].size <= 1.5f) {
				particles[i].color = 0;
			} else {
				float brightness = (particles[i].size - 1.5f) * 0.5f;
				particles[i].color = PACK_COLOR((char)(brightness * 255.0f), (char)(brightness * 255.0f), (char)(brightness * 255.0f), (char)(brightness * 255.0f));
			}
		}
	}
}

void actor_proj_plasma_e::draw(const vec3_t &camera)
{
	if (!exploded && kill_pending <= 0) {
		actor_model_e::draw(camera);
		switch (stage) {
		case 0:
			sub_4e8f0();
			sub_4ead0();
			sub_4e6b0();
			return;
		case 1:
			sub_4ecc0();
			sub_4eb30();
			sub_4ebf0();
			return;
		case 2:
			sub_4ebf0();
			return;
		default:
			return;
		}
	}
}

void actor_proj_plasma_e::sub_4dfe0()
{
	plasma_flash_t *flash = &core;
	float dt = (float)server->loc_tdelta;
	flash->alpha -= 3.0f * dt;
	float alpha = flash->alpha;
	if (alpha < 0.0f)
		alpha = 0.0f;
	int c = (int)(alpha * 255.0f);
	unsigned long color = PACK_COLOR(c, c, c, -1);
	flash->color[0] = color;
	flash->color[1] = color;
	flash->color[2] = color;
	flash->color[3] = color;
	flash->color[4] = color;
	flash->color[5] = color;
	float growth = dt * 200.0f;
	flash->size += growth;
	if (flash->size >= 75.0f)
		stage = 2;
	float size = flash->size;
	flash->pos[0][0] = -size;
	flash->pos[0][1] = size;
	flash->pos[0][2] = 0.0f;
	flash->pos[1][0] = size;
	flash->pos[1][1] = size;
	flash->pos[1][2] = 0.0f;
	flash->pos[2][0] = -size;
	flash->pos[2][1] = -size;
	flash->pos[2][2] = 0.0f;
	flash->pos[3][0] = size;
	flash->pos[3][1] = size;
	flash->pos[3][2] = 0.0f;
	flash->pos[4][0] = size;
	flash->pos[4][1] = -size;
	flash->pos[4][2] = 0.0f;
	flash->pos[5][0] = -size;
	flash->pos[5][1] = -size;
	flash->pos[5][2] = 0.0f;
}

void actor_proj_plasma_e::sub_4e110()
{
	float dt = (float)server->loc_tdelta;
	heat.alpha -= 0.25f * dt;
	float alpha = heat.alpha;
	if (alpha < 0.0f) {
		stage = 3;
		alpha = 0.0f;
	}
	if (heat_visible) {
		int c = (int)(alpha * 255.0f);
		unsigned long color = PACK_COLOR(c, c, c, -1);
		heat.color[0] = color;
		heat.color[1] = color;
		heat.color[3] = heat.color[2] = color;
		heat.color[5] = heat.color[4] = color;
		float growth = dt * 50.0f;
		heat.size += growth;
		if (heat.size > 25.0f)
			heat.size = 25.0f;
		float size = heat.size;
		heat.pos[0][0] = -size;
		heat.pos[0][1] = size;
		heat.pos[0][2] = 0.0f;
		heat.pos[1][0] = size;
		heat.pos[1][1] = size;
		heat.pos[1][2] = 0.0f;
		heat.pos[2][0] = -size;
		heat.pos[2][1] = -size;
		heat.pos[2][2] = 0.0f;
		heat.pos[3][1] = heat.pos[3][0] = size;
		heat.pos[3][2] = 0.0f;
		heat.pos[4][0] = size;
		heat.pos[4][1] = -size;
		heat.pos[4][2] = 0.0f;
		heat.pos[5][0] = -size;
		heat.pos[5][1] = -size;
		heat.pos[5][2] = 0.0f;
	}
}

void actor_proj_plasma_e::touch(colldesc_t *c)
{
	if (stage > 0)
		return;
	class_12da78::touch(c);
	vec3_t n;
	sub_398b0(c, &n);
	vec3_t p = -n;
	p *= mass.dimensions[2];
	p += c->local_pos;
	class_137000 *entity = (class_137000 *)c->entity;
	if (entity->type & 2) {
		float amount = damage;
		if (entity->type_user & 0x20) {
			if (hit_count < 1 && scale >= 1.0f) {
				amount = __min(damage, 100.0f);
				hit_entities[hit_count] = entity;
				damage -= amount;
			}
			hit_count++;
		}
		entity->vf_102(10, amount, mass.position_velocity, this, sub_398a0());
	}
	if (hit_sound) {
		snd_position(hit_sound, get_world_pos());
		snd_play(hit_sound);
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (debris) {
		if (strcmp("actor_debris", debris->get_classname()) == 0) {
			debris->sub_655b0("sparks");
			debris->sub_65780("amount_min", 6.0f);
			debris->sub_65780("amount_max", 12.0f);
			debris->sub_65780("scale_min", 0.5f);
			debris->sub_65780("scale_max", 0.5f);
			debris->sub_65780("flare_deg", 30.0f);
			debris->mass.r_position = p;
			debris->field_c18 = 3;
		}
		debris->init();
	}
	entity_t *other = c->entity;
	if (!(other->type & 2) || !(other->type_user & 0x20) || scale < 1.0f || hit_count > 1 || damage <= 0.0f) {
		if (sound && snd_playing(sound))
			snd_stop(sound);
		hit_direction = mass.position_velocity;
		hit_direction.normalize();
		hit_position = p;
		mass.position_velocity.dp()[0] = 0.0f;
		mass.position_velocity.dp()[1] = 0.0f;
		mass.position_velocity.dp()[2] = 0.0f;
		hit_angles = n;
		cartes_2_ypr(&hit_angles, hit_angles);
		stage = 1;
		if (light) {
			light->mass.distance = 0.0f;
			light->mass.intensity = light->mass.get_intensity(light->mass.distance, light->mass.luminance);
			light->mass.compute_bounding_sphere();
		}
	}
}

// The linker folded this copy with actor_proj_fm_bolt_e::remove (0x3c820).
void actor_proj_plasma_e::vf_136()
{
	if (!pending_signal && !replicated)
		srv_kill(server, this);
}

void actor_proj_plasma_e::sub_4e680()
{
	if (stage == 0) {
		sub_4e8f0();
		sub_4ead0();
		sub_4e6b0();
	}
}

void actor_proj_plasma_e::sub_4e6b0()
{
	matrix_t m = mass.axial.matrix;
	matrix_t inv = mass.axial.inverse;
	rend_push_mult(&m, &inv);
	for (int i = 0; i < finger_count; i++) {
		if (fingers[i].active) {
			fingers[i].finger.draw();
			if (fingers[i].flash_on == true)
				sub_4e750(&fingers[i]);
		}
	}
	rend_pop();
}

void actor_proj_plasma_e::sub_4e750(plasma_finger_t *f)
{
	if (f->flash.shader) {
		float alpha = f->flash.alpha;
		if (alpha < 0.0f)
			alpha = 0.0f;
		int c = (int)(alpha * 255.0f);
		unsigned long color = PACK_COLOR(c, c, c, -1);
		f->flash.color[0] = color;
		f->flash.color[1] = color;
		f->flash.color[2] = color;
		f->flash.color[3] = color;
		f->flash.color[4] = color;
		f->flash.color[5] = color;
		float size = f->flash.size;
		f->flash.pos[0][0] = -size;
		f->flash.pos[0][1] = size;
		f->flash.pos[0][2] = 0.0f;
		f->flash.pos[1][0] = size;
		f->flash.pos[1][1] = size;
		f->flash.pos[1][2] = 0.0f;
		f->flash.pos[2][0] = -size;
		f->flash.pos[2][1] = -size;
		f->flash.pos[2][2] = 0.0f;
		f->flash.pos[3][0] = size;
		f->flash.pos[3][1] = size;
		f->flash.pos[3][2] = 0.0f;
		f->flash.pos[4][0] = size;
		f->flash.pos[4][1] = -size;
		f->flash.pos[4][2] = 0.0f;
		f->flash.pos[5][0] = -size;
		f->flash.pos[5][1] = -size;
		f->flash.pos[5][2] = 0.0f;
		matrix_t m;
		m.unify();
		m.translate(f->finger.start);
		m.rotate(f->hit_angles);
		rend_push_mult(&m, &m);
		vec3_t *verts = f->flash.pos;
		unsigned long *colors = f->flash.color;
		vec2_t *uv = f->flash.uv;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, f->flash.shader, 6, 0, &verts, &colors, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_plasma_e::sub_4e8f0()
{
	if (particle_shader) {
		vec3_t camera;
		sprite_t s;
		s.pos.set(0.0f, 0.0f, 0.0f);
		s.color = 0xffffffff;
		s.size = scale * 5.0f;
		s.rotation = 0.0f;
		s.uv0.set(0.0f, 0.0f);
		s.uv1.set(1.0f, 1.0f);
		rend_get_camera(&camera);
		camera = camera - get_world_pos();
		camera.normalize();
		camera *= 10.0f;
		matrix_t m;
		m.unify();
		vec3_t pos = get_world_pos() + camera;
		m.translate(pos);
		rend_push_mult(&m, &m);
		vec3_t origin(0.0f, 0.0f, 0.0f);
		rend_sprite(particle_shader, origin, 255.0f, 1, &s, 0.1f, 0.1f, 0, -1.0f);
		rend_pop();
	}
}

void actor_proj_plasma_e::sub_4ead0()
{
	vec3_t origin(0.0f, 0.0f, 0.0f);
	if (trail_shader)
		rend_sprite(trail_shader, origin, 255.0f, 0x40, particles, 0.1f, 0.1f, 0, -1.0f);
}

void actor_proj_plasma_e::sub_4eb30()
{
	if (core.shader) {
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		m.rotate(hit_angles);
		rend_push_mult(&m, &m);
		vec3_t *verts = core.pos;
		vec2_t *uv = core.uv;
		unsigned long *colors = core.color;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, core.shader, 6, 0, &verts, &colors, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_plasma_e::sub_4ebf0()
{
	if (heat.shader && heat_visible) {
		matrix_t m;
		m.unify();
		m.translate(hit_position);
		m.rotate(hit_angles);
		rend_push_mult(&m, &m);
		vec3_t *verts = heat.pos;
		vec2_t *uv = heat.uv;
		unsigned long *colors = heat.color;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, heat.shader, 6, 0, &verts, &colors, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_plasma_e::sub_4ecc0()
{
	if (decal_done == true)
		return;
	decal_done = true;
	tmatcher_t matcher;
	decal_params_t params;
	game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
	matcher.reset_rules(false);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	matcher.accept_superset(0x100, 0, true);
	vec3_t from = get_world_pos() - hit_direction * 25.0f;
	vec3_t to = from + hit_direction * 50.0f;
	if (!decal_place(server, from, to, &matcher, "scripts/explosions/decal_proj_plasma_burn1.sc", &params, 0, -1.0f))
		heat_visible = false;
}

void actor_proj_plasma_e::vf_131(const char *key, float value)
{
	if (strcmp("proj_damage", key) == 0) {
		damage = value;
		return;
	}
	if (strcmp("scale", key) == 0) {
		scale = value;
		if (light) {
			light->mass.distance = value * 100.0f;
			light->mass.intensity = light->mass.get_intensity(light->mass.distance, light->mass.luminance);
			light->mass.compute_bounding_sphere();
		}
		vf_98(vec3_t(1.0f, 1.0f, 1.0f) * (scale * 10.0f));
		return;
	}
	if (strcmp("finger_total", key) == 0) {
		sub_4f050((int)value);
		return;
	}
	if (strcmp("destroy_time", key) == 0)
		expire_time = value;
}

void actor_proj_plasma_e::sub_4f050(int count)
{
	finger_count = count < 0 ? 0 : (count < 3 ? count : 3);
}

void actor_proj_plasma_e::physics()
{
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	mass.stop_matcher.deny_any(2, 0x20, 0);
	entity_base_t *o = sub_39920();
	if (o) {
		mass.stop_matcher.deny_ptr(o);
		mass.coll_matcher.deny_ptr(o);
	}
	for (int i = 0; i < hit_count; i++) {
		mass.stop_matcher.deny_ptr(hit_entities[i]);
		mass.coll_matcher.deny_ptr(hit_entities[i]);
	}
}

void actor_proj_plasma_e::store_user_state(void *f)
{
	int version = 1;
	class_12d858::store_user_state(f);
	vfs_write(f, &version, 4);
	vfs_write(f, &finger_count, 4);
	vfs_write(f, &stage, 4);
	vfs_write(f, &scale, 4);
	vfs_write(f, &exploded, 1);
}

void actor_proj_plasma_e::restore_user_state(void *f)
{
	int version;
	class_12d858::restore_user_state(f);
	vfs_read(f, &version, 4);
	vfs_read(f, &finger_count, 4);
	vfs_read(f, &stage, 4);
	vfs_read(f, &scale, 4);
	vfs_read(f, &exploded, 1);
	if (exploded)
		kill_pending = 1;
}
