// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/particles_class.h"
#include "game/menu_command.h"
#include "game/gen/particles_e_140a98.h"
#include "game/gen/game_module_t.h"

const char *classname_particles_2 = "particles";	// registered name of this class; get_classname reads the copy of particles_class.h

particles_e_140a98::particles_e_140a98()
{
	type |= 0x200000;
}

particles_e_140a98::~particles_e_140a98()
{
}

// Runs the particles with the amount scaled by the detail setting, then restores the properties.
void particles_e_140a98::handler()
{
	float old_spawn_min = spawn_min;
	float old_spawn_max = spawn_max;
	float old_rate_min = rate_min;
	float old_rate_max = rate_max;
	spawn_min = (int)V_MAX(1.0f, game_module->sub_e7f40() * spawn_min);
	if (spawn_max > -1)
		spawn_max = (int)V_MAX(1.0f, game_module->sub_e7f40() * spawn_max);
	rate_min *= game_module->sub_e7f40();
	if (rate_max > -1.0f)
		rate_max *= game_module->sub_e7f40();
	particles_e::handler();
	spawn_min = (int)old_spawn_min;
	spawn_max = (int)old_spawn_max;
	rate_min = old_rate_min;
	rate_max = old_rate_max;
}
