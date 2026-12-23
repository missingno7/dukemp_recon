// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_131598.h"
#include "game/gen/free_light_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_ci.h"

void class_131598::sub_51500(const char *a1)
{
	if (a1) {
		ci_dec_refs(mm_precache(a1));
	}
}

class_131598::class_131598()
{
	light = 0;
	light_time = 0.0f;
	light_state = 0;
}

class_131598::~class_131598()
{
}

void class_131598::destroy()
{
	class_130c50::destroy();
}

void class_131598::init()
{
	class_130c50::init();
	for (entity_base_t *child = child_list; child; child = child->next_in_context) {
		if (child->type & 0x40 && stricmp(child->name, "weaponlightflash") == 0 && strcmp("free_light", child->get_classname()) == 0) {
			light = (free_light_e *)child;
			light->activate.send(sid, uid, 0);
			light->start_on = false;
			break;
		}
	}
}

void class_131598::c_handler()
{
	class_130c50::c_handler();
	vf_145();
}

void class_131598::vf_145()
{
	if (light) {
		switch (light_state) {
		case 1:
			if (now > light_time) {
				light_time = now + 0.05f;
				light_state = 2;
				light->activate.send(sid, uid, 1);
				light->mass.r_position = light_position;
				light->set_transforms_dirty();
			}
			break;
		case 2:
			if (now > light_time) {
				light_state = 0;
				light->activate.send(sid, uid, 0);
			}
			break;
		}
	}
}

void class_131598::draw(const vec3_t &a1)
{
	actor_model_e::draw(a1);
}

void class_131598::sub_56160()
{
	int old = state;
	if (!old) {
		if (WPF_DRAWN & command) {
			if (vf_135(WPS_UNHOLSTERING)) {
				draw_enabled = true;
				state = WPS_UNHOLSTERING;
				status |= WPF_DRAWN;
			}
		}
	} else {
		if (old == WPS_UNHOLSTERING && anim_done == true) {
			state = WPS_IDLE;
		}
	}
}
