// Common part of the sys/*.dll plugins. File name: ours.
#ifndef PLUGIN_H
#define PLUGIN_H
#include "plugins/basedefs.h"
#include "p3/p3_process.h"
#include "p3/if_process.h"
#include "p3/if_mm.h"

// The loader glue in *_if.cpp; the argument is the module handle of the host.
void bind_if_init(void *);
void cmd_if_init(void *);
void core_if_init(void *);
void hw_if_init(void *);
void inp_if_init(void *);
void material_if_init(void *);
void mem_if_init(void *);
void messages_if_init(void *);
void r_if_init(void *);
void script_if_init(void *);
void snd_if_init(void *);
void spawn_if_init(void *);
void sys_if_init(void *);
void vfs_if_init(void *);
void vprocess_if_init(void *);
void wm_if_init(void *);

#endif
