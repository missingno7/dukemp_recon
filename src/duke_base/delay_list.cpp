// List of names with a time stamp. An object of its own: its header pointers stand at 0x178584, between the data of game_state.cpp and
// juke_box_e_178668.cpp, whose section is aligned to 8. File name and all names are ours.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/delay_list.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"

delay_list_t::delay_list_t()
{
	initialized = false;
}

delay_list_t::~delay_list_t()
{
	for (vptrlist_t::node_t *node = list.get_first(); node; node = list.get_next(node))
		mem_sys_free(vptrlist_t::get_ptr(node));
	list.remove_all();
}

void delay_list_t::init(float delay)
{
	if (!initialized) {
		this->delay = delay;
		list.init_mm(8, &game_module->mm);
		initialized = true;
	}
}

void delay_list_t::add(const char *name, float time)
{
	unsigned char check = game_module->sub_e7720(name);

	if (initialized) {
		entry_t *entry = (entry_t *)mem_sys_alloc(sizeof(entry_t));
		entry->time = time;
		entry->check = check;
		list.append(entry);
	}
}

void delay_list_t::remove(const char *name)
{
	unsigned char check = game_module->sub_e7720(name);

	if (initialized) {
		for (vptrlist_t::node_t *node = list.get_first(); node; node = list.get_next(node)) {
			entry_t *entry = (entry_t *)vptrlist_t::get_ptr(node);
			if (entry->check == check) {
				mem_sys_free(entry);
				list.remove_pos(node);
				return;
			}
		}
	}
}

bool delay_list_t::expired(const char *name, float time)
{
	unsigned char check = game_module->sub_e7720(name);
	float passed = 99999.0f;

	if (!initialized)
		return false;
	for (vptrlist_t::node_t *node = list.get_first(); node; node = list.get_next(node)) {
		entry_t *entry = (entry_t *)vptrlist_t::get_ptr(node);
		if (entry->check == check) {
			float t = time - entry->time;
			passed = V_MIN(passed, t);
		}
	}
	if (passed <= delay)
		return false;
	return true;
}
