#ifndef P3_LIGHT_E_H
#define P3_LIGHT_E_H
#include "p3_entity.h"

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

#endif
