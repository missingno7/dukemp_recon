// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/waves_light_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include "p3/p3_image.h"
#include "p3/p3_render.h"
#include <malloc.h>
#include <math.h>
#include <stddef.h>

static const bool def_start_on = true;
static const bool def_wave_out = true;
static const float def_wave_size_x = 64.0f;
static const float def_wave_size_y = 64.0f;
static const float def_speed = 0.3f;
static const float def_min = 0.6f;
static const float def_max = 1.0f;

evalue_def_t waves_light_e::evd_speed = { &light_e::evd_separate_map, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_start_on = { &waves_light_e::evd_speed, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(waves_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t waves_light_e::evd_wave_size_x = { &waves_light_e::evd_start_on, "wave_size_x", 0, &def_wave_size_x, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, wave_size_x), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_wave_size_y = { &waves_light_e::evd_wave_size_x, "wave_size_y", 0, &def_wave_size_y, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, wave_size_y), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_wave_out = { &waves_light_e::evd_wave_size_y, "wave_out", 0, &def_wave_out, ET_BOOL, 0x0, 1, -1, offsetof(waves_light_e, wave_out), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t waves_light_e::evd_min = { &waves_light_e::evd_wave_out, "min", 0, &def_min, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_max = { &waves_light_e::evd_min, "max", 0, &def_max, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, max), -1, -1, 0, ME_REAL, 0 };

void waves_light_e::system()
{
	entity_t::system();
}

waves_light_e::waves_light_e()
{
	speed = def_speed;
	mass.separate_map = 1;
	wave_size_x = def_wave_size_x;
	wave_size_y = def_wave_size_x;
	wave_out = true;
	min = def_min;
	max = def_max;
	start_on = true;
	regp(&activate, "activate");
	activate.assign(PA_input);
	field_a80 = 0.0f;
}

waves_light_e::~waves_light_e()
{
}

static inline float clamp_level(float level)
{
	if (level < 0.0f)
		level = 0.0f;
	else if (level > 1.0f)
		level = 1.0f;
	return level;
}

void waves_light_e::init()
{
	light_e::init();
	activate.receive(sid, uid, start_on);
	min = clamp_level(min);
	max = clamp_level(max);
	if (max < min)
		max = min;
}

// The bitmap gets a pattern of rings around the foot of the light on the surface.
void waves_light_e::update(r_proto_t *const proto, hbmp_t *bitmap, hbmp_t *lightmap, const matrix_t &matrix)
{
	if (activate.value) {
		vec3_t pos = get_world_pos();
		mult_point_matrixf(&pos, &pos, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		const vec3_t *points = proto->packet[0]->driver->control_points(proto->packet[0]);
		const vec4_t *equation = proto->packet[0]->driver->equation(proto->packet[0]);
		vec3_t offset;
		offset.subm(pos, points[0]);
		float s, t, height;
		solve_formulas(points[1], points[2], *(const vec3_t *)equation, offset, &s, &t, &height);

		unsigned int width = lightmap->x_size;
		unsigned int rows = lightmap->y_size;
		unsigned char *p = (unsigned char *)_alloca(width * rows);
		unsigned char *levels = p;

		float du = points[1].length() / wave_size_x;
		float dv = points[2].length() / wave_size_y;
		float u = -(du * s);
		float u_start = u;
		float v = -(dv * t);
		float amplitude = (max - min) * 0.5f;
		for (unsigned int y = 0; y < rows; y++) {
			for (unsigned int x = 0; x < width; x++) {
				*p++ = (int)((sin((sqrt_rgh(u * u + v * v) + field_a80) * 6.2831855f) * amplitude + min) * mass.scale) >> 8;
				u += du;
			}
			u = u_start;
			v += dv;
		}
		map_add_map_scaled_patch((unsigned char *)bitmap->surface, (const unsigned char *)lightmap->surface, levels, bitmap->x_size, bitmap->y_size, width, rows, lightmap->x_orig, lightmap->y_orig);
		bitmap->set_change(lightmap->x_orig, lightmap->y_orig, lightmap->x_orig + lightmap->x_size, lightmap->y_orig + lightmap->y_size);
	}
}

evalue_def_t *waves_light_e::get_evalue_root()
{
	return &evd_max;
}

const char *waves_light_e::get_classname()
{
	return "waves_light";
}

void waves_light_e::handler()
{
	float delta = server->loc_tdelta;
	light_e::handler();
	if (activate.value) {
		change++;
		if (wave_out)
			field_a80 -= delta * speed;
		else
			field_a80 += delta * speed;
	}
}

void waves_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
	vfs_write(file, &field_a80, 4);
}

void waves_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
	vfs_read(file, &field_a80, 4);
}
