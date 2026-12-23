// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/sun_light_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include "p3/p3_image.h"
#include "p3/p3_system.h"
#include <malloc.h>

sun_light_e::sun_light_e()
{
	mass.light_envelope = 2;
}

const char *sun_light_e::get_classname()
{
	return "sun_light";
}

inline unsigned long rgb_pack(float r, float g, float b)
{
	int ir = round_int(r);
	int ig = round_int(g);
	int ib = round_int(b);
	return (((ib << 8) | ig) << 8) | ir;
}

// three channels in 0..255 to the dword of a vertex colour, clamped
inline unsigned long rgb_clamp(float r, float g, float b)
{
	unsigned int ir = round_int(r);
	unsigned int ig = round_int(g);
	unsigned int ib = round_int(b);
	ir = __min(ir, 255);
	ig = __min(ig, 255);
	ib = __min(ib, 255);
	return (((ib << 8) | ig) << 8) | ir;
}

void sun_light_e::luminate(unsigned long *out, const unsigned long *in, const vec3_t *, const vec3_t *normals, int count, const matrix_t &matrix, const vec3_t &, light_qual_t qual)
{
	vec3_t dir = -mass.direction;
	vec3_t light;
	mult_vector_matrix(&light, &dir, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	light.normalize();
	unsigned long *colors = 0;
	unsigned long *p;
	if (!in) {
		p = out;
	} else {
		colors = (unsigned long *)_alloca(count * sizeof(unsigned long));
		p = colors;
	}
	if (normals && qual != LQ_MESH_CENTER) {
		switch (qual) {
		case LQ_VERTEX_APPROX:
		case LQ_VERTEX_EXACT:
			for (int i = count; i != 0; i--) {
				float f = vec3_dot(light, *normals++);
				if (f > 0.0f)
					*p++ = rgb_pack(mass.color[0] * f, mass.color[1] * f, mass.color[2] * f) | 0xff000000;
				else
					*p++ = 0xff000000;
			}
			break;
		}
	} else {
		v_memset32(p, rgb_clamp(mass.color[0], mass.color[1], mass.color[2]) | 0xff000000, count);
	}
	if (in)
		rgb_stream_add(out, colors, in, count);
}

int sun_light_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	return 0;
}

void sun_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
}

void sun_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
}
