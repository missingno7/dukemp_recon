// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/explo_effect1_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"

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
