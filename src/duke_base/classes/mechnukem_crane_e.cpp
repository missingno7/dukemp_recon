// Names: see the header.
#include "game/menu_command.h"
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

evalue_def_t mechnukem_crane_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(mechnukem_crane_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t mechnukem_crane_e::evd_follow = { &mechnukem_crane_e::evd_rotation, "follow", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(mechnukem_crane_e, follow), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t mechnukem_crane_e::evd_final_track = { &mechnukem_crane_e::evd_follow, "final_track", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(mechnukem_crane_e, final_track), -1, -1, 0, ME_DSTRING, 0 };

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

// The linker folded this copy with boss_mechnukem_head_e::edit_draw_3d (0x5b70).
void mechnukem_crane_e::edit_draw_3d(edit_draw_state_t, const vec3_t &pos, const vec3_t &)
{
	if (!model_inst)
		load_model();
	mass.r_position = pos;
	set_transforms_dirty();
	update_transforms();
	draw(get_world_pos());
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

void mechnukem_crane_e::c_handler()
{
	static const float rope_offset[4][3] = { { -20.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, { -300.0f, 0.0f, 0.0f }, { 300.0f, 0.0f, 0.0f } };
	bool finished = false;
	float track_distance;
	if (load) {
		int i;
		boss_mechnukem_head_e *actor = 0;
		if ((load->type & 2) && (load->type_user & 0x1000000))
			actor = (boss_mechnukem_head_e *)load;
		if (actor && (actor->state == 1 || actor->state == 0)) {
			float height = mass.r_position[1];
			mass.r_position.set(0.0f, 0.0f, -100.0f);
			((object_e *)load)->mass.axial.matrix.mult_point(&mass.r_position);
			mass.r_position[1] = height;
			set_transforms_dirty();
		}
		if (actor && (actor->state == 2 || actor->state == 5)) {
			finished = true;
			for (i = 0; i < 4; i++) {
				if (ropes[i])
					srv_kill(ropes[i]->server, ropes[i]);
				ropes[i] = 0;
			}
			if (track && (unsigned int)track->route_point_count > 0) {
				vec3_t delta;
				delta = track->route_point[0] - mass.r_position;
				float distance = delta.length();
				if (distance > 0.001f) {
					delta.normalize();
					float step = (float)get_tdelta() * 20.0f;
					delta *= __min(step, distance);
					set_delta(delta);
				}
			}
		} else {
			update_transforms();
			for (i = 0; i < 4; i++) {
				if (ropes[i]) {
					ropes[i]->mass.r_position.set(rope_offset[i][0], rope_offset[i][1], rope_offset[i][2]);
					mass.axial.matrix.mult_point(&ropes[i]->mass.r_position, ropes[i]->mass.r_position);
					ropes[i]->set_transforms_dirty();
				}
			}
		}
		if (track && start_final_trans.get_value()) {
			track->sub_b7c90(this, &track_point, &track_time, &track_step, 0x21, &track_distance, 0);
		}
		if (finished)
			srv_kill(server, this);
	}
}
