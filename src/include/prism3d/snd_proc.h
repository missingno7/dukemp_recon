#ifndef SND_PROC_H
#define SND_PROC_H
#include "prism3d/prism3d.h"
#include "p3/p3_process.h"
#include "p3/p3_memory.h"

// Keeps the list of playing sounds up to date and closes the device at the end. Its own name for itself is "__snd_proc";
// the class name is ours.
class snd_proc_t : public vprocess_t {
public:
	snd_proc_t();
	virtual void handler();
	virtual void system();
};

void snd_sys_init();
void snd_sys_shutdown();  // names ours
P3_EXPORT void snd_sys_check_playlist();
P3_EXPORT c_item_ops *snd_sys_get_sound_ops();

#endif
