// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_loadgame_e.h"
#include "game/gen/game_module_t.h"

// One saved game of the list; size from the call of qsort at 0xa3563. Names ours.
struct save_entry_t {	// size 0x64
	char unk_0[92];
	int time;	// 0x5c: order of the list
	int unk_60;
};

// The newest game comes first.
int compare_saves(const void *a, const void *b)
{
	const save_entry_t *first = (const save_entry_t *)a;
	const save_entry_t *second = (const save_entry_t *)b;
	if (first->time < second->time)
		return 1;
	return first->time > second->time ? -1 : 0;
}

ui_hdl_loadgame_e::ui_hdl_loadgame_e()
{
	field_1d4 = 0;
	field_1d8 = 0;
	field_1dc = 0;
}

ui_hdl_loadgame_e::~ui_hdl_loadgame_e()
{
}

void ui_hdl_loadgame_e::handler()
{
	ui_handler_default_e::handler();
	sub_a3ed0(0);
}

void ui_hdl_loadgame_e::vf_70()
{
	ui_handler_default_e::vf_70();
	sub_a32f0();
}

void ui_hdl_loadgame_e::vf_69()
{
	ui_handler_default_e::vf_69();
	sub_a3640();
}
