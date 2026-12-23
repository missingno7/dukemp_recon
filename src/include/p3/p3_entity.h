#ifndef P3_ENTITY_H
#define P3_ENTITY_H
#include "p3_types.h"
#include "p3_containers.h"
#include "p3_math.h"

struct edit_draw_command_t {  // size 0x10, CV 0x13a6
    edit_draw_type_t type;  // 0x0
    int offset;  // 0x4
    int count;  // 0x8
    unsigned int color;  // 0xc
};

class entity_base_t {  // size 0x74, CV 0x1427
    // vfptr introduced here
public:
    P3_API virtual evalue_def_t *get_evalue_root();  // vslot 0
    P3_API virtual const char *get_classname();  // vslot 1
    P3_API entity_base_t();
    entity_base_t(const entity_base_t &);
    P3_API virtual ~entity_base_t();  // vslot 2
    P3_API virtual void pre_destructor();  // vslot 3
    char name[64];  // 0x4
    unsigned int name_hash;  // 0x44
    unsigned int type;  // 0x48
    unsigned int type_user;  // 0x4c
    int refs;  // 0x50
    unsigned char spawn;  // 0x54
    unsigned char replicable;  // 0x55
    void *kill_fn;  // 0x58
    pin_t *pin_root;  // 0x5c
    entity_base_t *owner;  // 0x60
    entity_base_t *child_list;  // 0x64
    entity_base_t *next_in_context;  // 0x68
    entity_base_t *prev_in_context;  // 0x6c
    entity_base_t *link;  // 0x70
    P3_API virtual void add_child(entity_base_t *);  // vslot 4
    P3_API virtual void remove_child(entity_base_t *);  // vslot 5
    void lock(void);  // body: prism3d/physics.h
    void unlock(void);  // body: prism3d/physics.h
    P3_API pin_t *next_pin(pin_t *, bool *);
    P3_API bool parent_type(unsigned __int64);
    P3_API bool match_type_user(unsigned long, int);
    P3_API evalue_def_t *get_evalue_def(const char *);
    P3_API unsigned int get_value(const char *, unsigned int, char *, unsigned int);
    P3_API bool set_value(const char *, const char *);
    P3_API bool set_value(const char *, long, const char *);
    P3_API int set_value_table(const char *, const char *);
    P3_API bool set_value_size(evalue_def_t *, unsigned int);
    P3_API bool set_value_size(const char *, unsigned int);
    P3_API void free_evalue_table(evalue_def_t *);
    unsigned char edit_evalue_valid(const char *); // bool?
    P3_API virtual bool edit_evalue_valid(evalue_def_t *);  // vslot 6 (inferred: hole in the slot numbering, overridden below)
    P3_API virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);  // vslot 7
    P3_API virtual void edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &);  // vslot 8
    P3_API virtual bool edit_draw_icon();  // vslot 9
    P3_API virtual void edit_set_initial(evalue_def_t *, int);  // vslot 10
    P3_API virtual void edit_init();  // vslot 11
    P3_API virtual bool edit_val_changed(const char *, int, const char *, const char *);  // vslot 12
    P3_API virtual void edit_destroy();  // vslot 13
    P3_API virtual unsigned int edit_get_color();  // vslot 14
    P3_API virtual unsigned int edit_camera_ctrl();  // vslot 15
    P3_API virtual bool edit_get_camera(vec3_t *, vec3_t *, float *, float);  // vslot 16
    P3_API virtual bool edit_check_me(char *, int);  // vslot 17
    P3_API virtual bool edit_save(void *, const char *, int, vec3_t *, void (__cdecl *)(void *, const char *, ...));  // vslot 18
    P3_API virtual void edit_post_save(void *, const char *, int, vec3_t *, void (__cdecl *)(void *, const char *, ...));  // vslot 19
    P3_API pin_t *get_pin(const char *);
    P3_API bool set_pin(const char *, unsigned long, unsigned long, long);
    P3_API void set_name(const char *);
    P3_API void set_namef(const char *, ...);
    P3_API virtual const char *get_default_name();  // vslot 20
    P3_API void regp(pin_t *, const char *);
    P3_API void unregp(pin_t *);
    P3_API virtual bool copy_from(entity_base_t *);  // vslot 21
    P3_API static evalue_def_t evd_name;
    static evalue_def_t *last_evalue_def(void) { return &evd_name; }
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 2)
};

class cdata_t {  // size 0x8, CV 0x14b9
public:
    cdata_t *next;  // 0x0
    unsigned short count;  // 0x4
    unsigned short material_idx;  // 0x6
    vec4_t planes[0];  // 0x8
    // compiler generated: cdata_t, operator=
};

struct rpl_data_t {  // size 0x40, CV 0x1512
    char script_name[64];  // 0x0
};

struct latch_t {  // inferred; data waiting for the next network packet
    unsigned short size;
    char data[64];
};

class entity_t : public entity_base_t {  // size 0xe4, CV 0x151e
public:
    P3_API virtual evalue_def_t *get_evalue_root();
    int uid;  // 0x74
    int sid;  // 0x78
    int tid;  // 0x7c
    int run_level;  // 0x80
    ent_role_t c_role;  // 0x84
    ent_role_t s_role;  // 0x88
    unsigned char run_visible;  // 0x8c
    ent_signal_t pending_signal;  // 0x90
    unsigned char serialize_request;  // 0x94
    unsigned char tc_handler : 1;  // 0x95.0
    unsigned char storeable_state : 1;  // 0x95.1
    unsigned char is_root : 1;  // 0x95.2
    unsigned char replicated : 1;  // 0x95.3
    unsigned char srv_replicated : 1;  // 0x95.4
    unsigned char have_pre_draw : 1;  // 0x95.5
    rpl_data_t *rpl_data;  // 0x98
    entity_t *next;  // 0x9c
    entity_t *prev;  // 0xa0
    entity_t *llist;  // 0xa4
    vptrlist_t inventory;  // 0xa8
    vdatalist_t reliable_latch;  // 0xbc
    vdatalist_t unreliable_latch;  // 0xcc
    ent_state_t state;  // 0xdc
    entity_proc_t *server;  // 0xe0
    double get_time() const;  // existence and name inferred, body: game/game.h
    double get_tdelta() const;  // same
    P3_API entity_t();
    entity_t(const entity_t &);
    P3_API virtual ~entity_t();
    P3_API virtual void handler();  // vslot 22
    P3_API virtual void c_handler();  // vslot 23
    P3_API virtual void s_handler();  // vslot 24
    P3_API virtual void system();  // vslot 25
    P3_API virtual void sig_system();  // vslot 26
    P3_API virtual void post_construct();  // vslot 27
    P3_API virtual void pre_init();  // vslot 28
    P3_API virtual void init();  // vslot 29
    P3_API virtual void post_init();  // vslot 30
    P3_API virtual void pre_destroy();  // vslot 31
    P3_API virtual void destroy();  // vslot 32
    P3_API virtual void post_destroy();  // vslot 33
    P3_API virtual void pre_init_all();  // vslot 34
    P3_API virtual void init_all();  // vslot 35
    P3_API virtual void post_init_all();  // vslot 36
    P3_API virtual void pre_destroy_all();  // vslot 37
    P3_API virtual void destroy_all();  // vslot 38
    P3_API virtual void post_destroy_all();  // vslot 39
    P3_API void do_init();
    P3_API void do_destroy();
    P3_API virtual void client_init();  // vslot 40
    P3_API virtual void client_destroy();  // vslot 41
    P3_API virtual void proc_insert();  // vslot 42
    P3_API virtual void proc_remove();  // vslot 43
    P3_API virtual void pre_draw();  // vslot 44
    P3_API virtual void draw(const vec3_t &);  // vslot 45
    P3_API virtual void use(entity_t *);  // vslot 46
    P3_API virtual bool alive();  // vslot 47
    P3_API virtual void pin_io();  // vslot 48
    P3_API void signal(ent_signal_t);
    P3_API virtual void possess(entity_t *);  // vslot 49
    P3_API virtual void drop(entity_t *);  // vslot 50
    P3_API virtual void possessed();  // vslot 51
    P3_API virtual void dropped();  // vslot 52
    P3_API virtual void drop_all();  // vslot 53
    P3_API entity_t *make_llist();
    P3_API virtual void store_state(void *);  // vslot 54
    P3_API virtual void restore_state(void *);  // vslot 55
    P3_API virtual void store_user_state(void *);  // vslot 56
    P3_API virtual void restore_user_state(void *);  // vslot 57
    P3_API virtual void net_send_state(void *);  // vslot 58
    P3_API virtual void net_receive_state(void *);  // vslot 59
    P3_API virtual void net_send_user_state(void *);  // vslot 60
    P3_API virtual void net_receive_user_state(void *);  // vslot 61
    P3_API virtual void net_send_update();  // vslot 62
    P3_API virtual void net_recv_update(bool);  // vslot 63
    P3_API long net_send(const void *, unsigned int, bool);
    long net_send_u8(unsigned char v, bool reliable) { return net_send(&v, sizeof(v), reliable); }
    long net_send_u16(unsigned short v, bool reliable) { return net_send(&v, sizeof(v), reliable); }
    long net_send_u32(unsigned long v, bool reliable) { return net_send(&v, sizeof(v), reliable); }
    P3_API long net_receive(void *, unsigned int);
    long net_receive_u8(unsigned char *v) { return net_receive(v, sizeof(*v)); }
    long net_receive_u16(unsigned short *v) { return net_receive(v, sizeof(*v)); }
    long net_receive_u32(unsigned long *v)	// body inferred: the bytes are stored one by one
    {
        unsigned long t;
        long r = net_receive(&t, sizeof(t));
        ((unsigned char *)v)[0] = (unsigned char)t;
        ((unsigned char *)v)[1] = (unsigned char)(t >> 8);
        ((unsigned char *)v)[2] = (unsigned char)(t >> 16);
        ((unsigned char *)v)[3] = (unsigned char)(t >> 24);
        return r;
    }
    P3_API void message(const char *, ...);
    P3_API void warning(const char *, ...);
    P3_API void error(const char *, ...);
    P3_API void verbose(const char *, ...);
    P3_API void vmessage(const char *, char *);
    P3_API void vwarning(const char *, char *);
    P3_API void verror(const char *, char *);
    P3_API void vverbose(const char *, char *);
    P3_API static evalue_def_t evd_run_visible;
    static evalue_def_t *last_evalue_def(void) { return &evd_run_visible; }
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 2)
};

class mass_t {  // size 0x3dc, CV 0x1577
public:
    P3_API mass_t();
    axial_t axial;  // 0x0
    vec3_t acked_position;  // 0x80
    vec3_t w_position;  // 0x8c
    vec3_t r_position;  // 0x98
    quat_t o_rotation;  // 0xa4
    vec3_t c_rotation;  // 0xb4
    vec3_t acceleration;  // 0xc0
    vec3_t position_velocity;  // 0xcc
    vec3_t rotation_velocity;  // 0xd8
    vec3_t physics_delta;  // 0xe4
    vec3_t movement_delta;  // 0xf0
    vec3_t external_delta;  // 0xfc
    object_e *external_object;  // 0x108
    quat_t rotation_delta;  // 0x10c
    quat_t qrotation_velocity;  // 0x11c
    tmatcher_t coll_matcher;  // 0x12c
    tmatcher_t stop_matcher;  // 0x150
    tmatcher_t coll_imatcher;  // 0x174
    tmatcher_t stop_imatcher;  // 0x198
    int slide_hops;  // 0x1bc
    int stair_height;  // 0x1c0
    vec3_t dimensions;  // 0x1c4
    float dimensions_yred;  // 0x1d0
    vec3_t walkable_norm;  // 0x1d4
    float walkable_epsi;  // 0x1e0
    float weight;  // 0x1e4
    float volume;  // 0x1e8
    unsigned char physics;  // 0x1ec
    unsigned char coll_exact;  // 0x1ed
    unsigned char coll_rough;  // 0x1ee
    unsigned char steady;  // 0x1ef
    unsigned char blocked;  // 0x1f0
    int priority;  // 0x1f4
    float radius;  // 0x1f8
    bbox_t bbox;  // 0x1fc
    bsphere_t bsphere;  // 0x3ac
    vec4_t q_rotation;  // 0x3cc
    // compiler generated: operator=, ~mass_t, __vecDelDtor
};

class light_t : public mass_t {  // size 0x434, CV 0x1575
public:
    P3_API light_t();
    vec3_t target;  // 0x3dc
    vec3_t direction;  // 0x3e8
    vec3_t color;  // 0x3f4
    float intensity;  // 0x400
    float luminance;  // 0x404
    float distance;  // 0x408
    float fov;  // 0x40c
    int attenuation;  // 0x410
    int light_envelope;  // 0x414
    float bound_radius;  // 0x418
    unsigned long scale;  // 0x41c
    int resource_idx;  // 0x420
    unsigned char cast_shadow;  // 0x424
    unsigned char enlight_object;  // 0x425
    unsigned char separate_map;  // 0x426
    float cf[3];  // 0x428
    P3_API void compute_bounding_sphere();
    P3_API float get_distance(float);
    P3_API float get_luminance(float);
    P3_API float get_luminance_sq(float);
    P3_API float get_intensity(float, float);
    // compiler generated: operator=, ~light_t, __vecDelDtor
};

// Element of object_e::force_table. The names are ours.
struct object_force_t {
	vec3_t force;
	int unk_c;
	float time;
};

class object_e : public entity_t {  // size 0xa14, CV 0x156e
public:
    vdatalist_t force_table;  // 0xe4
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API void force_insert(const vec3_t &, float);
    P3_API void force_process(float);
    P3_API void force_clear();
    light_t mass;  // 0xf4
    mass_t cmass;  // 0x528
    float time_stamp;  // 0x904
    unsigned char have_physics_correction : 1;  // 0x908.0
    unsigned char useable;  // 0x909
    float forward_speed;  // 0x90c
    float backward_speed;  // 0x910
    float strafe_speed;  // 0x914
    float yaw_speed;  // 0x918
    float pitch_speed;  // 0x91c
    float rotate_speed;  // 0x920
    object_e *chain;  // 0x924
    world_e *world;  // 0x928
    cview_t *client_link;  // 0x92c
    vptrlist_t vis_sectors;  // 0x930
    unsigned char use_vis;  // 0x944
    unsigned char inside_vis;  // 0x945
    unsigned int vis_frame;  // 0x948
    unsigned char use_custom_lights;  // 0x94c
    unsigned int custom_light_count;  // 0x950
    vptrlist_t custom_light_list;  // 0x954
    cdata_t *collision_data;  // 0x968
    accel_table_t accel_table;  // 0x96c
    P3_API object_e();
    object_e(const object_e &);
    P3_API virtual ~object_e();
    P3_API virtual void pre_init();
    P3_API virtual void init();
    P3_API virtual void post_init();
    P3_API virtual void pre_destroy();
    P3_API virtual void handler();
    P3_API virtual const char *get_default_name() { return "object"; }
    P3_API virtual void draw_portals(const vec3_t &, bool);  // vslot 64
    P3_API virtual void draw_child_portals(const vec3_t &, bool);  // vslot 65
    P3_API virtual void set_delta(const vec3_t &);  // vslot 66
    P3_API virtual void set_delta_external(const vec3_t &, object_e *);  // vslot 67
    P3_API virtual void clear_delta();  // vslot 68
    P3_API virtual void physics();  // vslot 69
    P3_API virtual void physics_correction();  // vslot 70
    P3_API virtual bool ray_collide(const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **, int *);  // vslot 71
    P3_API virtual bool ray_test(const vec3_t &, const vec3_t &);  // vslot 72
    P3_API virtual bool clip_vector(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **);  // vslot 73
    P3_API virtual bool clip_point(object_e *, cdata_t *, const vec3_t &, const vec3_t &);  // vslot 74
    P3_API virtual int refl_planes(object_e *, cdata_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *, int);  // vslot 75
    P3_API virtual bool exact_collision(object_e *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, vec4_t *, void **);  // vslot 76
    P3_API virtual bool bv_collision(object_e *, const vec3_t &, const vec3_t &);  // vslot 77
    P3_API virtual void build_collision_data();  // vslot 78
    P3_API virtual void compute_bsphere();  // vslot 79
    P3_API virtual void compute_bbox();  // vslot 80
    P3_API virtual cdata_t *link_clist(const vec3_t &, const vec3_t &, const vec3_t &);  // vslot 81
    P3_API virtual void unlink_clist(cdata_t *);  // vslot 82
    P3_API virtual void clip_delta(vec3_t *);  // vslot 83
    P3_API virtual void clip_rotation(quat_t *);  // vslot 84
    P3_API virtual void process_input(int);  // vslot 85
private:
    unsigned int t_frame;  // 0x984
    unsigned int p_frame;  // 0x988
    unsigned char t_dirty;  // 0x98c
    unsigned char w_pos_dirty;  // 0x98d
protected:
    axial_t cdisp_axial;  // 0x990
    unsigned char cdisp_active;  // 0xa10
public:
    P3_API void copy_parent_transforms();
    P3_API void set_transforms_dirty();
    P3_API virtual void update_local_transforms();  // vslot 86
    P3_API virtual unsigned int update_transforms();  // vslot 87
    P3_API virtual const vec3_t &get_world_pos();  // vslot 88
    void set_world_pos(const vec3_t &);
    P3_API virtual void build_camera_matrices(matrix_t *, matrix_t *);  // vslot 89
    P3_API void add_camera_displacement(axial_t *);
    P3_API virtual void touch(colldesc_t *);  // vslot 90
    P3_API virtual void block(object_e *, object_e *);  // vslot 91
    P3_API virtual void damage(object_e *, float);  // vslot 92
    P3_API virtual unsigned int vis_samplepoints(const vec3_t **);  // vslot 93
    P3_API void to_spawn_point();
    static evalue_def_t evd_use_vis;
    P3_API static evalue_def_t evd_volume;
    P3_API static evalue_def_t evd_weight;
    P3_API static evalue_def_t evd_dimensions;
    P3_API static evalue_def_t evd_position;
    P3_API static evalue_def_t evd_rotation;
    P3_API static evalue_def_t evd_useable;
    static evalue_def_t *last_evalue_def(void) { return &evd_useable; }
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 2)
};

class logic_e : public entity_t {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API logic_e();
    P3_API virtual const char *get_default_name() { return "logic"; }
};

class material_t {  // layout: constructor; class key unknown
public:
    float unk_0;  // 0x0; float: the game stores 1.0f
    int unk_4;  // 0x4
    P3_API material_t();
};

class texture_e : public entity_t {  // layout unknown; base: ctor_call
public:
    P3_API virtual void update();  // vslot 64
    P3_API texture_e();
    P3_API virtual ~texture_e();
    P3_API virtual const char *get_default_name() { return "texture"; }
    P3_API virtual void handler();
};

class particle_texture_e : public texture_e {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API virtual long add_particle(float, float);  // vslot 65
    P3_API virtual void clear_particles();  // vslot 66
    P3_API particle_texture_e();
    P3_API virtual ~particle_texture_e();
    P3_API virtual void handler();
};

#endif
