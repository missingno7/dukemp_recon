// Mixer on an SDL3 audio stream, and Ogg Vorbis through Xiph's vorbisfile, the library of the original (not in this repository, docs/BUILD.md; the
// sounds of the game are from 2000 and 2001 and use floor 0, which small decoders like stb_vorbis do not have).
// See port.h. SDL calls mix() on a thread of its own and holds the lock of the stream; every function here takes the same lock.
#include <SDL3/SDL.h>
#include <stdio.h>
#include <vorbis/vorbisfile.h>
#include "port.h"

struct ogg_t {
	OggVorbis_File vf;
	const char *data;
	ogg_int64_t size, at;
};

static size_t ogg_read(void *to, size_t size, size_t count, void *user)
{
	ogg_t *o = (ogg_t *)user;
	size_t n = (size_t)SDL_min((ogg_int64_t)(size * count), o->size - o->at);
	SDL_memcpy(to, o->data + o->at, n);
	o->at += n;
	return n / size;
}

static int ogg_seek(void *user, ogg_int64_t offset, int whence)
{
	ogg_t *o = (ogg_t *)user;
	offset += whence == SEEK_CUR ? o->at : whence == SEEK_END ? o->size : 0;
	if (offset < 0 || offset > o->size)
		return -1;
	o->at = offset;
	return 0;
}

static long ogg_tell(void *user) { return (long)((ogg_t *)user)->at; }

static ogg_t *ogg_open(const void *file, int size)
{
	ov_callbacks callbacks = { ogg_read, ogg_seek, 0, ogg_tell };
	ogg_t *o = (ogg_t *)SDL_calloc(1, sizeof(ogg_t));
	o->data = (const char *)file;
	o->size = size;
	if (ov_open_callbacks(o, &o->vf, 0, 0, callbacks) < 0) {
		SDL_free(o);
		return 0;
	}
	return o;
}

static void ogg_close(ogg_t *o)
{
	ov_clear(&o->vf);
	SDL_free(o);
}

// Fills samples with up to count frames; fewer only at the end of the file or behind an error.
static int ogg_decode(ogg_t *o, short *samples, int count)
{
	int frame = ov_info(&o->vf, -1)->channels * sizeof(short), done = 0, bitstream;
	while (done < count * frame) {
		long n = ov_read(&o->vf, (char *)samples + done, count * frame - done, 0, 2, 1, &bitstream);
		if (n <= 0)
			break;
		done += n;
	}
	return done / frame;
}

struct port_voice_t {
	port_voice_t *next;
	short *data;              // all samples, or the last piece of a stream
	int count, index;         // frames in data, the next one to read
	int channels, rate;
	int frames, position;     // whole length; frames read since the start
	bool playing, loop, ended;
	float step, part;         // frames of the source for one of the output; way between a and b
	float a[2], b[2];
	float gain[2], now[2];    // now follows gain within one call, without a click
	ogg_t *ogg;               // streams
	void *file;
};

enum { PIECE = 4096 };  // frames

static SDL_AudioStream *output;
static int output_rate;
static port_voice_t *voices;

static void rewind(port_voice_t *v, int position)
{
	v->position = position;
	v->index = v->ogg ? 0 : position;
	if (v->ogg) {
		ov_pcm_seek(&v->ogg->vf, position);
		v->count = 0;
	}
	v->ended = false;
	v->part = 1.0f;
	SDL_zeroa(v->a);
	SDL_zeroa(v->b);
}

static bool next_frame(port_voice_t *v)
{
	if (v->index >= v->count) {
		if (v->ogg) {
			v->count = ogg_decode(v->ogg, v->data, PIECE);
			v->index = 0;
		}
		if (v->index >= v->count) {
			if (!v->loop || !v->position)
				return false;
			float a[2] = { v->a[0], v->a[1] }, part = v->part;
			rewind(v, 0);
			v->a[0] = a[0];
			v->a[1] = a[1];
			v->part = part;
			return next_frame(v);
		}
	}
	const short *s = v->data + v->index++ * v->channels;
	v->position++;
	v->b[0] = s[0] / 32768.0f;
	v->b[1] = s[v->channels > 1] / 32768.0f;
	return true;
}

static void mix_voice(port_voice_t *v, float *out, int frames)
{
	float change[2] = { (v->gain[0] - v->now[0]) / frames, (v->gain[1] - v->now[1]) / frames };
	for (int i = 0; i < frames; i++) {
		while (v->part >= 1.0f) {
			if (v->ended) {
				v->playing = false;
				return;
			}
			v->a[0] = v->b[0];
			v->a[1] = v->b[1];
			if (!next_frame(v)) {
				v->b[0] = v->b[1] = 0.0f;
				v->ended = true;
			}
			v->part -= 1.0f;
		}
		for (int c = 0; c < 2; c++) {
			v->now[c] += change[c];
			*out++ += (v->a[c] + (v->b[c] - v->a[c]) * v->part) * v->now[c];
		}
		v->part += v->step;
	}
}

static SDL_AtomicInt silent;
void port_sound_silence(bool on) { SDL_SetAtomicInt(&silent, on); }

static void SDLCALL mix(void *, SDL_AudioStream *stream, int more, int)
{
	float buffer[1024];
	while (more > 0) {
		int frames = SDL_min(more, (int)sizeof(buffer)) / (2 * (int)sizeof(float));
		if (!frames)
			break;
		SDL_zeroa(buffer);
		for (port_voice_t *v = voices; v; v = v->next)
			if (v->playing)
				mix_voice(v, buffer, frames);
		for (int i = 0; i < frames * 2; i++)
			buffer[i] = SDL_clamp(buffer[i], -1.0f, 1.0f);
		if (SDL_GetAtomicInt(&silent))
			SDL_zeroa(buffer);
		SDL_PutAudioStreamData(stream, buffer, frames * 2 * sizeof(float));
		more -= frames * 2 * sizeof(float);
	}
}

const char *port_sound_open(int rate)
{
	if (!output) {
		SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, rate };
		output_rate = rate;
		if (!SDL_InitSubSystem(SDL_INIT_AUDIO) || !(output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, 0)))
			return SDL_GetError();
		SDL_ResumeAudioStreamDevice(output);
	}
	return 0;
}

void port_sound_close()
{
	if (!output)
		return;
	SDL_DestroyAudioStream(output);
	output = 0;
	while (voices)
		port_voice_delete(voices);
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

const char *port_sound_driver() { return output ? SDL_GetCurrentAudioDriver() : "none"; }

static port_voice_t *add(port_voice_t *v)
{
	v->step = (float)v->rate / output_rate;
	rewind(v, 0);
	SDL_LockAudioStream(output);
	v->next = voices;
	voices = v;
	SDL_UnlockAudioStream(output);
	return v;
}

port_voice_t *port_voice_new(const short *samples, int frames, int channels, int rate)
{
	port_voice_t *v = (port_voice_t *)SDL_calloc(1, sizeof(port_voice_t));
	size_t size = frames * channels * sizeof(short);
	v->data = (short *)SDL_malloc(size + 1);
	SDL_memcpy(v->data, samples, size);
	v->count = v->frames = frames;
	v->channels = channels;
	v->rate = rate;
	return add(v);
}

port_voice_t *port_voice_stream(const void *file, int size)
{
	port_voice_t *v = (port_voice_t *)SDL_calloc(1, sizeof(port_voice_t));
	v->file = SDL_malloc(size + 1);
	SDL_memcpy(v->file, file, size);
	v->ogg = ogg_open(v->file, size);
	if (!v->ogg) {
		SDL_free(v->file);
		SDL_free(v);
		return 0;
	}
	v->channels = ov_info(&v->ogg->vf, -1)->channels;
	v->rate = ov_info(&v->ogg->vf, -1)->rate;
	v->frames = (int)ov_pcm_total(&v->ogg->vf, -1);
	v->data = (short *)SDL_malloc(PIECE * v->channels * sizeof(short));
	return add(v);
}

void port_voice_delete(port_voice_t *v)
{
	if (output)
		SDL_LockAudioStream(output);
	for (port_voice_t **p = &voices; *p; p = &(*p)->next)
		if (*p == v) {
			*p = v->next;
			break;
		}
	if (output)
		SDL_UnlockAudioStream(output);
	if (v->ogg)
		ogg_close(v->ogg);
	SDL_free(v->file);
	SDL_free(v->data);
	SDL_free(v);
}

void port_voice_play(port_voice_t *v, bool on, bool loop)
{
	SDL_LockAudioStream(output);
	if (on && !v->playing) {
		v->now[0] = v->gain[0];
		v->now[1] = v->gain[1];
		if (v->ended)
			rewind(v, 0);
	}
	v->playing = on;
	v->loop = loop;
	SDL_UnlockAudioStream(output);
}

bool port_voice_playing(port_voice_t *v)
{
	SDL_LockAudioStream(output);
	bool playing = v->playing;
	SDL_UnlockAudioStream(output);
	return playing;
}

void port_voice_gain(port_voice_t *v, float left, float right)
{
	SDL_LockAudioStream(output);
	v->gain[0] = left;
	v->gain[1] = right;
	SDL_UnlockAudioStream(output);
}

void port_voice_rate(port_voice_t *v, float rate)
{
	SDL_LockAudioStream(output);
	v->step = rate / output_rate;
	SDL_UnlockAudioStream(output);
}

void port_voice_seek(port_voice_t *v, int position)
{
	SDL_LockAudioStream(output);
	rewind(v, SDL_clamp(position, 0, v->frames));
	SDL_UnlockAudioStream(output);
}

void port_voice_info(port_voice_t *v, int *rate, int *frames, int *position)
{
	SDL_LockAudioStream(output);
	*rate = v->rate;
	*frames = v->frames;
	*position = v->position;
	SDL_UnlockAudioStream(output);
}

bool port_ogg_open(port_ogg_t *o, const void *file, int size)
{
	ogg_t *ogg = ogg_open(file, size);
	if (!ogg)
		return false;
	o->ogg = ogg;
	o->channels = ov_info(&ogg->vf, -1)->channels;
	o->rate = ov_info(&ogg->vf, -1)->rate;
	o->frames = (int)ov_pcm_total(&ogg->vf, -1);
	return true;
}

int port_ogg_read(port_ogg_t *o, short *samples)
{
	int n = ogg_decode((ogg_t *)o->ogg, samples, o->frames);
	ogg_close((ogg_t *)o->ogg);
	o->ogg = 0;
	return n;
}
