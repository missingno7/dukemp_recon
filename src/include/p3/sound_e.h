#ifndef P3_SOUND_E_H
#define P3_SOUND_E_H
#include "p3_entity.h"
#include "p3_evalue.h"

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

#endif
