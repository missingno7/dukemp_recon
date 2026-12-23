// Windows drawn in the world (texts over the heads of the objects). Kept out of api.h: the slot order of 0x6a6e0 depends on the number of declarations.
#ifndef GAME_UI_WINDOW3D_H
#define GAME_UI_WINDOW3D_H
#include "game/api.h"

class ui_window_e;

P3_IF(ui_window_e *, ui_winsert3d_src, (entity_proc_t *, const char *, const char *));
P3_IF(void, ui_wremove3d, (entity_proc_t *, ui_window_e *));
P3_IF(void, ui_wdraw3d, (ui_window_e *, vec3_t, vec3_t, vec3_t, int));

#endif
