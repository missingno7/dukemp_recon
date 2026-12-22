#ifndef IF_REND_H
#define IF_REND_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(gl_read);  // 2 argument words (call sites)
P3_IF_UNPROVEN(rend_alloc_bucket);  // 1 argument words (call sites)
P3_IF(rpacket_t *, rend_alloc_packet, ());
P3_IF(r_proto_t *, rend_alloc_proto, (unsigned int));
P3_IF(void, rend_begin_frame, ());
P3_IF(void, rend_bitmap, (c_item_t *, const rect_t &, unsigned long));
P3_IF(uchar_or_bool, rend_box_visible, (const vec3_t *));  // bool or unsigned char
P3_IF_UNPROVEN(rend_cache_alloc);  // at least 1 argument words (callee)
P3_IF(void, rend_cache_data, (r_geomentry_t *, r_pool_t *));
P3_IF(void, rend_cache_flush, ());
P3_IF(void, rend_cache_render, (unsigned int, unsigned int, unsigned int, float, g_type, c_item_t *, unsigned int, unsigned int, vec3_t **, unsigned long **, vec2_t **, vec3_t **, unsigned long **, unsigned short *, vec3_t *, float, unsigned long));
P3_IF(const matrix_t *, rend_camera_inverse, ());
P3_IF(const matrix_t *, rend_camera_matrix, ());
P3_IF(void, rend_camera_pop, ());
P3_IF(void, rend_camera_push, (const matrix_t *, const matrix_t *));
P3_IF(void, rend_camera_view, (const matrix_t *, const matrix_t *));
P3_IF(void, rend_clear, (unsigned long, unsigned long));
P3_IF(void, rend_clear_stack, ());
P3_IF(void, rend_desktop_res, (int *, int *));
P3_IF(int, rend_device_count, ());
P3_IF(r_device_t *, rend_device_get, (int));
P3_IF(r_device_t *, rend_device_get_current, ());
P3_IF(void, rend_display_devices, ());
P3_IF(void, rend_display_modes, (r_renderer_t *));
P3_IF(void, rend_display_renderers, (r_device_t *));
P3_IF(void, rend_end_frame, ());
P3_IF(r_device_t *, rend_eval_devicestring, (const char *));
P3_IF(r_mode_t *, rend_eval_modestring, (r_renderer_t *, const char *));
P3_IF(r_renderer_t *, rend_eval_rendererstring, (r_device_t *, const char *));
P3_IF_UNPROVEN(rend_flush_pools);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(rend_free_bucket);  // 1 argument words (call sites)
P3_IF(void, rend_free_packet, (rpacket_t *const ));
P3_IF(void, rend_free_proto, (r_proto_t *const ));
P3_IF_UNPROVEN(rend_frustum_changed);  // at least 0 argument words (callee)
P3_IF(void, rend_get_camera, (vec3_t *));
P3_IF(void, rend_get_fog_area, (fog_mode_t *, float *, unsigned long *));
P3_IF(void, rend_get_image, (void *, rect_t *));
P3_IF(const matrix_t *, rend_get_inverse, ());
P3_IF(int, rend_get_light_set, (const vec3_t &, float, light_e ***, int, uchar_or_bool));  // bool or unsigned char
P3_IF(const matrix_t *, rend_get_matrix, ());
P3_IF(void, rend_get_params, (int *, int *, int *));
P3_IF(void *, rend_get_pool, (const char *));
P3_IF_UNPROVEN(rend_get_proj_matrix);  // 1 argument words (call sites)
P3_IF_UNPROVEN(rend_get_projection);  // at least 1 argument words (callee)
P3_IF_CPP(void, rend_get_region, (mesh_t *, rect_t *));  // dead: requested by the glue, exported by no module
P3_IF(uchar_or_bool, rend_get_scissor, (rect_t *));  // bool or unsigned char  // dead: requested by the glue, exported by no module
P3_IF_UNPROVEN(rend_get_stats);  // 0 argument words (call sites and callee)
P3_IF(uchar_or_bool, rend_get_viewport, (rect_t *));  // bool or unsigned char
P3_IF(void, rend_get_workspace, (rect_t *));
P3_IF(void, rend_hw_flush, ());
P3_IF(void, rend_hw_free, (c_item_t *));
P3_IF(void, rend_hw_load, (c_item_t *));
P3_IF(void, rend_hw_shd_free, (c_item_t *));
P3_IF(void, rend_hw_shd_load, (c_item_t *));
P3_IF(void, rend_identity, ());
P3_IF_UNPROVEN(rend_line);  // at least 0 argument words (callee)
P3_IF(void, rend_line_plain, (unsigned long, const vec3_t &, const vec3_t &));
P3_IF(void, rend_line_strip, (unsigned long, const vec3_t *, int));
P3_IF(void, rend_load, (const matrix_t *, const matrix_t *));
P3_IF(int, rend_matrix_stamp, ());
P3_IF(int, rend_max_texture_size, ());
P3_IF(int, rend_mode_count, (r_renderer_t *));
P3_IF(r_mode_t *, rend_mode_get, (r_renderer_t *, int));
P3_IF_UNPROVEN(rend_mode_params);  // at least 3 argument words (callee)
P3_IF(void, rend_modelview_changed, ());
P3_IF(void, rend_mult, (const matrix_t *, const matrix_t *));
P3_IF(void, rend_ortho_insert, (r_pool_t *const , r_proto_t *const ));
P3_IF(void, rend_pop, ());
P3_IF(void, rend_projection, (float, float, float));
P3_IF(void, rend_projection_change, (float, float, float));
P3_IF(void, rend_projection_changed, ());
P3_IF_UNPROVEN(rend_projection_clear);  // 0 argument words (call sites and callee)
P3_IF(void, rend_projection_get, (float *, float *, float *));
P3_IF(void, rend_projection_pop, ());
P3_IF(void, rend_props_flush, ());
P3_IF(void, rend_push, ());
P3_IF(void, rend_push_mult, (const matrix_t *, const matrix_t *));
P3_IF(void, rend_qrotate, (const quat_t &));
P3_IF(void, rend_queue_proto, (r_proto_t *const ));
P3_IF(void, rend_queue_proto_pool, (r_proto_t *const , void *));
P3_IF(void, rend_register_fog_area, (fog_mode_t, float, unsigned long));
P3_IF(void, rend_register_light, (light_e *, uchar_or_bool));  // bool or unsigned char
P3_IF(r_pool_t *, rend_register_pool, (r_pool_ops *));
P3_IF(int, rend_renderer_count, (r_device_t *));
P3_IF(r_renderer_t *, rend_renderer_get, (r_device_t *, int));
P3_IF(r_renderer_t *, rend_renderer_get_current, (r_device_t *));
P3_IF(hw_state, rend_renderer_get_hw_state, ());
P3_IF_UNPROVEN(rend_reset_camera);  // 0 argument words (call sites and callee)
P3_IF(void, rend_restart, ());
P3_IF(void, rend_rotate, (const vec3_t &));
P3_IF(void, rend_scale, (const vec3_t &));
P3_IF_CPP(void, rend_scissor, (rect_t *));  // dead: requested by the glue, exported by no module
P3_IF_CPP(void, rend_scissor_clear, ());  // dead: requested by the glue, exported by no module
P3_IF_CPP(void, rend_scissor_pop, ());  // dead: requested by the glue, exported by no module
P3_IF(void, rend_screen_capture, (void (__cdecl *)(const hbmp_t *)));
P3_IF_CPP(void, rend_set_params, (float, float, float));  // dead: requested by the glue, exported by no module
P3_IF(void, rend_set_projection_type, (projection_mode_t));
P3_IF(void, rend_set_window_pos, (int, int, int, int));
P3_IF(void, rend_set_workspace, (rect_t *));
P3_IF(void, rend_solid_insert, (r_pool_t *const , r_proto_t *const ));
P3_IF(uchar_or_bool, rend_sphere_visible, (const vec3_t &, float));  // bool or unsigned char
P3_IF(uchar_or_bool, rend_sphere_visible_dist, (const vec3_t &, float, float));  // bool or unsigned char
P3_IF(void, rend_sprite, (c_item_t *, const vec3_t &, float, int, sprite_t *, float, float, uchar_or_bool, float));  // bool or unsigned char
P3_IF(void, rend_sub_bitmap, (c_item_t *, const rect_t &, const rect_t &, unsigned long));
P3_IF(hbmp_type, rend_suggest_format, (hbmp_type));
P3_IF_UNPROVEN(rend_swap_clear);  // 2 argument words (call sites)
P3_IF(void, rend_swapbuffers, ());
P3_IF(float, rend_texel_offset, ());
P3_IF(void, rend_translate, (const vec3_t &));
P3_IF(void, rend_translucent_insert, (r_pool_t *const , r_proto_t *const ));
P3_IF(void, rend_unregister_pool, (r_pool_t *));
P3_IF(void, rend_viewport, (rect_t *));
P3_IF(void, rend_viewport_clear, ());
P3_IF(void, rend_viewport_pop, ());

#endif
