// Sets of animations that are read from .def files (0xc53f0..0xc5e53). The file name is ours; see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/loop_forever.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>
#include "pmd/engine_inline.h"
#include "game/ai_server.h"
#include "game/anim_set.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_system.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "p3/p3_defs.h"

anim_set_t::anim_set_t()
{
	refs = 0;
	loaded = 0;
	by_id = 0;
	groups = 0;
	group_count = 0;
	id_count = 0;
}

anim_set_t::~anim_set_t()
{
}

void anim_set_t::add_ref()
{
	refs++;
}

void anim_set_t::release()
{
	refs--;
}

int anim_set_t::anim_count(int id)
{
	if (id >= 0 && id < id_count)
		return by_id[id].count;
	return 0;
}

anim_desc_t *anim_set_t::get_anim(int id, int variant)
{
	if (id >= 0 && id < id_count && variant >= 0 && variant < by_id[id].count)
		return &by_id[id].anims[variant];
	return 0;
}

anim_group_t *anim_set_t::find_transition(int from, int to)
{
	for (int i = 0; i < group_count; i++) {
		if (groups[i].id == from && groups[i].sub_id == to)
			return &groups[i];
	}
	return 0;
}

int anim_set_t::transition_count(int from, int to)
{
	for (int i = 0; i < group_count; i++) {
		if (groups[i].id == from && groups[i].sub_id == to)
			return groups[i].count;
	}
	return 0;
}

anim_desc_t *anim_set_t::transition_anim(int from, int to, int variant)
{
	for (int i = 0; i < group_count; i++) {
		if (groups[i].id == from && groups[i].sub_id == to && variant >= 0 && variant < groups[i].count)
			return &groups[i].anims[variant];
	}
	return 0;
}

// Reads the objects "anim" 0 to "high_anim" of a section.
void anim_set_t::load(const char *file, const char *section, int count)
{
	if (!loaded && count > 0) {
		if (game_module->sub_e6cf0(0))
			game_module->sub_e6cf0(0)->add_anim_set(this);
		c_item_t *item = mm_precache(file);
		if (item) {
			def_pool_t *pool = (def_pool_t *)item->get_mem_fix();
			if (pool) {
				def_obj_t *def = pool->find(section, -1);
				if (def) {
					int high = def->get_int("high_anim", -1);
					def_pool_t *children = def->get_children();
					if (children) {
						id_count = count;
						if (by_id)
							mem_sys_free(by_id);
						by_id = (anim_group_t *)mem_sys_alloc(id_count * sizeof(anim_desc_t));
						memset(by_id, 0, id_count * sizeof(anim_desc_t));
						for (int i = 0; i <= high; i++) {
							def_obj_t *anim = children->find("anim", i);
							if (anim)
								parse(anim);
						}
					}
				}
				item->unfix(1);
			}
			ci_dec_refs(item);
		}
		loaded = 1;
	}
}

void anim_set_t::unload(int anims)
{
	int i;
	if (anims) {
		for (i = 0; i < group_count; i++) {
			for (int j = 0; j < groups[i].count; j++)
				skmod_unload_animation(groups[i].anims[j].anim);
		}
		for (i = 0; i < id_count; i++) {
			for (int j = 0; j < by_id[i].count; j++)
				skmod_unload_animation(by_id[i].anims[j].anim);
		}
	}
	for (i = 0; i < group_count; i++)
		mem_sys_free(groups[i].anims);
	mem_sys_free(groups);
	for (i = 0; i < id_count; i++)
		mem_sys_free(by_id[i].anims);
	mem_sys_free(by_id);
	by_id = 0;
	groups = 0;
	group_capacity = 0;
	group_count = 0;
	id_count = 0;
	loaded = 0;
}

// The original takes the size of the wrong structure, here and in load.
void anim_set_t::grow_groups(int count)
{
	if (group_capacity < count) {
		int capacity = count + 31;
		int old_size = group_capacity * sizeof(anim_desc_t);
		int size = capacity * sizeof(anim_desc_t);
		anim_group_t *grown = (anim_group_t *)mem_sys_alloc(size);
		memcpy(grown, groups, old_size);
		memset((char *)grown + old_size, 0, size - old_size);
		mem_sys_free(groups);
		groups = grown;
		group_capacity = capacity;
	}
}


// The value with the index of the animation, else the one without an index, else the default.
#define READ_VALUE(member, key, index, value) do { \
	const char *s = def->get_value(key, index); \
	if (*s) { \
		member = (float)atof(s); \
	} else { \
		s = def->get_value(key, -1); \
		if (*s) \
			member = (float)atof(s); \
		else \
			member = value; \
	} \
} while (0)

void anim_set_t::parse(def_obj_t *def)
{
	int count = 0;
	while (strlen(def->get_value("anim", count)))
		count++;
	anim_group_t *group;
	if (strlen(def->get_value("trans_from", -1))) {
		group_count++;
		grow_groups(group_count);
		group = &groups[group_count - 1];
		group->id = -1;
	} else {
		int id = find_id(def->get_value("state", -1));
		bool valid = id >= 0 && id < id_count;
		if (!valid)
			return;
		group = &by_id[id];
		group->id = id;
	}
	group->count = count;
	const char *name = def->get_value("trans_from", -1);
	if (*name)
		group->id = find_id(name);
	name = def->get_value("trans_to", -1);
	if (*name)
		group->sub_id = find_id(name);
	else
		group->sub_id = -1;
	v_strncpy(group->class_name, def->get_value("class", -1), sizeof(group->class_name));
	v_strncpy(group->special, def->get_value("special", -1), sizeof(group->special));
	group->anims = (anim_desc_t *)mem_sys_alloc(count * sizeof(anim_desc_t));
	for (int i = 0; i < count; i++) {
		group->anims[i].anim = skmod_load_animation(def->get_value("anim", i));
		READ_VALUE(group->anims[i].priority, "priority", i, 100.0f);
		READ_VALUE(group->anims[i].speed, "speed", i, 1.0f);
		READ_VALUE(group->anims[i].weight, "weight", i, 1.0f);
		READ_VALUE(group->anims[i].ease_in, "ease_in", i, 0.0f);
		READ_VALUE(group->anims[i].ease_in_time, "ease_in_time", i, 0.1f);
		READ_VALUE(group->anims[i].ease_out, "ease_out", i, 0.0f);
		READ_VALUE(group->anims[i].ease_out_time, "ease_out_time", i, 0.1f);
		READ_VALUE(group->anims[i].loop, "loop", i, -1.0f);
		if (group->anims[i].loop == -1.0)
			group->anims[i].loop = loop_forever;
		v_strncpy(group->anims[i].class_name, def->get_value("class", i), sizeof(group->anims[i].class_name));
		v_strncpy(group->anims[i].special, def->get_value("special", i), sizeof(group->anims[i].special));
	}
}
