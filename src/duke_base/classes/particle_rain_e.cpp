// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/particle_rain_e.h"
#include "game/gen/game_module_t.h"

const char *classname_particle_rain = "particle_rain";

particle_rain_e::~particle_rain_e()
{
}

void particle_rain_e::destroy()
{
	particle_e::destroy();
}

void particle_rain_e::init()
{
	particle_e::init();
}
