// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/spawner_entity_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_teleffect_e.h"
#include "game/gen/class_129cd8.h"
#include "game/gen/class_138490.h"
#include "p3/p3_system.h"
#include "p3/p3_asm.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

const char *classname_spawner_entity = "spawner_entity";

static const float def_spawn_speed = 300.0f;
static const bool def_spawn_on_start = false;
static const int def_spawn_type = 0;
static const bool def_teleport = false;
static const char *enum_spawn_type[] = { "Snap Launch", (const char *)0, "Artillery", (const char *)1, "Linear", (const char *)2, "Spray (multiple)", (const char *)3, 0 };
static vec3_t def_spawn_dir(0.0f, 0.0f, 0.0f);
static vec3_t def_spawn_dest(0.0f, 0.0f, 0.0f);

evalue_def_t spawner_entity_e::evd_spawn_dir = { &object_e::evd_useable, "spawn_dir", 0, &def_spawn_dir, ET_POINT, 0x20, sizeof(vec3_t), -1, offsetof(spawner_entity_e, spawn_dir), -1, -1, 0, ME_POINT, 0 };
evalue_def_t spawner_entity_e::evd_spawn_dest = { &spawner_entity_e::evd_spawn_dir, "spawn_dest", 0, &def_spawn_dest, ET_POINT, 0x80, sizeof(vec3_t), -1, offsetof(spawner_entity_e, spawn_dest), -1, -1, 0, ME_POINT, 0 };
evalue_def_t spawner_entity_e::evd_spawn_type = { &spawner_entity_e::evd_spawn_dest, "spawn_type", 0, &def_spawn_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(spawner_entity_e, spawn_type), -1, -1, 0, ME_INT, (void *)enum_spawn_type };
evalue_def_t spawner_entity_e::evd_spawn_speed = { &spawner_entity_e::evd_spawn_type, "spawn_speed", 0, &def_spawn_speed, ET_REAL, 0x0, 4, -1, offsetof(spawner_entity_e, spawn_speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t spawner_entity_e::evd_spawn_on_start = { &spawner_entity_e::evd_spawn_speed, "spawn_on_start", 0, &def_spawn_on_start, ET_BOOL, 0x0, 1, -1, offsetof(spawner_entity_e, spawn_on_start), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t spawner_entity_e::evd_teleport = { &spawner_entity_e::evd_spawn_on_start, "teleport", 0, &def_teleport, ET_BOOL, 0x0, 1, -1, offsetof(spawner_entity_e, teleport), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t spawner_entity_e::evd_spawnscript = { &spawner_entity_e::evd_teleport, "spawnscript", 0, "", ET_FILE, 0x2, 64, 1, offsetof(spawner_entity_e, spawnscript), -1, offsetof(spawner_entity_e, spawnscript_count), 0, ME_STRING, (void *)".sc|/scripts/" };
evalue_def_t spawner_entity_e::evd_monst_spawnscr = { &spawner_entity_e::evd_spawnscript, "monst_spawnscr", 0, "", ET_FILE, 0x2, 64, 1, offsetof(spawner_entity_e, monst_spawnscr), -1, offsetof(spawner_entity_e, monst_spawnscr_count), 0, ME_STRING, (void *)".sc|/scripts/" };

spawner_entity_e::spawner_entity_e()
{
	spawn_parent = 0;
	type |= 0x200000;
	spawn_offset.set(0.0f, 0.0f, 0.0f);
	spawnscript = 0;
	spawnscript_count = 0;
	monst_spawnscr = 0;
	monst_spawnscr_count = 0;
	spawn_dir = def_spawn_dir;
	spawn_dest = def_spawn_dest;
	spawn_type = def_spawn_type;
	spawn_speed = def_spawn_speed;
	flight_time = 1.0f;
	range = 1.0f;
	spawn_on_start = def_spawn_on_start;
	teleport = def_teleport;
	track = 0;
	teleffect = 0;
	chopper = 0;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	name_count = 0;
	spawned.init_mm(4, &game_module->mm);
	s_role = NET_authority;
	c_role = NET_simulated;
}

spawner_entity_e::~spawner_entity_e()
{
}

void spawner_entity_e::init()
{
	vec3_t gravity;
	object_e::init();
	active.send(sid, uid, spawn_on_start);
	range = (mass.r_position - spawn_dest).length();
	game_module->sub_e7e00(this, &gravity);
	if (spawn_type == 1)
		flight_time = sqrt_rgh(range * 2.0f / (float)fabs(gravity[1] / mass.weight)) * 2.0f;
	else
		flight_time = __max(0.01f, range / spawn_speed);
	int i;
	for (i = 0; i < spawnscript_count; i++) {
		entity_t *entity = srv_spawn_script(server, spawnscript[i], 0);
		if (entity)
			srv_kill(server, entity);
	}
	for (i = 0; i < monst_spawnscr_count; i++) {
		entity_t *entity = srv_spawn_script(server, monst_spawnscr[i], 0);
		if (entity)
			srv_kill(server, entity);
	}
	if (teleport && !teleffect) {
		teleffect = (actor_teleffect_e *)game_module->sub_e9120(server, classname_actor_teleffect, 0);
		teleffect->init();
	}
}

void spawner_entity_e::destroy()
{
	for (vptrlist_t::node_t *node = spawned.get_first(); node; node = node->next) {
		spawned_t *info = (spawned_t *)node->ptr;
		if (info && info->entity)
			info->entity->refs--;
		mem_sys_free(info);
	}
	spawned.remove_all();
	entity_t::destroy();
}

void spawner_entity_e::s_handler()
{
	entity_t::s_handler();
	if (active.changed) {
		active.reset();
		if (active.value) {
			sub_b5f70();
		}
	}
}

void spawner_entity_e::c_handler()
{
	entity_t::c_handler();
	if (spawn_parent) {
		vec3_t offset;
		mass.r_position = spawn_parent->get_world_pos() + offset.rotatem(spawn_offset, spawn_parent->mass.c_rotation);
		set_transforms_dirty();
	}
	vf_94();
}

void spawner_entity_e::vf_94()
{
	float t = 1.0f;
	vptrlist_t::node_t *node, *next;
	for (node = spawned.get_first(); node; node = next) {
		next = node->next;
		spawned_t *info = (spawned_t *)node->ptr;
		double delta = server->loc_tdelta;
		info->time += (float)delta;
		if (info->state == 0) {
			info->entity = 0;
			if (info->uid != -1) {
				spawn_search("s=%d?t=%d?u=%d", sid, 1, info->uid);
				entity_t *entity = spawn_search_get();
				if (entity) {
					info->entity = (object_e *)entity;
					sub_b62b0(info);
				}
				spawn_search_stop();
			} else {
				message("WARNING: unable to connect to spawned entity [id:FFFFFFFF]");
			}
		} else if (info->state == 2) {
			if (teleffect && teleffect->sub_749b0()) {
				info->entity->mass.physics = true;
				sub_b6450(info);
			}
		} else {
			vec3_t pos, tangents[2], dir;
			sub_b69d0(&tangents[0], &tangents[1]);
			if (spawn_type == 1) {
				t = __min(1.0f, info->time / flight_time);
				vec3_lerp(&pos, &mass.r_position, &spawn_dest, t);
				pos[1] += t_sin_r(t * 3.14159265f) * range;
			} else if (spawn_type == 2) {
				t = __min(1.0f, info->time / flight_time);
				smooth_curve(mass.r_position, tangents[0], spawn_dest, tangents[1], t, &pos, &dir);
			}
			if (info->entity->mass.physics) {
				info->entity->set_delta(pos - info->entity->mass.r_position);
			} else {
				info->entity->mass.r_position = pos;
				info->entity->set_transforms_dirty();
			}
			if (t >= 1.0f) {
				if (info->entity->type_user & 0x10) {
					((class_137378 *)info->entity)->field_b20 = 0;
					((class_137378 *)info->entity)->field_b1c = true;
					if (spawn_type != 1 && spawn_type != 2)
						((class_137378 *)info->entity)->field_b38 = info->entity->get_world_pos();
					else
						((class_137378 *)info->entity)->field_b38 = spawn_dest;
				}
				sub_b66e0(info);
			}
		}
	}
}

void spawner_entity_e::sub_b5f70()
{
	if (server->flags & 8) {
		for (int i = 0; i < spawnscript_count; i++) {
			char entity_name[64];
			v_snprintf(entity_name, 63, "%s-spwn%03d", name, name_count++ % 1000);
			entity_t *entity = srv_spawn_script_ex(server, spawnscript[i], entity_name, NET_authority, NET_simulated);
			if (entity) {
				if (entity->type & 1) {
					object_e *object = (object_e *)entity;
					object->mass.r_position = get_world_pos();
					cartes_2_ypr(&object->mass.c_rotation, spawn_dir - get_world_pos());
					object->set_transforms_dirty();
					object->update_transforms();
				}
				if (entity->type & 2 && entity->type_user & 2)
					((actor_model_e *)entity)->draw_enabled = false;
				if (entity->type & 2 && entity->type_user & 0x20) {
					class_12b838 *monst = (class_12b838 *)entity;
					if (monst_spawnscr_count) {
						monst->set_value_size("spawnscript", monst->spawnscript_count + monst_spawnscr_count);
						// the counter of the outer loop is used here too
						for (i = 0; i < monst_spawnscr_count; i++)
							monst->set_value("spawnscript", monst->spawnscript_count - i - 1, monst_spawnscr[i]);
					}
					if (chopper && monst->monst_type == 5) {
						monst->mass.stop_matcher.reset_rules(false);
						monst->mass.coll_matcher.reset_rules(false);
					}
				}
				srv_replicate(entity->server, entity);
				if (entity->uid == -1)
					message("WARNING: no uid! [%s]", entity->name);
				net_send_u8(1, true);
				int value = entity->uid;
				net_send(&value, 4, true);
				value = i;
				net_send(&value, 4, true);
				value = rand();
				net_send(&value, 4, true);
				value = rand();
				net_send(&value, 4, true);
			}
		}
	}
}

void spawner_entity_e::net_recv_update(bool a1)
{
	unsigned char command;
	while (net_receive(&command, 1) > 0) {
		switch (command) {
		case 1:
			int uid, index, random[2];
			net_receive(&uid, 4);
			net_receive(&index, 4);
			net_receive(&random[0], 4);
			net_receive(&random[1], 4);
			spawned_t *info = (spawned_t *)mem_sys_alloc(sizeof(spawned_t));
			info->uid = uid;
			info->index = index;
			info->state = 0;
			info->random[0] = random[0];
			info->random[1] = random[1];
			info->entity = 0;
			spawned.append(info);
			break;
		}
	}
}

void spawner_entity_e::sub_b62b0(spawned_t *info)
{
	if (info->entity && info->entity->type & 2) {
		info->entity->refs++;
		info->entity->mass.r_position = get_world_pos();
		info->entity->mass.c_rotation = spawn_dir - get_world_pos();
		if (info->entity->type & 2 && (info->entity->type_user & 0x20 || info->entity->type_user & 0x1000))
			info->entity->mass.c_rotation[1] = 0.0f;
		cartes_2_ypr(&info->entity->mass.c_rotation, info->entity->mass.c_rotation);
		info->entity->set_transforms_dirty();
		if (info->entity->type & 2)
			((class_137000 *)info->entity)->vf_95();
		if (info->entity->type & 2 && info->entity->type_user & 0x20)
			((class_12b838 *)info->entity)->vf_198();
		if (teleport && teleffect && info->entity->type & 2 && info->entity->type_user & 2) {
			teleffect->mass.r_position = info->entity->get_world_pos();
			teleffect->mass.c_rotation = info->entity->mass.c_rotation;
			teleffect->sub_748a0(((actor_model_e *)info->entity)->model_inst, true);
			info->state = 2;
		} else {
			sub_b6450(info);
		}
	}
}

void spawner_entity_e::sub_b6450(spawned_t *info)
{
	vec3_t velocity;
	if (info && info->entity) {
		if (info->entity->type & 2 && info->entity->type_user & 2)
			((actor_model_e *)info->entity)->draw_enabled = true;
		if (spawn_type == 3) {
			class_137378 *object = (class_137378 *)info->entity;
			if (object->type & 2 && object->type_user & 0x10) {
				vec3_t dir;
				object->field_b1c = true;
				object->vf_140();
				velocity.set(0.0f, 750.0f, 0.0f);
				if (spawnscript_count > 1)
					velocity.rotate(vec3_t((float)info->index / spawnscript_count * 40.0f - 20.0f, 0.0f, 0.0f));
				if (object->field_b20)
					object->field_b20->vf_114(object, &dir);
				velocity.rotate_yaw(dir[1]);
				object->apply_acceleration(velocity);
			}
			sub_b66e0(info);
		} else if (spawn_type == 0) {
			velocity = spawn_dir - mass.r_position;
			velocity.normalize();
			velocity *= spawn_speed;
			if (info->entity->type & 2 && info->entity->type_user & 4)
				((actor_mover_e *)info->entity)->apply_acceleration(velocity);
			sub_b66e0(info);
		} else {
			if (info->entity->type & 2 && info->entity->type_user & 0x10)
				((class_137378 *)info->entity)->field_b1c = false;
			info->time = 0.0f;
			info->state = 1;
		}
	}
}

void spawner_entity_e::sub_b66e0(spawned_t *info)
{
	if (info && info->entity) {
		info->entity->refs--;
		if (info->entity->type & 2)
			((class_137000 *)info->entity)->vf_96();
		if (spawn_type == 3) {
			if (info->entity->type & 2 && info->entity->type_user & 4) {
				((actor_mover_e *)info->entity)->gravity_disabled = false;
				info->entity->mass.steady = false;
			}
		} else if (spawn_type == 0) {
			if (info->entity->type & 2 && info->entity->type_user & 0x10)
				((class_137378 *)info->entity)->field_b1c = true;
			if (info->entity->type & 2 && !(info->entity->type_user & 0x20))
				((actor_mover_e *)info->entity)->gravity_disabled = false;
			info->entity->mass.steady = false;
		}
		class_12b838 *monst = (class_12b838 *)info->entity;
		if (monst->type & 2 && monst->type_user & 0x20) {
			monst->home = monst->mass.r_position;
			monst->vf_182(info->entity->mass.r_position);
			monst->next_state_time = monst->get_time();
			monst->field_b71 = true;
			monst->field_b20 = 0;
			if (chopper && monst->monst_type == 5)
				((class_129cd8 *)monst)->sub_25ff0(chopper);
			spawn_search("s=%d?t=%d", sid, 2);
			object_e *other = (object_e *)spawn_search_get();
			while (other && monst->health > 0.0f) {
				if (other != monst && other->mass.physics
						&& other->get_world_pos().dist_squared(monst->get_world_pos()) < 250000.0f
						&& (other->mass.stop_matcher.validate(monst) || monst->mass.stop_matcher.validate(other))) {
					monst->mass.bbox.transform(&other->mass.axial.matrix);
					other->mass.bbox.transform(&monst->mass.axial.matrix);
					if (other->mass.bbox.intersect_trans(&monst->mass.bbox) || other->mass.bbox.overlap_trans(&monst->mass.bbox)
							|| monst->mass.bbox.intersect_trans(&other->mass.bbox) || monst->mass.bbox.overlap_trans(&other->mass.bbox))
						monst->vf_102(0, 100000.0f, vec3_t(0.0f, 0.0f, 0.0f), this, other);
				}
				other = (object_e *)spawn_search_get();
			}
			spawn_search_stop();
		}
		mem_sys_free(info);
		vptrlist_t::node_t *node = spawned.find_ptr_try(info, 0);
		if (node)
			spawned.remove_pos(node);
	}
}

void spawner_entity_e::sub_b69d0(vec3_t *start, vec3_t *end)
{
	vec3_t tangents[2], point;
	tangents[0] = spawn_dir - mass.r_position;
	point = spawn_dest + tangents[0];
	tangents[1] = point - spawn_dest;
	tangents[1].negate();
	if (start)
		*start = tangents[0];
	if (end)
		*end = tangents[1];
}

bool spawner_entity_e::edit_evalue_valid(evalue_def_t *def)
{
	if (!strcmp(def->name, "spawn_dest")) {
		if (spawn_type == 0)
			return false;
	} else if (!strcmp(def->name, "spawn_dir")) {
		if (spawn_type == 1)
			return false;
	}
	return true;
}

void spawner_entity_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (!stricmp(def->name, "spawn_dir")) {
		spawn_dir = mass.r_position + vec3_t(0.0f, 32.0f, 32.0f);
	}
}

int spawner_entity_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	int count = 0;
	if (spawn_type == 2 && (state == DSE_SELECTED || state == DSE_GHOST)) {
		vec3_t tangents[2], dir;
		sub_b69d0(&tangents[0], &tangents[1]);
		const vec3_t &dest = spawn_dest;
		const vec3_t &pos = mass.r_position;
		vec3_t *point = points;
		for (int i = 0; i <= 16; i++) {
			smooth_curve(pos, tangents[0], dest, tangents[1], i * 0.0625f, point, &dir);
			point++;
		}
		commands->type = DTE_LINE_STRIP;
		commands->offset = 0;
		commands->count = 17;
		commands->color = 0xff2000af;
		count = 1;
	}
	return count;
}

void spawner_entity_e::store_user_state(void *file)
{
	int version = 1;
	int uid = 0;
	vptrlist_t::node_t *node = spawned.get_first();
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	for (; node; node = node->next) {
		spawned_t *info = (spawned_t *)node->ptr;
		vfs_write(file, &info->uid, 4);
		vfs_write(file, &info->index, 4);
		vfs_write(file, &info->time, 4);
		vfs_write(file, &info->state, 4);
		vfs_write(file, info->random, 8);
	}
	uid = 0;
	vfs_write(file, &uid, 4);
}

void spawner_entity_e::restore_user_state(void *file)
{
	int version;
	int uid = 0;
	entity_t::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &uid, 4);
	while (uid) {
		spawned_t *info = (spawned_t *)mem_sys_alloc(sizeof(spawned_t));
		info->uid = uid;
		if (uid != -1) {
			spawn_search("s=%d?u=%d?t=%d", sid, uid, 1);
			info->entity = (object_e *)spawn_search_get();
			spawn_search_stop();
		} else {
			info->entity = 0;
		}
		vfs_read(file, &info->index, 4);
		vfs_read(file, &info->time, 4);
		vfs_read(file, &info->state, 4);
		vfs_read(file, info->random, 8);
		if (!info->entity) {
			mem_sys_free(info);
		} else {
			spawned.append(info);
			sub_b62b0(info);
		}
		vfs_read(file, &uid, 4);
	}
}
