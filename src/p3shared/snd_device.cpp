// Base of the sound devices; the silent device when used directly.
#define P3_API __declspec(dllexport)
#include "p3/p3_device.h"
#include "p3/p3_math.h"
#include "p3/p3_containers.h"
#include "p3/if_snd.h"
#include "p3/if_snd2.h"
#include "p3/if_vfs.h"
#include "p3/if_message.h"
#include "heap.h"
#include "citem.h"
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

struct snd_element_t {  // as in prism3d/snd.h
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
	float priofactor;           // 0x58
};

enum {
	SND_STARTED = 0x40,
	SND_PAUSED = 0x80
};


snd_device_t::snd_device_t()
{
	type = HT_sound;
}

snd_device_t::~snd_device_t()
{
}

bool snd_device_t::init()
{
	snd_sys_fill_sounds();
	return true;
}

void snd_device_t::shutdown()
{
	snd_sys_remove_sounds();
	hw_device_t::shutdown();
}

bool snd_device_t::restart()
{
	shutdown();
	return init();
}

const char *snd_device_t::get_hardware_name()
{
	return "null_sound_driver";
}

const char *snd_device_t::get_name()
{
	return "null_sound_driver";
}

void snd_device_t::snd_precache_data(c_item_t *item, unsigned int)
{
	item->get_mem();
}

void snd_device_t::snd_precache_sound(snd_element_t *e)
{
	snd_precache_data(e->item, e->flags);
}

void *snd_device_t::ci_mem_load(c_item_t *item)
{
	void *data = NULL;
	void *f = vfs_open(item->name, O_RDONLY, 0666);
	if (!f)
		return NULL;
	struct _stat st;
	if (!vfs_fstat(f, &st)) {
		data = ci_alloc_mem(item, st.st_size);
		if (vfs_read(f, data, st.st_size) == st.st_size) {
			item->flags |= CIF_MEM_VALID;
			ci_mlru_add(item);
		} else {
			ci_free_mem(item);
			data = NULL;
		}
	}
	vfs_close(f);
	return data;
}

void snd_device_t::ci_mem_free(c_item_t *item)
{
	if (item->flags & CIF_LRU)
		ci_mlru_remove(item);
	ci_free_mem(item);
	item->flags &= ~CIF_MEM_VALID;
	item->mem_data = NULL;
}

void snd_device_t::ci_mem_move(c_item_t *item, void *dest)
{
	memmove(dest, item->mem_data, item->size);
	item->mem_data = dest;
}

void snd_device_t::ci_hw_load(c_item_t *)
{
}

void snd_device_t::ci_hw_free(c_item_t *)
{
}

int snd_device_t::snd_add_sound(snd_element_t *)
{
	return -1;
}

void snd_device_t::snd_rem_sound(snd_element_t *)
{
}

void snd_device_t::snd_pause(snd_element_t *e)
{
	e->flags |= SND_PAUSED;
	snd_update_hw_flags(e);
}

void snd_device_t::snd_resume(snd_element_t *e)
{
	e->flags &= ~SND_PAUSED;
	snd_update_hw_flags(e);
}

int snd_device_t::snd_playing(snd_element_t *e)
{
	snd_update_local(e);
	return (e->flags & SND_STARTED) != 0;
}

void snd_device_t::snd_listener(const vec3_t &, const matrix_t &, const vec3_t &)
{
}

void snd_device_t::snd_absorption(float)
{
}

void snd_device_t::snd_distance_factor(float)
{
}

void snd_device_t::snd_priofactor(snd_element_t *e, float f)
{
	e->priofactor = f;
	snd_update_hw_data(e);
}

void snd_device_t::snd_position(snd_element_t *e, const vec3_t &v)
{
	e->position = v;
	snd_update_hw_data(e);
}

void snd_device_t::snd_velocity(snd_element_t *e, const vec3_t &v)
{
	e->velocity = v;
	snd_update_hw_data(e);
}

void snd_device_t::snd_direction(snd_element_t *e, const vec3_t &v)
{
	e->direction = v;
	snd_update_hw_data(e);
}

void snd_device_t::snd_volume(snd_element_t *e, float volume)
{
	e->volume = volume;
	snd_update_hw_data(e);
}

void snd_device_t::snd_distances(snd_element_t *e, float min_distance, float max_distance)
{
	e->min_distance = min_distance;
	e->max_distance = max_distance;
	snd_update_hw_data(e);
}

void snd_device_t::snd_rate(snd_element_t *e, float rate)
{
	e->rate = rate;
	snd_update_hw_data(e);
}

void snd_device_t::snd_occlusion(snd_element_t *e, float f)
{
	e->occlusion = f;
	snd_update_hw_data(e);
}

void snd_device_t::snd_obstruction(snd_element_t *e, float f)
{
	e->obstruction = f;
	snd_update_hw_data(e);
}

void snd_device_t::snd_room_type(snd_element_t *e, room_type_t type)
{
	e->room_type = type;
	snd_update_hw_data(e);
}

void snd_device_t::snd_update_hw_flags(snd_element_t *)
{
}

void snd_device_t::snd_update_hw_data(snd_element_t *e)
{
	snd_position(e, e->position);
	snd_velocity(e, e->velocity);
	snd_direction(e, e->direction);
	snd_volume(e, e->volume);
	snd_distances(e, e->min_distance, e->max_distance);
	snd_rate(e, e->rate);
	snd_occlusion(e, e->occlusion);
	snd_obstruction(e, e->obstruction);
}

void snd_device_t::snd_update_local(snd_element_t *)
{
}

void snd_device_t::snd_dev_info()
{
	message("<snd> no sound information, select sound device!");
}

int snd_device_t::snd_get_stream_length(snd_element_t *)
{
	return 0;
}

float snd_device_t::snd_get_stream_length_sec(snd_element_t *)
{
	return 0.0f;
}

int snd_device_t::snd_get_stream_position(snd_element_t *)
{
	return -1;
}

float snd_device_t::snd_get_stream_position_sec(snd_element_t *)
{
	return -1.0f;
}

void snd_device_t::snd_set_stream_position(snd_element_t *, int)
{
}
