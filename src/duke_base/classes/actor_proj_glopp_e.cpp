// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/flashlight_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include "game/ai_server.h"
#include "game/pack_color.h"
#include "game/skmod_instance.h"
#include "game/vec3_mult.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "pmd/engine_inline.h"
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

const char *classname_actor_proj_glopp = "actor_proj_glopp";
float glopp_scale = 1.0f;	// 0x15e48c, nothing refers to it; name ours

static int def_type = 0;
static bool def_silent = false;
static int def_replicate = 0;

evalue_def_t actor_proj_glopp_e::evd_type = { actor_model_e::last_evalue_def(), "type", 0, &def_type, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_proj_glopp_e, type), -1, -1, 0, ME_INT, 0 };
evalue_def_t actor_proj_glopp_e::evd_silent = { &actor_proj_glopp_e::evd_type, "silent", 0, &def_silent, ET_BOOL, 0x0, 1, -1, offsetof(actor_proj_glopp_e, silent), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_proj_glopp_e::evd_replicate = { &actor_proj_glopp_e::evd_silent, "replicate", 0, &def_replicate, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_proj_glopp_e, replicate), -1, -1, 0, ME_INT, 0 };

actor_proj_glopp_e::actor_proj_glopp_e()
{
	mass.physics = 0;
	mass.c_rotation.set(90.0f, 0.0f, 0.0f);
	silent = def_silent;
	type = def_type;
	replicate = def_replicate;
	damage = 15.0f;
	life = 8.0f;
	puddle.used = false;
	puddle_rotation.set(0.0f, 0.0f, 0.0f);
	globs = 0;
	max_globs = 0;
	used = 0;
	first = 0;
	unused = 0;
	glob_count = 0;
	for (int i = 0; i < 6; i++) {
		psys_mesh_t *mesh = &meshes[i];
		mesh->used = false;
		mesh->parts = 0;
	}
	halo_shader = 0;
	shadow_shader = 0;
	spread = 0.0f;
	light = 0;
	field_d6c = 0.0f;
	done = false;
	held = false;
	amount = 1;
	min_speed = 100.0f;
	max_speed = 150.0f;
	field_d70 = 0.5f;
	spawn_pending = true;
}

actor_proj_glopp_e::~actor_proj_glopp_e()
{
	if (globs)
		delete[] globs;
}

void actor_proj_glopp_e::destroy()
{
	class_12da78::destroy();
	sounds.release();
	if (halo_shader)
		ci_dec_refs(halo_shader);
	halo_shader = 0;
	if (shadow_shader)
		ci_dec_refs(shadow_shader);
	shadow_shader = 0;
	for (int i = 0; i < 6; i++) {
		psys_mesh_t *mesh = &meshes[i];
		if (mesh->used) {
			if (mesh->item)
				skmod_free(mesh->item);
			if (mesh->parts) {
				psys_mesh_part_t *part = mesh->parts;
				while (part) {
					if (part->data)
						mem_sys_free(part->data);
					psys_mesh_part_t *p = part;
					part = part->next;
					mem_sys_free(p);
				}
			}
		}
	}
	if (light) {
		light->glopp = 0;
		light->activate.send(sid, uid, 0);
		srv_kill(server, light);
	}
	light = 0;
	particles.release();
	if (type == 1) {
		if (game_module->sub_e6cf0(server))
			game_module->sub_e6cf0(server)->set_target(this, false);
	}
}

void actor_proj_glopp_e::alloc_globs(int count)
{
	if (max_globs <= 0) {
		max_globs = count;
		globs = new glopp_glob_t[count];
	}
}

void actor_proj_glopp_e::init()
{
	class_12da78::init();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(false);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.accept_subset(0x100, 0, true);
	mass.stop_matcher.accept_subset(0x100, 0, true);
	mass.coll_matcher.deny_subset(2, 0x10000000, false);
	mass.stop_matcher.deny_subset(2, 0x10000000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	sounds.count = 3;
	sounds.load("sounds/e01/weap/squish1.ogg", server);
	halo_shader = mm_precache("shaders/effects/glopp_glow.shd");
	shadow_shader = mm_precache("shaders/effects/glopp_glow.shd");
	gravity.set(0.0f, -800.0f, 0.0f);
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		gravity *= settings->gravity_scale * 0.01f;
	alloc_globs(amount);
	psys_mesh_t *mesh = &meshes[0];
	mesh->used = true;
	mesh->item = sub_3e3e0("shaders/effects/glopp_blob.shd", "models/e01/proj/glopp.grn");
	mesh->min_size = 1.0f;
	mesh->max_size = 1.0f;
	mesh->min_count = amount;
	mesh->max_count = amount;
	copy_meshes();
	flashlight_e *flash = (flashlight_e *)game_module->sub_e9120(server, classname_flashlight, 0);
	if (flash) {
		flash->mass.distance = 75.0f;
		flash->mass.cast_shadow = 0;
		flash->mass.luminance = 255.0f;
		flash->mass.enlight_object = 1;
		flash->mass.color.set(0.0f, 255.0f, 0.0f);
		flash->mass.r_position = get_world_pos();
		flash->init();
		light = flash;
		flash->start_on = false;
		light_pos = get_world_pos();
		light->activate.send(sid, uid, 1);
		light->glopp = this;
		light->activate.send(sid, uid, 1);
	}
	particles.set_shader("shaders/effects/glopp_glow.shd");
	particles.alloc(100, 0);
	particles.gravity.set(0.0f, -350.0f, 0.0f);
	if (type == 1)
		game_module->sub_e6cf0(server)->set_target(this, true);
}

skmod_model_t *actor_mover_e::sub_3e3e0(const char *shader, const char *path)
{
	return skmod_alloc(path, &shader, 1);
}

void actor_proj_glopp_e::apply_acceleration(const vec3_t &acceleration)
{
	class_12d858::apply_acceleration(acceleration);
	max_speed = min_speed = acceleration.length();
}

void actor_proj_glopp_e::spawn_globs()
{
	int range = (int)((max_speed - min_speed) * 100.0f);
	if (puddle.used == true) {
		puddle_matrix.unify();
		puddle_matrix.rotate(puddle_rotation);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < 6; i++) {
		if (!meshes[i].used)
			continue;
		float number = rand() % (meshes[i].max_count - meshes[i].min_count + 1) + meshes[i].min_count;
		int count = (int)(game_module->sub_e7f40() * number);
		if (!count)
			count = 1;
		skmod_model_t *model = meshes[i].item;
		for (int j = 0; j < count; j++) {
			glopp_glob_t *glob = add_glob();
			if (!glob)
				break;
			glob->mesh = &meshes[i];
			if (puddle.used == true) {
				random_position(&glob->position);
				glob->position += pos;
			} else {
				glob->position = pos;
			}
			glob->velocity.set(0.0f, 0.0f, 1.0f);
			if (spread > 0.0f) {
				float angle = (float)(rand() % 101 * 0.01);
				angle *= spread;
				glob->velocity.rotate_yaw(angle);
				vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
				glob->velocity.rotate(turn);
			}
			glob->velocity.rotate(mass.c_rotation);
			glob->velocity *= (range > 0 ? (rand() % range) * 0.01f : 0.0f) + min_speed;
			glob->life = life;
			glob->gravity = true;
			glob->fade_delay = glob->life - 3.0f;
			float time = glob->life - glob->fade_delay;
			if (time < 0.01f)
				time = 0.01f;
			glob->fade = 1.0f / time;
			glob->collision = 1;
			glob->model = model;
			glob->shadow.shader = shadow_shader;
			glob->halo.shader = halo_shader;
			glob->state = GLOPP_ACTIVE;
		}
	}
}

void actor_proj_glopp_e::c_handler()
{
	class_12da78::c_handler();
	if (spawn_pending == true) {
		spawn_pending = false;
		spawn_globs();
	}
	if (field_d6c > 0.0f)
		field_d6c -= frame_time;
	particles.origin = get_world_pos();
	particles.radius_squared = 100.0f;
	particles.update(server);
	move_light();
	if (!held) {
		if (done && !pending_signal) {
			if (!(sounds.playing() && type == 2) && !replicated)
				srv_kill(server, this);
		}
		frame_time = (float)server->loc_tdelta;
		if (type == 0) {
			life -= frame_time;
			if (life < 0.0f) {
				finish();
				return;
			}
		}
		move_globs();
		if (first) {
			mass.r_position = first->position;
			set_transforms_dirty();
			if (get_radius(first) > 8.0f)
				on_ground = true;
			else
				on_ground = false;
		}
	}
}

void actor_proj_glopp_e::sub_3e940(vec3_t position)
{
	glopp_glob_t *glob = first;
	mass.r_position = position;
	set_transforms_dirty();
	if (glob)
		glob->position = position;
}

void actor_proj_glopp_e::move_light()
{
	light_pos = mass.r_position;
	if (light) {
		light->mass.r_position = light_pos;
		light->set_transforms_dirty();
	}
}

void actor_proj_glopp_e::finish()
{
	done = true;
}

void actor_proj_glopp_e::splash(const glopp_glob_t *glob, int min_count, int max_count)
{
	if (!done) {
		actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (debris) {
			debris->sub_655b0("glopp particles");
			debris->sub_65780("force_multiplier", 3.0f);
			debris->sub_65780("amount_min", (float)min_count);
			debris->sub_65780("amount_max", (float)max_count);
			debris->sub_65780("scale_min", 0.8f);
			debris->sub_65780("scale_max", 1.3f);
			debris->sub_65780("flare_deg", 45.0f);
			debris->sub_65780("use_box", 1.0f);
			debris->sub_65780("box_size_x", glob->size[0]);
			debris->sub_65780("box_size_y", glob->size[1]);
			debris->sub_65780("box_size_z", glob->size[2]);
			debris->mass.r_position = glob->position + vec3_t(0.0f, 20.0f, 0.0f);
			debris->mass.c_rotation = glob->velocity;
			debris->mass.c_rotation.negate();
			if (debris->mass.c_rotation.length_squared() < 0.001f)
				debris->mass.c_rotation.set(0.0f, 1.0f, 0.0f);
			cartes_2_ypr(&debris->mass.c_rotation, debris->mass.c_rotation);
			debris->init();
		}
		sounds.play(mass.r_position);
	}
}

// Breaks into three smaller ones.
void actor_proj_glopp_e::disperse()
{
	splash(first, 20, 25);
	for (int i = 0; i < 3; i++) {
		actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)srv_spawn_entity(server, classname_actor_proj_glopp, 0);
		if (glopp) {
			glopp->mass.r_position = get_world_pos() + vec3_t(0.0f, 15.0f, 0.0f);
			if (first->size[0] > 1.0f)
				glopp->mass.r_position[1] += rand() % (int)first->size[0];
			if (first->size[2] > 1.0f)
				glopp->mass.r_position[2] += rand() % (int)first->size[2];
			cartes_2_ypr(&glopp->mass.c_rotation, vec3_t(0.0f, 1.0f, 0.0f));
			glopp->min_speed = 300.0f;
			glopp->max_speed = 450.0f;
			glopp->spread = 35.0f;
			glopp->type = 2;
			strcpy(glopp->name, "dispersed_glopp");
			glopp->init();
			glopp->damage = damage;
		}
	}
	finish();
}

void actor_proj_glopp_e::apply_gravity(vec3_t *velocity, const float &factor)
{
	*velocity += gravity * frame_time * factor;
}

void actor_proj_glopp_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	draw_globs();
	particles.draw(camera, true);
}

void actor_proj_glopp_e::draw_halo(glopp_glob_t *glob)
{
	if (glob->halo.shader) {
		matrix_t m;
		m.unify();
		m.translate(glob->position);
		vec3_t dir;
		rend_get_camera(&dir);
		dir = glob->position - dir;
		cartes_2_ypr(&dir, dir);
		m.rotate(dir);
		if (glob->scale[1] * 3.0f > glob->scale[0])
			m.scale(model_scale);
		glob->halo.set_scale(0.5f);
		rend_push_mult(&m, &m);
		vec3_t *pos = glob->halo.pos;
		vec2_t *uv = glob->halo.uv;
		unsigned long *color = glob->halo.color;
		rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, glob->halo.shader, 6, 0, &pos, &color, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_glopp_e::draw_shadow(glopp_glob_t *glob)
{
	if (glob->ground && glob->shadow.shader) {
		glob->shadow_scale = glob->scale[0] * 0.3f;
		vec3_t dir;
		rend_get_camera(&dir);
		dir = dir - glob->point;
		dir.normalize();
		dir *= 20.0f;
		matrix_t m;
		m.unify();
		m.translate(dir + glob->point);
		m.rotate(glob->direction);
		glopp_quad_t *quad = &glob->shadow;
		float scale = glob->shadow_scale;
		for (int i = 0; i < 6; i++) {
			quad->pos[i][0] = quad->shape[i][0] * scale;
			quad->pos[i][1] = quad->shape[i][1] * scale;
		}
		rend_push_mult(&m, &m);
		vec3_t *pos = quad->pos;
		vec2_t *uv = quad->uv;
		unsigned long *color = quad->color;
		rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, glob->shadow.shader, 6, 0, &pos, &color, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_glopp_e::find_ground(glopp_glob_t *glob)
{
	vec3_t start, end, normal, point;
	start = glob->position + vec3_t(0.0f, 1.0f, 0.0f);
	tmatcher_t coll, stop;
	coll.reset_rules(false);
	coll.accept_superset(0x100, 0, true);
	coll.deny_superset(0x100, 0x10000, false);
	coll.deny_superset(0x100, 0x20000, false);
	stop.reset_rules(false);
	end = start - vec3_t(0.0f, 20.0f, 0.0f);
	vec3_t direction;
	direction = end - start;	// never used. Assumption: only a dead store and the inlining show that a vector expression stood here
	const colldesc_t *desc = phys_ray_test(server, start, end, &coll, &stop);
	if (desc && desc->entity) {
		game_module->sub_e7780((object_e *)desc->entity, &normal);
		vec3_t to = desc->local_pos - start;
		if (to.length() < 40.0f) {
			float distance = to.length();	// never used; the original calls length a second time and drops the result
			point = desc->local_pos;
			glob->direction = normal;
		}
		glob->ground = true;
		glob->point = point;
		cartes_2_ypr(&glob->direction, glob->direction);
	} else {
		glob->shadow_scale = 0.1f;
		glob->ground = false;
	}
}

void actor_proj_glopp_e::random_position(vec3_t *position)
{
	vec3_t corner;
	corner[0] = puddle.size[0] * -0.5f;
	int x = (int)(puddle.size[0] * 100.0f + 2.0f);
	corner[1] = puddle.size[1] * -0.5f;
	int y = (int)(puddle.size[1] * 100.0f + 2.0f);
	corner[2] = puddle.size[2] * -0.5f;
	int z = (int)(puddle.size[2] * 100.0f + 2.0f);
	if (!x)
		(*position)[0] = 0.0f;
	else
		(*position)[0] = (rand() % x) * 0.01f + corner[0];
	if (!y)
		(*position)[1] = 0.0f;
	else
		(*position)[1] = (rand() % y) * 0.01f + corner[1];
	if (!z)
		(*position)[2] = 0.0f;
	else
		(*position)[2] = (rand() % z) * 0.01f + corner[2];
	puddle_matrix.mult_point(position);
}

void actor_proj_glopp_e::copy_meshes()
{
	for (int i = 0; i < 6; i++) {
		if (meshes[i].used && meshes[i].item) {
			skmod_set_color(meshes[i].item, 0, 0xffffffff);
			copy_mesh(&meshes[i]);
		}
	}
}

// The same as particle_system_t::copy_mesh
void actor_proj_glopp_e::copy_mesh(psys_mesh_t *mesh)
{
	if (mesh && mesh->item) {
		model_inst_t *inst = (model_inst_t *)((c_item_t *)mesh->item)->get_mem_fix();
		psys_mesh_part_t *part = mesh->parts;
		int count = inst->part_count;
		for (int i = 0; i < count; i++) {
			int size = skmod_copy_mesh(mesh->item, i, 0, 0);
			if (size > 0) {
				if (!part) {
					part = (psys_mesh_part_t *)mem_sys_alloc(sizeof(psys_mesh_part_t));
					mesh->parts = part;
				} else {
					part->next = (psys_mesh_part_t *)mem_sys_alloc(sizeof(psys_mesh_part_t));
					part = part->next;
				}
				part->next = 0;
				part->index = i;
				part->vertex_count = inst->vertex_counts[i];
				part->index_count = inst->index_counts[i];
				part->size = size;
				part->data = (vec3_t *)mem_sys_alloc(size);
				part->shader = inst->shaders[i];
				skmod_copy_mesh(mesh->item, part->index, part->data, part->size);
			}
		}
		if (mesh->item)
			((c_item_t *)mesh->item)->unfix(1);
	}
}

glopp_glob_t *actor_proj_glopp_e::add_glob()
{
	glopp_glob_t *glob = unused;
	if (glob) {
		unused = glob->next;
	} else {
		if (used >= max_globs)
			return 0;
		glob = &globs[used++];
	}
	if (glob) {
		glob->mesh = 0;
		glob->size.set(1.0f, 1.0f, 1.0f);
		glob->rotation.set(0.0f, 0.0f, 0.0f);
		glob->velocity.set(0.0f, 0.0f, 0.0f);
		glob->spin.set(0.0f, 0.0f, 0.0f);
		glob->scale.set(1.0f, 1.0f, 1.0f);
		glob->field_48.set(1.0f, 1.0f, 1.0f);
		glob->target_scale.set(1.0f, 1.0f, 1.0f);
		glob->on_ground = false;
		glob->landed = false;
		glob->flat = false;
		glob->touching = false;
		glob->state = GLOPP_IDLE;
		glob->ground = false;
		glob->gravity_factor = 1.0f;
		glob->side = 0;
		glob->alpha = 1.0f;
		glob->spread_time = 0.0f;
		glob->touch_time = 0.0f;
		glob->fade_state = 1;
		glob->color = 0xffffffff;
		glob->fade = 0.33f;
		glob->fade_delay = 7.0f;
		glob->shadow_scale = 0.1f;
		glob->next = first;
		first = glob;
		glob_count++;
		return glob;
	}
	return 0;
}

void actor_proj_glopp_e::remove_glob(glopp_glob_t *glob)
{
	if (glob) {
		if (glob == first)
			first = glob->next;
		glob->next = unused;
		unused = glob;
		glob_count--;
	}
}

void actor_proj_glopp_e::damage_touching(const glopp_glob_t *glob)
{
	float radius = get_radius(glob);
	spawn_search("s=%d?t=%d", sid, 2);
	class_137000 *victim = (class_137000 *)spawn_search_get();
	while (victim) {
		if (victim->mass.physics
			&& glob->position[1] - 5.0f <= victim->get_world_pos()[1] + victim->mass.dimensions[1]
			&& glob->position[1] + 5.0f >= victim->get_world_pos()[1] - victim->mass.dimensions[1]) {
			const vec3_t &pos = victim->get_world_pos();
			float dx = pos[0] - glob->position[0];
			float dz = pos[2] - glob->position[2];
			if ((float)sqrt(dx * dx + dz * dz) <= radius + victim->mass.dimensions[0])
				victim->vf_102(3, damage, vec3_t(0.0f, 0.0f, 0.0f), this, sub_398a0());
		}
		victim = (class_137000 *)spawn_search_get();
	}
	spawn_search_stop();
}

float actor_proj_glopp_e::get_radius(const glopp_glob_t *glob)
{
	return glob->size[0] * 0.9f;
}

void actor_proj_glopp_e::draw_globs()
{
	glopp_glob_t *glob = first;
	axial_t axial;
	vec3_t scale;
	for (int i = 0; i < 6; i++) {
		psys_mesh_t *mesh = &meshes[i];
		if (mesh->used && mesh->item) {
			skmod_set_model_enabled(mesh->item, true);
			break;
		}
	}
	while (glob) {
		if (glob->model) {
			axial.unify();
			axial.translate(glob->position + vec3_t(0.0f, 2.0f, 0.0f));
			axial.rotate(glob->rotation);
			scale = glob->scale;
			scale *= vec3_t(t_sin_r((float)get_time() * 3.0f) * 0.01f + 1.0f, 1.0f, t_sin_r((float)get_time() * 4.0f) * 0.01f + 1.0f);
			if (glob->scale[1] * 3.0f > glob->scale[0])
				axial.scale(scale * model_scale);
			else
				axial.scale(scale);
			rend_push_mult(&axial.matrix, &axial.inverse);
			draw_glob_mesh(glob);
			rend_pop();
		}
		draw_shadow(glob);
		if (glob->scale[1] * 3.0f > glob->scale[0])
			draw_halo(glob);
		glob = glob->next;
	}
}

static inline void fill_colors(unsigned long *colors, unsigned long color, int count)
{
	for (int i = 0; i < count; i++)
		colors[i] = color;
}

// Draws the parts of the mesh of a glob. The same helper as in particle_system.cpp, with a color per vertex; the original has no copy of its own.
static inline void draw_mesh_parts(psys_mesh_part_t *part, model_inst_t *inst, actor_proj_glopp_e *actor, glopp_glob_t *glob)
{
	vec3_t *xyz;
	vec3_t *normals;
	vec2_t *uv;
	unsigned short *indices;
	unsigned long *colors;
	while (part) {
		if (part->shader && part->data && part->vertex_count <= 200) {
			unsigned long color = glob->color;
			unsigned long *base = glob->colors;
			fill_colors(base, color, part->vertex_count);
			vec3_t *data = part->data;
			xyz = data;
			normals = data + part->vertex_count;
			indices = (unsigned short *)(normals + part->vertex_count);
			uv = inst->texcoords[part->index];
			colors = base;
			rend_cache_render(0x8047, 1, 0, 0.0f, G_TRIANGLE_LIST, part->shader, part->vertex_count, part->index_count, &xyz, &colors, &uv, &normals, 0, indices, (vec3_t *)&actor->get_world_pos(), actor->mass.bsphere.radius, 0);
		}
		part = part->next;
	}
}

void actor_proj_glopp_e::draw_glob_mesh(glopp_glob_t *glob)
{
	if (glob->mesh) {
		psys_mesh_part_t *part = glob->mesh->parts;
		model_inst_t *inst = (model_inst_t *)((c_item_t *)glob->model)->get_mem_fix();
		draw_mesh_parts(part, inst, this, glob);
		if (glob->model && inst)
			((c_item_t *)glob->model)->unfix(1);
	}
}

void actor_proj_glopp_e::move_glob(glopp_glob_t *glob)
{
	bool hit = false;
	if (glob) {
		vec3_t start = glob->position + vec3_t(0.0f, 1.0f, 0.0f);
		vec3_t end = glob->position + glob->velocity * frame_time;
		phys_ray_test(server, start, end, &mass.stop_matcher, &mass.coll_matcher);
		const vdatalist_t::node_t *node = phys_collide_history(server)->get_first();
		while (node) {
			const colldesc_t *desc = (const colldesc_t *)vdatalist_t::get_data(node);
			if (desc)
				hit |= hit_glob(glob, desc);
			if (hit)
				end = desc->local_pos;
			node = node->next;
		}
		glob->position = end;
	}
}

// Returns true if the glob is stopped.
bool actor_proj_glopp_e::hit_glob(glopp_glob_t *glob, const colldesc_t *desc)
{
	bool hit = false;
	if (desc->entity->type & 2) {
		if (glob->state <= GLOPP_ACTIVE) {
			glob->state = GLOPP_WAIT;
			((class_137000 *)desc->entity)->vf_102(3, damage, vec3_t(0.0f, 0.0f, 0.0f), this, sub_398a0());
		}
		if (type == 2) {
			if (replicate > 0)
				replicate_glob(glob);
			splash(glob, 10, 15);
			finish();
		}
		glob->velocity[0] = glob->velocity[2] = 0.0f;
	} else if (!((object_e *)desc->entity)->mass.physics) {
		return false;
	} else if (desc->entity->type & 0x100) {
		hit = true;
		glob->touching = true;
		glob->touch_time = 0.1f;
		if (type == 2) {
			if (replicate > 0)
				replicate_glob(glob);
			splash(glob, 10, 15);
			finish();
		}
		glob->velocity.set(0.0f, 0.0f, 0.0f);
		glob->landed = true;
		vec3_t normal;
		normal[0] = desc->plane[0];
		normal[1] = desc->plane[1];
		normal[2] = desc->plane[2];
		vec3_normalize(&normal);
		if (normal[1] >= 0.0f)
			glob->gravity_factor = normal[1] * 0.95f + 0.05f;
		else
			glob->gravity_factor = 1.0f;
		if (normal.length_squared() > 0.5f && !(normal[1] >= 0.1f))
			glob->on_ground = false;
		else
			glob->on_ground = true;
	}
	return hit;
}

void actor_proj_glopp_e::replicate_glob(const glopp_glob_t *glob)
{
	if (replicate > 0) {
		actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)srv_spawn_entity(server, classname_actor_proj_glopp, 0);
		if (glopp) {
			glopp->mass.r_position = glob->position + vec3_t(0.0f, 1.0f, 0.0f);
			glopp->mass.c_rotation = mass.c_rotation;
			glopp->min_speed = min_speed;
			glopp->max_speed = max_speed;
			glopp->spread = 0.0f;
			glopp->type = type;
			strcpy(glopp->name, "replicated_glopp");
			glopp->damage = damage;
			glopp->replicate = replicate - 1;
			glopp->init();
		}
	}
	replicate = 0;
}

void actor_proj_glopp_e::shape_glob(glopp_glob_t *glob)
{
	float speed = glob->velocity[1];
	bool flying = false;
	bool up;
	if (glob->gravity_factor < 0.1f)
		speed *= 20.0f;
	if (!glob->touching) {
		flying = true;
		if (speed > 0.0f)
			up = true;
		else
			up = false;
	}
	if (glob->gravity && flying == true) {
		if (!up)
			speed *= -1.0f;
		glob->target_scale[1] = speed * 0.004f + 1.0f;
		if (glob->target_scale[1] > 6.0f)
			glob->target_scale[1] = 6.0f;
		glob->target_scale[0] = 1.0f / glob->target_scale[1];
		glob->target_scale[2] = 1.0f / glob->target_scale[1];
		vec3_t dir;
		dir = glob->velocity;
		vec3_normalize(&dir);
		glob->rotation = vec3_t(up == true ? dir[2] * -90.0f : dir[2] * 90.0f + 180.0f, 0.0f, dir[0] * 90.0f);
		glob->flat = false;
	} else {
		glob->target_scale[1] = 0.33f;
		glob->target_scale[0] = 1.0f / 0.33f;
		glob->target_scale[2] = 1.0f / 0.33f;
		glob->rotation.set(0.0f, 0.0f, 0.0f);
		glob->velocity[0] = 0.0f;
		glob->velocity[2] = 0.0f;
		if (!glob->flat) {
			glob->flat = true;
			glob->scale *= model_scale;
		}
	}
	if (glob->flat == true) {
		glob->target_scale[0] = 15.0f;
		glob->target_scale[1] = 0.2f;
		glob->target_scale[2] = glob->target_scale[0];
		glob->spread_time = v_min(5.0f, glob->spread_time + frame_time);
	} else {
		glob->spread_time = 1.0f;
	}
	vec3_t delta = glob->target_scale - glob->scale;
	float step = frame_time;
	if (glob->flat == true) {
		if (glob->target_scale[0] < 7.0f)
			step /= glob->spread_time;
		else
			step *= 0.5f / glob->spread_time;
		if (glob->spread_time > 5.0f)
			step = 0.0f;
	} else {
		step = frame_time;
	}
	delta *= step;
	if (!spread_glob(glob)) {
		glob->scale += delta;
		if (glob->scale[0] > glob->target_scale[0])
			glob->scale[0] = glob->target_scale[0];
		if (glob->scale[1] > glob->target_scale[1])
			glob->scale[1] = glob->target_scale[1];
		if (glob->scale[2] > glob->target_scale[2])
			glob->scale[2] = glob->target_scale[2];
		vec3_t scale = glob->scale;
		glob->size = scale * 5.0f;
		if (!glob->on_ground) {
			glob->size[0] = 5.0f;
			glob->size[2] = 5.0f;
		}
	}
	if (glob->touch_time <= 0.0f)
		glob->touching = false;
	else
		glob->touch_time -= frame_time;
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	find_ground(glob);
}

// Looks for an edge next to a flat glob, on another side each time. There the glob comes off and falls: true.
bool actor_proj_glopp_e::spread_glob(glopp_glob_t *glob)
{
	if (glob && glob->flat && glob->on_ground && type == 0) {
		vec3_t start = glob->position + vec3_t(0.0f, 1.0f, 0.0f);
		vec3_t from = start;
		switch (glob->side) {
		case 0:
			from[0] = start[0] - (glob->size[0] + 5.1f);
			break;
		case 1:
			from[0] = start[0] + glob->size[0] + 5.1f;
			break;
		case 2:
			from[2] = start[2] - (glob->size[2] + 5.1f);
			break;
		default:
			from[2] = start[2] + glob->size[2] + 5.1f;
			break;
		}
		glob->side++;
		if (glob->side > 3)
			glob->side = 0;
		vec3_t to = from + vec3_t(0.0f, -(glob->size[1] + 10.0f), 0.0f);
		tmatcher_t matcher;
		matcher.reset_rules(false);
		matcher.accept_superset(0x100, 0, true);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		colldesc_t *hit = phys_ray_test(server, from, to, &matcher, &matcher);
		if (hit == 0) {
			glob->flat = false;
			glob->on_ground = false;
			glob->position = from;
			glob->velocity.set(0.0f, 0.0f, 0.0f);
			glob->size.set(5.0f, 5.0f, 5.0f);
			glob->target_scale.set(1.0f, 1.0f, 1.0f);
			glob->scale.set(1.0f, 1.0f, 1.0f);
			glob->landed = false;
			glob->touching = false;
			splatter(glob, 5);
			return true;
		}
	}
	return false;
}

void actor_proj_glopp_e::splatter(const glopp_glob_t *glob, int count)
{
	vec3_t position = glob->position;
	vec3_t rotation(90.0f, 0.0f, 0.0f);
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
		if (!p)
			break;
		p->pos = position;
		float angle = (float)(rand() % 101 * 0.01);
		angle *= 30.0f;
		vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(angle);
		p->velocity.rotate(turn);
		p->velocity.rotate(rotation);
		p->velocity *= (rand() % 50 + 50.0f);
		p->life = (rand() % 50) * 0.1f + 1.0f;
		p->size = 1.0f;
		p->shrink = 0.0f;
		p->gravity = true;
		p->additive = 1;
		p->collision = PSYS_COLLIDE_STOP;
		p->is_trail = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f / p->life;
	}
}

void actor_proj_glopp_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (first && type == 9 && damage > 20.0f && get_radius(first) > 30.0f)
		disperse();
}

void actor_proj_glopp_e::store_user_state(void *file)
{
	int version = 1;
	class_12d858::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &first, 4);
	if (first) {
		vfs_write(file, first, 136);
	}
}

void actor_proj_glopp_e::restore_user_state(void *file)
{
	int version;
	int have_glob;
	class_12d858::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &have_glob, 4);
	if (have_glob) {
		if (!first)
			spawn_globs();
		if (first)
			vfs_read(file, first, 136);
	}
}

glopp_glob_t::glopp_glob_t()
{
	int i;
	halo.shader = 0;
	shadow.shader = 0;
	glopp_quad_t *quad = &halo;
	quad->shape[0][0] = -20.0f;
	quad->shape[0][1] = 20.0f;
	quad->shape[0][2] = 0.0f;
	quad->uv[0].set(0.0f, 0.0f);
	quad->color[0] = 0xffffffff;
	quad->shape[1][0] = 20.0f;
	quad->shape[1][1] = 20.0f;
	quad->shape[1][2] = 0.0f;
	quad->uv[1].set(1.0f, 0.0f);
	quad->color[1] = 0xffffffff;
	quad->shape[2][0] = -20.0f;
	quad->shape[2][1] = -20.0f;
	quad->shape[2][2] = 0.0f;
	quad->uv[2].set(0.0f, 1.0f);
	quad->color[2] = 0xffffffff;
	quad->shape[3][0] = 20.0f;
	quad->shape[3][1] = 20.0f;
	quad->shape[3][2] = 0.0f;
	quad->uv[3].set(1.0f, 0.0f);
	quad->color[3] = 0xffffffff;
	quad->shape[4][0] = 20.0f;
	quad->shape[4][1] = -20.0f;
	quad->shape[4][2] = 0.0f;
	quad->uv[4].set(1.0f, 1.0f);
	quad->color[4] = 0xffffffff;
	quad->shape[5][0] = -20.0f;
	quad->shape[5][1] = -20.0f;
	quad->shape[5][2] = 0.0f;
	quad->uv[5].set(0.0f, 1.0f);
	quad->color[5] = 0xffffffff;
	for (i = 0; i < 6; i++)
		quad->pos[i][2] = 0.0f;
	quad = &shadow;
	quad->shape[0][0] = -30.0f;
	quad->shape[0][1] = 30.0f;
	quad->shape[0][2] = 0.0f;
	quad->uv[0].set(0.0f, 0.0f);
	quad->color[0] = 0xffffffff;
	quad->shape[1][0] = 30.0f;
	quad->shape[1][1] = 30.0f;
	quad->shape[1][2] = 0.0f;
	quad->uv[1].set(1.0f, 0.0f);
	quad->color[1] = 0xffffffff;
	quad->shape[2][0] = -30.0f;
	quad->shape[2][1] = -30.0f;
	quad->shape[2][2] = 0.0f;
	quad->uv[2].set(0.0f, 1.0f);
	quad->color[2] = 0xffffffff;
	quad->shape[3][0] = 30.0f;
	quad->shape[3][1] = 30.0f;
	quad->shape[3][2] = 0.0f;
	quad->uv[3].set(1.0f, 0.0f);
	quad->color[3] = 0xffffffff;
	quad->shape[4][0] = 30.0f;
	quad->shape[4][1] = -30.0f;
	quad->shape[4][2] = 0.0f;
	quad->uv[4].set(1.0f, 1.0f);
	quad->color[4] = 0xffffffff;
	quad->shape[5][0] = -30.0f;
	quad->shape[5][1] = -30.0f;
	quad->shape[5][2] = 0.0f;
	quad->uv[5].set(0.0f, 1.0f);
	quad->color[5] = 0xffffffff;
	for (i = 0; i < 6; i++)
		quad->pos[i][2] = 0.0f;
}
