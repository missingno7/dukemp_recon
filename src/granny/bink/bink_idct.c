/* granny.dll 0x4a2a0, 0x4a2d0: coefficients of the video decompression to pixels. All names are ours. */
extern int const idct_tables[][64];        /* 0x60fc8 */

void idct_put(unsigned char *to, int pitch, short const *coeffs, int const *q);           /* 0x49ee0, near/bink/bink_idct.c */
void idct_put_scaled(unsigned char *to, int pitch, short const *coeffs, int const *q);    /* 0x4a300 */

/* 0x4a2a0, 0x4a2d0: coefficients to pixels with the table of one of the 16 quantizers */
void __stdcall put_block(unsigned char *to, int pitch, short const *coeffs, int quantizer)
{
	idct_put(to, pitch, coeffs, idct_tables[quantizer]);
}

void __stdcall put_scaled_block(unsigned char *to, int pitch, short const *coeffs, int quantizer)
{
	idct_put_scaled(to, pitch, coeffs, idct_tables[quantizer]);
}
