// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_modelview_e.h"
#include "p3/if_pmd.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_math.h"
#include "p3/if_rend.h"
#include <string.h>
#include "p3/p3_system.h"
#include "p3/p3_containers.h"
#include <stddef.h>


evalue_def_t ui_modelview_e::evd_model = { ui_view_e::last_evalue_def(), "model", 0, "", ET_PMD, 0x0, 64, -1, offsetof(ui_modelview_e, model), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_modelview_e::evd_skins = { &ui_modelview_e::evd_model, "skins", 0, "", ET_SHADER, 0x0, 64, 10, 0x224, -1, 0x4a4, 0, ME_STRING, 0 };

ui_modelview_e::ui_modelview_e()
{
	model[0] = 0;
	for (int i = 0; i < 10; i++) {
		skins[i][0] = 0;
	}
	type_user |= 0x80;
	skins_count = 0;
	field_4a8 = 0;
	field_4ac = 0;
}

ui_modelview_e::~ui_modelview_e()
{
	sub_11d350();
}

void ui_modelview_e::sub_11d350()
{
	if (field_4a8) {
		pmd_free(field_4a8);
		field_4a8 = 0;
	}
}

void ui_modelview_e::vf_85(const char *name)
{
	sub_11d350();
	evd_model.set(this, &evd_model, 0, name);
	field_4a8 = pmd_alloc(model, skins[field_4ac]);
}

evalue_def_t *ui_modelview_e::get_evalue_root()
{
	return &evd_skins;
}

const char *ui_modelview_e::get_classname()
{
	return "ui_modelview";
}

void ui_modelview_e::vf_86(int index, const char *skin)
{
	if (index < 0) {
		for (int i = 0; i < 10; i++) {
			skins[i][0] = 0;
		}
	} else {
		evd_skins.set(this, &evd_skins, index % 10, skin);
	}
}

int ui_modelview_e::vf_87(int skin)
{
	int old = field_4ac;
	field_4ac = skin;
	if (model[0]) {
		vf_85(model);
	}
	return old;
}

void ui_modelview_e::vf_84(const char *anim_name)
{
	if (field_4a8) {
		pmd_play_idx(field_4a8, pmd_find_anim_name(field_4a8, anim_name), 1);
	}
}

void ui_modelview_e::init()
{
	if (model[0]) {
		vf_85(model);
	}
}

void ui_modelview_e::vf_70()
{
	ui_view_e::vf_70();
	axial_t axis;
	if (is_visible() && field_4a8) {
		rect_t area_px;
		get_screen_coords(&area_px);
		vec3_t position(0.0f, 0.0f, 80.0f);
		vec3_t angles(0.0f, -90.0f, 0.0f);
		axis.unify();
		axis.translate(position);
		axis.rotate(angles);
		rend_push();
		rend_identity();
		rend_projection(4.0f, 4000.0f, 45.0f);
		rect_t viewport(area_px.l, area_px.r, area_px.t, area_px.b);
		rend_viewport(&viewport);
		rend_clear(2, 0);
		
		rend_mult(&axis.matrix, &axis.inverse);
		pmd_draw(field_4a8);
		rend_cache_flush();
		rend_viewport_pop();
		rend_projection_pop();
		rend_pop();
		rend_cache_flush();
	}
}

void ui_modelview_e::handler()
{
	ui_view_e::handler();
	if (field_4a8) {
		pmd_update_time(field_4a8, server->loc_tdelta);
	}
}

bool ui_modelview_e::vf_72(const char *command)
{
	bool handled = ui_view_e::vf_72(command);
	if (handled) {
		return handled;
	}
	arg_t args;
	args.separate(command, ' ', -1, true, false);
	if (args.argc == 3 && (!_stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !_stricmp(args.argv[1], "set_animation")) {
		vf_84(args.argv[2]);
		return true;
	}
	if (args.argc == 3 && (!_stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !_stricmp(args.argv[1], "set_model")) {
		vf_85(args.argv[2]);
		return true;
	}
	if (args.argc == 3 && (!_stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !_stricmp(args.argv[1], "change_skin")) {
		vf_87(v_atoi(args.argv[2]));
		return true;
	}
	if ((args.argc == 3 || args.argc == 4) && (!_stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !_stricmp(args.argv[1], "set_skin")) {
		vf_86(v_atoi(args.argv[2]), args.argv[3]);
		return true;
	}
	return false;
}
