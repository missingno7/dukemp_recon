// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_skmod.h"

extern "C" { void (*skmod_base_transform)(); }
extern "C" { void (*skmod_alloc)(); }
extern "C" { void (*skmod_flush_models)(); }
extern "C" { void (*skmod_draw)(); }
extern "C" { void (*skmod_set_color)(); }
extern "C" { void (*skmod_get_color)(); }
extern "C" { void (*skmod_copy_mesh)(); }
extern "C" { void (*skmod_ray_collide)(); }
extern "C" { void (*skmod_free)(); }
extern "C" { void (*skmod_set_model_enabled)(); }
extern "C" { void (*skmod_set_model_position)(); }
extern "C" { void (*skmod_set_model_bucket)(); }
extern "C" { void (*skmod_set_model_draw_time)(); }
extern "C" { void (*skmod_calc_dimensions)(); }
extern "C" { void (*skmod_load_animation)(); }
extern "C" { void (*skmod_unload_animation)(); }
extern "C" { void (*skmod_play_animation)(); }
extern "C" { void (*skmod_add_animation)(); }
extern "C" { void (*skmod_release_anim)(); }
extern "C" { void (*skmod_set_anim_parm)(); }
extern "C" { void (*skmod_get_anim_parm)(); }
extern "C" { void (*skmod_anim_priority)(); }
extern "C" { void (*skmod_remove_anim)(); }
extern "C" { void (*skmod_anim_finished)(); }
extern "C" { void (*skmod_open_pose)(); }
extern "C" { void (*skmod_close_pose)(); }
extern "C" { void (*skmod_set_pose_bone_name)(); }
extern "C" { void (*skmod_set_pose_relative)(); }
extern "C" { void (*skmod_copy_pose_bones)(); }
extern "C" { void (*skmod_set_pose_position)(); }
extern "C" { void (*skmod_set_pose_rotation)(); }
extern "C" { void (*skmod_add_pose_animation)(); }
extern "C" { void (*skmod_rmv_pose_animation)(); }
extern "C" { void (*skmod_get_bone_index)(); }
extern "C" { void (*skmod_get_bone_transform)(); }
extern "C" { void (*skmod_get_bone_name)(); }
extern "C" { void (*skmod_get_bone_count)(); }
extern "C" { void (*skmod_get_part_count)(); }
extern "C" { void (*skmod_get_part_name)(); }
extern "C" { void (*skmod_get_part_index)(); }
extern "C" { void (*skmod_set_part_visible)(); }
extern "C" { void (*skmod_get_part_visible)(); }
extern "C" { void (*skmod_set_part_visible_by_name)(); }
extern "C" { void (*skmod_get_part_visible_by_name)(); }
extern "C" { void (*skmod_attach_model)(); }
extern "C" { void (*skmod_detach_model)(); }
extern "C" { void (*skmod_overlay_model)(); }
extern "C" { void (*skmod_unoverlay_model)(); }
extern "C" { void (*skmod_set_shader_by_name)(); }
extern "C" { void (*skmod_set_shader_by_part_name)(); }
extern "C" { void (*skmod_set_shader)(); }
extern "C" { void (*skmod_update_time)(); }
extern "C" { void (*skmod_get_time)(); }
extern "C" { void (*skmod_set_light_limit)(); }

void skmod_if_init(void *handle)
{
	skmod_base_transform = (void (*)())GetProcAddress((HMODULE)handle, "skmod_base_transform");
	skmod_alloc = (void (*)())GetProcAddress((HMODULE)handle, "skmod_alloc");
	skmod_flush_models = (void (*)())GetProcAddress((HMODULE)handle, "skmod_flush_models");
	skmod_draw = (void (*)())GetProcAddress((HMODULE)handle, "skmod_draw");
	skmod_set_color = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_color");
	skmod_get_color = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_color");
	skmod_copy_mesh = (void (*)())GetProcAddress((HMODULE)handle, "skmod_copy_mesh");
	skmod_ray_collide = (void (*)())GetProcAddress((HMODULE)handle, "skmod_ray_collide");
	skmod_free = (void (*)())GetProcAddress((HMODULE)handle, "skmod_free");
	skmod_set_model_enabled = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_model_enabled");
	skmod_set_model_position = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_model_position");
	skmod_set_model_bucket = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_model_bucket");
	skmod_set_model_draw_time = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_model_draw_time");
	skmod_calc_dimensions = (void (*)())GetProcAddress((HMODULE)handle, "skmod_calc_dimensions");
	skmod_load_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_load_animation");
	skmod_unload_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_unload_animation");
	skmod_play_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_play_animation");
	skmod_add_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_add_animation");
	skmod_release_anim = (void (*)())GetProcAddress((HMODULE)handle, "skmod_release_anim");
	skmod_set_anim_parm = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_anim_parm");
	skmod_get_anim_parm = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_anim_parm");
	skmod_anim_priority = (void (*)())GetProcAddress((HMODULE)handle, "skmod_anim_priority");
	skmod_remove_anim = (void (*)())GetProcAddress((HMODULE)handle, "skmod_remove_anim");
	skmod_anim_finished = (void (*)())GetProcAddress((HMODULE)handle, "skmod_anim_finished");
	skmod_open_pose = (void (*)())GetProcAddress((HMODULE)handle, "skmod_open_pose");
	skmod_close_pose = (void (*)())GetProcAddress((HMODULE)handle, "skmod_close_pose");
	skmod_set_pose_bone_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_bone_name");
	skmod_set_pose_relative = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_relative");
	skmod_copy_pose_bones = (void (*)())GetProcAddress((HMODULE)handle, "skmod_copy_pose_bones");
	skmod_set_pose_position = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_position");
	skmod_set_pose_rotation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_pose_rotation");
	skmod_add_pose_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_add_pose_animation");
	skmod_rmv_pose_animation = (void (*)())GetProcAddress((HMODULE)handle, "skmod_rmv_pose_animation");
	skmod_get_bone_index = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_index");
	skmod_get_bone_transform = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_transform");
	skmod_get_bone_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_name");
	skmod_get_bone_count = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_bone_count");
	skmod_get_part_count = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_part_count");
	skmod_get_part_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_part_name");
	skmod_get_part_index = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_part_index");
	skmod_set_part_visible = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_part_visible");
	skmod_get_part_visible = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_part_visible");
	skmod_set_part_visible_by_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_part_visible_by_name");
	skmod_get_part_visible_by_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_part_visible_by_name");
	skmod_attach_model = (void (*)())GetProcAddress((HMODULE)handle, "skmod_attach_model");
	skmod_detach_model = (void (*)())GetProcAddress((HMODULE)handle, "skmod_detach_model");
	skmod_overlay_model = (void (*)())GetProcAddress((HMODULE)handle, "skmod_overlay_model");
	skmod_unoverlay_model = (void (*)())GetProcAddress((HMODULE)handle, "skmod_unoverlay_model");
	skmod_set_shader_by_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_shader_by_name");
	skmod_set_shader_by_part_name = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_shader_by_part_name");
	skmod_set_shader = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_shader");
	skmod_update_time = (void (*)())GetProcAddress((HMODULE)handle, "skmod_update_time");
	skmod_get_time = (void (*)())GetProcAddress((HMODULE)handle, "skmod_get_time");
	skmod_set_light_limit = (void (*)())GetProcAddress((HMODULE)handle, "skmod_set_light_limit");
}
