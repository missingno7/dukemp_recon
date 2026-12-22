// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_snd.h"

extern "C" { void (*snd_new)(); }
extern "C" { void (*snd_new_i)(); }
extern "C" { void (*snd_precache)(); }
extern "C" { void (*snd_delete)(); }
extern "C" { void (*snd_play)(); }
extern "C" { void (*snd_pause)(); }
extern "C" { void (*snd_paused)(); }
extern "C" { void (*snd_resume)(); }
extern "C" { void (*snd_stop)(); }
extern "C" { void (*snd_volume)(); }
extern "C" { void (*snd_priofactor)(); }
extern "C" { void (*snd_position)(); }
extern "C" { void (*snd_distances)(); }
extern "C" { void (*snd_velocity)(); }
extern "C" { void (*snd_direction)(); }
extern "C" { void (*snd_playing)(); }
extern "C" { void (*snd_eplaying)(); }
extern "C" { void (*snd_dplaying)(); }
extern "C" { void (*snd_rate)(); }
extern "C" { void (*snd_occlusion)(); }
extern "C" { void (*snd_obstruction)(void *, float); }
extern "C" { void (*snd_room_type)(); }
extern "C" { void (*snd_get_msnd_mgr)(); }
extern "C" { void (*snd_listener)(); }
extern "C" { void (*snd_absorption)(); }
extern "C" { void (*snd_distance_factor)(); }
extern "C" { void (*snd_def_mm_distances)(); }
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
extern "C" { void (*snd_set_current_tag)(); }
extern "C" { void (*snd_enable_tag)(); }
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
	snd_new = (void (*)())GetProcAddress((HMODULE)handle, "snd_new");
	snd_new_i = (void (*)())GetProcAddress((HMODULE)handle, "snd_new_i");
	snd_precache = (void (*)())GetProcAddress((HMODULE)handle, "snd_precache");
	snd_delete = (void (*)())GetProcAddress((HMODULE)handle, "snd_delete");
	snd_play = (void (*)())GetProcAddress((HMODULE)handle, "snd_play");
	snd_pause = (void (*)())GetProcAddress((HMODULE)handle, "snd_pause");
	snd_paused = (void (*)())GetProcAddress((HMODULE)handle, "snd_paused");
	snd_resume = (void (*)())GetProcAddress((HMODULE)handle, "snd_resume");
	snd_stop = (void (*)())GetProcAddress((HMODULE)handle, "snd_stop");
	snd_volume = (void (*)())GetProcAddress((HMODULE)handle, "snd_volume");
	snd_priofactor = (void (*)())GetProcAddress((HMODULE)handle, "snd_priofactor");
	snd_position = (void (*)())GetProcAddress((HMODULE)handle, "snd_position");
	snd_distances = (void (*)())GetProcAddress((HMODULE)handle, "snd_distances");
	snd_velocity = (void (*)())GetProcAddress((HMODULE)handle, "snd_velocity");
	snd_direction = (void (*)())GetProcAddress((HMODULE)handle, "snd_direction");
	snd_playing = (void (*)())GetProcAddress((HMODULE)handle, "snd_playing");
	snd_eplaying = (void (*)())GetProcAddress((HMODULE)handle, "snd_eplaying");
	snd_dplaying = (void (*)())GetProcAddress((HMODULE)handle, "snd_dplaying");
	snd_rate = (void (*)())GetProcAddress((HMODULE)handle, "snd_rate");
	snd_occlusion = (void (*)())GetProcAddress((HMODULE)handle, "snd_occlusion");
	snd_obstruction = (void (*)(void *, float))GetProcAddress((HMODULE)handle, "snd_obstruction");
	snd_room_type = (void (*)())GetProcAddress((HMODULE)handle, "snd_room_type");
	snd_get_msnd_mgr = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_msnd_mgr");
	snd_listener = (void (*)())GetProcAddress((HMODULE)handle, "snd_listener");
	snd_absorption = (void (*)())GetProcAddress((HMODULE)handle, "snd_absorption");
	snd_distance_factor = (void (*)())GetProcAddress((HMODULE)handle, "snd_distance_factor");
	snd_def_mm_distances = (void (*)())GetProcAddress((HMODULE)handle, "snd_def_mm_distances");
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
	snd_set_current_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_set_current_tag");
	snd_enable_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_enable_tag");
	snd_disable_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_disable_tag");
	snd_set_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_set_tag");
	snd_get_tag = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_tag");
	snd_set_stream_position = (void (*)())GetProcAddress((HMODULE)handle, "snd_set_stream_position");
	snd_get_stream_position = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_position");
	snd_get_stream_position_sec = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_position_sec");
	snd_get_stream_length = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_length");
	snd_get_stream_length_sec = (void (*)())GetProcAddress((HMODULE)handle, "snd_get_stream_length_sec");
}
