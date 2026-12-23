// User interface window: its property and the choice of the handler. File name: ours.
#include <stddef.h>
#include "prism3d/ui.h"
#include "prism3d/evalue_ops.h"

static bmem_manager window_mm;  // not used

evalue_def_t ui_window_e::evd_wclass = { ui_group_e::last_evalue_def(), "wclass", 0, "", ET_STRING, 0x0, 32, -1, offsetof(ui_window_e, wclass), -1, -1, 0, ME_STRING, 0 };

void ui_window_e::set_handler(const char *cls)
{
	if (handler_entity) {
		vf_80(this, UIN_DETACH, 0, 0);
		handler_entity->set_window(0);
		handler_entity->refs--;
		srv_kill((entity_proc_t *)process_get("__ui_proc"), handler_entity);
		handler_entity = 0;
	}
	if (cls) {
		handler_entity = (ui_handler_e *)srv_spawn_entity((entity_proc_t *)process_get("__ui_proc"), cls, 0);
		if (handler_entity) {
			handler_entity->refs++;
			handler_entity->set_window(this);
			vf_80(this, UIN_ATTACH, 0, 0);
		}
	}
}
