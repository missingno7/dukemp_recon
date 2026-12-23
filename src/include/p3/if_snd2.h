// Calls of the host for devices and the parts of the sound system. A header of its own: in game_dll.obj these pointers are declared later than those of if_snd.h (order of equal hashes in .bss). File name ours.
#ifndef IF_SND2_H
#define IF_SND2_H
#include "p3_types.h"

P3_IF_UNPROVEN(snd_device_select);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_device_count);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_device_get);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_eval_devicestring);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_device_info);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_apply);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_check_playlist);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_fill_sounds);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_sys_get_hw_type);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_get_play_list);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_get_sound_ops);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_sys_remove_sounds);  // at least 0 argument words (callee)

#endif
