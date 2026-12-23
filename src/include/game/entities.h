// Local copy of p3/p3_entities.h with corrected virtual function order (tools/classgen.py: engine_order).
#ifndef P3_ENTITIES_H
#define P3_ENTITIES_H
#include "p3/p3_types.h"
#include "p3/p3_entity.h"
#include "p3/logic_e.h"
#include "p3/texture_e.h"
#include "p3/p3_evalue.h"

class light_e : public object_e {  // size 0xa80, CV 0x15be
protected:
    float flare_power;  // 0xa14
public:
    P3_API virtual evalue_def_t *get_evalue_root();
    char flare_name[64];  // 0xa18
    unsigned char flare_use;  // 0xa58
    float flare_size;  // 0xa5c
    float flare_brightness;  // 0xa60
    float flare_attenuation;  // 0xa64
    float flare_alpha;  // 0xa68
    c_item_t *flare_shader;  // 0xa6c
    unsigned int change;  // 0xa70
    float pre_luminance;  // 0xa74
    float flare_ramp;  // 0xa78
    light_e *chain_next;  // 0xa7c
    P3_API light_e();
    light_e(const light_e &);
    P3_API virtual void handler();
    P3_API virtual void init();
    P3_API virtual void destroy();
    P3_API virtual void luminate(unsigned long *, const unsigned long *, const vec3_t *, const vec3_t *, int, const matrix_t &, const vec3_t &, light_qual_t);  // vslot 94
    P3_API virtual void update(r_proto_t *const , hbmp_t *, hbmp_t *, const matrix_t &);  // vslot 95
    P3_API virtual void pre_draw();
    P3_API virtual void draw(const vec3_t &);
    P3_API virtual void physics();
    P3_API virtual const char *get_default_name() { return "light"; }
    P3_API virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
    P3_API virtual void edit_set_initial(evalue_def_t *, int);
    P3_API virtual bool edit_evalue_valid(evalue_def_t *);
    P3_API static evalue_def_t evd_position;
    P3_API static evalue_def_t evd_lens_flare;
    P3_API static evalue_def_t evd_flare_name;
    P3_API static evalue_def_t evd_flare_size;
    P3_API static evalue_def_t evd_flare_brightness;
    P3_API static evalue_def_t evd_flare_attenuation;
    P3_API static evalue_def_t evd_target;
    P3_API static evalue_def_t evd_color;
    P3_API static evalue_def_t evd_fov;
    P3_API static evalue_def_t evd_attenuation;
    P3_API static evalue_def_t evd_resource;
    P3_API static evalue_def_t evd_intensity;
    P3_API static evalue_def_t evd_luminance;
    P3_API static evalue_def_t evd_distance;
    P3_API static evalue_def_t evd_light_envelope;
    P3_API static evalue_def_t evd_cast_shadow;
    P3_API static evalue_def_t evd_enlight_object;
    static evalue_def_t evd_radiosity;
    P3_API static evalue_def_t evd_separate_map;
    static evalue_def_t *last_evalue_def(void);
    // compiler generated: operator=, ~light_e, __local_vftable_ctor_closure, __vecDelDtor (vslot 2)
};

class world_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    int unk_a14;  // 0xa14
    c_item_t *lightmap_item;  // 0xa18: lightmap
    c_item_t *visible_item;  // 0xa1c: vtree.bsp
    int unk_a20;  // 0xa20
    c_item_t *mesh_item;  // 0xa24: mesh.gdt
    c_item_t *texture_item;  // 0xa28: textures (inferred)
    c_item_t *box_item;  // 0xa2c: aabb.bsp
    int unk_a30;  // 0xa30
    int unk_a34;  // 0xa34
    char path[64];  // 0xa38
    bool unk_a78;  // 0xa78
    P3_API virtual bool is_point();  // vslot 94
    P3_API virtual void stencil_portals();  // vslot 95 (order within an identical-code group unknown)
    P3_API virtual void build_visible(const vec3_t &);  // vslot 96 (order within an identical-code group unknown)
    P3_API virtual void dispose_visible();  // vslot 97 (order within an identical-code group unknown)
    P3_API virtual void vis_insert(object_e *);  // vslot 98 (order within an identical-code group unknown)
    P3_API virtual void vis_remove(object_e *);  // vslot 99 (order within an identical-code group unknown)
    P3_API virtual void vis_draw(const vec3_t &);  // vslot 100
    P3_API virtual bool visible(void *, unsigned int, const vec3_t *const );  // vslot 102 (order within an identical-code group unknown)
    P3_API virtual bool visible(const vec3_t &, unsigned int, const vec3_t *const );  // vslot 101 (order within an identical-code group unknown)
    P3_API world_e();
    P3_API virtual ~world_e();
    P3_API virtual void compute_bbox();
    P3_API virtual void compute_bsphere();
    P3_API virtual const char *get_default_name() { return "world"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API virtual void handler();
    P3_API c_item_t *load_item(const char *);
    P3_API static evalue_def_t evd_path;
    static evalue_def_t *last_evalue_def(void) { return &evd_path; }  // inferred: records of derived classes are initialised at run time
};

class area_e : public world_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    c_item_t *bsp_item;  // 0xa7c
    int resource;  // 0xa80
    int unk_a84;  // 0xa84
    P3_API virtual float inside_dist(const vec3_t &, const vec3_t &);  // vslot 103 (order within an identical-code group unknown)
    P3_API virtual float inside_intensity(float);  // vslot 104
    P3_API virtual unsigned long inside_color(float);  // vslot 105
    P3_API virtual float ref_dist(const vec3_t &, const vec4_t &);  // vslot 106 (order within an identical-code group unknown)
    P3_API virtual float ref_inside_dist(const vec3_t &, const vec4_t &);  // vslot 107 (order within an identical-code group unknown)
    P3_API virtual void transform(matrix_t *);  // vslot 108
    P3_API virtual void get_range(vec3_t *, vec3_t *);  // vslot 109
    P3_API area_e();
    P3_API virtual ~area_e();
    P3_API virtual void draw(const vec3_t &);
    P3_API virtual unsigned int edit_get_color();
    P3_API bsp_entry_t *get_bsp();
    P3_API virtual const char *get_default_name() { return "area"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API bool inside(const vec3_t &);
    P3_API virtual void pre_init();
    P3_API bool ref_inside(const vec3_t &);
    P3_API static evalue_def_t evd_resource;
};

class camera_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    object_e *target;  // 0xa14
    P3_API virtual void attach(object_e *);  // vslot 94
    P3_API virtual void detach();  // vslot 95
    P3_API camera_e();
    P3_API virtual ~camera_e();
    P3_API virtual const char *get_classname() { return "camera"; }
    P3_API virtual const char *get_default_name() { return "camera"; }
    P3_API virtual void update_local_transforms();
};

class decal_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    unsigned int type_class;  // 0xa14
    float die_time;  // 0xa18, negative: lives on
    char script[64];  // 0xa1c
    P3_API virtual void new_at(const colldesc_t *, void *, bool);  // vslot 94 (order within an identical-code group unknown)
    P3_API virtual void new_at_exact(const colldesc_t *, void *, bool);  // vslot 95 (order within an identical-code group unknown)
    P3_API virtual bool remove(int);  // vslot 96
    P3_API virtual int remove_from(tmatcher_t *);  // vslot 97
    P3_API virtual void die();  // vslot 98
    P3_API decal_e();
    P3_API virtual void destroy();
    P3_API virtual const char *get_classname();
    P3_API virtual const char *get_default_name() { return "decal_generic"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API const char *get_script();
    P3_API virtual void handler();
    P3_API virtual void init();
    P3_API void set_script(const char *);
    P3_API static evalue_def_t evd_type_class;
};

class entry_point_e : public world_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    entry_point_e *dest;  // 0xa7c, the other side (inferred)
    axial_t dest_axial;  // 0xa80
    P3_API virtual void retransform(axial_t *);  // vslot 103
    P3_API virtual void retransform_dest(axial_t *, object_e *);  // vslot 104
    P3_API entry_point_e();
};

class force_e : public object_e {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API virtual float force(vec3_t *);  // vslot 94
    P3_API force_e();
};

class inventory_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    int unk_a14;  // 0xa14
    int unk_a18;  // 0xa18
    int unk_a1c;  // 0xa1c
    int unk_a20;  // 0xa20
    int unk_a24;  // 0xa24
    P3_API virtual void desktop_draw();  // vslot 94
    P3_API virtual void use(unsigned long);  // vslot 95
    P3_API inventory_e();
    P3_API virtual void draw(const vec3_t &);
    P3_API virtual const char *get_classname();
};

class particle_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    char bitmap[64];  // 0xa14
    float x_scale;  // 0xa54
    float y_scale;  // 0xa58
    int max_particles;  // 0xa5c
    c_item_t *item;  // 0xa60
    int count;  // 0xa64
    particle_t *particles;  // 0xa68, max_particles nodes followed by as many sprites
    particle_t *used;  // 0xa6c
    particle_t *unused;  // 0xa70
    sprite_t *sprites;  // 0xa74
    P3_API virtual void react();  // vslot 94
    P3_API particle_e();
    P3_API virtual ~particle_e();
    P3_API virtual void destroy();
    P3_API virtual void draw(const vec3_t &);
    P3_API void free_particle(particle_t *);
    P3_API virtual const char *get_default_name() { return "particle"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API particle_t *get_particle();
    P3_API virtual void handler();
    P3_API virtual void init();
    P3_API virtual void physics();
    P3_API static evalue_def_t evd_bitmap;
    P3_API static evalue_def_t evd_max_particles;
    P3_API static evalue_def_t evd_x_scale;
    P3_API static evalue_def_t evd_y_scale;
};

class sound_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    char file[64];  // 0xa14
    int volume;  // 0xa54, percent
    bool ambient;  // 0xa58
    bool looped;  // 0xa59
    bool streamed;  // 0xa5a
    bool start_running;  // 0xa5b
    bool multi_play;  // 0xa5c
    float min_dist;  // 0xa60
    float max_dist;  // 0xa64
    float rate;  // 0xa68
    unsigned int flags;  // 0xa6c, for snd_new
    vptrlist_t sounds;  // 0xa70
    pin_t active;  // 0xa84
    P3_API virtual void play();  // vslot 94
    P3_API virtual void stop();  // vslot 95
    P3_API sound_e();
    P3_API virtual ~sound_e();
    P3_API virtual void destroy();
    P3_API virtual void draw(const vec3_t &);
    P3_API virtual bool edit_check_me(char *, int);
    P3_API virtual bool edit_evalue_valid(evalue_def_t *);
    P3_API virtual bool edit_val_changed(const char *, int, const char *, const char *);
    P3_API virtual const char *get_default_name() { return "sound"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API virtual void handler();
    P3_API virtual void init();
    P3_API virtual void restore_user_state(void *);
    P3_API virtual void store_user_state(void *);
    P3_API virtual void system();
    P3_API static evalue_def_t evd_ambient;
    P3_API static evalue_def_t evd_file;
    P3_API static evalue_def_t evd_looped;
    P3_API static evalue_def_t evd_max_dist;
    P3_API static evalue_def_t evd_min_dist;
    P3_API static evalue_def_t evd_multi_play;
    P3_API static evalue_def_t evd_position;
    P3_API static evalue_def_t evd_rate;
    P3_API static evalue_def_t evd_start_running;
    P3_API static evalue_def_t evd_streamed;
    P3_API static evalue_def_t evd_volume;
};

class spawnpoint_e : public object_e {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API spawnpoint_e();
    P3_API virtual const char *get_default_name() { return "spawn_point"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API static evalue_def_t evd_rotation;
    static evalue_def_t *last_evalue_def(void) { return &evd_rotation; }  // inferred: records of derived classes are initialised at run time
};

class startpos_e : public spawnpoint_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    bool deathmatch;  // 0xa14
    bool cooperative;  // 0xa15
    P3_API startpos_e();
    P3_API virtual ~startpos_e();
    P3_API virtual const char *get_default_name() { return "start_pos"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API static evalue_def_t evd_cooperative;
    P3_API static evalue_def_t evd_deathmatch;
};

P3_UNPROVEN(light_envelope_name);  // data, type unknown
#endif
