#ifndef P3_ZLIB_H
#define P3_ZLIB_H
#include "p3_types.h"

struct z_inflate_state_t {  // member names after zlib
	const unsigned char *next_in;  // 0x0
	unsigned int avail_in;  // 0x4
	unsigned long hold;     // 0x8
	unsigned int bits;      // 0xc
	unsigned char *next_out;  // 0x10
	unsigned char *window;  // 0x14
	unsigned int avail_out; // 0x18
	int unk_1c;             // 0x1c
	int last;               // 0x20  bit 0: this is the last block
	unsigned int wbits;     // 0x24
	unsigned char method;   // 0x28
	int mode;               // 0x2c
	int block_mode;         // 0x30
};

enum {  // z_inflate_state_t::mode
	ZM_METHOD, ZM_FLAG, ZM_BLOCK_START, ZM_BLOCK, ZM_CHECK
};

P3_API int z_inflate(z_inflate_state_t *, unsigned long *);
P3_API int z_inflate_block(z_inflate_state_t *);
P3_API void z_inflate_block_init(z_inflate_state_t *);
P3_API void z_inflate_destroy(z_inflate_state_t *);
P3_API void z_inflate_global_init();
P3_API void z_inflate_global_shutdown();
P3_API void z_inflate_zlib_init(z_inflate_state_t *);
#endif
