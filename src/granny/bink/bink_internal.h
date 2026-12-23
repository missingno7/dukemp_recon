/* The open movie of the Bink decoder linked into granny.dll: layout from the offsets that the code uses. */
#ifndef GRANNY_BINK_INTERNAL_H
#define GRANNY_BINK_INTERNAL_H
#include "granny/bink/bink.h"

struct bink;

/* Every name is ours. The comment says what in the code shows the meaning; field_XX: not shown. Times are in milliseconds (0x46400).
   volatile is used only where a strict match is impossible without it: thread_state (reading_thread, bink_close) and the file
   reader, where every field of bink_io below 0x88 that 0x46400-0x46c30 uses is needed volatile except most_buffered (checked one by one). */
struct bink_io {                                                 /* 0xcc bytes, at 0x110 of bink; the file reader 0x464b0-0x46c30 */
	int (__stdcall *read_header)(struct bink_io *io, int offset, void *to, unsigned int size);           /* 0x00, reads from the file */
	unsigned int (__stdcall *read_frame)(struct bink_io *io, unsigned int frame, int offset, void *to, unsigned int size);  /* 0x04 */
	unsigned int (__stdcall *round_buffer_size)(struct bink_io *io, unsigned int size);                  /* 0x08, 0x46960: up to 4096 */
	void (__stdcall *set_buffer)(struct bink_io *io, void *buffer, unsigned int size, unsigned int file_size, int bytes_per_second);  /* 0x0c, 0x469c0 */
	int (__stdcall *read_ahead)(struct bink_io *io);                                                     /* 0x10, 0x46aa0: ReadFile into the buffer */
	void (__stdcall *close)(struct bink_io *io);                                                         /* 0x14, 0x46a40: CloseHandle */
	struct bink *owner;                                              /* 0x18, given to bink_feed_sound */
	volatile int read_error;                                                  /* 0x1c, set when ReadFile returns fewer bytes than asked */
	volatile int reading;                                                     /* 0x20, 1 around ReadFile */
	volatile unsigned int bytes_read;                                         /* 0x24, sum of the counts of ReadFile */
	volatile int busy;                                               /* 0x28, 1 while a frame is decoded or copied */
	volatile unsigned int time_2c;                                            /* 0x2c, sum of the times of the reads */
	volatile unsigned int read_frame_time;                                    /* 0x30, sum of the times of read_frame */
	volatile unsigned int read_free_time, read_busy_time;                     /* 0x34, times of read_ahead with busy clear / set */
	volatile unsigned int buffer_size;                                        /* 0x3c, set_buffer: rounded down to 4096 */
	unsigned int most_buffered;                                      /* 0x40, largest value of buffered_bytes seen by read_ahead */
	volatile unsigned int level_limit, buffered_bytes;               /* 0x44, 0x48: read_ahead adds to the second; the two give the fill level */
	/* private to the file reader (0x464b0-0x46c30) */
	void *volatile handle;                                           /* 0x4c, of CreateFileA or the one given with flag 0x800000 */
	volatile unsigned int file_position;                                      /* 0x50, offset of the next ReadFile, from base_offset */
	volatile unsigned int read_position;                                      /* 0x54, offset of the next byte handed out */
	unsigned char *volatile buffer_read;                                      /* 0x58 */
	volatile unsigned int buffer_free;                                        /* 0x5c, read_ahead reads while at least 4096 */
	volatile long read_lock, ahead_lock;                                      /* 0x60, 0x64: counted by the callers / by read_ahead */
	unsigned char *volatile buffer_start, *volatile buffer_end, *volatile buffer_write;         /* 0x68, a ring */
	volatile int borrowed_handle;                                           /* 0x74, the handle is not closed */
	volatile unsigned int base_offset;                                        /* 0x78, position of a borrowed handle at open */
	volatile unsigned int file_size;                                          /* 0x7c, given to set_buffer */
	volatile int bytes_per_second;                                            /* 0x80, 0: the reads are not throttled */
	volatile int time_ahead;                                                  /* 0x84, throttle sleeps until the clock caught up with this */
	unsigned int field_88[17];
};

struct bink_sound {                                              /* 0xc0 bytes, at 0x2a8 of bink; filled by the function in sound_open */
	int (__stdcall *ready)(struct bink_sound *sound);                                                    /* 0x00, data is handed out while nonzero */
	int (__stdcall *get_buffer)(struct bink_sound *sound, unsigned char **to, unsigned int *size);       /* 0x04, feed_sound copies to *to */
	int (__stdcall *buffer_filled)(struct bink_sound *sound, unsigned int size);                         /* 0x08, then gets the bytes copied */
	void (__stdcall *field_0c)(struct bink_sound *sound, int value);                                     /* 0x0c, not called here */
	void (__stdcall *field_10)(struct bink_sound *sound, int value);                                     /* 0x10, not called here */
	int (__stdcall *pause)(struct bink_sound *sound, int pause);                                         /* 0x14, gets the argument of bink_pause */
	int (__stdcall *set_on)(struct bink_sound *sound, int on);                                           /* 0x18, its result says whether sound plays */
	void (__stdcall *close)(struct bink_sound *sound);                                                   /* 0x1c, called by bink_close */
	unsigned int minimum_size;                                       /* 0x20, more buffered bytes than this are handed out */
	int restart_requested;                                           /* 0x24, when set: cleared, silence inserted, timing restarted */
	unsigned int field_28;
	unsigned int device_ms;                                          /* 0x2c, subtracted from the 750 ms that sound_fill_size covers */
	unsigned int time_scale;                                         /* 0x30, 16.16 factor on the time a frame is due; 0x10000 when zero */
	unsigned int field_34, field_38, field_3c;                       /* their product / 8: the bytes per second (insert_silence) */
	unsigned int field_40[32];
};

struct bink {                                                    /* 0x3a4 bytes */
	unsigned int width, height;                                      /* 0x00, size of the output: the header size, doubled by flags */
	unsigned int frames;                                             /* 0x08, header; zero: "doesn't contain any compressed frames yet" */
	unsigned int frame_number;                                       /* 0x0c, counts from 1; indexes frame_offsets */
	unsigned int field_10;                                           /* 0x10, receives a frame number; not read here */
	unsigned int frame_rate, frame_rate_divisor;                     /* 0x14, frame times are divisor * 1000 / rate */
	int read_error;                                                  /* 0x1c, copy of reader.read_error; bink_decode_frame then returns 1 */
	unsigned int open_flags;                                         /* 0x20, the flags of bink_open and some of the header */
	unsigned int header_flags;                                       /* 0x24 */
	unsigned int file_size;                                          /* 0x28, header; the data to preload ends there */
	unsigned int field_2c[34];
	int field_b4;                                                    /* 0xb4, set to -1 after a frame; not read here */
	unsigned int current_planes;                                     /* 0xb8, index of the planes last decoded */
	unsigned char *planes[2];                                        /* 0xbc, full plane and two half planes each */
	unsigned char *extra_planes[2];                                  /* 0xc4, a further full plane each, with flag 0x100000 */
	unsigned int full_width, full_height, half_width, half_height;   /* 0xcc, sizes of the planes */
	unsigned char *block_flags;                                      /* 0xdc, a byte per 16x16 block, cleared and given to the decoder */
	unsigned int width_blocks;                                       /* 0xe0, full_width >> 4 */
	unsigned int block_flags_size;                                   /* 0xe4 */
	unsigned int largest_frame;                                      /* 0xe8, header; size of the buffer for one compressed frame */
	unsigned int indexed_frames;                                     /* 0xec, header; frame_offsets has one entry more */
	int number_tracks;                                               /* 0xf0, sound tracks */
	unsigned int largest_run;                                        /* 0xf4, most bytes of history_count frames in a row */
	unsigned int largest_run_start;                                  /* 0xf8, first frame of that run */
	int paused;                                                      /* 0xfc */
	void *reading_thread;                                            /* 0x100, the block of start_thread */
	unsigned char *compressed_frame;                                 /* 0x104 */
	unsigned char *preloaded;                                        /* 0x108, all frames in memory, or 0 */
	unsigned int *frame_offsets;                                     /* 0x10c */
	struct bink_io io;                                               /* 0x110 */
	unsigned char *io_buffer;                                        /* 0x1dc */
	unsigned int io_buffer_size;                                     /* 0x1e0 */
	unsigned int picture_width, picture_height;                      /* 0x1e4, the header size */
	int sound_track;                                                 /* 0x1ec, -1: none */
	unsigned int *track_sizes, *track_types;                         /* 0x1f0, size of the sound buffer; rate in the low half and flag bits */
	int *track_ids;                                                  /* 0x1f8, compared with the number given to bink_set_sound_track */
	unsigned int field_1fc;
	unsigned int frames_played;                                      /* 0x200, counted by bink_decode_frame */
	unsigned int first_frame_time;                                   /* 0x204 */
	unsigned int frame_start_time;                                   /* 0x208 */
	unsigned int decode_end_time;                                    /* 0x20c, end of bink_decode_frame; 0 once added to outside_time */
	unsigned int sync_time, sync_frame;                              /* 0x210, time and frame from which frames are due */
	unsigned int two_frames_ms;                                      /* 0x218, later than this: the frame is skipped */
	unsigned int frame_timer;                                        /* 0x21c, start of the frame being timed, or 0 */
	unsigned int slowest_time, slowest_frame;                        /* 0x220 */
	unsigned int second_slowest_time, second_slowest_frame;          /* 0x228 */
	int sound_playing;                                               /* 0x230 */
	int video_enabled;                                               /* 0x234, the picture decoder runs only when set */
	unsigned int memory_used;                                        /* 0x238, sum of the sizes allocated */
	unsigned int expand_time, sound_time, outside_time;              /* 0x23c, sums: picture decoder, sound decompression, between frames */
	unsigned int open_time;                                          /* 0x248, how long bink_open took */
	unsigned int header_rate, header_rate_divisor;                   /* 0x24c */
	volatile int thread_state;                                       /* 0x254, 1 runs, 0 asked to stop, 2 stopped */
	unsigned int history_count;                                      /* 0x258, frames per second, at least 1 */
	unsigned int history_move_bytes;                                 /* 0x25c, (history_count - 1) * 4 */
	unsigned int *history_start, *history_sound, *history_expand, *history_outside, *history_read_frame, *history_read_free, *history_read_busy;  /* 0x260 */
	unsigned int copy_flags;                                         /* 0x27c, flags of the last bink_copy_frame */
	unsigned int decoded_frame;                                      /* 0x280, frame_number at the last decode */
	unsigned int sound_buffer_size;                                  /* 0x284, ring buffer of decompressed sound */
	unsigned char *sound_buffer, *sound_end, *sound_write, *sound_read;                                  /* 0x288 */
	void *sound_decompressor;                                        /* 0x298 */
	unsigned int sound_buffered;                                     /* 0x29c, bytes in the ring buffer */
	long sound_lock;                                                 /* 0x2a0, counted up and down with lock inc / dec */
	int sound_8_bit;                                                 /* 0x2a4, bytes are cut to 8 bits when copied out */
	struct bink_sound sound;                                         /* 0x2a8 */
	unsigned int skipped_this_frame;                                 /* 0x368 */
	unsigned int skipped_frames;                                     /* 0x36c */
	unsigned int sound_gaps;                                         /* 0x370, count of the insertions of silence */
	int sound_tail_frame;                                            /* 0x374, 3/4 s before the last frame: no more silence inserted */
	unsigned int sound_fill_size;                                    /* 0x378 */
	unsigned int next_gap_time;                                      /* 0x37c, no further insertion before this time */
	unsigned int work_buffers[9];                                    /* 0x380, sizes from 0x435b0, then the buffers, for 0x436b0 */
};

struct thread_block;

int __stdcall bink_pause(struct bink *bink, int pause);                 /* 0x3e570 */
int __stdcall bink_set_sound_on(struct bink *bink, int on);         /* 0x3e620 */
void __stdcall close_thread(struct thread_block *block);                /* 0x3e7f0 */
int __stdcall thread_entry(struct thread_block *block);                 /* 0x3e7d0 */
unsigned int milliseconds(void);                                    /* 0x46400 */
void *__stdcall rad_allocate(unsigned int size);
void __stdcall rad_release(void *memory);
void __stdcall bink_feed_sound(struct bink *bink);                  /* 0x3e600 */

#endif
