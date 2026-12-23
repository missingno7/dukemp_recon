/* granny.dll 0x49ee0-0x4ab90: coefficients of the video decompression to pixels, the inverse cosine transform in whole numbers. All names are ours. */
extern int const idct_tables[][64];        /* 0x60fc8 */
extern int const idct_add_tables[][64];    /* 0x62fc8 */

void idct_put_scaled(unsigned char *to, int pitch, short const *coeffs, int const *q);

#define PIXEL(v) (((v) + 0x7f) >> 8)

/* 0x49ee0: one block of 8x8 pixels from its coefficients. Near: registers and the size of the frame differ. */
void idct_put(unsigned char *to, int pitch, short const *coeffs, int const *q)
{
	int temp[64];
	int *t;
	int dc0;
	int i;
	int e0, e1, e2, e3, d4, d5, d6, d7;
	int t0, t1, t2, t3, z10, z11, z12, z13, z5;

	t = temp;
	for (i = 8; i; i--) {
		dc0 = (coeffs[0] * q[0]) >> 11;
		if (!(short)(coeffs[8] | coeffs[16] | coeffs[24] | coeffs[32] | coeffs[40] | coeffs[48] | coeffs[56])) {
			int dc = dc0;
			t[0] = dc;
			t[8] = dc;
			t[16] = dc;
			t[24] = dc;
			t[32] = dc;
			t[40] = dc;
			t[48] = dc;
			t[56] = dc;
		} else {
			t0 = dc0;
			t1 = (coeffs[32] * q[32]) >> 11;
			t2 = (coeffs[16] * q[16]) >> 11;
			t3 = (coeffs[48] * q[48]) >> 11;
			e0 = t0 + t1;
			t0 = t0 - t1;
			t1 = t2 + t3;
			t2 = (((t2 - t3) * 2896) >> 11) - t1;
			e3 = e0 - t1;
			e0 = e0 + t1;
			e1 = t0 + t2;
			e2 = t0 - t2;

			t0 = (coeffs[8] * q[8]) >> 11;
			t1 = (coeffs[24] * q[24]) >> 11;
			t2 = (coeffs[40] * q[40]) >> 11;
			t3 = (coeffs[56] * q[56]) >> 11;
			z13 = t2 + t1;
			z10 = t2 - t1;
			z11 = t0 + t3;
			z12 = t0 - t3;
			d7 = z11 + z13;
			z5 = ((z10 + z12) * 3784) >> 11;
			d6 = ((z10 * -5352) >> 11) - d7 + z5;
			d5 = (((z11 - z13) * 2896) >> 11) - d6;
			d4 = ((z12 * 2217) >> 11) - z5 + d5;

			t[0] = e0 + d7;
			t[56] = e0 - d7;
			t[8] = e1 + d6;
			t[48] = e1 - d6;
			t[16] = e2 + d5;
			t[40] = e2 - d5;
			t[32] = e3 + d4;
			t[24] = e3 - d4;
		}
		coeffs++;
		q++;
		t++;
	}

	t = temp;
	for (i = 8; i; i--) {
		t0 = t[0] + t[4];
		t1 = t[0] - t[4];
		t2 = t[2] + t[6];
		t3 = (((t[2] - t[6]) * 2896) >> 11) - t2;
		e0 = t0 + t2;
		e3 = t0 - t2;
		e1 = t1 + t3;
		e2 = t1 - t3;

		z13 = t[5] + t[3];
		z10 = t[5] - t[3];
		z11 = t[1] + t[7];
		z12 = t[1] - t[7];
		d7 = z11 + z13;
		z5 = ((z10 + z12) * 3784) >> 11;
		d6 = ((z10 * -5352) >> 11) - d7 + z5;
		d5 = (((z11 - z13) * 2896) >> 11) - d6;
		d4 = ((z12 * 2217) >> 11) - z5 + d5;

		to[0] = (unsigned char)PIXEL(e0 + d7);
		to[7] = (unsigned char)PIXEL(e0 - d7);
		to[1] = (unsigned char)PIXEL(e1 + d6);
		to[6] = (unsigned char)PIXEL(e1 - d6);
		to[2] = (unsigned char)PIXEL(e2 + d5);
		to[5] = (unsigned char)PIXEL(e2 - d5);
		to[4] = (unsigned char)PIXEL(e3 + d4);
		to[3] = (unsigned char)PIXEL(e3 - d4);
		t += 8;
		to += pitch;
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

/* 0x4a300: the same, every pixel twice as wide and twice as high. Near: registers and the size of the frame differ. */
void idct_put_scaled(unsigned char *to, int pitch, short const *coeffs, int const *q)
{
	unsigned char *below;
	unsigned int p01, p23, p45, p67;
	int temp[64];
	int *t;
	int dc0;
	int i;
	int e0, e1, e2, e3, d4, d5, d6, d7;
	int t0, t1, t2, t3, z10, z11, z12, z13, z5;

	t = temp;
	for (i = 8; i; i--) {
		dc0 = (coeffs[0] * q[0]) >> 11;
		if (!(short)(coeffs[8] | coeffs[16] | coeffs[24] | coeffs[32] | coeffs[40] | coeffs[48] | coeffs[56])) {
			int dc = dc0;
			t[0] = dc;
			t[8] = dc;
			t[16] = dc;
			t[24] = dc;
			t[32] = dc;
			t[40] = dc;
			t[48] = dc;
			t[56] = dc;
		} else {
			t0 = dc0;
			t1 = (coeffs[32] * q[32]) >> 11;
			t2 = (coeffs[16] * q[16]) >> 11;
			t3 = (coeffs[48] * q[48]) >> 11;
			e0 = t0 + t1;
			t0 = t0 - t1;
			t1 = t2 + t3;
			t2 = (((t2 - t3) * 2896) >> 11) - t1;
			e3 = e0 - t1;
			e0 = e0 + t1;
			e1 = t0 + t2;
			e2 = t0 - t2;

			t0 = (coeffs[8] * q[8]) >> 11;
			t1 = (coeffs[24] * q[24]) >> 11;
			t2 = (coeffs[40] * q[40]) >> 11;
			t3 = (coeffs[56] * q[56]) >> 11;
			z13 = t2 + t1;
			z10 = t2 - t1;
			z11 = t0 + t3;
			z12 = t0 - t3;
			d7 = z11 + z13;
			z5 = ((z10 + z12) * 3784) >> 11;
			d6 = ((z10 * -5352) >> 11) - d7 + z5;
			d5 = (((z11 - z13) * 2896) >> 11) - d6;
			d4 = ((z12 * 2217) >> 11) - z5 + d5;

			t[0] = e0 + d7;
			t[56] = e0 - d7;
			t[8] = e1 + d6;
			t[48] = e1 - d6;
			t[16] = e2 + d5;
			t[40] = e2 - d5;
			t[32] = e3 + d4;
			t[24] = e3 - d4;
		}
		coeffs++;
		q++;
		t++;
	}

	below = to + pitch;
	to += 8;
	t = temp;
	for (i = 8; i; i--) {
		t0 = t[0] + t[4];
		t1 = t[0] - t[4];
		t2 = t[2] + t[6];
		t3 = (((t[2] - t[6]) * 2896) >> 11) - t2;
		e0 = t0 + t2;
		e3 = t0 - t2;
		e1 = t1 + t3;
		e2 = t1 - t3;

		z13 = t[5] + t[3];
		z10 = t[5] - t[3];
		z11 = t[1] + t[7];
		z12 = t[1] - t[7];
		d7 = z11 + z13;
		z5 = ((z10 + z12) * 3784) >> 11;
		d6 = ((z10 * -5352) >> 11) - d7 + z5;
		d5 = (((z11 - z13) * 2896) >> 11) - d6;
		d4 = ((z12 * 2217) >> 11) - z5 + d5;

		p01 = (PIXEL(e0 + d7) & 0xff) | ((PIXEL(e1 + d6) & 0xff) << 16);
		p67 = (PIXEL(e1 - d6) & 0xff) | ((PIXEL(e0 - d7) & 0xff) << 16);
		p45 = (PIXEL(e3 + d4) & 0xff) | ((PIXEL(e2 - d5) & 0xff) << 16);
		p23 = (PIXEL(e2 + d5) & 0xff) | ((PIXEL(e3 - d4) & 0xff) << 16);
		p01 |= p01 << 8;
		p67 |= p67 << 8;
		p45 |= p45 << 8;
		p23 |= p23 << 8;
		*(unsigned int *)to = p45;
		*(unsigned int *)(below + 8) = p45;
		*(unsigned int *)(to - 8) = p01;
		*(unsigned int *)(to - 4) = p23;
		*(unsigned int *)(to + 4) = p67;
		*(unsigned int *)below = p01;
		*(unsigned int *)(below + 4) = p23;
		*(unsigned int *)(below + 12) = p67;
		t += 8;
		to += pitch * 2;
		below += pitch * 2;
	}
}

/* 0x4a770: the same as idct_put with the block of the picture before added; it uses the tables of the blocks of motion. Near: registers and the size of the frame differ. */
void __stdcall add_block(unsigned char *to, int pitch, short const *coeffs, int quantizer, unsigned char const *predicted)
{
	int const *q = idct_add_tables[quantizer];
	int temp[64];
	int *t;
	int dc0;
	int i;
	int e0, e1, e2, e3, d4, d5, d6, d7;
	int t0, t1, t2, t3, z10, z11, z12, z13, z5;

	t = temp;
	for (i = 8; i; i--) {
		dc0 = (coeffs[0] * q[0]) >> 11;
		if (!(short)(coeffs[8] | coeffs[16] | coeffs[24] | coeffs[32] | coeffs[40] | coeffs[48] | coeffs[56])) {
			int dc = dc0;
			t[0] = dc;
			t[8] = dc;
			t[16] = dc;
			t[24] = dc;
			t[32] = dc;
			t[40] = dc;
			t[48] = dc;
			t[56] = dc;
		} else {
			t0 = dc0;
			t1 = (coeffs[32] * q[32]) >> 11;
			t2 = (coeffs[16] * q[16]) >> 11;
			t3 = (coeffs[48] * q[48]) >> 11;
			e0 = t0 + t1;
			t0 = t0 - t1;
			t1 = t2 + t3;
			t2 = (((t2 - t3) * 2896) >> 11) - t1;
			e3 = e0 - t1;
			e0 = e0 + t1;
			e1 = t0 + t2;
			e2 = t0 - t2;

			t0 = (coeffs[8] * q[8]) >> 11;
			t1 = (coeffs[24] * q[24]) >> 11;
			t2 = (coeffs[40] * q[40]) >> 11;
			t3 = (coeffs[56] * q[56]) >> 11;
			z13 = t2 + t1;
			z10 = t2 - t1;
			z11 = t0 + t3;
			z12 = t0 - t3;
			d7 = z11 + z13;
			z5 = ((z10 + z12) * 3784) >> 11;
			d6 = ((z10 * -5352) >> 11) - d7 + z5;
			d5 = (((z11 - z13) * 2896) >> 11) - d6;
			d4 = ((z12 * 2217) >> 11) - z5 + d5;

			t[0] = e0 + d7;
			t[56] = e0 - d7;
			t[8] = e1 + d6;
			t[48] = e1 - d6;
			t[16] = e2 + d5;
			t[40] = e2 - d5;
			t[32] = e3 + d4;
			t[24] = e3 - d4;
		}
		coeffs++;
		q++;
		t++;
	}

	t = temp;
	for (i = 8; i; i--) {
		t0 = t[0] + t[4];
		t1 = t[0] - t[4];
		t2 = t[2] + t[6];
		t3 = (((t[2] - t[6]) * 2896) >> 11) - t2;
		e0 = t0 + t2;
		e3 = t0 - t2;
		e1 = t1 + t3;
		e2 = t1 - t3;

		z13 = t[5] + t[3];
		z10 = t[5] - t[3];
		z11 = t[1] + t[7];
		z12 = t[1] - t[7];
		d7 = z11 + z13;
		z5 = ((z10 + z12) * 3784) >> 11;
		d6 = ((z10 * -5352) >> 11) - d7 + z5;
		d5 = (((z11 - z13) * 2896) >> 11) - d6;
		d4 = ((z12 * 2217) >> 11) - z5 + d5;

		to[0] = (unsigned char)(PIXEL(e0 + d7) + predicted[0]);
		to[7] = (unsigned char)(PIXEL(e0 - d7) + predicted[7]);
		to[1] = (unsigned char)(PIXEL(e1 + d6) + predicted[1]);
		to[6] = (unsigned char)(PIXEL(e1 - d6) + predicted[6]);
		to[2] = (unsigned char)(PIXEL(e2 + d5) + predicted[2]);
		to[5] = (unsigned char)(PIXEL(e2 - d5) + predicted[5]);
		to[4] = (unsigned char)(PIXEL(e3 + d4) + predicted[4]);
		to[3] = (unsigned char)(PIXEL(e3 - d4) + predicted[3]);
		t += 8;
		to += pitch;
		predicted += 8;
	}
}
