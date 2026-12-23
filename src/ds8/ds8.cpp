// ds8.dll: DirectSound 8 output with Ogg Vorbis streams.
// Names of the virtual functions come from snd_device_t of p3shared.dll; private names and types are ours.
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <dxerr8.h>
#include <string.h>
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
#include "plugins/p3_inl.h"
#include "plugins/cvar_def.h"

void messages_if_init(void *);
void mem_if_init(void *);
void sys_if_init(void *);
void hw_if_init(void *);
void cmd_if_init(void *);
void vprocess_if_init(void *);
void snd2_if_init(void *);
void vfs_if_init(void *);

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

#define MAX_STREAMS 16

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

static ds8_proc_t *ds8_guard;
static ds8_device_t *ds8_device;
static snd_element_t *streams[MAX_STREAMS];
static HANDLE stream_events[MAX_STREAMS * 2];  // twice the same, so that the wait can start at any stream
static OggVorbis_File ogg_files[MAX_STREAMS];
static CRITICAL_SECTION stream_lock;
extern int ds8_volume_table[256];

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	messages_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	snd2_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	ds8_guard = new ds8_proc_t(handle);
	process_add(ds8_guard, -1, 0, 0);
	ds8_device = new ds8_device_t;
	hw_device_insert(ds8_device);
	return ds8_guard;
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
	if (ds8_device) {
		hw_device_remove(ds8_device);
		delete ds8_device;
		ds8_device = 0;
	}
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

ds8_proc_t::ds8_proc_t(void *handle) : dlguard_proc_t(handle)
{
}

// The linker folded this into DLL_shutdown.
void ds8_proc_t::dll_finish()
{
	if (ds8_device) {
		hw_device_remove(ds8_device);
		delete ds8_device;
		ds8_device = 0;
	}
}

ds8_device_t::ds8_device_t()
{
	cvar_register_variable(&ds8_reverse_stereo, 0);
	cvar_register_variable(&ds8_music_volume, 0);
	cvar_register_variable(&ds8_sfx_volume, 0);
	cvar_register_variable(&ds8_balance, 0);
	cvar_register_variable(&ds8_music_enabled, 0);
	cvar_register_variable(&ds8_sfx_enabled, 0);
	cvar_register_variable(&ds8_3d_emulated, 0);
	cvar_register_variable(&ds8_mix_rate, 0);
	cvar_register_variable(&ds8_mix_depth, 0);
	cvar_register_variable(&ds8_mix_channels, 0);
	ref_name = "ds8";
	samples_size = 0;
	samples_count = 0;
	unk_84 = 0;
	ds = 0;
	listener = 0;
	thread = 0;
	thread_id = 0;
	vptrlist_t::init_mm_only(32, &node_mem);
	playing.init_mm(&node_mem);
	loaded.init_mm(&node_mem);
	check_pos = 0;
	location = DSBCAPS_LOCDEFER;
}

ds8_device_t::~ds8_device_t()
{
}

const char *ds8_device_t::get_name()
{
	return "DirectSound3D System";
}

const char *ds8_device_t::get_hardware_name()
{
	return "DirectSound hardware";
}

static DWORD WINAPI stream_thread(void *param);

#define DSRELEASE(p) { p->Release(); p = 0; }

bool ds8_device_t::init()
{
	cvar_link(cvar_get("s_reverse_stereo"), &ds8_reverse_stereo);
	cvar_link(cvar_get("s_music_volume"), &ds8_music_volume);
	cvar_link(cvar_get("s_sfx_volume"), &ds8_sfx_volume);
	cvar_link(cvar_get("s_balance"), &ds8_balance);
	cvar_link(cvar_get("s_music_enabled"), &ds8_music_enabled);
	cvar_link(cvar_get("s_sfx_enabled"), &ds8_sfx_enabled);
	cvar_link(cvar_get("s_3d_emulated"), &ds8_3d_emulated);
	cvar_link(cvar_get("s_mix_rate"), &ds8_mix_rate);
	cvar_link(cvar_get("s_mix_depth"), &ds8_mix_depth);
	cvar_link(cvar_get("s_mix_channels"), &ds8_mix_channels);
	hw_3d = !v_atoi(ds8_3d_emulated.value);
	playing.remove_all();

	thread = CreateThread(0, 0, stream_thread, this, 0, &thread_id);
	if (!thread) {
		error("<ds8> cannot create notification thread");
		return false;
	}
	SetThreadPriority(thread, THREAD_PRIORITY_HIGHEST);
	int i;
	for (i = 0; i < MAX_STREAMS; i++) {
		stream_events[i] = CreateEvent(0, 0, 0, 0);
		if (!stream_events[i]) {
			error("<ds8> cannot create notification event");
			return false;
		}
		stream_events[i + MAX_STREAMS] = stream_events[i];
		streams[i] = 0;
	}
	InitializeCriticalSection(&stream_lock);

	HRESULT hr = DirectSoundCreate8(0, &ds, 0);
	if (FAILED(hr)) {
		error("<ds8> error creating DS [%s]", DXGetErrorString8(hr));
		return false;
	}
	hr = ds->SetCooperativeLevel(hw_get_context()->main, DSSCL_PRIORITY);
	if (FAILED(hr)) {
		error("<ds8> error setting cooperative level [%s]", DXGetErrorString8(hr));
		DSRELEASE(ds);
		return false;
	}

	IDirectSoundBuffer *primary;
	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
	desc.dwBufferBytes = 0;
	desc.lpwfxFormat = 0;
	hr = ds->CreateSoundBuffer(&desc, &primary, 0);
	if (FAILED(hr)) {
		error("<ds8> error creating primary buffer [%s]", DXGetErrorString8(hr));
		DSRELEASE(ds);
		return false;
	}

	WAVEFORMATEX format;
	format.cbSize = 0;
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = v_atoi(ds8_mix_channels.value);
	format.nSamplesPerSec = v_atoi(ds8_mix_rate.value);
	format.wBitsPerSample = v_atoi(ds8_mix_depth.value);
	format.nBlockAlign = format.wBitsPerSample / 8 * format.nChannels;
	format.nAvgBytesPerSec = format.nBlockAlign * format.nSamplesPerSec;
	hr = primary->SetFormat(&format);
	if (FAILED(hr)) {
		error("<ds8> error setting format of primary buffer [%s]", DXGetErrorString8(hr));
		DSRELEASE(primary);
		DSRELEASE(ds);
		return false;
	}
	if (FAILED(primary->QueryInterface(IID_IDirectSound3DListener, (void **)&listener))) {
		error("<ds8> error querying 3D listener [%s]", DXGetErrorString8(hr));
		DSRELEASE(primary);
		DSRELEASE(ds);
		return false;
	}
	listener->SetRolloffFactor(1.0f, DS3D_DEFERRED);
	listener->SetOrientation(0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, DS3D_DEFERRED);
	listener->CommitDeferredSettings();
	if (primary)
		DSRELEASE(primary);

	DSCAPS caps;
	caps.dwSize = sizeof(caps);
	if (SUCCEEDED(ds->GetCaps(&caps))) {
		if (caps.dwMaxHwMixingStaticBuffers > 0 && caps.dwMaxHwMixingStreamingBuffers == 0)
			location = DSBCAPS_STATIC;
		else
			location = DSBCAPS_LOCDEFER;
	}
	if (!hw_3d)
		location = DSBCAPS_LOCSOFTWARE;

	DWORD config;
	ds->GetSpeakerConfig(&config);
	const char *names[] = { "Dolby 5.1", "headphone", "mono", "quad", "stereo", "surround" };
	int speakers = 4;
	switch (DSSPEAKER_CONFIG(config)) {
	case DSSPEAKER_5POINT1:
		speakers = 0;
		break;
	case DSSPEAKER_HEADPHONE:
		speakers = 1;
		break;
	case DSSPEAKER_MONO:
		speakers = 2;
		break;
	case DSSPEAKER_QUAD:
		speakers = 3;
		break;
	case DSSPEAKER_STEREO:
		speakers = 4;
		break;
	case DSSPEAKER_SURROUND:
		speakers = 5;
		break;
	}
	message("<ds8> using %s speakers", names[speakers]);

	ds8_guard->lock();
	snd_device_t::init();
	listener_pos = vec3_t(66666666.6f, 66666666.6f, 66666666.6f);
	state = HS_running;
	return true;
}

void ds8_device_t::shutdown()
{
	snd_device_t::shutdown();
	if (thread) {
		PostThreadMessage(thread_id, WM_QUIT, 0, 0);
		WaitForSingleObject(thread, INFINITE);
		CloseHandle(thread);
	}
	for (int i = 0; i < MAX_STREAMS; i++)
		CloseHandle(stream_events[i]);
	DeleteCriticalSection(&stream_lock);
	mm_hw_free_all_ops(snd_sys_get_sound_ops());
	mm_mem_free_all_ops(snd_sys_get_sound_ops());
	if (listener) {
		listener->Release();
		listener = 0;
	}
	if (ds) {
		ds->Release();
		ds = 0;
	}
	ds8_guard->unlock();
}

bool ds8_device_t::detect()
{
	HRESULT hr = DirectSoundCreate8(0, &ds, 0);
	if (FAILED(hr)) {
		error("<ds8> error detecting DirectSound8 [%s]", DXGetErrorString8(hr));
		return false;
	}
	ds->Release();
	ds = 0;
	return true;
}

// Checks four of the positional sounds per frame.
void ds8_device_t::handler()
{
	if (!check_pos)
		check_pos = playing.get_first();
	vptrlist_t::node_t *pos = check_pos;
	for (int i = 0; i < 4; i++) {
		if (!pos)
			break;
		vptrlist_t::node_t *next = playing.get_next(pos);
		snd_element_t *sound = (snd_element_t *)playing.get_ptr(pos);
		if (sound->flags & SEF_NEAR)
			check_distance(sound);
		pos = next;
		if (!pos)
			pos = playing.get_first();
	}
	check_pos = pos;
}

void ds8_device_t::check_distance(snd_element_t *sound)
{
	if (sound->position.dist_squared(listener_pos) > sound->max_distance * sound->max_distance) {
		if (sound->flags & SEF_LOOP) {
			if (!(sound->flags & SEF_MUTED)) {
				sound->flags |= SEF_MUTED;
				stop_sound(sound);
			}
		} else {
			sound->buffer->SetVolume(DSBVOLUME_MIN);
		}
	} else {
		if (sound->flags & SEF_LOOP) {
			if (sound->flags & SEF_MUTED) {
				sound->flags &= ~SEF_MUTED;
				start_sound(sound);
			}
		} else {
			IDirectSoundBuffer *buffer = sound->buffer;
			buffer->SetVolume(get_ds_volume(sound));
		}
	}
}

static size_t stream_read(void *data, size_t size, size_t count, void *file);
static int stream_seek(void *file, __int64 offset, int whence);
static int stream_close(void *file);
static long stream_tell(void *file);

#pragma pack(push, 1)
struct sample_header_t {  // the samples follow; name ours
	WAVEFORMATEX format;
	int size;  // 0x12
};
#pragma pack(pop)

// Loads a whole sound, .wav or .ogg.
void *ds8_device_t::ci_mem_load(c_item_t *item)
{
	const char *name = item->name;
	void *data = 0;
	char ext[64];
	v_fnsplit(name, 0, 0, ext);
	if (strcmp(ext, "wav") && strcmp(ext, "ogg")) {
		error("<ds8> unsupported file: '%s'", name);
		return 0;
	}
	void *file = vfs_open(name, 0, 0x1b6);
	if (!file) {
		error("<ds8> cannot open file: '%s'", name);
		return 0;
	}
	sample_header_t header;
	if (!strcmp(ext, "wav")) {
		struct _stat st;
		vfs_fstat(file, &st);
		int length = st.st_size;
		void *buffer = mm_alloc_mem(length);
		vfs_read(file, buffer, length);
		WAVEFORMATEX *format;
		void *samples;
		int size;
		if (parse_wav(buffer, &format, &samples, &size)) {
			header.format = *format;
			header.size = size;
			data = ci_alloc_mem(item, size + sizeof(sample_header_t));
			*(sample_header_t *)data = header;
			mm_memcpy((char *)data + sizeof(sample_header_t), samples, size);
		} else
			error("<ds8> unsupported wav file: '%s'", name);
		mm_free_mem(buffer);
	}
	if (!strcmp(ext, "ogg")) {
		OggVorbis_File vf;
		ov_callbacks callbacks = { stream_read, stream_seek, stream_close, stream_tell };
		if (ov_open_callbacks(file, &vf, 0, 0, callbacks) < 0)
			error("<ds8> error loading ogg file: '%s'", name);
		else {
			int bitstream = -1;
			vorbis_info *info = ov_info(&vf, -1);
			int size = (int)ov_pcm_total(&vf, -1) * info->channels * 2;
			header.format.cbSize = 0;
			header.format.wFormatTag = WAVE_FORMAT_PCM;
			header.format.nChannels = info->channels;
			header.format.nSamplesPerSec = info->rate;
			header.format.wBitsPerSample = 16;
			header.format.nBlockAlign = header.format.nChannels * 2;
			header.format.nAvgBytesPerSec = header.format.nBlockAlign * header.format.nSamplesPerSec;
			header.size = size;
			data = ci_alloc_mem(item, size + sizeof(sample_header_t));
			*(sample_header_t *)data = header;
			char *p = (char *)data + sizeof(sample_header_t);
			while (size > 0) {
				int n = ov_read(&vf, p, size, 0, 2, 1, &bitstream);
				if (n <= 0) {
					if (n < 0)
						error("<ds8> error decoding ogg file: '%s'", item->name);
					break;
				}
				size -= n;
				p += n;
			}
			ov_clear(&vf);
		}
	}
	vfs_close(file);
	if (data) {
		item->flags |= CIF_MEM_VALID;
		ci_mlru_add(item);
	}
	return data;
}

static size_t stream_read(void *data, size_t size, size_t count, void *file)
{
	return vfs_read(file, data, size * count) / size;
}

static int stream_seek(void *file, __int64 offset, int whence)
{
	return vfs_seek(file, (long)offset, whence);
}

static int stream_close(void *file)
{
	return 0;
}

static long stream_tell(void *file)
{
	return vfs_seek(file, 0, SEEK_CUR);
}

// Loads the samples into the hardware buffer again after it was lost.
bool ds8_device_t::restore_sound(snd_element_t *sound)
{
	void *samples = ci_get_mem_fix(sound->item);
	if (!samples)
		return false;
	if (!fill_buffer(samples, sound)) {
		ci_unfix(sound->item);
		return false;
	}
	ci_unfix(sound->item);
	return true;
}

bool ds8_device_t::load_sound(snd_element_t *sound)
{
	void *samples = ci_get_mem_fix(sound->item);
	if (!samples)
		return false;
	if (!create_buffer(samples, sound)) {
		ci_unfix(sound->item);
		return false;
	}
	ci_unfix(sound->item);
	DSBCAPS caps;
	caps.dwSize = sizeof(caps);
	int size = FAILED(sound->buffer->GetCaps(&caps)) ? 0 : caps.dwBufferBytes;
	samples_size += size;
	samples_count++;
	return true;
}

int ds8_device_t::start_sound(snd_element_t *sound)
{
	if (sound->flags & SEF_STREAM) {
		if (!open_stream(sound)) {
			void *stream = sound->stream;
			if (stream) {
				sound->stream = 0;
				if (sound->flags & SEF_RAW)
					vfs_close(stream);
				else
					ov_clear((OggVorbis_File *)stream);
			}
			return -1;
		}
		IDirectSoundBuffer *buffer = sound->buffer;
		if (!sound->rate)
			buffer->GetFrequency((DWORD *)&sound->rate);
		sound->flags |= SEF_HW;
		loaded.append(sound);
		snd_update_hw_data(sound);
		play_stream(sound);
		return 0;
	}
	if (!load_sound(sound))
		return -1;
	IDirectSoundBuffer *buffer = sound->buffer;
	if (!sound->rate)
		buffer->GetFrequency((DWORD *)&sound->rate);
	sound->flags |= SEF_HW;
	loaded.append(sound);
	snd_update_hw_data(sound);
	if (!(sound->flags & SEF_MUTED)) {
		HRESULT hr;
		if (sound->flags & SEF_LOOP)
			hr = buffer->Play(0, 0, DSBPLAY_LOOPING);
		else
			hr = buffer->Play(0, 0, 0);
		if (hr == DSERR_BUFFERLOST) {
			hr = buffer->Restore();
			if (SUCCEEDED(hr))
				restore_sound(sound);
			else
				error("<ds8> cannot restore lost buffer.(%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		}
		if (sound->flags & SEF_PAUSED)
			snd_pause(sound);
	}
	return 0;
}

void ds8_device_t::stop_sound(snd_element_t *sound)
{
	if (sound->flags & SEF_HW) {
		sound->buffer->Stop();
		if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
			sound->buffer3d->Release();
			if (!(sound->flags & SEF_MUTED)) {
				vptrlist_t::node_t *pos = playing.find_ptr(sound, 0);
				playing.remove_pos(pos);
				if (check_pos == pos)
					check_pos = 0;
			}
		}
		if (sound->flags & SEF_STREAM) {
			EnterCriticalSection(&stream_lock);
			void *stream = sound->stream;
			sound->stream = 0;
			if (sound->flags & SEF_RAW)
				vfs_close(stream);
			else
				ov_clear((OggVorbis_File *)stream);
			sound->notify->Release();
			sound->buffer->Release();
			for (int i = 0; i < MAX_STREAMS; i++) {
				if (streams[i] == sound) {
					streams[i] = 0;
					ResetEvent(stream_events[i]);
					break;
				}
			}
			LeaveCriticalSection(&stream_lock);
		} else {
			DSBCAPS caps;
			caps.dwSize = sizeof(caps);
			int size = FAILED(sound->buffer->GetCaps(&caps)) ? 0 : caps.dwBufferBytes;
			samples_size -= size;
			samples_count--;
			sound->buffer->Release();
		}
		loaded.remove_pos(loaded.find_ptr(sound, 0));
		sound->flags &= ~SEF_HW;
	}
}

int ds8_device_t::snd_add_sound(snd_element_t *sound)
{
	if (sound->flags & SEF_MUTED)
		return 0;
	if (!start_sound(sound)) {
		if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D)
			playing.append(sound);
		return 0;
	}
	return -1;
}

void ds8_device_t::snd_rem_sound(snd_element_t *sound)
{
	stop_sound(sound);
	if (sound->flags & SEF_MUTED) {
		sound->flags &= ~SEF_MUTED;
		vptrlist_t::node_t *pos = playing.find_ptr(sound, 0);
		playing.remove_pos(pos);
		if (check_pos == pos)
			check_pos = 0;
	}
}

void ds8_device_t::snd_precache_sound(snd_element_t *sound)
{
	if (!(sound->flags & SEF_STREAM))
		ci_get_mem_nofail(sound->item);
}

void ds8_device_t::snd_listener(const vec3_t &pos, const matrix_t &matrix, const vec3_t &velocity)
{
	listener_pos = pos;
	vec3_t top;
	if (*ds8_reverse_stereo.value != '0')
		top.set(0.0f, -1.0f, 0.0f);
	else
		top.set(0.0f, 1.0f, 0.0f);
	vec3_t front(0.0f, 0.0f, 1.0f);
	mult_vector_matrix(&front, &front, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	mult_vector_matrix(&top, &top, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	vec3_t p = pos * distance_scale;
	vec3_t v = velocity * distance_scale;
	listener->SetPosition(p[0], p[1], p[2], DS3D_DEFERRED);
	listener->SetVelocity(v[0], v[1], v[2], DS3D_DEFERRED);
	listener->SetOrientation(front[0], front[1], front[2], top[0], top[1], top[2], DS3D_DEFERRED);
	listener->CommitDeferredSettings();
}

void ds8_device_t::snd_absorption(float absorption)
{
}

void ds8_device_t::snd_distance_factor(float factor)
{
	distance_scale = 1.0f / factor;
	message("<ds8> distance factor:%g", distance_scale);
}

void ds8_device_t::snd_pause(snd_element_t *sound)
{
	if (sound->flags & SEF_HW)
		sound->buffer->Stop();
}

void ds8_device_t::snd_resume(snd_element_t *sound)
{
	if (sound->flags & SEF_HW) {
		HRESULT hr;
		if (sound->flags & SEF_STREAM) {
			hr = sound->buffer->Play(0, 0, DSBPLAY_LOOPING);
			if (hr == DSERR_BUFFERLOST) {
				hr = sound->buffer->Restore();
				if (FAILED(hr))
					error("<ds8> cannot restore lost buffer.(%s) [%s]", sound->item->name, DXGetErrorString8(hr));
			}
		} else {
			if (sound->flags & SEF_LOOP)
				hr = sound->buffer->Play(0, 0, DSBPLAY_LOOPING);
			else
				hr = sound->buffer->Play(0, 0, 0);
			if (hr == DSERR_BUFFERLOST) {
				hr = sound->buffer->Restore();
				if (SUCCEEDED(hr))
					restore_sound(sound);
				else
					error("<ds8> cannot restore lost buffer.(%s) [%s]", sound->item->name, DXGetErrorString8(hr));
			}
		}
	}
}

int ds8_device_t::snd_playing(snd_element_t *sound)
{
	if (sound->flags & SEF_PAUSED)
		return 1;
	if (sound->flags & SEF_MUTED)
		return 1;
	if (sound->flags & SEF_HW) {
		DWORD status;
		if (SUCCEEDED(sound->buffer->GetStatus(&status))) {
			if (status & DSBSTATUS_PLAYING)
				return 1;
		} else {
			error("<ds8> error getting sound status.(%s)", sound->item->name);
		}
	}
	return -1;
}

void ds8_device_t::snd_position(snd_element_t *sound, const vec3_t &pos)
{
	if ((sound->flags & SEF_HW) && (sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D)
		sound->buffer3d->SetPosition(pos[0] * distance_scale, pos[1] * distance_scale, pos[2] * distance_scale, DS3D_DEFERRED);
}

void ds8_device_t::snd_velocity(snd_element_t *sound, const vec3_t &velocity)
{
}

void ds8_device_t::snd_direction(snd_element_t *sound, const vec3_t &direction)
{
}

void ds8_device_t::snd_occlusion(snd_element_t *sound, float occlusion)
{
}

void ds8_device_t::snd_obstruction(snd_element_t *sound, float obstruction)
{
}

int ds8_device_t::get_ds_volume(snd_element_t *sound)
{
	float volume = sound->volume * 255.0f;
	unsigned int type = sound->flags & SEF_TYPE_MASK;
	if (type <= SEF_TYPE_3D || type != SEF_TYPE_MUSIC)
		volume *= v_atof(ds8_sfx_volume.value);
	else
		volume *= v_atof(ds8_music_volume.value);
	int index = (int)volume;
	if (index > 255)
		index = 255;
	return ds8_volume_table[index];
}

void ds8_device_t::snd_volume(snd_element_t *sound, float volume)
{
	if (sound->flags & SEF_HW) {
		sound->volume = volume;
		volatile int ds_volume = get_ds_volume(sound);  // the original keeps this local in memory; volatile is our guess
		sound->buffer->SetVolume(ds_volume);
	}
}

void ds8_device_t::snd_distances(snd_element_t *sound, float min_distance, float max_distance)
{
	if ((sound->flags & SEF_HW) && (sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		IDirectSound3DBuffer *buffer3d = sound->buffer3d;
		buffer3d->SetMinDistance(min_distance * distance_scale, DS3D_DEFERRED);
		buffer3d->SetMaxDistance(max_distance * distance_scale, DS3D_DEFERRED);
		check_distance(sound);
	}
}

void ds8_device_t::snd_rate(snd_element_t *sound, float rate)
{
	if (sound->flags & SEF_HW) {
		DWORD frequency = (int)(sound->rate * rate);
		HRESULT hr = sound->buffer->SetFrequency(frequency);
		if (FAILED(hr))
			error("<ds8> error setting sound rate.(%s) [%s]", sound->item->name, DXGetErrorString8(hr));
	}
}

int ds8_device_t::snd_get_stream_length(snd_element_t *sound)
{
	if (sound->flags & SEF_HW) {
		if (sound->flags & SEF_RAW)
			return (int)sound->item->user_p;
		if (sound->stream)
			return (int)ov_pcm_total((OggVorbis_File *)sound->stream, -1);
	}
	return 0;
}

float ds8_device_t::snd_get_stream_length_sec(snd_element_t *sound)
{
	if (sound->flags & SEF_HW) {
		if (sound->flags & SEF_RAW)
			return (float)(int)sound->item->user_p / sound->rate;
		if (sound->stream)
			return (float)ov_time_total((OggVorbis_File *)sound->stream, -1);
	}
	return 0.0f;
}

int ds8_device_t::snd_get_stream_position(snd_element_t *sound)
{
	if (sound->flags & SEF_HW) {
		if (sound->flags & SEF_RAW) {
			WAVEFORMATEX format;
			int remaining = sound->remaining;
			sound->buffer->GetFormat(&format, sizeof(format), 0);
			return (int)sound->item->user_p - remaining / format.nBlockAlign;
		}
		if (sound->stream)
			return (int)ov_pcm_tell((OggVorbis_File *)sound->stream);
	}
	return -1;
}

float ds8_device_t::snd_get_stream_position_sec(snd_element_t *sound)
{
	if (sound->flags & SEF_HW) {
		if (sound->flags & SEF_RAW) {
			WAVEFORMATEX format;
			int remaining = sound->remaining;
			int length = (int)sound->item->user_p;
			sound->buffer->GetFormat(&format, sizeof(format), 0);
			return (float)(length - remaining / format.nBlockAlign) / sound->rate;
		}
		if (sound->stream)
			return (float)ov_time_tell((OggVorbis_File *)sound->stream);
	}
	return -1.0f;
}

void ds8_device_t::snd_set_stream_position(snd_element_t *sound, int position)
{
	if (sound->flags & SEF_HW) {
		EnterCriticalSection(&stream_lock);
		if (sound->flags & SEF_RAW) {
			WAVEFORMATEX format;
			sound->buffer->GetFormat(&format, sizeof(format), 0);
			vfs_seek(sound->stream, format.nBlockAlign * position + sound->data_start, SEEK_SET);
		} else if (sound->stream) {
			if (ov_pcm_seek((OggVorbis_File *)sound->stream, position)) {
				error("error seeking ogg stream.");
				LeaveCriticalSection(&stream_lock);
				return;
			}
		}
		sound->buffer->Stop();
		fill_stream(sound, false);
		play_stream(sound);
		LeaveCriticalSection(&stream_lock);
	}
}

void ds8_device_t::snd_dev_info()
{
	message("----------------------------------------");
	message("---      DS8 device information      ---");
	message("----------------------------------------");
	switch (v_atoi(ds8_mix_channels.value)) {
	case 1:
		message("Mixing : mono");
		break;
	case 2:
		message("Mixing : stereo");
		break;
	}
	message("Mixing depth : %d bits", v_atoi(ds8_mix_depth.value));
	message("Mixing frequency : %d Hz", v_atoi(ds8_mix_rate.value));
	if (!v_atoi(ds8_3d_emulated.value))
		message("3DSound is not emulated.");
	else
		message("3DSound is emulated.");
	message("----------------------------------------");
	message("Master music volume : %d %%", (int)(v_atof(ds8_music_volume.value) * 100.0f));
	message("Master sfx volume : %d %%", (int)(v_atof(ds8_sfx_volume.value) * 100.0f));
	message("----------------------------------------");
	if (ds) {
		message("Master samples size : %d (%d kB)", samples_size, samples_size / 1024);
		message("Master samples count:%d", samples_count);
		int count = 0;
		for (int i = 0; i < MAX_STREAMS; i++) {
			if (streams[i])
				count++;
		}
		message("Total active streams loaded :%d", count);
		DSCAPS caps;
		caps.dwSize = sizeof(caps);
		if (SUCCEEDED(ds->GetCaps(&caps)))
			message("Cpu overhead :%d", caps.dwPlayCpuOverheadSwBuffers);
		message("Total 3D sounds:%d", playing.get_count());
		int active = 0;
		int muted = 0;
		for (vptrlist_t::node_t *pos = playing.get_first(); pos; pos = playing.get_next(pos)) {
			snd_element_t *sound = (snd_element_t *)playing.get_ptr(pos);
			if (sound) {
				if (sound->flags & SEF_MUTED)
					muted++;
				else
					active++;
			}
		}
		message("Playing 3D sounds:%d", active);
		message("Muted 3D sounds:%d", muted);
	}
	message("--------------------------------");
}

void ds8_device_t::play_stream(snd_element_t *sound)
{
	if (!(sound->flags & SEF_MUTED)) {
		if (sound->buffer->Play(0, 0, DSBPLAY_LOOPING) == DSERR_BUFFERLOST) {
			HRESULT hr = sound->buffer->Restore();
			if (FAILED(hr))
				error("<ds8> cannot restore lost buffer.(%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		}
		if (sound->flags & SEF_PAUSED)
			snd_pause(sound);
	}
}

bool ds8_device_t::parse_wav(void *file, WAVEFORMATEX **format, void **samples, int *size)
{
	if (!file)
		return false;
	DWORD *p = (DWORD *)file;
	DWORD id = *p++;
	DWORD length = *p++;
	DWORD type = *p++;
	if (id != MAKEFOURCC('R', 'I', 'F', 'F'))
		return false;
	if (type != MAKEFOURCC('W', 'A', 'V', 'E'))
		return false;
	DWORD *end = (DWORD *)((char *)p + length - sizeof(DWORD));
	while (p < end) {
		id = *p++;
		length = *p++;
		if (id == MAKEFOURCC('f', 'm', 't', ' ')) {
			if (length < sizeof(WAVEFORMAT))
				return false;
			*format = (WAVEFORMATEX *)p;
		} else if (id == MAKEFOURCC('d', 'a', 't', 'a'))
			break;
		p = (DWORD *)((char *)p + ((length + 1) & ~1));
	}
	*size = length;
	*samples = p;
	return true;
}

bool ds8_device_t::create_buffer(void *samples, snd_element_t *sound)
{
	IDirectSoundBuffer *buffer = 0;
	IDirectSound3DBuffer *buffer3d = 0;
	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = location | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY;
	if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		desc.dwFlags |= DSBCAPS_CTRL3D;
		if (!hw_3d)
			desc.guid3DAlgorithm = DS3DALG_NO_VIRTUALIZATION;
	}
	if (sound->flags & SEF_SOFTWARE) {
		desc.dwFlags &= ~DSBCAPS_LOCDEFER;
		desc.dwFlags |= DSBCAPS_LOCSOFTWARE;
	}
	desc.dwBufferBytes = ((sample_header_t *)samples)->size;
	desc.lpwfxFormat = &((sample_header_t *)samples)->format;
	HRESULT hr = ds->CreateSoundBuffer(&desc, &buffer, 0);
	if (FAILED(hr)) {
		error("<ds8> error creating sound buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		return false;
	}
	sound->buffer = buffer;
	if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		hr = buffer->QueryInterface(IID_IDirectSound3DBuffer, (void **)&buffer3d);
		if (FAILED(hr)) {
			error("<ds8> error getting 3D sound buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
			return false;
		}
		sound->buffer3d = buffer3d;
	}
	return fill_buffer(samples, sound);
}

bool ds8_device_t::fill_buffer(void *samples, snd_element_t *sound)
{
	DWORD size = ((sample_header_t *)samples)->size;
	void *data;
	IDirectSoundBuffer *buffer = sound->buffer;
	HRESULT hr = buffer->Lock(0, 0, &data, &size, 0, 0, DSBLOCK_ENTIREBUFFER);
	if (hr == DSERR_BUFFERLOST) {
		hr = buffer->Restore();
		if (FAILED(hr))
			error("<ds8> cannot restore lost buffer.(%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		hr = buffer->Lock(0, 0, &data, &size, 0, 0, DSBLOCK_ENTIREBUFFER);
	}
	if (FAILED(hr)) {
		error("<ds8> error filling sound buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		return false;
	}
	mm_memcpy(data, (char *)samples + sizeof(sample_header_t), size);
	hr = buffer->Unlock(data, size, 0, 0);
	if (FAILED(hr)) {
		error("<ds8> error unlocking sound buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		return false;
	}
	buffer->SetCurrentPosition(0);
	return true;
}

// Unlike stream_close this one closes the file with the stream.
static int stream_close_file(void *file)
{
	return vfs_close(file);
}

// Returns -1 if all are used.
static inline int find_free_stream()
{
	for (int i = 0; i < MAX_STREAMS; i++) {
		if (!streams[i])
			return i;
	}
	return -1;
}

bool ds8_device_t::open_stream(snd_element_t *sound)
{
	IDirectSoundBuffer *buffer = 0;
	IDirectSound3DBuffer *buffer3d = 0;
	IDirectSoundNotify *notify = 0;
	DWORD block_size = 0;
	int slot = find_free_stream();
	if (slot < 0) {
		error("<ds8> all stream slots were used!!!!! Are you sure you really need more than 16 streams ? ('%s')", sound->item->name);
		return false;
	}
	char ext[64];
	v_fnsplit(sound->item->name, 0, 0, ext);
	if (strcmp(ext, "wav") && strcmp(ext, "ogg")) {
		error("<ds8> unsupported file: '%s'", sound->item->name);
		return false;
	}
	void *file = vfs_open(sound->item->name, 0, 0x1b6);
	if (!file) {
		error("<ds8> cannot open stream: '%s'", sound->item->name);
		return false;
	}
	WAVEFORMATEX format;
	if (!strcmp(ext, "wav")) {
		char start[1024];
		sound->flags |= SEF_RAW;
		vfs_read(file, start, sizeof(start));
		sound->stream = file;
		WAVEFORMATEX *wav_format;
		void *samples;
		int size;
		if (parse_wav(start, &wav_format, &samples, &size)) {
			format = *wav_format;
			block_size = format.nBlockAlign * format.nSamplesPerSec * 3 / 16;
			block_size -= block_size % format.nBlockAlign;
			sound->data_start = (char *)samples - start;
			sound->block_size = block_size;
			struct _stat st;
			vfs_fstat(file, &st);
			sound->item->user_p = (void *)((st.st_size - sound->data_start) / format.nBlockAlign);
		} else {
			error("<ds8> wav file unsupported or corrupted: '%s'", sound->item->name);
			return false;
		}
	}
	if (!strcmp(ext, "ogg")) {
		sound->flags &= ~SEF_RAW;
		ov_callbacks callbacks = { stream_read, stream_seek, stream_close_file, stream_tell };
		OggVorbis_File *vf = &ogg_files[slot];
		if (ov_open_callbacks(file, vf, 0, 0, callbacks) < 0) {
			error("<ds8> error loading ogg stream: '%s'", sound->item->name);
			return false;
		}
		sound->stream = vf;
		vorbis_info *info = ov_info(vf, -1);
		format.cbSize = 0;
		format.wFormatTag = WAVE_FORMAT_PCM;
		format.nChannels = info->channels;
		format.nSamplesPerSec = info->rate;
		format.wBitsPerSample = 16;
		format.nBlockAlign = format.nChannels * 2;
		format.nAvgBytesPerSec = format.nBlockAlign * format.nSamplesPerSec;
		sound->data_start = 0;
		block_size = format.nAvgBytesPerSec * 3 / 16;
		block_size -= block_size % format.nBlockAlign;
		sound->block_size = block_size;
	}

	DSBUFFERDESC desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = location | DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY;
	if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		desc.dwFlags |= DSBCAPS_CTRL3D;
		if (!hw_3d)
			desc.guid3DAlgorithm = DS3DALG_NO_VIRTUALIZATION;
	}
	desc.dwBufferBytes = block_size * 16;
	desc.lpwfxFormat = &format;
	HRESULT hr = ds->CreateSoundBuffer(&desc, &buffer, 0);
	if (FAILED(hr)) {
		error("<ds8> error creating streaming sound buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		return false;
	}
	if ((sound->flags & SEF_TYPE_MASK) == SEF_TYPE_3D) {
		hr = buffer->QueryInterface(IID_IDirectSound3DBuffer, (void **)&buffer3d);
		if (FAILED(hr)) {
			error("<ds8> error getting 3D sound buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
			buffer->Release();
			return false;
		}
		sound->buffer3d = buffer3d;
	}
	hr = buffer->QueryInterface(IID_IDirectSoundNotify, (void **)&notify);
	if (FAILED(hr)) {
		error("<ds8> error getting stream notify (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		return false;
	}
	DSBPOSITIONNOTIFY positions[16];
	for (unsigned int i = 0; i < 16; i++) {
		positions[i].dwOffset = (i + 1) * block_size - 1;
		positions[i].hEventNotify = stream_events[slot];
	}
	hr = notify->SetNotificationPositions(16, positions);
	if (FAILED(hr)) {
		error("<ds8> error setting stream notify positions (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		return false;
	}
	sound->buffer = buffer;
	sound->notify = notify;
	streams[slot] = sound;
	fill_stream(sound, true);
	return true;
}

// Called by the notification thread when the buffer has passed the end of a block.

void ds8_device_t::fill_stream(snd_element_t *sound, bool rewind)
{
	IDirectSoundBuffer *buffer = sound->buffer;
	DWORD size = sound->block_size * 2;
	DWORD locked;
	int bitstream = -1;
	void *data;
	HRESULT hr = buffer->Lock(0, size, &data, &locked, 0, 0, 0);
	if (hr == DSERR_BUFFERLOST) {
		hr = buffer->Restore();
		if (FAILED(hr))
			error("<ds8> cannot restore lost buffer.(%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		hr = buffer->Lock(0, size, &data, &locked, 0, 0, 0);
	}
	if (FAILED(hr)) {
		error("<ds8> error filling stream buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		buffer->Release();
		return;
	}
	DWORD done;
	if (sound->flags & SEF_RAW) {
		if (rewind)
			vfs_seek(sound->stream, sound->data_start, SEEK_SET);
		done = vfs_read(sound->stream, data, locked);
		struct _stat st;
		vfs_fstat(sound->stream, &st);
		int remaining = st.st_size - sound->data_start;
		if (!rewind)
			remaining -= vfs_seek(sound->stream, 0, SEEK_CUR);
		sound->remaining = remaining;
	} else {
		if (rewind)
			ov_raw_seek((OggVorbis_File *)sound->stream, 0);
		int left = locked;
		done = 0;
		while (left > 0) {
			int n = ov_read((OggVorbis_File *)sound->stream, (char *)data + done, left, 0, 2, 1, &bitstream);
			if (n <= 0) {
				if (n < 0)
					error("<ds8> error decoding ogg file: '%s'", sound->item->name);
				break;
			}
			left -= n;
			done += n;
		}
		vorbis_info *info = ov_info((OggVorbis_File *)sound->stream, -1);
		int remaining = (int)ov_pcm_total((OggVorbis_File *)sound->stream, -1);
		if (!rewind)
			remaining -= (int)ov_pcm_tell((OggVorbis_File *)sound->stream);
		sound->remaining = info->channels * remaining * 2;
	}
	if (done < size)
		memset((char *)data + done, 0, size - done);
	hr = buffer->Unlock(data, locked, 0, 0);
	if (FAILED(hr)) {
		error("<ds8> error unlocking sound buffer (%s) [%s]", sound->item->name, DXGetErrorString8(hr));
		buffer->Release();
		return;
	}
	sound->write_pos = size;
	sound->play_pos = 0;
	sound->buffer->SetCurrentPosition(0);
}

void ds8_device_t::update_stream(snd_element_t *sound)
{
	int bitstream = -1;
	if (!sound->stream)
		return;
	DWORD pos = sound->write_pos;
	DWORD size = sound->block_size;
	IDirectSoundBuffer *buffer = sound->buffer;
	DWORD total = size * 16;
	DWORD status;
	if (SUCCEEDED(buffer->GetStatus(&status)) && (status & DSBSTATUS_BUFFERLOST)) {
		error("<ds8> buffer lost ! (%s)", sound->item->name);
		buffer->Restore();
		fill_stream(sound, true);
		return;
	}
	DWORD play;
	DWORD write;
	if (FAILED(buffer->GetCurrentPosition(&play, &write)))
		error("<ds8> failed to get the current play position");
	if (play < pos) {
		if (total - pos >= size * 2)
			size = size * 2;
	} else {
		DWORD free = play - pos;
		if (free < size && free)
			return;
		if (free > size * 2)
			size = size * 2;
	}
	if (!(sound->flags & SEF_LOOP)) {
		DWORD played = play - sound->play_pos;
		if (play < sound->play_pos)
			played += total;
		if (played < size * 2) {
			int remaining = sound->remaining - played;
			sound->play_pos = play;
			if (remaining <= 0) {
				remaining = 0;
				buffer->Stop();
			}
			sound->remaining = remaining;
		}
	}
	void *data;
	void *data2;
	DWORD locked;
	DWORD locked2;
	HRESULT hr = buffer->Lock(pos, size, &data, &locked, &data2, &locked2, 0);
	if (FAILED(hr)) {
		error("<ds8> error locking stream [%s]", DXGetErrorString8(hr));
		return;
	}
	if (data2)
		error("<ds8> error second 'lock pointer' != NULL '%s'", sound->item->name);
	DWORD done = 0;
	int left = locked;
	while (done < locked) {
		if (sound->flags & SEF_RAW) {
			done = vfs_read(sound->stream, data, locked);
		} else {
			while (left > 0) {
				int n = ov_read((OggVorbis_File *)sound->stream, (char *)data + done, left, 0, 2, 1, &bitstream);
				if (n <= 0) {
					if (n < 0)
						error("<ds8> error decoding ogg file: '%s'", sound->item->name);
					break;
				}
				left -= n;
				done += n;
			}
		}
		if (done < locked) {
			if (sound->flags & SEF_LOOP) {
				if (sound->flags & SEF_RAW)
					vfs_seek(sound->stream, sound->data_start, SEEK_SET);
				else
					ov_raw_seek((OggVorbis_File *)sound->stream, 0);
			} else {
				memset((char *)data + done, 0, locked - done);
				break;
			}
		}
	}
	buffer->Unlock(data, locked, 0, 0);
	pos += size;
	if (pos >= total)
		pos = 0;
	sound->write_pos = pos;
}

// Waits for the notifications of the streams; the wait starts behind the stream that was served last.
static DWORD WINAPI stream_thread(void *param)
{
	ds8_device_t *device = (ds8_device_t *)param;
	int first = 0;
	MSG msg;
	for (;;) {
		DWORD result = MsgWaitForMultipleObjects(MAX_STREAMS, &stream_events[first], FALSE, INFINITE, QS_ALLEVENTS);
		if (result == WAIT_OBJECT_0 + MAX_STREAMS) {
			while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
				if (msg.message == WM_QUIT)
					return 666;
			}
		} else if (result < WAIT_OBJECT_0 + MAX_STREAMS && device) {
			int index = result;
			if (first > 0)
				index = (int)(result + first) % MAX_STREAMS;
			snd_element_t *sound = streams[index];
			if (sound) {
				EnterCriticalSection(&stream_lock);
				device->update_stream(sound);
				LeaveCriticalSection(&stream_lock);
			}
			first = (int)(result + 1) % MAX_STREAMS;
		}
	}
}
