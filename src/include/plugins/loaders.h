// loaders.dll: loaders of the engine's data files. All names are ours; the files are split by the string and data order.
#ifndef LOADERS_H
#define LOADERS_H

#include <stdlib.h>
#include <string.h>
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "p3/p3_memory.h"
#include "p3/p3_system.h"
#include "p3/p3_image.h"
#include "p3/if_ci.h"
#include "p3/if_message.h"
#include "p3/if_vfs.h"
#include "p3/if_rend.h"

// PROVEN by the registers of ld_plain_load and ld_shd_load; the name is ours.
inline int v_errno()
{
	return *v_errno_addr();
}

// Value of the least significant byte first.
inline unsigned short get_le16(const unsigned char *p)
{
	unsigned short v = p[1];
	v <<= 8;
	v += p[0];
	return v;
}

inline unsigned int get_le32(const unsigned char *p)
{
	unsigned int v = p[3];
	v <<= 8;
	v += p[2];
	v <<= 8;
	v += p[1];
	v <<= 8;
	v += p[0];
	return v;
}

// True if one side is more than `max' times as long as the other.
inline int bad_aspect(unsigned int x, unsigned int y, unsigned int max)
{
	if (x > y)
		return x / y > max;
	return y / x > max;
}

#define BAD_TEXTURE_SIZE(x, y, max) (((x) & ((x) - 1)) || ((y) & ((y) - 1)) || !(x) || !(y) || bad_aspect(x, y, max))

void loaders_lock();
void loaders_unlock();
void ld_destroy(c_item_t *item);

#define LOADER_DECL(kind) \
	extern c_item_ops ld_##kind##_ops; \
	void ld_##kind##_init(); \
	c_item_t *ld_##kind##_register(void *user, memory_manager *manager, const char *name)

LOADER_DECL(bmp);
LOADER_DECL(def);
LOADER_DECL(font);
LOADER_DECL(jpg);
LOADER_DECL(pcx);
LOADER_DECL(png);
LOADER_DECL(script);
LOADER_DECL(shd);
LOADER_DECL(tga);
LOADER_DECL(vtx);
LOADER_DECL(plain);

void ld_jpg_shutdown();

#endif
