/* The blitters of the Bink decoder linked into granny.dll: what their C part shares. All names are ours. */
#ifndef BINK_BLIT_H
#define BINK_BLIT_H

struct blit_routine {                                            /* a routine that converts a run of pixels, and the alignment it needs */
	unsigned int alignment;                                          /* 0x00, its run length is a multiple of 1 << alignment */
	void (__stdcall *run)(unsigned int count);                       /* 0x04, count in groups of four pixels */
};

struct blit_ends {                                               /* the routines for what the run routines leave */
	void (*row)(unsigned int from_x, unsigned int width);            /* 0x00, one whole row */
	unsigned int (*part)(unsigned int count, unsigned int from_x);   /* 0x04, part of a row pair, returns the new from_x */
};

struct blit_table {                                              /* routines and properties of one output format, 0x68 bytes */
	unsigned int pixel_bytes;                                        /* 0x00 */
	struct blit_routine routine[6];                                  /* 0x04: even, odd and doubled source; then the same with MMX */
	unsigned int state[4];                                           /* 0x34, one tuning word per mode (0x47f00, 0x47f50) */
	unsigned int field_44[4];
	struct blit_ends ends[2];                                        /* 0x54: plain, doubled */
	unsigned int field_64;
};

extern struct blit_table blit_table_6fde8, blit_table_6fe50, blit_table_6feb8, blit_table_6ff20, blit_table_6ff88, blit_table_6fff0;

void draw_picture(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags,
	unsigned char *mask, struct blit_table *table);                 /* 0x47880 */

void __stdcall blit_47830(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_48000(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_48bf0(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_48c40(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned int flags);
void __stdcall blit_48610(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned char *mask, unsigned int flags);
void __stdcall blit_48670(void *to, unsigned int x, unsigned int y, int pitch, unsigned char *from, unsigned int from_x, unsigned int from_y,
	unsigned int width, unsigned int height, unsigned int full_width, unsigned int full_height, unsigned char *mask, unsigned int flags);

/* Globals that the C part shares with the routines of the tables (bound by address, the routines are not reconstructed). Names ours. */
extern unsigned char *blit_to_first, *blit_to_second;            /* 0x7b128, 0x7b12c: the two output rows */
extern unsigned char *blit_from_first, *blit_from_second;        /* 0x7b130, 0x7b134: full plane */
extern unsigned char *blit_from_138, *blit_from_13c;             /* 0x7b138, 0x7b13c: half planes */
extern unsigned char *blit_extra_first, *blit_extra_second;      /* 0x7b140, 0x7b144: the further plane (the mask argument) */
extern int blit_pitch;                                           /* 0x7b16c, pitch of the output */
extern unsigned int blit_align;                                  /* 0x7a510, 1 << alignment */
extern unsigned int blit_alignment;                              /* 0x7e9a8 */
extern unsigned int blit_align_mask;                             /* 0x7e194 */
extern unsigned int blit_no_tuning;                              /* 0x7e198 */
extern unsigned int *blit_state;                                 /* 0x798fc, the word of the table for this mode */
extern unsigned int blit_stamp;                                  /* 0x7e99c, time stamp counter */
extern void (__stdcall *blit_run_even)(unsigned int count);      /* 0x7e190 */
extern void (__stdcall *blit_run_odd)(unsigned int count);       /* 0x7e9ac */
extern void (*blit_row)(unsigned int from_x, unsigned int width);                 /* 0x80dc8 */
extern unsigned int (*blit_part)(unsigned int count, unsigned int from_x);        /* 0x82e0c */
extern unsigned int blit_table_set;                              /* 0x84a64, which copy of the lookup tables is loaded */
extern int blit_has_mmx;                                         /* 0x774c8 */
extern int blit_has_stamp;                                       /* 0x84a60: 1 rdtsc runs, -1 it faults, 0 not tested */
extern unsigned int blit_lookup_source[8][256];                  /* 0x7e9b0 */
extern unsigned int blit_lookup[8][256];                         /* 0x7b580 */

void set_blit_routines(unsigned int flags, int *pitch, unsigned int width, unsigned int height, struct blit_table *table, int *skip);  /* 0x47cc0 */
void end_mmx(void);                                              /* 0x47cb0 */
unsigned int choose_lead(unsigned int head, unsigned int odd);   /* 0x47f00 */
void measure_lead(void);                                         /* 0x47f50 */
void test_time_stamp(void);                                      /* 0x47300 */

#endif
