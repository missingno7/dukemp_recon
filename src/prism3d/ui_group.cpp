// Properties of a user interface group: the copy of the program. File name: ours.
#include <stddef.h>
#include "prism3d/ui.h"
#include "prism3d/evalue_ops.h"

static const bool def_clip = false;

evalue_def_t ui_group_e::evd_clip = { ui_view_e::last_evalue_def(), "clip", 0, &def_clip, ET_BOOL, 0x0, 1, -1, offsetof(ui_group_e, clip), -1, -1, 0, ME_BOOL, 0 };
