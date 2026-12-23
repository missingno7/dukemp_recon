

// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/ai_server.h"
#include "game/gen/class_136e40.h"
#include "game/gen/game_module_t.h"

class_136e40::class_136e40()
{
	field_a64 = 1;
	type_user |= 1;
}

class_136e40::~class_136e40()
{
	class_136e40::vf_110();
}
void class_136e40::vf_108(unsigned char type, unsigned int limit)
{
	ai_server_t *ai = game_module->sub_e6cf0(server);
	if (ai)
		ai->set_limit(type, limit);
}

void class_136e40::vf_109(double time, unsigned char type)
{
	ai_server_t *ai = game_module->sub_e6cf0(server);
	if (ai)
		ai->add_request(this, time, type);
}


void class_136e40::vf_110()
{
	ai_server_t *ai = game_module->sub_e6cf0(server);
	if (ai)
		ai->remove_requests(this);
}
