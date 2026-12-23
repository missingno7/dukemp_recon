// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/bobber_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_bobber = "bobber";

static const float def_frequency = 1.0f;
static const float def_amplitude = 10.0f;
static const float def_phase = 0.0f;
static const bool def_start_active = true;
static const bool def_outside_lit = true;

evalue_def_t bobber_e::evd_frequency = { class_145ea0::last_evalue_def(), "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(bobber_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_amplitude = { &bobber_e::evd_frequency, "amplitude", 0, &def_amplitude, ET_REAL, 0x0, 4, -1, offsetof(bobber_e, amplitude), -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_phase = { &bobber_e::evd_amplitude, "phase", 0, &def_phase, ET_REAL, 0x0, 4, -1, offsetof(bobber_e, phase), -1, -1, 0, ME_REAL, 0 };
evalue_def_t bobber_e::evd_start_active = { &bobber_e::evd_phase, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(bobber_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t bobber_e::evd_outside_lit = { &bobber_e::evd_start_active, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(bobber_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

bobber_e::bobber_e()
{
	type |= 0x200000;
	frequency = def_frequency;
	amplitude = def_amplitude;
	start_active = true;
	outside_lit = true;
	phase = rand() % 10000 * 0.001f;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	mass.physics = true;
}

bobber_e::~bobber_e()
{
}

void bobber_e::init()
{
	map_e::init();
	start_position = mass.r_position;
	start_rotation = mass.c_rotation;
	active.receive(sid, uid, start_active);
}

void bobber_e::draw(const vec3_t &camera)
{
	axial_t axial;
	update_transforms();
	axial = mass.axial;
	axial.rotate(mass.c_rotation);
	rend_push_mult(&axial.matrix, &axial.inverse);
	vf_106(camera);
	rend_pop();
}

void bobber_e::handler()
{
	float time = (float)server->loc_time;
	if (active.value) {
		float wave[2];
		wave[0] = (float)sin((time + phase) * frequency);
		wave[1] = (float)cos((phase * phase + time) * frequency * 1.75f);
		wave[0] *= amplitude;
		wave[1] *= amplitude * 0.25f;
		mass.r_position = start_position + vec3_t(0.0f, wave[0], 0.0f);
		mass.c_rotation = start_rotation + vec3_t(wave[1], 0.0f, wave[1]);
		set_transforms_dirty();
	}
}
