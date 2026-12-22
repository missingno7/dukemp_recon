#ifndef IF_SND_H
#define IF_SND_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(snd_absorption);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_apply);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_cd_play);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_playing);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_stop);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_volume);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_def_mm_distances);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_delete);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_device_count);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_device_get);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_device_info);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_device_select);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_direction);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_disable_tag);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_distance_factor);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_distances);  // 3 argument words (call sites)
P3_IF_UNPROVEN(snd_dplaying);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_enable_tag);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_eplaying);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_eval_devicestring);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_msnd_mgr);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_get_stream_length);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_stream_length_sec);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_stream_position);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_stream_position_sec);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_tag);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_listener);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(snd_new);  // 3 argument words (call sites)
P3_IF_UNPROVEN(snd_new_i);  // at least 3 argument words (callee)
P3_IF(void, snd_obstruction, (void *, float));  // misspelled export ?snd_obstrucion@@YAXPAXM@Z  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_occlusion);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_pause);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_paused);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_play);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_playing);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_position);  // 2 argument words (call sites)
P3_IF_UNPROVEN(snd_precache);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_priofactor);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_rate);  // 2 argument words (call sites)
P3_IF_UNPROVEN(snd_restart);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_resume);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_room_type);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_set_current_tag);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_set_stream_position);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_set_tag);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_stop);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_sys_apply);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_check_playlist);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_fill_sounds);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_sys_get_hw_type);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_get_play_list);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_get_sound_ops);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_sys_remove_sounds);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_velocity);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_volume);  // 2 argument words (call sites)
#ifdef P3_PROVIDER
__declspec(dllexport) void snd_obstrucion(void *, float);  // sic: exported with C++ linkage because the definition is misspelled
#endif

#endif
