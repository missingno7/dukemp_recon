#ifndef PRISM3D_MAIN_H
#define PRISM3D_MAIN_H
// Parts that the main program starts and stops. All names: ours.
#include "prism3d/prism3d.h"
#include "p3/p3_process.h"

struct cmd_t;

// The process "subsys" stands in the list twice: with id 0 it begins a frame, with id 1 it ends it.
class subsys_t : public vprocess_t {
public:
	subsys_t();
	virtual ~subsys_t();
	virtual void handler();
	void read_input();
};

extern subsys_t *subsys;
extern bool edit_ui;   // option -editui
extern bool no_sound;  // option -nosound

bool core_check_system();
bool core_register_window_class();
void core_register_commands();
void core_window_shutdown();
void con_init();

void client_if_init(void *handle);
void ent_init();
void ent_shutdown();
void pml_init();
void pml_shutdown();
void rend_init();
void rend_shutdown();
void rend_empty();
void rend_do_screen_capture();
void rend_pump_messages();
void rend_cache_init();
void rend_cache_shutdown();
void snd_init();

void vfs_init();
void vfs_shutdown();
int vfs_unmount_all();
bool hw_open();
void hw_stop_input();
void hw_close();

void cdl_init(int argc, char **argv);
void cmd_init();
void cmd_flush();
cmd_t *cmd_get_list();
void cvar_free_shadows();
void message_init();
void message_shutdown();
bool log_open(const char *name, bool truncate);
void log_close();
void log_enable(bool on);

#endif
