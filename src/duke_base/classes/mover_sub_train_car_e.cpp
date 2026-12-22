// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/mover_sub_train_car_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_mover_sub_train_car = "mover_sub_train_car";

static const int def_car_number = 0;

evalue_def_t mover_sub_train_car_e::evd_car_number = { mover_sub_e::last_evalue_def(), "car_number", 0, &def_car_number, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_sub_train_car_e, car_number), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_sub_train_car_e::evd_tstart_sound = { &mover_sub_train_car_e::evd_car_number, "tstart_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_train_car_e, tstart_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_train_car_e::evd_trun_sound = { &mover_sub_train_car_e::evd_tstart_sound, "trun_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_train_car_e, trun_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_train_car_e::evd_derail_track_name = { &mover_sub_train_car_e::evd_trun_sound, "derail_track_name", 0, "", ET_STRING, 0x0, 4, -1, offsetof(mover_sub_train_car_e, derail_track_name), -1, -1, 0, ME_DSTRING, 0 };

void mover_sub_train_car_e::init()
{
	mover_sub_e::init();
	field_fa8 = false;
	field_fac = 0;
	field_fc4 = (((float)car_number * 0.05f) + 1.0f);
	field_fb0 = 0;
	field_fb4 = 0;
	field_fb8 = 1;
	field_fbc = 0;
	field_fc8 = false;
	snd_element_t *v1 = snd_new("sounds/e04/other/train-car_derail.ogg", 1, server);
	field_1034 = v1;
	snd_distances(v1, 2000.0f, 20000.0f);
	if (tstart_sound[0]) {
		snd_element_t *v2 = snd_new(tstart_sound, 1, server);
		field_1038 = v2;
		snd_distances(v2, 2000.0f, 20000.0f);
	}
	if (trun_sound[0]) {
		snd_element_t *v3 = snd_new(trun_sound, 5, server);
		field_103c = v3;
		snd_distances(v3, 2000.0f, 20000.0f);
	}
}

void mover_sub_train_car_e::destroy()
{
	if (field_1034) {
		snd_delete(field_1034);
		field_1034 = 0;
	}
	if (field_1038) {
		snd_delete(field_1038);
		field_1038 = 0;
	}
	if (field_103c) {
		snd_delete(field_103c);
		field_103c = 0;
	}
	map_e::destroy();
}

mover_sub_train_car_e::~mover_sub_train_car_e()
{
}

void mover_sub_train_car_e::physics()
{
	if (mass.physics) {
		mover_adv_e::physics();
	}
}

void mover_sub_train_car_e::draw(const vec3_t &a1)
{
	mover_adv_e::draw(a1);
	if (field_fa8) {
		mass.physics = 0;
	}
}
