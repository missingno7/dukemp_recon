// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/rope_e.h"
#include "p3/if_rend.h"
#include "p3/if_ci.h"
#include "p3/p3_asm.h"
#include <string.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_rope = "rope";

static const char *def_shader = "shaders/e01/rope.shd";
static const char *enum_lock_type[] = { "Lock at target", (const char *)0, "Lock here", (const char *)1, "Lock both", (const char *)2, 0 };
static int def_resolution = 1;
static float def_width = 3.0f;
static vec3_t def_target_offset_value(0.0f, 0.0f, 0.0f);
static vec3_t def_curve_value(0.0f, 0.0f, 0.0f);
static vec3_t def_curve_target_value(0.0f, 0.0f, 0.0f);
static int def_lock_type = 0;

evalue_def_t rope_e::evd_target = { &object_e::evd_useable, "target", 0, "", ET_STRING, 0x0, 32, -1, offsetof(rope_e, target), -1, -1, 0, ME_STRING, 0 };
evalue_def_t rope_e::evd_target_offset = { &rope_e::evd_target, "target_offset", 0, &def_target_offset_value, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(rope_e, target_offset), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_shader = { &rope_e::evd_target_offset, "shader", 0, def_shader, ET_SKIN, 0x0, 64, -1, offsetof(rope_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t rope_e::evd_width = { &rope_e::evd_shader, "width", 0, &def_width, ET_REAL, 0x0, 4, -1, offsetof(rope_e, width), -1, -1, 0, ME_REAL, 0 };
evalue_def_t rope_e::evd_lock_type = { &rope_e::evd_width, "lock_type", 0, &def_lock_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(rope_e, lock_type), -1, -1, 0, ME_INT, (void *)enum_lock_type };
evalue_def_t rope_e::evd_curve = { &rope_e::evd_lock_type, "curve", 0, &def_curve_value, ET_POINT, 0x20, sizeof(vec3_t), -1, offsetof(rope_e, curve), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_curve_target = { &rope_e::evd_curve, "curve_target", 0, &def_curve_target_value, ET_POINT, 0x20, sizeof(vec3_t), -1, offsetof(rope_e, curve_target), -1, -1, 0, ME_POINT, 0 };
evalue_def_t rope_e::evd_resolution = { &rope_e::evd_curve_target, "resolution", 0, &def_resolution, ET_INT, 0x0, sizeof(int), -1, offsetof(rope_e, resolution), -1, -1, 0, ME_INT, 0 };

rope_e::rope_e()
{
	type |= 0x200000;
	target_entity = 0;
	target[0] = '\0';
	target_offset = def_target_offset_value;
	width = def_width;
	resolution = def_resolution;
	curve = def_curve_value;
	curve_target = def_curve_target_value;
	shader[0] = '\0';
	lock_type = def_lock_type;
	strcpy(shader, def_shader);
	material = 0;
	indices = 0;
	texcoords = 0;
	points = 0;
}

rope_e::~rope_e()
{
}

void rope_e::init()
{
	object_e::init();
	if (resolution <= 0)
		resolution = 1;
	spawn_search("s=%d?t=%d?n=%s", sid, 1, target);
	target_entity = spawn_search_get();
	spawn_search_stop();
	curve_dir = curve - get_world_pos();
	curve_target_dir = curve_target - get_world_pos();
	if (target_entity && shader[0])
		material = mm_precache(shader);
	points = (vec3_t *)mem_sys_alloc((resolution + 1) * 4 * sizeof(vec3_t));
	indices = (unsigned short *)mem_sys_alloc(resolution * 24 * sizeof(unsigned short));
	texcoords = (vec2_t *)mem_sys_alloc((resolution + 1) * 4 * sizeof(vec2_t));
	int i;
	for (i = 0; i <= resolution; i++) {
		float v = (float)i / resolution;
		texcoords[i * 4].set(0.0f, v);
		texcoords[i * 4 + 1].set(1.0f, v);
		texcoords[i * 4 + 2].set(0.0f, v);
		texcoords[i * 4 + 3].set(1.0f, v);
	}
	for (i = 0; i < resolution; i++) {
		unsigned short *index = &indices[i * 24];
		int first = i * 4;
		index[0] = first;
		index[1] = first + 5;
		index[2] = first + 4;
		index[3] = first;
		index[4] = first + 1;
		index[5] = first + 5;
		index[6] = first + 1;
		index[7] = first + 2;
		index[8] = first + 5;
		index[9] = first + 2;
		index[10] = first + 6;
		index[11] = first + 5;
		index[12] = first + 2;
		index[13] = first + 7;
		index[14] = first + 6;
		index[15] = first + 2;
		index[16] = first + 3;
		index[17] = first + 7;
		index[18] = first + 3;
		index[19] = first + 4;
		index[20] = first + 7;
		index[21] = first + 3;
		index[22] = first;
		index[23] = first + 4;
	}
}

void rope_e::destroy()
{
	entity_t::destroy();
	if (material)
		ci_dec_refs(material);
	material = 0;
	mem_sys_free(points);
	mem_sys_free(indices);
	mem_sys_free(texcoords);
}

void rope_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (stricmp(def->name, "curve") == 0)
		curve = mass.r_position + vec3_t(32.0f, 32.0f, 32.0f);
	if (stricmp(def->name, "curve_target") == 0)
		curve_target = mass.r_position - vec3_t(32.0f, 32.0f, 32.0f);
}

void rope_e::draw(const vec3_t &view)
{
	entity_t::draw(view);
	if (target_entity) {
		vec3_t start = get_world_pos();
		vec3_t end, center, pos, dir;
		end = target_offset;
		((object_e *)target_entity)->mass.axial.matrix.mult_point(&end, end);
		center.lerp(end, start, 0.5f);
		float length = start.dist(end);
		float radius = length * 0.6f;
		if (rend_sphere_visible(center, radius)) {
			float scale = (length * 0.05f);
			if (resolution == 1) {
				points[0].set(start[0] - width, start[1], start[2] - width);
				points[1].set(start[0] + width, start[1], start[2] - width);
				points[2].set(start[0] + width, start[1] + width, start[2] + width);
				points[3].set(start[0] - width, start[1] + width, start[2] + width);
				points[4].set(end[0] - width, end[1], end[2] - width);
				points[5].set(end[0] + width, end[1], end[2] - width);
				points[6].set(end[0] + width, end[1] + width, end[2] + width);
				points[7].set(end[0] - width, end[1] + width, end[2] + width);
				switch (lock_type) {
				case 1:
					texcoords[4][1] = scale;
					texcoords[5][1] = scale;
					texcoords[6][1] = scale;
					texcoords[7][1] = scale;
					break;
				case 0:
					texcoords[0][1] = -scale;
					texcoords[1][1] = -scale;
					texcoords[2][1] = -scale;
					texcoords[3][1] = -scale;
					break;
				}
			} else {
				vec3_t corners[4], tangents[2];
				matrix_t matrix;
				corners[0].set(-width, -width, 0.0f);
				corners[1].set(width, -width, 0.0f);
				corners[2].set(width, width, 0.0f);
				corners[3].set(-width, width, 0.0f);
				mass.axial.matrix.mult_vector(&tangents[0], curve_dir);
				((object_e *)target_entity)->mass.axial.matrix.mult_vector(&tangents[1], curve_target_dir);
				for (int i = 0; i <= resolution; i++) {
					float t = (float)i / resolution;
					smooth_curve(start, tangents[0], end, tangents[1], t, &pos, &dir);
					cartes_2_ypr(&dir, dir);
					matrix.unify();
					matrix.translate(pos);
					matrix.rotate(dir);
					matrix.mult_point(&points[i * 4], corners[0]);
					matrix.mult_point(&points[i * 4 + 1], corners[1]);
					matrix.mult_point(&points[i * 4 + 2], corners[2]);
					matrix.mult_point(&points[i * 4 + 3], corners[3]);
					switch (lock_type) {
					case 1:
						texcoords[i * 4][1] = t * scale;
						texcoords[i * 4 + 1][1] = t * scale;
						texcoords[i * 4 + 2][1] = t * scale;
						texcoords[i * 4 + 3][1] = t * scale;
						break;
					case 0:
						texcoords[(resolution - i) * 4][1] = -(t * scale);
						texcoords[(resolution - i) * 4 + 1][1] = -(t * scale);
						texcoords[(resolution - i) * 4 + 2][1] = -(t * scale);
						texcoords[(resolution - i) * 4 + 3][1] = -(t * scale);
						break;
					}
				}
			}
			rend_cache_render(0x8005, 1, 0, 0.0f, G_TRIANGLE_LIST, material, resolution * 4 + 4, resolution * 24, &points, 0, &texcoords, 0, 0, indices, &center, radius, 0);
		}
	}
}

int rope_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	points[0] = curve_target;
	commands[0].type = DTE_BOX;
	commands[0].offset = 0;
	commands[0].count = 1;
	commands[0].color = 0xff00af00;
	return 1;
}
