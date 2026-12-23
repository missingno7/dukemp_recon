// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/player_start_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"

const char *classname_player_start = "player_start";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t player_start_e::evd_rotation = { &object_e::evd_useable, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

player_start_e::player_start_e()
{
	type |= 0x200400;
	type_user |= 2;
	utilized.assign(PA_output);
	utilized.set_type(PT_logical);
	regp(&utilized, "utilized");
	ready.assign(PA_output);
	ready.set_type(PT_logical);
	regp(&ready, "ready");
	player_start_e::vf_94();
}

player_start_e::~player_start_e()
{
}

void player_start_e::vf_95()
{
	ready.send(sid, uid, 1);
}

void player_start_e::draw(const vec3_t &view)
{
	entity_t::draw(view);
	update_transforms();
	if (game_module->sub_e6eb0() && rend_sphere_visible(get_world_pos(), mass.bsphere.radius)) {
		matrix_t matrix;
		vec3_t pos;
		bbox_t box;
		rend_set_projection_type((projection_mode_t)1);
		box.set(mass.bbox.min[0], mass.bbox.min[1], mass.bbox.min[2], mass.bbox.max[0], mass.bbox.max[1], mass.bbox.max[2]);
		mass.axial.matrix.mult_point(&pos, vec3_t(0.0f, 0.0f, 0.0f));
		matrix.unify();
		matrix.translate(pos);
		box.expand();
		box.transform(&matrix);
		rend_line_plain(0x8000, box.transformed[0], box.transformed[1]);
		rend_line_plain(0x8000, box.transformed[0], box.transformed[2]);
		rend_line_plain(0x8000, box.transformed[2], box.transformed[3]);
		rend_line_plain(0x8000, box.transformed[3], box.transformed[1]);
		rend_line_plain(0x8000, box.transformed[4], box.transformed[5]);
		rend_line_plain(0x8000, box.transformed[4], box.transformed[6]);
		rend_line_plain(0x8000, box.transformed[6], box.transformed[7]);
		rend_line_plain(0x8000, box.transformed[7], box.transformed[5]);
		rend_line_plain(0x8000, box.transformed[0], box.transformed[4]);
		rend_line_plain(0x8000, box.transformed[1], box.transformed[5]);
		rend_line_plain(0x8000, box.transformed[2], box.transformed[6]);
		rend_line_plain(0x8000, box.transformed[3], box.transformed[7]);
	}
}
