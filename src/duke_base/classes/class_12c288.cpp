// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_12c288.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include <math.h>
#include "game/gen/class_138490.h"

class_12c288::class_12c288()
{
	gravity_disabled = true;
	field_eec = true;
	rotation.set(0.0f, 0.0f, 0.0f);
}

class_12c288::~class_12c288()
{
}

void class_12c288::vf_148()
{
	bool send = sent_anim != anim || flags.resend;
	class_12b838::vf_148();
	if (send)
		net_send(&rotation, sizeof(rotation), true);
}

bool class_12c288::vf_181(const vec3_t *point)
{
	if (flags.arrived) {
		flags.arrived = false;
		return true;
	}
	if (!point)
		point = &destination;
	if (point->dist_squared(get_world_pos()) < 1.0f)
		return true;
	return false;
}

void class_12c288::vf_182(const vec3_t &point)
{
	destination = point;
	if (field_b1c && field_b20)
		field_b20->vf_123(&destination);
	flags.arrived = false;
	flags.moving = true;
	vec3_t delta = destination - mass.r_position;
	vec3_t direction = delta;
	if (delta.length_squared() > 0.0001) {
		if ((monst_type == 9 && !flags.turn_clear) || vf_158(destination) || vf_159(destination)) {
			vec3_normalize_fast(&direction, direction);
			cartes_2_ypr(&rotation, direction);
			if (field_eec) {
				if ((float)fabs(direction[0]) >= 0.01f || (float)fabs(direction[2]) >= 0.01f) {
					mass.c_rotation.set(0.0f, 0.0f, 0.0f);
					mass.c_rotation[1] = rotation[1];
				}
			} else {
				if ((float)fabs(direction[0]) >= 0.01f || (float)fabs(direction[2]) >= 0.01f)
					mass.c_rotation = rotation;
			}
			set_transforms_dirty();
		} else if (flags.turn_clear && anim != 13 && anim != 14 && state != 12 && state != 13) {
			if (!flags.alert && anim != 16 && anim != 6 && anim != 7)
				state = 12;
			else
				state = 13;
		} else {
			flags.moving = false;
			flags.arrived = true;
		}
		field_c38 = 0.0f;
		velocity.set(0.0f, 0.0f, 0.0f);
	} else {
		flags.moving = false;
		flags.arrived = true;
	}
	flags.resend = true;
}

void class_12c288::vf_183(float speed)
{
	velocity[0] = 0.0f;
	velocity[1] = 0.0f;
	velocity[2] = speed;
	velocity.rotate(rotation);
}

void class_12c288::vf_214(float speed)
{
	velocity.set(0.0f, speed, 0.0f);
}

void class_12c288::vf_215(float forward, float up)
{
	velocity[0] = 0.0f;
	velocity[1] = 0.0f;
	velocity[2] = forward;
	velocity.rotate(mass.c_rotation);
	velocity[1] = up;
}

vec3_t class_12c288::vf_184(int index)
{
	vec3_t position;
	if (specify_path) {
		if (index == -1) {
			if (path_index + path_step == path_point_count || path_index + path_step < 0)
				path_step = -path_step;
			path_index += path_step;
		} else {
			path_index = index;
		}
		position = path_point[path_index];
	} else {
		float sign = (rand() & 1) ? 1.0f : -1.0f;
		position[0] = position[2] = (rand() & 511) * sign + home[0];
		position[1] = (rand() & 63) + home[1];
		if (field_b1c && field_b20)
			field_b20->vf_123(&position);
	}
	return position;
}

void class_12c288::vf_155()
{
	ypr_2_cartes(&rotation, mass.c_rotation);
	rotation[0] *= -1.0f;
	rotation[2] *= -1.0f;
	cartes_2_ypr(&rotation, rotation);
	mass.c_rotation = rotation;
	if (vf_181(0)) {
		if (flags.alert)
			state = 3;
		else
			state = 1;
	} else {
		vf_182(destination);
		if (flags.alert)
			state = 6;
		else
			state = 5;
	}
	field_b44 = mass.c_rotation;
	set_transforms_dirty();
}

void class_12c288::store_user_state(void *file)
{
	int version = 1;
	vfs_write(file, &version, 4);
	vfs_write(file, &rotation, 12);
	class_12b838::store_user_state(file);
}

void class_12c288::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &rotation, 12);
	class_12b838::restore_user_state(file);
}

void class_12c288::vf_106(unsigned char message)
{
	class_12b838::vf_106(message);
	if (message == 0x81)
		net_receive(&rotation, sizeof(rotation));
}
