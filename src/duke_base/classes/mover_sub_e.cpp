// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/mover_sub_e.h"
#include "game/game_types.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <windows.h>

const char *classname_mover_sub = "mover_sub";

static const int def_type = 1;
static const bool def_play_way_sounds = false;
static const bool def_precede = false;
static const float def_min_dist = 128.0f;
static const float def_max_dist = 512.0f;
static const int def_damage = 0;
static const int def_damage_type = 1;
static const int def_when_blocked = 2;
static const bool def_always_collide = false;
static const bool def_no_grab = false;
static const char *enum_type[] = { "Independent", (const char *)0, "Synchronized", (const char *)1, 0 };
static const char *enum_damage_type[] = { "Impact Only", (const char *)0, "Any Contact", (const char *)1, 0 };
static const char *enum_when_blocked[] = { "Kill", (const char *)0, "Reverse", (const char *)1, "Wait", (const char *)2, 0 };

evalue_def_t mover_sub_e::evd_parent = { &mover_e::evd_start_running, "parent", 0, 0, ET_STRING, 0x0, 4, -1, offsetof(mover_sub_e, parent), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t mover_sub_e::evd_type = { &mover_sub_e::evd_parent, "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_sub_e, type), -1, -1, 0, ME_INT, (void *)enum_type };
evalue_def_t mover_sub_e::evd_play_way_sounds = { &mover_sub_e::evd_type, "play_way_sounds", 0, &def_play_way_sounds, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, play_way_sounds), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_precede = { &mover_sub_e::evd_play_way_sounds, "precede", 0, &def_precede, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, precede), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_stop_sound = { &mover_sub_e::evd_precede, "stop_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_e, stop_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_run_sound = { &mover_sub_e::evd_stop_sound, "run_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_e, run_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_start_sound = { &mover_sub_e::evd_run_sound, "start_sound", 0, "", ET_SOUND, 0x0, 64, -1, offsetof(mover_sub_e, start_sound), -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_e::evd_min_dist = { &mover_sub_e::evd_start_sound, "min_dist", 0, &def_min_dist, ET_REAL, 0x10, 4, -1, offsetof(mover_sub_e, min_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_sub_e::evd_max_dist = { &mover_sub_e::evd_min_dist, "max_dist", 0, &def_max_dist, ET_REAL, 0x10, 4, -1, offsetof(mover_sub_e, max_dist), -1, -1, 0, ME_REAL, 0 };
evalue_def_t mover_sub_e::evd_always_collide = { &mover_sub_e::evd_max_dist, "always_collide", 0, &def_always_collide, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, always_collide), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_no_grab = { &mover_sub_e::evd_always_collide, "no_grab", 0, &def_no_grab, ET_BOOL, 0x0, 1, -1, offsetof(mover_sub_e, no_grab), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t mover_sub_e::evd_damage = { &mover_sub_e::evd_no_grab, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, offsetof(mover_sub_e, damage_), -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_sub_e::evd_damage_type = { &mover_sub_e::evd_damage, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_sub_e, damage_type), -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t mover_sub_e::evd_when_blocked = { &mover_sub_e::evd_damage_type, "when_blocked", 0, &def_when_blocked, ET_ENUM, 0x0, sizeof(int), -1, offsetof(mover_sub_e, when_blocked), -1, -1, 0, ME_INT, (void *)enum_when_blocked };

mover_sub_e::mover_sub_e()
{
	type_user |= 16;
	parent.set("");
	play_way_sounds = false;
	precede = false;
	always_collide = false;
	no_grab = false;
	field_fa0 = 0;
	field_fa4 = false;
	field_fa5 = false;
	field_fa6 = false;
	type = 1;
}

mover_sub_e::~mover_sub_e()
{
}

void mover_sub_e::pre_init()
{
	mover_e *chain[256];
	memset(chain, 0, sizeof(chain));
	spawn_search("s=%d?n=%s", sid, parent.get_text());
	entity_t *entity = spawn_search_get();
	if (entity && entity->type & 0x200000 && entity->type_user & 8)
		path = (mover_e *)entity;
	spawn_search_stop();
	mover_e *mover = path;
	int count = -1;
	mover_e **link = chain;
	while (count + 1 < 256 && mover && mover->type_user & 0x10) {
		count++;
		*link++ = mover;
		spawn_search("s=%d?n=%s", sid, ((mover_sub_e *)mover)->parent.get_text());
		mover_e *next = (mover_e *)spawn_search_get();
		if (next) {
			if (next->type & 0x200000 && next->type_user & 8) {
				for (int j = 0; j < count && j < 256; j++) {
					if (chain[j] == next)
						next = 0;
				}
				mover = next;
				mass.coll_matcher.deny_ptr(next);
				mass.stop_matcher.deny_ptr(next);
				next->mass.coll_matcher.deny_ptr(this);
				next->mass.stop_matcher.deny_ptr(this);
			}
		} else {
			mover = 0;
		}
		spawn_search_stop();
	}
	if (mover) {
		path = mover;
		speed = mover->speed;
		path_type = mover->path_type;
		if (type == 1)
			orientation = mover->orientation;
		movement = mover->movement;
		start_direction = mover->start_direction;
		mass.coll_matcher.deny_ptr(mover);
		mass.stop_matcher.deny_ptr(mover);
		mover->mass.coll_matcher.deny_ptr(this);
		mover->mass.stop_matcher.deny_ptr(this);
		field_fa0 = vf_122();
	}
	mover_adv_e::pre_init();
}

void mover_sub_e::init()
{
	object_e::init();
	if (type == 1) {
		path->ramp = 1.0f;
		vf_110();
		path->ramp = 0.0f;
	}
}

float mover_sub_e::vf_122()
{
	float distance = field_fa0;
	if (distance == 0.0f && !field_fa4) {
		field_fa4 = true;
		spawn_search("s=%d?n=%s", sid, parent.get_text());
		mover_sub_e *mover = (mover_sub_e *)spawn_search_get();
		spawn_search_stop();
		if (mover && mover->entity_t::type & 0x200000 && mover->type_user & 8) {
			if (mover->type_user & 0x10) {
				distance = mover->mass.r_position.dist(mass.r_position) + mover->vf_122();
			} else {
				// the plain distance; the bytes show this order of the squares, the way it is written is ours
				float squared = (mover->mass.r_position[2] - mass.r_position[2]) * (mover->mass.r_position[2] - mass.r_position[2]);
				squared += (mover->mass.r_position[0] - mass.r_position[0]) * (mover->mass.r_position[0] - mass.r_position[0])
					+ (mover->mass.r_position[1] - mass.r_position[1]) * (mover->mass.r_position[1] - mass.r_position[1]);
				distance = (float)sqrt(squared);
			}
		}
		field_fa4 = false;
	}
	return distance;
}

void mover_sub_e::vf_108()
{
	mover_e::vf_108();
	if (type == 1)
		active.receive(sid, uid, path->active.value);
}

bool mover_sub_e::vf_110()
{
	int old_point = cur_point;
	int old_next = next_point;
	bool moved = false;
	if (path && !(path->type_user & 0x10)) {
		velocity = path->velocity;
		if (type != 0 && path != this) {
			if (path->ramp > 0.0f || field_fa5 || field_fa6) {
				field_fa5 = false;
				int parent_point = path->cur_point;
				int point = parent_point;
				int parent_next = path->next_point;
				int next = parent_next;
				float parent_distance = vf_112(parent_point, parent_next, path->move_time);
				float distance = parent_distance;
				if (path->ascending && precede) {
					distance = parent_distance + field_fa0;
					while (path->vf_115(point, next) < distance) {
						distance -= path->vf_115(point, next);
						point = next;
						vf_117(&point, &next, 1);
					}
				} else if (!path->ascending && precede) {
					distance = parent_distance - field_fa0;
					while (distance < 0.0f) {
						next = point;
						vf_117(&next, &point, 1);
						distance += vf_115(point, next);
					}
				} else if (path->ascending && !precede) {
					distance = parent_distance - field_fa0;
					while (distance < 0.0f) {
						next = point;
						vf_117(&next, &point, -1);
						distance += vf_115(point, next);
					}
				} else if (!path->ascending && !precede) {
					distance = parent_distance + field_fa0;
					while (path->vf_115(point, next) < distance) {
						distance -= path->vf_115(point, next);
						point = next;
						vf_117(&point, &next, -1);
					}
				}
				field_fa6 = false;
				if (path->movement == 2 && parent_point == point && parent_next == next && fabs(parent_distance - distance) < 0.01f && fabs(field_fa0 - path->total_length) < 0.01f) {
					if (parent_distance == 0.0f) {
						if (path->ascending)
							point = next = path->way_point_count - 1;
						else
							point = next = 0;
						distance = 0.0f;
					} else {
						field_fa6 = true;
						mass.physics = false;
					}
				}
				vf_111(point, next, distance);
				jumped = false;
				if (old_point != point || old_next != next) {
					vf_118(point);
					moved = true;
					if (path->movement == 2) {
						if ((old_next == 0 && point == path->way_point_count - 1) || (point == 0 && old_next == path->way_point_count - 1))
							jumped = true;
					}
				}
				cur_point = point;
				next_point = next;
				if (path->ramp > 0.0f)
					field_fa5 = true;
			}
		} else {
			moved = mover_e::vf_110();
		}
		return moved;
	}
	message("invalid parent! [%s]", parent.get_text());
	return false;
}

void mover_sub_e::vf_118(int point)
{
	mover_e::vf_118(point);
	if (play_way_sounds) {
		if (((mover_adv_e *)path)->way_sound_count > (unsigned int)point && ((mover_adv_e *)path)->way_sound[point][0])
			snd_play(way_elements[point]);
	}
}

void mover_sub_e::vf_121(object_e *object)
{
	float distance = path->vf_113(cur_point, next_point, way_position.dist(mass.r_position));
	if (path != this) {
		path->move_time = max(0.0f, path->move_time - distance);
		distance = vf_112(path->cur_point, path->next_point, path->move_time);
		path->vf_111(path->cur_point, path->next_point, distance);
		spawn_search("s=%d?t=%d?Y=%d", sid, 0x1000000, 0x10);
		mover_sub_e *mover;
		while ((mover = (mover_sub_e *)spawn_search_get()) != 0) {
			if (mover->path == path)
				mover->vf_110();
		}
		spawn_search_stop();
	}
}

bool mover_sub_e::edit_evalue_valid(evalue_def_t *def)
{
	const char *name = def->name;
	bool valid = false;
	if (!strcmp(name, "min_dist") || !strcmp(name, "max_dist")) {
		if (run_sound[0])
			valid = true;
		if (stop_sound[0])
			valid = true;
		if (start_sound[0])
			valid = true;
		return valid || play_way_sounds;
	}
	return mover_adv_e::edit_evalue_valid(def);
}

void mover_sub_e::draw(const vec3_t &camera)
{
	if (!field_fa6) {
		mover_adv_e::draw(camera);
	}
}

void mover_sub_e::store_user_state(void *file)
{
	int version = 1;
	mover_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_fa0, 4);
	vfs_write(file, &field_fa4, 1);
	vfs_write(file, &field_fa5, 1);
	vfs_write(file, &field_fa6, 1);
}

void mover_sub_e::restore_user_state(void *file)
{
	mover_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &field_fa0, 4);
	vfs_read(file, &field_fa4, 1);
	vfs_read(file, &field_fa5, 1);
	vfs_read(file, &field_fa6, 1);
}
