// Base of the decals. The renderer keeps the polygons, the entity only owns them.
#define P3_API __declspec(dllexport)
#include "p3/decal_e.h"
#include "p3/if_decal.h"
#include "p3/if_srv.h"
#include "p3/p3_process.h"
#include "p3/p3_system.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>


static const unsigned int def_type_class = 0;

evalue_def_t decal_e::evd_type_class = {
	object_e::last_evalue_def(), "type_class", 0, &def_type_class, ET_UNSIGNED, 0, sizeof(unsigned int), -1, offsetof(decal_e, type_class), -1, -1, NULL,
	ME_UNSIGNED, NULL
};

const char *decal_e::get_classname()
{
	return "decal_base";
}

evalue_def_t *decal_e::get_evalue_root()
{
	return &evd_type_class;
}

decal_e::decal_e()
{
	type |= 0x4000;
	type_class = 0;
	die_time = -1.0f;
}

void decal_e::init()
{
	decal_api_request(-1);
}

void decal_e::destroy()
{
	decal_unregister(this, true);
	decal_api_release();
	object_e::destroy();
}

void decal_e::die()
{
	die_time = 3.0f;
	decal_unregister(this, false);
}

void decal_e::handler()
{
	if (die_time > 0.0f) {
		die_time -= (float)((vprocess_t *)server)->loc_tdelta;
		if (die_time <= 0.0f)
			srv_kill(server, this);
	}
}

void decal_e::set_script(const char *s)
{
	v_strncpy0(script, s, sizeof(script));
}

const char *decal_e::get_script()
{
	return script;
}

void decal_e::new_at(const colldesc_t *, void *, bool)
{
}

void decal_e::new_at_exact(const colldesc_t *, void *, bool)
{
}

bool decal_e::remove(int)
{
	return false;
}

int decal_e::remove_from(tmatcher_t *)
{
	return 0;
}
