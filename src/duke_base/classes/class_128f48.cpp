// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_128f48.h"
#include "game/gen/game_module_t.h"
#include "game/gen/particles_e.h"

extern const char *classname_actor_proj_glopp;
static const char *drool_class = "particles";	// name ours

class_128f48::~class_128f48()
{
}

void class_128f48::init()
{
	class_12b838::init();
	field_f0c = snd_new("sounds/e04/monst/gloppoid_attack.ogg", 1, server);
	if (field_f0c)
		snd_distances(field_f0c, 500.0f, 1500.0f);
	field_f08 = snd_new("sounds/e04/monst/gloppoid_ambient.ogg", 5, server);
	pain_sound.set("sounds/e04/monst/gloppoid_pain.ogg", server);
	pain_sound.field_10 = 1;
	pain_sound.field_8 = 1.0f;
	death_sound.set("sounds/e04/monst/gloppoid_death.ogg", server);
	death_sound.field_10 = 2;
	notice_sound.set("sounds/e04/monst/gloppoid_notice.ogg", server);
	notice_sound.field_10 = 10000;
	notice_sound.field_8 = 1.0f;
	field_f03 = false;
	field_f01 = false;
	field_f00 = false;
	field_f02 = false;
	field_b01 = true;
	field_bcc = 2.0f;
	field_bbc = 0.5f;
	field_ef0 = 300.0f;
	field_ef4 = 0.0f;
	field_f04 = true;
	field_ef8 = 0.0f;
	field_efc = 0.0f;
	if (get_classname() == classname_monst_gloppoid1)
		skmod_set_part_visible_by_name(field_ae4, "gloppoid_extras", false);

	field_f10 = (particles_e *)game_module->sub_e9120(server, drool_class, 0);
	field_f10->rate_min = 3.0f;
	field_f10->rate_max = 4.0f;
	field_f10->spawn_min = 1;
	field_f10->spawn_max = 1;
	field_f10->life_span_max = 1.5f;
	field_f10->life_span_min = 1.2f;
	field_f10->scale_min = 15;
	field_f10->scale_max = 25;
	field_f10->radius = 5.0f;
	field_f10->max_particles = 30;
	field_f10->acceleration_min.set(0.0f, -10.0f, 0.0f);
	field_f10->acceleration_max.set(0.0f, -20.0f, 0.0f);
	field_f10->set_value("alpha_delta_graph", "0,-100");
	field_f10->set_value("scale_delta_graph", "0,100");
	field_f10->velocity_min = 0.0f;
	field_f10->velocity_max = 0.0f;
	field_f10->velocity_dir.set(0.0f, -10.0f, 0.0f);
	field_f10->set_value("bitmap", "shaders/particles/glopptest.shd");
	field_f10->mass.r_position.set(0.0f, 0.0f, 0.0f);
	field_f10->collide = false;
	field_f10->alpha_type = 1;
	strcpy(field_f10->name, "gloppoid drool");
	field_f10->init();
	field_f10->rate_max = 0.0f;
	field_f10->rate_min = 0.0f;

	// load the resources of the projectile
	entity_t *proj = srv_spawn_entity(server, classname_actor_proj_glopp, 0);
	if (proj) {
		proj->init();
		srv_kill(server, proj);
	}
}

void class_128f48::destroy()
{
	if (field_f0c) {
		snd_delete(field_f0c);
		field_f0c = 0;
	}
	if (field_f08) {
		snd_delete(field_f08);
		field_f08 = 0;
	}
	if (field_f10) {
		srv_kill(server, field_f10);
		field_f10 = 0;
	}
	class_12b838::destroy();
}

void class_128f48::vf_107(int a1, int a2, unsigned char a3)
{
	class_12b838::vf_107(a1, a2, a3);
	if (!(field_b7c & 0x200) && field_f08) {
		if (!snd_playing(field_f08)) {
			snd_play(field_f08);
		}
	}
}

void class_128f48::vf_170()
{
	if (field_f03 && field_c68 != 8) {
		field_c60 = 8;
	} else {
		class_12b838::vf_170();
	}
}

void class_128f48::vf_166()
{
	if (!field_f01) {
		class_12b838::vf_166();
	}
}

void class_128f48::vf_192(int a1, int a2, int a3, int a4)
{
	field_ef4 = 0.0f;
	field_f04 = false;
	sub_206b0();
	mass.c_rotation[2] = 0.0f;
	mass.c_rotation[0] = 0.0f;
	class_12b838::vf_192(a1, a2, a3, a4);
	if (field_f08) {
		if (snd_playing(field_f08)) {
			snd_stop(field_f08);
		}
	}
	if (field_f0c) {
		if (snd_playing(field_f0c)) {
			snd_stop(field_f0c);
		}
	}
}

void class_128f48::vf_199(int a1)
{
	class_12b838::vf_199(a1);
	if (field_f04) {
		field_c14 += field_c14;
	}
}

void class_128f48::draw(const vec3_t &a1)
{
	class_12b838::draw(a1);
}

void class_128f48::sub_206b0()
{
	skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid_spines.shd", "spines");
	skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid_extras.shd", "gloppoid_extras");
	skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid_wing.shd", "wings");
	if (get_classname() == classname_monst_gloppoid1) {
		skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid1.shd", "gloppoid");
		skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid1.shd", "armor");
	} else {
		if (get_classname() == classname_monst_gloppoid2) {
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid2.shd", "gloppoid");
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid2.shd", "armor");
		} else {
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid3.shd", "gloppoid");
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid3.shd", "armor");
		}
	}
}
