// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_132820.h"
#include "p3/if_ci.h"
#include <float.h>
#include "game/gen/game_module_t.h"

int class_132820::vf_146()
{
	return -4194112;
}

static const double FOREVER = FLT_MAX;	// name ours; an object in the read-only data of the original

void class_132820::init()
{
	pickup_desc_t *v1 = vf_143();
	class_137378::init();
	if (v1) {
		set_model_skin(v1->model, v1->skin);
		if (model_inst && v1->animation[0] && (field_cb4 & 8)) {
			field_cc0 = skmod_load_animation(v1->animation);
			if (field_cc0) {
				skmod_anim_t *v2 = skmod_add_animation(model_inst, field_cc0);
				if (v2) {
					skmod_set_anim_parm(model_inst, v2, 3, FOREVER);
					skmod_release_anim(model_inst, v2);
				}
			}
		}
	}
	field_be4.send(sid, uid, 0);
	field_cc4 = mm_precache("shaders/particles/pwrup_respawn.shd");
	field_cd4 = snd_new("sounds/e01/powerups/respawn_fade.ogg", 1, server);
	field_cd8 = snd_new("sounds/e01/powerups/respawn.ogg", 1, server);
	if (model_inst)
		vf_148();
	else
		vf_149();
}

void class_132820::destroy()
{
	vf_143();
	class_137378::destroy();
	if (field_cdc) {
		ci_dec_refs(field_cdc);
	}
	if (field_cc4) {
		ci_dec_refs(field_cc4);
	}
	if (field_cd4) {
		snd_delete(field_cd4);
	}
	if (field_cd8) {
		snd_delete(field_cd8);
	}
	if (field_cc0) {
		skmod_unload_animation(field_cc0);
	}
}

void class_132820::vf_149()
{
	field_cb8 = 0.0f;
	mass.physics = 0;
	mass.coll_matcher.reset_rules(false);
	draw_enabled = false;
	field_b7c.send(sid, uid, 0);
	if (!(field_cb4 & 16)) {
		field_d10 = 1;
	}
}
