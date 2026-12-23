#ifndef P3_TYPES_H
#define P3_TYPES_H
// No <windows.h> here: the place of vec3_sub (0x10c480 in duke_base) and vec3_normalize (0x34b0 in skmod) shows that it did not stand before p3_math.h.
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <sys/stat.h>

// p3shared.dll was built with per-member __declspec(dllexport); its clients call through __imp_ (dllimport).
#ifndef P3_API
#define P3_API __declspec(dllimport)
#endif
// Exported undecorated names whose declaration is not proven: name only.
#define P3_UNPROVEN(name) extern "C" P3_API void *name
#define P3_UNPROVEN_FN(name) extern "C" P3_API void name(void)

// Run-time resolved C API.  P3_PROVIDER: the exporting module; otherwise the client side pointer filled by GetProcAddress.
#ifdef P3_PROVIDER
#define P3_IF(ret, name, args) extern "C" __declspec(dllexport) ret __cdecl name args
#define P3_IF_UNPROVEN(name) extern "C" __declspec(dllexport) void __cdecl name(void)
#else
#define P3_IF(ret, name, args) extern "C" ret (__cdecl *name) args
#define P3_IF_UNPROVEN(name) extern "C" void (__cdecl *name)(void)
#endif
#define P3_IF_CPP(ret, name, args) extern ret (__cdecl *name) args  // dead client pointer, C++ linkage in pmd.dll

class accel_t;
class accel_table_t;
class area_e;  // class key unknown
class arg_t;  // class key unknown
class axial_t;
class bbox_t;
class bmem_manager;
class bsp_entry_t;
class bsphere_t;
struct c_item_ops;
class c_item_t;
struct c_link_t;
class camera_e;  // class key unknown
class cd_8hedr_t;  // class key unknown
class cd_box_t;  // class key unknown
class cd_mesh_t;  // class key unknown
class cd_multi_t;  // class key unknown
class cd_object_t;
class cd_trinfo_t;
class cdata_t;
class colldesc_t;
class collision_history_t;  // class key unknown
class cshader_t;
class cspass_t;
class cvar_t;
class decal_e;  // class key unknown
struct def_entry_t;
class def_obj_t;
class def_pool_t;
class dlguard_proc_t;
class dstring_t;  // class key unknown
struct edit_draw_command_t;
class entity_base_t;
class entity_t;
class entry_point_e;  // class key unknown
struct evalue_def_t;
class font_data_t;  // class key unknown
class force_e;  // class key unknown
class game_proc_t;  // class key unknown
class hbmp_t;
class hw_device_t;
class id_sys_t;  // class key unknown
class inp_device_t;  // class key unknown
class inst_t;
class inventory_e;  // class key unknown
class ireg_t;
class kdop_node_t;
class layer_t;
class light_e;
class light_t;
class logic_e;  // class key unknown
class mass_t;
class material_t;  // class key unknown
class matrix_t;
class mbio_t;  // class key unknown
class memory_manager;
class model_inst_t;
class object_e;
class particle_e;  // class key unknown
class particle_t;
class particle_texture_e;  // class key unknown
class pass_t;
struct pcx_header_t;
struct pdesc_t;
class pin_acc_t;  // class key unknown
class pin_t;
struct pmd_animation_t;
class pmd_dlguard_t;
struct pmd_header_t;
struct pmd_packed_data_t;
struct pmd_part_t;
class pml_buffer_t;
class pml_item_t;
struct png_conv_struct_t;
class quat_t;
class r_bucket_t;
class r_buffer_t;
class r_device_t;
struct r_geomentry_t;
class r_mode_t;
struct r_packet_driver_t;
struct r_pool_ops;
class r_pool_t;
class r_proto_t;
class r_renderer_t;
struct r_state_t;
struct r_stats_t;
struct r_stream_t;
class randomizer_t;  // class key unknown
class rect_t;
class region_t;
class rpacket_t;
struct rpl_data_t;
struct sdesc_t;
class server_t;
class shader_t;
class sinst_t;
class snd_device_t;  // class key unknown
struct snd_element_t;
class sound_e;  // class key unknown
class spatialhash_t;  // class key unknown
class spawnpoint_e;  // class key unknown
class srect_t;
class startpos_e;  // class key unknown
class text_parser_t;
class texture_e;
class tmatcher_t;
class vdatahash_t;  // class key unknown
class vdatalist_t;
class vec2_t;
class vec3_t;
class vec4_t;
class vface_t;
class vis_t;
class visbsp_entry_t;
class vprocess_t;
class vptrhash_t;  // class key unknown
class vptrlist_t;
class vtimer_t;
class wire_t;
class world_e;
struct z_inflate_state_t;
class cview_t;
class entity_proc_t;
class mesh_t;
class sprite_t;

enum room_type_t;  // enumerators unknown

enum g_type {  // CV 0x10c9
    G_TRIANGLE_LIST,
    G_TRIANGLE_STRIP,
    G_TRIANGLE_FAN,
};
enum evalue_type_t {  // CV 0x118e
    ET_STRUCT,
    ET_BASIC,
    ET_BOOL,
    ET_INT,
    ET_UNSIGNED,
    ET_U32,
    ET_REAL,
    ET_POINT,
    ET_ANGLEPOINT,
    ET_WAYPOINT,
    ET_WAYROT,
    ET_STRING,
    ET_RECT,
    ET_SOUND,
    ET_COLOR,
    ET_ENUM,
    ET_MUSIC,
    ET_PMD,
    ET_PSM,
    ET_SHADER,
    ET_FILE,
    ET_SKIN,
    ET_SKMOD,
    ET_DENUM,
};
enum pin_assign_t {  // CV 0x1196
    PA_input = 1,
    PA_output,
};
enum pin_type_t {  // CV 0x1198
    PT_logical,
    PT_analog,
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
enum edit_draw_type_t {  // CV 0x11ad
    DTE_POINT,
    DTE_LINE,
    DTE_LINE_STRIP,
    DTE_ARROW,
    DTE_CIRCLE,
    DTE_CROSS,
    DTE_BOX,
};
enum edit_draw_state_t {  // CV 0x11af
    DSE_NORMAL,
    DSE_SELECTED,
    DSE_GHOST,
};
enum p_st {  // CV 0x11c4
    P_DEFAULT,
    P_ZERO,
    P_ONE,
    P_SRC_COLOR,
    P_DST_COLOR,
    P_SRC_ALPHA,
    P_DST_ALPHA,
    P_ONE_MINUS_SRC_ALPHA,
    P_ONE_MINUS_SRC_COLOR,
    P_ONE_MINUS_DST_ALPHA,
    P_ONE_MINUS_DST_COLOR,
    P_POINT,
    P_LINE,
    P_FILL,
    P_ALWAYS,
    P_LESS,
    P_LEQUAL,
    P_EQUAL,
    P_GEQUAL,
    P_GREATER,
    P_NOTEQUAL,
    P_NEVER,
    P_KEEP,
    P_REPLACE,
    P_INCR,
    P_DECR,
    P_INVERT,
    P_SMOOTH,
    P_FLAT,
    P_OBJECT_LINEAR,
    P_EYE_LINEAR,
    P_SPHERE_MAP,
    P_FRONT,
    P_BACK,
    FLT_NEAREST,
    FLT_LINEAR,
    FLT_NEAREST_MIPMAP_NEAREST,
    FLT_NEAREST_MIPMAP_LINEAR,
    FLT_LINEAR_MIPMAP_NEAREST,
    FLT_LINEAR_MIPMAP_LINEAR,
    FLT_DEFAULT,
    FLT_MIP_NONE,
    FLT_MIP_NEAREST,
    FLT_MIP_LINEAR,
    FG_LINEAR,
    FG_EXP,
    FG_EXP2,
    FG_AREA,
    P_FRUSTUM,
    P_ORTHO,
    P_CLAMP,
    P_REPEAT,
    EN_REPLACE,
    EN_MODULATE,
    EN_ADD,
    EN_COMBINE,
    EN_COMBINE4,
    CO_REPLACE,
    CO_MODULATE,
    CO_ADD,
    CO_ADD_SIGNED,
    CO_INTERPOLATE,
    P_SOURCE0_RGB,
    P_SOURCE1_RGB,
    P_SOURCE2_RGB,
    P_SOURCE3_RGB,
    P_SOURCE0_ALPHA,
    P_SOURCE1_ALPHA,
    P_SOURCE2_ALPHA,
    P_SOURCE3_ALPHA,
    CA_ZERO,
    CA_PRIMARY,
    CA_TEXTURE,
    CA_CONSTANT,
    CA_PREVIOUS,
    CS_SRC_COLOR,
    CS_SRC_ALPHA,
    CS_ONE_MINUS_SRC_COLOR,
    CS_ONE_MINUS_SRC_ALPHA,
    P_RGB_SCALE,
    P_ALPHA_SCALE,
    P_AUTO,
    P_LOW,
    P_HIGH,
    P_TRIANGLE_LIST,
    P_TRIANGLE_STRIP,
    P_TRIANGLE_FAN,
    P_FLAG_COUNT,
};
enum ent_role_t {  // CV 0x11cc
    NET_none,
    NET_dumb,
    NET_simulated,
    NET_authority,
    NET_autonomous,
};
enum ent_signal_t {  // CV 0x11ce
    SIG_none,
    SIG_kill,
    SIG_term,
};
enum light_qual_t {  // CV 0x11d0
    LQ_MESH_CENTER,
    LQ_VERTEX_APPROX,
    LQ_VERTEX_EXACT,
};
enum ent_state_t {  // CV 0x11d2
    ES_active,
    ES_inactive,
};
enum blend_func_t {  // CV 0x11d4
    ZERO,
    ONE,
    SRC_COLOR,
    DST_COLOR,
    SRC_ALPHA,
    DST_ALPHA,
    ONE_MINUS_SRC_ALPHA,
    ONE_MINUS_SRC_COLOR,
};
enum projection_mode_t {  // CV 0x11d6
    PM_NONE,
    PM_FRUSTUM,
    PM_ORTHO,
};
enum equal_func_t {  // CV 0x11d8
    ALWAYS,
    LESS,
    LEQUAL,
    EQUAL,
    NOTEQUAL,
    GEQUAL,
    GREATER,
    NEVER,
};
enum fog_mode_t {  // CV 0x11dc
    FOG_NONE,
    FOG_LINEAR,
    FOG_EXP,
    FOG_EXP2,
    FOG_VOLUMETRIC,
    FOG_AREA,
};
enum filter_t {  // CV 0x11de
    NEAREST,
    LINEAR,
    NEAREST_MIPMAP_NEAREST,
    NEAREST_MIPMAP_LINEAR,
    LINEAR_MIPMAP_NEAREST,
    LINEAR_MIPMAP_LINEAR,
    DEFAULT,
};
enum hw_state {  // CV 0x11e0
    HS_running,
    HS_suspended,
    HS_shutdown,
    HS_stopped,
};
enum texenv_mode_t {  // CV 0x11e2
    ENV_DISABLE,
    ENV_REPLACE,
    ENV_MODULATE,
    ENV_ADD,
    ENV_SRC_ALPHA_ONE_MINUS_SRC_ALPHA,
};
enum hw_type {  // CV 0x11e4
    HT_unknown,
    HT_video,
    HT_sound,
    HT_input,
    HT_network,
};
enum texture_quality_t {  // CV 0x11e6
    TQ_AUTO,
    TQ_LOW,
    TQ_HIGH,
};
enum proc_state_t {  // CV 0x182c
    PS_alive,
    PS_sleeping,
};
enum proc_signal_t {  // CV 0x1831
    GSIG_none,
    GSIG_term,
    GSIG_kill,
    GSIG_wait,
};

typedef int __bool;
typedef float __float;
typedef unsigned char byte;
typedef char ev_file_t[64];
typedef int ev_int_t;
typedef unsigned int ev_tabsize_t;
typedef char name_t[64];
typedef short s16;
typedef long s32;
typedef unsigned short u16;
typedef unsigned long u32;
typedef unsigned __int64 u64;
typedef unsigned char u8;
typedef unsigned long uifloat;
typedef unsigned long uiptr;
typedef unsigned short vfs_mode_t;
typedef long vfs_off_t;
typedef void write_file_cb_fn(void *, const char *, ...);

#endif
