// Interface table: pointers to functions of the host executable. File and function name: pmd.dll debug information.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include <sys/stat.h>

class c_item_t;
class hbmp_t;
class light_e;
class matrix_t;
class mesh_t;
class quat_t;
class r_device_t;
struct r_geomentry_t;
class r_mode_t;
struct r_pool_ops;
class r_pool_t;
class r_proto_t;
class r_renderer_t;
class rect_t;
class rpacket_t;
class sprite_t;
class vec2_t;
class vec3_t;
enum fog_mode_t {  // CV 0x11dc
    FOG_NONE,
    FOG_LINEAR,
    FOG_EXP,
    FOG_EXP2,
    FOG_VOLUMETRIC,
    FOG_AREA,
};
enum g_type {  // CV 0x10c9
    G_TRIANGLE_LIST,
    G_TRIANGLE_STRIP,
    G_TRIANGLE_FAN,
};
enum hbmp_type {  // CV 0x119c
    NOBITMAP,
    RGB,
    RGBA,
    LUMINANCE,
    PALLETIZED_RGBA,
    LUMINANCE_ALPHA,
    ALPHA,
    INTENSITY,
    BGRA,
    BGR,
    PALLETIZED_RGB,
    PACKED_5551,
};
enum hw_state {  // CV 0x11e0
    HS_running,
    HS_suspended,
    HS_shutdown,
    HS_stopped,
};
enum projection_mode_t {  // CV 0x11d6
    PM_NONE,
    PM_FRUSTUM,
    PM_ORTHO,
};

extern "C" { void (*rend_hw_flush)(void); }
extern "C" { void (*rend_hw_load)(c_item_t *); }
extern "C" { void (*rend_hw_free)(c_item_t *); }
extern "C" { void (*rend_hw_shd_load)(c_item_t *); }
extern "C" { void (*rend_hw_shd_free)(c_item_t *); }
extern "C" { void (*rend_line_plain)(unsigned long, const vec3_t &, const vec3_t &); }
extern "C" { void (*rend_line_strip)(unsigned long, const vec3_t *, int); }
extern "C" { unsigned char (*rend_get_scissor)(rect_t *); }
extern "C" { unsigned char (*rend_get_viewport)(rect_t *); }
extern "C" { void (*rend_clear)(unsigned long, unsigned long); }
extern "C" { int (*rend_device_count)(void); }
extern "C" { int (*rend_renderer_count)(r_device_t *); }
extern "C" { r_renderer_t *(*rend_renderer_get)(r_device_t *, int); }
extern "C" { r_renderer_t *(*rend_renderer_get_current)(r_device_t *); }
extern "C" { hw_state (*rend_renderer_get_hw_state)(void); }
extern "C" { r_device_t *(*rend_eval_devicestring)(const char *); }
extern "C" { r_renderer_t *(*rend_eval_rendererstring)(r_device_t *, const char *); }
extern "C" { r_mode_t *(*rend_eval_modestring)(r_renderer_t *, const char *); }
extern "C" { void (*rend_display_devices)(void); }
extern "C" { void (*rend_display_renderers)(r_device_t *); }
extern "C" { void (*rend_display_modes)(r_renderer_t *); }
extern "C" { void (*rend_projection_get)(float *, float *, float *); }
extern "C" { void (*rend_restart)(void); }
extern "C" { void (*rend_cache_data)(r_geomentry_t *, r_pool_t *); }
extern "C" { void (*rend_cache_render)(unsigned int, unsigned int, unsigned int, float, g_type, c_item_t *, unsigned int, unsigned int, vec3_t **, unsigned long **, vec2_t **, vec3_t **, unsigned long **, unsigned short *, vec3_t *, float, unsigned long); }
extern "C" { void (*rend_bitmap)(c_item_t *, const rect_t &, unsigned long); }
extern "C" { void (*rend_sub_bitmap)(c_item_t *, const rect_t &, const rect_t &, unsigned long); }
extern "C" { void (*rend_sprite)(c_item_t *, const vec3_t &, float, int, sprite_t *, float, float, unsigned char, float); }
extern "C" { hbmp_type (*rend_suggest_format)(hbmp_type); }
extern "C" { int (*rend_max_texture_size)(void); }
extern "C" { void (*rend_swapbuffers)(void); }
extern "C" { void (*rend_get_image)(void *, rect_t *); }
extern "C" { void (*rend_clear_stack)(void); }
extern "C" { void (*rend_push)(void); }
extern "C" { void (*rend_pop)(void); }
extern "C" { void (*rend_load)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_push_mult)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_mult)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_identity)(void); }
extern "C" { void (*rend_scale)(const vec3_t &); }
extern "C" { void (*rend_translate)(const vec3_t &); }
extern "C" { void (*rend_rotate)(const vec3_t &); }
extern "C" { void (*rend_qrotate)(const quat_t &); }
extern "C" { void (*rend_camera_view)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_camera_push)(const matrix_t *, const matrix_t *); }
extern "C" { void (*rend_camera_pop)(void); }
extern "C" { void (*rend_get_camera)(vec3_t *); }
extern "C" { void (*rend_modelview_changed)(void); }
extern "C" { int (*rend_matrix_stamp)(void); }
extern "C" { const matrix_t *(*rend_get_matrix)(void); }
extern "C" { const matrix_t *(*rend_get_inverse)(void); }
extern "C" { const matrix_t *(*rend_camera_matrix)(void); }
extern "C" { const matrix_t *(*rend_camera_inverse)(void); }
extern "C" { unsigned char (*rend_sphere_visible)(const vec3_t &, float); }
extern "C" { unsigned char (*rend_sphere_visible_dist)(const vec3_t &, float, float); }
extern "C" { unsigned char (*rend_box_visible)(const vec3_t *); }
extern "C" { void (*rend_projection)(float, float, float); }
extern "C" { void (*rend_projection_change)(float, float, float); }
extern "C" { void (*rend_projection_pop)(void); }
extern "C" { void (*rend_projection_changed)(void); }
extern "C" { void (*rend_cache_flush)(void); }
extern "C" { void (*rend_props_flush)(void); }
extern "C" { void (*rend_register_fog_area)(fog_mode_t, float, unsigned long); }
extern "C" { void (*rend_get_fog_area)(fog_mode_t *, float *, unsigned long *); }
extern "C" { void (*rend_set_workspace)(rect_t *); }
extern "C" { void (*rend_get_workspace)(rect_t *); }
void (*rend_scissor)(rect_t *);
void (*rend_scissor_pop)(void);
void (*rend_scissor_clear)(void);
extern "C" { void (*rend_viewport)(rect_t *); }
extern "C" { void (*rend_viewport_pop)(void); }
extern "C" { void (*rend_viewport_clear)(void); }
void (*rend_get_region)(mesh_t *, rect_t *);
extern "C" { void (*rend_get_params)(int *, int *, int *); }
extern "C" { int (*rend_mode_count)(r_renderer_t *); }
extern "C" { r_mode_t *(*rend_mode_get)(r_renderer_t *, int); }
extern "C" { r_device_t *(*rend_device_get)(int); }
extern "C" { r_device_t *(*rend_device_get_current)(void); }
extern "C" { void (*rend_register_light)(light_e *, unsigned char); }
extern "C" { int (*rend_get_light_set)(const vec3_t &, float, light_e ***, int, unsigned char); }
extern "C" { void (*rend_desktop_res)(int *, int *); }
void (*rend_set_params)(float, float, float);
extern "C" { float (*rend_texel_offset)(void); }
extern "C" { void (*rend_set_window_pos)(int, int, int, int); }
extern "C" { rpacket_t *(*rend_alloc_packet)(void); }
extern "C" { void (*rend_free_packet)(rpacket_t *const); }
extern "C" { r_proto_t *(*rend_alloc_proto)(unsigned int); }
extern "C" { void (*rend_free_proto)(r_proto_t *const); }
extern "C" { void (*rend_queue_proto)(r_proto_t *const); }
extern "C" { void (*rend_queue_proto_pool)(r_proto_t *const, void *); }
extern "C" { void (*rend_solid_insert)(r_pool_t *const, r_proto_t *const); }
extern "C" { void (*rend_ortho_insert)(r_pool_t *const, r_proto_t *const); }
extern "C" { void (*rend_translucent_insert)(r_pool_t *const, r_proto_t *const); }
extern "C" { void *(*rend_get_pool)(const char *); }
extern "C" { r_pool_t *(*rend_register_pool)(r_pool_ops *); }
extern "C" { void (*rend_unregister_pool)(r_pool_t *); }
extern "C" { void (*rend_set_projection_type)(projection_mode_t); }
extern "C" { void (*rend_screen_capture)(void (*)(const hbmp_t *)); }
extern "C" { void (*rend_begin_frame)(void); }
extern "C" { void (*rend_end_frame)(void); }

void r_if_init(void *handle)
{
	rend_hw_flush = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_hw_flush");
	rend_hw_load = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_load");
	rend_hw_free = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_free");
	rend_hw_shd_load = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_shd_load");
	rend_hw_shd_free = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "rend_hw_shd_free");
	rend_line_plain = (void (*)(unsigned long, const vec3_t &, const vec3_t &))GetProcAddress((HMODULE)handle, "rend_line_plain");
	rend_line_strip = (void (*)(unsigned long, const vec3_t *, int))GetProcAddress((HMODULE)handle, "rend_line_strip");
	rend_get_scissor = (unsigned char (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_get_scissor");
	rend_get_viewport = (unsigned char (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_get_viewport");
	rend_clear = (void (*)(unsigned long, unsigned long))GetProcAddress((HMODULE)handle, "rend_clear");
	rend_device_count = (int (*)(void))GetProcAddress((HMODULE)handle, "rend_device_count");
	rend_renderer_count = (int (*)(r_device_t *))GetProcAddress((HMODULE)handle, "rend_renderer_count");
	rend_renderer_get = (r_renderer_t *(*)(r_device_t *, int))GetProcAddress((HMODULE)handle, "rend_renderer_get");
	rend_renderer_get_current = (r_renderer_t *(*)(r_device_t *))GetProcAddress((HMODULE)handle, "rend_renderer_get_current");
	rend_renderer_get_hw_state = (hw_state (*)(void))GetProcAddress((HMODULE)handle, "rend_renderer_get_hw_state");
	rend_eval_devicestring = (r_device_t *(*)(const char *))GetProcAddress((HMODULE)handle, "rend_eval_devicestring");
	rend_eval_rendererstring = (r_renderer_t *(*)(r_device_t *, const char *))GetProcAddress((HMODULE)handle, "rend_eval_rendererstring");
	rend_eval_modestring = (r_mode_t *(*)(r_renderer_t *, const char *))GetProcAddress((HMODULE)handle, "rend_eval_modestring");
	rend_display_devices = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_display_devices");
	rend_display_renderers = (void (*)(r_device_t *))GetProcAddress((HMODULE)handle, "rend_display_renderers");
	rend_display_modes = (void (*)(r_renderer_t *))GetProcAddress((HMODULE)handle, "rend_display_modes");
	rend_projection_get = (void (*)(float *, float *, float *))GetProcAddress((HMODULE)handle, "rend_projection_get");
	rend_restart = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_restart");
	rend_cache_data = (void (*)(r_geomentry_t *, r_pool_t *))GetProcAddress((HMODULE)handle, "rend_cache_data");
	rend_cache_render = (void (*)(unsigned int, unsigned int, unsigned int, float, g_type, c_item_t *, unsigned int, unsigned int, vec3_t **, unsigned long **, vec2_t **, vec3_t **, unsigned long **, unsigned short *, vec3_t *, float, unsigned long))GetProcAddress((HMODULE)handle, "rend_cache_render");
	rend_bitmap = (void (*)(c_item_t *, const rect_t &, unsigned long))GetProcAddress((HMODULE)handle, "rend_bitmap");
	rend_sub_bitmap = (void (*)(c_item_t *, const rect_t &, const rect_t &, unsigned long))GetProcAddress((HMODULE)handle, "rend_sub_bitmap");
	rend_sprite = (void (*)(c_item_t *, const vec3_t &, float, int, sprite_t *, float, float, unsigned char, float))GetProcAddress((HMODULE)handle, "rend_sprite");
	rend_suggest_format = (hbmp_type (*)(hbmp_type))GetProcAddress((HMODULE)handle, "rend_suggest_format");
	rend_max_texture_size = (int (*)(void))GetProcAddress((HMODULE)handle, "rend_max_texture_size");
	rend_swapbuffers = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_swapbuffers");
	rend_get_image = (void (*)(void *, rect_t *))GetProcAddress((HMODULE)handle, "rend_get_image");
	rend_clear_stack = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_clear_stack");
	rend_push = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_push");
	rend_pop = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_pop");
	rend_load = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_load");
	rend_push_mult = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_push_mult");
	rend_mult = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_mult");
	rend_identity = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_identity");
	rend_scale = (void (*)(const vec3_t &))GetProcAddress((HMODULE)handle, "rend_scale");
	rend_translate = (void (*)(const vec3_t &))GetProcAddress((HMODULE)handle, "rend_translate");
	rend_rotate = (void (*)(const vec3_t &))GetProcAddress((HMODULE)handle, "rend_rotate");
	rend_qrotate = (void (*)(const quat_t &))GetProcAddress((HMODULE)handle, "rend_qrotate");
	rend_camera_view = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_camera_view");
	rend_camera_push = (void (*)(const matrix_t *, const matrix_t *))GetProcAddress((HMODULE)handle, "rend_camera_push");
	rend_camera_pop = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_camera_pop");
	rend_get_camera = (void (*)(vec3_t *))GetProcAddress((HMODULE)handle, "rend_get_camera");
	rend_modelview_changed = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_modelview_changed");
	rend_matrix_stamp = (int (*)(void))GetProcAddress((HMODULE)handle, "rend_matrix_stamp");
	rend_get_matrix = (const matrix_t *(*)(void))GetProcAddress((HMODULE)handle, "rend_get_matrix");
	rend_get_inverse = (const matrix_t *(*)(void))GetProcAddress((HMODULE)handle, "rend_get_inverse");
	rend_camera_matrix = (const matrix_t *(*)(void))GetProcAddress((HMODULE)handle, "rend_camera_matrix");
	rend_camera_inverse = (const matrix_t *(*)(void))GetProcAddress((HMODULE)handle, "rend_camera_inverse");
	rend_sphere_visible = (unsigned char (*)(const vec3_t &, float))GetProcAddress((HMODULE)handle, "rend_sphere_visible");
	rend_sphere_visible_dist = (unsigned char (*)(const vec3_t &, float, float))GetProcAddress((HMODULE)handle, "rend_sphere_visible_dist");
	rend_box_visible = (unsigned char (*)(const vec3_t *))GetProcAddress((HMODULE)handle, "rend_box_visible");
	rend_projection = (void (*)(float, float, float))GetProcAddress((HMODULE)handle, "rend_projection");
	rend_projection_change = (void (*)(float, float, float))GetProcAddress((HMODULE)handle, "rend_projection_change");
	rend_projection_pop = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_projection_pop");
	rend_projection_changed = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_projection_changed");
	rend_cache_flush = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_cache_flush");
	rend_props_flush = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_props_flush");
	rend_register_fog_area = (void (*)(fog_mode_t, float, unsigned long))GetProcAddress((HMODULE)handle, "rend_register_fog_area");
	rend_get_fog_area = (void (*)(fog_mode_t *, float *, unsigned long *))GetProcAddress((HMODULE)handle, "rend_get_fog_area");
	rend_set_workspace = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_set_workspace");
	rend_get_workspace = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_get_workspace");
	rend_scissor = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_scissor");
	rend_scissor_pop = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_scissor_pop");
	rend_scissor_clear = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_scissor_clear");
	rend_viewport = (void (*)(rect_t *))GetProcAddress((HMODULE)handle, "rend_viewport");
	rend_viewport_pop = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_viewport_pop");
	rend_viewport_clear = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_viewport_clear");
	rend_get_region = (void (*)(mesh_t *, rect_t *))GetProcAddress((HMODULE)handle, "rend_get_region");
	rend_get_params = (void (*)(int *, int *, int *))GetProcAddress((HMODULE)handle, "rend_get_params");
	rend_mode_count = (int (*)(r_renderer_t *))GetProcAddress((HMODULE)handle, "rend_mode_count");
	rend_mode_get = (r_mode_t *(*)(r_renderer_t *, int))GetProcAddress((HMODULE)handle, "rend_mode_get");
	rend_device_get = (r_device_t *(*)(int))GetProcAddress((HMODULE)handle, "rend_device_get");
	rend_device_get_current = (r_device_t *(*)(void))GetProcAddress((HMODULE)handle, "rend_device_get_current");
	rend_register_light = (void (*)(light_e *, unsigned char))GetProcAddress((HMODULE)handle, "rend_register_light");
	rend_get_light_set = (int (*)(const vec3_t &, float, light_e ***, int, unsigned char))GetProcAddress((HMODULE)handle, "rend_get_light_set");
	rend_desktop_res = (void (*)(int *, int *))GetProcAddress((HMODULE)handle, "rend_desktop_res");
	rend_set_params = (void (*)(float, float, float))GetProcAddress((HMODULE)handle, "rend_set_params");
	rend_texel_offset = (float (*)(void))GetProcAddress((HMODULE)handle, "rend_texel_offset");
	rend_set_window_pos = (void (*)(int, int, int, int))GetProcAddress((HMODULE)handle, "rend_set_window_pos");
	rend_alloc_packet = (rpacket_t *(*)(void))GetProcAddress((HMODULE)handle, "rend_alloc_packet");
	rend_free_packet = (void (*)(rpacket_t *const))GetProcAddress((HMODULE)handle, "rend_free_packet");
	rend_alloc_proto = (r_proto_t *(*)(unsigned int))GetProcAddress((HMODULE)handle, "rend_alloc_proto");
	rend_free_proto = (void (*)(r_proto_t *const))GetProcAddress((HMODULE)handle, "rend_free_proto");
	rend_queue_proto = (void (*)(r_proto_t *const))GetProcAddress((HMODULE)handle, "rend_queue_proto");
	rend_queue_proto_pool = (void (*)(r_proto_t *const, void *))GetProcAddress((HMODULE)handle, "rend_queue_proto_pool");
	rend_solid_insert = (void (*)(r_pool_t *const, r_proto_t *const))GetProcAddress((HMODULE)handle, "rend_solid_insert");
	rend_ortho_insert = (void (*)(r_pool_t *const, r_proto_t *const))GetProcAddress((HMODULE)handle, "rend_ortho_insert");
	rend_translucent_insert = (void (*)(r_pool_t *const, r_proto_t *const))GetProcAddress((HMODULE)handle, "rend_translucent_insert");
	rend_get_pool = (void *(*)(const char *))GetProcAddress((HMODULE)handle, "rend_get_pool");
	rend_register_pool = (r_pool_t *(*)(r_pool_ops *))GetProcAddress((HMODULE)handle, "rend_register_pool");
	rend_unregister_pool = (void (*)(r_pool_t *))GetProcAddress((HMODULE)handle, "rend_unregister_pool");
	rend_set_projection_type = (void (*)(projection_mode_t))GetProcAddress((HMODULE)handle, "rend_set_projection_type");
	rend_screen_capture = (void (*)(void (*)(const hbmp_t *)))GetProcAddress((HMODULE)handle, "rend_screen_capture");
	rend_begin_frame = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_begin_frame");
	rend_end_frame = (void (*)(void))GetProcAddress((HMODULE)handle, "rend_end_frame");
}
