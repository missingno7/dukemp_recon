#ifndef PRISM3D_WINDOW_H
#define PRISM3D_WINDOW_H
// Windows of the program. Names: ours, except gwindow (Hard Truck and community sources use it too).
#include "prism3d/prism3d.h"
#include "p3/p3_math.h"

struct HWND__;
struct tagPOINT;

extern HWND__ *main_hwnd;
extern HWND__ *gwindow;       // the window that is drawn into
extern rect_t win_rect;    // its client area on the screen
extern tagPOINT old_cursor_pos;   // last position of the mouse on the screen
extern int wnd_lock;

bool core_create_main_window();
void core_update_main_window();

#endif
