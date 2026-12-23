// Names: see the header.
#include "game/gen/slide_door_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <string.h>
#include "p3/p3_asm.h"
#include "plugins/p3_inl.h"

static const float def_open_speed = 20.0f;
static const float def_close_speed = 20.0f;
static const float def_open_distance = 0.0f;
static const bool def_powered_mode = false;
static const bool def_start_open = false;
static const float def_auto_close_delay = 0.0f;
static const float def_min_sound_dist = 10.0f;
static const float def_max_sound_dist = 50.0f;
static const int def_activation = 1;
static const int def_direction = 0;
static const char *enum_activation[] = { "pins_only", (const char *)0, "use key", (const char *)1, "touch", (const char *)2, 0 };
static const char *enum_direction[] = { "positive X", (const char *)0, "negative X", (const char *)1, "positive Y", (const char *)2, "negative Y", (const char *)3, "positive Z", (const char *)4, "negative Z", (const char *)5, 0 };

evalue_def_t slide_door_e::evd_open_speed = { class_145ea0::last_evalue_def(), "open_speed", 0, &def_open_speed, ET_REAL, 0x0, 4, -1, offsetof(slide_door_e, open_speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t slide_door_e::evd_close_speed = { &slide_door_e::evd_open_speed, "close_speed", 0, &def_close_speed, ET_REAL, 0x0, 4, -1, offsetof(slide_door_e, close_speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t slide_door_e::evd_open_distance = { &slide_door_e::evd_close_speed, "open_distance", 0, &def_open_distance, ET_REAL, 0x0, 4, -1, offsetof(slide_door_e, open_distance), -1, -1, 0, ME_REAL, 0 };
evalue_def_t slide_door_e::evd_start_open = { &slide_door_e::evd_open_distance, "start_open", 0, &def_start_open, ET_BOOL, 0x0, 1, -1, offsetof(slide_door_e, start_open), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t slide_door_e::evd_powered_mode = { &slide_door_e::evd_start_open, "powered_mode", 0, &def_powered_mode, ET_BOOL, 0x0, 1, -1, offsetof(slide_door_e, powered_mode), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t slide_door_e::evd_activation = { &slide_door_e::evd_powered_mode, "activation", 0, &def_activation, ET_ENUM, 0x0, sizeof(int), -1, offsetof(slide_door_e, activation), -1, -1, 0, ME_INT, (void *)enum_activation };
evalue_def_t slide_door_e::evd_auto_close_delay = { &slide_door_e::evd_activation, "auto_close_delay", 0, &def_auto_close_delay, ET_REAL, 0x0, 4, -1, offsetof(slide_door_e, auto_close_delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t slide_door_e::evd_sound_on_open = { &slide_door_e::evd_auto_close_delay, "sound_on_open", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(slide_door_e, sound_on_open), -1, -1, 0, ME_STRING, 0 };
evalue_def_t slide_door_e::evd_sound_on_close = { &slide_door_e::evd_sound_on_open, "sound_on_close", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(slide_door_e, sound_on_close), -1, -1, 0, ME_STRING, 0 };
evalue_def_t slide_door_e::evd_sound_runing = { &slide_door_e::evd_sound_on_close, "sound_runing", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(slide_door_e, sound_runing), -1, -1, 0, ME_STRING, 0 };
evalue_def_t slide_door_e::evd_min_sound_dist = { &slide_door_e::evd_sound_runing, "min_sound_dist", 0, &def_min_sound_dist, ET_REAL, 0x0, 4, -1, offsetof(slide_door_e, min_sound_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t slide_door_e::evd_max_sound_dist = { &slide_door_e::evd_min_sound_dist, "max_sound_dist", 0, &def_max_sound_dist, ET_REAL, 0x0, 4, -1, offsetof(slide_door_e, max_sound_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t slide_door_e::evd_direction = { &slide_door_e::evd_max_sound_dist, "direction", 0, &def_direction, ET_ENUM, 0x0, sizeof(int), -1, offsetof(slide_door_e, direction), -1, -1, 0, ME_INT, (void *)enum_direction };

slide_door_e::slide_door_e()
{
	sound_on_open[0] = 0;
	sound_on_close[0] = 0;
	sound_runing[0] = 0;
	open_distance = def_open_distance;
	activation = 1;
	open_speed = 20.0f;
	close_speed = 20.0f;
	powered_mode = false;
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

slide_door_e::~slide_door_e()
{
}

evalue_def_t *slide_door_e::get_evalue_root()
{
	return &evd_direction;
}

const char *slide_door_e::get_classname()
{
	return "slide_door";
}

// Moves the door to a part of the way between the closed and the open position. The helper is ours.
static inline void slide(slide_door_e *door, vec3_t &pos, float part)
{
	vec3_t delta;
	pos.lerp(door->closed_pos, door->open_pos, part);
	delta.subm(pos, door->mass.r_position);
	mult_vector_matrix(&delta, &delta, &door->mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	door->set_delta(delta);
	door->set_transforms_dirty();
}
// Sounds of the door. The macros and their names are ours; that both were statements in a loop which runs once is shown by the
// register of the constant -1 in handler: only then every "if (sound)" has a block of its own in front of the code behind it.
#define PLAY_SOUND(sound) \
	do { \
		if (sound) { \
			snd_play(sound); \
			snd_position(sound, sound_pos); \
		} \
	} while (0)
#define STOP_SOUND(sound) \
	do { \
		if (sound) \
			snd_stop(sound); \
	} while (0)

void slide_door_e::handler()
{
	vec3_t pos;
	float time = server->loc_tdelta;
	float part;
	class_145ea0::handler();
	if (locked.value)
		return;
	if (powered_mode) {
		if (open_scale.value) {
			if (last_scale != open_scale.value) {
				last_scale = open_scale.value;
				if (!running.value) {
					running.send(sid, uid, 1);
					closed.send(sid, uid, 0);
					opened.send(sid, uid, 0);
					PLAY_SOUND(running_sound);
				}
			} else if (running.value == 1) {
				move = -1;
				running.send(sid, uid, 0);
				opened.send(sid, uid, 1);
				closed.send(sid, uid, 0);
				move_time = 0;
				STOP_SOUND(running_sound);
				PLAY_SOUND(open_sound);
				return;
			}
			part = (float)open_scale.value;
			slide(this, pos, part);
		} else if (running.value == 1) {
			move = -1;
			running.send(sid, uid, 0);
			opened.send(sid, uid, 0);
			closed.send(sid, uid, 1);
			move_time = 0;
			STOP_SOUND(running_sound);
			PLAY_SOUND(close_sound);
		}
		return;
	}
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
	if (move == -1 && auto_close_delay != 0.0f && opened.value) {
		move_time += time;
		if (move_time >= auto_close_delay) {
			move = 0;
			move_time = 0;
		}
	}
	if (move == 0) {
		if (!running.value) {
			running.send(sid, uid, 1);
			closed.send(sid, uid, 0);
			opened.send(sid, uid, 0);
			PLAY_SOUND(running_sound);
		}
		move_time += time;
		if (open_distance < 0.0) {
			part = (-open_distance - move_time * close_speed) / open_distance;
			if (part > 0.0) {
				move = -1;
				running.send(sid, uid, 0);
				opened.send(sid, uid, 0);
				closed.send(sid, uid, 1);
				move_time = 0;
				STOP_SOUND(running_sound);
				PLAY_SOUND(close_sound);
				return;
			}
		} else {
			part = (open_distance - move_time * close_speed) / open_distance;
			if (part < 0.0) {
				move = -1;
				running.send(sid, uid, 0);
				opened.send(sid, uid, 0);
				closed.send(sid, uid, 1);
				move_time = 0;
				STOP_SOUND(running_sound);
				PLAY_SOUND(close_sound);
				return;
			}
		}
		slide(this, pos, part);
	}
	if (move == 1) {
		if (!running.value) {
			running.send(sid, uid, 1);
			closed.send(sid, uid, 0);
			opened.send(sid, uid, 0);
			PLAY_SOUND(running_sound);
		}
		move_time += time;
		float opened_part = (move_time * open_speed) / open_distance;
		if (opened_part > 1.0) {
			move = -1;
			running.send(sid, uid, 0);
			opened.send(sid, uid, 1);
			closed.send(sid, uid, 0);
			move_time = 0;
			STOP_SOUND(running_sound);
			PLAY_SOUND(open_sound);
			return;
		}
		if (opened_part < -1.0) {
			move = -1;
			running.send(sid, uid, 0);
			opened.send(sid, uid, 1);
			closed.send(sid, uid, 0);
			move_time = 0;
			STOP_SOUND(running_sound);
			PLAY_SOUND(open_sound);
			return;
		}
		slide(this, pos, opened_part);
	}
}

void slide_door_e::init()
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
	open_pos.mulm(axis, open_distance);
	closed_pos = mass.r_position;
	open_pos += mass.r_position;
	if (start_open) {
		opened.value = 1;
		closed.value = 0;
		mass.r_position = open_pos;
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
void slide_door_e::draw(const vec3_t &pos)
{
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	map_e::vf_106(pos);
	rend_pop();
}

void slide_door_e::use(entity_t *user)
{
	if (activation == 1 && !locked.value) {
		if (opened.value) {
			close.send(sid, uid, 1);
		} else if (closed.value) {
			open.send(sid, uid, 1);
		}
	}
}

void slide_door_e::touch(colldesc_t *desc)
{
	if (activation == 2 && !locked.value) {
		if (opened.value) {
			close.send(sid, uid, 1);
		} else if (closed.value) {
			open.send(sid, uid, 1);
		}
	}
}

void slide_door_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
}

void slide_door_e::system()
{
	if (pending_signal == SIG_term) {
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

void slide_door_e::store_user_state(void *file)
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
	value = start_open;
	vfs_write(file, &value, 1);
	value = powered_mode;
	vfs_write(file, &value, 1);
	value = activation;
	vfs_write(file, &value, 1);
	vfs_write(file, &open_distance, 4);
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
	vfs_write(file, &open_pos, 12);
	vfs_write(file, &closed_pos, 12);
	vfs_write(file, &sound_pos, 12);
	vfs_write(file, &mass.r_position, 12);
	vfs_write(file, &mass.c_rotation, 12);
	vfs_write(file, &mass.physics, 1);
}

void slide_door_e::restore_user_state(void *file)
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
	start_open = value;
	vfs_read(file, &value, 1);
	powered_mode = value;
	vfs_read(file, &value, 1);
	activation = value;
	vfs_read(file, &open_distance, 4);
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
	vfs_read(file, &open_pos, 12);
	vfs_read(file, &closed_pos, 12);
	vfs_read(file, &sound_pos, 12);
	vfs_read(file, &mass.r_position, 12);
	vfs_read(file, &mass.c_rotation, 12);
	vfs_read(file, &mass.physics, 1);
}
