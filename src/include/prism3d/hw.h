#ifndef PRISM3D_HW_H
#define PRISM3D_HW_H
// Hardware device list. Names: export table; signatures and hw_context_t: ours.
#include "prism3d/prism3d.h"
#include "p3/p3_device.h"

struct HWND__;

struct hw_context_t {
	HWND__ *main;    // the window that exists always
	HWND__ *window;
};

P3_EXPORT void hw_set_context(hw_context_t *c);
P3_EXPORT void hw_set_new_context(hw_context_t *c);
P3_EXPORT hw_context_t *hw_get_context();
P3_EXPORT void hw_device_insert(hw_device_t *d);
P3_EXPORT void hw_device_remove(hw_device_t *d);
P3_EXPORT int hw_device_count();
P3_EXPORT hw_device_t *hw_device_get(int i);
P3_EXPORT bool hw_init(hw_device_t *d);
P3_EXPORT void hw_shutdown(hw_device_t *d);
P3_EXPORT void hw_suspend(hw_device_t *d);
P3_EXPORT void hw_revive(hw_device_t *d);

void hw_frame();
void hw_suspend_all();
void hw_revive_all();

#endif
