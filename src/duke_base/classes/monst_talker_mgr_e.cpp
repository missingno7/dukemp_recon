// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/monst_talker_mgr_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/class_12b838.h"
#include <stdlib.h>

const char *classname_monst_talker_mgr = "monst_talker_mgr";

monst_talker_mgr_e::monst_talker_mgr_e()
{
	type_user |= 0x2000000;
	first = 0;
	count = 0;
	talk_time = 0.0f;
	current = 0;
}

monst_talker_mgr_e::~monst_talker_mgr_e()
{
	remove(0, true);
}

void monst_talker_mgr_e::c_handler()
{
	class_137000::c_handler();
	if (count > 0 && (float)get_time() > talk_time) {
		monst_talker_t *talker = current;
		while (talker) {
			if (can_talk(talker))
				break;
			talker = talker->next;
		}
		if (talker) {
			current = talker->next;
			if (!current)
				current = first;
			talker->monster->sub_33d50(0.0f, 7, 0);
		}
		talk_time = get_time() + ((rand() & 3) + 4.0f);
	}
}

void monst_talker_mgr_e::add(class_12b838 *monster)
{
	monst_talker_t *talker;
	if (!first) {
		talker = (monst_talker_t *)mem_sys_alloc(sizeof(monst_talker_t));
		talker->monster = monster;
		talker->next = 0;
		first = talker;
	} else {
		monst_talker_t *last = first;
		while (last->next)
			last = last->next;
		talker = (monst_talker_t *)mem_sys_alloc(sizeof(monst_talker_t));
		last->next = talker;
		talker->monster = monster;
		talker->next = 0;
	}
	if (!current)
		current = talker;
	count++;
}

void monst_talker_mgr_e::remove(class_12b838 *monster, bool all)
{
	monst_talker_t *talker = first;
	monst_talker_t *last = 0;
	if (!talker)
		return;
	if (all) {
		while (talker) {
			last = talker;
			talker = talker->next;
			last->monster->talker_mgr = 0;
			mem_sys_free(last);
			count--;
		}
		first = 0;
		current = 0;
		return;
	}
	while (talker) {
		if (talker->monster == monster) {
			talker->monster->talker_mgr = 0;
			if (first == talker)
				first = talker->next;
			else if (last)
				last->next = talker->next;
			if (current == talker)
				current = talker->next;
			if (!current)
				current = first;
			mem_sys_free(talker);
			count--;
			return;
		}
		last = talker;
		talker = talker->next;
	}
}

// The first player must be near and must not have been noticed yet.
bool monst_talker_mgr_e::can_talk(monst_talker_t *talker)
{
	vec3_t position(0.0f, 0.0f, 0.0f);
	object_e *player = (object_e *)wm_get_object(0);
	if (player)
		position = player->get_world_pos();
	if (talker && talker->monster && !talker->monster->flags.dead && !talker->monster->flags.alert) {
		if (talker->monster->get_world_pos().dist_squared(position) < 5000.0f * 5000.0f)
			return true;
	}
	return false;
}
