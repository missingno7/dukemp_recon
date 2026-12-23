/* granny.dll 0x3c6f0-0x3e7f0: the player of the Bink decoder linked into granny.dll (error texts "Not a Bink file." 0x603ac): open, decode and copy a frame, sound, close.
   All names are ours. Still open, best versions in near/bink/bink_decode_with_assembly.c: bink_open 0x3c7f0, bink_decode_frame 0x3def0, bink_set_sound_on 0x3e620. */
#include <windows.h>
#include <string.h>
#include "granny/bink/bink_internal.h"
#include "granny/bink/bink_assembly.h"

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
