// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/boss_mechnukem_head_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"

const char *classname_boss_mechnukem_head = "boss_mechnukem_head";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_mechnukem_head_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

boss_mechnukem_head_e::~boss_mechnukem_head_e()
{
}

void boss_mechnukem_head_e::s_handler()
{
}

inline void release(electric_finger_t *&p)
{
	if (p) {
		p->release();
		delete p;
	}
	p = 0;
}

void boss_mechnukem_head_e::destroy()
{
	int i;
	actor_model_e::destroy();
	sub_64f0(-1, 0, false);
	for (vptrlist_t::node_t *pos = field_1064.get_first(); pos; pos = field_1064.get_next(pos))
		mem_sys_free(field_1064.get_ptr(pos));
	field_1064.remove_all();
	for (i = 0; i < 4; i++) {
		if (field_1078[i])
			snd_delete(field_1078[i]);
		field_1078[i] = 0;
	}
	release(field_f34);
	if (field_1100)
		skmod_unload_animation(field_1100);
	if (field_1104)
		skmod_unload_animation(field_1104);
	if (field_110c && field_10fc)
		skmod_remove_anim(field_10fc, field_110c);
	if (field_10fc)
		skmod_free(field_10fc);
	if (field_1110)
		snd_delete(field_1110);
	field_1110 = 0;
	for (i = 0; i < 2; i++)
		snd_delete(field_1114[i]);
	mem_sys_free(field_1114);
	field_1114 = 0;
	sub_6460();
	if (field_1088)
		snd_delete(field_1088);
	field_1088 = 0;
	for (i = 0; i < 6; i++) {
		if (field_1118 && field_1118[i])
			skmod_unload_animation(field_1118[i]);
	}
	mem_sys_free(field_1118);
	field_1118 = 0;
	if (field_f30) {
		if (field_10f9) {
			field_f30->detach_actor(this);
			if (field_1128)
				field_1128->add_child(this);
		}
		field_f30->refs--;
	}
	field_f30 = 0;
}

static const float hover_height = 200.0f;	// 0x126a9c, name ours

// Damage. The head stops at two marks of its health, where the next phase of the fight begins.
void boss_mechnukem_head_e::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	int stage = 0;
	if (field_f4c == 2 || field_f4c == 4 || field_f4c == 5 || field_f4c == 7 || field_f4c == 8 || field_10c0 == 2)
		return;
	a2 = health - a2;
	health = a2;
	if (field_1060 < 0.5f)
		field_1060 = 0.5f;
	if (a2 <= 0.0f) {
		sub_2cd0(7);
		field_d8c.send(sid, uid, 1);
		if (game_module->sub_e7060(server))
			game_module->sub_e7060(server)->field_ec0 = true;
		stage = 2;
	} else if (field_f4c == 3 && a2 <= field_113c) {
		health = field_113c;
		field_10cc = sub_4bf0();
		field_10c0 = 2;
	} else if (field_f4c == 1 && a2 <= field_1138) {
		health = field_1138;
		field_10cc = sub_4bf0();
		field_10c8 = 2.0f;
		stage = 2;
		if (field_f34)
			field_f34->active = false;
	} else if (field_10c0 == 1 && field_10c4 - a2 >= field_1134)
		stage = 1;
	if (field_10c0 == 1 && stage > 0) {
		field_10c0 = 0;
		if (stage == 1) {
			field_1060 = 3.0f;
			field_10cc.set(0.0f, hover_height, 0.0f);
			field_f30->mass.axial.matrix.mult_vector(&field_10cc);
			field_10cc += sub_4bf0();
			field_10cc[1] = V_MAX(field_10cc[1], get_world_pos()[1]);
			if (field_f34)
				field_f34->active = false;
		}
	}
}

void boss_mechnukem_head_e::sub_4a80(mover_elect_e *platform)
{
	field_f58 = platform;
}
