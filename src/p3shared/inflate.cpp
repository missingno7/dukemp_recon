// Decompression of zlib streams (0x2e3e0-0x2f6ab): only the outer state machine so far. File name: ours; states and members are named after zlib.
#define P3_API __declspec(dllexport)
#include <errno.h>
#include "p3/p3_zlib.h"
#include "p3/p3_containers.h"

#define NEEDBITS(n) \
	while (z->bits < (n)) { \
		if (z->avail_in == 0) \
			return -EAGAIN; \
		z->hold += *z->next_in++ << z->bits; \
		z->avail_in--; \
		z->bits += 8; \
	}
#define DUMPBITS(n) { \
	z->bits -= (n); \
	z->hold >>= (n); \
}
// Failure with a message or check that is compiled out: the alignment of the common exit is left. Name ours.
#define Z_FAIL(err) { LIST_CHECK(); return (err); }

inline unsigned long get_be32(const unsigned char *p)  // name ours
{
	unsigned long v = p[0];
	v = (v << 8) + p[1];
	v = (v << 8) + p[2];
	v = (v << 8) + p[3];
	return v;
}

int z_inflate(z_inflate_state_t *z, unsigned long *adler)
{
	int err;

	for (;;) {
		switch (z->mode) {
		case ZM_METHOD:
			NEEDBITS(8)
			z->method = (unsigned char)z->hold;
			if ((z->method & 15) != 8 || ((z->hold >> 4) & 15) + 8 > z->wbits)
				Z_FAIL(-EINVAL);
			DUMPBITS(8)
			z->mode = ZM_FLAG;
		case ZM_FLAG:
			NEEDBITS(8)
			if (((z->method << 8) + (unsigned char)z->hold) % 31)
				Z_FAIL(-EINVAL);
			if (z->hold & 0x20)
				Z_FAIL(-EINVAL);
			DUMPBITS(8)
			z->mode = ZM_BLOCK_START;
		case ZM_BLOCK_START:
			z->block_mode = 0;
			z->mode = ZM_BLOCK;
		case ZM_BLOCK:
			err = z_inflate_block(z);
			if (err)
				return err;
			if (!(z->last & 1)) {
				z->mode = ZM_BLOCK_START;
				break;
			}
			z->mode = ZM_CHECK;
		case ZM_CHECK:
			z->hold >>= z->bits & 7;  // to the next byte boundary
			z->bits &= ~7;
			if (z->avail_in < 4)
				return -EAGAIN;
			*adler = get_be32(z->next_in);
			z->next_in += 4;
			z->avail_in -= 4;
		default:
			LIST_CHECK();
			return 0;
		}
	}
}
