// Lightning bolts of weapons, monsters and force fields (0xc8f50..0xca640). The file name and all names but the class name are ours.
#include "game/menu_command.h"
#include <math.h>
#include "game/electric_finger.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "p3/if_ci.h"

const char *electric_finger_name = "electric_finger";
const char *electric_finger_shader = "shaders/particles/electric_finger.shd";

electric_finger_t::electric_finger_t()
{
	server = 0;
	frame_time = 0.0f;
	start.set(0.0f, 0.0f, 0.0f);
	flash_shader = 0;
	active = true;
	flash = false;
	face_camera = false;
	search_rotation.set(rand() % 80 - 40.0f, rand() % 80 - 40.0f, rand() % 80 - 40.0f);
	shader = 0;
	vertices = 0;
	indices = 0;
	normals = 0;
	texcoords = 0;
	colors = 0;
	for (int i = 0; i < 5; i++) {
		ignored[i].used = false;
		ignored[i].field_d = false;
	}
	fixed_end = false;
	width = 9.0f;
	waves.add(10.0f, 1.0f, 80.0f, 0);
	waves.add(2.0f, 10.0f, 15.0f, 0);
	custom_shader = false;
}

electric_finger_t::~electric_finger_t()
{
	if (vertices)
		mem_sys_free(vertices);
	vertices = 0;
	if (indices)
		mem_sys_free(indices);
	indices = 0;
	if (normals)
		mem_sys_free(normals);
	normals = 0;
	if (texcoords)
		mem_sys_free(texcoords);
	texcoords = 0;
	if (colors)
		mem_sys_free(colors);
	colors = 0;
}

// Gives back the shaders.
void electric_finger_t::release()
{
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	if (shader)
		ci_dec_refs(shader);
	shader = 0;
}

void electric_finger_t::alloc(int segments)
{
	if (custom_shader)
		shader = mm_precache(shader_name.get_text());
	else
		shader = mm_precache(electric_finger_shader);
	this->segments = segments;
	vertex_count = segments * 2;
	index_count = (segments - 1) * 6;
	drawn_index_count = 0;
	vertices = new vec3_t[vertex_count];
	normals = new vec3_t[vertex_count];
	texcoords = new vec2_t[vertex_count];
	indices = new unsigned short[index_count];
	colors = new unsigned long[vertex_count];

	int i, j = 0;
	float alpha = 1.0f;
	float step;
	int solid = (int)(segments * 0.9f);
	step = 1.0f;
	int fading = segments - solid;
	if (fading > 0)
		step = 1.0f / fading;
	for (i = 0; i < segments; i++, j += 2) {
		if (i >= solid) {
			alpha -= step;
			if (alpha < 0.0f)
				alpha = 0.0f;
		}
		int c = (int)(alpha * 255.0f);
		unsigned long color = (((255 << 8 | c) << 8 | c) << 8) | c;
		colors[j] = color;
		colors[j + 1] = color;
	}
	int row = segments;
	segments--;
	j = 0;
	for (i = 0; i < segments; i++, j += 6) {
		indices[j] = i;
		indices[j + 1] = i + row + 1;
		indices[j + 2] = i + row;
		indices[j + 3] = i;
		indices[j + 4] = i + 1;
		indices[j + 5] = i + row + 1;
	}
}

void electric_finger_t::init(int segments)
{
	flash_shader = mm_precache("shaders/particles/proj_plasma_explo.shd");
	flash_size = 15.0f;
	flash_alpha = 1.0f;
	field_2f8.set(0.0f, 0.0f, 0.0f);
	flash_corners[0][0] = -1.0f;
	flash_corners[0][1] = 1.0f;
	flash_corners[0][2] = 0.0f;
	flash_texcoords[0].set(0.0f, 0.0f);
	flash_colors[0] = 0xffffffff;
	flash_corners[1][0] = 1.0f;
	flash_corners[1][1] = 1.0f;
	flash_corners[1][2] = 0.0f;
	flash_texcoords[1].set(1.0f, 0.0f);
	flash_colors[1] = 0xffffffff;
	flash_corners[2][0] = -1.0f;
	flash_corners[2][1] = -1.0f;
	flash_corners[2][2] = 0.0f;
	flash_texcoords[2].set(0.0f, 1.0f);
	flash_colors[2] = 0xffffffff;
	flash_corners[3][0] = 1.0f;
	flash_corners[3][1] = 1.0f;
	flash_corners[3][2] = 0.0f;
	flash_texcoords[3].set(1.0f, 0.0f);
	flash_colors[3] = 0xffffffff;
	flash_corners[4][0] = 1.0f;
	flash_corners[4][1] = -1.0f;
	flash_corners[4][2] = 0.0f;
	flash_texcoords[4].set(1.0f, 1.0f);
	flash_colors[4] = 0xffffffff;
	flash_corners[5][0] = -1.0f;
	flash_corners[5][1] = -1.0f;
	flash_corners[5][2] = 0.0f;
	flash_texcoords[5].set(0.0f, 1.0f);
	flash_colors[5] = 0xffffffff;
	alloc(segments);
}

void electric_finger_t::update(entity_proc_t *server)
{
	this->server = server;
	if (server) {
		frame_time = (float)server->loc_tdelta;
		age_ignored();
		build();
	}
}

// Lays the strip of vertices along the z axis and lets the waves bend it.
void electric_finger_t::build()
{
	int i;
	float time = (float)server->loc_time;
	vec3_t *v = vertices;
	if (!fixed_end)
		find_target(vec3_t(search_rotation));
	float width = this->width;
	int n = segments;
	float length = start.dist(end);
	float spacing = length / (n - 1);
	if (width < 0.1f)
		width = 0.1f;
	if (spacing < 0.1f)
		spacing = 0.1f;
	float scale = 1.0f / spacing;
	for (i = 0; i < n; i++) {
		float z = i * spacing;
		texcoords[i].set(z * scale, 0.0f);
		texcoords[i + n].set(z * scale, 1.0f);
		v[i].set(0.0f, width, z);
	}
	waves.apply(time, v, v, n, length);
	float height = width * 2.0f;
	for (i = 0; i < n; i++) {
		v[i + n][0] = 0.0f;
		v[i + n][1] = v[i][1] - height;
		v[i + n][2] = v[i][2];
	}
	rotation = end - start;
	cartes_2_ypr(&rotation, rotation);
	drawn_index_count = index_count;
}


void electric_finger_t::find_target(const vec3_t &rotation)
{
	tmatcher_t matcher, coll_matcher;
	matcher.reset_rules(true);
	coll_matcher.reset_rules(false);
	deny_ignored(&coll_matcher);
	deny_ignored(&matcher);
	vec3_t dir, hit, normal, normals, to, best;
	vec3_t from;
	from = start;
	object_e *object = 0;
	int found = 0;

	normals.set(0.0f, 0.0f, 0.0f);
	rand();
	float distance = 600.0f;
	flash = false;

	dir.set(0.0f, -1.0f, 0.0f);
	dir.rotate(rotation);
	to = from + dir * 300.0f;
	if (phys_ray_collide(server, from, to, &hit, &matcher, &coll_matcher)) {
		vdatalist_t *history = phys_collide_history(server);
		const vdatalist_t::node_t *node = history->get_first();
		if (node) {
			void *data = vdatalist_t::get_data(node);
			const colldesc_t *desc = (const colldesc_t *)data;
			if (desc) {
				entity_t *entity = desc->entity;
				object = (object_e *)entity;
			}
			if (object) {
				game_module_t *game = game_module;
				game->sub_e7780(object, &normal);
				normals += normal;
				found++;
				vec3_t delta = hit - from;
				if (distance > delta.length()) {
					distance = delta.length() - 15.0f;
					best = hit;
					flash_rotation = normal;
					if ((object->type & 0x100) == 0x100)
						flash = true;
					else
						flash = false;
				}
			}
		}
	}

	dir.set(-1.0f, 0.0f, 0.0f);
	dir.rotate(rotation);
	to = from + dir * 300.0f;
	if (phys_ray_collide(server, from, to, &hit, &matcher, &coll_matcher)) {
		vdatalist_t *history = phys_collide_history(server);
		const vdatalist_t::node_t *node = history->get_first();
		if (node) {
			void *data = vdatalist_t::get_data(node);
			const colldesc_t *desc = (const colldesc_t *)data;
			if (desc) {
				entity_t *entity = desc->entity;
				object = (object_e *)entity;
			}
			if (object) {
				game_module_t *game = game_module;
				game->sub_e7780(object, &normal);
				normals += normal;
				found++;
				vec3_t delta = hit - from;
				if (distance > delta.length()) {
					distance = delta.length() - 15.0f;
					best = hit;
					flash_rotation = normal;
					if ((object->type & 0x100) == 0x100)
						flash = true;
					else
						flash = false;
				}
			}
		}
	}

	dir.set(1.0f, 0.0f, 0.0f);
	dir.rotate(rotation);
	to = from + dir * 300.0f;
	if (phys_ray_collide(server, from, to, &hit, &matcher, &coll_matcher)) {
		vdatalist_t *history = phys_collide_history(server);
		const vdatalist_t::node_t *node = history->get_first();
		if (node) {
			void *data = vdatalist_t::get_data(node);
			const colldesc_t *desc = (const colldesc_t *)data;
			if (desc) {
				entity_t *entity = desc->entity;
				object = (object_e *)entity;
			}
			if (object) {
				game_module_t *game = game_module;
				game->sub_e7780(object, &normal);
				normals += normal;
				found++;
				vec3_t delta = hit - from;
				if (distance > delta.length()) {
					distance = delta.length() - 15.0f;
					best = hit;
					flash_rotation = normal;
					if ((object->type & 0x100) == 0x100)
						flash = true;
					else
						flash = false;
				}
			}
		}
	}

	dir.set(0.0f, 0.0f, 1.0f);
	dir.rotate(rotation);
	to = from + dir * 300.0f;
	if (phys_ray_collide(server, from, to, &hit, &matcher, &coll_matcher)) {
		vdatalist_t *history = phys_collide_history(server);
		const vdatalist_t::node_t *node = history->get_first();
		if (node) {
			void *data = vdatalist_t::get_data(node);
			const colldesc_t *desc = (const colldesc_t *)data;
			if (desc) {
				entity_t *entity = desc->entity;
				object = (object_e *)entity;
			}
			if (object) {
				game_module_t *game = game_module;
				game->sub_e7780(object, &normal);
				normals += normal;
				found++;
				vec3_t delta = hit - from;
				if (distance > delta.length()) {
					distance = delta.length() - 15.0f;
					best = hit;
					flash_rotation = normal;
					if ((object->type & 0x100) == 0x100)
						flash = true;
					else
						flash = false;
				}
			}
		}
	}

	dir.set(0.0f, 0.0f, -1.0f);
	dir.rotate(rotation);
	to = from + dir * 300.0f;
	if (phys_ray_collide(server, from, to, &hit, &matcher, &coll_matcher)) {
		vdatalist_t *history = phys_collide_history(server);
		const vdatalist_t::node_t *node = history->get_first();
		if (node) {
			void *data = vdatalist_t::get_data(node);
			const colldesc_t *desc = (const colldesc_t *)data;
			if (desc) {
				entity_t *entity = desc->entity;
				object = (object_e *)entity;
			}
			if (object) {
				game_module_t *game = game_module;
				game->sub_e7780(object, &normal);
				normals += normal;
				found++;
				vec3_t delta = hit - from;
				if (distance > delta.length()) {
					distance = delta.length() - 15.0f;
					best = hit;
					flash_rotation = normal;
					if ((object->type & 0x100) == 0x100)
						flash = true;
					else
						flash = false;
				}
			}
		}
	}

	dir.set(0.0f, 1.0f, 0.0f);
	dir.rotate(rotation);
	to = from + dir * 300.0f;
	if (phys_ray_collide(server, from, to, &hit, &matcher, &coll_matcher)) {
		vdatalist_t *history = phys_collide_history(server);
		const vdatalist_t::node_t *node = history->get_first();
		if (node) {
			void *data = vdatalist_t::get_data(node);
			const colldesc_t *desc = (const colldesc_t *)data;
			if (desc) {
				entity_t *entity = desc->entity;
				object = (object_e *)entity;
			}
			if (object) {
				game_module_t *game = game_module;
				game->sub_e7780(object, &normal);
				normals += normal;
				found++;
				vec3_t delta = hit - from;
				if (distance > delta.length()) {
					distance = delta.length() - 15.0f;
					best = hit;
					flash_rotation = normal;
					if ((object->type & 0x100) == 0x100)
						flash = true;
					else
						flash = false;
				}
			}
		}
	}

	if (found > 0) {
		active = true;
		end = best;
		cartes_2_ypr(&flash_rotation, flash_rotation);
	} else
		active = false;
}

void electric_finger_t::draw()
{
	if (active == true) {
		draw_bolt();
		if (flash == true)
			draw_flash();
	}
}

void electric_finger_t::draw_flash()
{
	if (!flash_shader)
		return;
	float alpha = flash_alpha;
	if (alpha < 0.0f)
		alpha = 0.0f;
	int c = (int)(alpha * 255.0f);
	unsigned long color = (((255 << 8 | c) << 8 | c) << 8) | c;
	flash_colors[0] = color;
	flash_colors[1] = color;
	flash_colors[2] = color;
	flash_colors[3] = color;
	flash_colors[4] = color;
	flash_colors[5] = color;
	float size = flash_size;
	flash_vertices[0][0] = -size;
	flash_vertices[0][1] = size;
	flash_vertices[0][2] = 0.0f;
	flash_vertices[1][0] = size;
	flash_vertices[1][1] = size;
	flash_vertices[1][2] = 0.0f;
	flash_vertices[2][0] = -size;
	flash_vertices[2][1] = -size;
	flash_vertices[2][2] = 0.0f;
	flash_vertices[3][0] = size;
	flash_vertices[3][1] = size;
	flash_vertices[3][2] = 0.0f;
	flash_vertices[4][0] = size;
	flash_vertices[4][1] = -size;
	flash_vertices[4][2] = 0.0f;
	flash_vertices[5][0] = -size;
	flash_vertices[5][1] = -size;
	flash_vertices[5][2] = 0.0f;
	matrix_t m;
	m.unify();
	m.translate(end);
	m.rotate(flash_rotation);
	rend_push_mult(&m, &m);
	vec3_t *vertices = flash_vertices;
	vec2_t *texcoords = flash_texcoords;
	unsigned long *colors = flash_colors;
	rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, flash_shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
	rend_pop();
}

void electric_finger_t::draw_bolt()
{
	if (!shader)
		return;
	int n = drawn_index_count;
	if (n > index_count)
		n = index_count;
	if (n <= 0)
		return;
	axial_t axial;
	axial.unify();
	axial.translate(start);
	if (face_camera) {
		axial_t view;
		view.unify();
		view.translate(start);
		view.rotate(rotation);
		vec3_t camera;
		rend_get_camera(&camera);
		view.inverse.mult_point(&camera);
		rotation[2] = -RAD2DEG(atan2(camera[1], camera[0]));
	}
	axial.rotate(rotation);
	rend_push_mult(&axial.matrix, &axial.inverse);
	rend_cache_render(0x8047, 0, 0, 0.0f, G_TRIANGLE_LIST, shader, vertex_count, n, &vertices, &colors, &texcoords, &normals, 0, indices, 0, 0.0f, 0);
	rend_pop();
}

void electric_finger_t::age_ignored()
{
	for (int i = 0; i < 5; i++) {
		if (ignored[i].used && !ignored[i].field_d) {
			ignored[i].time -= frame_time;
			if (ignored[i].time <= 0.0f && !ignored[i].field_c)
				ignored[i].used = false;
			ignored[i].field_c = false;
		}
	}
}

void electric_finger_t::deny_ignored(tmatcher_t *matcher)
{
	matcher->reset_ptrs();
	for (int i = 0; i < 5; i++) {
		if (ignored[i].used)
			matcher->deny_ptr(ignored[i].entity);
	}
}

void electric_finger_t::ignore(entity_t *entity, float time, bool keep, bool forever)
{
	if (entity) {
		for (int i = 0; i < 5; i++) {
			if (ignored[i].used == true) {
				if (entity == ignored[i].entity) {
					ignored[i].time = time;
					return;
				}
			} else {
				ignored[i].used = true;
				ignored[i].time = time;
				ignored[i].entity = entity;
				ignored[i].field_c = keep;
				ignored[i].field_d = forever;
				return;
			}
		}
	}
}

void electric_finger_t::set_shader(const char *name)
{
	if (!name)
		name = electric_finger_shader;
	custom_shader = true;
	shader_name.set(name);
	if (shader) {
		ci_dec_refs(shader);
		shader = mm_precache(shader_name.get_text());
	}
}
