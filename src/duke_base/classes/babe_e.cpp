// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/loop_forever.h"
#include "game/gen/babe_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "p3/if_rend.h"
#include "game/game_types.h"
#include <float.h>
#include <stdio.h>
#include <stddef.h>

const char *classname_babe = "babe";


static const int NUM_BABE_SOUNDS = 9;

static const char *babe_sounds[NUM_BABE_SOUNDS] = {
	"sounds/e01/voice/ba_help1.ogg", "sounds/e01/voice/ba_help2.ogg", "sounds/e01/voice/ba_help3.ogg",
	"sounds/e01/voice/ba_help4.ogg", "sounds/e01/voice/ba_help5.ogg", "sounds/e01/voice/ba_rescue1.ogg",
	"sounds/e01/voice/ba_rescue2.ogg", "sounds/e01/voice/ba_rescue3.ogg", "sounds/e01/voice/ba_rescue4.ogg"
};

static const char *enum_model[] = { "short hair w/dress", (const char *)0, "long hair w/skirt", (const char *)1, "short hair w/pants", (const char *)2, "no hair w/pants", (const char *)3, 0 };
static const char *enum_skin[] = { "blonde hair", (const char *)0, "dark hair", (const char *)1, "black hair", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_model = 0;
static int def_skin = 0;

evalue_def_t babe_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t babe_e::evd_model = { &babe_e::evd_rotation, "model", 0, &def_model, ET_ENUM, 0x0, sizeof(int), -1, offsetof(babe_e, model), -1, -1, 0, ME_INT, (void *)enum_model };
evalue_def_t babe_e::evd_skin = { &babe_e::evd_model, "skin", 0, &def_skin, ET_ENUM, 0x0, sizeof(int), -1, offsetof(babe_e, skin), -1, -1, 0, ME_INT, (void *)enum_skin };

babe_e::babe_e()
{
	model = def_model;
	skin = def_skin;
	field_e14 = 0;
	field_e18 = 0;
	field_e1c = 0;
	field_e20 = 0;
	field_e2c = 0;
	field_e24[0] = 0;
	field_e24[1] = 0;
	field_e3c = 0;
	field_e34 = 0;
	field_e44 = 0;
	field_e48 = 1.0f;
	field_e30 = 0;
	field_e40 = 0;
	field_e4c = 0;
	field_e50 = 0.0f;
	field_e54 = 0.0f;
	field_e58 = 0;
	field_e10 = 0;
	field_e5c = 0.0f;
	vf_98(vec3_t(20.0f, 56.0f, 20.0f));
	field_da8.assign((pin_assign_t)2);
	field_da8.set_type((pin_type_t)0);
	regp(&field_da8, "activated");
}

babe_e::~babe_e()
{
}

void babe_e::init()
{
	activated_item_e::init();
	if (skin > 1 && model < 3) {
		skin = 1;
	}
	mass.physics = 1;
	vf_98(vec3_t(20.0f, 56.0f, 20.0f));
	for (int i = 0; i < NUM_BABE_SOUNDS; i++) {
		snd_delete(snd_new(babe_sounds[i], 0, (entity_proc_t *)-1));
	}
	field_e18 = snd_new("sounds/e01/monst/babe_cont_open.ogg", 0, server);
	field_e1c = skmod_load_animation("models/e01/monst/babe_bound.grn");
	field_e20 = skmod_load_animation("models/e01/monst/babe_release.grn");
	field_e24[0] = skmod_load_animation("models/e01/monst/babe_dance1.grn");
	field_e24[1] = skmod_load_animation("models/e01/monst/babe_dance2.grn");
	field_e2c = skmod_load_animation("models/e01/monst/babe_idle.grn");
	char model_name[256];
	char skin_name[256];
	sprintf(model_name, "models/e01/monst/babe%d.grn", model + 1);
	sprintf(skin_name, "models/e01/monst/babe%d_%d.shd", model + 1, skin + 1);
	set_model_skin(model_name, skin_name);
	sprintf(skin_name, "models/e01/monst/babe%d_%da.shd", model + 1, skin + 1);
	set_part_skin_by_name("access", skin_name);
	field_e3c = skmod_alloc("models/e01/monst/babe_cont.grn", 0, 0);
	if (field_e3c) {
		field_e44 = skmod_get_part_index(field_e3c, "babe_cont_fx");
		for (int j = 0; j < skmod_get_part_count(field_e3c); j++) {
			skmod_set_shader_by_name(field_e3c, "models/e01/monst/babe_cont.shd", j);
		}
		skmod_set_shader_by_name(field_e3c, "models/e01/monst/babe_cont_fx.shd", field_e44);
	}
	field_e34 = skmod_load_animation("models/e01/monst/babe_cont_open.grn");
	field_e38 = skmod_load_animation("models/e01/monst/babe_cont_open_loop.grn");
	vf_109(get_time() + rand() % 5 + 5.0, 5);
	field_e4c = mm_precache("shaders/effects/red_beep.shd");
	field_e58 = snd_new("sounds/e01/monst/babe_cont_beep.ogg", 1, server);
	field_e54 = get_time() + (rand() % 100) * 0.1f;
	sub_60c30(field_e1c, true);
}

void babe_e::destroy()
{
	activated_item_e::destroy();
	if (field_e14) {
		snd_delete(field_e14);
	}
	if (field_e18) {
		snd_delete(field_e18);
	}
	skmod_unload_animation(field_e1c);
	skmod_unload_animation(field_e20);
	skmod_unload_animation(field_e2c);
	skmod_unload_animation(field_e24[0]);
	skmod_unload_animation(field_e24[1]);
	skmod_unload_animation(field_e34);
	skmod_unload_animation(field_e38);
	if (field_e3c) {
		skmod_free(field_e3c);
	}
	ci_dec_refs(field_e4c);
	field_e4c = 0;
	if (field_e58) {
		snd_delete(field_e58);
	}
	field_e58 = 0;
}

void babe_e::c_handler()
{
	game_module->sub_e7060(server);
	model_e::c_handler();
	if (field_e10 == 1 || field_e10 == 3) {
		if (!field_e30 || skmod_anim_finished(model_inst, field_e30)) {
			sub_60c30(field_e2c, true);
			field_e10 = 2;
			vf_109(get_time() + rand() % 10 + 5.0, 5);
			field_d5c = false;
		}
	}
	if (field_d5c && field_e3c) {
		field_e50 = 0.0f;
		field_e48 = __max(0.0f, field_e48 - (float)server->loc_tdelta * 2.0f);
		if (field_e40 && skmod_anim_finished(field_e3c, field_e40)) {
			skmod_remove_anim(field_e3c, field_e40);
			field_e40 = 0;
		}
		if (field_e44 != -1) {
			char c = field_e48 * 255.0f;
			skmod_set_color(field_e3c, field_e44, (((((c << 8) | c) << 8) | c) << 8) | c);
		}
	}
	if (field_e10 == 0) {
		if (field_e50 > 0.0f) {
			field_e50 -= (float)server->loc_tdelta * 2.0f;
		}
		if (get_time() >= field_e54) {
			field_e50 = 1.0f;
			field_e54 = (float)server->loc_time + 2.0f;
			if (field_e58) {
				snd_position(field_e58, get_world_pos());
				snd_distances(field_e58, 175.0f, 1000.0f);
				snd_play(field_e58);
			}
		}
	}
	if (field_e5c > 0.0f && (float)server->loc_time >= field_e5c) {
		int help = rand() % 4 + 5;
		sub_60b80(help, false);
		sub_60c30(field_e20, false);
		actor_player_e *player = game_module->sub_e7060(server);
		if (player) {
			player->sub_77fb0("rescue", 2.2f, false, false);
		}
		field_e5c = 0.0f;
	}
}

void babe_e::vf_129(entity_t *user)
{
	if (field_d5c) {
		return;
	}
	field_da8.send(sid, uid, 1);
	if ((user->type & 2) && (user->type_user & 0x100)) {
		actor_player_e *player = (actor_player_e *)user;
		if (field_e10 == 0) {
			player->sub_792f0(5, 0, 1, true, true);
			player->sub_792f0(1, 0, 20, true, true);
			sub_60de0(false);
			if (field_e18) {
				snd_play(field_e18);
			}
		}
		player->sub_775d0(1);
		field_e10 = 1;
		field_e5c = (float)server->loc_time + 0.25f;
		activated_item_e::vf_129(user);
	}
}

void babe_e::sub_60b80(int index, bool positional)
{
	int flags = 0;
	if (positional) {
		flags = 1;
	}
	if (index >= 0 && index < NUM_BABE_SOUNDS) {
		if (field_e14) {
			snd_delete(field_e14);
		}
		field_e14 = snd_new(babe_sounds[index], flags, server);
		if (field_e14) {
			if (positional) {
				snd_position(field_e14, get_world_pos());
				snd_distances(field_e14, 500.0f, 1500.0f);
			}
			snd_play(field_e14);
		}
	}
}

void babe_e::sub_60c30(skmod_anim_data_t *data, bool loop)
{
	if (field_e30) {
		skmod_remove_anim(model_inst, field_e30);
	}
	field_e30 = skmod_add_animation(model_inst, data);
	if (field_e30 && loop) {
		skmod_set_anim_parm(model_inst, field_e30, 3, loop_forever);
	}
}

void babe_e::store_user_state(void *file)
{
	int version = 1;
	activated_item_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_d5c, 1);
	vfs_write(file, &field_e10, 4);
}

void babe_e::restore_user_state(void *file)
{
	int version;
	activated_item_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &field_d5c, 1);
	vfs_read(file, &field_e10, 4);
	if (field_e10 > 0) {
		sub_60c30(field_e2c, true);
		if (field_e3c && field_e38) {
			if (field_e40) {
				skmod_remove_anim(field_e3c, field_e40);
			}
			field_e40 = skmod_add_animation(field_e3c, field_e38);
			if (field_e40) {
				skmod_set_anim_parm(field_e3c, field_e40, 3, loop_forever);
			}
			if (field_e44 > 0) {
				skmod_set_color(field_e3c, field_e44, 0);
			}
		}
	}
}

void babe_e::sub_60de0(bool at_end)
{
	if (field_e3c && field_e34) {
		if (field_e40) {
			skmod_remove_anim(field_e3c, field_e40);
		}
		field_e40 = skmod_add_animation(field_e3c, field_e34);
		if (field_e40) {
			skmod_set_anim_parm(field_e3c, field_e40, 3, 1.0);
			if (at_end) {
				skmod_set_anim_parm(field_e3c, field_e40, 1, skmod_get_anim_parm(field_e3c, field_e40, 0));
			}
		}
	}
}

void babe_e::vf_107(double, unsigned char)
{
	if (field_e10 == 0) {
		sub_60b80(rand() % 4, true);
	} else if (field_e10 == 2) {
		sub_60c30(field_e24[rand() % 2], false);
		field_e10 = 3;
	}
	vf_109(get_time() + rand() % 10 + 10.0, 5);
}

void babe_e::draw(const vec3_t &camera)
{
	activated_item_e::draw(camera);
	update_transforms();
	if (model_enabled) {
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		if (field_e3c) {
			skmod_draw(field_e3c);
		}
		rend_pop();
		rend_push();
		rend_identity();
		if (field_e50 > 0.0f && field_e4c) {
			matrix_t transform = mass.axial.matrix;
			int bone = skmod_get_bone_index(field_e3c, "flare");
			vec3_t to_camera;
			rend_get_camera(&to_camera);
			skmod_get_bone_transform(field_e3c, bone, &transform);
			vec3_t flare;
			transform.mult_point(&flare, vec3_t(0.0f, 0.0f, 0.0f));
			mass.axial.matrix.mult_point(&flare);
			to_camera = to_camera - flare;
			to_camera.normalize();
			to_camera *= 10.0f;
			sprite_t sprite;
			sprite.size = 0.1f;
			sprite.pos = flare + to_camera;
			sprite.color = field_e50 * 255.0f;
			sprite.color |= ((((sprite.color << 8) | sprite.color) << 8) | sprite.color) << 8;
			sprite.uv0 = vec2_t(0.0f, 0.0f);
			sprite.uv1 = vec2_t(1.0f, 1.0f);
			rend_sprite(field_e4c, mass.r_position, 0.0f, 1, &sprite, 1.0f, 1.0f, false, -1.0f);
		}
		rend_pop();
	}
}

int babe_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &pos = mass.r_position;
	points[point_count] += pos;
	points[point_count + 1] = pos;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff00c0c0;
	point_count += 2;
	command_count++;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff00c0c0);
	return command_count;
}
