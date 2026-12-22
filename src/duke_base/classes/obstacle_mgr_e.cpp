// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/obstacle_mgr_e.h"
#include <stdlib.h>
#include "game/gen/utility_track_e.h"
#include "game/gen/obstacle_e.h"
#include "game/gen/breakable_obstacle_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_obstacle_mgr = "obstacle_mgr";

static const float def_interval_min = 10.0f;
static const float def_interval_max = 10.0f;
static const bool def_use_next_track = true;
static const bool def_use_track_speed = false;
static const bool def_use_track_orient = false;

evalue_def_t obstacle_mgr_e::evd_interval_min = { &object_e::evd_useable, "interval_min", 0, &def_interval_min, ET_REAL, 0x0, 4, -1, offsetof(obstacle_mgr_e, interval_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t obstacle_mgr_e::evd_interval_max = { &obstacle_mgr_e::evd_interval_min, "interval_max", 0, &def_interval_max, ET_REAL, 0x0, 4, -1, offsetof(obstacle_mgr_e, interval_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_next_track = { &obstacle_mgr_e::evd_interval_max, "use_next_track", 0, &def_use_next_track, ET_BOOL, 0x0, 1, -1, offsetof(obstacle_mgr_e, use_next_track), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_track_speed = { &obstacle_mgr_e::evd_use_next_track, "use_track_speed", 0, &def_use_track_speed, ET_BOOL, 0x0, 1, -1, offsetof(obstacle_mgr_e, use_track_speed), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_use_track_orient = { &obstacle_mgr_e::evd_use_track_speed, "use_track_orient", 0, &def_use_track_orient, ET_BOOL, 0x0, 1, -1, offsetof(obstacle_mgr_e, use_track_orient), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t obstacle_mgr_e::evd_track_name = { &obstacle_mgr_e::evd_use_track_orient, "track_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(obstacle_mgr_e, track_name), -1, -1, 0, ME_STRING, 0 };

void obstacle_mgr_e::vf_94(object_e *obstacle)
{
	moving.remove_ptr_try(obstacle);
}

obstacle_mgr_e::obstacle_mgr_e()
{
	interval = 0.0f;
	random_interval = true;
	interval_min = def_interval_min;
	interval_max = def_interval_max;
	use_next_track = def_use_next_track;
	use_track_speed = def_use_track_speed;
	use_track_orient = def_use_track_orient;
	track = 0;
	track_name[0] = 0;
	force.assign(PA_input);
	force.set_type(PT_logical);
	regp(&force, "force");
	last_time = 0.0f;
	field_e90 = 0;
	obstacles.init_mm(32, &obstacles_mm);
	moving.init_mm(32, &moving_mm);
	s_role = NET_authority;
	c_role = NET_simulated;
}

obstacle_mgr_e::~obstacle_mgr_e()
{
}

void obstacle_mgr_e::init()
{
	object_e::init();
	track_flags = 0x10;
	if (use_next_track)
		track_flags |= 0x80;
	if (use_track_speed)
		track_flags |= 0x20;
	if (use_track_orient)
		track_flags |= 0x40;
	if (interval_max - interval_min < 1.0f) {
		random_interval = false;
		interval = interval_max;
	}
	force.reset();
	force.value = 0;
	if (!track) {
		spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, track_name);
		track = (utility_track_e *)spawn_search_get();
		spawn_search_stop();
	}
}

void obstacle_mgr_e::destroy()
{
	while (obstacles.get_count())
		obstacles.remove_first();
	while (moving.get_count())
		moving.remove_first();
	entity_t::destroy();
}

void obstacle_mgr_e::store_user_state(void *a1)
{
	int version = 1;
	int end = -2;
	int id = field_e90 ? field_e90->uid : -1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &version, 4);
	vfs_write(a1, &id, 4);
	vfs_write(a1, &random_interval, 1);
	vfs_write(a1, &track_flags, 4);
	vfs_write(a1, &interval, 4);
	float now = (float)server->loc_time;
	float elapsed = now - last_time;
	vfs_write(a1, &elapsed, 4);
	for (vptrlist_t::node_t *n = moving.get_first(); n; n = n->next)
		vfs_write(a1, &((entity_t *)n->ptr)->uid, 4);
	vfs_write(a1, &end, 4);
}

void obstacle_mgr_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	int version, id, obstacle_id;
	float elapsed;
	vfs_read(a1, &version, 4);
	vfs_read(a1, &id, 4);
	vfs_read(a1, &random_interval, 1);
	vfs_read(a1, &track_flags, 4);
	vfs_read(a1, &interval, 4);
	vfs_read(a1, &elapsed, 4);
	last_time = (float)server->loc_time - elapsed;
	if (id > -1) {
		spawn_search("s=%d?u=%d?t=%d", sid, id, 1);
		field_e90 = spawn_search_get();
		spawn_search_stop();
	}
	vfs_read(a1, &obstacle_id, 4);
	while (obstacle_id != -2) {
		spawn_search("s=%d?u=%d?t=%d", sid, obstacle_id, 1);
		entity_t *obstacle = spawn_search_get();
		if (obstacle) {
			if ((obstacle->type & 0x200000) && (obstacle->type_user & 0x4000))
				((breakable_obstacle_e *)obstacle)->track = track;
			else
				((obstacle_e *)obstacle)->track = track;
			moving.append(obstacle);
			obstacles.remove_ptr_try(obstacle);
		}
		spawn_search_stop();
		vfs_read(a1, &obstacle_id, 4);
	}
}
