#ifndef PRISM3D_PROCESS_H
#define PRISM3D_PROCESS_H
// Process list. Exported names: export table; the others are ours.
#include "prism3d/prism3d.h"

P3_EXPORT void process_add(vprocess_t *p, unsigned int priority, unsigned int id, void (*deallocator)(vprocess_t *));
P3_EXPORT void process_remove(vprocess_t *p);
P3_EXPORT void process_delete_all();
P3_EXPORT vprocess_t *process_get(const char *name);
P3_EXPORT vprocess_t *process_pid_get(unsigned int pid);
P3_EXPORT void process_sleep(vprocess_t *p);
P3_EXPORT void process_wakeup(vprocess_t *p);

void process_mm_init();
void process_init();
void process_set_game(const char *name);
int process_frame();
void process_run();

extern char game_path[256];

#endif
