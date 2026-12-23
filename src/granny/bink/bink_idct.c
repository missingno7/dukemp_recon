/* granny.dll 0x49ee0-0x4ab90: coefficients of the video decompression to pixels, the inverse cosine transform in whole numbers. All names are ours.
   The method is the one of Arai, Agui and Nakajima in the form of jidctfst.c of the free JPEG library (Independent JPEG Group): the same steps in the same order
   with 11 bits below the point; the names tmp, z5, wsptr ... follow that file. The scale factors are in the tables (bink_idct_tables.c). */
extern int const idct_tables[][64];        /* 0x60fc8 */
extern int const idct_add_tables[][64];    /* 0x62fc8 */

void idct_put_scaled(unsigned char *to, int pitch, short const *coeffs, int const *q);

#define DEQUANTIZE(coefficient, quantizer) (((coefficient) * (quantizer)) >> 11)
#define MULTIPLY(value, constant) (((value) * (constant)) >> 11)
#define PIXEL(value) (((value) + 0x7f) >> 8)

/* the eight columns, from inptr and quantptr to wsptr */
#define COLUMNS                                                                                                \
	for (ctr = 8; ctr > 0; ctr--) {                                                                        \
		if ((inptr[8] | inptr[16] | inptr[24] | inptr[32] | inptr[40] | inptr[48] | inptr[56]) == 0) { \
			dcval = DEQUANTIZE(inptr[0], quantptr[0]);                                             \
			wsptr[0] = dcval;                                                                      \
			wsptr[8] = dcval;                                                                      \
			wsptr[16] = dcval;                                                                     \
			wsptr[24] = dcval;                                                                     \
			wsptr[32] = dcval;                                                                     \
			wsptr[40] = dcval;                                                                     \
			wsptr[48] = dcval;                                                                     \
			wsptr[56] = dcval;                                                                     \
			inptr++;                                                                               \
			quantptr++;                                                                            \
			wsptr++;                                                                               \
			continue;                                                                              \
		}                                                                                              \
		tmp[0] = DEQUANTIZE(inptr[0], quantptr[0]);                                                    \
		tmp[1] = DEQUANTIZE(inptr[16], quantptr[16]);                                                  \
		tmp[2] = DEQUANTIZE(inptr[32], quantptr[32]);                                                  \
		tmp[3] = DEQUANTIZE(inptr[48], quantptr[48]);                                                  \
		tmp10 = tmp[0] + tmp[2];                                                                       \
		tmp11 = tmp[0] - tmp[2];                                                                       \
		tmp13 = tmp[1] + tmp[3];                                                                       \
		tmp12 = MULTIPLY(tmp[1] - tmp[3], 2896) - tmp13;                                               \
		tmp[0] = tmp10 + tmp13;                                                                        \
		tmp[3] = tmp10 - tmp13;                                                                        \
		tmp[1] = tmp11 + tmp12;                                                                        \
		tmp[2] = tmp11 - tmp12;                                                                        \
		tmp[4] = DEQUANTIZE(inptr[8], quantptr[8]);                                                    \
		tmp[5] = DEQUANTIZE(inptr[24], quantptr[24]);                                                  \
		tmp[6] = DEQUANTIZE(inptr[40], quantptr[40]);                                                  \
		tmp[7] = DEQUANTIZE(inptr[56], quantptr[56]);                                                  \
		z13 = tmp[6] + tmp[5];                                                                         \
		z10 = tmp[6] - tmp[5];                                                                         \
		z11 = tmp[4] + tmp[7];                                                                         \
		z12 = tmp[4] - tmp[7];                                                                         \
		tmp[7] = z11 + z13;                                                                            \
		tmp11 = MULTIPLY(z11 - z13, 2896);                                                             \
		z5 = MULTIPLY(z10 + z12, 3784);                                                                \
		tmp10 = MULTIPLY(z12, 2217) - z5;                                                              \
		tmp12 = MULTIPLY(z10, -5352) + z5;                                                             \
		tmp[6] = tmp12 - tmp[7];                                                                       \
		tmp[5] = tmp11 - tmp[6];                                                                       \
		tmp[4] = tmp10 + tmp[5];                                                                       \
		wsptr[0] = tmp[0] + tmp[7];                                                                    \
		wsptr[56] = tmp[0] - tmp[7];                                                                   \
		wsptr[8] = tmp[1] + tmp[6];                                                                    \
		wsptr[48] = tmp[1] - tmp[6];                                                                   \
		wsptr[16] = tmp[2] + tmp[5];                                                                   \
		wsptr[40] = tmp[2] - tmp[5];                                                                   \
		wsptr[32] = tmp[3] + tmp[4];                                                                   \
		wsptr[24] = tmp[3] - tmp[4];                                                                   \
		inptr++;                                                                                       \
		quantptr++;                                                                                    \
		wsptr++;                                                                                       \
	}

/* one row at wsptr: its pixels are the sums and differences of tmp[0] to tmp[3] and tmp[7] to tmp[4] */
#define ROW                                                  \
	tmp10 = wsptr[0] + wsptr[4];                         \
	tmp11 = wsptr[0] - wsptr[4];                         \
	tmp13 = wsptr[2] + wsptr[6];                         \
	tmp12 = MULTIPLY(wsptr[2] - wsptr[6], 2896) - tmp13; \
	tmp[0] = tmp10 + tmp13;                              \
	tmp[3] = tmp10 - tmp13;                              \
	tmp[1] = tmp11 + tmp12;                              \
	tmp[2] = tmp11 - tmp12;                              \
	z13 = wsptr[5] + wsptr[3];                           \
	z10 = wsptr[5] - wsptr[3];                           \
	z11 = wsptr[1] + wsptr[7];                           \
	z12 = wsptr[1] - wsptr[7];                           \
	tmp[7] = z11 + z13;                                  \
	tmp11 = MULTIPLY(z11 - z13, 2896);                   \
	z5 = MULTIPLY(z10 + z12, 3784);                      \
	tmp10 = MULTIPLY(z12, 2217) - z5;                    \
	tmp12 = MULTIPLY(z10, -5352) + z5;                   \
	tmp[6] = tmp12 - tmp[7];                             \
	tmp[5] = tmp11 - tmp[6];                             \
	tmp[4] = tmp10 + tmp[5];

/* 0x49ee0: one block of 8x8 pixels from its coefficients */
void idct_put(unsigned char *to, int pitch, short const *coeffs, int const *q)
{
	int tmp[8];
	int tmp10, tmp11, tmp12, tmp13;
	int z5, z10, z11, z12, z13;
	short const *inptr;
	int const *quantptr;
	int *wsptr;
	int ctr;
	int dcval;
	unsigned char *out;
	int workspace[64];

	inptr = coeffs;
	quantptr = q;
	wsptr = workspace;
	COLUMNS
	wsptr = workspace;
	out = to;
	for (ctr = 8; ctr > 0; ctr--) {
		ROW
		out[0] = (unsigned char)PIXEL(tmp[0] + tmp[7]);
		out[7] = (unsigned char)PIXEL(tmp[0] - tmp[7]);
		out[1] = (unsigned char)PIXEL(tmp[1] + tmp[6]);
		out[6] = (unsigned char)PIXEL(tmp[1] - tmp[6]);
		out[2] = (unsigned char)PIXEL(tmp[2] + tmp[5]);
		out[5] = (unsigned char)PIXEL(tmp[2] - tmp[5]);
		out[4] = (unsigned char)PIXEL(tmp[3] + tmp[4]);
		out[3] = (unsigned char)PIXEL(tmp[3] - tmp[4]);
		wsptr += 8;
		out += pitch;
	}
}

/* 0x4a2a0, 0x4a2d0: coefficients to pixels with the table of one of the 16 quantizers */
void __stdcall put_block(unsigned char *to, int pitch, short const *coeffs, int quantizer)
{
	idct_put(to, pitch, coeffs, idct_tables[quantizer]);
}

void __stdcall put_scaled_block(unsigned char *to, int pitch, short const *coeffs, int quantizer)
{
	idct_put_scaled(to, pitch, coeffs, idct_tables[quantizer]);
}

/* 0x4a300: the same, every pixel twice as wide and twice as high */
void idct_put_scaled(unsigned char *to, int pitch, short const *coeffs, int const *q)
{
	int tmp[8];
	int tmp10, tmp11, tmp12, tmp13;
	int z5, z10, z11, z12, z13;
	short const *inptr;
	int const *quantptr;
	int *wsptr;
	int ctr;
	int dcval;
	unsigned char *out;
	unsigned char *below;
	int step;
	unsigned int p01, p23, p45, p67;
	int workspace[64];

	below = to + pitch;
	out = to;
	inptr = coeffs;
	step = pitch * 2;
	quantptr = q;
	wsptr = workspace;
	COLUMNS
	wsptr = workspace;
	for (ctr = 8; ctr > 0; ctr--) {
		ROW
		p01 = (unsigned char)PIXEL(tmp[0] + tmp[7]) | ((unsigned char)PIXEL(tmp[1] + tmp[6]) << 16);
		p67 = (unsigned char)PIXEL(tmp[1] - tmp[6]) | ((unsigned char)PIXEL(tmp[0] - tmp[7]) << 16);
		p45 = (unsigned char)PIXEL(tmp[3] + tmp[4]) | ((unsigned char)PIXEL(tmp[2] - tmp[5]) << 16);
		p23 = (unsigned char)PIXEL(tmp[2] + tmp[5]) | ((unsigned char)PIXEL(tmp[3] - tmp[4]) << 16);
		p01 |= p01 << 8;
		p67 |= p67 << 8;
		p45 |= p45 << 8;
		p23 |= p23 << 8;
		((unsigned int *)out)[0] = p01;
		((unsigned int *)out)[1] = p23;
		((unsigned int *)out)[2] = p45;
		((unsigned int *)out)[3] = p67;
		((unsigned int *)below)[0] = p01;
		((unsigned int *)below)[1] = p23;
		((unsigned int *)below)[2] = p45;
		((unsigned int *)below)[3] = p67;
		wsptr += 8;
		out += step;
		below += step;
	}
}

/* 0x4a770: the same as idct_put with the block of the picture before added; it uses the tables of the blocks of motion */
void __stdcall add_block(unsigned char *to, int pitch, short const *coeffs, int quantizer, unsigned char const *predicted)
{
	int tmp[8];
	int tmp10, tmp11, tmp12, tmp13;
	int z5, z10, z11, z12, z13;
	short const *inptr;
	int const *quantptr;
	int *wsptr;
	int ctr;
	int dcval;
	unsigned char *out;
	unsigned char const *before;
	int workspace[64];

	quantptr = idct_add_tables[quantizer];
	inptr = coeffs;
	wsptr = workspace;
	COLUMNS
	wsptr = workspace;
	out = to;
	before = predicted;
	for (ctr = 8; ctr > 0; ctr--) {
		ROW
		out[0] = (unsigned char)(PIXEL(tmp[0] + tmp[7]) + before[0]);
		out[7] = (unsigned char)(PIXEL(tmp[0] - tmp[7]) + before[7]);
		out[1] = (unsigned char)(PIXEL(tmp[1] + tmp[6]) + before[1]);
		out[6] = (unsigned char)(PIXEL(tmp[1] - tmp[6]) + before[6]);
		out[2] = (unsigned char)(PIXEL(tmp[2] + tmp[5]) + before[2]);
		out[5] = (unsigned char)(PIXEL(tmp[2] - tmp[5]) + before[5]);
		out[4] = (unsigned char)(PIXEL(tmp[3] + tmp[4]) + before[4]);
		out[3] = (unsigned char)(PIXEL(tmp[3] - tmp[4]) + before[3]);
		wsptr += 8;
		out += pitch;
		before += 8;
	}
}
