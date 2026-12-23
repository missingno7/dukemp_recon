#ifndef IF_WM_H
#define IF_WM_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(bool, wm_create, (int, void *));
P3_IF(void, wm_close, (int));
P3_IF(void, wm_show, (int));
P3_IF(void, wm_hide, (int));
P3_IF(void, wm_object, (int, object_e *));
P3_IF(entity_t *, wm_get_object, (int));  // not object_e *: 0xe8540 of duke_base needs the conversion at the call
P3_IF(void, wm_alt_object, (int, object_e *));
P3_IF(void, wm_input, (int, entity_t *));
P3_IF(entity_t *, wm_get_input, (int));
P3_IF(void, wm_profile, (int, int));
P3_IF(void, wm_close_inst, (int, object_e *));
P3_IF(void, wm_draw, ());

#endif
