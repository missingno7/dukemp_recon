// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_skmod.h"

extern "C" { bool (*skmod_base_transform)(const matrix_t *); }
extern "C" { skmod_model_t * (*skmod_alloc)(const char *, const char **, int); }
extern "C" { void (*skmod_flush_models)(); }
extern "C" { void (*skmod_draw)(skmod_model_t *); }
extern "C" { void (*skmod_set_color)(skmod_model_t *, int, unsigned long); }
extern "C" { void (*skmod_get_color)(); }
extern "C" { int (*skmod_copy_mesh)(skmod_model_t *, int, void *, unsigned int); }
extern "C" { bool (*skmod_ray_collide)(skmod_model_t *, const vec3_t &, const vec3_t &, vec3_t *, vec3_t *); }
extern "C" { void (*skmod_free)(skmod_model_t *); }
extern "C" { void (*skmod_set_model_enabled)(skmod_model_t *, bool); }
extern "C" { void (*skmod_set_model_position)(skmod_model_t *, const vec3_t &); }
extern "C" { void (*skmod_set_model_bucket)(skmod_model_t *, int); }
extern "C" { void (*skmod_set_model_draw_time)(skmod_model_t *, int, float); }
extern "C" { void (*skmod_calc_dimensions)(skmod_model_t *, vec3_t *, vec3_t *); }
extern "C" { skmod_anim_data_t * (*skmod_load_animation)(const char *); }
extern "C" { void (*skmod_unload_animation)(skmod_anim_data_t *); }
extern "C" { void (*skmod_play_animation)(); }
extern "C" { skmod_anim_t * (*skmod_add_animation)(skmod_model_t *, skmod_anim_data_t *); }
extern "C" { void (*skmod_release_anim)(skmod_model_t *, skmod_anim_t *); }
extern "C" { void (*skmod_set_anim_parm)(skmod_model_t *, skmod_anim_t *, int, double); }
extern "C" { double (*skmod_get_anim_parm)(skmod_model_t *, skmod_anim_t *, int); }
extern "C" { void (*skmod_anim_priority)(skmod_model_t *, skmod_anim_t *, double); }
extern "C" { void (*skmod_remove_anim)(skmod_model_t *, skmod_anim_t *); }
extern "C" { bool (*skmod_anim_finished)(skmod_model_t *, skmod_anim_t *); }
extern "C" { void * (*skmod_open_pose)(int); }
extern "C" { void (*skmod_close_pose)(void *); }
extern "C" { void (*skmod_set_pose_bone_name)(void *, int, const char *); }
extern "C" { void (*skmod_set_pose_relative)(); }
extern "C" { void (*skmod_copy_pose_bones)(void *, skmod_model_t *); }
extern "C" { void (*skmod_set_pose_position)(); }
extern "C" { void (*skmod_set_pose_rotation)(void *, int, const vec3_t &, int); }
extern "C" { skmod_anim_t * (*skmod_add_pose_animation)(skmod_model_t *, void *, double); }
extern "C" { void (*skmod_rmv_pose_animation)(skmod_model_t *, skmod_anim_t *); }
extern "C" { int (*skmod_get_bone_index)(skmod_model_t *, const char *); }
extern "C" { void (*skmod_get_bone_transform)(skmod_model_t *, int, matrix_t *); }
extern "C" { void (*skmod_get_bone_name)(); }
extern "C" { void (*skmod_get_bone_count)(); }
extern "C" { int (*skmod_get_part_count)(skmod_model_t *); }
extern "C" { const char * (*skmod_get_part_name)(skmod_model_t *, int); }
extern "C" { int (*skmod_get_part_index)(skmod_model_t *, const char *); }
extern "C" { void (*skmod_set_part_visible)(skmod_model_t *, int, bool); }
extern "C" { bool (*skmod_get_part_visible)(skmod_model_t *, int); }
extern "C" { void (*skmod_set_part_visible_by_name)(skmod_model_t *, const char *, bool); }
extern "C" { bool (*skmod_get_part_visible_by_name)(skmod_model_t *, const char *); }
extern "C" { void (*skmod_attach_model)(skmod_model_t *, const char *, skmod_model_t *, const char *); }
extern "C" { void (*skmod_detach_model)(skmod_model_t *); }
extern "C" { void (*skmod_overlay_model)(skmod_model_t *, skmod_model_t *); }
extern "C" { void (*skmod_unoverlay_model)(skmod_model_t *); }
extern "C" { void (*skmod_set_shader_by_name)(skmod_model_t *, const char *, int); }
extern "C" { void (*skmod_set_shader_by_part_name)(skmod_model_t *, const char *, const char *); }
extern "C" { void (*skmod_set_shader)(); }
extern "C" { void (*skmod_update_time)(double); }
extern "C" { double (*skmod_get_time)(); }
extern "C" { void (*skmod_set_light_limit)(skmod_model_t *, int); }

void skmod_if_init(void *handle)
{
	skmod_base_transform = (bool (*)(const matrix_t *))GetProcAddress((HMODULE)handle, "skmod_base_transform");
	skmod_alloc = (skmod_model_t * (*)(const char *, const char **, int))GetProcAddress((HMODULE)handle, "skmod_alloc");
	skmod_flush_models = (void (*)())GetProcAddress((HMODULE)handle, "skmod_flush_models");
	skmod_draw = (void (*)(skmod_model_t *))GetProcAddress((HMODULE)handle, "skmod_draw");
	skmod_set_color = (void (*)(skmod_model_t *, int, unsigned long))GetProcAddress((HMODULE)handle, "skmod_set_color");
	skmod_get_color = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_color");
	skmod_copy_mesh = (int (*)(skmod_model_t *, int, void *, unsigned int))GetProcAddress((HMODULE)handle, "skmod_copy_mesh");
	skmod_ray_collide = (bool (*)(skmod_model_t *, const vec3_t &, const vec3_t &, vec3_t *, vec3_t *))GetProcAddress((HMODULE)handle, "skmod_ray_collide");
	skmod_free = (void (*)(skmod_model_t *))GetProcAddress((HMODULE)handle, "skmod_free");
	skmod_set_model_enabled = (void (*)(skmod_model_t *, bool))GetProcAddress((HMODULE)handle, "skmod_set_model_enabled");
	skmod_set_model_position = (void (*)(skmod_model_t *, const vec3_t &))GetProcAddress((HMODULE)handle, "skmod_set_model_position");
	skmod_set_model_bucket = (void (*)(skmod_model_t *, int))GetProcAddress((HMODULE)handle, "skmod_set_model_bucket");
	skmod_set_model_draw_time = (void (*)(skmod_model_t *, int, float))GetProcAddress((HMODULE)handle, "skmod_set_model_draw_time");
	skmod_calc_dimensions = (void (*)(skmod_model_t *, vec3_t *, vec3_t *))GetProcAddress((HMODULE)handle, "skmod_calc_dimensions");
	skmod_load_animation = (skmod_anim_data_t * (*)(const char *))GetProcAddress((HMODULE)handle, "skmod_load_animation");
	skmod_unload_animation = (void (*)(skmod_anim_data_t *))GetProcAddress((HMODULE)handle, "skmod_unload_animation");
	skmod_play_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_play_animation");
	skmod_add_animation = (skmod_anim_t * (*)(skmod_model_t *, skmod_anim_data_t *))GetProcAddress((HMODULE)handle, "skmod_add_animation");
	skmod_release_anim = (void (*)(skmod_model_t *, skmod_anim_t *))GetProcAddress((HMODULE)handle, "skmod_release_anim");
	skmod_set_anim_parm = (void (*)(skmod_model_t *, skmod_anim_t *, int, double))GetProcAddress((HMODULE)handle, "skmod_set_anim_parm");
	skmod_get_anim_parm = (double (*)(skmod_model_t *, skmod_anim_t *, int))GetProcAddress((HMODULE)handle, "skmod_get_anim_parm");
	skmod_anim_priority = (void (*)(skmod_model_t *, skmod_anim_t *, double))GetProcAddress((HMODULE)handle, "skmod_anim_priority");
	skmod_remove_anim = (void (*)(skmod_model_t *, skmod_anim_t *))GetProcAddress((HMODULE)handle, "skmod_remove_anim");
	skmod_anim_finished = (bool (*)(skmod_model_t *, skmod_anim_t *))GetProcAddress((HMODULE)handle, "skmod_anim_finished");
	skmod_open_pose = (void * (*)(int))GetProcAddress((HMODULE)handle, "skmod_open_pose");
	skmod_close_pose = (void (*)(void *))GetProcAddress((HMODULE)handle, "skmod_close_pose");
	skmod_set_pose_bone_name = (void (*)(void *, int, const char *))GetProcAddress((HMODULE)handle, "skmod_set_pose_bone_name");
	skmod_set_pose_relative = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_relative");
	skmod_copy_pose_bones = (void (*)(void *, skmod_model_t *))GetProcAddress((HMODULE)handle, "skmod_copy_pose_bones");
	skmod_set_pose_position = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_position");
	skmod_set_pose_rotation = (void (*)(void *, int, const vec3_t &, int))GetProcAddress((HMODULE)handle, "skmod_set_pose_rotation");
	skmod_add_pose_animation = (skmod_anim_t * (*)(skmod_model_t *, void *, double))GetProcAddress((HMODULE)handle, "skmod_add_pose_animation");
	skmod_rmv_pose_animation = (void (*)(skmod_model_t *, skmod_anim_t *))GetProcAddress((HMODULE)handle, "skmod_rmv_pose_animation");
	skmod_get_bone_index = (int (*)(skmod_model_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_get_bone_index");
	skmod_get_bone_transform = (void (*)(skmod_model_t *, int, matrix_t *))GetProcAddress((HMODULE)handle, "skmod_get_bone_transform");
	skmod_get_bone_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_name");
	skmod_get_bone_count = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_count");
	skmod_get_part_count = (int (*)(skmod_model_t *))GetProcAddress((HMODULE)handle, "skmod_get_part_count");
	skmod_get_part_name = (const char * (*)(skmod_model_t *, int))GetProcAddress((HMODULE)handle, "skmod_get_part_name");
	skmod_get_part_index = (int (*)(skmod_model_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_get_part_index");
	skmod_set_part_visible = (void (*)(skmod_model_t *, int, bool))GetProcAddress((HMODULE)handle, "skmod_set_part_visible");
	skmod_get_part_visible = (bool (*)(skmod_model_t *, int))GetProcAddress((HMODULE)handle, "skmod_get_part_visible");
	skmod_set_part_visible_by_name = (void (*)(skmod_model_t *, const char *, bool))GetProcAddress((HMODULE)handle, "skmod_set_part_visible_by_name");
	skmod_get_part_visible_by_name = (bool (*)(skmod_model_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_get_part_visible_by_name");
	skmod_attach_model = (void (*)(skmod_model_t *, const char *, skmod_model_t *, const char *))GetProcAddress((HMODULE)handle, "skmod_attach_model");
	skmod_detach_model = (void (*)(skmod_model_t *))GetProcAddress((HMODULE)handle, "skmod_detach_model");
	skmod_overlay_model = (void (*)(skmod_model_t *, skmod_model_t *))GetProcAddress((HMODULE)handle, "skmod_overlay_model");
	skmod_unoverlay_model = (void (*)(skmod_model_t *))GetProcAddress((HMODULE)handle, "skmod_unoverlay_model");
	skmod_set_shader_by_name = (void (*)(skmod_model_t *, const char *, int))GetProcAddress((HMODULE)handle, "skmod_set_shader_by_name");
	skmod_set_shader_by_part_name = (void (*)(skmod_model_t *, const char *, const char *))GetProcAddress((HMODULE)handle, "skmod_set_shader_by_part_name");
	skmod_set_shader = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_shader");
	skmod_update_time = (void (*)(double))GetProcAddress((HMODULE)handle, "skmod_update_time");
	skmod_get_time = (double (*)())GetProcAddress((HMODULE)handle, "skmod_get_time");
	skmod_set_light_limit = (void (*)(skmod_model_t *, int))GetProcAddress((HMODULE)handle, "skmod_set_light_limit");
}
