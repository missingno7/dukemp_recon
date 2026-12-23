#ifndef IF_SKMOD_H
#define IF_SKMOD_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

class skmod_model_t;	// model instance handle (name ours)
class skmod_anim_t;	// animation running on a model instance (name ours)
class skmod_anim_data_t;	// loaded animation (name ours)

P3_IF(bool, skmod_base_transform, (const matrix_t *));
P3_IF(skmod_model_t *, skmod_alloc, (const char *, const char **, int));
P3_IF(void, skmod_flush_models, ());
P3_IF(void, skmod_draw, (skmod_model_t *));
P3_IF(void, skmod_set_color, (skmod_model_t *, int, unsigned long));
P3_IF_UNPROVEN(skmod_get_color);  // at least 2 argument words (callee)
P3_IF(int, skmod_copy_mesh, (skmod_model_t *, int, void *, unsigned int));
P3_IF(bool, skmod_ray_collide, (skmod_model_t *, const vec3_t &, const vec3_t &, vec3_t *, vec3_t *));
P3_IF(void, skmod_free, (skmod_model_t *));
P3_IF(void, skmod_set_model_enabled, (skmod_model_t *, bool));
P3_IF(void, skmod_set_model_position, (skmod_model_t *, const vec3_t &));
P3_IF(void, skmod_set_model_bucket, (skmod_model_t *, int));
P3_IF(void, skmod_set_model_draw_time, (skmod_model_t *, int, float));
P3_IF(void, skmod_calc_dimensions, (skmod_model_t *, vec3_t *, vec3_t *));
P3_IF(skmod_anim_data_t *, skmod_load_animation, (const char *));
P3_IF(void, skmod_unload_animation, (skmod_anim_data_t *));
P3_IF_UNPROVEN(skmod_play_animation);  // at least 7 argument words (callee)
P3_IF(skmod_anim_t *, skmod_add_animation, (skmod_model_t *, skmod_anim_data_t *));
P3_IF(void, skmod_release_anim, (skmod_model_t *, skmod_anim_t *));
P3_IF(void, skmod_set_anim_parm, (skmod_model_t *, skmod_anim_t *, int, double));
P3_IF(double, skmod_get_anim_parm, (skmod_model_t *, skmod_anim_t *, int));
P3_IF(void, skmod_anim_priority, (skmod_model_t *, skmod_anim_t *, double));
P3_IF(void, skmod_remove_anim, (skmod_model_t *, skmod_anim_t *));
P3_IF(bool, skmod_anim_finished, (skmod_model_t *, skmod_anim_t *));
P3_IF(void *, skmod_open_pose, (int));
P3_IF(void, skmod_close_pose, (void *));
P3_IF(void, skmod_set_pose_bone_name, (void *, int, const char *));
P3_IF_UNPROVEN(skmod_set_pose_relative);  // at least 2 argument words (callee)
P3_IF(void, skmod_copy_pose_bones, (void *, skmod_model_t *));
P3_IF_UNPROVEN(skmod_set_pose_position);  // at least 4 argument words (callee)
P3_IF(void, skmod_set_pose_rotation, (void *, int, const vec3_t &, int));
P3_IF(skmod_anim_t *, skmod_add_pose_animation, (skmod_model_t *, void *, double));
P3_IF(void, skmod_rmv_pose_animation, (skmod_model_t *, skmod_anim_t *));
P3_IF(int, skmod_get_bone_index, (skmod_model_t *, const char *));
P3_IF(void, skmod_get_bone_transform, (skmod_model_t *, int, matrix_t *));
P3_IF_UNPROVEN(skmod_get_bone_name);  // at least 4 argument words (callee)
P3_IF_UNPROVEN(skmod_get_bone_count);  // at least 1 argument words (callee)
P3_IF(int, skmod_get_part_count, (skmod_model_t *));
P3_IF(const char *, skmod_get_part_name, (skmod_model_t *, int));
P3_IF(int, skmod_get_part_index, (skmod_model_t *, const char *));
P3_IF(void, skmod_set_part_visible, (skmod_model_t *, int, bool));
P3_IF(bool, skmod_get_part_visible, (skmod_model_t *, int));
P3_IF(void, skmod_set_part_visible_by_name, (skmod_model_t *, const char *, bool));
P3_IF(bool, skmod_get_part_visible_by_name, (skmod_model_t *, const char *));
P3_IF(void, skmod_attach_model, (skmod_model_t *, const char *, skmod_model_t *, const char *));
P3_IF(void, skmod_detach_model, (skmod_model_t *));
P3_IF(void, skmod_overlay_model, (skmod_model_t *, skmod_model_t *));
P3_IF(void, skmod_unoverlay_model, (skmod_model_t *));
P3_IF(void, skmod_set_shader_by_name, (skmod_model_t *, const char *, int));
P3_IF(void, skmod_set_shader_by_part_name, (skmod_model_t *, const char *, const char *));
P3_IF_UNPROVEN(skmod_set_shader);  // 3 argument words (call sites)
P3_IF(void, skmod_update_time, (double));
P3_IF(double, skmod_get_time, ());
P3_IF(void, skmod_set_light_limit, (skmod_model_t *, int));

#endif
