// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/hinged_door_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_open_speed = 20.0f;
static const float def_close_speed = 20.0f;
static const float def_open_angle = 0.0f;
static const bool def_powered_mode = false;
static const bool def_start_open = false;
static const float def_auto_close_delay = 0.0f;
static const float def_min_sound_dist = 10.0f;
static const float def_max_sound_dist = 50.0f;
static const int def_activation = 1;
static const int def_direction = 0;
static const char *enum_activation[] = { "pins_only", (const char *)0, "use key", (const char *)1, "touch", (const char *)2, 0 };
static const char *enum_direction[] = { "positive X axis", (const char *)0, "negative X axis", (const char *)1, "positive Y axis", (const char *)2, "negative Y axis", (const char *)3, "positive Z axis", (const char *)4, "negative Z axis", (const char *)5, 0 };

evalue_def_t hinged_door_e::evd_open_speed = { class_145ea0::last_evalue_def(), "open_speed", 0, &def_open_speed, ET_REAL, 0x0, 4, -1, offsetof(hinged_door_e, open_speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_close_speed = { &hinged_door_e::evd_open_speed, "close_speed", 0, &def_close_speed, ET_REAL, 0x0, 4, -1, offsetof(hinged_door_e, close_speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_open_angle = { &hinged_door_e::evd_close_speed, "open_angle", 0, &def_open_angle, ET_REAL, 0x0, 4, -1, offsetof(hinged_door_e, open_angle), -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_start_open = { &hinged_door_e::evd_open_angle, "start_open", 0, &def_start_open, ET_BOOL, 0x0, 1, -1, offsetof(hinged_door_e, start_open), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t hinged_door_e::evd_powered_mode = { &hinged_door_e::evd_start_open, "powered_mode", 0, &def_powered_mode, ET_BOOL, 0x0, 1, -1, offsetof(hinged_door_e, powered_mode), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t hinged_door_e::evd_activation = { &hinged_door_e::evd_powered_mode, "activation", 0, &def_activation, ET_ENUM, 0x0, sizeof(int), -1, offsetof(hinged_door_e, activation), -1, -1, 0, ME_INT, (void *)enum_activation };
evalue_def_t hinged_door_e::evd_auto_close_delay = { &hinged_door_e::evd_activation, "auto_close_delay", 0, &def_auto_close_delay, ET_REAL, 0x0, 4, -1, offsetof(hinged_door_e, auto_close_delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_sound_on_open = { &hinged_door_e::evd_auto_close_delay, "sound_on_open", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(hinged_door_e, sound_on_open), -1, -1, 0, ME_STRING, 0 };
evalue_def_t hinged_door_e::evd_sound_on_close = { &hinged_door_e::evd_sound_on_open, "sound_on_close", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(hinged_door_e, sound_on_close), -1, -1, 0, ME_STRING, 0 };
evalue_def_t hinged_door_e::evd_sound_runing = { &hinged_door_e::evd_sound_on_close, "sound_runing", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(hinged_door_e, sound_runing), -1, -1, 0, ME_STRING, 0 };
evalue_def_t hinged_door_e::evd_min_sound_dist = { &hinged_door_e::evd_sound_runing, "min_sound_dist", 0, &def_min_sound_dist, ET_REAL, 0x0, 4, -1, offsetof(hinged_door_e, min_sound_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_max_sound_dist = { &hinged_door_e::evd_min_sound_dist, "max_sound_dist", 0, &def_max_sound_dist, ET_REAL, 0x0, 4, -1, offsetof(hinged_door_e, max_sound_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_direction = { &hinged_door_e::evd_max_sound_dist, "direction", 0, &def_direction, ET_ENUM, 0x0, sizeof(int), -1, offsetof(hinged_door_e, direction), -1, -1, 0, ME_INT, (void *)enum_direction };

void hinged_door_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}

void hinged_door_e::use(entity_t *a1)
{
	if (activation == 1 && !locked.value) {
		if (opened.value) {
			close.send(sid, uid, 1);
		} else {
			if (closed.value) {
				open.send(sid, uid, 1);
			}
		}
	}
}

void hinged_door_e::touch(colldesc_t *a1)
{
	if (activation == 2 && !locked.value) {
		if (opened.value) {
			close.send(sid, uid, 1);
		} else {
			if (closed.value) {
				open.send(sid, uid, 1);
			}
		}
	}
}

hinged_door_e::~hinged_door_e()
{
}

void hinged_door_e::system()
{
	if (pending_signal != SIG_none) {
		if (running_sound) {
			snd_delete(running_sound);
			running_sound = 0;
		}
		if (close_sound) {
			snd_delete(close_sound);
			close_sound = 0;
		}
		if (open_sound) {
			snd_delete(open_sound);
			open_sound = 0;
		}
	}
	entity_t::system();
}

void hinged_door_e::restore_user_state(void *a1)
{
	char v1;
	vfs_read(a1, &v1, 1);
	running.value = v1;
	vfs_read(a1, &v1, 1);
	opened.value = v1;
	vfs_read(a1, &v1, 1);
	closed.value = v1;
	vfs_read(a1, &open_scale.value, 4);
	vfs_read(a1, &v1, 1);
	open.value = v1;
	vfs_read(a1, &v1, 1);
	close.value = v1;
	vfs_read(a1, &v1, 1);
	locked.value = v1;
	vfs_read(a1, &v1, 1);
	toggle.value = v1;
	vfs_read(a1, &v1, 1);
	start_open = v1;
	vfs_read(a1, &v1, 1);
	powered_mode = v1;
	vfs_read(a1, &v1, 1);
	activation = v1;
	vfs_read(a1, &open_angle, 4);
	vfs_read(a1, &open_speed, 4);
	vfs_read(a1, &close_speed, 4);
	vfs_read(a1, &auto_close_delay, 4);
	vfs_read(a1, &min_sound_dist, 4);
	vfs_read(a1, &max_sound_dist, 4);
	vfs_read(a1, &v1, 1);
	direction = v1;
	vfs_read(a1, &v1, 1);
	vfs_read(a1, sound_on_open, v1);
	vfs_read(a1, &v1, 1);
	vfs_read(a1, sound_on_close, v1);
	vfs_read(a1, &v1, 1);
	vfs_read(a1, sound_runing, v1);
	vfs_read(a1, &last_scale, 4);
	vfs_read(a1, &axis, 12);
	vfs_read(a1, &move_time, 4);
	vfs_read(a1, &move, 4);
	vfs_read(a1, &open_rotation, 12);
	vfs_read(a1, &closed_rotation, 12);
	vfs_read(a1, &sound_pos, 12);
	vfs_read(a1, &mass.r_position, 12);
	vfs_read(a1, &mass.c_rotation, 12);
	vfs_read(a1, &mass.physics, 1);
	set_transforms_dirty();
}
