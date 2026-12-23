#ifndef IF_SND_H
#define IF_SND_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(snd_element_t *, snd_new, (const char *, int, entity_proc_t *));
P3_IF_UNPROVEN(snd_new_i);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(snd_precache);  // at least 2 argument words (callee)
P3_IF(void, snd_delete, (snd_element_t *));
P3_IF(void, snd_play, (snd_element_t *));
P3_IF(void, snd_pause, (snd_element_t *));
P3_IF(bool, snd_paused, (snd_element_t *));
P3_IF(void, snd_resume, (snd_element_t *));
P3_IF(void, snd_stop, (snd_element_t *));
P3_IF(void, snd_volume, (snd_element_t *, float));
P3_IF_UNPROVEN(snd_priofactor);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF(void, snd_position, (snd_element_t *, const vec3_t &));
P3_IF(void, snd_distances, (snd_element_t *, float, float));
P3_IF_UNPROVEN(snd_velocity);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_direction);  // at least 2 argument words (callee)
P3_IF(bool, snd_playing, (snd_element_t *));
P3_IF_UNPROVEN(snd_eplaying);  // 1 argument words (call sites)
P3_IF_UNPROVEN(snd_dplaying);  // at least 1 argument words (callee)
P3_IF(void, snd_rate, (snd_element_t *, float));
P3_IF(void, snd_distance_factor, (float));
P3_IF_UNPROVEN(snd_occlusion);  // at least 2 argument words (callee)
P3_IF(void, snd_obstruction, (void *, float));  // misspelled export ?snd_obstrucion@@YAXPAXM@Z  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_room_type);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_get_msnd_mgr);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_listener);  // at least 3 argument words (callee)
P3_IF_UNPROVEN(snd_absorption);  // at least 1 argument words (callee)
P3_IF(void, snd_def_mm_distances, (float, float));
P3_IF_UNPROVEN(snd_cd_play);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_stop);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_volume);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_playing);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_device_select);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_device_count);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_device_get);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_eval_devicestring);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_restart);  // at least 0 argument words (callee)
P3_IF(void, snd_apply, ());
P3_IF(void, snd_set_current_tag, (entity_proc_t *));
P3_IF(void, snd_enable_tag, (entity_proc_t *, int));
P3_IF_UNPROVEN(snd_disable_tag);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_set_tag);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_get_tag);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_set_stream_position);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(snd_get_stream_position);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_stream_position_sec);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_stream_length);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_get_stream_length_sec);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(snd_device_info);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_apply);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_check_playlist);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_fill_sounds);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_sys_get_hw_type);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_get_play_list);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(snd_sys_get_sound_ops);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(snd_sys_remove_sounds);  // at least 0 argument words (callee)
#ifdef P3_PROVIDER
__declspec(dllexport) void snd_obstrucion(void *, float);  // sic: exported with C++ linkage because the definition is misspelled
#endif

#endif
