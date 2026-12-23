// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/ai_server.h"
#include "game/menu_command.h"
#include "game/gen/class_136e40.h"
#include "game/gen/game_module_t.h"

void class_136e40::vf_107(double a1, unsigned char a2)
{
}

class_136e40::class_136e40()
{
	field_a64 = 1;
	type_user |= 1;
}

class_136e40::~class_136e40()
{
	class_136e40::vf_110();
}
void class_136e40::vf_108(unsigned char a1, unsigned int a2)
{
	ai_server_t *ai = game_module->sub_e6cf0(server);
	if (ai)
		ai->set_limit(a1, a2);
}

void class_136e40::vf_109(double a1, unsigned char a2)
{
	ai_server_t *ai = game_module->sub_e6cf0(server);
	if (ai)
		ai->add_request(this, a1, a2);
}


void class_136e40::vf_110()
{
	ai_server_t *ai = game_module->sub_e6cf0(server);
	if (ai)
		ai->remove_requests(this);
}
