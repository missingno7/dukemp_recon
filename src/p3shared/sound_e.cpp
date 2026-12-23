// Sound source.
#define P3_API __declspec(dllexport)
#include "p3/p3_entities.h"
#include "p3/if_snd.h"
#include "p3/if_snd2.h"
#include "p3/if_vfs.h"
#include "p3/p3_system.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>
#include <string.h>

typedef bmem_manager *(__cdecl *snd_get_msnd_mgr_t)();
typedef snd_element_t *(__cdecl *snd_new_t)(const char *, unsigned int, entity_proc_t *);
typedef void (__cdecl *snd_element_f)(snd_element_t *);
typedef bool (__cdecl *snd_playing_t)(snd_element_t *);
typedef void (__cdecl *snd_real_t)(snd_element_t *, float);
typedef void (__cdecl *snd_distances_t)(snd_element_t *, float, float);
typedef void (__cdecl *snd_position_t)(snd_element_t *, const vec3_t &);

enum {  // flags of snd_new; names: ours
	SND_3D = 1,
	SND_LOOPED = 4,
	SND_STREAMED = 8
};

static const vec3_t def_position(0.0f, 0.0f, 0.0f);
static const int def_volume = 100;
static const bool def_ambient = false;
static const bool def_looped = false;
static const bool def_streamed = false;
static const float def_rate = 1.0f;
static const bool def_start_running = false;
static const bool def_multi_play = false;
static const float def_min_dist = 128.0f;
static const float def_max_dist = 1024.0f;

evalue_def_t sound_e::evd_position = {
	object_e::last_evalue_def(), "position", 0, &def_position, ET_POINT, 8, sizeof(vec3_t), -1, offsetof(sound_e, mass.r_position), -1, -1, NULL,
	ME_POINT, NULL
};

evalue_def_t sound_e::evd_file = {
	&evd_position, "file", 0, "", ET_SOUND, 0, sizeof(((sound_e *)0)->file), -1, offsetof(sound_e, file), -1, -1, NULL,
	ME_STRING, NULL
};

evalue_def_t sound_e::evd_volume = {
	&evd_file, "volume", 0, &def_volume, ET_INT, 0, sizeof(int), -1, offsetof(sound_e, volume), -1, -1, NULL,
	ME_INT, NULL
};

evalue_def_t sound_e::evd_ambient = {
	&evd_volume, "ambient", 0, &def_ambient, ET_BOOL, 0, sizeof(bool), -1, offsetof(sound_e, ambient), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t sound_e::evd_looped = {
	&evd_ambient, "looped", 0, &def_looped, ET_BOOL, 0, sizeof(bool), -1, offsetof(sound_e, looped), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t sound_e::evd_streamed = {
	&evd_looped, "streamed", 0, &def_streamed, ET_BOOL, 0, sizeof(bool), -1, offsetof(sound_e, streamed), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t sound_e::evd_rate = {
	&evd_streamed, "rate", 0, &def_rate, ET_REAL, 0, sizeof(float), -1, offsetof(sound_e, rate), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t sound_e::evd_start_running = {
	&evd_rate, "start_running", 0, &def_start_running, ET_BOOL, 0, sizeof(bool), -1, offsetof(sound_e, start_running), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t sound_e::evd_multi_play = {
	&evd_start_running, "multi_play", 0, &def_multi_play, ET_BOOL, 0, sizeof(bool), -1, offsetof(sound_e, multi_play), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t sound_e::evd_min_dist = {
	&evd_multi_play, "min_dist", 0, &def_min_dist, ET_REAL, 0x10, sizeof(float), -1, offsetof(sound_e, min_dist), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t sound_e::evd_max_dist = {
	&evd_min_dist, "max_dist", 0, &def_max_dist, ET_REAL, 0x10, sizeof(float), -1, offsetof(sound_e, max_dist), -1, -1, NULL,
	ME_REAL, NULL
};

sound_e::sound_e()
{
	file[0] = '\0';
	regp(&active, "active");
	active.value = 0;
	active.changed = 0;
	volume = def_volume;
	ambient = def_ambient;
	looped = def_looped;
	streamed = def_streamed;
	start_running = def_start_running;
	multi_play = def_multi_play;
	rate = def_rate;
	min_dist = def_min_dist;
	max_dist = def_max_dist;
	sounds.init_mm(4, ((snd_get_msnd_mgr_t)snd_get_msnd_mgr)());
	type |= 0x800;
	flags = 0;
}

evalue_def_t *sound_e::get_evalue_root()
{
	return &evd_max_dist;
}

sound_e::~sound_e()
{
}

void sound_e::destroy()
{
	while (sounds.get_first()) {
		((snd_element_f)snd_delete)((snd_element_t *)sounds.get_ptr(sounds.get_first()));
		sounds.remove_first();
	}
}

void sound_e::init()
{
	object_e::init();
	physics();
	volume = v_clamp(volume, 0, 100);
	max_dist = v_max(max_dist, min_dist + 1.0f);
	if (ambient)
		flags = 0;
	else
		flags = SND_3D;
	if (looped)
		flags |= SND_LOOPED;
	if (streamed)
		flags |= SND_STREAMED;
	sounds.append(((snd_new_t)snd_new)(file, flags, server));
	if (start_running)
		active.receive(sid, uid, start_running);
}

void sound_e::handler()
{
	object_e::handler();
	if (active.changed) {
		active.reset();
		if (active.value) {
			play();
			if (multi_play)
				active.value = 0;
		} else if (!multi_play)
			stop();
	}
	if (!ambient) {
		for (vptrlist_t::node_t *n = sounds.get_first(); n; n = sounds.get_next(n)) {
			snd_element_t *s = (snd_element_t *)sounds.get_ptr(n);
			((snd_position_t)snd_position)(s, get_world_pos());
		}
	}
}

void sound_e::system()
{
	object_e::system();
}

void sound_e::play()
{
	snd_element_t *s = NULL;
	if (multi_play && !looped) {
		for (vptrlist_t::node_t *n = sounds.get_first(); n && !s; n = sounds.get_next(n)) {
			if (!((snd_playing_t)snd_playing)((snd_element_t *)sounds.get_ptr(n)))
				s = (snd_element_t *)sounds.get_ptr(n);
		}
		if (!s) {
			s = ((snd_new_t)snd_new)(file, flags, server);
			sounds.append(s);
		}
	} else
		s = (snd_element_t *)sounds.get_ptr(sounds.get_first());
	if (s) {
		((snd_distances_t)snd_distances)(s, min_dist, max_dist);
		((snd_real_t)snd_volume)(s, volume * 0.01f);
		((snd_real_t)snd_rate)(s, rate);
		((snd_element_f)snd_play)(s);
	}
}

void sound_e::stop()
{
	for (vptrlist_t::node_t *n = sounds.get_first(); n; n = sounds.get_next(n)) {
		if (((snd_playing_t)snd_playing)((snd_element_t *)sounds.get_ptr(n)))
			((snd_element_f)snd_stop)((snd_element_t *)sounds.get_ptr(n));
	}
}

bool sound_e::edit_evalue_valid(evalue_def_t *d)
{
	if ((!strcmp(d->name, "min_dist") || !strcmp(d->name, "max_dist")) && ambient)
		return false;
	return true;
}

bool sound_e::edit_check_me(char *text, int size)
{
	bool bad_volume = false;
	bool bad_dist = false;
	if (volume < 0 || volume > 100)
		bad_volume = true;
	if (min_dist >= max_dist)
		bad_dist = true;
	if (!bad_volume && !bad_dist)
		return false;
	if (bad_volume && bad_dist)
		v_snprintf0(text, size, "Sound volume is out of range (%d); Min distance is greater than or equal to max distance.", volume);
	else if (bad_volume)
		v_snprintf0(text, size, "Sound volume is out of range (%d)", volume);
	else
		v_snprintf0(text, size, "Min distance is greater than or equal to max distance.");
	return true;
}

bool sound_e::edit_val_changed(const char *name, int, const char *value, const char *)
{
	if (!stricmp(name, "volume")) {
		if (v_atoi(value) > 100) {
			volume = 100;
			return true;
		}
		if (v_atoi(value) < 0) {
			volume = 0;
			return true;
		}
	}
	if (!stricmp(name, "min_dist")) {
		if (v_atoi(value) <= 0) {
			min_dist = 1.0f;
			return true;
		}
		if (v_atoi(value) >= max_dist) {
			if (max_dist <= 1.0f)
				max_dist = 2.0f;
			min_dist = max_dist - 1.0f;
			return true;
		}
	}
	if (!stricmp(name, "max_dist")) {
		if (v_atoi(value) <= min_dist) {
			max_dist = min_dist + 1.0f;
			return true;
		}
		if (v_atoi(value) < 2) {
			max_dist = 2.0f;
			return true;
		}
	}
	return false;
}

void sound_e::store_user_state(void *f)
{
	object_e::store_user_state(f);
	vfs_write(f, &active.value, sizeof(active.value));
}

void sound_e::restore_user_state(void *f)
{
	object_e::restore_user_state(f);
	vfs_read(f, &active.value, sizeof(active.value));
	if (looped)
		active.changed = 1;
}
