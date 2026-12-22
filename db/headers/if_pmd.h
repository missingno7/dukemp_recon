#ifndef IF_PMD_H
#define IF_PMD_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(void, pmd_add_flags, (c_item_t *, unsigned int));
P3_IF(c_item_t *, pmd_alloc, (const char *, const char *));
P3_IF(void, pmd_clear_flags, (c_item_t *, unsigned int));
P3_IF(uchar_or_bool, pmd_collide, (c_item_t *, const vec3_t &, const vec3_t &, vec3_t *));  // bool or unsigned char
P3_IF(uchar_or_bool, pmd_collide_fast, (c_item_t *, const vec3_t &, const vec3_t &));  // bool or unsigned char
P3_IF(uchar_or_bool, pmd_collide_part, (int, c_item_t *, const vec3_t &, const vec3_t &, vec3_t *));  // bool or unsigned char
P3_IF(uchar_or_bool, pmd_collide_part_fast, (int, c_item_t *, const vec3_t &, const vec3_t &));  // bool or unsigned char
P3_IF(void, pmd_draw, (c_item_t *));
P3_IF(void, pmd_draw_culled, (c_item_t *, vptrlist_t *));
P3_IF(void, pmd_draw_part, (c_item_t *, int));
P3_IF(void, pmd_draw_part_culled, (c_item_t *, int, vptrlist_t *));
P3_IF(void, pmd_draw_part_shader, (c_item_t *, int, c_item_t *, uchar_or_bool));  // bool or unsigned char
P3_IF(void, pmd_draw_shaders, (c_item_t *, c_item_t **, uchar_or_bool));  // bool or unsigned char
P3_IF(int, pmd_find_anim_name, (c_item_t *, const char *));
P3_IF(int, pmd_find_part_name, (c_item_t *, const char *));
P3_IF(void, pmd_free, (c_item_t *));
P3_IF(int, pmd_get_active_anim, (c_item_t *));
P3_IF(int, pmd_get_anim_count, (c_item_t *));
P3_IF(int, pmd_get_anim_frame_count, (c_item_t *, unsigned int));
P3_IF(const char *, pmd_get_anim_name, (c_item_t *, int));
P3_IF(float, pmd_get_anim_time, (c_item_t *, int));
P3_IF(void, pmd_get_bbox, (c_item_t *, vec3_t *));
P3_IF(unsigned short, pmd_get_collide_tri_tag, (c_item_t *));
P3_IF(void, pmd_get_collide_triangle, (c_item_t *, int *, int *, int *, int *, vec2_t *));
P3_IF(int, pmd_get_part_count, (c_item_t *));
P3_IF(const char *, pmd_get_part_name, (c_item_t *, int));
P3_IF(void, pmd_get_point, (c_item_t *, int, int, int, int, const vec2_t &, vec3_t *, vec3_t *));
P3_IF(const char *, pmd_get_user_tag, (c_item_t *, const char *));
P3_IF(void, pmd_inst_inc_refs, (c_item_t *));
P3_IF(void, pmd_play, (c_item_t *, unsigned int));
P3_IF(void, pmd_play_idx, (c_item_t *, int, unsigned int));
P3_IF(void, pmd_play_idx_timed, (c_item_t *, int, float, unsigned int));
P3_IF(void, pmd_play_timed, (c_item_t *, float, unsigned int));
P3_IF(void, pmd_set_anim_frame, (c_item_t *, unsigned int));
P3_IF(void, pmd_set_anim_index, (c_item_t *, int));
P3_IF(void, pmd_set_anim_index_timed, (c_item_t *, int, float));
P3_IF(void, pmd_set_shader, (c_item_t *, c_item_t *, int));
P3_IF(void, pmd_set_shader_by_name, (c_item_t *, const char *, int));
P3_IF(void, pmd_set_time, (c_item_t *, float));
P3_IF(void, pmd_show_part, (c_item_t *, int, uchar_or_bool));  // bool or unsigned char
P3_IF(void, pmd_stop, (c_item_t *));
P3_IF(uchar_or_bool, pmd_stopped, (c_item_t *));  // bool or unsigned char
P3_IF(void, pmd_update_time, (c_item_t *, float));

#endif
