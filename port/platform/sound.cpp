// The sound device of the port: module "ds8" (sys/ds8), a device of the engine's own class snd_device_t on the mixer in sdl_sound.cpp. It takes
// the place of src/ds8, which says when a sound starts, stops, loops or is out of reach; the rules are the same here.
// Not as in src/ds8: streams are read into memory at once instead of by a second thread through the file system of the engine; .wav files are not
// supported (the game has none); a sound to the side is weaker in the other ear by a simple rule of our own (pan), where DirectSound had its own.
#include "plugins/basedefs.h"
#include <windows.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>
#include "plugins/snd_device.h"
#include "p3/p3_process.h"
#include "p3/p3_containers.h"
#include "p3/p3_memory.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/if_mm.h"
#include "p3/if_vfs.h"
#include "p3/if_process.h"
#include "p3/if_hw.h"
#include "p3/if_sys.h"
#include "p3/if_snd2.h"
#include "plugins/p3_inl.h"
#include "p3/p3_defs.h"
#include "p3/if_cvar.h"
#include "port.h"
#include "snd_layout.h"

void messages_if_init(void *);
void mem_if_init(void *);
void sys_if_init(void *);
void hw_if_init(void *);
void cmd_if_init(void *);
void vprocess_if_init(void *);
void snd2_if_init(void *);
void vfs_if_init(void *);

enum { MAX_STREAMS = 16 };
enum {  // snd_element_t::flags, as in plugins/ds8_device.h
	SEF_TYPE_3D = 1, SEF_TYPE_MUSIC = 2, SEF_TYPE_MASK = 3, SEF_LOOP = 4, SEF_STREAM = 8, SEF_NEAR = 0x20, SEF_PAUSED = 0x80, SEF_HW = 0x400, SEF_MUTED = 0x800
};

struct snd_element_t {  // as the engine has it in the port (prism3d/snd.h after port/overlay.json); the last 32 bytes belong to the device
	unsigned int flags;
	vdatalist_t::node_t *node;
	c_item_t *item;
	void *user;
	vec3_t position;
	vec3_t velocity;
	vec3_t direction;
	float volume;
	float min_distance;
	float max_distance;
	float rate;
	float occlusion;
	float obstruction;
	int base_rate;
	room_type_t room_type;
	ptrdiff_t tag;
	float priofactor;
	int unk_5c;
	port_voice_t *voice;
	float heard;            // volume without the distance
	char unused[0x20 - sizeof(port_voice_t *) - sizeof(float)];
};
PORT_SND_LAYOUT(priofactor); PORT_SND_AT(unk_5c, PORT_SND_TAG + PORT_P + 4); PORT_SND_AT(voice, PORT_SND_DEVICE_PART);
_Static_assert(sizeof(snd_element_t) == PORT_SND_SIZE, "snd_element_t");

struct samples_t {  // the data of an item; the samples follow
	int frames, channels, rate, unused;
};

// The names of the console variables are those of src/ds8, so that the configuration files of the game keep their meaning.
static cvar_t ds8_reverse_stereo = { "ds8_reverse_stereo", "0", 0, 0, true };
static cvar_t ds8_music_volume = { "ds8_music_volume", "1.0", 1, 0, true };
static cvar_t ds8_sfx_volume = { "ds8_sfx_volume", "1.0", 1, 0, true };
static cvar_t ds8_balance = { "ds8_balance", "0.5", 1, 0, true };
static cvar_t ds8_music_enabled = { "ds8_music_enabled", "1", 0, 0, true };
static cvar_t ds8_sfx_enabled = { "ds8_sfx_enabled", "1", 0, 0, true };
static cvar_t ds8_3d_emulated = { "ds8_3d_emulated", "0", 0, 0, true };
static cvar_t ds8_mix_rate = { "ds8_mix_rate", "44100", 0, 0, true };
static cvar_t ds8_mix_depth = { "ds8_mix_depth", "16", 0, 0, true };
static cvar_t ds8_mix_channels = { "ds8_mix_channels", "2", 0, 0, true };
static const struct { cvar_t *own; const char *general; } cvars[] = {
	{ &ds8_reverse_stereo, "s_reverse_stereo" }, { &ds8_music_volume, "s_music_volume" }, { &ds8_sfx_volume, "s_sfx_volume" }, { &ds8_balance, "s_balance" },
	{ &ds8_music_enabled, "s_music_enabled" }, { &ds8_sfx_enabled, "s_sfx_enabled" }, { &ds8_3d_emulated, "s_3d_emulated" }, { &ds8_mix_rate, "s_mix_rate" },
	{ &ds8_mix_depth, "s_mix_depth" }, { &ds8_mix_channels, "s_mix_channels" },
};

class sound_device_t : public snd_device_t {
public:
	bmem_manager node_mem;
	vptrlist_t playing;    // positional sounds
	vptrlist_t loaded;
	vptrlist_t::node_t *check_pos;
	vec3_t listener_pos;
	vec3_t right;          // of the listener
	int streams;

	sound_device_t();
	virtual ~sound_device_t() {}
	virtual bool detect() { return true; }
	virtual bool init();
	virtual void shutdown();
	virtual void handler();
	virtual const char *get_name() { return "SDL3 sound"; }
	virtual const char *get_hardware_name() { return port_sound_driver(); }
	virtual void *ci_mem_load(c_item_t *item);
	virtual int snd_add_sound(snd_element_t *sound);
	virtual void snd_rem_sound(snd_element_t *sound);
	virtual void snd_precache_sound(snd_element_t *sound);
	virtual void snd_listener(const vec3_t &pos, const matrix_t &matrix, const vec3_t &velocity);
	virtual void snd_absorption(float) {}
	virtual void snd_distance_factor(float) {}  // only the proportion of distances counts
	virtual void snd_pause(snd_element_t *sound);
	virtual void snd_resume(snd_element_t *sound);
	virtual int snd_playing(snd_element_t *sound);
	virtual void snd_position(snd_element_t *sound, const vec3_t &pos);
	virtual void snd_velocity(snd_element_t *, const vec3_t &) {}
	virtual void snd_direction(snd_element_t *, const vec3_t &) {}
	virtual void snd_volume(snd_element_t *sound, float volume);
	virtual void snd_distances(snd_element_t *sound, float min_distance, float max_distance);
	virtual void snd_rate(snd_element_t *sound, float rate);
	virtual void snd_occlusion(snd_element_t *, float) {}
	virtual void snd_obstruction(snd_element_t *, float) {}
	virtual void snd_dev_info();
	virtual int snd_get_stream_length(snd_element_t *sound);
	virtual float snd_get_stream_length_sec(snd_element_t *sound);
	virtual int snd_get_stream_position(snd_element_t *sound);
	virtual float snd_get_stream_position_sec(snd_element_t *sound);
	virtual void snd_set_stream_position(snd_element_t *sound, int position);

	void *read_file(const char *name, int *size);
	port_voice_t *open_voice(snd_element_t *sound);
	int start_sound(snd_element_t *sound);
	void stop_sound(snd_element_t *sound);
	void forget(snd_element_t *sound);
	void check_distance(snd_element_t *sound);
	float get_volume(snd_element_t *sound);
	void pan(snd_element_t *sound);
};

class sound_proc_t : public dlguard_proc_t {
public:
	sound_proc_t(void *handle) : dlguard_proc_t(handle) {}
	virtual void dll_finish();
};

static sound_proc_t *guard;
static sound_device_t *device;

void sound_proc_t::dll_finish()
{
	if (device) {
		hw_device_remove(device);
		delete device;
		device = 0;
	}
}

sound_device_t::sound_device_t()
{
	for (int i = 0; i < (int)(sizeof(cvars) / sizeof(cvars[0])); i++)
		cvar_register_variable(cvars[i].own, 0);
	ref_name = "ds8";
	streams = 0;
	vptrlist_t::init_mm_only(32, &node_mem);
	playing.init_mm(&node_mem);
	loaded.init_mm(&node_mem);
	check_pos = 0;
	right.set(1.0f, 0.0f, 0.0f);
}

bool sound_device_t::init()
{
	for (int i = 0; i < (int)(sizeof(cvars) / sizeof(cvars[0])); i++)
		cvar_link(cvar_get(cvars[i].general), cvars[i].own);
	playing.remove_all();
	const char *problem = port_sound_open(v_atoi(ds8_mix_rate.value));
	if (problem) {
		error("<ds8> no sound [%s]", problem);
		return false;
	}
	message("<ds8> sound through SDL3 (%s)", port_sound_driver());
	guard->lock();
	snd_device_t::init();
	listener_pos = vec3_t(66666666.6f, 66666666.6f, 66666666.6f);
	state = HS_running;
	return true;
}

void sound_device_t::shutdown()
{
	snd_device_t::shutdown();
	port_sound_close();
	mm_hw_free_all_ops(snd_sys_get_sound_ops());
	mm_mem_free_all_ops(snd_sys_get_sound_ops());
	guard->unlock();
}

// Checks four of the positional sounds per frame.
void sound_device_t::handler()
{
	if (!check_pos)
		check_pos = playing.get_first();
	vptrlist_t::node_t *pos = check_pos;
	for (int i = 0; i < 4 && pos; i++) {
		vptrlist_t::node_t *next = playing.get_next(pos);
		snd_element_t *sound = (snd_element_t *)playing.get_ptr(pos);
		if (sound->flags & SEF_NEAR)
			check_distance(sound);
		pos = next ? next : playing.get_first();
	}
	check_pos = pos;
}

// Out of reach a loop is taken away, other sounds go on without being heard.
void sound_device_t::check_distance(snd_element_t *sound)
{
	bool far_away = sound->position.dist_squared(listener_pos) > sound->max_distance * sound->max_distance;
	if (!(sound->flags & SEF_LOOP)) {
		sound->heard = far_away ? 0.0f : get_volume(sound);
		pan(sound);
	} else if (far_away && !(sound->flags & SEF_MUTED)) {
		sound->flags |= SEF_MUTED;
		stop_sound(sound);
	} else if (!far_away && (sound->flags & SEF_MUTED)) {
		sound->flags &= ~SEF_MUTED;
		start_sound(sound);
	}
}

// From mm_alloc_mem
void *sound_device_t::read_file(const char *name, int *size)
{
	char ext[64];
	v_fnsplit(name, 0, 0, ext);
	if (strcmp(ext, "ogg")) {
		error("<ds8> unsupported file: '%s'", name);
		return 0;
	}
	void *file = vfs_open(name, 0, 0x1b6);
	if (!file) {
		error("<ds8> cannot open file: '%s'", name);
		return 0;
	}
	struct _stat st;
	vfs_fstat(file, &st);
	void *data = mm_alloc_mem(st.st_size);
	*size = vfs_read(file, data, st.st_size);
	vfs_close(file);
	return data;
}

void *sound_device_t::ci_mem_load(c_item_t *item)
{
	int size;
	samples_t *data = 0;
	port_ogg_t ogg;
	void *file = read_file(item->name, &size);
	if (!file)
		return 0;
	if (port_ogg_open(&ogg, file, size)) {
		data = (samples_t *)ci_alloc_mem(item, sizeof(samples_t) + ogg.frames * ogg.channels * sizeof(short));
		data->channels = ogg.channels;
		data->rate = ogg.rate;
		data->frames = port_ogg_read(&ogg, (short *)(data + 1));
		item->flags |= CIF_MEM_VALID;
		ci_mlru_add(item);
	} else
		error("<ds8> error loading ogg file: '%s'", item->name);
	mm_free_mem(file);
	return data;
}

port_voice_t *sound_device_t::open_voice(snd_element_t *sound)
{
	port_voice_t *voice;
	if (sound->flags & SEF_STREAM) {
		int size;
		if (streams >= MAX_STREAMS) {
			error("<ds8> all stream slots were used ('%s')", sound->item->name);
			return 0;
		}
		void *file = read_file(sound->item->name, &size);
		if (!file)
			return 0;
		voice = port_voice_stream(file, size);
		mm_free_mem(file);
		if (voice)
			streams++;
		else
			error("<ds8> error loading ogg stream: '%s'", sound->item->name);
		return voice;
	}
	samples_t *s = (samples_t *)ci_get_mem_fix(sound->item);
	if (!s)
		return 0;
	voice = port_voice_new((short *)(s + 1), s->frames, s->channels, s->rate);
	ci_unfix(sound->item);
	return voice;
}

int sound_device_t::start_sound(snd_element_t *sound)
{
	int rate, frames, position;
	port_voice_t *voice = open_voice(sound);
	if (!voice)
		return -1;
	sound->voice = voice;
	port_voice_info(voice, &rate, &frames, &position);
	if (!sound->base_rate)
		sound->base_rate = rate;
	sound->flags |= SEF_HW;
	loaded.append(sound);
	snd_update_hw_data(sound);  // may find that the sound is out of reach
	if (!(sound->flags & SEF_MUTED) && !(sound->flags & SEF_PAUSED))
		port_voice_play(voice, true, (sound->flags & SEF_LOOP) != 0);
	return 0;
}

void sound_device_t::forget(snd_element_t *sound)
{
	vptrlist_t::node_t *pos = playing.find_ptr(sound, 0);
	if (!pos)
		return;
	playing.remove_pos(pos);
	if (check_pos == pos)
		check_pos = 0;
}

void sound_device_t::stop_sound(snd_element_t *sound)
{
	if (sound->flags & SEF_HW) {
		if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D && !(sound->flags & SEF_MUTED))
			forget(sound);
		if (sound->flags & SEF_STREAM)
			streams--;
		port_voice_delete(sound->voice);
		sound->voice = 0;
		loaded.remove_pos(loaded.find_ptr(sound, 0));
		sound->flags &= ~SEF_HW;
	}
}

int sound_device_t::snd_add_sound(snd_element_t *sound)
{
	if (sound->flags & SEF_MUTED)
		return 0;
	if (start_sound(sound))
		return -1;
	if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D)
		playing.append(sound);
	return 0;
}

void sound_device_t::snd_rem_sound(snd_element_t *sound)
{
	stop_sound(sound);
	if (sound->flags & SEF_MUTED) {
		sound->flags &= ~SEF_MUTED;
		forget(sound);
	}
}

void sound_device_t::snd_precache_sound(snd_element_t *sound)
{
	if (!(sound->flags & SEF_STREAM))
		ci_get_mem_nofail(sound->item);
}

void sound_device_t::snd_listener(const vec3_t &pos, const matrix_t &matrix, const vec3_t &)
{
	vec3_t side(*ds8_reverse_stereo.value != '0' ? -1.0f : 1.0f, 0.0f, 0.0f);
	mult_vector_matrix(&right, &side, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	listener_pos = pos;
	for (vptrlist_t::node_t *n = loaded.get_first(); n; n = loaded.get_next(n))
		pan((snd_element_t *)loaded.get_ptr(n));
}

// DirectSound: full volume up to the smallest distance, then min / distance, no further change behind the largest one.
void sound_device_t::pan(snd_element_t *sound)
{
	float left_gain = sound->heard, right_gain = sound->heard;
	if (!(sound->flags & SEF_HW))
		return;
	if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		vec3_t way = sound->position - listener_pos;
		float distance = sqrtf(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
		if (distance > sound->min_distance && distance > 0.0f) {
			float side = (way[0] * right[0] + way[1] * right[1] + way[2] * right[2]) / distance;
			float reach = distance < sound->max_distance ? distance : sound->max_distance;
			float gain = reach > sound->min_distance ? sound->min_distance / reach : 1.0f;
			left_gain *= gain * sqrtf(side > 0.0f ? __max(0.0f, 1.0f - side) : 1.0f);
			right_gain *= gain * sqrtf(side < 0.0f ? __max(0.0f, 1.0f + side) : 1.0f);
		}
	}
	port_voice_gain(sound->voice, left_gain, right_gain);
}

void sound_device_t::snd_pause(snd_element_t *sound)
{
	if (sound->flags & SEF_HW)
		port_voice_play(sound->voice, false, (sound->flags & SEF_LOOP) != 0);
}

void sound_device_t::snd_resume(snd_element_t *sound)
{
	if (sound->flags & SEF_HW)
		port_voice_play(sound->voice, true, (sound->flags & SEF_LOOP) != 0);
}

int sound_device_t::snd_playing(snd_element_t *sound)
{
	if (sound->flags & (SEF_PAUSED | SEF_MUTED))
		return 1;
	return (sound->flags & SEF_HW) && port_voice_playing(sound->voice) ? 1 : -1;
}

void sound_device_t::snd_position(snd_element_t *sound, const vec3_t &pos)
{
	if ((sound->flags & SEF_HW) && (sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		sound->position = pos;  // snd.cpp does it only after this call
		pan(sound);
	}
}

// The table of src/ds8 (0 to 255 in hundredths of a decibel) is 1000 * log2((i + 0.25) / 256), but for less than a tenth of a decibel.
float sound_device_t::get_volume(snd_element_t *sound)
{
	bool music = (sound->flags & SEF_TYPE_MASK) == SEF_TYPE_MUSIC;
	int index = (int)(sound->volume * 255.0f * v_atof(music ? ds8_music_volume.value : ds8_sfx_volume.value));
	if (index <= 0)
		return 0.0f;
	if (index > 255)
		index = 255;
	return powf((index + 0.25f) / 256.0f, 1.6609640f);  // 10 ^ (1000 log2(x) / 2000)
}

void sound_device_t::snd_volume(snd_element_t *sound, float volume)
{
	if (sound->flags & SEF_HW) {
		sound->volume = volume;
		sound->heard = get_volume(sound);
		pan(sound);
	}
}

void sound_device_t::snd_distances(snd_element_t *sound, float min_distance, float max_distance)
{
	if ((sound->flags & SEF_HW) && (sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		sound->min_distance = min_distance;
		sound->max_distance = max_distance;
		check_distance(sound);
		pan(sound);
	}
}

void sound_device_t::snd_rate(snd_element_t *sound, float rate)
{
	int frequency = (int)(sound->base_rate * rate);
	if (!(sound->flags & SEF_HW))
		return;
	if (frequency < 100 || frequency > 100000)  // limits of DirectSound
		error("<ds8> error setting sound rate.(%s) [%d]", sound->item->name, frequency);
	else
		port_voice_rate(sound->voice, (float)frequency);
}

int sound_device_t::snd_get_stream_length(snd_element_t *sound)
{
	int rate, frames = 0, position;
	if (sound->flags & SEF_HW)
		port_voice_info(sound->voice, &rate, &frames, &position);
	return frames;
}

float sound_device_t::snd_get_stream_length_sec(snd_element_t *sound)
{
	int rate = 1, frames = 0, position;
	if (sound->flags & SEF_HW)
		port_voice_info(sound->voice, &rate, &frames, &position);
	return (float)frames / rate;
}

int sound_device_t::snd_get_stream_position(snd_element_t *sound)
{
	int rate, frames, position = -1;
	if (sound->flags & SEF_HW)
		port_voice_info(sound->voice, &rate, &frames, &position);
	return position;
}

float sound_device_t::snd_get_stream_position_sec(snd_element_t *sound)
{
	int rate = 1, frames, position = -1;
	if (sound->flags & SEF_HW)
		port_voice_info(sound->voice, &rate, &frames, &position);
	return (float)position / rate;
}

void sound_device_t::snd_set_stream_position(snd_element_t *sound, int position)
{
	if (sound->flags & SEF_HW)
		port_voice_seek(sound->voice, position);
}

void sound_device_t::snd_dev_info()
{
	message("SDL3 sound: %s, %d Hz", port_sound_driver(), v_atoi(ds8_mix_rate.value));
	message("Master music volume : %d %%", (int)(v_atof(ds8_music_volume.value) * 100.0f));
	message("Master sfx volume : %d %%", (int)(v_atof(ds8_sfx_volume.value) * 100.0f));
	message("Sounds: %d, streams: %d, 3D sounds: %d", loaded.get_count(), streams, playing.get_count());
	for (vptrlist_t::node_t *n = loaded.get_first(); n; n = loaded.get_next(n)) {
		snd_element_t *s = (snd_element_t *)loaded.get_ptr(n);
		message("  %s volume %g", s->item->name, s->heard);
	}
}

extern "C" dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	messages_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	snd2_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	guard = new sound_proc_t(handle);
	process_add(guard, -1, 0, 0);
	device = new sound_device_t;
	hw_device_insert(device);
	return guard;
}

extern "C" void DLL_shutdown() { guard->dll_finish(); }

// The tables of the engine's functions, as in src/ds8/ds8_dll.cpp
#include "vexgen/mem_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/hw_if.cpp"
#include "vexgen/cmd_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/snd2_if.cpp"
#include "vexgen/vfs_if.cpp"
