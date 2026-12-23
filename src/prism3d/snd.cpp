// Sound elements and sound device selection (0x210a0-0x22095). File name: ours.
#include <string.h>
#include "prism3d/snd.h"
#include "prism3d/hw.h"
#include "prism3d/cmd.h"
#include "prism3d/process.h"
#include "prism3d/main.h"
#include "prism3d/snd_proc.h"
#include "prism3d/new.h"
#include "p3/if_mm.h"
#include "p3/if_ci.h"

P3_EXPORT void snd_restart();
P3_EXPORT void snd_device_info();
static void *sound_load(c_item_t *item);
static void sound_free(c_item_t *item);
static void sound_move(c_item_t *item, void *old);
static void sound_hw_load(c_item_t *item);
static void sound_hw_free(c_item_t *item);
static void sound_destroy(c_item_t *item);

static cvar_t s_reverse_stereo = { "s_reverse_stereo", "0", 0, 0, true };
static cvar_t s_music_volume = { "s_music_volume", "1.0", 1, 0, true };
static cvar_t s_sfx_volume = { "s_sfx_volume", "1.0", 1, 0, true };
static cvar_t s_music_scheme = { "s_music_scheme", "0", 0, 0, true };
static cvar_t s_sfx_scheme = { "s_sfx_scheme", "0", 0, 0, true };
static cvar_t s_balance = { "s_balance", "0.5", 1, 0, true };
cvar_t s_music_enabled = { "s_music_enabled", "1", 0, 0, true };
cvar_t s_sfx_enabled = { "s_sfx_enabled", "1", 0, 0, true };
static cvar_t s_3d_emulated = { "s_3d_emulated", "0", 0, 0, true };
static cvar_t s_mix_rate = { "s_mix_rate", "44100", 0, 0, true };
static cvar_t s_mix_depth = { "s_mix_depth", "16", 0, 0, true };
static cvar_t s_mix_channels = { "s_mix_channels", "2", 0, 0, true };
c_item_ops sound_ops = { sound_load, sound_free, sound_move, sound_hw_load, sound_hw_free, sound_destroy, -1, -1 };
cvar_t s_device = { "s_device", "ds8", 2, 0, true };
static cmd_t restart_cmd = { "s_restart", snd_restart };
static cmd_t info_cmd = { "s_info", snd_device_info };

// One object: its members stand behind each other (0xa1be0-0xa1c47) and there is one initializer (0x20fe0). All names: ours.
struct snd_listener_t {  // size 0x68
	vec3_t position;           // 0x0
	matrix_t matrix;           // 0xc
	vec3_t velocity;           // 0x4c
	float absorption;          // 0x58
	float distance_factor;     // 0x5c
	float min_distance;        // 0x60
	float max_distance;        // 0x64
};

static bmem_manager sound_mm;
static bmem_manager element_mm;
static snd_listener_t listener;
static vdatalist_t play_list;
static vdatalist_t free_list;
static int current_tag = -1;

static void *sound_load(c_item_t *item)
{
	return snd_device->ci_mem_load(item);
}

static void sound_free(c_item_t *item)
{
	snd_device->ci_mem_free(item);
}

static void sound_move(c_item_t *item, void *old)
{
	snd_device->ci_mem_move(item, old);
}

static void sound_hw_load(c_item_t *item)
{
	snd_device->ci_hw_load(item);
}

static void sound_hw_free(c_item_t *item)
{
	snd_device->ci_hw_free(item);
}

static void sound_destroy(c_item_t *)
{
}

c_item_t *snd_createfunc(void *, memory_manager *, const char *name)
{
	c_item_t *item = mm_get_new_item();

	ci_set_name(item, name);
	item->ci_ops = &sound_ops;
	return item;
}

void snd_sys_init()
{
	cvar_register_variable(&s_reverse_stereo, 0);
	cvar_register_variable(&s_music_volume, 0);
	cvar_register_variable(&s_sfx_volume, 0);
	cvar_register_variable(&s_music_scheme, 0);
	cvar_register_variable(&s_sfx_scheme, 0);
	cvar_register_variable(&s_balance, 0);
	cvar_register_variable(&s_music_enabled, 0);
	cvar_register_variable(&s_sfx_enabled, 0);
	cvar_register_variable(&s_3d_emulated, 0);
	cvar_register_variable(&s_mix_rate, 0);
	cvar_register_variable(&s_mix_depth, 0);
	cvar_register_variable(&s_mix_channels, 0);
	snd_device = 0;
	listener.position.set(0.0f, 0.0f, 0.0f);
	listener.matrix.unify();
	listener.velocity.set(0.0f, 0.0f, 0.0f);
	listener.absorption = 1.0f;
	listener.distance_factor = 1.0f;
	listener.min_distance = 6.666f;
	listener.max_distance = 666.666f;
	vdatalist_t::init_mm_only(sizeof(snd_element_t), 32, &sound_mm);
	vdatalist_t::init_mm_only(sizeof(snd_element_t), 32, &sound_mm);
	free_list.init_mm(&sound_mm);
	play_list.init_mm(&sound_mm);
	sound_ops.hw_type = mm_register_hwtype("__sound", 4);
}

void snd_sys_shutdown()
{
	mm_unregister_hwtype(sound_ops.hw_type);
}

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
	snd_device->snd_listener(listener.position, listener.matrix, listener.velocity);
	snd_device->snd_absorption(listener.absorption);
	snd_device->snd_distance_factor(listener.distance_factor);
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
	return sound_ops.hw_type;
}

void snd_sys_check_playlist()
{
	vdatalist_t::node_t *n, *next;

	for (n = play_list.get_first(); n; n = next) {
		snd_element_t *e = (snd_element_t *)play_list.get_data(n);
		next = play_list.get_next(n);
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
	listener.position = position;
	listener.matrix = matrix;
	listener.velocity = velocity;
}

P3_EXPORT void snd_absorption(float f)
{
	if (snd_device)
		snd_device->snd_absorption(f);
	listener.absorption = f;
}

P3_EXPORT void snd_distance_factor(float f)
{
	if (snd_device)
		snd_device->snd_distance_factor(f);
	listener.distance_factor = f;
}

P3_EXPORT void snd_def_mm_distances(float min_distance, float max_distance)
{
	listener.min_distance = min_distance;
	listener.max_distance = max_distance;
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
	e->min_distance = listener.min_distance;
	e->max_distance = listener.max_distance;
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

void snd_init()
{
	snd_sys_init();
	cvar_register_variable(&s_device, 0);
	cmd_register_command(&restart_cmd);
	cmd_register_command(&info_cmd);
	process_add(new snd_proc_t, -1, 0, 0);
}
