// Calls of the host for devices and the parts of the sound system. A header of its own: in game_dll.obj these pointers are declared later than those of if_snd.h (order of equal hashes in .bss). File name ours.
#ifndef IF_SND2_H
#define IF_SND2_H
#include "p3_types.h"

P3_IF_UNPROVEN(snd_device_select);  // at least 1 argument words (callee)
P3_IF(int, snd_device_count, ());
P3_IF(snd_device_t *, snd_device_get, (int));
P3_IF_UNPROVEN(snd_eval_devicestring);  // at least 1 argument words (callee)
P3_IF(void, snd_device_info, ());
P3_IF_UNPROVEN(snd_sys_apply);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_check_playlist);  // at least 0 argument words (callee)
P3_IF(void, snd_sys_fill_sounds, ());
P3_IF(int, snd_sys_get_hw_type, ());
P3_IF(vdatalist_t *, snd_sys_get_play_list, ());
P3_IF(c_item_ops *, snd_sys_get_sound_ops, ());
P3_IF(void, snd_sys_remove_sounds, ());

#endif
