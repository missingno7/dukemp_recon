#ifndef P3_DEVICE_H
#define P3_DEVICE_H
#include "p3_types.h"

class hw_device_t {  // size 0x14, CV 0x149d
    // vfptr introduced here
public:
    hw_state state;  // 0x4
    hw_type type;  // 0x8
    unsigned char detected;  // 0xc
    const char *ref_name;  // 0x10
    P3_API hw_device_t();
    hw_device_t(const hw_device_t &);
    P3_API virtual ~hw_device_t();  // vslot 0
    P3_API virtual bool detect();  // vslot 1
    P3_API virtual bool init();  // vslot 2
    P3_API virtual void shutdown();  // vslot 3
    P3_API virtual void suspend();  // vslot 4
    P3_API virtual void revive();  // vslot 5
    P3_API virtual void handler();  // vslot 6
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 0)
};

class inp_device_t : public hw_device_t {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API virtual void set_active(bool);  // vslot 7
    P3_API virtual void process_input();  // vslot 8
    P3_API virtual void change_force(int, int, int);  // vslot 9
    P3_API virtual bool joy_force_cap(int);  // vslot 10 (order within an identical-code group unknown)
    P3_API virtual bool joy_switch(int);  // vslot 11 (order within an identical-code group unknown)
    P3_API virtual bool start_force(int);  // vslot 12 (order within an identical-code group unknown)
    P3_API virtual bool joy_get_name(int, char *, int);  // vslot 13
    P3_API virtual int joy_get_count();  // vslot 14
    P3_API virtual bool stop_force(int);  // vslot 15 (order within an identical-code group unknown)
    P3_API inp_device_t();
    P3_API virtual ~inp_device_t();
};

class snd_device_t : public hw_device_t {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API virtual bool restart();  // vslot 7
    P3_API virtual const char *get_hardware_name();  // vslot 8 (order within an identical-code group unknown)
    P3_API virtual const char *get_name();  // vslot 9 (order within an identical-code group unknown)
    P3_API virtual void *ci_mem_load(c_item_t *);  // vslot 10
    P3_API virtual void ci_mem_free(c_item_t *);  // vslot 11
    P3_API virtual void ci_mem_move(c_item_t *, void *);  // vslot 12
    P3_API virtual void ci_hw_free(c_item_t *);  // vslot 13 (order within an identical-code group unknown)
    P3_API virtual void ci_hw_load(c_item_t *);  // vslot 14 (order within an identical-code group unknown)
    P3_API virtual int snd_add_sound(snd_element_t *);  // vslot 15 (order within an identical-code group unknown)
    P3_API virtual void snd_absorption(float);  // vslot 16 (order within an identical-code group unknown)
    P3_API virtual void snd_precache_data(c_item_t *, unsigned int);  // vslot 17
    P3_API virtual void snd_precache_sound(snd_element_t *);  // vslot 18
    P3_API virtual void snd_listener(const vec3_t &, const matrix_t &, const vec3_t &);  // vslot 19
    P3_API virtual void snd_distance_factor(float);  // vslot 20 (order within an identical-code group unknown)
    P3_API virtual void snd_rem_sound(snd_element_t *);  // vslot 21 (order within an identical-code group unknown)
    P3_API virtual void snd_pause(snd_element_t *);  // vslot 22
    P3_API virtual void snd_resume(snd_element_t *);  // vslot 23
    P3_API virtual int snd_playing(snd_element_t *);  // vslot 24
    P3_API virtual void snd_priofactor(snd_element_t *, float);  // vslot 25
    P3_API virtual void snd_position(snd_element_t *, const vec3_t &);  // vslot 26
    P3_API virtual void snd_velocity(snd_element_t *, const vec3_t &);  // vslot 27
    P3_API virtual void snd_direction(snd_element_t *, const vec3_t &);  // vslot 28
    P3_API virtual void snd_volume(snd_element_t *, float);  // vslot 29
    P3_API virtual void snd_distances(snd_element_t *, float, float);  // vslot 30
    P3_API virtual void snd_rate(snd_element_t *, float);  // vslot 31
    P3_API virtual void snd_occlusion(snd_element_t *, float);  // vslot 32
    P3_API virtual void snd_obstruction(snd_element_t *, float);  // vslot 33
    P3_API virtual void snd_room_type(snd_element_t *, room_type_t);  // vslot 34
    P3_API virtual void snd_update_hw_flags(snd_element_t *);  // vslot 35 (order within an identical-code group unknown)
    P3_API virtual void snd_update_hw_data(snd_element_t *);  // vslot 36
    P3_API virtual void snd_update_local(snd_element_t *);  // vslot 37 (order within an identical-code group unknown)
    P3_API virtual void snd_dev_info();  // vslot 38
    P3_API virtual int snd_get_stream_length(snd_element_t *);  // vslot 39
    P3_API virtual float snd_get_stream_length_sec(snd_element_t *);  // vslot 40
    P3_API virtual int snd_get_stream_position(snd_element_t *);  // vslot 41 (order within an identical-code group unknown)
    P3_API virtual float snd_get_stream_position_sec(snd_element_t *);  // vslot 42
    P3_API virtual void snd_set_stream_position(snd_element_t *, int);  // vslot 43
    P3_API snd_device_t();
    P3_API virtual ~snd_device_t();
    P3_API virtual bool init();
    P3_API virtual void shutdown();
};

#endif
