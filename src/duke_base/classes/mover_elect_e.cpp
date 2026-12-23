// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/mover_elect_e.h"
#include "game/gen/class_137000.h"
#include "p3/p3_memory.h"
#include "game/game_state.h"
#include "game/game_types.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include "game/api.h"
#include "p3/if_rend.h"
#include "game/gen/boss_mechnukem_head_e.h"
#include "game/effects.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_mover_elect = "mover_elect";

static const bool def_outside_lit = true;
static const int def_damage_per_diff = 6;
static bool def_mechnukem = false;

evalue_def_t mover_elect_e::evd_mechnukem = { mover_adv_e::last_evalue_def(), "mechnukem", 0, &def_mechnukem, ET_BOOL, 0x0, 1, -1, offsetof(mover_elect_e, mechnukem), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_elect_e::evd_outside_lit = { &mover_elect_e::evd_mechnukem, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(mover_elect_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_elect_e::evd_damage_per_diff = { &mover_elect_e::evd_outside_lit, "damage_per_diff", 0, &def_damage_per_diff, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_elect_e, damage_per_diff), -1, -1, 0, ME_INT, 0 };

mover_elect_e::mover_elect_e()
{
	electrified.assign(PA_input);
	electrified.set_type(PT_logical);
	regp(&electrified, "electrified");
	mechnukem = def_mechnukem;
	damage_per_diff = 6;
	field_1004 = 0;
	sound = 0;
	outside_lit = true;
}

mover_elect_e::~mover_elect_e()
{
}

void mover_elect_e::init()
{
	object_e::init();
	electrified.receive(sid, uid, 0);
	spawn_search("s=%d?t=%d?Y=%d?", sid, 2, 0x1000000);
	field_1004 = (boss_mechnukem_head_e *)spawn_search_get();
	spawn_search_stop();
	electric_model_desc_t desc;
	effect = new electric_effect_t;
	desc.model = mesh_item;
	effect->init(desc);
	sound = snd_new("sounds/e01/other/electrified.ogg", 5, server);
	always_collide = true;
}

void mover_elect_e::destroy()
{
	mover_e::destroy();
	delete effect;
	if (sound)
		snd_delete(sound);
	sound = 0;
}

void mover_elect_e::handler()
{
	mover_adv_e::handler();
	if (electrified.value && effect)
		effect->update(server);
	if (sound) {
		snd_position(sound, get_world_pos());
		if (electrified.value && !snd_playing(sound))
			snd_play(sound);
		else if (!electrified.value && snd_playing(sound))
			snd_stop(sound);
	}
}

void mover_elect_e::touch(colldesc_t *desc)
{
	mover_adv_e::touch(desc);
	if (desc->entity && desc->entity->type & 2) {
		if (electrified.value) {
			vec3_t direction = ((object_e *)desc->entity)->get_world_pos() - desc->local_pos;
			((class_137000 *)desc->entity)->vf_102(7, (float)((game_module->state->difficulty + 1) * damage_per_diff), direction, this, this);
		}
		if (mechnukem && field_1004 && desc->entity->type_user & 0x100)
			field_1004->set_platform(this);
	}
}

void mover_elect_e::draw(const vec3_t &camera)
{
	mover_adv_e::draw(camera);
	if (electrified.value && effect) {
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		effect->draw(camera);
		rend_pop();
	}
}

void mover_elect_e::store_user_state(void *file)
{
	int version = 1;
	mover_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &electrified.value, 4);
}

void mover_elect_e::restore_user_state(void *file)
{
	mover_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &electrified.value, 4);
}
