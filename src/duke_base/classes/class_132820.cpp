// Generated from the original by tools/classgen.py; names: see the header.
#include "game/gen/class_132820.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

int class_132820::vf_146()
{
	return -4194112;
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
	field_af0 = false;
	field_b7c.send(sid, uid, 0);
	if (!(field_cb4 & 16)) {
		field_d10 = 1;
	}
}
