/* The open movie of the Bink decoder linked into granny.dll: layout from the offsets that the code uses. All names are ours. */
#ifndef GRANNY_BINK_INTERNAL_H
#define GRANNY_BINK_INTERNAL_H
#include "granny/bink/bink.h"

struct bink;

struct bink_io {                                                 /* 0xcc bytes, at 0x110 of bink */
	int (__stdcall *read_header)(struct bink_io *io, int offset, void *to, unsigned int size);           /* 0x00 */
	unsigned int (__stdcall *read_frame)(struct bink_io *io, unsigned int frame, int offset, void *to, unsigned int size);
	unsigned int (__stdcall *get_buffer_size)(struct bink_io *io, unsigned int size);                    /* 0x08 */
	void (__stdcall *set_info)(struct bink_io *io, void *buffer, unsigned int size, unsigned int file_size, int simulate);
	int (__stdcall *idle)(struct bink_io *io);                                                           /* 0x10 */
	void (__stdcall *close)(struct bink_io *io);                                                         /* 0x14 */
	struct bink *owner;                                              /* 0x18 */
	volatile int read_error;                                         /* 0x1c */
	int reading;                                                     /* 0x20 */
	unsigned int bytes_read;                                         /* 0x24 */
	volatile int working;                                            /* 0x28 */
	unsigned int unknown_2c;
	volatile unsigned int foreground_time, idle_time, thread_time;   /* 0x30 */
	unsigned int unknown_3c[2];
	volatile unsigned int buffer_size, buffer_used;                           /* 0x44 */
	unsigned int unknown_4c[32];
};

struct bink_sound {                                              /* 0xc0 bytes, at 0x2a8 of bink */
	int (__stdcall *ready)(struct bink_sound *sound);                                                    /* 0x00 */
	int (__stdcall *lock)(struct bink_sound *sound, unsigned char **to, unsigned int *size);
	int (__stdcall *unlock)(struct bink_sound *sound, unsigned int size);                                /* 0x08 */
	void (__stdcall *volume)(struct bink_sound *sound, int volume);
	void (__stdcall *pan)(struct bink_sound *sound, int pan);                                            /* 0x10 */
	int (__stdcall *pause)(struct bink_sound *sound, int pause);
	int (__stdcall *set_on_off)(struct bink_sound *sound, int on);                                       /* 0x18 */
	void (__stdcall *close)(struct bink_sound *sound);
	unsigned int best_size;                                          /* 0x20 */
	int dropped_out;                                                 /* 0x24 */
	unsigned int unknown_28;
	unsigned int latency;                                            /* 0x2c */
	unsigned int speed;                                              /* 0x30, 0x10000: normal */
	unsigned int frequency, bits, channels;                          /* 0x34 */
	unsigned int unknown_40[32];
};

struct bink {                                                    /* 0x3a4 bytes */
	unsigned int width, height;                                      /* 0x00 */
	unsigned int frames;                                             /* 0x08 */
	unsigned int frame_number;                                       /* 0x0c */
	unsigned int last_frame_number;                                  /* 0x10 */
	unsigned int frame_rate, frame_rate_divisor;                     /* 0x14 */
	volatile int read_error;                                         /* 0x1c */
	unsigned int open_flags;                                         /* 0x20 */
	unsigned int video_flags;                                        /* 0x24 */
	unsigned int file_size;                                          /* 0x28 */
	unsigned int unknown_2c[34];
	int copied_frame;                                                /* 0xb4 */
	unsigned int current_planes;                                     /* 0xb8 */
	unsigned char *planes[2];                                        /* 0xbc */
	unsigned char *mask_plane[2];                                    /* 0xc4 */
	unsigned int y_width, y_height, uv_width, uv_height;             /* 0xcc */
	unsigned char *dirty;                                            /* 0xdc */
	unsigned int width_blocks;                                       /* 0xe0 */
	unsigned int dirty_size;                                         /* 0xe4 */
	unsigned int largest_frame;                                      /* 0xe8 */
	unsigned int internal_frames;                                    /* 0xec */
	int number_tracks;                                               /* 0xf0 */
	unsigned int key_frame_count;                                    /* 0xf4 */
	unsigned int key_frame_start;                                    /* 0xf8 */
	int paused;                                                    /* 0xfc */
	void *io_thread;                                                 /* 0x100 */
	unsigned char *compressed_frame;                                 /* 0x104 */
	unsigned char *preloaded;                                        /* 0x108 */
	unsigned int *frame_offsets;                                     /* 0x10c */
	struct bink_io io;                                               /* 0x110 */
	unsigned char *io_buffer;                                        /* 0x1dc */
	unsigned int io_buffer_size;                                     /* 0x1e0 */
	unsigned int decoded_width, decoded_height;                      /* 0x1e4 */
	int sound_track;                                                 /* 0x1ec, -1: none */
	unsigned int *track_sizes, *track_types;                         /* 0x1f0 */
	int *track_ids;                                                  /* 0x1f8 */
	unsigned int unknown_1fc;
	unsigned int frames_played;                                      /* 0x200 */
	unsigned int first_frame_time;                                   /* 0x204 */
	unsigned int frame_start_time;                                   /* 0x208 */
	unsigned int decode_start;                                       /* 0x20c */
	unsigned int sync_time, sync_frame;                              /* 0x210 */
	unsigned int two_frames_time;                                    /* 0x218 */
	unsigned int blit_start;                                         /* 0x21c */
	unsigned int slowest_time, slowest_frame;                        /* 0x220 */
	unsigned int second_slowest_time, second_slowest_frame;          /* 0x228 */
	int playing_tracks;                                              /* 0x230 */
	int sound_on;                                                    /* 0x234 */
	unsigned int memory_used;                                        /* 0x238 */
	unsigned int video_time, audio_time, other_time;                 /* 0x23c */
	unsigned int open_time;                                          /* 0x248 */
	unsigned int rate_base, rate_divisor;                            /* 0x24c */
	volatile int thread_state;                                       /* 0x254 */
	unsigned int history_count;                                      /* 0x258 */
	unsigned int history_bytes;                                      /* 0x25c */
	unsigned int *history_time, *history_audio, *history_video, *history_other, *history_foreground, *history_idle, *history_thread;  /* 0x260 */
	unsigned int copy_flags;                                         /* 0x27c */
	unsigned int decoded_frame;                                      /* 0x280 */
	unsigned int sound_buffer_size;                                  /* 0x284 */
	unsigned char *sound_buffer, *sound_end, *sound_write, *sound_read;                                  /* 0x288 */
	void *sound_decompressor;                                        /* 0x298 */
	unsigned int sound_buffered;                                     /* 0x29c */
	long sound_lock;                                                 /* 0x2a0 */
	int sound_8_bit;                                                 /* 0x2a4 */
	struct bink_sound sound;                                         /* 0x2a8 */
	unsigned int skipped_this_frame;                                 /* 0x368 */
	unsigned int skipped_frames;                                     /* 0x36c */
	unsigned int sound_skips;                                        /* 0x370 */
	int sound_start_frame;                                           /* 0x374 */
	unsigned int sound_fill_size;                                    /* 0x378 */
	unsigned int sound_check_time;                                   /* 0x37c */
	unsigned int decoder_state[9];                                   /* 0x380 */
};

struct thread_block;

int __stdcall bink_pause(struct bink *bink, int pause);                 /* 0x3e570 */
int __stdcall bink_set_sound_on_off(struct bink *bink, int on);         /* 0x3e620 */
void __stdcall close_thread(struct thread_block *block);                /* 0x3e7f0 */
int __stdcall thread_entry(struct thread_block *block);                 /* 0x3e7d0 */
unsigned int rad_timer(void);                                    /* 0x46400 */
void *__stdcall rad_allocate(unsigned int size);
void __stdcall rad_release(void *memory);

#endif
