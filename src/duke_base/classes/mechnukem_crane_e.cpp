// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/mechnukem_crane_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/rope_e.h"
#include "game/gen/boss_mechnukem_head_e.h"
#include "game/gen/utility_track_e.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include <math.h>
#include <stddef.h>

const char *classname_mechnukem_crane = "mechnukem_crane";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t mechnukem_crane_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t mechnukem_crane_e::evd_follow = { &mechnukem_crane_e::evd_rotation, "follow", 0, "", ET_STRING, 0x0, 4, -1, offsetof(mechnukem_crane_e, follow), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t mechnukem_crane_e::evd_final_track = { &mechnukem_crane_e::evd_follow, "final_track", 0, "", ET_STRING, 0x0, 4, -1, offsetof(mechnukem_crane_e, final_track), -1, -1, 0, ME_DSTRING, 0 };

mechnukem_crane_e::mechnukem_crane_e()
{
	mass.physics = false;
	ropes[1] = 0;
	ropes[0] = 0;
	load = 0;
	vf_98(vec3_t(380.0f, 40.0f, 70.0f));
	start_final_trans.assign(PA_input);
	start_final_trans.set_type(PT_logical);
	regp(&start_final_trans, "start_final_trans");
	track_point = 0;
	track_time = 0.0f;
	track_step = 1;
}

mechnukem_crane_e::~mechnukem_crane_e()
{
}

void mechnukem_crane_e::init()
{
	actor_model_e::init();
	load_model();
	draw_enabled = false;
	spawn_search("s=%d?t=%d?n=%s", sid, 1, follow.get_text());
	load = spawn_search_get();
	spawn_search_stop();
	ropes[0] = (rope_e *)game_module->sub_e9120(server, classname_rope, 0);
	if (ropes[0]) {
		ropes[0]->set_value("target", follow.get_text());
		ropes[0]->set_value("target_offset", "<-20 0 -100>");
		ropes[0]->set_value("shader", "models/e08/monst/mechnukem_rope.shd");
		ropes[0]->mass.r_position.set(0.0f, 0.0f, 0.0f);
		ropes[0]->init();
	}
	ropes[1] = (rope_e *)game_module->sub_e9120(server, classname_rope, 0);
	if (ropes[1]) {
		ropes[1]->set_value("target", follow.get_text());
		ropes[1]->set_value("target_offset", "<20 0 -100>");
		ropes[1]->set_value("shader", "models/e08/monst/mechnukem_rope.shd");
		ropes[1]->mass.r_position.set(0.0f, 0.0f, 0.0f);
		ropes[1]->init();
	}
	ropes[2] = (rope_e *)game_module->sub_e9120(server, classname_rope, 0);
	if (ropes[2]) {
		ropes[2]->set_value("target", follow.get_text());
		ropes[2]->set_value("target_offset", "<-50 0 -100>");
		ropes[2]->set_value("shader", "models/e08/monst/mechnukem_rope.shd");
		ropes[2]->set_value("resolution", "32");
		ropes[2]->set_value("curve", "<0 -200 0>");
		ropes[2]->set_value("curve_target", "<200 100 0>");
		ropes[2]->mass.r_position.set(0.0f, 0.0f, 0.0f);
		ropes[2]->init();
	}
	ropes[3] = (rope_e *)game_module->sub_e9120(server, classname_rope, 0);
	if (ropes[3]) {
		ropes[3]->set_value("target", follow.get_text());
		ropes[3]->set_value("target_offset", "<50 0 -100>");
		ropes[3]->set_value("shader", "models/e08/monst/mechnukem_rope.shd");
		ropes[3]->set_value("resolution", "32");
		ropes[3]->set_value("curve", "<0 -200 0>");
		ropes[3]->set_value("curve_target", "<-200 60 0>");
		ropes[3]->mass.r_position.set(0.0f, 0.0f, 0.0f);
		ropes[3]->init();
	}
	spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 128, final_track.get_text());
	track = (utility_track_e *)spawn_search_get();
	spawn_search_stop();
}

void mechnukem_crane_e::load_model()
{
	set_model_skin("models/e08/monst/mechnukem_crane.grn", "models/e08/monst/mechnukem_crane.shd");
}
