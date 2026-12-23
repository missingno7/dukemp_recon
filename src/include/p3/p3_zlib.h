#ifndef P3_ZLIB_H
#define P3_ZLIB_H
#include "p3_types.h"

struct z_huft_t {  // inflate_huft of zlib
	union {
		struct {
			unsigned char Exop;  // number of extra bits or operation
			unsigned char Bits;  // number of bits in this code or subcode
		} what;
		unsigned int pad;
	} word;
	unsigned int base;  // literal, length base, distance base, or table offset
};

struct z_inflate_state_t {  // member names after zlib
	const unsigned char *next_in;  // 0x0
	unsigned int avail_in;  // 0x4
	unsigned long hold;     // 0x8
	unsigned int bits;      // 0xc
	unsigned char *next_out;  // 0x10
	unsigned char *window;  // 0x14
	unsigned int avail_out; // 0x18
	int unk_1c;             // 0x1c
	unsigned int last : 1;  // 0x20  this is the last block
	unsigned int wbits;     // 0x24
	unsigned char method;   // 0x28
	int mode;               // 0x2c
	unsigned int block_mode;  // 0x30
	unsigned int type : 2;  // 0x34  kind of the block
	union {
		unsigned int left;  // 0x38  stored block: bytes left to copy
		unsigned int table; // 0x38  numbers of codes (14 bits)
	};
	unsigned int *blens;    // 0x3c  code lengths
	unsigned int index;     // 0x40  into blens or border
	unsigned int bb;        // 0x44  depth of the tree of the code lengths
	z_huft_t *tb;           // 0x48  tree of the code lengths
	int unk_4c[3];          // 0x4c
	z_huft_t *hufts;        // 0x58  memory for the trees
	int code_mode;          // 0x5c
	unsigned int lbits;     // 0x60
	unsigned int dbits;     // 0x64
	z_huft_t *ltree;        // 0x68
	z_huft_t *dtree;        // 0x6c
	unsigned int need;      // 0x70  bits needed
	z_huft_t *tree;         // 0x74
	unsigned int lit;       // 0x78
	unsigned int len;       // 0x7c
	unsigned int get;       // 0x80  bits to get for extra
	unsigned int dist;      // 0x84
	int unk_88[2];          // 0x88
};

enum {  // z_inflate_state_t::mode
	ZM_METHOD, ZM_FLAG, ZM_BLOCK_START, ZM_BLOCK, ZM_CHECK, ZM_RAW
};

enum {  // z_inflate_state_t::block_mode; 1-4 are the kinds of the block plus one
	ZB_TYPE, ZB_LENS, ZB_FIXED, ZB_DYNAMIC, ZB_BAD, ZB_STORED, ZB_TABLE, ZB_BTREE, ZB_DTREE, ZB_FIXED_CODES, ZB_CODES, ZB_DONE
};

enum {  // z_inflate_state_t::code_mode
	ZC_START, ZC_LEN, ZC_LENEXT, ZC_DIST, ZC_DISTEXT, ZC_COPY, ZC_LIT, ZC_END, ZC_BADCODE
};

P3_API int z_inflate(z_inflate_state_t *, unsigned long *);
P3_API int z_inflate_block(z_inflate_state_t *);
P3_API void z_inflate_block_init(z_inflate_state_t *);
P3_API void z_inflate_destroy(z_inflate_state_t *);
P3_API void z_inflate_global_init();
P3_API void z_inflate_global_shutdown();
P3_API void z_inflate_zlib_init(z_inflate_state_t *);
#endif
