// snd_device_t with the vtable order that ds8.dll proves: the imports of unchanged slots name 13, 14, 25, 34..37, the
// overrides of slots 8, 9, 15, 16, 20, 21 are told apart by argument count and content. p3_device.h has these permuted.
#ifndef SND_DEVICE_H
#define SND_DEVICE_H
#define snd_device_t snd_device_unordered_t
#include "p3/p3_device.h"
#undef snd_device_t
#include "p3/p3_types.h"

class snd_device_t : public hw_device_t {
public:
	P3_API virtual bool restart();  // vslot 7
	P3_API virtual const char *get_name();  // vslot 8
	P3_API virtual const char *get_hardware_name();  // vslot 9
	P3_API virtual void *ci_mem_load(c_item_t *);  // vslot 10
	P3_API virtual void ci_mem_free(c_item_t *);  // vslot 11
	P3_API virtual void ci_mem_move(c_item_t *, void *);  // vslot 12
	P3_API virtual void ci_hw_load(c_item_t *);  // vslot 13
	P3_API virtual void ci_hw_free(c_item_t *);  // vslot 14
	P3_API virtual int snd_add_sound(snd_element_t *);  // vslot 15
	P3_API virtual void snd_rem_sound(snd_element_t *);  // vslot 16
	P3_API virtual void snd_precache_data(c_item_t *, unsigned int);  // vslot 17
	P3_API virtual void snd_precache_sound(snd_element_t *);  // vslot 18
	P3_API virtual void snd_listener(const vec3_t &, const matrix_t &, const vec3_t &);  // vslot 19
	P3_API virtual void snd_absorption(float);  // vslot 20
	P3_API virtual void snd_distance_factor(float);  // vslot 21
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
	P3_API virtual void snd_update_hw_flags(snd_element_t *);  // vslot 35
	P3_API virtual void snd_update_hw_data(snd_element_t *);  // vslot 36
	P3_API virtual void snd_update_local(snd_element_t *);  // vslot 37
	P3_API virtual void snd_dev_info();  // vslot 38
	P3_API virtual int snd_get_stream_length(snd_element_t *);  // vslot 39
	P3_API virtual float snd_get_stream_length_sec(snd_element_t *);  // vslot 40
	P3_API virtual int snd_get_stream_position(snd_element_t *);  // vslot 41
	P3_API virtual float snd_get_stream_position_sec(snd_element_t *);  // vslot 42
	P3_API virtual void snd_set_stream_position(snd_element_t *, int);  // vslot 43
	P3_API snd_device_t();
	P3_API virtual ~snd_device_t();
	P3_API virtual bool init();
	P3_API virtual void shutdown();
};

#endif
