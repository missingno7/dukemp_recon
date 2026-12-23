/* NOT IN THE BUILD: src/granny/bink/bink_decode.c with the functions that need inline assembly (waiting for config/assembly.json) and the near misses:
   bink_open 0x3c7f0 (403 bytes differ), bink_decode_frame 0x3def0 (8: one load order; the volatile fields of struct bink_io, which it needs, are now
   proven by src/granny/bink/bink_file.c), bink_set_sound_on 0x3e620 (9: order of one add and two stores). All three bodies are complete. */
/* granny.dll 0x3c6f0-0x3e7f0: the player of the Bink decoder linked into granny.dll (error texts "Not a Bink file." 0x603ac): open, decode and copy a frame, sound, close.
   All names are ours. */
#include <windows.h>
#include <string.h>
#include "granny/bink/bink_internal.h"

struct thread_block {                                            /* 0x14 bytes */
	void (__stdcall *function)(struct bink *bink, unsigned int parameter);
	struct bink *bink;
	unsigned int parameter;
	HANDLE thread;
	DWORD id;
};

void __stdcall blit_47830(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_48000(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_48610(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned char *mask, unsigned int flags);
void __stdcall blit_48670(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned char *mask, unsigned int flags);
void __stdcall blit_48bf0(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_48c40(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_46c30(unsigned int type);                                                          /* 0x46c30 */
void __stdcall sound_decompress(void *decompressor, unsigned char **out, unsigned int *out_size, unsigned char *from, unsigned char **from_next);  /* 0x42fe0 */
void __stdcall sound_decompress_close(void *decompressor);                                             /* 0x435a0 */
void __stdcall decode_picture(unsigned char *to_planes, unsigned char *old_planes, unsigned char *to_mask, unsigned char *old_mask, unsigned char *block_flags,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned char *from, unsigned int key_frame,
	unsigned int *state, unsigned int open_flags, unsigned int header_flags);                              /* 0x436b0 */

struct bink_header {                                             /* 0x2c bytes at the start of a file */
	unsigned int magic, size, frames, largest_frame, indexed_frames, width, height, rate, rate_divisor, header_flags, number_tracks;
};

typedef int (__stdcall *bink_open_function)(struct bink_io *io, void const *source, unsigned int flags);
typedef int (__stdcall *sound_open_function)(struct bink_sound *sound, unsigned int frequency, unsigned int bits, unsigned int channels, unsigned int flags,
	struct bink *bink);

int __stdcall file_open(struct bink_io *io, void const *source, unsigned int flags);                    /* 0x464b0 */
void __stdcall work_buffer_sizes(unsigned int *sizes, unsigned int full_width);                              /* 0x435b0 */
void *__stdcall sound_decompress_open(unsigned int frequency, unsigned int channels, int flags);       /* 0x42ec0 */

sound_open_function sound_open;
unsigned int sound_open_count;
bink_open_function user_open;
unsigned int frame_rate_divisor_override;
static int frame_rate_override = -1;
static int io_size_override = -1;
static int simulate_override = -1;
static int sound_track = -1;
static unsigned int push_size[128];
static unsigned int **push_pointer[128];
static char error_text[256];
static unsigned int push_total;
static unsigned int push_count;

static __inline unsigned int multiply_divide(unsigned int value, unsigned int multiplier, unsigned int divisor)
{
	__asm {
		mov eax, value
		mov ecx, multiplier
		mul ecx
		mov ecx, divisor
		div ecx
	}
}

static __inline void lock_increment(long *counter)
{
	__asm {
		mov eax, counter
		lock inc byte ptr [eax]
	}
}

static __inline void lock_decrement(long *counter)
{
	__asm {
		mov eax, counter
		lock dec byte ptr [eax]
	}
}

static __inline void wait_for_lock(long *counter)
{
	if (*counter != 1) {
		do {
			Sleep(1);
		} while (*counter != 1);
	}
}

void __stdcall push_allocation(void *pointer, unsigned int size)
{
	unsigned int now, wanted;

	size = (size + 15) & ~15;
	now = push_total >> 5;
	wanted = (size >> 5) & 31;
	size += ((now - wanted + 1) & 31) * 32;                      /* no two buffers at the same place of the 1 KB of a cache way */
	push_total += size;
	push_size[push_count] = size;
	push_pointer[push_count] = (unsigned int **)pointer;
	push_count++;
}

void *__stdcall allocate_pushed(unsigned int size)
{
	unsigned char *memory, *next;
	unsigned int i;

	size = (size + 15) & ~15;
	memory = (unsigned char *)rad_allocate(push_total + size);
	push_total = 0;
	if (memory) {
		next = memory + size;
		for (i = 0; i < push_count; i++) {
			*push_pointer[i] = (unsigned int *)next;
			next += push_size[i];
		}
	}
	push_count = 0;
	return memory;
}

void __stdcall set_error(char const *text) { strcpy(error_text, text); }

void __stdcall bink_set_sound_track(int track) { sound_track = track; }

void *allocate_for(struct bink *bink, unsigned int size)
{
	bink->memory_used += push_total + size;
	return allocate_pushed(size);
}

unsigned char *convert_16_to_8(unsigned char *to, short const *from, unsigned int size)
{
	short const *in = from;
	unsigned char *out = to;

	for (size >>= 1; size; size--)
		*out++ = (unsigned char)((*in++ >> 8) + 128);
	return out;
}

void __stdcall feed_sound(struct bink *bink);
void seek_frame(struct bink *bink, unsigned int frame);
void __stdcall reading_thread(struct bink *bink, unsigned int parameter);
unsigned int largest_run_bytes(unsigned int frames, unsigned int *offsets, unsigned int count, unsigned int *start, int *all_keys);
struct thread_block *__stdcall start_thread(void (__stdcall *function)(struct bink *, unsigned int), struct bink *bink, unsigned int parameter);
unsigned int insert_silence(struct bink *bink);
void start_timing(struct bink *bink);

#define track_bits(type) ((((type) >> 30) & 1) * 8 + 8)                /* a track word: rate in the low half, bit 29 stereo, bit 30 16 bits, bit 31 present */
#define track_channels(type) ((((type) >> 29) & 1) + 1)

struct bink *__stdcall bink_open(void const *source, unsigned int flags)
{
	int keys;
	int simulate;
	unsigned int from_memory;
	struct bink_header header;
	struct bink movie;
	struct bink *bink;
	bink_open_function opener = file_open;
	unsigned int length;
	int i;

	memset(&movie, 0, sizeof(movie));
	movie.open_time = milliseconds();
	error_text[0] = 0;
	from_memory = flags & 0x4000000;
	if (from_memory) {
		header = *(struct bink_header const *)source;
	} else {
		if ((flags & 0x2000000) && user_open) {
			opener = user_open;
		}
		user_open = 0;
		if (!opener(&movie.io, source, flags)) {
			if (!error_text[0]) {
				set_error("Error opening file.");
			}
			return 0;
		}
		movie.io.read_header(&movie.io, 0, &header, sizeof(header));
	}
	if (header.magic != 'fKIB' && header.magic != 'gKIB' && header.magic != 'hKIB' && header.magic != 'iKIB') {
		set_error("Not a Bink file.");
		goto failed;
	}
	if (!header.frames) {
		set_error("The file doesn't contain any compressed frames yet.");
		goto failed;
	}
	movie.width = header.width;
	movie.height = header.height;
	movie.picture_width = header.width;
	movie.picture_height = header.height;
	movie.half_width = ((header.width + 1) / 2 + 7) & ~7;
	movie.full_width = movie.half_width * 2;
	movie.half_height = ((header.height + 1) / 2 + 7) & ~7;
	movie.full_height = movie.half_height * 2;
	movie.width_blocks = movie.full_width >> 4;
	movie.header_flags = header.header_flags;
	movie.open_flags = ((header.header_flags & 0x20000) | flags) & 0x8fffffff;
	if (!(header.header_flags & 0x100000)) {
		movie.open_flags &= 0xffefffff;
	}
	if ((flags & 0x70000000) != 0x70000000) {
		if (flags & 0x70000000) {
			movie.open_flags |= flags & 0x70000000;
		} else {
			movie.open_flags |= header.header_flags & 0x70000000;
		}
		switch (movie.open_flags & 0x70000000) {
			case 0x30000000:
				movie.width = header.width * 2;
				break;
			case 0x40000000:
			case 0x50000000:
				movie.width = header.width * 2;
			case 0x10000000:
			case 0x20000000:
				movie.height = header.height * 2;
				break;
		}
	}
	switch (header.magic) {
		case 'hKIB':
			movie.open_flags |= 0x8000;
			break;
		case 'fKIB':
		case 'gKIB':
			movie.open_flags |= 0x18000;
			break;
	}
	movie.frames = header.frames;
	movie.indexed_frames = header.indexed_frames;
	if ((flags & 0x1000) && frame_rate_override != -1) {
		movie.frame_rate = frame_rate_override;
		movie.frame_rate_divisor = frame_rate_divisor_override;
		frame_rate_override = -1;
	} else {
		movie.frame_rate = header.rate;
		movie.frame_rate_divisor = header.rate_divisor;
	}
	movie.file_size = header.size;
	movie.number_tracks = header.number_tracks;
	movie.largest_frame = header.largest_frame;
	movie.header_rate = header.rate;
	movie.header_rate_divisor = header.rate_divisor;
	movie.block_flags_size = (movie.width_blocks * movie.full_height) >> 4;
	movie.history_count = (header.rate_divisor / 2 + header.rate) / header.rate_divisor;
	if (!movie.history_count) {
		movie.history_count = 1;
	}
	movie.history_move_bytes = movie.history_count * 4 - 4;
	push_allocation(&movie.block_flags, movie.block_flags_size + 16);
	push_allocation(&movie.history_start, movie.history_count * 4);
	push_allocation(&movie.history_sound, movie.history_count * 4);
	push_allocation(&movie.history_expand, movie.history_count * 4);
	push_allocation(&movie.history_outside, movie.history_count * 4);
	push_allocation(&movie.history_read_frame, movie.history_count * 4);
	push_allocation(&movie.history_read_free, movie.history_count * 4);
	push_allocation(&movie.history_read_busy, movie.history_count * 4);
	work_buffer_sizes(movie.work_buffers, movie.full_width);
	push_allocation(&movie.work_buffers[0], movie.work_buffers[0]);
	push_allocation(&movie.work_buffers[1], movie.work_buffers[1]);
	push_allocation(&movie.work_buffers[2], movie.work_buffers[2]);
	push_allocation(&movie.work_buffers[3], movie.work_buffers[3]);
	push_allocation(&movie.work_buffers[4], movie.work_buffers[4]);
	push_allocation(&movie.work_buffers[5], movie.work_buffers[5]);
	push_allocation(&movie.work_buffers[6], movie.work_buffers[6]);
	push_allocation(&movie.work_buffers[7], movie.work_buffers[7]);
	push_allocation(&movie.work_buffers[8], movie.work_buffers[8]);
	if (!from_memory) {
		push_allocation(&movie.frame_offsets, movie.indexed_frames * 4 + 4);
		push_allocation(&movie.track_sizes, movie.number_tracks * 4);
		push_allocation(&movie.track_types, movie.number_tracks * 4);
		push_allocation(&movie.track_ids, movie.number_tracks * 4);
	}
	bink = (struct bink *)allocate_for(&movie, sizeof(movie));
	if (!bink) {
		set_error("Out of memory.");
		goto failed;
	}
	*bink = movie;
	bink->io.owner = bink;
	bink->history_sound[0] = 0;
	bink->history_expand[0] = 0;
	bink->history_outside[0] = 0;
	bink->history_read_frame[0] = 0;
	bink->history_read_free[0] = 0;
	bink->history_read_busy[0] = 0;
	if (from_memory) {
		bink->track_sizes = (unsigned int *)((unsigned char *)source + sizeof(struct bink_header));
		bink->track_types = (unsigned int *)((unsigned char *)source + sizeof(struct bink_header) + bink->number_tracks * 4);
		bink->track_ids = (int *)((unsigned char *)source + sizeof(struct bink_header) + bink->number_tracks * 8);
		bink->frame_offsets = (unsigned int *)((unsigned char *)source + sizeof(struct bink_header) + bink->number_tracks * 12);
	} else {
		bink->io.read_header(&bink->io, -1, bink->track_sizes, bink->number_tracks * 4);
		bink->io.read_header(&bink->io, -1, bink->track_types, bink->number_tracks * 4);
		bink->io.read_header(&bink->io, -1, bink->track_ids, bink->number_tracks * 4);
		bink->io.read_header(&bink->io, -1, bink->frame_offsets, bink->indexed_frames * 4 + 4);
	}
	bink->largest_run = largest_run_bytes(bink->frames, bink->frame_offsets, bink->history_count, &bink->largest_run_start, &keys);
	if (bink->open_flags & 0x100000) {
		push_allocation(&bink->extra_planes[0], bink->full_width * bink->full_height);
		if (!keys) {
			push_allocation(&bink->extra_planes[1], bink->full_width * bink->full_height);
		}
	}
	if (!keys) {
		push_allocation(&bink->planes[1], bink->full_width * bink->full_height + bink->half_width * bink->half_height * 2);
	}
	bink->planes[0] = (unsigned char *)allocate_for(bink, bink->full_width * bink->full_height + bink->half_width * bink->half_height * 2);
	if (!bink->planes[0]) {
		goto no_memory;
	}
	if (keys) {
		bink->planes[1] = bink->planes[0];
		bink->extra_planes[1] = bink->extra_planes[0];
	}
	if ((flags & 0x1000000) && io_size_override != -1) {
		bink->io_buffer_size = io_size_override;
		io_size_override = -1;
	} else {
		bink->io_buffer_size = bink->largest_run;
	}
	if ((flags & 0x400000) && simulate_override != -1) {
		simulate = simulate_override;
		simulate_override = -1;
	} else {
		simulate = 0;
	}
	if (from_memory) {
		bink->preloaded = (unsigned char *)source + (bink->frame_offsets[0] & ~1);
	} else {
		bink->io_buffer_size = bink->io.round_buffer_size(&bink->io, bink->io_buffer_size);
		if (bink->io_buffer_size >= bink->file_size * 9 / 10) {
			flags |= 0x2000;
			bink->open_flags |= 0x2000;
		}
		if (flags & 0x2000) {
			length = bink->file_size - (bink->frame_offsets[0] & ~1) + 8;
			bink->preloaded = (unsigned char *)allocate_for(bink, length);
			if (!bink->preloaded) {
				rad_release(movie.planes[0]);
				goto no_memory;
			}
			bink->io.set_buffer(&bink->io, 0, 0, bink->file_size + 8, simulate);
			bink->io.read_frame(&bink->io, 0, bink->frame_offsets[0] & ~1, bink->preloaded, length);
			bink->io.close(&bink->io);
			bink->io.read_frame_time = 0;
		} else {
			push_allocation(&bink->compressed_frame, bink->largest_frame);
			bink->io_buffer = (unsigned char *)allocate_for(bink, bink->io_buffer_size);
			if (!bink->io_buffer) {
				bink->io_buffer_size = 0;
			}
			bink->io.set_buffer(&bink->io, bink->io_buffer, bink->io_buffer_size, bink->file_size + 8, simulate);
		}
	}
	bink->block_flags[bink->block_flags_size] = 0;
	bink->frame_number = -1;
	if (bink->frame_rate) {
		bink->two_frames_ms = multiply_divide(2000, bink->frame_rate_divisor, bink->frame_rate);
	} else {
		bink->two_frames_ms = 2000;
	}
	bink->video_enabled = 1;
	seek_frame(bink, 1);
	bink->open_time = milliseconds() - bink->open_time;
	if (!bink->preloaded && !(flags & 0x200000)) {
		while (bink->io.read_ahead(&bink->io)) {
		}
	}
	if (!bink->number_tracks) {
		bink->sound_track = -1;
	} else if (bink->open_flags & 0x4000) {
		if (sound_track == -1) {
			bink->sound_track = sound_track;
		} else {
			for (i = 0; i < bink->number_tracks; i++) {
				if (bink->track_ids[i] == sound_track) {
					break;
				}
			}
			if (i >= bink->number_tracks) {
				i = -1;
			}
			bink->sound_track = i;
		}
	} else {
		bink->sound_track = 0;
	}
	sound_track = -1;
	if (bink->sound_track != -1) {
		unsigned int type = bink->track_types[bink->sound_track];
		if ((type & 0x80000000) && sound_open) {
			unsigned int frequency = type & 0xffff;
			if (movie.frame_rate && movie.frame_rate_divisor) {
				frequency = multiply_divide(frequency, movie.header_rate_divisor * movie.frame_rate, movie.header_rate * movie.frame_rate_divisor);
			}
			if (sound_open(&bink->sound, frequency, track_bits(bink->track_types[bink->sound_track]),
					track_channels(bink->track_types[bink->sound_track]), bink->open_flags, bink)) {
				sound_open_count++;
				bink->sound_8_bit = (bink->track_types[bink->sound_track] & 0x40000000) ? 0 : 1;
				bink->sound_playing = 1;
				bink->sound_buffer_size = (bink->track_sizes[bink->sound_track] + 255) & ~255;
				bink->sound_buffer = (unsigned char *)rad_allocate(bink->sound_buffer_size);
				bink->sound_end = bink->sound_buffer + bink->sound_buffer_size;
				bink->sound_write = bink->sound_buffer;
				bink->sound_read = bink->sound_buffer;
				bink->sound_fill_size = multiply_divide((track_channels(bink->track_types[bink->sound_track])) * frequency * 2,
					750 - bink->sound.device_ms, 1000) & ~3;
				if (bink->sound_fill_size > bink->sound_buffer_size) {
					bink->sound_fill_size = bink->sound_buffer_size;
				}
				bink->sound_decompressor = sound_decompress_open(bink->track_types[bink->sound_track] & 0xffff,
					track_channels(bink->track_types[bink->sound_track]), 1);
				bink->sound_buffered = 0;
				bink->sound_tail_frame = bink->frames - bink->header_rate * 3 / (bink->header_rate_divisor * 4);
			}
		}
		if (!bink->sound_playing) {
			bink->sound_track = -1;
		}
	}
	if (!bink->sound.time_scale) {
		bink->sound.time_scale = 0x10000;
	}
	if (!((bink->open_flags & 0x8000000) || bink->preloaded) || bink->sound_track != -1) {
		bink->thread_state = 1;
		bink->reading_thread = start_thread(reading_thread, bink, 0);
		if (!bink->reading_thread) {
			bink->thread_state = 0;
			bink_close(bink);
			return 0;
		}
	}
	return bink;

no_memory:
	rad_release(bink);
	set_error("Out of memory.");
failed:
	if (!(flags & 0x4000000)) {
		movie.io.close(&movie.io);
	}
	return 0;
}

void seek_frame(struct bink *bink, unsigned int frame)
{
	if (frame) {
		frame--;
	}
	if (bink->sound_track != -1) {
		feed_sound(bink);
	}
	bink->field_10 = bink->frame_number;
	if (!frame) {
		if (bink->sound_playing) {
			bink_set_sound_on(bink, 0);
			bink_set_sound_on(bink, 1);
		}
		bink->sync_time = 0;
	}
	if (bink->preloaded) {
		bink->compressed_frame = bink->preloaded + (bink->frame_offsets[frame] & ~1) - (bink->frame_offsets[0] & ~1);
	} else {
		bink->io.read_frame(&bink->io, frame, bink->frame_offsets[frame] & ~1, bink->compressed_frame,
			(bink->frame_offsets[frame + 1] & ~1) - (bink->frame_offsets[frame] & ~1));
	}
	if (bink->sound_track != -1) {
		feed_sound(bink);
	}
	bink->frame_number = frame + 1;
}

void __stdcall feed_sound(struct bink *bink)
{
	unsigned int tail;
	unsigned char *from;
	unsigned int now;

	if (bink->sound.ready) {
		lock_increment(&bink->sound_lock);
		if (bink->sound_lock == 1 && bink->sound.ready(&bink->sound)) {
			do {
				unsigned int length;
				unsigned char *to;
				if (bink->sound_buffered <= bink->sound.minimum_size && ((int)bink->frame_number <= bink->sound_tail_frame || !bink->sound_buffered)) {
					break;
				}
				if (bink->sound.restart_requested) {
					bink->sound.restart_requested = 0;
					if (bink->frame_number > 1 && (int)bink->frame_number <= bink->sound_tail_frame) {
						now = milliseconds();
						if (now > bink->next_gap_time) {
							bink->sound_gaps++;
							insert_silence(bink);
							bink->sync_time = 0;
							bink->next_gap_time = now + 750;
						}
					}
				}
				if (bink->sound.get_buffer(&bink->sound, &to, &length)) {
					if (bink->sound_8_bit) {
						length *= 2;
					}
					if (length > bink->sound_buffered) {
						length = bink->sound_buffered;
					}
					from = bink->sound_read;
					bink->sound_buffered -= length;
					tail = bink->sound_end - from;
					if (tail < length) {
						if (tail) {
							if (bink->sound_8_bit) {
								to = convert_16_to_8(to, (short const *)from, tail);
							} else {
								memcpy(to, from, tail);
								to += tail;
							}
						}
						if (bink->sound_8_bit) {
							convert_16_to_8(to, (short const *)bink->sound_buffer, length - tail);
						} else {
							memcpy(to, bink->sound_buffer, length - tail);
						}
						bink->sound_read = bink->sound_buffer + length - tail;
					} else {
						if (bink->sound_8_bit) {
							convert_16_to_8(to, (short const *)from, length);
						} else {
							memcpy(to, from, length);
						}
						bink->sound_read += length;
					}
					if (bink->sound_8_bit) {
						length >>= 1;
					}
					bink->sound.buffer_filled(&bink->sound, length);
				}
			} while (bink->sound.ready(&bink->sound));
		}
		lock_decrement(&bink->sound_lock);
	}
}

unsigned int insert_silence(struct bink *bink)
{
	unsigned int size, time, below;

	if (bink->sound_buffered < bink->sound_fill_size) {
		size = bink->sound_fill_size - bink->sound_buffered;
		time = size * 1000 / (bink->sound.field_3c * bink->sound.field_38 * bink->sound.field_34 / 8);
		bink->sound_read -= size;
		if (bink->sound_read < bink->sound_buffer) {
			below = bink->sound_buffer - bink->sound_read;
			bink->sound_read += bink->sound_buffer_size;
			memset(bink->sound_buffer, 0, size - below);
			memset(bink->sound_read, 0, below);
		} else {
			memset(bink->sound_read, 0, size);
		}
		bink->sound_buffered += size;
		return time;
	}
	return 0;
}

unsigned int largest_run_bytes(unsigned int frames, unsigned int *offsets, unsigned int count, unsigned int *start, int *all_keys)
{
	unsigned int most = 0, at = 0, bytes;
	int keys = 1;
	int i;

	for (i = 0; i < (int)(frames - count); i++) {
		bytes = offsets[i + count] - offsets[i];
		if (bytes > most) {
			most = bytes;
			at = i;
		}
	}
	if (!most) {
		most = multiply_divide(offsets[frames] - offsets[0], count, frames);
	}
	for (i = 0; i < (int)frames; i++) {
		if (!(offsets[i] & 1)) {
			keys = 0;
			break;
		}
	}
	*all_keys = keys;
	*start = at;
	return most;
}

static __inline unsigned int buffer_percent(struct bink *bink)
{
	return (bink->io.buffered_bytes + 1) * 100 / (bink->io.level_limit + 1);
}

void __stdcall reading_thread(struct bink *bink, unsigned int parameter)
{
	unsigned int next = 0, now;

	if (bink->thread_state == 1) {
		do {
			if (!(bink->open_flags & 0x8000000) && !bink->preloaded) {
				bink->io.read_ahead(&bink->io);
				if (buffer_percent(bink) > 50) {
					Sleep(5);
				}
			} else {
				Sleep(10);
			}
			now = milliseconds();
			if (now > next) {
				next = now + 10;
				if (bink->sound_track != -1) {
					feed_sound(bink);
				}
			}
		} while (bink->thread_state == 1);
		bink->thread_state = 2;
	} else {
		bink->thread_state = 2;
	}
}

void start_timing(struct bink *bink)
{
	if (!bink->sync_time) {
		bink->sync_time = milliseconds();
		bink->sync_frame = bink->frames_played - 1;
	}
}

int __stdcall bink_copy_frame(struct bink *bink, void *to, int pitch, unsigned int height, unsigned int x, unsigned int y, unsigned int flags)
{
	int skipped = 0;
	unsigned int type, now, elapsed, wanted;

	if (!bink) {
		return 0;
	}
	if (!to) {
		return 0;
	}
	bink->io.busy = 1;
	flags |= bink->open_flags & 0x70030000;
	type = flags & 0xf;
	blit_46c30(type);
	if (pitch < 0) {
		to = (unsigned char *)to - (height - y - 1) * pitch;
		y = 0;
	}
	if (bink->sound_track != -1) {
		feed_sound(bink);
		if (bink->sound_track != -1 && bink->frame_rate && !bink->paused) {
			start_timing(bink);
			now = milliseconds();
			{
				unsigned int played = bink->frames_played * 1000 - bink->sync_frame * 1000, divisor = bink->frame_rate_divisor;
				wanted = multiply_divide(played, divisor, bink->frame_rate);
			}
			wanted = multiply_divide(wanted, bink->sound.time_scale, 0x10000);
			elapsed = now - bink->sync_time;
			if (elapsed >= wanted && elapsed - wanted > bink->two_frames_ms) {
				if (!(flags & 0x80000) && !(bink->open_flags & 0x80000)) {
					bink->skipped_this_frame = 1;
					bink->skipped_frames++;
					if (!bink->preloaded && buffer_percent(bink) < 10 && !bink->paused) {
						bink->io.busy = 0;
						if (buffer_percent(bink) < 40) {
							do {
								if (bink->sound_track != -1) {
									feed_sound(bink);
								}
							} while (bink->io.read_ahead(&bink->io) && buffer_percent(bink) < 40);
						}
						if (bink->sound.restart_requested) {
							bink->sound.restart_requested = 0;
							if (bink->frame_number > 1 && (int)bink->frame_number <= bink->sound_tail_frame) {
								bink_set_sound_on(bink, 0);
								lock_increment(&bink->sound_lock);
								while (buffer_percent(bink) < 90) {
									if (!bink->io.read_ahead(&bink->io)) {
										break;
									}
								}
								wait_for_lock(&bink->sound_lock);
								bink->sound_gaps++;
								insert_silence(bink);
								bink->sync_time = 0;
								lock_decrement(&bink->sound_lock);
								bink_set_sound_on(bink, 1);
							}
						}
						bink->io.busy = 1;
					}
					bink->io.busy = 0;
					return 1;
				}
				skipped = 1;
			} else {
				bink->skipped_this_frame = 0;
			}
		}
	}
	if (!(bink->open_flags & 0x8000000) && !bink->preloaded && !bink->io.reading && buffer_percent(bink) < 75) {
		Sleep(1);
	}
	bink->copy_flags = flags;
	switch (type) {
		case 5:
			if (bink->extra_planes[0]) {
				blit_48610(to, x, y, pitch, bink->planes[bink->current_planes], 0, 0, bink->picture_width, bink->picture_height,
					bink->full_width, bink->full_height, bink->extra_planes[bink->current_planes], flags);
				break;
			}
		case 3:
			blit_47830(to, x, y, pitch, bink->planes[bink->current_planes], 0, 0, bink->picture_width, bink->picture_height,
				bink->full_width, bink->full_height, flags);
			break;
		case 6:
			if (bink->extra_planes[0]) {
				blit_48670(to, x, y, pitch, bink->planes[bink->current_planes], 0, 0, bink->picture_width, bink->picture_height,
					bink->full_width, bink->full_height, bink->extra_planes[bink->current_planes], flags);
				break;
			}
		case 4:
			blit_48000(to, x, y, pitch, bink->planes[bink->current_planes], 0, 0, bink->picture_width, bink->picture_height,
				bink->full_width, bink->full_height, flags);
			break;
		case 1:
			blit_48bf0(to, x, y, pitch, bink->planes[bink->current_planes], 0, 0, bink->picture_width, bink->picture_height,
				bink->full_width, bink->full_height, flags);
			break;
		case 2:
			blit_48c40(to, x, y, pitch, bink->planes[bink->current_planes], 0, 0, bink->picture_width, bink->picture_height,
				bink->full_width, bink->full_height, flags);
			break;
	}
	if (bink->sound_track != -1) {
		feed_sound(bink);
	}
	bink->io.busy = 0;
	return skipped;
}

int __stdcall bink_decode_frame(struct bink *bink)
{
	unsigned char *from;
	unsigned int length, now, end;
	int i;

	if (!bink || bink->decoded_frame == bink->frame_number) {
		return 0;
	}
	bink->io.busy = 1;
	bink->frame_start_time = milliseconds();
	memmove(bink->history_start + 1, bink->history_start, bink->history_move_bytes);
	memmove(bink->history_expand + 1, bink->history_expand, bink->history_move_bytes);
	memmove(bink->history_sound + 1, bink->history_sound, bink->history_move_bytes);
	memmove(bink->history_outside + 1, bink->history_outside, bink->history_move_bytes);
	memmove(bink->history_read_frame + 1, bink->history_read_frame, bink->history_move_bytes);
	memmove(bink->history_read_free + 1, bink->history_read_free, bink->history_move_bytes);
	memmove(bink->history_read_busy + 1, bink->history_read_busy, bink->history_move_bytes);
	bink->history_start[0] = bink->frame_start_time;
	bink->history_expand[0] = bink->expand_time;
	bink->history_sound[0] = bink->sound_time;
	bink->history_outside[0] = bink->outside_time;
	bink->history_read_frame[0] = bink->io.read_frame_time;
	bink->history_read_free[0] = bink->io.read_free_time;
	bink->history_read_busy[0] = bink->io.read_busy_time;
	if (!bink->first_frame_time) {
		bink->history_start[1] = bink->frame_start_time - multiply_divide(1000, bink->header_rate_divisor, bink->header_rate);
		bink->first_frame_time = bink->frame_start_time;
		bink->io.read_busy_time = 0;
		bink->io.read_free_time = 0;
	} else if (bink->sound_track != -1) {
		feed_sound(bink);
	}
	bink->frame_timer = bink->frame_start_time;
	from = bink->compressed_frame;
	if (bink->io.read_error) {
		bink->read_error = 1;
	}
	if (bink->read_error) {
		return 1;
	}
	for (i = 0; i < bink->number_tracks; i++) {
		length = *(unsigned int *)from;
		from += 4;
		if (i == bink->sound_track && length) {
			unsigned char *data;
			unsigned int decoded;
			data = from;
			decoded = *(unsigned int *)data;
			data += 4;
			lock_increment(&bink->sound_lock);
			wait_for_lock(&bink->sound_lock);
			while (decoded) {
				unsigned char *out;
				unsigned int out_size;
				unsigned int room;
				unsigned int tail;
				room = bink->sound_buffer_size - bink->sound_buffered;
				if (!room) {
					break;
				}
				sound_decompress(bink->sound_decompressor, &out, &out_size, data, &data);
				if (out_size > decoded) {
					out_size = decoded;
				}
				decoded -= out_size;
				if (out_size > room) {
					out_size = room;
				}
				bink->sound_buffered += out_size;
				tail = bink->sound_end - bink->sound_write;
				if (tail < out_size) {
					if (tail) {
						memcpy(bink->sound_write, out, tail);
						out_size -= tail;
						out += tail;
					}
					memcpy(bink->sound_buffer, out, out_size);
					bink->sound_write = out_size + bink->sound_buffer;
				} else {
					memcpy(bink->sound_write, out, out_size);
					bink->sound_write += out_size;
				}
			}
			lock_decrement(&bink->sound_lock);
		}
		from += length;
	}
	now = milliseconds();
	if (bink->video_enabled) {
		if (!bink->skipped_this_frame) {
			memset(bink->block_flags, 0, (bink->full_height >> 4) * (bink->full_width >> 4));
		}
		if (!(bink->open_flags & 0x8000000) && !bink->preloaded && !bink->io.reading && buffer_percent(bink) < 75) {
			Sleep(1);
		}
		decode_picture(bink->planes[bink->current_planes ^ 1], bink->planes[bink->current_planes], bink->extra_planes[bink->current_planes ^ 1],
			bink->extra_planes[bink->current_planes], bink->block_flags, bink->picture_width, bink->picture_height, bink->full_width, bink->full_height,
			from, bink->frame_offsets[bink->frame_number - 1] & 1, bink->work_buffers, bink->open_flags, bink->header_flags);
		bink->current_planes ^= 1;
	}
	if (bink->sound_track != -1) {
		feed_sound(bink);
	}
	bink->field_b4 = -1;
	bink->frames_played++;
	start_timing(bink);
	end = milliseconds();
	bink->sound_time += now - bink->frame_start_time;
	bink->decode_end_time = end;
	bink->expand_time += end - now;
	bink->decoded_frame = bink->frame_number;
	bink->field_10 = bink->frame_number;
	bink->io.busy = 0;
	return 0;
}

void end_outside_time(struct bink *bink, unsigned int time)
{
	if (bink->decode_end_time) {
		bink->outside_time += time - bink->decode_end_time;
		bink->decode_end_time = 0;
	}
}

void __stdcall bink_close(struct bink *bink)
{
	if (bink) {
		bink_pause(bink, 1);
		if (bink->thread_state == 1) {
			bink->thread_state = 0;
			while (!bink->thread_state) {
				Sleep(1);
			}
		}
		if (bink->reading_thread) {
			close_thread((struct thread_block *)bink->reading_thread);
		}
		if (bink->sound_track != -1) {
			bink->sound.close(&bink->sound);
			sound_decompress_close(bink->sound_decompressor);
		}
		if (bink->preloaded) {
			if (!(bink->open_flags & 0x4000000)) {
				rad_release(bink->preloaded);
			}
		} else {
			bink->io.close(&bink->io);
			rad_release(bink->io_buffer);
		}
		if (bink->sound_buffer) {
			rad_release(bink->sound_buffer);
		}
		if (bink->planes[0]) {
			rad_release(bink->planes[0]);
		}
		memset(bink, 0, sizeof(*bink));
		rad_release(bink);
	}
}

void end_frame_timer(struct bink *bink, unsigned int time)
{
	if (bink->frame_timer) {
		unsigned int taken = time - bink->frame_timer;
		bink->frame_timer = 0;
		if (taken > bink->slowest_time) {
			bink->second_slowest_time = bink->slowest_time;
			bink->second_slowest_frame = bink->slowest_frame;
			bink->slowest_time = taken;
			bink->slowest_frame = bink->frame_number;
		} else if (taken > bink->second_slowest_time) {
			bink->second_slowest_time = taken;
			bink->second_slowest_frame = bink->frame_number;
		}
	}
}

int __stdcall bink_pause(struct bink *bink, int pause)
{
	unsigned int now;

	if (!bink) {
		return 0;
	}
	now = milliseconds();
	end_outside_time(bink, now);
	end_frame_timer(bink, now);
	if (!pause && bink->paused) {
		bink->sync_time = pause;
	}
	bink->paused = pause;
	if (bink->sound_track != -1) {
		bink->sound.pause(&bink->sound, pause);
	}
	bink->skipped_this_frame = 0;
	if (bink->frames_played && bink->sound_track != -1) {
		feed_sound(bink);
	}
	return bink->paused;
}

void __stdcall bink_feed_sound(struct bink *bink)
{
	if (bink->sound_track != -1) {
		feed_sound(bink);
	}
}

int __stdcall bink_set_sound_on(struct bink *bink, int on)
{
	int result = 0;

	if (bink && bink->sound_track != -1 && bink->sound.set_on) {
		result = bink->sound.set_on(&bink->sound, on);
		if (!result) {
			if (bink->sound_playing) {
				lock_increment(&bink->sound_lock);
				wait_for_lock(&bink->sound_lock);
				bink->sound_read = bink->sound_write = bink->sound_buffer;
				bink->sound_buffered = 0;
				bink->sound_playing = 0;
				lock_decrement(&bink->sound_lock);
			}
		} else if (!bink->sound_playing) {
			lock_increment(&bink->sound_lock);
			wait_for_lock(&bink->sound_lock);
			if (bink->frame_number != 1 && bink->frame_number != bink->indexed_frames) {
				bink->sound_buffered = bink->sound_fill_size;
				memset(bink->sound_buffer, 0, bink->sound_fill_size);
				bink->sound_read = bink->sound_buffer;
				bink->sound_write = bink->sound_buffer + bink->sound_buffered;
			}
			bink->sound_playing = 1;
			bink->sync_time = 0;
			lock_decrement(&bink->sound_lock);
		}
	}
	return result;
}

struct thread_block *__stdcall start_thread(void (__stdcall *function)(struct bink *, unsigned int), struct bink *bink, unsigned int parameter)
{
	struct thread_block *block = (struct thread_block *)rad_allocate(sizeof(struct thread_block));

	if (!block) {
		return 0;
	}
	block->function = function;
	block->bink = bink;
	block->parameter = parameter;
	block->thread = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)thread_entry, block, 0, &block->id);
	if (!block->thread) {
		rad_release(block);
		block = 0;
	}
	return block;
}

int __stdcall thread_entry(struct thread_block *block)
{
	if (block->function)
		block->function(block->bink, block->parameter);
	return 0;
}

void __stdcall close_thread(struct thread_block *block)
{
	if (block) {
		CloseHandle(block->thread);
		rad_release(block);
	}
}
