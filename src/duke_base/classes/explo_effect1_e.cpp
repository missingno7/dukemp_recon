// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/explo_effect1_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include <stdlib.h>

const char *classname_explo_effect1 = "explo_effect1";

void explo_effect1_e::draw(const vec3_t &a1)
{
	entity_t::draw(a1);
	sub_d0e80();
	if (field_b74 == true) {
		sub_d0620();
	}
}

// Flash: a square that faces the camera
void explo_effect1_e::sub_d0620()
{
	axial_t axial;
	unsigned long color;
	if (field_b50 <= field_b5c) {
		if (field_b54 < 0.0f)
			field_b54 = 0.0f;
		if (field_b54 > 1.0f)
			field_b54 = 1.0f;
		if (field_b60) {
			int c = (int)(field_b54 * 255.0f);
			color = (((((0xffffffff << 8) | c) << 8) | c) << 8) | c;
		} else
			color = ((int)(field_b54 * 255.0f) << 24) | 0xffffff;
	} else
		color = 0xffffffff;
	float s = field_b4c;
	colors[0] = color;
	colors[1] = color;
	colors[2] = color;
	colors[3] = color;
	colors[4] = color;
	colors[5] = color;
	vertices[0][0] = -s;
	vertices[0][1] = s;
	vertices[0][2] = 0.0f;
	vertices[1][0] = s;
	vertices[1][1] = s;
	vertices[1][2] = 0.0f;
	vertices[2][0] = -s;
	vertices[2][1] = -s;
	vertices[2][2] = 0.0f;
	vertices[3][0] = s;
	vertices[3][1] = s;
	vertices[3][2] = 0.0f;
	vertices[4][0] = s;
	vertices[4][1] = -s;
	vertices[4][2] = 0.0f;
	vertices[5][0] = -s;
	vertices[5][1] = -s;
	vertices[5][2] = 0.0f;
	c_item_t *item = field_b3c;
	if (item) {
		axial.unify();
		axial.translate(get_world_pos());
		vec3_t camera;
		rend_get_camera(&camera);
		vec3_t ypr;
		ypr = get_world_pos() - camera;
		cartes_2_ypr(&ypr, ypr);
		axial.rotate(ypr);
		rend_push_mult(&axial.matrix, &axial.inverse);
		vec3_t up(0.0f, 30.0f, 0.0f);
		vec3_t *v = vertices;
		unsigned long *c = colors;
		vec2_t *t = texcoords;
		rend_cache_render(0x45, 1, 2, field_b70, G_TRIANGLE_LIST, item, 6, 0, &v, &c, &t, 0, 0, 0, &up, 50.0f, 0);
		rend_pop();
	}
}

inline float frand_100() { return (rand() % 101) * 0.01f; }	// name ours

void explo_effect1_e::sub_d0470(vec3_t *a1, vec3_t *a2, float a3, float a4)
{
	float r = (rand() % 101) * 0.01f;
	float angle = r * 360.0f;
	a2->set(0.0f, 1.0f, 0.0f);
	a2->rotate(vec3_t(0.0f, 0.0f, angle));
	a3 += (rand() % (int)((a4 - a3) * 100.0f)) * 0.01f;
	*a1 = *a2 * a3;
}

void explo_effect1_e::sub_cfb80()
{
	int count = (int)(game_module->sub_e7f40() * sparks_count);
	float size = sparks_size;
	int life_range = (int)((sparks_max_life - sparks_min_life) * 100.0f);
	float min_life = sparks_min_life;
	float radius = sparks_radius;
	int speed_range = (int)((sparks_max_speed - sparks_min_speed) * 100.0f);
	int v2500 = sparks_field_2500;
	if (speed_range <= 0)
		speed_range = 1;
	if (life_range <= 0)
		life_range = 1;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t velocity = mass.position_velocity;
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < count; i++) {
		effect_particle_t *p = sub_d1430(0);
		if (!p)
			break;
		sub_d0270(&p->position, &p->velocity, radius);
		p->position += pos;
		p->velocity *= (rand() % speed_range) * 0.1f + sparks_min_speed;
		if (sparks_up == true)
			p->velocity[1] += 50.0f;
		p->velocity += velocity;
		float life = (rand() % life_range) * 0.1f + min_life;
		p->field_40 = 0.0f;
		p->field_44 = false;
		p->field_48 = 0;
		p->alpha = 1.0f;
		p->field_54 = 0.0f;
		p->field_58 = 0.0f;
		p->size = size;
		p->field_78 = v2500;
		p->life = life;
		p->fade = 1.0f / life;
	}
}
