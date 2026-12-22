#ifndef PRISM3D_SND_H
#define PRISM3D_SND_H
// Sound interface. Function names: export table; layout and member names: inferred.
#include "prism3d/prism3d.h"
#include "p3/p3_math.h"
#include "p3/p3_containers.h"
#include "p3/p3_memory.h"

// p3/p3_device.h lists the virtual functions of an identical-code group in unknown order; the calls in prism3d.exe settle slots 16, 20
// and 21, so the class is declared again here.
#define snd_device_t snd_device_unordered_t
#include "p3/p3_device.h"
#undef snd_device_t

class snd_device_t : public hw_device_t {
public:
	virtual bool restart();                            // vslot 7
	virtual const char *get_hardware_name();
	virtual const char *get_name();
	virtual void *ci_mem_load(c_item_t *);             // vslot 10
	virtual void ci_mem_free(c_item_t *);
	virtual void ci_mem_move(c_item_t *, void *);
	virtual void ci_hw_load(c_item_t *);               // vslot 13
	virtual void ci_hw_free(c_item_t *);
	virtual int snd_add_sound(snd_element_t *);        // vslot 15
	virtual void snd_rem_sound(snd_element_t *);       // vslot 16
	virtual void snd_precache_data(c_item_t *, unsigned int);
	virtual void snd_precache_sound(snd_element_t *);
	virtual void snd_listener(const vec3_t &, const matrix_t &, const vec3_t &);
	virtual void snd_absorption(float);                // vslot 20
	virtual void snd_distance_factor(float);           // vslot 21
	virtual void snd_pause(snd_element_t *);
	virtual void snd_resume(snd_element_t *);
	virtual int snd_playing(snd_element_t *);
	virtual void snd_priofactor(snd_element_t *, float);  // vslot 25
	virtual void snd_position(snd_element_t *, const vec3_t &);
	virtual void snd_velocity(snd_element_t *, const vec3_t &);
	virtual void snd_direction(snd_element_t *, const vec3_t &);
	virtual void snd_volume(snd_element_t *, float);
	virtual void snd_distances(snd_element_t *, float, float);  // vslot 30
	virtual void snd_rate(snd_element_t *, float);
	virtual void snd_occlusion(snd_element_t *, float);
	virtual void snd_obstruction(snd_element_t *, float);
	virtual void snd_room_type(snd_element_t *, room_type_t);
	virtual void snd_update_hw_flags(snd_element_t *);  // vslot 35
	virtual void snd_update_hw_data(snd_element_t *);
	virtual void snd_update_local(snd_element_t *);
	virtual void snd_dev_info();
	virtual int snd_get_stream_length(snd_element_t *);
	virtual float snd_get_stream_length_sec(snd_element_t *);  // vslot 40
	virtual int snd_get_stream_position(snd_element_t *);
	virtual float snd_get_stream_position_sec(snd_element_t *);
	virtual void snd_set_stream_position(snd_element_t *, int);
};

enum {
	SND_MUSIC = 0x02,      // switched by s_music_enabled instead of s_sfx_enabled
	SND_NOCHECK = 0x04,    // not polled by snd_sys_check_playlist
	SND_STREAM = 0x08,
	SND_VALID = 0x20,
	SND_STARTED = 0x40,
	SND_PAUSED = 0x80,
	SND_HW = 0x100,        // the device plays it
	SND_MUTED = 0x200      // its tag is switched off
};

// Data part of a list node.
struct snd_element_t {  // size 0x80 (the node allocator is set to 0x88)
	unsigned int flags;
	vdatalist_t::node_t *node;  // 0x4
	c_item_t *item;             // 0x8
	void *user;                 // 0xc
	vec3_t position;            // 0x10
	vec3_t velocity;            // 0x1c
	vec3_t direction;           // 0x28
	float volume;               // 0x34
	float min_distance;         // 0x38
	float max_distance;         // 0x3c
	float rate;                 // 0x40
	float occlusion;            // 0x44
	float obstruction;          // 0x48
	int unk_4c;
	room_type_t room_type;      // 0x50
	int tag;                    // 0x54
	float unk_58;
	int unk_5c;
	char unk_60[0x20];
};

P3_EXPORT snd_element_t *snd_new(const char *name, unsigned int flags, int tag);
P3_EXPORT snd_element_t *snd_new_i(c_item_t *item, unsigned int flags, int tag);
P3_EXPORT void snd_stop(snd_element_t *e);
P3_EXPORT bool snd_playing(snd_element_t *e);
P3_EXPORT int snd_eplaying(snd_element_t *e);
P3_EXPORT void snd_volume(snd_element_t *e, float volume);
P3_EXPORT void snd_sys_apply();
P3_EXPORT bool snd_device_select(snd_device_t *d);
P3_EXPORT snd_device_t *snd_eval_devicestring(const char *s);

extern snd_device_t *snd_device;

#endif
