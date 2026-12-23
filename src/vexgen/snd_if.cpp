// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_snd.h"
#include "p3/if_snd2.h"

extern "C" { snd_element_t * (*snd_new)(const char *, int, entity_proc_t *); }
extern "C" { void (*snd_new_i)(); }
extern "C" { void (*snd_precache)(); }
extern "C" { void (*snd_delete)(snd_element_t *); }
extern "C" { void (*snd_play)(snd_element_t *); }
extern "C" { void (*snd_pause)(snd_element_t *); }
extern "C" { bool (*snd_paused)(snd_element_t *); }
extern "C" { void (*snd_resume)(snd_element_t *); }
extern "C" { void (*snd_stop)(snd_element_t *); }
extern "C" { void (*snd_volume)(snd_element_t *, float); }
extern "C" { void (*snd_priofactor)(); }
extern "C" { void (*snd_position)(snd_element_t *, const vec3_t &); }
extern "C" { void (*snd_distances)(snd_element_t *, float, float); }
extern "C" { void (*snd_velocity)(); }
extern "C" { void (*snd_direction)(); }
extern "C" { bool (*snd_playing)(snd_element_t *); }
extern "C" { void (*snd_eplaying)(); }
extern "C" { void (*snd_dplaying)(); }
extern "C" { void (*snd_rate)(snd_element_t *, float); }
extern "C" { void (*snd_occlusion)(); }
extern "C" { void (*snd_obstruction)(void *, float); }
extern "C" { void (*snd_room_type)(); }
extern "C" { void (*snd_get_msnd_mgr)(); }
extern "C" { void (*snd_listener)(); }
extern "C" { void (*snd_absorption)(); }
extern "C" { void (*snd_distance_factor)(float); }
extern "C" { void (*snd_def_mm_distances)(float, float); }
extern "C" { void (*snd_cd_play)(); }
extern "C" { void (*snd_cd_stop)(); }
extern "C" { void (*snd_cd_volume)(); }
extern "C" { void (*snd_cd_playing)(); }
extern "C" { void (*snd_device_select)(); }
extern "C" { void (*snd_device_count)(); }
extern "C" { void (*snd_device_get)(); }
extern "C" { void (*snd_eval_devicestring)(); }
extern "C" { void (*snd_restart)(); }
extern "C" { void (*snd_apply)(); }
extern "C" { void (*snd_set_current_tag)(entity_proc_t *); }
extern "C" { void (*snd_enable_tag)(entity_proc_t *, int); }
extern "C" { void (*snd_disable_tag)(); }
extern "C" { void (*snd_set_tag)(); }
extern "C" { void (*snd_get_tag)(); }
extern "C" { void (*snd_set_stream_position)(); }
extern "C" { void (*snd_get_stream_position)(); }
extern "C" { void (*snd_get_stream_position_sec)(); }
extern "C" { void (*snd_get_stream_length)(); }
extern "C" { void (*snd_get_stream_length_sec)(); }

void snd_if_init(void *handle)
{
	snd_new = (snd_element_t * (*)(const char *, int, entity_proc_t *))GetProcAddress((HMODULE)handle, "snd_new");
	snd_new_i = (void (*)())GetProcAddress((HMODULE)handle, "snd_new_i");
	snd_precache = (void (*)())GetProcAddress((HMODULE)handle, "snd_precache");
	snd_delete = (void (*)(snd_element_t *))GetProcAddress((HMODULE)handle, "snd_delete");
	snd_play = (void (*)(snd_element_t *))GetProcAddress((HMODULE)handle, "snd_play");
	snd_pause = (void (*)(snd_element_t *))GetProcAddress((HMODULE)handle, "snd_pause");
	snd_paused = (bool (*)(snd_element_t *))GetProcAddress((HMODULE)handle, "snd_paused");
	snd_resume = (void (*)(snd_element_t *))GetProcAddress((HMODULE)handle, "snd_resume");
	snd_stop = (void (*)(snd_element_t *))GetProcAddress((HMODULE)handle, "snd_stop");
	snd_volume = (void (*)(snd_element_t *, float))GetProcAddress((HMODULE)handle, "snd_volume");
	snd_priofactor = (void (*)())GetProcAddress((HMODULE)handle, "snd_priofactor");
	snd_position = (void (*)(snd_element_t *, const vec3_t &))GetProcAddress((HMODULE)handle, "snd_position");
	snd_distances = (void (*)(snd_element_t *, float, float))GetProcAddress((HMODULE)handle, "snd_distances");
	snd_velocity = (void (*)())GetProcAddress((HMODULE)handle, "snd_velocity");
	snd_direction = (void (*)())GetProcAddress((HMODULE)handle, "snd_direction");
	snd_playing = (bool (*)(snd_element_t *))GetProcAddress((HMODULE)handle, "snd_playing");
	snd_eplaying = (void (*)())GetProcAddress((HMODULE)handle, "snd_eplaying");
	snd_dplaying = (void (*)())GetProcAddress((HMODULE)handle, "snd_dplaying");
	snd_rate = (void (*)(snd_element_t *, float))GetProcAddress((HMODULE)handle, "snd_rate");
	snd_occlusion = (void (*)())GetProcAddress((HMODULE)handle, "snd_occlusion");
	snd_obstruction = (void (*)(void *, float))GetProcAddress((HMODULE)handle, "snd_obstruction");
	snd_room_type = (void (*)())GetProcAddress((HMODULE)handle, "snd_room_type");
	snd_get_msnd_mgr = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_msnd_mgr");
	snd_listener = (void (*)())GetProcAddress((HMODULE)handle, "snd_listener");
	snd_absorption = (void (*)())GetProcAddress((HMODULE)handle, "snd_absorption");
	snd_distance_factor = (void (*)(float))GetProcAddress((HMODULE)handle, "snd_distance_factor");
	snd_def_mm_distances = (void (*)(float, float))GetProcAddress((HMODULE)handle, "snd_def_mm_distances");
	snd_cd_play = (void (*)())GetProcAddress((HMODULE)handle, "snd_cd_play");
	snd_cd_stop = (void (*)())GetProcAddress((HMODULE)handle, "snd_cd_stop");
	snd_cd_volume = (void (*)())GetProcAddress((HMODULE)handle, "snd_cd_volume");
	snd_cd_playing = (void (*)())GetProcAddress((HMODULE)handle, "snd_cd_playing");
	snd_device_select = (void (*)())GetProcAddress((HMODULE)handle, "snd_device_select");
	snd_device_count = (void (*)())GetProcAddress((HMODULE)handle, "snd_device_count");
	snd_device_get = (void (*)())GetProcAddress((HMODULE)handle, "snd_device_get");
	snd_eval_devicestring = (void (*)())GetProcAddress((HMODULE)handle, "snd_eval_devicestring");
	snd_restart = (void (*)())GetProcAddress((HMODULE)handle, "snd_restart");
	snd_apply = (void (*)())GetProcAddress((HMODULE)handle, "snd_apply");
	snd_priofactor = (void (*)())GetProcAddress((HMODULE)handle, "snd_priofactor");
	snd_set_current_tag = (void (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "snd_set_current_tag");
	snd_enable_tag = (void (*)(entity_proc_t *, int))GetProcAddress((HMODULE)handle, "snd_enable_tag");
	snd_disable_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_disable_tag");
	snd_set_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_set_tag");
	snd_get_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_tag");
	snd_set_stream_position = (void (*)())GetProcAddress((HMODULE)handle, "snd_set_stream_position");
	snd_get_stream_position = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_position");
	snd_get_stream_position_sec = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_position_sec");
	snd_get_stream_length = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_length");
	snd_get_stream_length_sec = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_length_sec");
}
