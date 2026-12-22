// Vertex textures.
#include <errno.h>
#include "plugins/loaders.h"

void *ld_vtx_load(c_item_t *item);

c_item_ops ld_vtx_ops = { ld_vtx_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

struct vtx_header_t {  // size 0x14, names ours
	int unk_0;               // 0x0
	unsigned int width;      // 0x4
	unsigned int height;     // 0x8
	unsigned int mip_count;  // 0xc
	hbmp_type type;          // 0x10
};

void *ld_vtx_load(c_item_t *item)
{
	hbmp_t *image;
	struct _stat st;
	vtx_header_t header;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("can't load : %s (%s)", item->name, strerror(errno));
		image = (hbmp_t *)ci_alloc_mem(item, sizeof(hbmp_t) + 4);
		image->surface = image + 1;
		image->x_size = 1;
		image->y_size = 1;
		image->x_orig = 1;
		image->y_orig = 1;
		image->mip_count = 1;
		image->type = RGBA;
		image->flags = 0;
		image->t.ctrl = 0;
		image->next = 0;
		*(unsigned long *)image->surface = 0xffff00ff;
	} else {
		vfs_fstat(file, &st);
		unsigned int left = st.st_size;
		vfs_read(file, &header, sizeof(header));
		unsigned int full_mips = hbmp_mip_count(header.width, header.height);
		unsigned int size = hbmp_mem_size(header.width, header.height, full_mips, header.type);
		if (size < left - sizeof(header)) {
			error("<ld_vtx> bad things happen expected size != real size");
			vfs_close(file);
			return 0;
		}
		void *data = mm_alloc_mem(size);
		vfs_read(file, data, left - sizeof(header));
		vfs_close(file);
		hbmp_type type = rend_suggest_format(header.type);
		unsigned int mips = __min(hbmp_mip_count(header.width, header.height), hbmp_mip_count(rend_max_texture_size()));
		unsigned int shift = full_mips - mips;
		unsigned int width = __max(1, header.width >> shift);
		unsigned int height = __max(1, header.height >> shift);
		if (mips != header.mip_count && width > 1 && height > 1)
			hbmp_build_mips(data, header.type, header.width, header.height);
		image = (hbmp_t *)ci_alloc_mem(item, hbmp_mem_size(width, height, mips, type) + sizeof(hbmp_t));
		image->type = type;
		image->x_size = width;
		image->y_size = height;
		image->mip_count = mips;
		image->x_orig = header.width;
		image->y_orig = header.height;
		image->next = 0;
		image->t.ctrl = 0;
		image->flags = 0;
		hbmp_convert(image->surface, data, type, header.type, header.width, header.height, full_mips, mips);
		mm_free_mem(data);
	}
	item->flags |= CIF_MEM_VALID;
	ci_mlru_add(item);
	return image;
}

void ld_vtx_init()
{
	ld_vtx_ops.hw_load = rend_hw_load;
	ld_vtx_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_vtx_ops);
}

c_item_t *ld_vtx_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "vtx")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_vtx_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
