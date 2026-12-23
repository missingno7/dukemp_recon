// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/platform_entity_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/actor_mover_e.h"
#include "game/map_resources.h"
#include "p3/p3_collide.h"
#include "game/api.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "pmd/engine_inline.h"
#include <stddef.h>
#include <stdlib.h>

const char *classname_platform_entity = "platform_entity";

static const float def_destroy_time = 2.0f;
static const float def_repair_time = 2.0f;
static const int def_fade_to = 0;
static const bool def_drop = true;
static const bool def_disappear = true;
static const bool def_start_active = true;
static const bool def_outside_lit = true;

evalue_def_t platform_entity_e::evd_start_active = { class_145ea0::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(platform_entity_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_destroy_time = { &platform_entity_e::evd_start_active, "destroy_time", 0, &def_destroy_time, ET_REAL, 0x0, 4, -1, offsetof(platform_entity_e, destroy_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t platform_entity_e::evd_fade_to = { &platform_entity_e::evd_destroy_time, "fade_to", 0, &def_fade_to, ET_INT, 0x0, sizeof(int), -1, offsetof(platform_entity_e, fade_to), -1, -1, 0, ME_INT, 0 };
evalue_def_t platform_entity_e::evd_drop = { &platform_entity_e::evd_fade_to, "drop", 0, &def_drop, ET_BOOL, 0x0, 1, -1, offsetof(platform_entity_e, drop_), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_disappear = { &platform_entity_e::evd_drop, "disappear", 0, &def_disappear, ET_BOOL, 0x0, 1, -1, offsetof(platform_entity_e, disappear), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t platform_entity_e::evd_repair_time = { &platform_entity_e::evd_disappear, "repair_time", 0, &def_repair_time, ET_REAL, 0x0, 4, -1, offsetof(platform_entity_e, repair_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t platform_entity_e::evd_outside_lit = { &platform_entity_e::evd_repair_time, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(platform_entity_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

platform_entity_e::platform_entity_e()
{
	type |= 0x200004;
	type_user |= 0x20;
	mass.physics = 1;
	outside_lit = true;
	shown = true;
	start_active = def_start_active;
	repair_time = def_repair_time;
	destroy_time = def_destroy_time;
	fade_to = def_fade_to;
	drop_ = def_drop;
	disappear = def_disappear;
	state = PLATFORM_WHOLE;
	state_time = 0.0;
	dropped = false;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
}

platform_entity_e::~platform_entity_e()
{
}

void platform_entity_e::destroy()
{
	map_e::destroy();
}

void platform_entity_e::init()
{
	object_e::init();
	if (destroy_time <= 0.0f)
		destroy_time = 2.0f;
	if (fade_to > 255)
		fade_to = 255;
	else if (fade_to < 0)
		fade_to = 0;
	reset();
	active.receive(sid, uid, start_active);
}

void platform_entity_e::handler()
{
	class_145ea0::handler();
	switch (state) {
	case PLATFORM_BREAKING: {
		double t = get_time() - state_time;
		if (drop_) {
			shake(__min(destroy_time, t) / destroy_time);
			if (t > destroy_time) {
				state = PLATFORM_DROPPING;
				state_time = get_time();
				mass.physics = 0;
			}
		} else {
			if (fade_to != 255)
				set_alpha((unsigned char)((1.0 - t / destroy_time) * (255 - fade_to) + fade_to));
			if (t > destroy_time) {
				state = PLATFORM_BROKEN;
				set_alpha(fade_to);
				state_time = get_time();
				mass.physics = 0;
			}
		}
		break;
	}
	case PLATFORM_DROPPING:
		drop();
		break;
	case PLATFORM_BROKEN:
		if (repair_time > 0.0f) {
			if (get_time() - state_time > repair_time) {
				if (drop_) {
					reset();
				} else if (mass.physics == 1) {
					state = PLATFORM_REPAIRING;
					state_time = get_time();
				} else {
					mass.physics = 1;
				}
			}
		}
		break;
	case PLATFORM_REPAIRING: {
		double t = get_time() - state_time;
		if (fade_to != 255)
			set_alpha((unsigned char)(t / destroy_time * (255 - fade_to) + fade_to));
		if (t > destroy_time) {
			state = PLATFORM_WHOLE;
			set_alpha(255);
		}
		break;
	}
	}
}

void platform_entity_e::update_local_transforms()
{
	if (shown) {
		object_e::update_local_transforms();
	} else {
		mass.axial.translate(mass.r_position - vec3_t(0.0f, 99999.0f, 0.0f));
	}
}

void platform_entity_e::draw(const vec3_t &pos)
{
	axial_t axial;
	if (!dropped && (!disappear || state != PLATFORM_BROKEN)) {
		shown = true;
		update_transforms();
		axial.unify();
		axial.translate(offset);
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		rend_push_mult(&axial.matrix, &axial.inverse);
		vf_106(pos);
		rend_pop();
		rend_pop();
	} else {
		shown = false;
		set_transforms_dirty();
	}
}

void platform_entity_e::touch(colldesc_t *desc)
{
	if (desc->entity->type_user & 0x100 && ((actor_mover_e *)desc->entity)->on_ground)
		start_breaking();
}

int platform_entity_e::start_breaking()
{
	if (active.value) {
		if (state == PLATFORM_WHOLE) {
			state = PLATFORM_BREAKING;
			state_time = get_time();
			return 1;
		}
		if (state == PLATFORM_BROKEN) {
			mass.physics = 0;
			state_time = get_time();
			return 1;
		}
	}
	return 0;
}

void platform_entity_e::damage(object_e *source, float amount)
{
	start_breaking();
}

void platform_entity_e::set_alpha(unsigned char alpha)
{
	if (mesh_item) {
		mesh_table_t *table = (mesh_table_t *)mesh_item->get_mem_fix();
		if (table) {
			for (unsigned int i = 0; i < table->count; i++) {
				mesh_t *mesh = table->meshes[i];
				for (unsigned int j = 0; j < mesh->vertex_count; j++) {
					((unsigned char *)&mesh->colors[j])[3] = 0;
					mesh->colors[j] |= alpha << 24;
				}
			}
			mesh_item->unfix(1);
		}
	}
}

void platform_entity_e::shake(float amount)
{
	float sign = 1.0f;
	if (rand() % 2 == 0)
		sign = -1.0f;
	float d = sign * amount * 3.0f;
	offset[1] += d;
	if (offset[1] > 5.0f || offset[1] < -5.0f) {
		d = -d;
		offset[1] += d * 2.0f;
	}
}

void platform_entity_e::drop()
{
	double t = get_time() - state_time;
	float gravity = -2500.0f;
	float time = 0.5f;
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings) {
		time = 0.5f / (settings->gravity_scale * 0.01f);
		gravity = settings->gravity_scale * -25.0f;
	}
	set_alpha((unsigned char)((1.0 - t * 2.0) * 255.0));
	velocity[1] += (float)server->loc_tdelta * gravity;
	offset[1] += (float)server->loc_tdelta * velocity[1];
	if (time <= t) {
		dropped = true;
		state = PLATFORM_BROKEN;
		state_time = get_time();
	}
}

void platform_entity_e::reset()
{
	set_alpha(255);
	offset.set(0.0f, 0.0f, 0.0f);
	velocity.set(0.0f, 0.0f, 0.0f);
	state = PLATFORM_WHOLE;
	dropped = false;
	state_time = 0.0;
	mass.physics = 1;
	shown = true;
}

void platform_entity_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &dropped, sizeof(dropped));
	vfs_write(file, &offset, sizeof(offset));
	vfs_write(file, &velocity, sizeof(velocity));
	vfs_write(file, &shown, sizeof(shown));
	vfs_write(file, &active.value, sizeof(active.value));
	float time = (float)server->loc_time - state_time;
	vfs_write(file, &time, sizeof(time));
}

void platform_entity_e::restore_user_state(void *file)
{
	int version;
	entity_t::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &dropped, sizeof(dropped));
	vfs_read(file, &offset, sizeof(offset));
	vfs_read(file, &velocity, sizeof(velocity));
	vfs_read(file, &shown, sizeof(shown));
	vfs_read(file, &active.value, sizeof(active.value));
	float time;
	vfs_read(file, &time, sizeof(time));
	state_time = get_time() - time;
}
