// Interface table: pointers to functions of the host executable. File and function name: pmd.dll debug information.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include <sys/stat.h>
#include "p3/if_rend.h"

extern "C" { void (*rend_hw_flush)(); }
extern "C" { void (*rend_hw_load)(c_item_t *); }
extern "C" { void (*rend_hw_free)(c_item_t *); }
extern "C" { void (*rend_hw_shd_load)(c_item_t *); }
extern "C" { void (*rend_hw_shd_free)(c_item_t *); }
extern "C" { void (*rend_line_plain)(unsigned long, const vec3_t &, const vec3_t &); }
extern "C" { void (*rend_line_strip)(unsigned long, const vec3_t *, int); }
extern "C" { bool (*rend_get_scissor)(rect_t *); }
extern "C" { bool (*rend_get_viewport)(rect_t *); }
extern "C" { void (*rend_clear)(unsigned long, unsigned long); }
extern "C" { int (*rend_device_count)(); }
extern "C" { int (*rend_renderer_count)(r_device_t *); }
extern "C" { r_renderer_t *(*rend_renderer_get)(r_device_t *, int); }
extern "C" { r_renderer_t *(*rend_renderer_get_current)(r_device_t *); }
extern "C" { hw_state (*rend_renderer_get_hw_state)(); }
extern "C" { r_device_t *(*rend_eval_devicestring)(const char *); }
extern "C" { r_renderer_t *(*rend_eval_rendererstring)(r_device_t *, const char *); }
extern "C" { r_mode_t *(*rend_eval_modestring)(r_renderer_t *, const char *); }
extern "C" { void (*rend_display_devices)(); }
extern "C" { void (*rend_display_renderers)(r_device_t *); }
extern "C" { void (*rend_display_modes)(r_renderer_t *); }
extern "C" { void (*rend_projection_get)(float *, float *, float *); }
extern "C" { void (*rend_restart)(); }
extern "C" { void (*rend_cache_data)(r_geomentry_t *, r_pool_t *); }
extern "C" { void (*rend_cache_render)(unsigned int, unsigned int, unsigned int, float, g_type, c_item_t *, unsigned int, unsigned int, vec3_t **, unsigned long **, vec2_t **, vec3_t **, unsigned long **, unsigned short *, vec3_t *, float, unsigned long); }
extern "C" { void (*rend_bitmap)(c_item_t *, const rect_t &, unsigned long); }
extern "C" { void (*rend_sub_bitmap)(c_item_t *, const rect_t &, const rect_t &, unsigned long); }
extern "C" { void (*rend_sprite)(c_item_t *, const vec3_t &, float, int, sprite_t *, float, float, bool, float); }
extern "C" { hbmp_type (*rend_suggest_format)(hbmp_type); }
extern "C" { int (*rend_max_texture_size)(); }
extern "C" { void (*rend_swapbuffers)(); }
extern "C" { void (*rend_get_image)(void *, rect_t *); }
extern "C" { void (*rend_clear_stack)(); }
extern "C" { void (*rend_push)(); }
extern "C" { void (*rend_pop)(); }
extern "C" { void (*rend_load)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_push_mult)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_mult)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_identity)(); }
extern "C" { void (*rend_scale)(const vec3_t &); }
extern "C" { void (*rend_translate)(const vec3_t &); }
extern "C" { void (*rend_rotate)(const vec3_t &); }
extern "C" { void (*rend_qrotate)(const quat_t &); }
extern "C" { void (*rend_camera_view)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_camera_push)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_camera_pop)(); }
extern "C" { void (*rend_get_camera)(vec3_t *); }
extern "C" { void (*rend_modelview_changed)(); }
extern "C" { int (*rend_matrix_stamp)(); }
extern "C" { const matrix_t *(*rend_get_matrix)(); }
extern "C" { const matrix_t *(*rend_get_inverse)(); }
extern "C" { const matrix_t *(*rend_camera_matrix)(); }
extern "C" { const matrix_t *(*rend_camera_inverse)(); }
extern "C" { bool (*rend_sphere_visible)(const vec3_t &, float); }
extern "C" { bool (*rend_sphere_visible_dist)(const vec3_t &, float, float); }
extern "C" { bool (*rend_box_visible)(const vec3_t *); }
extern "C" { void (*rend_projection)(float, float, float); }
extern "C" { void (*rend_projection_change)(float, float, float); }
extern "C" { void (*rend_projection_pop)(); }
extern "C" { void (*rend_projection_changed)(); }
extern "C" { void (*rend_cache_flush)(); }
extern "C" { void (*rend_props_flush)(); }
extern "C" { void (*rend_register_fog_area)(fog_mode_t, float, unsigned long); }
extern "C" { void (*rend_get_fog_area)(fog_mode_t *, float *, unsigned long *); }
extern "C" { void (*rend_set_workspace)(rect_t *); }
extern "C" { void (*rend_get_workspace)(rect_t *); }
void (*rend_scissor)(rect_t *);
void (*rend_scissor_pop)();
void (*rend_scissor_clear)();
extern "C" { void (*rend_viewport)(rect_t *); }
extern "C" { void (*rend_viewport_pop)(); }
extern "C" { void (*rend_viewport_clear)(); }
void (*rend_get_region)(mesh_t *, rect_t *);
extern "C" { void (*rend_get_params)(int *, int *, int *); }
extern "C" { int (*rend_mode_count)(r_renderer_t *); }
extern "C" { r_mode_t *(*rend_mode_get)(r_renderer_t *, int); }
extern "C" { r_device_t *(*rend_device_get)(int); }
extern "C" { r_device_t *(*rend_device_get_current)(); }
extern "C" { void (*rend_register_light)(light_e *, bool); }
extern "C" { int (*rend_get_light_set)(const vec3_t &, float, light_e ***, int, bool); }
extern "C" { void (*rend_desktop_res)(int *, int *); }
void (*rend_set_params)(float, float, float);
extern "C" { float (*rend_texel_offset)(); }
extern "C" { void (*rend_set_window_pos)(int, int, int, int); }
extern "C" { rpacket_t *(*rend_alloc_packet)(); }
extern "C" { void (*rend_free_packet)(rpacket_t *const ); }
extern "C" { r_proto_t *(*rend_alloc_proto)(unsigned int); }
extern "C" { void (*rend_free_proto)(r_proto_t *const ); }
extern "C" { void (*rend_queue_proto)(r_proto_t *const ); }
extern "C" { void (*rend_queue_proto_pool)(r_proto_t *const , void *); }
extern "C" { void (*rend_solid_insert)(r_pool_t *const , r_proto_t *const ); }
extern "C" { void (*rend_ortho_insert)(r_pool_t *const , r_proto_t *const ); }
extern "C" { void (*rend_translucent_insert)(r_pool_t *const , r_proto_t *const ); }
extern "C" { void *(*rend_get_pool)(const char *); }
extern "C" { r_pool_t *(*rend_register_pool)(r_pool_ops *); }
extern "C" { void (*rend_unregister_pool)(r_pool_t *); }
extern "C" { void (*rend_set_projection_type)(projection_mode_t); }
extern "C" { void (*rend_screen_capture)(void (*)(const hbmp_t *)); }
extern "C" { void (*rend_begin_frame)(); }
extern "C" { void (*rend_end_frame)(); }

void r_if_init(void *handle)
{
	rend_hw_flush = (void (*)())GetProcAddress((HMODULE)handle, "rend_hw_flush");
	rend_hw_load = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_load");
	rend_hw_free = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_free");
	rend_hw_shd_load = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_shd_load");
	rend_hw_shd_free = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_shd_free");
	rend_line_plain = (void (*)(unsigned long, const vec3_t &, const vec3_t &))GetProcAddress((HMODULE)handle, "rend_line_plain");
	rend_line_strip = (void (*)(unsigned long, const vec3_t *, int))GetProcAddress((HMODULE)handle, "rend_line_strip");
	rend_get_scissor = (bool (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_get_scissor");
	rend_get_viewport = (bool (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_get_viewport");
	rend_clear = (void (*)(unsigned long, unsigned long))GetProcAddress((HMODULE)handle, "rend_clear");
	rend_device_count = (int (*)())GetProcAddress((HMODULE)handle, "rend_device_count");
	rend_renderer_count = (int (*)(r_device_t *))GetProcAddress((HMODULE)handle, "rend_renderer_count");
	rend_renderer_get = (r_renderer_t *(*)(r_device_t *, int))GetProcAddress((HMODULE)handle, "rend_renderer_get");
	rend_renderer_get_current = (r_renderer_t *(*)(r_device_t *))GetProcAddress((HMODULE)handle, "rend_renderer_get_current");
	rend_renderer_get_hw_state = (hw_state (*)())GetProcAddress((HMODULE)handle, "rend_renderer_get_hw_state");
	rend_eval_devicestring = (r_device_t *(*)(const char *))GetProcAddress((HMODULE)handle, "rend_eval_devicestring");
	rend_eval_rendererstring = (r_renderer_t *(*)(r_device_t *, const char *))GetProcAddress((HMODULE)handle, "rend_eval_rendererstring");
	rend_eval_modestring = (r_mode_t *(*)(r_renderer_t *, const char *))GetProcAddress((HMODULE)handle, "rend_eval_modestring");
	rend_display_devices = (void (*)())GetProcAddress((HMODULE)handle, "rend_display_devices");
	rend_display_renderers = (void (*)(r_device_t *))GetProcAddress((HMODULE)handle, "rend_display_renderers");
	rend_display_modes = (void (*)(r_renderer_t *))GetProcAddress((HMODULE)handle, "rend_display_modes");
	rend_projection_get = (void (*)(float *, float *, float *))GetProcAddress((HMODULE)handle, "rend_projection_get");
	rend_restart = (void (*)())GetProcAddress((HMODULE)handle, "rend_restart");
	rend_cache_data = (void (*)(r_geomentry_t *, r_pool_t *))GetProcAddress((HMODULE)handle, "rend_cache_data");
	rend_cache_render = (void (*)(unsigned int, unsigned int, unsigned int, float, g_type, c_item_t *, unsigned int, unsigned int, vec3_t **, unsigned long **, vec2_t **, vec3_t **, unsigned long **, unsigned short *, vec3_t *, float, unsigned long))GetProcAddress((HMODULE)handle, "rend_cache_render");
	rend_bitmap = (void (*)(c_item_t *, const rect_t &, unsigned long))GetProcAddress((HMODULE)handle, "rend_bitmap");
	rend_sub_bitmap = (void (*)(c_item_t *, const rect_t &, const rect_t &, unsigned long))GetProcAddress((HMODULE)handle, "rend_sub_bitmap");
	rend_sprite = (void (*)(c_item_t *, const vec3_t &, float, int, sprite_t *, float, float, bool, float))GetProcAddress((HMODULE)handle, "rend_sprite");
	rend_suggest_format = (hbmp_type (*)(hbmp_type))GetProcAddress((HMODULE)handle, "rend_suggest_format");
	rend_max_texture_size = (int (*)())GetProcAddress((HMODULE)handle, "rend_max_texture_size");
	rend_swapbuffers = (void (*)())GetProcAddress((HMODULE)handle, "rend_swapbuffers");
	rend_get_image = (void (*)(void *, rect_t *))GetProcAddress((HMODULE)handle, "rend_get_image");
	rend_clear_stack = (void (*)())GetProcAddress((HMODULE)handle, "rend_clear_stack");
	rend_push = (void (*)())GetProcAddress((HMODULE)handle, "rend_push");
	rend_pop = (void (*)())GetProcAddress((HMODULE)handle, "rend_pop");
	rend_load = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_load");
	rend_push_mult = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_push_mult");
	rend_mult = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_mult");
	rend_identity = (void (*)())GetProcAddress((HMODULE)handle, "rend_identity");
	rend_scale = (void (*)(const vec3_t &))GetProcAddress((HMODULE)handle, "rend_scale");
	rend_translate = (void (*)(const vec3_t &))GetProcAddress((HMODULE)handle, "rend_translate");
	rend_rotate = (void (*)(const vec3_t &))GetProcAddress((HMODULE)handle, "rend_rotate");
	rend_qrotate = (void (*)(const quat_t &))GetProcAddress((HMODULE)handle, "rend_qrotate");
	rend_camera_view = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_camera_view");
	rend_camera_push = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_camera_push");
	rend_camera_pop = (void (*)())GetProcAddress((HMODULE)handle, "rend_camera_pop");
	rend_get_camera = (void (*)(vec3_t *))GetProcAddress((HMODULE)handle, "rend_get_camera");
	rend_modelview_changed = (void (*)())GetProcAddress((HMODULE)handle, "rend_modelview_changed");
	rend_matrix_stamp = (int (*)())GetProcAddress((HMODULE)handle, "rend_matrix_stamp");
	rend_get_matrix = (const matrix_t *(*)())GetProcAddress((HMODULE)handle, "rend_get_matrix");
	rend_get_inverse = (const matrix_t *(*)())GetProcAddress((HMODULE)handle, "rend_get_inverse");
	rend_camera_matrix = (const matrix_t *(*)())GetProcAddress((HMODULE)handle, "rend_camera_matrix");
	rend_camera_inverse = (const matrix_t *(*)())GetProcAddress((HMODULE)handle, "rend_camera_inverse");
	rend_sphere_visible = (bool (*)(const vec3_t &, float))GetProcAddress((HMODULE)handle, "rend_sphere_visible");
	rend_sphere_visible_dist = (bool (*)(const vec3_t &, float, float))GetProcAddress((HMODULE)handle, "rend_sphere_visible_dist");
	rend_box_visible = (bool (*)(const vec3_t *))GetProcAddress((HMODULE)handle, "rend_box_visible");
	rend_projection = (void (*)(float, float, float))GetProcAddress((HMODULE)handle, "rend_projection");
	rend_projection_change = (void (*)(float, float, float))GetProcAddress((HMODULE)handle, "rend_projection_change");
	rend_projection_pop = (void (*)())GetProcAddress((HMODULE)handle, "rend_projection_pop");
	rend_projection_changed = (void (*)())GetProcAddress((HMODULE)handle, "rend_projection_changed");
	rend_cache_flush = (void (*)())GetProcAddress((HMODULE)handle, "rend_cache_flush");
	rend_props_flush = (void (*)())GetProcAddress((HMODULE)handle, "rend_props_flush");
	rend_register_fog_area = (void (*)(fog_mode_t, float, unsigned long))GetProcAddress((HMODULE)handle, "rend_register_fog_area");
	rend_get_fog_area = (void (*)(fog_mode_t *, float *, unsigned long *))GetProcAddress((HMODULE)handle, "rend_get_fog_area");
	rend_set_workspace = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_set_workspace");
	rend_get_workspace = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_get_workspace");
	rend_scissor = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_scissor");
	rend_scissor_pop = (void (*)())GetProcAddress((HMODULE)handle, "rend_scissor_pop");
	rend_scissor_clear = (void (*)())GetProcAddress((HMODULE)handle, "rend_scissor_clear");
	rend_viewport = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_viewport");
	rend_viewport_pop = (void (*)())GetProcAddress((HMODULE)handle, "rend_viewport_pop");
	rend_viewport_clear = (void (*)())GetProcAddress((HMODULE)handle, "rend_viewport_clear");
	rend_get_region = (void (*)(mesh_t *, rect_t *))GetProcAddress((HMODULE)handle, "rend_get_region");
	rend_get_params = (void (*)(int *, int *, int *))GetProcAddress((HMODULE)handle, "rend_get_params");
	rend_mode_count = (int (*)(r_renderer_t *))GetProcAddress((HMODULE)handle, "rend_mode_count");
	rend_mode_get = (r_mode_t *(*)(r_renderer_t *, int))GetProcAddress((HMODULE)handle, "rend_mode_get");
	rend_device_get = (r_device_t *(*)(int))GetProcAddress((HMODULE)handle, "rend_device_get");
	rend_device_get_current = (r_device_t *(*)())GetProcAddress((HMODULE)handle, "rend_device_get_current");
	rend_register_light = (void (*)(light_e *, bool))GetProcAddress((HMODULE)handle, "rend_register_light");
	rend_get_light_set = (int (*)(const vec3_t &, float, light_e ***, int, bool))GetProcAddress((HMODULE)handle, "rend_get_light_set");
	rend_desktop_res = (void (*)(int *, int *))GetProcAddress((HMODULE)handle, "rend_desktop_res");
	rend_set_params = (void (*)(float, float, float))GetProcAddress((HMODULE)handle, "rend_set_params");
	rend_texel_offset = (float (*)())GetProcAddress((HMODULE)handle, "rend_texel_offset");
	rend_set_window_pos = (void (*)(int, int, int, int))GetProcAddress((HMODULE)handle, "rend_set_window_pos");
	rend_alloc_packet = (rpacket_t *(*)())GetProcAddress((HMODULE)handle, "rend_alloc_packet");
	rend_free_packet = (void (*)(rpacket_t *const ))GetProcAddress((HMODULE)handle, "rend_free_packet");
	rend_alloc_proto = (r_proto_t *(*)(unsigned int))GetProcAddress((HMODULE)handle, "rend_alloc_proto");
	rend_free_proto = (void (*)(r_proto_t *const ))GetProcAddress((HMODULE)handle, "rend_free_proto");
	rend_queue_proto = (void (*)(r_proto_t *const ))GetProcAddress((HMODULE)handle, "rend_queue_proto");
	rend_queue_proto_pool = (void (*)(r_proto_t *const , void *))GetProcAddress((HMODULE)handle, "rend_queue_proto_pool");
	rend_solid_insert = (void (*)(r_pool_t *const , r_proto_t *const ))GetProcAddress((HMODULE)handle, "rend_solid_insert");
	rend_ortho_insert = (void (*)(r_pool_t *const , r_proto_t *const ))GetProcAddress((HMODULE)handle, "rend_ortho_insert");
	rend_translucent_insert = (void (*)(r_pool_t *const , r_proto_t *const ))GetProcAddress((HMODULE)handle, "rend_translucent_insert");
	rend_get_pool = (void *(*)(const char *))GetProcAddress((HMODULE)handle, "rend_get_pool");
	rend_register_pool = (r_pool_t *(*)(r_pool_ops *))GetProcAddress((HMODULE)handle, "rend_register_pool");
	rend_unregister_pool = (void (*)(r_pool_t *))GetProcAddress((HMODULE)handle, "rend_unregister_pool");
	rend_set_projection_type = (void (*)(projection_mode_t))GetProcAddress((HMODULE)handle, "rend_set_projection_type");
	rend_screen_capture = (void (*)(void (*)(const hbmp_t *)))GetProcAddress((HMODULE)handle, "rend_screen_capture");
	rend_begin_frame = (void (*)())GetProcAddress((HMODULE)handle, "rend_begin_frame");
	rend_end_frame = (void (*)())GetProcAddress((HMODULE)handle, "rend_end_frame");
}
