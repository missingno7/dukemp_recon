// Names: see the header.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_teleffect_e.h"
#include "game/gen/flashlight_e.h"
#include "plugins/p3_inl.h"
#include "p3/if_mm.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_teleffect = "actor_teleffect";

// Memory of a model instance, as far as this file needs it
#include "plugins/granny.h"
struct skmod_model_mem_t {
	int unk_0;	// members: skmod_inst_t in src/skmod/skmod.cpp
	void *unk_4;
	granny_sequence_t unk_8;
	granny_state_t unk_10;
	granny_rendering_t unk_dc;
	bool unk_e4;
	int unk_e8;
	vec3_t unk_ec;
	float unk_f8;
	void *unk_fc;
	int unk_100[5];
	int *vertex_counts;	// 0x114, of the parts
	int *index_counts;	// 0x118
	void *unk_11c[2];
	vec2_t **coords;	// 0x124
};

static const float effect_time = 1.0f;
static const float normal_length = 15.0f;
static const float ring_height = 80.0f;
static const float sprite_speed = 50.0f;
static const float sprite_step = 3.0f;
static const float circle_in = effect_time * 0.0f;
static const float circle_out = effect_time * 0.75f;
static const float circle_period = circle_out - circle_in;
static const float alpha_in = effect_time * 0.3f;
static const float alpha_out = effect_time * 0.8f;
static const float alpha_period = alpha_out - alpha_in;
static const float part_in = effect_time * 0.5f;
static const float part_out = (float)(effect_time * 1.0);
static const float part_period = part_out - part_in;

actor_teleffect_e::actor_teleffect_e()
{
	storeable_state = 0;
	mass.physics = 0;
	sprite_shader = 0;
	model_shader = 0;
	ring_shader = 0;
	field_a90 = false;
	start_time = 0.0;
	model = 0;
	rising = 0;
	falling = 0;
	rising_count = 0;
	falling_count = 0;
	reverse = false;
	part_count = 0;
	memset(part_mesh, 0, sizeof(part_mesh));
	memset(&ring, 0, sizeof(ring));
	memset(part_color, 0, sizeof(part_color));
	memset(part_mesh_size, 0, sizeof(part_mesh_size));
	sound_in = 0;
	sound_out = 0;
	light = 0;
}

actor_teleffect_e::~actor_teleffect_e()
{
}

void actor_teleffect_e::init()
{
	object_e::init();
	sound_out = snd_new("sounds/e01/other/teleport_out.ogg", 1, server);
	sound_in = snd_new("sounds/e01/other/teleport_in.ogg", 1, server);
	sprite_shader = mm_precache("shaders/particles/teleffect.shd");
	model_shader = mm_precache("shaders/effects/te_model_mesh.shd");
	ring_shader = mm_precache("shaders/effects/te_round_mesh.shd");
	entity_t *entity = game_module->sub_e9120(server, classname_flashlight, 0);
	if (entity) {
		possess(entity);
		light = (flashlight_e *)entity;
		light->set_value("enlight_object", "true");
		light->set_value("cast_shadow", "false");
		light->set_value("light_envelope", "0");
		light->set_value("distance", "100");
		light->set_value("luminance", "255");
		light->set_value("color", "< 0 10 75 >");
		light->init();
	}
}

void actor_teleffect_e::destroy()
{
	class_137000::destroy();
	if (sprite_shader)
		ci_dec_refs(sprite_shader);
	sprite_shader = 0;
	if (model_shader)
		ci_dec_refs(model_shader);
	model_shader = 0;
	if (ring_shader)
		ci_dec_refs(ring_shader);
	ring_shader = 0;
	if (ring.vertices)
		mem_sys_free(ring.vertices);
	if (ring.colors)
		mem_sys_free(ring.colors);
	if (ring.coords)
		mem_sys_free(ring.coords);
	if (ring.indices)
		mem_sys_free(ring.indices);
	if (ring.normals)
		mem_sys_free(ring.normals);
	if (rising)
		mem_sys_free(rising);
	rising = 0;
	if (falling)
		mem_sys_free(falling);
	falling = 0;
	for (int i = 0; i < 64; i++) {
		if (part_mesh[i])
			mem_sys_free(part_mesh[i]);
		part_mesh[i] = 0;
	}
	if (sound_out)
		snd_delete(sound_out);
	sound_out = 0;
	if (sound_in)
		snd_delete(sound_in);
	sound_in = 0;
	sub_76130(0);
	memset(&ring, 0, sizeof(ring));
	if (light)
		srv_kill(server, light);
}

void actor_teleffect_e::sub_748a0(skmod_model_t *new_model, bool backwards)
{
	update_transforms();
	sub_76130((c_item_t *)new_model);
	double now = server->loc_time;
	start_time = now;
	reverse = backwards;
	sub_75240();
	sub_75370(true);
	sub_74ff0();
	sub_75660();
	if (sound_out && !backwards) {
		snd_position(sound_out, get_world_pos());
		snd_distances(sound_out, 1000.0f, 10000.0f);
		snd_play(sound_out);
	} else if (sound_in && backwards) {
		snd_position(sound_in, get_world_pos());
		snd_distances(sound_in, 1000.0f, 10000.0f);
		snd_play(sound_in);
	}
	set_transforms_dirty();
	sub_75f80();
	sub_74bb0();
	sub_75b50();
	sub_75e00();
}

bool actor_teleffect_e::sub_749b0()
{
	if (start_time == 0.0)
		return false;
	if (start_time > 0.0 && server->loc_time - start_time < effect_time)
		return false;
	return true;
}

void actor_teleffect_e::c_handler()
{
	float t = 0.0f;
	class_137000::c_handler();
	if (start_time > 0.0 && model) {
		t = (float)(server->loc_time - start_time);
		sub_75f80();
		sub_74bb0();
		sub_75370(false);
		sub_75b50();
		sub_75e00();
		t = reverse ? 1.0f - t / effect_time : t / effect_time;
	}
	if (sub_749b0())
		sub_76130(0);
	if (light && t > 0.0f) {
		light->mass.scale = (int)(65536.0f * 0.92f * t + 65536.0f * (t * (0.08f * t_sin_r((float)server->loc_time * 35.0f))));
	}
	if (light && t <= 0.0f)
		light->activate.send(sid, uid, 0);
	else if (light && t > 0.0f)
		light->activate.send(sid, uid, 1);
}

void actor_teleffect_e::draw(const vec3_t &camera)
{
	if (start_time > 0.0 && model) {
		update_transforms();
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		sub_74f50();
		sub_74d90();
		sub_74df0();
		rend_pop();
	}
}

// Largest horizontal extent of the bounds. The expression is written out at both uses in the original (a macro or typed twice); name ours.
#define BOUNDS_RADIUS() __max((float)fabs(mins[2]), (float)__max(fabs(maxs[2]), (float)__max(fabs(mins[0]), (float)fabs(maxs[0]))))

void actor_teleffect_e::sub_74bb0()
{
	double d = server->loc_time - start_time;
	float t = (float)((d - circle_in) / circle_period);
	if (reverse)
		t = 1.0f - t;
	float step = t * 30.0f;
	float height = t * ring_height;
	for (int i = 0; i < 12; i++) {
		float radius = BOUNDS_RADIUS();
		ring.vertices[i].set(0.0f, height + mins[1], radius);
		float angle = i * step;
		ring.vertices[i].rotate(vec3_t(0.0f, angle, 0.0f));
		ring.vertices[i + 12].set(0.0f, mins[1], radius);
		ring.vertices[i + 12].rotate(vec3_t(0.0f, angle, 0.0f));
	}
}

void actor_teleffect_e::sub_74d90()
{
	if (ring_shader)
		rend_cache_render(0x8007, 0, 0, 0.0f, G_TRIANGLE_LIST, ring_shader, ring.vertex_count, ring.index_count, &ring.vertices, &ring.colors, &ring.coords, &ring.normals, 0, ring.indices, 0, 0.0f, 0xffffffff);
}

void actor_teleffect_e::sub_74df0()
{
	skmod_model_mem_t *mem = model ? (skmod_model_mem_t *)ci_get_mem_fix(model) : 0;
	if (model_shader && model) {
		for (int i = 0; i < part_count; i++) {
			vec3_t *mesh = part_mesh[i];
			vec3_t *vertices = mesh;
			vec3_t *normals = mesh + mem->vertex_counts[i];
			rend_cache_render(0x8007, 0, 0, 0.0f, G_TRIANGLE_LIST, model_shader, mem->vertex_counts[i], mem->index_counts[i], &vertices, 0, &mem->coords[i], &normals, 0,
				(unsigned short *)&normals[mem->vertex_counts[i]], 0, 0.0f, part_color[i]);
		}
		if (mem)
			ci_unfix(model);
	}
}

void actor_teleffect_e::sub_74f50()
{
	if (model) {
		vec3_t pos(0.0f, 0.0f, 0.0f);
		rend_sprite(sprite_shader, pos, 255.0f, rising_count, rising, 0.05f, 0.05f, 0, -1.0f);
		rend_sprite(sprite_shader, pos, 255.0f, falling_count, falling, 0.05f, 0.05f, 0, -1.0f);
	}
}

void actor_teleffect_e::sub_74ff0()
{
	int i;
	if (!ring.vertices) {
		ring.vertex_count = 24;
		ring.vertices = (vec3_t *)mem_sys_alloc(ring.vertex_count * sizeof(vec3_t));
		ring.index_count = 66;
		ring.colors = (unsigned long *)mem_sys_alloc(ring.vertex_count * sizeof(unsigned long));
		ring.coords = (vec2_t *)mem_sys_alloc(ring.vertex_count * sizeof(vec2_t));
		ring.indices = (unsigned short *)mem_sys_alloc(ring.index_count * sizeof(unsigned short));
		ring.normals = (vec3_t *)mem_sys_alloc(ring.vertex_count * sizeof(vec3_t));
	}
	for (i = 0; i < ring.vertex_count; i++) {
		ring.vertices[i].set(0.0f, mins[1], BOUNDS_RADIUS());
		ring.coords[i].set(i % 2 ? 0.0f : 1.0f, i < 12 ? 0.0f : 1.0f);
		ring.colors[i] = 0xffffffff;
	}
	for (i = 0; i < 11; i++) {
		ring.indices[i * 6] = i;
		ring.indices[i * 6 + 1] = i + 1;
		ring.indices[i * 6 + 2] = i + 13;
		ring.indices[i * 6 + 3] = i + 13;
		ring.indices[i * 6 + 4] = i + 12;
		ring.indices[i * 6 + 5] = i;
	}
}

void actor_teleffect_e::sub_75240()
{
	skmod_model_mem_t *mem = model ? (skmod_model_mem_t *)ci_get_mem_fix(model) : 0;
	if (model) {
		part_count = __min(64, skmod_get_part_count((skmod_model_t *)model));
		for (int i = 0; i < part_count; i++) {
			part_mesh_size[i] = skmod_copy_mesh((skmod_model_t *)model, i, 0, 0);
			if (part_mesh_size[i] > 0) {
				if (part_mesh[i])
					mem_sys_free(part_mesh[i]);
				part_mesh[i] = (vec3_t *)mem_sys_alloc(part_mesh_size[i]);
			}
		}
		if (model && mem)
			ci_unfix(model);
	}
}

void actor_teleffect_e::sub_75370(bool measure)
{
	skmod_model_mem_t *mem = model ? (skmod_model_mem_t *)ci_get_mem_fix(model) : 0;
	if (model) {
		if (measure) {
			maxs.set(-99999.0f, -99999.0f, -99999.0f);
			mins.set(99999.0f, 99999.0f, 99999.0f);
		}
		for (int i = 0; i < part_count; i++) {
			skmod_copy_mesh((skmod_model_t *)model, i, part_mesh[i], part_mesh_size[i]);
			vec3_t *vertices = part_mesh[i];
			vec3_t *normals = vertices + mem->vertex_counts[i];
			for (int j = 0; j < mem->vertex_counts[i]; j++) {
				if (_isnan(normals[j][0]))
					normals[j][0] = 0.0f;
				if (_isnan(normals[j][1]))
					normals[j][1] = 0.0f;
				if (_isnan(normals[j][2]))
					normals[j][2] = 0.0f;
			}
			if (measure) {
				for (int j = 0; j < mem->vertex_counts[i]; j++) {
					if (part_mesh[i][j][0] > maxs[0])
						maxs[0] = part_mesh[i][j][0];
					if (part_mesh[i][j][1] > maxs[1])
						maxs[1] = part_mesh[i][j][1];
					if (part_mesh[i][j][2] > maxs[2])
						maxs[2] = part_mesh[i][j][2];
					if (part_mesh[i][j][0] < mins[0])
						mins[0] = part_mesh[i][j][0];
					if (part_mesh[i][j][1] < mins[1])
						mins[1] = part_mesh[i][j][1];
					if (part_mesh[i][j][2] < mins[2])
						mins[2] = part_mesh[i][j][2];
				}
			}
		}
		if (model && mem)
			ci_unfix(model);
	}
}

void actor_teleffect_e::sub_75660()
{
	skmod_model_mem_t *mem = model ? (skmod_model_mem_t *)ci_get_mem_fix(model) : 0;
	float step = (1.0f / game_module->sub_e7f40()) * sprite_step;
	if (mem) {
		int total = 0;
		int vertex = 0;
		int part = 0;
		int j = 0;
		int i = 0;
		for (int k = 0; k < part_count; k++)
			total += (int)(mem->vertex_counts[k] * (1.0f / step));
		rising_count = total / 2;
		falling_count = total - total / 2;
		if (falling)
			mem_sys_free(falling);
		falling = (sprite_t *)mem_sys_alloc(falling_count * sizeof(sprite_t));
		if (rising)
			mem_sys_free(rising);
		rising = (sprite_t *)mem_sys_alloc(rising_count * sizeof(sprite_t));
		while (i < rising_count || j < falling_count) {
			if (i < rising_count) {
				rising[i].pos = part_mesh[part][vertex];
				rising[i].pos -= part_mesh[part][mem->vertex_counts[part] + vertex];
				rising[i].color = 0xffffffff;
				rising[i].rotation = (float)(rand() % 360);
				if (reverse) {
					rising[i].pos[1] += (0.2f + 0.8f * (rising[i].rotation / 360.0f)) * part_period * sprite_speed;
					rising[i].color = 0;
				}
				rising[i].size = (rand() % 100 + 1) * 0.01f;
				rising[i].uv0.set(0.0f, 0.0f);
				rising[i].uv1.set(1.0f, 1.0f);
				vertex += (int)step;
				i++;
				if (vertex >= mem->vertex_counts[part]) {
					vertex = 0;
					part++;
					if (part >= part_count)
						break;
				}
			}
			if (j < falling_count) {
				falling[j].pos = part_mesh[part][vertex];
				falling[j].pos -= part_mesh[part][mem->vertex_counts[part] + vertex];
				falling[j].color = 0xffffffff;
				falling[j].rotation = (float)(rand() % 360);
				if (reverse) {
					falling[j].pos[1] -= (0.2f + 0.8f * (falling[j].rotation / 360.0f)) * part_period * sprite_speed;
					falling[j].color = 0;
				}
				falling[j].size = (rand() % 100 + 1) * 0.01f;
				falling[j].uv0.set(0.0f, 0.0f);
				falling[j].uv1.set(1.0f, 1.0f);
				vertex += (int)step;
				j++;
				if (vertex >= mem->vertex_counts[part]) {
					vertex = 0;
					part++;
					if (part >= part_count)
						break;
				}
			}
		}
	}
	if (model && mem)
		ci_unfix(model);
}

void actor_teleffect_e::sub_75b50()
{
	skmod_model_mem_t *mem = model ? (skmod_model_mem_t *)ci_get_mem_fix(model) : 0;
	double now = server->loc_time;
	double t = now - start_time;
	if (t >= alpha_in && t <= alpha_in + alpha_period) {
		unsigned char alpha = (unsigned char)((float)((t - alpha_in) / alpha_period) * 255.0f);
		if (alpha > 0) {
			for (int i = 0; i < part_count; i++) {
				vec3_t *vertices = part_mesh[i];
				vec3_t *normals = vertices + mem->vertex_counts[i];
				part_color[i] = ((((alpha << 8) | alpha) << 8 | alpha) << 8) | alpha;
				for (int j = 0; j < mem->vertex_counts[i]; j++) {
					vec3_t normal;
					normal = normals[j] * normal_length;
					vec3_t pos;
					pos = vertices[j];
					vec3_t delta;
					delta = normal * ((float)alpha / 255.0f);
					if (reverse) {
						pos += normal;
						delta.negate();
					}
					vertices[j] = pos + delta;
				}
			}
		}
	}
	if (model && mem)
		ci_unfix(model);
}

void actor_teleffect_e::sub_75e00()
{
	skmod_model_mem_t *mem = model ? (skmod_model_mem_t *)ci_get_mem_fix(model) : 0;
	double now = server->loc_time;
	double t = now - start_time;
	float part = (float)((t - alpha_in) / alpha_period);
	unsigned char alpha;
	if (t < alpha_in) {
		if (reverse)
			alpha = 0;
		else
			alpha = 255;
	} else if (t > alpha_out) {
		if (reverse)
			alpha = 255;
		else
			alpha = 0;
	} else
		alpha = (unsigned char)((reverse ? part : 1.0f - part) * 255.0f);
	if (alpha < 255)
		skmod_set_model_bucket((skmod_model_t *)model, 2);
	else
		skmod_set_model_bucket((skmod_model_t *)model, 0);
	for (int i = 0; i < part_count; i++)
		skmod_set_color((skmod_model_t *)model, i, (alpha << 24) | 0xffffff);
	if (model && mem)
		ci_unfix(model);
}

// Rising and falling sprites of the effect: colour from the time, movement by their speed.
void actor_teleffect_e::sub_75f80()
{
	int i;
	unsigned char alpha;
	double now = server->loc_time;
	double t = now - start_time;
	float f = 1.0f - (t_cos_r((float)((t - part_in) / part_period) * 6.28318530718f) + 1.0f) * 0.5f;
	alpha = t <= part_in || t >= part_out ? 0 : (unsigned char)(f * 255.0f);
	for (i = 0; i < rising_count; i++) {
		float speed = (0.2f + 0.8f * (rising[i].rotation / 360.0f));
		speed *= sprite_speed;
		rising[i].color = ((((alpha << 8) | alpha) << 8 | alpha) << 8) | alpha;
		if (alpha > 0) {
			if (reverse)
				rising[i].pos[1] -= (float)(speed * get_tdelta());
			else
				rising[i].pos[1] += speed * get_tdelta();
		}
	}
	for (i = 0; i < falling_count; i++) {
		float speed = (0.2f + 0.8f * (falling[i].rotation / 360.0f)) * sprite_speed;
		falling[i].color = ((((alpha << 8) | alpha) << 8 | alpha) << 8) | alpha;
		if (alpha > 0) {
			if (reverse)
				falling[i].pos[1] += speed * get_tdelta();
			else
				falling[i].pos[1] -= (float)(speed * get_tdelta());
		}
	}
}

void actor_teleffect_e::sub_76130(c_item_t *new_model)
{
	if (model) {
		ci_unlock(model);
		model = 0;
	}
	if (new_model) {
		model = new_model;
		ci_lock(new_model);
	}
}
