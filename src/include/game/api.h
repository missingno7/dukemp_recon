// Prototypes of engine calls whose declaration is not proven by debug information: argument words and return use derived from
// all call sites in duke_base; parameter types are ours. Move to the matching p3/if_*.h once a second source confirms them.
#ifndef GAME_API_H
#define GAME_API_H
#include "p3/p3_types.h"

class skmod_model_t;	// model instance handle (name ours)
class skmod_anim_t;	// animation running on a model instance (name ours)
class skmod_anim_data_t;	// loaded animation (name ours)

P3_IF(void, message, (const char *, ...));
P3_IF(void, warning, (const char *, ...));
P3_IF(void, error, (const char *, ...));

P3_IF(void, spawn_search, (const char *, ...));
P3_IF(entity_t *, spawn_search_get, ());
P3_IF(float, inp_impulse_value, (int, int));
P3_IF(float, sys_get_timedelta, (void *));
P3_IF(void, spawn_search_stop, ());
P3_IF(void, spawn_set_pin, (int, int, const char *, unsigned long));

P3_IF(void, snd_play, (snd_element_t *));
P3_IF(void, snd_stop, (snd_element_t *));
P3_IF(void, snd_delete, (snd_element_t *));
P3_IF(void, snd_pause, (snd_element_t *));
P3_IF(snd_element_t *, snd_new, (const char *, int, entity_proc_t *));
P3_IF(void, snd_position, (snd_element_t *, const vec3_t &));
P3_IF(void, snd_distances, (snd_element_t *, float, float));
P3_IF(void, snd_volume, (snd_element_t *, float));
P3_IF(void, snd_rate, (snd_element_t *, float));
P3_IF(bool, snd_playing, (snd_element_t *));
P3_IF(bool, snd_paused, (snd_element_t *));

P3_IF(void, srv_kill, (entity_proc_t *, entity_t *));
P3_IF(entity_t *, srv_spawn_script, (entity_proc_t *, const char *, const char *));
P3_IF(entity_t *, srv_spawn_entity, (entity_proc_t *, const char *, int));
P3_IF(void, srv_replicate, (entity_proc_t *, entity_t *));

P3_IF(cvar_t *, cvar_get, (const char *));
P3_IF(void, cmd_execute, (const char *));
P3_IF(int, cmd_argc, ());
P3_IF(const char **, cmd_argv, ());
P3_IF(void *, wm_get_object, (int));
P3_IF(float, sys_get_time, ());
P3_IF(float, sys_rand, ());

P3_IF(int, phys_ray_test, (entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *));
P3_IF(int, phys_bound_test, (entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *));
P3_IF(bool, phys_bound_collide, (entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, colldesc_t *, tmatcher_t *, tmatcher_t *));
P3_IF(int, phys_ray_collide, (entity_proc_t *, const vec3_t &, const vec3_t &, colldesc_t *, tmatcher_t *, tmatcher_t *));

P3_IF(skmod_model_t *, skmod_alloc, (const char *, int, int));
P3_IF(void, skmod_free, (skmod_model_t *));
P3_IF(void, skmod_draw, (skmod_model_t *));
P3_IF(float, skmod_get_time, ());
P3_IF(skmod_anim_data_t *, skmod_load_animation, (const char *));
P3_IF(void, skmod_unload_animation, (skmod_anim_data_t *));
P3_IF(skmod_anim_t *, skmod_add_animation, (skmod_model_t *, skmod_anim_data_t *));
P3_IF(void, skmod_remove_anim, (skmod_model_t *, skmod_anim_t *));
P3_IF(void, skmod_release_anim, (skmod_model_t *, skmod_anim_t *));
P3_IF(bool, skmod_anim_finished, (skmod_model_t *, skmod_anim_t *));
P3_IF(void, skmod_anim_priority, (skmod_model_t *, skmod_anim_t *, double));
P3_IF(void, skmod_set_anim_parm, (skmod_model_t *, skmod_anim_t *, int, double));
P3_IF(float, skmod_get_anim_parm, (skmod_model_t *, skmod_anim_t *, int));
P3_IF(int, skmod_get_part_count, (skmod_model_t *));
P3_IF(int, skmod_get_part_index, (skmod_model_t *, const char *));
P3_IF(const char *, skmod_get_part_name, (skmod_model_t *, int));
P3_IF(bool, skmod_get_part_visible, (skmod_model_t *, int));
P3_IF(void, skmod_set_part_visible, (skmod_model_t *, int, bool));
P3_IF(void, skmod_set_part_visible_by_name, (skmod_model_t *, const char *, bool));
P3_IF(int, skmod_get_bone_index, (skmod_model_t *, const char *));
P3_IF(void, skmod_get_bone_transform, (skmod_model_t *, int, matrix_t *));
P3_IF(void, skmod_set_shader_by_name, (skmod_model_t *, const char *, int));
P3_IF(void, skmod_set_shader_by_part_name, (skmod_model_t *, const char *, const char *));
P3_IF(void, skmod_set_color, (skmod_model_t *, int, unsigned long));
P3_IF(void, skmod_set_model_enabled, (skmod_model_t *, bool));
P3_IF(void, skmod_set_light_limit, (skmod_model_t *, int));
P3_IF(void, skmod_detach_model, (skmod_model_t *));

P3_IF(entity_t *, ui_wget, (const char *, const char *, int));
P3_IF(void, ui_wshow, (void *, int));
P3_IF(void, ui_whide, (void *));
P3_IF(void *, ui_pget, (int));
P3_IF(void, pml_set_bounds, (const rect_t *));
P3_IF(void *, material_get_data, (int));
P3_IF(void, decal_remove_single, (entity_proc_t *, int));

#endif
