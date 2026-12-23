// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_snd.h"
#include "p3/if_snd2.h"

extern "C" { c_item_ops * (*snd_sys_get_sound_ops)(); }
extern "C" { int (*snd_sys_get_hw_type)(); }
extern "C" { void (*snd_sys_fill_sounds)(); }
extern "C" { void (*snd_sys_remove_sounds)(); }
extern "C" { vdatalist_t * (*snd_sys_get_play_list)(); }

void snd2_if_init(void *handle)
{
	snd_sys_get_sound_ops = (c_item_ops * (*)())GetProcAddress((HMODULE)handle, "snd_sys_get_sound_ops");
	snd_sys_get_hw_type = (int (*)())GetProcAddress((HMODULE)handle, "snd_sys_get_hw_type");
	snd_sys_fill_sounds = (void (*)())GetProcAddress((HMODULE)handle, "snd_sys_fill_sounds");
	snd_sys_remove_sounds = (void (*)())GetProcAddress((HMODULE)handle, "snd_sys_remove_sounds");
	snd_sys_get_play_list = (vdatalist_t * (*)())GetProcAddress((HMODULE)handle, "snd_sys_get_play_list");
}
