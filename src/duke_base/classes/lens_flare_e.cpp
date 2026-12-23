// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

const char *classname_lens_flare = "lens_flare";

static float def_fov = 30.0f;
static float def_radius = 1.0f;
static bool def_start_active = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static bool def_infinite = false;
static bool def_directional = false;

evalue_def_t lens_flare_e::evd_shader = { &object_e::evd_useable, "shader", 0, "", ET_FILE, 0x2, 64, 4, offsetof(lens_flare_e, shader), -1, offsetof(lens_flare_e, shader_count), 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t lens_flare_e::evd_blockedshader = { &lens_flare_e::evd_shader, "blockedshader", 0, "", ET_FILE, 0x0, 64, -1, offsetof(lens_flare_e, blockedshader), -1, -1, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t lens_flare_e::evd_rotation = { &lens_flare_e::evd_blockedshader, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(lens_flare_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t lens_flare_e::evd_infinite = { &lens_flare_e::evd_rotation, "infinite", 0, &def_infinite, ET_BOOL, 0x0, 1, -1, offsetof(lens_flare_e, infinite), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t lens_flare_e::evd_directional = { &lens_flare_e::evd_infinite, "directional", 0, &def_directional, ET_BOOL, 0x0, 1, -1, offsetof(lens_flare_e, directional), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t lens_flare_e::evd_fov = { &lens_flare_e::evd_directional, "fov", 0, &def_fov, ET_REAL, 0x0, 4, -1, offsetof(lens_flare_e, fov), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lens_flare_e::evd_radius = { &lens_flare_e::evd_fov, "radius", 0, &def_radius, ET_REAL, 0x0, 4, -1, offsetof(lens_flare_e, radius), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lens_flare_e::evd_start_active = { &lens_flare_e::evd_radius, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(lens_flare_e, start_active), -1, -1, 0, ME_BOOL, 0 };

lens_flare_e::lens_flare_e()
{
	shader = 0;
	blockedshader[0] = 0;
	shader_count = 0;
	items = 0;
	sprites = 0;
	blocked_item = 0;
	blocked_sprite = 0;
	infinite = def_infinite;
	directional = def_directional;
	start_active = def_start_active;
	fov = def_fov;
	radius = def_radius;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	type |= 0x200000;
}

void lens_flare_e::init()
{
	object_e::init();
	active.value = start_active;
	visible = 0;
	items = (c_item_t **)mem_sys_alloc(shader_count * sizeof(c_item_t *));
	memset(items, 0, shader_count * sizeof(c_item_t *));
	sprites = (sprite_t **)mem_sys_alloc(shader_count * sizeof(sprite_t *));
	memset(sprites, 0, shader_count * sizeof(sprite_t *));
	for (unsigned int i = 0; i < shader_count; i++) {
		items[i] = mm_precache(shader + i * 64);
		sprites[i] = (sprite_t *)mem_sys_alloc(sizeof(sprite_t));
		sprites[i]->uv0.set(0.0f, 0.0f);
		sprites[i]->uv1.set(1.0f, 1.0f);
		sprites[i]->size = 1.0f;
	}
	blocked_item = mm_precache(blockedshader);
	blocked_sprite = (sprite_t *)mem_sys_alloc(sizeof(sprite_t));
	blocked_sprite->uv0.set(0.0f, 0.0f);
	blocked_sprite->uv1.set(1.0f, 1.0f);
	blocked_sprite->size = 1.0f;
	mass.radius = 1.0f;
	distance = 400.0f;
	mirrored = true;
	cos_fov = t_cos_d(fov * 0.5f);
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
}

lens_flare_e::~lens_flare_e()
{
	mem_sys_free(shader);
}

void lens_flare_e::destroy()
{
	for (unsigned int i = 0; i < shader_count; i++) {
		if (!items)
			break;
		if (items[i])
			ci_dec_refs(items[i]);
		items[i] = 0;
		if (sprites[i])
			mem_sys_free(sprites[i]);
		sprites[i] = 0;
	}
	mem_sys_free(items);
	mem_sys_free(sprites);
	if (blocked_item) {
		ci_dec_refs(blocked_item);
		blocked_item = 0;
	}
	mem_sys_free(blocked_sprite);
	blocked_sprite = 0;
	entity_t::destroy();
}

void lens_flare_e::c_handler()
{
	entity_t::c_handler();
}

// The parentheses around the products count for the order of the instructions (hidden conversions); both helpers are inferred, names ours.
static inline float vec2_dot(const vec2_t &a, const vec2_t &b)
{
	return ((a.dp()[0] * b.dp()[0]) + (a.dp()[1] * b.dp()[1]));
}

static inline void vec2_scale(vec2_t &v, float f)
{
	v.dp()[0] *= f;
	v.dp()[1] *= f;
}

void lens_flare_e::update_line()
{
	vec3_t camera, look, dir;
	rend_get_camera(&camera);

	rend_camera_inverse()->mult_point(&look, vec3_t(0.0f, 0.0f, 1.0f));
	V3_SUB(look.dp(), look.dp(), camera.dp());

	dir = get_world_pos() - camera;
	float length = dir.length();
	vec2_t flat_dir, flat_look;
	flat_dir.set(dir[0], dir[2]);
	flat_look.set(look[0], look[2]);
	dir.normalize_fast();
	look.normalize_fast();
	dir.normalize_fast();
	look.normalize_fast();
	dir.normalize_fast();
	look.normalize_fast();
	view_dot = (float)fabs(vec3_dot(dir, look));
	float s = recip_rgh(sqrt_rgh(flat_dir[0] * flat_dir[0] + flat_dir[1] * flat_dir[1]));
	vec2_scale(flat_dir, s);
	s = recip_rgh(sqrt_rgh(flat_look[0] * flat_look[0] + flat_look[1] * flat_look[1]));
	vec2_scale(flat_look, s);
	flat_dot = (float)fabs(vec2_dot(flat_dir, flat_look));
	dir = look * (length * view_dot);
	dir += camera;
	dir = get_world_pos() - dir;
	dir *= 2.0f;
	dir = get_world_pos() - dir;
	start = get_world_pos();
	end = dir;
	rend_camera_matrix()->mult_point(&near_start, start);
	rend_camera_matrix()->mult_point(&near_end, end);
	mirrored = near_start[0] <= near_end[0] ? true : false;
	near_start *= (float)fabs(distance / near_start[2]);
	near_end *= (float)fabs(distance / near_end[2]);
	rend_camera_inverse()->mult_point(&near_start);
	rend_camera_inverse()->mult_point(&near_end);
}

void lens_flare_e::draw(const vec3_t &p)
{
	entity_t::draw(p);
	update_transforms();
	if (active.value) {
		visible = check_visible();
		if (visible > 0 && visible <= 2) {
			update_line();
			float fov_x, fov_y, scale;
			rend_projection_get(&fov_x, &fov_y, &scale);
			scale = recip_rgh(1.0001f - t_cos_d(scale * 0.5f));
			float level = __min(1.0f, __max(0.0f, 1.0f - (1.0f - view_dot) * scale));
			float turn = __min(1.0f, __max(0.0f, 1.0f - (1.0f - flat_dot) * scale));
			int c = (int)(level * 255.0f);
			unsigned int color = (((((0xffffff00 | c) << 8) | c) << 8) | c);
			float angle_end = turn * 90.0f;
			float angle_start = angle_end;
			if (mirrored)
				angle_start = -angle_start;
			else
				angle_end = -angle_end;
			vec3_t pos;
			if (visible == 1) {
				for (unsigned int i = 0; i < shader_count; i++) {
					float t = div_rgh((float)i, (float)(shader_count - 1));
					pos.lerp(near_start, near_end, t);
					sprites[i]->pos = pos;
					sprites[i]->color = color;
					sprites[i]->rotation = (float)(shader_count - i - 1) * angle_start + (float)i * angle_end;
					rend_sprite(items[i], pos, radius, 1, sprites[i], 1.0f, 1.0f, false, -1.0f);
				}
			} else {
				blocked_sprite->pos = near_start;
				blocked_sprite->color = color;
				blocked_sprite->rotation = angle_start;
				rend_sprite(blocked_item, pos, radius, 1, blocked_sprite, 1.0f, 1.0f, false, -1.0f);
			}
		}
	}
	if (game_module->sub_e6eb0()) {
		rend_set_projection_type(PM_FRUSTUM);
		vec3_t dir;
		ypr_2_cartes(&dir, mass.c_rotation);
		vec3_t to = get_world_pos() + dir * 100.0f;
		rend_line_plain(0xff, get_world_pos(), to);
		if (visible == 1 && active.value)
			rend_line_plain(0xffffff, start, end);
	}
}

int lens_flare_e::edit_draw(edit_draw_command_t *commands, vec3_t *v, edit_draw_state_t, const vec3_t &)
{
	v[0] = mass.c_rotation;
	ypr_2_cartes(&v[0], v[0]);
	v[0] *= 50.0f;
	v[0] += mass.r_position;
	v[1] = mass.r_position;
	commands->type = DTE_LINE;
	commands->offset = 0;
	commands->count = 2;
	commands->color = 0xff0000ff;
	return 1;
}



