// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/api.h"
#include "p3/if_rend.h"
#include <stddef.h>
#include <string.h>

const char *classname_area_switch = "area_switch";

static const char *enum_switch_type[] = { "Manual Buzzer", (const char *)0, "Manual Toggle", (const char *)1, "Manual Trigger Once", (const char *)2, "Manual Trigger Always", (const char *)3, "Auto Buzzer", (const char *)4, "Auto Toggle", (const char *)5, "Auto Trigger Once", (const char *)6, "Auto Trigger Always", (const char *)7, 0 };
static const char *enum_sound_type[] = { "On/Off", (const char *)0, "Quiet", (const char *)1, 0 };
static const char *enum_animation_type[] = { "Punch", (const char *)0, "Lever", (const char *)1, 0 };
static const char *enum_trigger_type[] = { "All (auto)", (const char *)0, "Player", (const char *)1, "Monsters (auto)", (const char *)2, "Obstacles (auto)", (const char *)3, 0 };
static int def_switch_type = 1;
static int def_trigger_type = 1;
static int def_on_value = 1;
static bool def_hint_arrow = true;
static int def_sound_type = 0;
static int def_animation_type = 0;
static int def_off_value = 0;
static bool def_start_on = false;

evalue_def_t area_switch_e::evd_switch_type = { class_1379c8::last_evalue_def(), "switch_type", 0, &def_switch_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_switch_e, switch_type), -1, -1, 0, ME_INT, (void *)enum_switch_type };
evalue_def_t area_switch_e::evd_on_value = { &area_switch_e::evd_switch_type, "on_value", 0, &def_on_value, ET_INT, 0x0, sizeof(int), -1, offsetof(area_switch_e, on_value), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_switch_e::evd_off_value = { &area_switch_e::evd_on_value, "off_value", 0, &def_off_value, ET_INT, 0x0, sizeof(int), -1, offsetof(area_switch_e, off_value), -1, -1, 0, ME_INT, 0 };
evalue_def_t area_switch_e::evd_start_on = { &area_switch_e::evd_off_value, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(area_switch_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_switch_e::evd_hint_arrow = { &area_switch_e::evd_start_on, "hint_arrow", 0, &def_hint_arrow, ET_BOOL, 0x0, 1, -1, offsetof(area_switch_e, hint_arrow), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_switch_e::evd_sound_on = { &area_switch_e::evd_hint_arrow, "sound_on", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(area_switch_e, sound_on), -1, -1, 0, ME_STRING, 0 };
evalue_def_t area_switch_e::evd_sound_off = { &area_switch_e::evd_sound_on, "sound_off", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(area_switch_e, sound_off), -1, -1, 0, ME_STRING, 0 };
evalue_def_t area_switch_e::evd_sound_type = { &area_switch_e::evd_sound_off, "sound_type", 0, &def_sound_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_switch_e, sound_type), -1, -1, 0, ME_INT, (void *)enum_sound_type };
evalue_def_t area_switch_e::evd_animation_type = { &area_switch_e::evd_sound_type, "animation_type", 0, &def_animation_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_switch_e, animation_type), -1, -1, 0, ME_INT, (void *)enum_animation_type };
evalue_def_t area_switch_e::evd_trigger_type = { &area_switch_e::evd_animation_type, "trigger_type", 0, &def_trigger_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_switch_e, trigger_type), -1, -1, 0, ME_INT, (void *)enum_trigger_type };

area_switch_e::area_switch_e()
{
	type_user |= 0x20;
	signal.assign(PA_output);
	signal.set_type(PT_analog);
	regp(&signal, "signal");
	on_exit.assign(PA_output);
	on_exit.set_type(PT_logical);
	regp(&on_exit, "on_exit");
	users.init_mm(4, &mm);
	switch_type = def_switch_type;
	sound_type = def_sound_type;
	animation_type = def_animation_type;
	trigger_type = def_trigger_type;
	on_value = def_on_value;
	off_value = def_off_value;
	start_on = def_start_on;
	hint_arrow = def_hint_arrow;
	strcpy(sound_on, "sounds/e01/other/switch01_on.ogg");
	strcpy(sound_off, "sounds/e01/other/switch01_off.ogg");
	field_c6c = 0;
	field_c70 = 0;
	field_af4 = false;
	field_c64 = 0;
	field_c68 = 0;
	s_role = (ent_role_t)3;
	c_role = (ent_role_t)2;
}

area_switch_e::~area_switch_e()
{
	while (users.get_count())
		users.remove_first();
}

void area_switch_e::init()
{
	object_e::init();
	field_af4 = start_on;
	if (sound_type != 1) {
		field_c6c = snd_new(sound_on, 1, server);
		field_c70 = snd_new(sound_off, 1, server);
	}
}

void area_switch_e::destroy()
{
	entity_t::destroy();
	if (field_c6c) {
		snd_delete(field_c6c);
	}
	if (field_c70) {
		snd_delete(field_c70);
	}
}

bool area_switch_e::vf_115()
{
	bool result = false;
	switch (switch_type) {
	case 2:
		if (field_af4)
			break;
	case 0:
	case 1:
	case 3:
		result = true;
	}
	return result;
}

bool area_switch_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	bool result = false;
	if (!stricmp(name, "switch_type")) {
		if (switch_type <= 2)
			sound_type = 0;
		else
			sound_type = 1;
		result = true;
	}
	return result;
}

void area_switch_e::s_handler()
{
	class_138a88::s_handler();
	if (trigger_type != 1) {
		unsigned int flags = 0;
		if (trigger_type == 0 || trigger_type == 3)
			flags = 0x20000;
		if (trigger_type == 0 || trigger_type == 2)
			flags |= 0x20;
		spawn_search("s=%d?t=%d?g=%d", sid, 2, flags);
		entity_t *entity;
		while ((entity = spawn_search_get()) != 0)
			vf_111((actor_player_e *)entity);
		spawn_search_stop();
	}
}

void area_switch_e::vf_111(actor_player_e *player)
{
	unsigned char old_state = field_af4;
	bool state = field_af4;
	bool force = false;
	if ((!(player->type_user & 0x100) || trigger_type == 0 || trigger_type == 1) && area_active.value && (server->flags & 8)) {
		bool inside = vf_110(player);
		bool was_inside = users.find_ptr_try(player, 0) != 0;
		if (inside) {
			if (!was_inside)
				users.append(player);
		} else if (users.find_ptr_try(player, 0)) {
			users.remove_pos(users.find_ptr(player, 0));
			on_exit.send(sid, uid, 1);
		}
		switch (switch_type) {
		case 0:
			if (state) {
				if (!inside || !field_c64)
					state = false;
			} else if (inside && field_c64)
				state = true;
			break;
		case 1:
			if (!state) {
				if (inside && field_c64 && !field_c68)
					state = true;
			} else if (inside && field_c64 && !field_c68)
				state = false;
			break;
		case 2:
			if (!state && inside && field_c64)
				state = true;
			break;
		case 3:
			if (inside && field_c64 && !field_c68) {
				state = true;
				force = true;
			}
			break;
		case 4:
			if (!state) {
				if (inside)
					state = true;
			} else if (!inside)
				state = false;
			break;
		case 5:
			if (inside && !was_inside)
				state ^= 1;
			break;
		case 6:
			if (!state && inside)
				state = true;
			break;
		case 7:
			if (inside && !was_inside) {
				state = true;
				force = true;
			}
			break;
		}
		if (old_state != state || force) {
			if (force) {
				unsigned char msg = state + 2;
				net_send(&msg, 1, true);
			} else {
				unsigned char msg = state;
				net_send(&msg, 1, true);
			}
		}
	}
}

void area_switch_e::vf_116(snd_element_t *sound)
{
	vec3_t pos(0.0f, 0.0f, 0.0f);
	if (sound) {
			const matrix_t *camera = rend_camera_matrix();
		if (camera) {
			pos.set(0.0f, 0.0f, 0.0f);
			camera->mult_point(&pos);
			float distance = (pos - get_world_pos()).length();
			snd_position(sound, get_world_pos());
			snd_distances(sound, distance * 2.0f, distance * 4.0f);
			snd_play(sound);
		}
	}
}

void area_switch_e::store_user_state(void *file)
{
	int version = 1;
	class_1379c8::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_af4, 1);
}

void area_switch_e::restore_user_state(void *file)
{
	class_1379c8::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &field_af4, 1);
}

void area_switch_e::net_recv_update(bool)
{
	unsigned char state;
	while (net_receive_u8(&state) > 0) {
		bool force = false;
		if (state > 1) {
			force = true;
			state -= 2;
		}
		if (state != field_af4 || force) {
			if (state) {
				signal.send(sid, uid, on_value);
				if (sound_type == 0)
					vf_116(field_c6c);
				field_af4 = true;
			} else {
				signal.send(sid, uid, off_value);
				if (sound_type == 0)
					vf_116(field_c70);
				field_af4 = false;
			}
		}
	}
}

void area_switch_e::vf_113(int a1)
{
	field_c64 = a1;
}

void area_switch_e::vf_114(int a1)
{
	field_c68 = a1;
}
