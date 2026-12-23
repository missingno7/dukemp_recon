#ifndef P3_RENDER_H
#define P3_RENDER_H
#include "p3_types.h"
#include "p3_containers.h"
#include "p3_device.h"
#include "p3_math.h"

struct sdesc_t {  // size 0x5, CV 0x10ba
    unsigned char type;  // 0x0
    unsigned char flags;  // 0x1
    unsigned char size;  // 0x2
    unsigned char stride;  // 0x3
    unsigned char channel;  // 0x4
};

struct pdesc_t {  // size 0x28, CV 0x10c1
    struct {
        unsigned int count;  // 0x0
        sdesc_t **ptr;  // 0x4
    } tbl[5];  // 0x0, size 0x8
};

struct r_packet_driver_t {  // size 0x50, CV 0x114a
    const char *name;  // 0x0
    const unsigned short *(*i_stream)(const rpacket_t *, const r_proto_t *);  // 0x4
    const vec3_t *(*v_stream)(const rpacket_t *, const r_proto_t *, unsigned int);  // 0x8
    const vec3_t *(*n_stream)(const rpacket_t *, const r_proto_t *, unsigned int);  // 0xc
    const unsigned long *(*d_stream)(const rpacket_t *, const r_proto_t *, unsigned int);  // 0x10
    const unsigned long *(*s_stream)(const rpacket_t *, const r_proto_t *, unsigned int);  // 0x14
    const float *(*tc_stream)(const rpacket_t *, const r_proto_t *, unsigned int);  // 0x18
    const float *(*fc_stream)(const rpacket_t *, const r_proto_t *);  // 0x1c
    const matrix_t *(*matrix_palette)(const rpacket_t *, const r_proto_t *);  // 0x20
    const float *(*w_stream)(const rpacket_t *, const r_proto_t *, unsigned int *);  // 0x24
    const vec3_t *(*bound)(const rpacket_t *, const r_proto_t *, float *);  // 0x28
    const vptrlist_t *(*custom_lights)(const rpacket_t *, const r_proto_t *);  // 0x2c
    const unsigned long *(*const_field_u32)(const rpacket_t *);  // 0x30
    const float *(*const_field_float)(const rpacket_t *);  // 0x34
    const vec3_t *(*control_points)(const rpacket_t *);  // 0x38
    const vec4_t *(*equation)(const rpacket_t *);  // 0x3c
    const unsigned int (*v_count)(const rpacket_t *);  // 0x40
    const unsigned int (*i_count)(const rpacket_t *);  // 0x44
    void (*fetch)(const rpacket_t *, const r_proto_t *);  // 0x48
    void (*flush)(const rpacket_t *, const r_proto_t *);  // 0x4c
};

class rpacket_t {  // size 0x38, CV 0x1151
    friend class r_proto_t;  // inferred: r_proto_t::set_packet counts the references itself
protected:
    int refs;  // 0x0
    c_item_t *item;  // 0x4
public:
    rpacket_t(void);
    void *user[2];  // 0x8
    void *cache;  // 0x10
    vptrlist_t slist;  // 0x14
    unsigned int flags;  // 0x28
    const pdesc_t *desc;  // 0x2c
    r_packet_driver_t *driver;  // 0x30
    vdatalist_t::node_t *node;  // 0x34
    void inc_refs(void);
    int get_refs(void);
    void dec_refs(void);
    P3_API void set_item(c_item_t *);
    c_item_t *get_item(void) const { return item; }
    // compiler generated: ~rpacket_t, __vecDelDtor
};

class r_proto_t {  // size 0x48, CV 0x115d
protected:
    r_proto_t *next;  // 0x0
public:
    r_proto_t(void);
    unsigned int packet_count;  // 0x4
    rpacket_t *packet[2];  // 0x8
    c_item_t *shader_item;  // 0x10
    c_item_t *lmap_item;  // 0x14
    void *user[2];  // 0x18
    unsigned long uconst[2];  // 0x20
    vdatalist_t::node_t *node;  // 0x28
    unsigned int count;  // 0x2c
    unsigned int v_offset;  // 0x30
    unsigned int i_offset;  // 0x34
    unsigned int flags;  // 0x38
    unsigned int ls_limit;  // 0x3c
    g_type type;  // 0x40
    float time;  // 0x44
    r_proto_t *get_next(void) { return next; }
    void set_next(r_proto_t *const);
    void link_next(r_proto_t *const);
    P3_API void set_packet(rpacket_t *);
    P3_API void set_shader(c_item_t *);
    P3_API void set_lmap(c_item_t *);
    P3_API void free();
};

class r_mode_t {  // size 0x20, CV 0x12de
public:
    int x_res;  // 0x0
    int y_res;  // 0x4
    int color_bits;  // 0x8
    int depth_bits;  // 0xc
    int stencil_bits;  // 0x10
    int alpha_bits;  // 0x14
    int refresh;  // 0x18
    void *user;  // 0x1c
};

class r_renderer_t {  // size 0xc9c, CV 0x12e2
    // vfptr introduced here
public:
    P3_API virtual ~r_renderer_t();  // vslot 0
    r_mode_t *mode_table;  // 0x4
    int mode_count;  // 0x8
    r_mode_t *current_mode;  // 0xc
    char name[64];  // 0x10
    unsigned char use_gdi;  // 0x50
    unsigned char can_render_windowed;  // 0x51
    bool is_windowed;  // 0x52
    int max_texture_size;  // 0x54
    unsigned char gamma_altered;  // 0x58
    unsigned short old_gamma_table[768];  // 0x5a
    unsigned short gamma_table[768];  // 0x65a
    char driver[64];  // 0xc5a
    P3_API virtual char *get_name();  // vslot 1
    P3_API void add_mode(int, int, int, int, int, int, int, void *);
    // compiler generated: r_renderer_t, r_renderer_t, operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 0)
};

class sinst_t {  // size 0x2c, CV 0x12f6
public:
    int opcode;  // 0x0
    union {
        int i;  // 0x0
        float f;  // 0x0
        void *p;  // 0x0
    } arg[8];  // 0x4, size 0x4
    struct {
        unsigned char stream;  // 0x0
        unsigned char modify;  // 0x1
    } buf;  // 0x24, size 0x2
    void *data;  // 0x28
};

class cspass_t {  // size 0xc8, CV 0x12fc
public:
    void *context;  // 0x0
    unsigned int layer_count;  // 0x4
    struct s_t {  // size 0x10, CV 0x12f9
        bool modify;  // 0x0, CV unsigned char: VC6 writes bool so
        unsigned char uniform;  // 0x1
        unsigned int size;  // 0x4
        sinst_t *code;  // 0x8
        unsigned char sid;  // 0xc
        unsigned char type;  // 0xd
    };
    s_t s[12];  // 0x8
};

class cshader_t {  // size 0x1c, CV 0x12ff
public:
    unsigned char modify;  // 0x0
    unsigned int flags;  // 0x4
    unsigned int require;  // 0x8
    unsigned int pass_count;  // 0xc
    cspass_t *pass;  // 0x10
    unsigned int gp_count;  // 0x14
    unsigned int spkt_hash_mask;  // 0x18
};

class hbmp_t {  // size 0x28, CV 0x15b8
public:
    unsigned short x_size;  // 0x0
    unsigned short y_size;  // 0x2
    union {
        unsigned short x_orig;  // 0x4
        unsigned short x_offset;  // 0x4
    };
    union {
        unsigned short y_orig;  // 0x6
        unsigned short y_offset;  // 0x6
    };
    unsigned short mip_count;  // 0x8
    unsigned short flags;  // 0xa
    hbmp_type type;  // 0xc
    srect_t change;  // 0x10
    hbmp_t *next;  // 0x18
    void *surface;  // 0x1c
    union {
        struct {
            light_e *ctrl;  // 0x0
            unsigned int stamp;  // 0x4
        } l;  // 0x20, size 0x8
        struct {
            texture_e *ctrl;  // 0x0
        } t;  // 0x20, size 0x4
    };
    void reset_change(void) { change.l = x_size; change.r = 0; change.t = y_size; change.b = 0; }
    void set_change(unsigned int l, unsigned int t, unsigned int r, unsigned int b)
    {
        flags |= 0x1000;
        change.l = __min(change.l, l);
        change.r = __max(change.r, r);
        change.t = __min(change.t, t);
        change.b = __max(change.b, b);
    }
    unsigned int change_size(void);
};

class inst_t {  // size 0x20, CV 0x15e5
public:
    unsigned char opcode;  // 0x0
    unsigned char command;  // 0x1
    unsigned char function;  // 0x2
    unsigned char misc;  // 0x3
    union {
        float f;  // 0x0
        int i;  // 0x0
        void *p;  // 0x0
    } arg[7];  // 0x4, size 0x4
};

class layer_t {  // size 0x28, CV 0x15e7
public:
    unsigned int flags;  // 0x0
    texture_quality_t texture_quality;  // 0x4
    texenv_mode_t envmode;  // 0x8
    filter_t min_filter;  // 0xc
    filter_t mag_filter;  // 0x10
    int code_size;  // 0x14
    inst_t *code;  // 0x18
    float anim_rate;  // 0x1c
    unsigned int resource_count;  // 0x20
    c_item_t **resources;  // 0x24
    c_item_t *get_resource(float time) { return flags & 0x200 ? resources[(unsigned int)(time / anim_rate) % resource_count] : resources[0]; }
};

class pass_t {  // size 0x38, CV 0x15ed
public:
    unsigned int flags;  // 0x0
    unsigned int depth_offset;  // 0x4
    blend_func_t source;  // 0x8
    blend_func_t dest;  // 0xc
    equal_func_t depth;  // 0x10
    equal_func_t alpha;  // 0x14
    float alpha_ref;  // 0x18
    fog_mode_t fog_mode;  // 0x1c
    union {
        float density;  // 0x20
        struct {
            float start;  // 0x0
            float end;  // 0x4
        } density_linear;  // 0x20, size 0x8
    };
    int code_size;  // 0x28
    inst_t *code;  // 0x2c
    int layer_count;  // 0x30
    layer_t *layers;  // 0x34
};

struct r_stats_t {  // size 0x18, CV 0x164c
    unsigned int tc;  // 0x0
    unsigned int mc;  // 0x4
    unsigned int mcs;  // 0x8
    unsigned int bc;  // 0xc
    unsigned int sc;  // 0x10
    unsigned int s_time;  // 0x14
};

struct r_state_t {  // size 0x850, CV 0x169e
    struct t_state_s {  // size 0x148, CV 0x165d
        unsigned char enabled;  // 0x0
        struct obj_s {  // size 0x44, CV 0x1654
            unsigned char cubemap;  // 0x0
            c_item_t *map[6];  // 0x4
            void *handle;  // 0x1c
            p_st quality;  // 0x20
            p_st addr[4];  // 0x24
            unsigned int flags;  // 0x34
            struct filter_s {  // size 0xc, CV 0x1652
                p_st min;  // 0x0
                p_st mag;  // 0x4
                p_st mip;  // 0x8
            };
            filter_s filter;  // 0x38
        };
        obj_s obj;  // 0x4
        matrix_t tg_matrix;  // 0x48
        struct texgen_s {  // size 0x8, CV 0x1656
            unsigned char enabled;  // 0x0
            p_st mode;  // 0x4
        };
        texgen_s texgen[4];  // 0x88
        struct {
            unsigned char identity;  // 0x0
            matrix_t m;  // 0x4
        } matrix;  // 0xa8, size 0x44
        struct texenv_s {  // size 0x5c, CV 0x165b
            p_st mode;  // 0x0
            unsigned long color;  // 0x4
            float lod_bias;  // 0x8
            p_st rgb_op;  // 0xc
            p_st alpha_op;  // 0x10
            p_st rgb_src[4];  // 0x14
            p_st alpha_src[4];  // 0x24
            p_st rgb_operand[4];  // 0x34
            p_st alpha_operand[4];  // 0x44
            unsigned int rgb_scale;  // 0x54
            unsigned int alpha_scale;  // 0x58
        };
        texenv_s texenv;  // 0xec
    };
    t_state_s t_state[4];  // 0x0
    struct s_state_s {  // size 0x38, CV 0x1662
        unsigned int unit;  // 0x0
        unsigned int client_unit;  // 0x4
        unsigned int load_unit;  // 0x8
        unsigned char index_state;  // 0xc
        unsigned char vertex_state;  // 0xd
        unsigned char normal_state;  // 0xe
        unsigned char diffuse_state;  // 0xf
        unsigned char specular_state;  // 0x10
        unsigned char arrays_locked;  // 0x11
        unsigned char texcoord_state[4];  // 0x12
        void *index_ptr;  // 0x18
        void *vertex_ptr;  // 0x1c
        void *normal_ptr;  // 0x20
        void *diffuse_ptr;  // 0x24
        void *texcoord_ptr[4];  // 0x28
    };
    s_state_s s_state;  // 0x520
    struct r_state_s {  // size 0x60, CV 0x1676
        struct depth_s {  // size 0x18, CV 0x1668
            unsigned char enabled;  // 0x0
            struct range_s {  // size 0x8, CV 0x1664
                float min;  // 0x0
                float max;  // 0x4
            };
            range_s range;  // 0x4
            p_st func;  // 0xc
            struct offset_s {  // size 0x8, CV 0x1666
                unsigned char enabled;  // 0x0
                unsigned int amount;  // 0x4
            };
            offset_s offset;  // 0x10
        };
        depth_s depth;  // 0x0
        struct alpha_s {  // size 0xc, CV 0x166a
            unsigned char enabled;  // 0x0
            float ref;  // 0x4
            p_st func;  // 0x8
        };
        alpha_s alpha;  // 0x18
        struct fog_s {  // size 0x18, CV 0x166c
            unsigned char enabled;  // 0x0
            p_st mode;  // 0x4
            float start;  // 0x8
            float end;  // 0xc
            float density;  // 0x10
            unsigned long color;  // 0x14
        };
        fog_s fog;  // 0x24
        struct blend_s {  // size 0xc, CV 0x166e
            unsigned char enabled;  // 0x0
            p_st src;  // 0x4
            p_st dst;  // 0x8
        };
        blend_s blend;  // 0x3c
        struct polygon_s {  // size 0x4, CV 0x1670
            p_st mode;  // 0x0
        };
        polygon_s polygon;  // 0x48
        struct shade_s {  // size 0x4, CV 0x1671
            p_st mode;  // 0x0
        };
        shade_s shade;  // 0x4c
        struct cull_s {  // size 0x8, CV 0x1672
            unsigned char enabled;  // 0x0
            p_st mode;  // 0x4
        };
        cull_s cull;  // 0x50
        struct stencil_s {  // size 0x1, CV 0x1674
            unsigned char enabled;  // 0x0
        };
        stencil_s stencil;  // 0x58
        unsigned long primary;  // 0x5c
    };
    r_state_s r_state;  // 0x558
    struct p_state_s {  // size 0x1c, CV 0x1677
        float near_plane;  // 0x0
        float far_plane;  // 0x4
        rect_t rect;  // 0x8
        float fov;  // 0x18
        // compiler generated: p_state_s
    };
    p_state_s p_state;  // 0x5b8
    struct c_plane_s {  // size 0x14, CV 0x167b
        unsigned char enabled;  // 0x0
        vec4_t plane;  // 0x4
        // compiler generated: c_plane_s, operator=
    };
    c_plane_s c_plane[6];  // 0x5d4
    struct light_s {  // size 0x40, CV 0x1692
        unsigned char enabled;  // 0x0
        vec4_t position;  // 0x4
        struct spot_s {  // size 0x14, CV 0x1685
            vec3_t direction;  // 0x0
            float cutoff;  // 0xc
            float exponent;  // 0x10
            // compiler generated: spot_s, operator=
        };
        spot_s spot;  // 0x14
        struct color_s {  // size 0xc, CV 0x168f
            unsigned long ambient;  // 0x0
            unsigned long diffuse;  // 0x4
            unsigned long specular;  // 0x8
        };
        color_s color;  // 0x28
        struct attn_s {  // size 0xc, CV 0x1691
            float constant;  // 0x0
            float linear;  // 0x4
            float quadratic;  // 0x8
        };
        attn_s attn;  // 0x34
        // compiler generated: light_s, operator=
    };
    light_s light[8];  // 0x64c
    struct l_model_s {  // size 0x1, CV 0x169d
    };
    l_model_s l_model;  // 0x84c
    // compiler generated: r_state_t, operator=
};

struct r_stream_t {  // size 0x68, CV 0x16ab
    unsigned int sid;  // 0x0
    unsigned int dsize;  // 0x4
    unsigned int count;  // 0x8
    unsigned int mcount;  // 0xc
    void *src;  // 0x10
    void *dst;  // 0x14
    unsigned char modified;  // 0x18
    union {
        struct {
            unsigned char identity;  // 0x0
            matrix_t m;  // 0x4
        } matrix;  // 0x1c, size 0x44
        unsigned long color;  // 0x1c
    };
    unsigned char hw;  // 0x60
    unsigned char gen;  // 0x61
    p_st gen_fn;  // 0x64
};

class r_bucket_t {  // size 0xb0, CV 0x16ae
public:
    vdatalist_t::node_t *node;  // 0x0
    projection_mode_t mode;  // 0x4
    c_item_t *shader_item;  // 0x8
    vptrlist_t queue;  // 0xc
    unsigned char pretransformed;  // 0x20
    int priority;  // 0x24
    int z_dist;  // 0x28
    matrix_t matrix;  // 0x2c
    matrix_t inverse;  // 0x6c
    unsigned int matrix_stamp;  // 0xac
    // compiler generated: r_bucket_t, ~r_bucket_t, __vecDelDtor
};

class shader_t {  // size 0x34, CV 0x16b7
public:
    int refx;  // 0x0
    int refy;  // 0x4
    int priority;  // 0x8
    unsigned int flags;  // 0xc
    unsigned int light_filter;  // 0x10
    int material_idx;  // 0x14
    int pass_count;  // 0x18
    int resource_count;  // 0x1c
    c_item_t **resource_table;  // 0x20
    void *pool;  // 0x24
    pass_t *pass_table;  // 0x28
    layer_t *layer_table;  // 0x2c
    inst_t *code_table;  // 0x30
    P3_API void layer_sizes(int *, int *);
};

class ireg_t {  // size 0x4b3c, CV 0x16bc
public:
    char *imm_ptr;  // 0x0
    unsigned int imm_used;  // 0x4
    r_state_t current;  // 0x8
    unsigned int layer_count;  // 0x858
    unsigned int layer;  // 0x85c
    r_state_t *wstate;  // 0x860
    r_state_t state[8];  // 0x864
    r_stream_t *v_stream;  // 0x4ae4
    r_stream_t *c_stream[8];  // 0x4ae8
    r_stream_t *d_stream;  // 0x4b08
    r_stream_t *n_stream;  // 0x4b0c
    r_stream_t *s_stream;  // 0x4b10
    r_bucket_t *bucket;  // 0x4b14
    cshader_t *cshader;  // 0x4b18
    shader_t *shader;  // 0x4b1c
    sinst_t *inst;  // 0x4b20
    rpacket_t *vpacket;  // 0x4b24
    rpacket_t *ipacket;  // 0x4b28
    r_proto_t *proto;  // 0x4b2c
    matrix_t *modelview;  // 0x4b30
    matrix_t *i_modelview;  // 0x4b34
    unsigned char dyn_only;  // 0x4b38
    void *imm_alloc(unsigned int size) { void *p = imm_ptr + imm_used; imm_used += size; return p; }
    void imm_free_all(void) { imm_used = 0; }
    // compiler generated: ireg_t, operator=
};

class r_buffer_t {  // size 0x30, CV 0x16de
    // vfptr introduced here
protected:
    unsigned int size;  // 0x4
    unsigned int pos;  // 0x8
    void *ptr;  // 0xc
    const r_device_t *device;  // 0x10
    int fixed;  // 0x14
public:
    vptrlist_t i;  // 0x18
    r_buffer_t(void);
    r_buffer_t(const r_buffer_t &);
    P3_API virtual ~r_buffer_t();  // vslot 0
    unsigned int doffset;  // 0x2c
    void set_device(r_device_t *);
    P3_API virtual int get_free(unsigned int);  // vslot 1
    P3_API virtual void reset();  // vslot 2
    virtual void *lock(unsigned int, unsigned int) = 0;  // vslot 3
    virtual void unlock(void) = 0;  // vslot 4
    virtual void hook(void *) = 0;  // vslot 5
    virtual void remove(void *) = 0;  // vslot 6
    void fix(int);
    void unfix(void);
    int is_fixed(void) { return fixed; }
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 0)
};

class r_device_t : public hw_device_t {  // size 0x4c28, CV 0x16e2
    c_item_t *wframe_item;  // 0x14
protected:
    unsigned char gfx_initialized;  // 0x18
    unsigned int swap_clear_mask;  // 0x1c
    unsigned int swap_clear_color;  // 0x20
    bmem_manager rp_mm;  // 0x24
    r_stats_t stats;  // 0x38
    r_stats_t old_stats;  // 0x50
    unsigned long default_clear_color;  // 0x68
    unsigned int matrix_stamp;  // 0x6c
    unsigned char projection_changed;  // 0x70
    projection_mode_t projection_mode;  // 0x74
    unsigned char rgb_order;  // 0x78
    r_mode_t *suspended;  // 0x7c
    float dev_time;  // 0x80
    float texel_offset;  // 0x84
    int tmu_count;  // 0x88
    int merge_size;  // 0x8c
    unsigned char device_valid;  // 0x90
    void *last_built;  // 0x94
    P3_API virtual void build_surface(void *, hbmp_t *, hbmp_t *);  // vslot 7
    void update(void);
    void *mip_surface;  // 0x98
    void *mip_temp;  // 0x9c
    hbmp_type mip_type;  // 0xa0
    unsigned int mip_width;  // 0xa4
    unsigned int mip_height;  // 0xa8
    unsigned int mip_pitch;  // 0xac
    unsigned int mip_pixel_size;  // 0xb0
    unsigned char linear_dest;  // 0xb4
    P3_API unsigned int mip_set_ptr(hbmp_t *, void *);
    P3_API void mip_destroy();
    P3_API void mip_gen_next();
    P3_API void mip_skip_next();
public:
    ireg_t reg;  // 0xb8
    int renderer_count;  // 0x4bf4
    r_renderer_t **renderer_table;  // 0x4bf8
    const char *name;  // 0x4bfc
    r_renderer_t *current_renderer;  // 0x4c00
    unsigned char draw_wireframe;  // 0x4c04
    P3_API r_device_t();
    r_device_t(const r_device_t &);
    P3_API virtual ~r_device_t();
    P3_API virtual const char *driver_name();  // vslot 8
    P3_API virtual bool init();
    P3_API virtual void shutdown();
    P3_API virtual void suspend();
    P3_API virtual void revive();
    P3_API virtual int renderer_get_count();  // vslot 9
    P3_API virtual bool renderer_init();  // vslot 10
    P3_API virtual void renderer_shutdown();  // vslot 11
    P3_API virtual r_renderer_t *renderer_get(int);  // vslot 12
    P3_API r_renderer_t *renderer_get_current();
    P3_API virtual void renderer_insert(r_renderer_t *);  // vslot 13
    P3_API virtual r_renderer_t *renderer_alloc();  // vslot 14
    P3_API virtual void renderer_set(r_renderer_t *);  // vslot 15
    P3_API virtual void mode_set(r_mode_t *);  // vslot 16
    P3_API virtual bool mode_init(bool, bool);  // vslot 17
    P3_API virtual void mode_shutdown();  // vslot 18
    P3_API virtual void mode_suspend();  // vslot 19
    P3_API virtual void mode_revive();  // vslot 20
    P3_API virtual int mode_count(r_renderer_t *);  // vslot 21
    P3_API virtual void mode_query(r_renderer_t *, int, int *, int *, int *, int *);  // vslot 22
    P3_API virtual int mode_enum(r_renderer_t *, int, int, int, int, int);  // vslot 23
    virtual void modelview_set(const matrix_t *) = 0;  // vslot 24
    virtual void modelview_get(matrix_t *) = 0;  // vslot 25
    virtual void modelview_identity(void) = 0;  // vslot 26
    P3_API virtual void projection_get(matrix_t *);  // vslot 27
    P3_API virtual void viewport(rect_t *);  // vslot 28
    P3_API virtual void clear(unsigned long, unsigned long);  // vslot 29
    P3_API virtual void swap_clear(unsigned long, unsigned long);  // vslot 30
    P3_API virtual void swap_buffers();  // vslot 31
    P3_API virtual const char *renderer_vendor(r_renderer_t *);  // vslot 32
    P3_API virtual const char *renderer_name(r_renderer_t *);  // vslot 33
    P3_API virtual const char *renderer_version(r_renderer_t *);  // vslot 34
    P3_API virtual void mode_params(int *, int *, int *);  // vslot 35
    virtual void get_image(void *, rect_t *) = 0;  // vslot 36
    virtual void line(unsigned long, const vec3_t &, const vec3_t &) = 0;  // vslot 37
    virtual void line_strip(unsigned long, const vec3_t *, int) = 0;  // vslot 38
    P3_API virtual int max_texture_size();  // vslot 39
    virtual void frustum(rect_t *, float, float, float) = 0;  // vslot 40
    virtual void ortho(rect_t *, float, float, float) = 0;  // vslot 41
    unsigned int svbuffer_count;  // 0x4c08
    r_buffer_t **svbuffer_list;  // 0x4c0c
    unsigned int dvbuffer_count;  // 0x4c10
    r_buffer_t **dvbuffer_list;  // 0x4c14
    unsigned int sibuffer_count;  // 0x4c18
    r_buffer_t **sibuffer_list;  // 0x4c1c
    unsigned int dibuffer_count;  // 0x4c20
    r_buffer_t **dibuffer_list;  // 0x4c24
    P3_API virtual void free_packet(rpacket_t *const ) {}  // vslot 42, inline: folded with world_e::vis_draw
    P3_API r_buffer_t *bm_get_free_vb(unsigned int, unsigned int, bool);
    P3_API r_buffer_t *bm_get_free_ib(unsigned int, unsigned int, bool);
    P3_API void reset_state(r_state_t *);
    virtual void update_state(r_state_t *, unsigned int) = 0;  // vslot 43
    unsigned char verify_transform(void); // bool?
    void decode_state(unsigned int);
    P3_API void render_bucket(r_bucket_t *const );
    virtual void prune_v(void) = 0;  // vslot 44
    virtual void recache_v(unsigned int) = 0;  // vslot 45
    virtual void recache_i(void) = 0;  // vslot 46
    P3_API virtual bool gprocess(cspass_t::s_t *);  // vslot 47
    P3_API virtual void set_projection(projection_mode_t);  // vslot 48
    P3_API void set_projection_changed();
    virtual void hw_pass_context(unsigned int) = 0;  // vslot 49
    virtual void hw_load(c_item_t *) = 0;  // vslot 50
    virtual void hw_free(c_item_t *) = 0;  // vslot 51
    P3_API virtual void hw_shd_load(c_item_t *);  // vslot 52
    P3_API virtual void hw_shd_free(c_item_t *);  // vslot 53
    virtual void begin_frame(void) = 0;  // vslot 54
    virtual void end_frame(void) = 0;  // vslot 55
    void set_time(float);
    float get_time(void);
    float get_texel_offset(void);
    r_stats_t *get_stats_cur(void);
    const r_stats_t *get_stats(void);
protected:
    virtual void hw_flush(void) = 0;  // vslot 56
    P3_API void compile_gp(sinst_t *, int, inst_t *);
    P3_API void compile_rs(sinst_t *, int, pass_t *, inst_t *);
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 0)
};

struct r_geomentry_t {  // size 0x50, CV 0x1855
    unsigned int vertex_flags;  // 0x0
    unsigned int packet_flags;  // 0x4
    unsigned int proto_flags;  // 0x8
    float time;  // 0xc
    g_type type;  // 0x10
    c_item_t *shader;  // 0x14
    unsigned int vertex_count;  // 0x18
    unsigned int index_count;  // 0x1c
    vec3_t *point[1];  // 0x20
    unsigned long *diffuse[1];  // 0x24
    unsigned long *specular[1];  // 0x28
    vec2_t *coord[2];  // 0x2c
    vec3_t *normal[1];  // 0x34
    unsigned short *index;  // 0x38
    vec3_t center;  // 0x3c
    float radius;  // 0x48
    unsigned long color;  // 0x4c
    // compiler generated: r_geomentry_t, operator=
};

class r_pool_t {  // size 0x18, CV 0x185f
public:
    const r_pool_ops *ops;  // 0x0
    vptrlist_t bucket_queue;  // 0x4
    // compiler generated: r_pool_t, ~r_pool_t, __vecDelDtor
};

struct r_pool_ops {  // size 0x18, CV 0x1863
    const char *descr;  // 0x0
    const char *name;  // 0x4
    int prio;  // 0x8
    void (*insert)(r_pool_t *const, r_proto_t *const);  // 0xc
    void (*pre_render)(r_pool_t *const);  // 0x10
    void (*post_render)(r_pool_t *const);  // 0x14
};

P3_API void r_ops_init();
P3_IF(int, rend_get_light_set, (const vec3_t &, float, light_e ***, int, bool));  // also here: .bss order of client.dll
#endif
