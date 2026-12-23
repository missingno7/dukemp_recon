// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/mover_sub_train_car_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/utility_track_e.h"
#include "game/gen/camera_quake_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include <stddef.h>

const char *classname_mover_sub_train_car = "mover_sub_train_car";

static const int def_car_number = 0;

evalue_def_t mover_sub_train_car_e::evd_car_number = { mover_sub_e::last_evalue_def(), "car_number", 0, &def_car_number, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_sub_train_car_e, car_number), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_sub_train_car_e::evd_tstart_sound = { &mover_sub_train_car_e::evd_car_number, "tstart_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_train_car_e, tstart_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_train_car_e::evd_trun_sound = { &mover_sub_train_car_e::evd_tstart_sound, "trun_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_train_car_e, trun_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_train_car_e::evd_derail_track_name = { &mover_sub_train_car_e::evd_trun_sound, "derail_track_name", 0, "", ET_STRING, 0x0, 4, -1, offsetof(mover_sub_train_car_e, derail_track_name), -1, -1, 0, ME_DSTRING, 0 };

mover_sub_train_car_e::mover_sub_train_car_e()
{
	entity_t::type |= 0x200000;
	derail_element = 0;
	train_start_element = 0;
	train_run_element = 0;
	car_number = 0;
	tstart_sound[0] = 0;
	trun_sound[0] = 0;
	toggle_sound.assign(PA_input);
	toggle_sound.set_type(PT_logical);
	regp(&toggle_sound, "toggle_sound");
}

void mover_sub_train_car_e::init()
{
	mover_sub_e::init();
	derailed = false;
	track = 0;
	sound_rate = (((float)car_number * 0.05f) + 1.0f);
	track_point = 0;
	track_time = 0.0f;
	track_direction = 1;
	track_speed = 0.0f;
	starting = false;
	snd_element_t *derail = snd_new("sounds/e04/other/train-car_derail.ogg", 1, server);
	derail_element = derail;
	snd_distances(derail, 2000.0f, 20000.0f);
	if (tstart_sound[0]) {
		snd_element_t *start = snd_new(tstart_sound, 1, server);
		train_start_element = start;
		snd_distances(start, 2000.0f, 20000.0f);
	}
	if (trun_sound[0]) {
		snd_element_t *run = snd_new(trun_sound, 5, server);
		train_run_element = run;
		snd_distances(run, 2000.0f, 20000.0f);
	}
}

void mover_sub_train_car_e::destroy()
{
	if (derail_element) {
		snd_delete(derail_element);
		derail_element = 0;
	}
	if (train_start_element) {
		snd_delete(train_start_element);
		train_start_element = 0;
	}
	if (train_run_element) {
		snd_delete(train_run_element);
		train_run_element = 0;
	}
	map_e::destroy();
}

mover_sub_train_car_e::~mover_sub_train_car_e()
{
}

void mover_sub_train_car_e::handler()
{
	if (derailed) {
		if (!track->sub_b7c90(this, &track_point, &track_time, &track_direction, 0x61, &track_speed, 0) && !replicated)
			srv_kill(server, this);
		mass.c_rotation[1] -= 90.0f;
		way_rotation = mass.c_rotation;
		set_transforms_dirty();
		return;
	}
	if (toggle_sound.changed) {
		toggle_sound.changed = 0;
		if (toggle_sound.value) {
			snd_play(train_start_element);
			starting = true;
		} else {
			if (snd_playing(train_start_element))
				snd_stop(train_start_element);
			if (snd_playing(train_run_element))
				snd_stop(train_run_element);
			starting = false;
		}
	}
	if (starting && !snd_playing(train_start_element)) {
		starting = false;
		snd_play(train_run_element);
	}
	snd_position(train_start_element, get_world_pos());
	snd_rate(train_start_element, sound_rate);
	snd_position(train_run_element, get_world_pos());
	snd_rate(train_run_element, sound_rate);
	mover_adv_e::handler();
}

void mover_sub_train_car_e::derail()
{
	spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, derail_track_name.get_text());
	track = (utility_track_e *)spawn_search_get();
	spawn_search_stop();
	if (!track) {
		derailed = false;
		return;
	}
	track_point = 0;
	track_time = 0.0f;
	track_direction = 1;
	track_speed = 0.0f;
	mass.physics = 0;
	derailed = true;
	snd_position(derail_element, get_world_pos());
	snd_play(derail_element);
	game_base_proc_t *game = game_module->game;
	camera_quake_e *quake = (camera_quake_e *)game_module->sub_e9120(game->world, classname_camera_quake, 0);
	if (quake) {
		quake->level = 50;
		quake->ramp_time = 0.1f;
		quake->init();
		quake->vf_64();
	}
}

void mover_sub_train_car_e::physics()
{
	if (mass.physics) {
		mover_adv_e::physics();
	}
}

void mover_sub_train_car_e::draw(const vec3_t &camera)
{
	mover_adv_e::draw(camera);
	if (derailed) {
		mass.physics = 0;
	}
}
