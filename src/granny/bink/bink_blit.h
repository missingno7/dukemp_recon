/* The blitters of the Bink decoder linked into granny.dll: what their C part shares. All names are ours. */
#ifndef BINK_BLIT_H
#define BINK_BLIT_H

struct blit_routine {                                            /* a routine that converts a run of pixels, and the alignment it needs */
	unsigned int alignment;                                          /* 0x00, its run length is a multiple of 1 << alignment */
	void (__stdcall *run)(unsigned int count);                       /* 0x04, count in groups of four pixels */
};

struct blit_ends {                                               /* the routines for what the run routines leave */
	void (*row)(unsigned int from_x, unsigned int width);            /* 0x00, one whole row; pixel after pixel, without groups */
	unsigned int (*part)(unsigned int count, unsigned int from_x);   /* 0x04, part of a row pair, returns the new from_x */
};

struct blit_table {                                              /* routines and properties of one output format, 0x64 bytes */
	unsigned int pixel_bytes;                                        /* 0x00 */
	struct blit_routine routine[6];                                  /* 0x04: beginning at an even column, at an odd one, grey; then the same with MMX */
	unsigned int state[4];                                           /* 0x34, one tuning word per mode (0x47f00, 0x47f50) */
	unsigned int field_44[4];
	struct blit_ends ends[2];                                        /* 0x54: in colours, grey */
};

extern struct blit_table blit_table_6fde8, blit_table_6fe50, blit_table_6feb8, blit_table_6ff20, blit_table_6ff88, blit_table_6fff0;

/* The routines for groups of four pixels in two rows, in assembler files of the original (0x4ab90-0x4fe60). Names: the colours from the lowest byte of a pixel (a: the further
   plane goes into the high byte), its bits, and the column at which the source begins. */
void __stdcall bgr32_even(unsigned int count);                   /* 0x4f840 */
void __stdcall bgr32_odd(unsigned int count);                    /* 0x4fb60 */
void __stdcall bgr32_even_mmx(unsigned int count);               /* 0x4f310 */
void __stdcall bgr32_odd_mmx(unsigned int count);                /* 0x4f560 */
void __stdcall rgb32_even(unsigned int count);                   /* 0x4e9f0 */
void __stdcall rgb32_odd(unsigned int count);                    /* 0x4ed10 */
void __stdcall rgb32_even_mmx(unsigned int count);               /* 0x4e4c0 */
void __stdcall rgb32_odd_mmx(unsigned int count);                /* 0x4e710 */
void __stdcall bgra32_even(unsigned int count);                  /* 0x4dc90 */
void __stdcall bgra32_odd(unsigned int count);                   /* 0x4e050 */
void __stdcall bgra32_even_mmx(unsigned int count);              /* 0x4d6c0 */
void __stdcall bgra32_odd_mmx(unsigned int count);               /* 0x4d960 */
void __stdcall rgba32_even(unsigned int count);                  /* 0x4ce90 */
void __stdcall rgba32_odd(unsigned int count);                   /* 0x4d250 */
void __stdcall rgba32_even_mmx(unsigned int count);              /* 0x4c8c0 */
void __stdcall rgba32_odd_mmx(unsigned int count);               /* 0x4cb60 */
void __stdcall bgr24_even(unsigned int count);                   /* 0x4c1b0 */
void __stdcall bgr24_odd(unsigned int count);                    /* 0x4c4f0 */
void __stdcall bgr24_even_mmx(unsigned int count);               /* 0x4bb90 */
void __stdcall bgr24_odd_mmx(unsigned int count);                /* 0x4be50 */
void __stdcall rgb24_even(unsigned int count);                   /* 0x4b1b0 */
void __stdcall rgb24_odd(unsigned int count);                    /* 0x4b4f0 */
void __stdcall rgb24_even_mmx(unsigned int count);               /* 0x4ab90 */
void __stdcall rgb24_odd_mmx(unsigned int count);                /* 0x4ae50 */
void __stdcall grey32_run(unsigned int count);                   /* 0x4f230 */
void __stdcall grey32_run_mmx(unsigned int count);               /* 0x4f0e0 */
void __stdcall grey24_run(unsigned int count);                   /* 0x4ba69 */
void __stdcall grey24_run_mmx(unsigned int count);               /* 0x4b8c0 */

void rgb24_row(unsigned int from_x, unsigned int width);         /* 0x489d0 */
unsigned int rgb24_part(unsigned int count, unsigned int from_x);   /* 0x48ab0 */
void grey24_row(unsigned int from_x, unsigned int width);        /* 0x486d0 */
unsigned int grey24_part(unsigned int count, unsigned int from_x);  /* 0x48720 */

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

/* Globals that the C part shares with the routines of the tables (bound by address). Names ours. */
extern unsigned char *blit_to_first, *blit_to_second;            /* 0x7b128, 0x7b12c: the two output rows */
extern unsigned char *blit_from_first, *blit_from_second;        /* 0x7b130, 0x7b134: full plane */
extern unsigned char *blit_from_138, *blit_from_13c;             /* 0x7b138, 0x7b13c: half planes */
extern unsigned char *blit_extra_first, *blit_extra_second;      /* 0x7b140, 0x7b144: the further plane (the mask argument) */
extern int blit_add_low, blit_add_middle, blit_add_high;         /* 0x7b14c, 0x7b148, 0x7b150: what the colour differences add to the luma of a pixel */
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

/* Lookup tables that the set-up function (0x46c30) fills and the routines of the blit tables read. Names ours. */
extern unsigned int blit_luma_scaled[256];                       /* 0x7b170, luma * 4 */
extern unsigned int blit_luma_row[256];                          /* 0x829fc */
extern unsigned int blit_grey[256];                              /* 0x7e19c, a grey pixel of 16 bits */
extern unsigned int blit_grey_pair[256];                         /* 0x82e10, two of them */
extern unsigned int blit_grey_24[256];                           /* 0x7e59c, a grey pixel of 24 or 32 bits */
/* clamping tables for the colours of a pixel of 16 bits, index 256 + value: 256 times 0, the values in their place, 256 times the greatest */
extern unsigned int blit_clamp_low[768];                         /* 0x7a514 */
extern unsigned int blit_clamp_middle[768];                      /* 0x78cec */
extern unsigned int blit_clamp_high[768];                        /* 0x79900 */
extern unsigned int blit_clamp_low_pair[768];                    /* 0x780dc, for two pixels */
extern unsigned int blit_clamp_middle_pair[768];                 /* 0x83e20 */
extern unsigned int blit_clamp_high_pair[768];                   /* 0x81dec */
extern unsigned int blit_clamp_low_shifted[768];                 /* 0x774cc, for the second pixel */
extern unsigned int blit_clamp_middle_shifted[768];              /* 0x83210 */
extern unsigned int blit_clamp_high_shifted[768];                /* 0x811dc */
extern int blit_luma[256];                                       /* 0x80dcc */
extern int blit_clamp[768];                                      /* 0x7d580: 256 times 0, then i, then 255 times each */
extern int *blit_luma_clamp[256];                                /* 0x809b0 */
extern unsigned __int64 blit_factor[4];                          /* 0x700e0: four MMX operands */
extern unsigned __int64 blit_shift[6];                           /* 0x84a30: six MMX shift counts */
extern int blit_tables_built;                                    /* 0x84a68 */
extern unsigned int blit_type;                                   /* 0x6fde0, the output format the tables are set up for */

int has_mmx(void);                                               /* 0x4ff30, a separate assembler file */
void __stdcall blit_46c30(unsigned int type);                    /* 0x46c30, fills the lookup tables */
void set_blit_routines(unsigned int flags, int *pitch, unsigned int width, unsigned int height, struct blit_table *table, int *skip);  /* 0x47cc0 */
void end_mmx(void);                                              /* 0x47cb0 */
unsigned int choose_lead(unsigned int head, unsigned int odd);   /* 0x47f00 */
void measure_lead(void);                                         /* 0x47f50 */
void test_time_stamp(void);                                      /* 0x47300 */

#endif
