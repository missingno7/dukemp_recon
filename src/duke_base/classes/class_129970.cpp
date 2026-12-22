// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_129970.h"
#include "game/gen/game_module_t.h"
#include "game/gen/particles_e.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/free_light_e.h"

extern const char *classname_monst_hovermech1;
extern const char *classname_monst_hovermech3;
static const char *trail_class = "particles";	// name ours

class_129970::~class_129970()
{
}

void class_129970::init()
{
	class_12b838::init();
	field_f00 = 0.0f;
	flags.explodes = true;
	field_f4f = false;
	field_f50 = false;
	field_f51 = false;
	if (model_inst) {
		if (get_classname() != classname_monst_hovermech3) {
			skmod_set_part_visible_by_name(model_inst, "hovermech_gun", false);
			skmod_set_part_visible_by_name(model_inst, "hovermech_anchor", false);
			skmod_set_part_visible_by_name(model_inst, "hovermech_barrel", false);
			skmod_set_part_visible_by_name(model_inst, "hovermech_slide", false);
			if (get_classname() == classname_monst_hovermech1)
				mass.stop_matcher.deny_superset(2, 0x100, false);
		} else
			set_height_scale(0.7f);
	}

	field_f0c = (free_light_e *)game_module->sub_e9120(server, "free_light", 0);
	if (field_f0c) {
		field_f0c->mass.light_envelope = 0;
		field_f0c->mass.distance = 80.0f;
		field_f0c->mass.cast_shadow = false;
		field_f0c->mass.luminance = 255.0f;
		field_f0c->mass.enlight_object = true;
		field_f0c->mass.color.set(255.0f, 255.0f, 255.0f);
		field_f0c->init();
		field_f0c->activate.send(sid, uid, 0);
		field_f0c->start_on = false;
	}

	field_f48 = (lens_flare_e *)game_module->sub_e9120(server, classname_lens_flare, 0);
	if (field_f48) {
		field_f48->storeable_state = false;
		field_f48->set_value_size("shader", 3);
		field_f48->set_value("shader", 0, "shaders/effects/lensflare_01.shd");
		field_f48->set_value("shader", 1, "shaders/effects/lensflare_02.shd");
		field_f48->set_value("shader", 2, "shaders/effects/lensflare_03.shd");
		field_f48->set_value("blockedshader", "shaders/effects/lensflare_01_blocked.shd");
		field_f48->directional = false;
		field_f48->init();
		field_f48->active.value = 0;
		field_f4e = true;
		field_f48->radius = mass.dimensions[1] * 2.0f;
		if (game_module->sub_e8030() == 2) {
			field_f48->mass.stop_matcher.deny_ptr(this);
			field_f48->mass.coll_matcher.deny_ptr(this);
		} else if (game_module->sub_e8030() == 0)
			field_f4e = false;
	}

	sounds.voice[MSND_DEATH].set("sounds/e01/monst/hover_mech_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	field_ef4 = snd_new("sounds/e01/monst/hover_mech_cameraclick.ogg", 1, server);
	if (field_ef4)
		snd_distances(field_ef4, 500.0f, 1500.0f);
	field_ef8 = snd_new("sounds/e01/monst/hover_mech_idleloop.ogg", 5, server);
	if (field_ef8)
		snd_distances(field_ef8, 500.0f, 1500.0f);
	field_efc = snd_new("sounds/e01/monst/hover_mech_attack.ogg", 1, server);
	if (field_efc)
		snd_distances(field_efc, 500.0f, 1500.0f);
	hyper_mode->spark_radius = 2.0f;

	float effects = game_module->sub_e7f40();
	field_f40 = (particles_e *)game_module->sub_e9120(server, trail_class, 0);
	field_f40->rate_min = effects * 5.0f;
	field_f40->rate_max = effects * 10.0f;
	field_f40->spawn_min = (int)effects;
	field_f40->spawn_max = (int)(effects * 3.0f);
	field_f40->life_span_max = 1.5f;
	field_f40->life_span_min = 1.2f;
	field_f40->scale_min = 15;
	field_f40->scale_max = 25;
	field_f40->radius = 2.0f;
	field_f40->max_particles = (int)(effects * 30.0f);
	field_f40->set_value("alpha_delta_graph", "0,-100");
	field_f40->set_value("scale_delta_graph", "100,0");
	field_f40->velocity_min = 0.0f;
	field_f40->velocity_max = 0.0f;
	field_f40->set_value("bitmap", "shaders/particles/energy_orange.shd");
	field_f40->mass.r_position.set(0.0f, 0.0f, 0.0f);
	field_f40->collide = false;
	field_f40->alpha_type = 1;
	strcpy(field_f40->name, "hovermech trail");
	field_f40->init();
	field_f40->rate_max = 0.0f;
	field_f40->rate_min = 0.0f;

	field_f44 = skmod_get_part_index(model_inst, "hovermech_eye");
	field_f4c = 0;
	sub_226d0(1);
	field_f08 = 0.0f;
	field_f04 = 1.0f;
}

void class_129970::destroy()
{
	if (field_ef4) {
		snd_delete(field_ef4);
		field_ef4 = 0;
	}
	if (field_ef8) {
		snd_delete(field_ef8);
		field_ef8 = 0;
	}
	if (field_efc) {
		snd_delete(field_efc);
		field_efc = 0;
	}
	if (field_f0c) {
		srv_kill(server, field_f0c);
		field_f0c = 0;
	}
	if (field_f48) {
		srv_kill(server, field_f48);
		field_f48 = 0;
	}
	if (field_f40) {
		srv_kill(server, field_f40);
		field_f40 = 0;
	}
	class_12b838::destroy();
}

void class_129970::vf_154()
{
	class_12b838::vf_154();
}

void class_129970::vf_152()
{
	class_12b838::vf_152();
}

void class_129970::vf_192(bool a1, bool a2, int a3, int a4)
{
	class_12b838::vf_192(a1, a2, a3, a4);
	if (draw_enabled) {
		if (field_f48) {
			srv_kill(server, field_f48);
			field_f48 = 0;
		}
		if (a4 != 10 || a3 != -1) {
			flags.gibbed = true;
			draw_enabled = false;
			gravity_disabled = false;
			sub_226d0(0);
			field_b80 = 1;
		}
		if (field_ef4) {
			if (snd_playing(field_ef4)) {
				snd_stop(field_ef4);
			}
		}
		if (field_ef8) {
			if (snd_playing(field_ef8)) {
				snd_stop(field_ef8);
			}
		}
	}
}
