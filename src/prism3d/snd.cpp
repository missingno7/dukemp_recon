// Sound elements and sound device selection (0x212c0-0x22092). File name: ours.
// Missing: the module set-up around 0x21180/0x21d90 and the process class at 0x220a0.
#include <string.h>
#include "prism3d/snd.h"
#include "prism3d/hw.h"
#include "prism3d/cmd.h"
#include "p3/if_mm.h"
#include "p3/if_ci.h"

extern cvar_t s_music_enabled;
extern cvar_t s_sfx_enabled;
extern cvar_t s_device;
extern c_item_ops sound_ops;
extern int sound_hw_type;
c_item_t *snd_createfunc(void *, memory_manager *, const char *);

static vdatalist_t free_list;
static vec3_t listener_position;
static matrix_t listener_matrix;
static vec3_t listener_velocity;
static float absorption;
static float distance_factor;
static float def_min_distance;
static float def_max_distance;
static bmem_manager element_mm;
static vdatalist_t play_list;
static int current_tag = -1;

static bool snd_enabled(snd_element_t *e)
{
	if (e->flags & SND_MUSIC) {
		if (*s_music_enabled.get_string() == '0')
			return false;
	} else {
		if (*s_sfx_enabled.get_string() == '0')
			return false;
	}
	return true;
}

P3_EXPORT vdatalist_t *snd_sys_get_play_list()
{
	return &play_list;
}

P3_EXPORT void snd_sys_fill_sounds()
{
	snd_device->snd_listener(listener_position, listener_matrix, listener_velocity);
	snd_device->snd_absorption(absorption);
	snd_device->snd_distance_factor(distance_factor);
	for (vdatalist_t::node_t *n = play_list.get_first(); n; n = play_list.get_next(n)) {
		snd_element_t *e = (snd_element_t *)play_list.get_data(n);
		if (snd_enabled(e) && snd_device->snd_add_sound(e) >= 0)
			e->flags |= SND_HW;
	}
}

P3_EXPORT void snd_sys_remove_sounds()
{
	vdatalist_t::node_t *n, *next;

	for (n = play_list.get_first(); n; n = next) {
		next = play_list.get_next(n);
		snd_element_t *e = (snd_element_t *)play_list.get_data(n);
		if (e->flags & SND_HW) {
			if (snd_device->snd_playing(e) <= 0) {
				e->flags &= ~SND_STARTED;
				play_list.tremove_pos(e->node);
				free_list.tinsert(e->node);
			}
			snd_device->snd_rem_sound(e);
			e->flags &= ~SND_HW;
		}
	}
}

P3_EXPORT c_item_ops *snd_sys_get_sound_ops()
{
	return &sound_ops;
}

P3_EXPORT int snd_sys_get_hw_type()
{
	return sound_hw_type;
}

P3_EXPORT void snd_sys_check_playlist()
{
	vdatalist_t::node_t *n, *next;

	for (n = play_list.get_first(); n; n = next) {
		next = play_list.get_next(n);
		snd_element_t *e = (snd_element_t *)play_list.get_data(n);
		if (!(e->flags & SND_NOCHECK))
			snd_playing(e);
	}
}

void snd_sys_apply()
{
	for (vdatalist_t::node_t *n = play_list.get_first(); n; n = play_list.get_next(n)) {
		snd_element_t *e = (snd_element_t *)play_list.get_data(n);
		snd_volume(e, e->volume);
	}
}

P3_EXPORT void snd_listener(const vec3_t &position, const matrix_t &matrix, const vec3_t &velocity)
{
	if (snd_device)
		snd_device->snd_listener(position, matrix, velocity);
	listener_position = position;
	listener_matrix = matrix;
	listener_velocity = velocity;
}

P3_EXPORT void snd_absorption(float f)
{
	if (snd_device)
		snd_device->snd_absorption(f);
	absorption = f;
}

P3_EXPORT void snd_distance_factor(float f)
{
	if (snd_device)
		snd_device->snd_distance_factor(f);
	distance_factor = f;
}

P3_EXPORT void snd_def_mm_distances(float min_distance, float max_distance)
{
	def_min_distance = min_distance;
	def_max_distance = max_distance;
}

snd_element_t *snd_new(const char *name, unsigned int flags, int tag)
{
	c_item_t *item = mm_get_resource_fld(name, 0, snd_createfunc);

	if (!item)
		return 0;
	snd_element_t *e = snd_new_i(item, flags, tag);
	ci_dec_refs(item);
	return e;
}

snd_element_t *snd_alloc();

snd_element_t *snd_new_i(c_item_t *item, unsigned int flags, int tag)
{
	snd_element_t *e = snd_alloc();

	e->flags |= flags;
	e->item = item;
	e->tag = tag;
	if (tag > -1 && tag != current_tag)
		e->flags |= SND_MUTED;
	ci_inc_refs(item);
	if (snd_device)
		snd_device->snd_precache_sound(e);
	return e;
}

snd_element_t *snd_alloc()
{
	vdatalist_t::node_t *n = free_list.insert();
	snd_element_t *e = (snd_element_t *)free_list.get_data(n);

	e->node = n;
	e->flags = SND_VALID;
	e->item = 0;
	e->user = 0;
	e->position.set(0, 0, 0);
	e->velocity.set(0, 0, 0);
	e->direction.set(0, 0, 0);
	e->volume = 1.0f;
	e->min_distance = def_min_distance;
	e->max_distance = def_max_distance;
	e->rate = 1.0f;
	e->unk_4c = 0;
	e->occlusion = 0;
	e->obstruction = 0;
	e->unk_58 = 1.0f;
	e->unk_5c = 0;
	e->tag = -1;
	return e;
}

P3_EXPORT void snd_precache(const char *name, unsigned int flags, c_item_t **out)
{
	c_item_t *item = mm_get_resource_fld(name, 0, snd_createfunc);

	if (snd_device)
		snd_device->snd_precache_data(item, flags);
	if (*out)
		*out = item;
	else
		ci_dec_refs(item);
}

void snd_free(snd_element_t *e);

P3_EXPORT void snd_delete(snd_element_t *e)
{
	if (e->flags & SND_STARTED)
		snd_stop(e);
	snd_free(e);
}

void snd_free(snd_element_t *e)
{
	ci_dec_refs(e->item);
	e->flags &= ~SND_VALID;
	free_list.remove_pos(e->node);
}

P3_EXPORT void snd_play(snd_element_t *e)
{
	if (!snd_enabled(e))
		return;
	if (e->flags & SND_STARTED)
		snd_stop(e);
	if (!(e->flags & SND_MUTED) && snd_device && snd_device->snd_add_sound(e) >= 0)
		e->flags |= SND_HW;
	e->flags |= SND_STARTED;
	free_list.tremove_pos(e->node);
	play_list.tinsert(e->node);
}

void snd_stop(snd_element_t *e)
{
	if (e->flags & SND_HW) {
		snd_device->snd_rem_sound(e);
		e->flags &= ~SND_HW;
	}
	e->flags &= ~SND_STARTED;
	play_list.tremove_pos(e->node);
	free_list.tinsert(e->node);
}

P3_EXPORT void snd_pause(snd_element_t *e)
{
	if (e->flags & SND_HW)
		snd_device->snd_pause(e);
	e->flags |= SND_PAUSED;
}

P3_EXPORT void snd_resume(snd_element_t *e)
{
	if (e->flags & SND_HW)
		snd_device->snd_resume(e);
	e->flags &= ~SND_PAUSED;
}

P3_EXPORT int snd_paused(snd_element_t *e)
{
	return (e->flags & SND_PAUSED) != 0;
}

bool snd_playing(snd_element_t *e)
{
	return snd_eplaying(e) > 0;
}

int snd_eplaying(snd_element_t *e)
{
	if (!(e->flags & SND_MUTED) && (e->flags & SND_HW)) {
		int r = snd_device->snd_playing(e);
		if (r < 0) {
			snd_stop(e);
			if (r == -1)
				r = 0;
		}
		return r;
	}
	return (e->flags & SND_STARTED) != 0;
}

P3_EXPORT bool snd_dplaying(snd_element_t *e)
{
	if (!(e->flags & (SND_HW | SND_MUTED))) {
		if (e->flags & SND_STARTED)
			snd_stop(e);
		return false;
	}
	return snd_playing(e);
}

P3_EXPORT void snd_position(snd_element_t *e, const vec3_t &v)
{
	if (e->flags & SND_HW)
		snd_device->snd_position(e, v);
	e->position = v;
}

P3_EXPORT void snd_velocity(snd_element_t *e, const vec3_t &v)
{
	if (e->flags & SND_HW)
		snd_device->snd_velocity(e, v);
	e->velocity = v;
}

P3_EXPORT void snd_direction(snd_element_t *e, const vec3_t &v)
{
	if (e->flags & SND_HW)
		snd_device->snd_direction(e, v);
	e->direction = v;
}

void snd_volume(snd_element_t *e, float f)
{
	if (e->flags & SND_HW)
		snd_device->snd_volume(e, f);
	e->volume = f;
}

P3_EXPORT void snd_distances(snd_element_t *e, float min_distance, float max_distance)
{
	if (e->flags & SND_HW)
		snd_device->snd_distances(e, min_distance, max_distance);
	e->min_distance = min_distance;
	e->max_distance = max_distance;
}

P3_EXPORT void snd_rate(snd_element_t *e, float f)
{
	if (e->flags & SND_HW)
		snd_device->snd_rate(e, f);
	e->rate = f;
}

P3_EXPORT void snd_occlusion(snd_element_t *e, float f)
{
	if (e->flags & SND_HW)
		snd_device->snd_occlusion(e, f);
	e->occlusion = f;
}

// The export is misspelled and has C++ linkage: it was not in the header.
__declspec(dllexport) void snd_obstrucion(void *p, float f)
{
	snd_element_t *e = (snd_element_t *)p;

	if (e->flags & SND_HW)
		snd_device->snd_obstruction(e, f);
	e->obstruction = f;
}

P3_EXPORT void snd_room_type(snd_element_t *e, room_type_t t)
{
	if (e->flags & SND_HW)
		snd_device->snd_room_type(e, t);
	e->room_type = t;
}

P3_EXPORT bmem_manager *snd_get_msnd_mgr()
{
	return &element_mm;
}

P3_EXPORT void snd_set_current_tag(int tag)
{
	current_tag = tag;
}

P3_EXPORT void snd_enable_tag(int tag, bool exclusive)
{
	vdatalist_t::node_t *n;

	for (n = free_list.get_first(); n; n = free_list.get_next(n)) {
		snd_element_t *e = (snd_element_t *)free_list.get_data(n);
		if (e->tag >= 0) {
			if (e->tag == tag) {
				if (e->flags & SND_MUTED)
					e->flags &= ~SND_MUTED;
			} else if (exclusive) {
				if (!(e->flags & SND_MUTED))
					e->flags |= SND_MUTED;
			}
		}
	}
	for (n = play_list.get_first(); n; n = play_list.get_next(n)) {
		snd_element_t *e = (snd_element_t *)play_list.get_data(n);
		if (e->tag >= 0) {
			if (e->tag == tag) {
				if (e->flags & SND_MUTED) {
					e->flags &= ~SND_MUTED;
					if (snd_device && snd_device->snd_add_sound(e) >= 0)
						e->flags |= SND_HW;
				}
			} else if (exclusive) {
				if (!(e->flags & SND_MUTED)) {
					e->flags |= SND_MUTED;
					if (snd_device) {
						snd_device->snd_rem_sound(e);
						e->flags &= ~SND_HW;
					}
				}
			}
		}
	}
}

P3_EXPORT void snd_disable_tag(int tag)
{
	vdatalist_t::node_t *n;

	if (tag < 0)
		return;
	for (n = free_list.get_first(); n; n = free_list.get_next(n)) {
		snd_element_t *e = (snd_element_t *)free_list.get_data(n);
		if (e->tag >= 0 && e->tag == tag && !(e->flags & SND_MUTED))
			e->flags |= SND_MUTED;
	}
	for (n = play_list.get_first(); n; n = play_list.get_next(n)) {
		snd_element_t *e = (snd_element_t *)play_list.get_data(n);
		if (e->tag >= 0 && e->tag == tag && !(e->flags & SND_MUTED)) {
			e->flags |= SND_MUTED;
			if (snd_device) {
				snd_device->snd_rem_sound(e);
				e->flags &= ~SND_HW;
			}
		}
	}
}

P3_EXPORT void snd_set_tag(snd_element_t *e, int tag)
{
	e->tag = tag;
}

P3_EXPORT int snd_get_tag(snd_element_t *e)
{
	return e->tag;
}

P3_EXPORT void snd_set_stream_position(snd_element_t *e, int position)
{
	if ((e->flags & SND_HW) && (e->flags & SND_STREAM))
		snd_device->snd_set_stream_position(e, position);
}

P3_EXPORT int snd_get_stream_position(snd_element_t *e)
{
	if ((e->flags & SND_HW) && (e->flags & SND_STREAM))
		return snd_device->snd_get_stream_position(e);
	return -1;
}

P3_EXPORT float snd_get_stream_position_sec(snd_element_t *e)
{
	if ((e->flags & SND_HW) && (e->flags & SND_STREAM))
		return snd_device->snd_get_stream_position_sec(e);
	return -1.0f;
}

P3_EXPORT int snd_get_stream_length(snd_element_t *e)
{
	if ((e->flags & SND_HW) && (e->flags & SND_STREAM))
		return snd_device->snd_get_stream_length(e);
	return 0;
}

P3_EXPORT float snd_get_stream_length_sec(snd_element_t *e)
{
	if ((e->flags & SND_HW) && (e->flags & SND_STREAM))
		return snd_device->snd_get_stream_length_sec(e);
	return 0;
}

bool snd_device_select(snd_device_t *d)
{
	if (snd_device) {
		snd_device->shutdown();
		snd_device->state = HS_shutdown;
		snd_device = 0;
	}
	if (d) {
		message("<snd_man> select device (%s)", d->ref_name);
		snd_device = d;
		if (d->init())
			return true;
		snd_device = 0;
	}
	message("<snd_man> select device = NULL");
	return false;
}

P3_EXPORT snd_device_t *snd_device_get(int n)
{
	int count = hw_device_count();
	int k = 0;

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->type == HT_sound && n == k++)
			return (snd_device_t *)d;
	}
	message("<snd_man> get device = NULL");
	return 0;
}

void snd_device_shutdown()
{
	if (snd_device) {
		snd_device->shutdown();
		snd_device = 0;
	}
}

P3_EXPORT int snd_device_count()
{
	int count = hw_device_count();
	int k = 0;

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->type == HT_sound)
			k++;
	}
	message("<snd_man> device count : %d", k);
	return k;
}

snd_device_t *snd_eval_devicestring(const char *s)
{
	int count = hw_device_count();

	message("<snd_man> hw_device_count = %d, searching = %s", count, s);
	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		message("<snd_man> eval device %d, %s", i, d->ref_name);
		if (d->detected && d->type == HT_sound) {
			message("<snd_man> eval device (detected & HT_sound)");
			if (!_stricmp(d->ref_name, s))
				return (snd_device_t *)d;
			message("<snd_man> eval device (compare failed)");
		}
	}
	message("<snd_man> eval device = NULL");
	return 0;
}

bool snd_device_init()
{
	snd_device_select(snd_eval_devicestring(s_device.get_string()));
	return true;
}

P3_EXPORT void snd_restart()
{
	if (snd_device) {
		if (!_stricmp(snd_device->ref_name, s_device.get_string())) {
			if (!snd_device->restart())
				snd_device = 0;
			return;
		}
		snd_device_shutdown();
	}
	snd_device_init();
}

P3_EXPORT void snd_apply()
{
	snd_sys_apply();
}

P3_EXPORT void snd_device_info()
{
	if (snd_device)
		snd_device->snd_dev_info();
}
