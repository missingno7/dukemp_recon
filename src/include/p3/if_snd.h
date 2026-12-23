#ifndef IF_SND_H
#define IF_SND_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(snd_element_t *, snd_new, (const char *, int, entity_proc_t *));
P3_IF_UNPROVEN(snd_new_i);  // at least 3 argument words (callee)
P3_IF(void, snd_precache, (const char *, unsigned int, c_item_t **));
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
P3_IF(void, snd_velocity, (snd_element_t *, const vec3_t &));
P3_IF(void, snd_direction, (snd_element_t *, const vec3_t &));
P3_IF(bool, snd_playing, (snd_element_t *));
P3_IF_UNPROVEN(snd_eplaying);  // 1 argument words (call sites)
P3_IF(bool, snd_dplaying, (snd_element_t *));
P3_IF(void, snd_rate, (snd_element_t *, float));
P3_IF(void, snd_distance_factor, (float));
P3_IF(void, snd_occlusion, (snd_element_t *, float));
P3_IF(void, snd_obstruction, (void *, float));  // misspelled export ?snd_obstrucion@@YAXPAXM@Z  // dead: requested by the glue, exported by no module
P3_IF(void, snd_room_type, (snd_element_t *, room_type_t));
P3_IF(bmem_manager *, snd_get_msnd_mgr, ());
P3_IF(void, snd_listener, (const vec3_t &, const matrix_t &, const vec3_t &));
P3_IF(void, snd_absorption, (float));
P3_IF(void, snd_def_mm_distances, (float, float));
P3_IF_UNPROVEN(snd_cd_play);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_stop);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_volume);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(snd_cd_playing);  // nothing known  // dead: requested by the glue, exported by no module
P3_IF(void, snd_restart, ());
P3_IF(void, snd_apply, ());
P3_IF(void, snd_set_current_tag, (entity_proc_t *));
P3_IF(void, snd_enable_tag, (entity_proc_t *, int));
P3_IF(void, snd_disable_tag, (int));
P3_IF(void, snd_set_tag, (snd_element_t *, int));
P3_IF(int, snd_get_tag, (snd_element_t *));
P3_IF(void, snd_set_stream_position, (snd_element_t *, int));
P3_IF(int, snd_get_stream_position, (snd_element_t *));
P3_IF(float, snd_get_stream_position_sec, (snd_element_t *));
P3_IF(int, snd_get_stream_length, (snd_element_t *));
P3_IF(float, snd_get_stream_length_sec, (snd_element_t *));
#ifdef P3_PROVIDER
__declspec(dllexport) void snd_obstrucion(void *, float);  // sic: exported with C++ linkage because the definition is misspelled
#endif

#endif
