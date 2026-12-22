// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/particle_jetwash_e.h"
#include "game/gen/game_module_t.h"

const char *classname_particle_jetwash = "particle_jetwash";

particle_jetwash_e::~particle_jetwash_e()
{
}

void particle_jetwash_e::vf_95(const vec3_t &a1)
{
	if (field_a80) {
		particle_e::draw(a1);
	}
}

void particle_jetwash_e::init()
{
	particle_e::init();
}
