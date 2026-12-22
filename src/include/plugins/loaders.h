// loaders.dll: loaders of the engine's data files. All names are ours; the files are split by the string and data order.
#ifndef LOADERS_H
#define LOADERS_H

#include <string.h>
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "p3/p3_memory.h"
#include "p3/p3_system.h"
#include "p3/if_ci.h"
#include "p3/if_message.h"
#include "p3/if_vfs.h"
#include "p3/if_rend.h"

// PROVEN by the registers of ld_plain_load and ld_shd_load; the name is ours.
inline int v_errno()
{
	return *v_errno_addr();
}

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
