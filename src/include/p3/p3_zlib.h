#ifndef P3_ZLIB_H
#define P3_ZLIB_H
#include "p3_types.h"

P3_API int z_inflate(z_inflate_state_t *, unsigned long *);
P3_API int z_inflate_block(z_inflate_state_t *);
P3_API void z_inflate_block_init(z_inflate_state_t *);
P3_API void z_inflate_destroy(z_inflate_state_t *);
P3_API void z_inflate_global_init();
P3_API void z_inflate_global_shutdown();
P3_API void z_inflate_zlib_init(z_inflate_state_t *);
#endif
