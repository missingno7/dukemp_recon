#ifndef DS8_DEVICE_H
#define DS8_DEVICE_H
// ds8.dll: DirectSound 8 output with Ogg Vorbis streams.
// Names of the virtual functions come from snd_device_t of p3shared.dll; private names and types are ours.
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include "plugins/snd_device.h"
#include "p3/p3_process.h"
#include "p3/p3_containers.h"
#include "p3/p3_memory.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"

extern "C" {
extern void (*hw_device_insert)(hw_device_t *device);
extern void (*hw_device_remove)(hw_device_t *device);
extern c_item_ops *(*snd_sys_get_sound_ops)();

// vorbisfile.dll
struct OggVorbis_File {
	int opaque[180];
};

struct vorbis_info {
	int version;
	int channels;
	long rate;
};

struct ov_callbacks {
	size_t (*read_func)(void *data, size_t size, size_t count, void *file);
	int (*seek_func)(void *file, __int64 offset, int whence);
	int (*close_func)(void *file);
	long (*tell_func)(void *file);
};

int ov_open_callbacks(void *datasource, OggVorbis_File *vf, char *initial, long ibytes, ov_callbacks callbacks);
vorbis_info *ov_info(OggVorbis_File *vf, int link);
long ov_read(OggVorbis_File *vf, char *buffer, int length, int bigendianp, int word, int sgned, int *bitstream);
__int64 ov_pcm_total(OggVorbis_File *vf, int link);
int ov_raw_seek(OggVorbis_File *vf, long pos);
double ov_time_total(OggVorbis_File *vf, int link);
__int64 ov_pcm_tell(OggVorbis_File *vf);
double ov_time_tell(OggVorbis_File *vf);
int ov_pcm_seek(OggVorbis_File *vf, __int64 pos);
int ov_clear(OggVorbis_File *vf);
}

enum {  // snd_element_t::flags
	SEF_TYPE_3D = 1,
	SEF_TYPE_MUSIC = 2,
	SEF_TYPE_MASK = 3,
	SEF_LOOP = 4,
	SEF_STREAM = 8,
	SEF_SOFTWARE = 0x10,   // mixed in software
	SEF_NEAR = 0x20,       // checked against the maximum distance (inferred)
	SEF_PAUSED = 0x80,
	SEF_HW = 0x400,        // has a DirectSound buffer
	SEF_MUTED = 0x800,     // out of range; for streams: raw data instead of Ogg
	SEF_RAW = 0x800
};

struct hw_context_t {
	HWND main;     // 0x0  the window that exists always
	HWND window;   // 0x4
};

struct snd_element_t {
	unsigned int flags;    // 0x0
	int unk_4;             // 0x4
	c_item_t *item;        // 0x8
	void *stream;          // 0xc  file or OggVorbis_File
	vec3_t position;       // 0x10
	char unk_1c[24];       // 0x1c
	float volume;          // 0x34
	int unk_38;            // 0x38
	float max_distance;    // 0x3c
	char unk_40[12];       // 0x40
	int rate;              // 0x4c
	char unk_50[16];       // 0x50
	IDirectSoundBuffer *buffer;      // 0x60
	IDirectSound3DBuffer *buffer3d;  // 0x64
	IDirectSoundNotify *notify;      // 0x68
	int data_start;        // 0x6c
	int write_pos;         // 0x70  where the next part of the stream goes
	int play_pos;          // 0x74  last known position of a stream that does not loop
	int block_size;        // 0x78  a stream buffer has 16 blocks
	int remaining;         // 0x7c  bytes left in the file
};

class ds8_device_t : public snd_device_t {  // size 0x88
public:
	bool hw_3d;            // 0x14
	DWORD location;        // 0x18  DSBCAPS_LOC... or DSBCAPS_STATIC
	float distance_scale;  // 0x1c
	IDirectSound8 *ds;     // 0x20
	IDirectSound3DListener *listener;  // 0x24
	DWORD thread_id;       // 0x28
	HANDLE thread;         // 0x2c
	bmem_manager node_mem; // 0x30
	vptrlist_t playing;    // 0x44  positional sounds
	vptrlist_t loaded;     // 0x58
	vptrlist_t::node_t *check_pos;   // 0x6c
	vec3_t listener_pos;   // 0x70
	int samples_size;      // 0x7c
	int samples_count;     // 0x80
	int unk_84;            // 0x84

	ds8_device_t();
	virtual ~ds8_device_t();
	virtual bool detect();
	virtual bool init();
	virtual void shutdown();
	virtual void handler();
	virtual const char *get_name();
	virtual const char *get_hardware_name();
	virtual void *ci_mem_load(c_item_t *item);
	virtual int snd_add_sound(snd_element_t *sound);
	virtual void snd_rem_sound(snd_element_t *sound);
	virtual void snd_precache_sound(snd_element_t *sound);
	virtual void snd_listener(const vec3_t &pos, const matrix_t &matrix, const vec3_t &velocity);
	virtual void snd_absorption(float absorption);
	virtual void snd_distance_factor(float factor);
	virtual void snd_pause(snd_element_t *sound);
	virtual void snd_resume(snd_element_t *sound);
	virtual int snd_playing(snd_element_t *sound);
	virtual void snd_position(snd_element_t *sound, const vec3_t &pos);
	virtual void snd_velocity(snd_element_t *sound, const vec3_t &velocity);
	virtual void snd_direction(snd_element_t *sound, const vec3_t &direction);
	virtual void snd_volume(snd_element_t *sound, float volume);
	virtual void snd_distances(snd_element_t *sound, float min_distance, float max_distance);
	virtual void snd_rate(snd_element_t *sound, float rate);
	virtual void snd_occlusion(snd_element_t *sound, float occlusion);
	virtual void snd_obstruction(snd_element_t *sound, float obstruction);
	virtual void snd_dev_info();
	virtual int snd_get_stream_length(snd_element_t *sound);
	virtual float snd_get_stream_length_sec(snd_element_t *sound);
	virtual int snd_get_stream_position(snd_element_t *sound);
	virtual float snd_get_stream_position_sec(snd_element_t *sound);
	virtual void snd_set_stream_position(snd_element_t *sound, int position);

	// Finds the format and the samples of a RIFF WAVE file; name ours (0x33f0).
	bool parse_wav(void *file, WAVEFORMATEX **format, void **samples, int *size);
	void check_distance(snd_element_t *sound);
	int start_sound(snd_element_t *sound);
	void stop_sound(snd_element_t *sound);
	bool load_sound(snd_element_t *sound);
	bool open_stream(snd_element_t *sound);
	bool restore_sound(snd_element_t *sound);
	bool fill_buffer(void *samples, snd_element_t *sound);
	bool create_buffer(void *samples, snd_element_t *sound);
	void fill_stream(snd_element_t *sound, bool rewind);
	void update_stream(snd_element_t *sound);
	void play_stream(snd_element_t *sound);
	int get_ds_volume(snd_element_t *sound);
};

class ds8_proc_t : public dlguard_proc_t {  // size 0xd0
public:
	ds8_proc_t(void *handle);
	virtual void dll_finish();
};

extern ds8_proc_t *ds8_guard;
extern ds8_device_t *ds8_device;

#endif
