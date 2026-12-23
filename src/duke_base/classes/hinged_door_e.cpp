// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/hinged_door_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <string.h>
#include "p3/p3_asm.h"
#include "plugins/p3_inl.h"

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

void hinged_door_e::use(entity_t *user)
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

void hinged_door_e::touch(colldesc_t *desc)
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

hinged_door_e::hinged_door_e()
{
	sound_on_open[0] = 0;
	sound_on_close[0] = 0;
	sound_runing[0] = 0;
	open_angle = def_open_angle;
	activation = 1;
	open_speed = 20.0f;
	close_speed = 20.0f;
	powered_mode = true;
	direction = 0;
	start_open = false;
	auto_close_delay = 0;
	min_sound_dist = def_min_sound_dist;
	max_sound_dist = def_max_sound_dist;
	regp(&running, "running");
	running.assign((pin_assign_t)2);
	regp(&opened, "opened");
	opened.assign((pin_assign_t)2);
	regp(&closed, "closed");
	closed.assign((pin_assign_t)2);
	regp(&open_scale, "open_scale");
	regp(&open, "open");
	regp(&close, "close");
	regp(&toggle, "toggle");
	regp(&locked, "locked");
	run_level = 4;
	last_scale = -1;
	move = -1;
	type |= 4;
	move_time = 0;
	running_sound = 0;
	open_sound = 0;
	close_sound = 0;
	useable = 1;
	mass.physics = true;
}

hinged_door_e::~hinged_door_e()
{
}

void hinged_door_e::set_closed(float &part)
{
	move = -1;
	running.send(sid, uid, 0);
	opened.send(sid, uid, 0);
	closed.send(sid, uid, 1);
	part = 0;
	move_time = 0;
	if (running_sound)
		snd_stop(running_sound);
	if (close_sound) {
		snd_play(close_sound);
		snd_position(close_sound, sound_pos);
	}
	mass.physics = true;
}

void hinged_door_e::set_opened(float &part)
{
	move = -1;
	running.send(sid, uid, 0);
	opened.send(sid, uid, 1);
	closed.send(sid, uid, 0);
	part = 0;
	move_time = 0;
	if (running_sound)
		snd_stop(running_sound);
	if (open_sound) {
		snd_play(open_sound);
		snd_position(open_sound, sound_pos);
	}
	mass.physics = false;
}

void hinged_door_e::set_running()
{
	running.send(sid, uid, 1);
	closed.send(sid, uid, 0);
	opened.send(sid, uid, 0);
	if (running_sound) {
		snd_play(running_sound);
		snd_position(running_sound, sound_pos);
	}
	mass.physics = true;
}

void hinged_door_e::turn(const float &part)
{
	mass.c_rotation.lerp(closed_rotation, open_rotation, part);
	set_transforms_dirty();
}

void hinged_door_e::handler()
{
	float part = (float)server->loc_tdelta;
	class_145ea0::handler();
	if (locked.value)
		return;
	if (open.changed) {
		if (open.value && closed.value) {
			move = 1;
			move_time = 0;
		}
		open.reset();
	}
	if (close.changed) {
		if (close.value && opened.value) {
			move = 0;
			move_time = 0;
		}
		close.reset();
	}
	if (toggle.changed) {
		move_time = 0;
		if (opened.value)
			move = 0;
		else
			move = 1;
		toggle.reset();
	}
	if (move == -1 && auto_close_delay != 0.0f && opened.value) {
		move_time += part;
		if (move_time >= auto_close_delay) {
			move = 0;
			move_time = 0;
		}
	}
	if (move == 0) {
		if (!running.value)
			set_running();
		move_time += part;
		if (open_angle < 0.0) {
			part = (-open_angle - move_time * close_speed) / open_angle;
			if (part > 0.0)
				set_closed(part);
		} else {
			part = (open_angle - move_time * close_speed) / open_angle;
			if (part < 0.0)
				set_closed(part);
		}
		turn(part);
	} else if (move == 1) {
		move_time += part;
		part = (move_time * open_speed) / open_angle;
		if (!running.value)
			set_running();
		if (part > 1.0 || part < -1.0) {
			if (part > 1.0)
				part = 1.0f;
			if (part < -1.0)
				part = -1.0f;
			turn(part);
			set_opened(part);
		} else {
			turn(part);
		}
	}
}

void hinged_door_e::init()
{
	object_e::init();
	sound_pos = get_world_pos();
	switch (direction) {
	case 0:
		axis.set(1.0f, 0.0f, 0.0f);
		break;
	case 1:
		axis.set(-1.0f, 0.0f, 0.0f);
		break;
	case 2:
		axis.set(0.0f, 1.0f, 0.0f);
		break;
	case 3:
		axis.set(0.0f, -1.0f, 0.0f);
		break;
	case 4:
		axis.set(0.0f, 0.0f, 1.0f);
		break;
	case 5:
		axis.set(0.0f, 0.0f, -1.0f);
		break;
	}
	closed_rotation.set(0.0f, 0.0f, 0.0f);
	open_rotation.mulm(axis, open_angle);
	if (start_open) {
		opened.value = 1;
		closed.value = 0;
		mass.c_rotation = open_rotation;
		set_transforms_dirty();
	} else {
		opened.value = 0;
		closed.value = 1;
	}
	if (sound_runing[0]) {
		running_sound = snd_new(sound_runing, 5, (entity_proc_t *)-1);
		if (running_sound) {
			snd_volume(running_sound, 1.0f);
			snd_distances(running_sound, min_sound_dist, max_sound_dist);
		}
	}
	if (sound_on_open[0]) {
		open_sound = snd_new(sound_on_open, 1, (entity_proc_t *)-1);
		if (open_sound) {
			snd_volume(open_sound, 1.0f);
			snd_distances(open_sound, min_sound_dist, max_sound_dist);
		}
	}
	if (sound_on_close[0]) {
		close_sound = snd_new(sound_on_close, 1, (entity_proc_t *)-1);
		if (close_sound) {
			snd_volume(close_sound, 1.0f);
			snd_distances(close_sound, min_sound_dist, max_sound_dist);
		}
	}
}

// The linker folded this copy with mover_e::draw (0xfbca0).
void hinged_door_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	map_e::vf_106(pos);
	rend_pop();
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

void hinged_door_e::store_user_state(void *file)
{
	char value;
	value = running.value;
	vfs_write(file, &value, 1);
	value = opened.value;
	vfs_write(file, &value, 1);
	value = closed.value;
	vfs_write(file, &value, 1);
	vfs_write(file, &open_scale.value, 4);
	value = open.value;
	vfs_write(file, &value, 1);
	value = close.value;
	vfs_write(file, &value, 1);
	value = locked.value;
	vfs_write(file, &value, 1);
	value = toggle.value;
	vfs_write(file, &value, 1);
	value = start_open;
	vfs_write(file, &value, 1);
	value = powered_mode;
	vfs_write(file, &value, 1);
	value = activation;
	vfs_write(file, &value, 1);
	vfs_write(file, &open_angle, 4);
	vfs_write(file, &open_speed, 4);
	vfs_write(file, &close_speed, 4);
	vfs_write(file, &auto_close_delay, 4);
	vfs_write(file, &min_sound_dist, 4);
	vfs_write(file, &max_sound_dist, 4);
	value = direction;
	vfs_write(file, &value, 1);
	value = strlen(sound_on_open);
	vfs_write(file, &value, 1);
	vfs_write(file, sound_on_open, value);
	value = strlen(sound_on_close);
	vfs_write(file, &value, 1);
	vfs_write(file, sound_on_close, value);
	value = strlen(sound_runing);
	vfs_write(file, &value, 1);
	vfs_write(file, sound_runing, value);
	vfs_write(file, &last_scale, 4);
	vfs_write(file, &axis, 12);
	vfs_write(file, &move_time, 4);
	vfs_write(file, &move, 4);
	vfs_write(file, &open_rotation, 12);
	vfs_write(file, &closed_rotation, 12);
	vfs_write(file, &sound_pos, 12);
	vfs_write(file, &mass.r_position, 12);
	vfs_write(file, &mass.c_rotation, 12);
	vfs_write(file, &mass.physics, 1);
}

void hinged_door_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	running.value = value;
	vfs_read(file, &value, 1);
	opened.value = value;
	vfs_read(file, &value, 1);
	closed.value = value;
	vfs_read(file, &open_scale.value, 4);
	vfs_read(file, &value, 1);
	open.value = value;
	vfs_read(file, &value, 1);
	close.value = value;
	vfs_read(file, &value, 1);
	locked.value = value;
	vfs_read(file, &value, 1);
	toggle.value = value;
	vfs_read(file, &value, 1);
	start_open = value;
	vfs_read(file, &value, 1);
	powered_mode = value;
	vfs_read(file, &value, 1);
	activation = value;
	vfs_read(file, &open_angle, 4);
	vfs_read(file, &open_speed, 4);
	vfs_read(file, &close_speed, 4);
	vfs_read(file, &auto_close_delay, 4);
	vfs_read(file, &min_sound_dist, 4);
	vfs_read(file, &max_sound_dist, 4);
	vfs_read(file, &value, 1);
	direction = value;
	vfs_read(file, &value, 1);
	vfs_read(file, sound_on_open, value);
	vfs_read(file, &value, 1);
	vfs_read(file, sound_on_close, value);
	vfs_read(file, &value, 1);
	vfs_read(file, sound_runing, value);
	vfs_read(file, &last_scale, 4);
	vfs_read(file, &axis, 12);
	vfs_read(file, &move_time, 4);
	vfs_read(file, &move, 4);
	vfs_read(file, &open_rotation, 12);
	vfs_read(file, &closed_rotation, 12);
	vfs_read(file, &sound_pos, 12);
	vfs_read(file, &mass.r_position, 12);
	vfs_read(file, &mass.c_rotation, 12);
	vfs_read(file, &mass.physics, 1);
	set_transforms_dirty();
}
