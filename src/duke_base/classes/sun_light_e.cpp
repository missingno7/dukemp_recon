// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/sun_light_e.h"
#include "game/gen/game_module_t.h"

sun_light_e::sun_light_e()
{
	mass.light_envelope = 2;
}

int sun_light_e::edit_draw(edit_draw_command_t *a1, vec3_t *a2, edit_draw_state_t a3, const vec3_t &a4)
{
	return 0;
}

void sun_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
}

void sun_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
}
