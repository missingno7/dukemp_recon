#ifndef IF_CORE_H
#define IF_CORE_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(struct HWND__ *, core_create_context_window, ());
P3_IF(struct HWND__ *, core_create_context_gwindow, ());
P3_IF(void, core_destroy_context_gwindow, (struct HWND__ *));

#endif
