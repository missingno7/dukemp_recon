// Windows bitmaps.
#include "plugins/loaders.h"

void *ld_bmp_load(c_item_t *item);

c_item_ops ld_bmp_ops = { ld_bmp_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

void ld_bmp_unpack(unsigned char *dst, unsigned int width, unsigned int height, const unsigned char *src);
void ld_bmp_unpack_rle(unsigned char *dst, unsigned int width, unsigned int height, const unsigned char *src);

// Loads a bitmap, turns it upside down and converts it to the format the renderer wants.
void *ld_bmp_load(c_item_t *item)
{
	hbmp_t *image;
	struct _stat st;
	unsigned char *data, *src, *pixels, *rgb, *flipped;
	unsigned int size, width, height, offset, compression, colors, left, mips, pitch, image_size, k;
	unsigned short bits;
	hbmp_type type, format;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("<bmp> can't load : %s (%s)", item->name, v_strerror(*v_errno_addr()));
		goto failed;
	}
	type = RGB;
	vfs_fstat(file, &st);
	size = st.st_size;
	data = (unsigned char *)mm_alloc_mem(size);
	vfs_read(file, data, size);
	vfs_close(file);
	if (get_le16(data) != 0x4d42) {
		mm_free_mem(data);
		error("<bmp> %s bad file header", item->name);
		goto failed;
	}
	width = get_le32(data + 0x12);
	height = get_le32(data + 0x16);
	if (BAD_TEXTURE_SIZE(width, height, 8)) {
		mm_free_mem(data);
		error("<bmp> %s bad size [ %d x %d ]", item->name, width, height);
		goto failed;
	}
	offset = get_le32(data + 0xa);
	bits = get_le16(data + 0x1c);
	colors = get_le32(data + 0x2e);
	compression = get_le32(data + 0x1e);
	left = size - offset;
	if (bits == 8) {
		unsigned int palette_size = colors ? colors * 4 : 1024;
		src = (unsigned char *)mm_alloc_mem(left + 1024);
		memcpy(src, data + 0x36, palette_size);
		pixels = data + offset;
		memcpy(src + 1024, pixels, left);
	} else {
		pixels = data + offset;
		src = pixels;
		type = bits == 16 ? PACKED_5551 : BGR;
	}
	rgb = (unsigned char *)mm_alloc_mem(hbmp_mem_size(width, height, 1, RGB));
	if (bits == 8 && compression == 1)
		ld_bmp_unpack_rle(rgb, width, height, src);
	else if (bits == 8 && compression == 0)
		ld_bmp_unpack(rgb, width, height, src);
	else
		hbmp_convert(rgb, src, RGB, type, width, height, 1, 1);
	image_size = height * width * 3;
	pitch = width * 3;
	if (src != pixels)
		mm_free_mem(src);
	mips = hbmp_mip_count(width, height);
	flipped = (unsigned char *)mm_alloc_mem(hbmp_mem_size(width, height, mips, RGB));
	for (k = 0; k < height; k++)
		memcpy(flipped + k * pitch, rgb + image_size - (k + 1) * pitch, pitch);
	mm_free_mem(rgb);
	format = rend_suggest_format(RGB);
	image = (hbmp_t *)ci_alloc_mem(item, hbmp_mem_size(width, height, 1, format) + sizeof(hbmp_t));
	image->surface = image + 1;
	image->x_size = width;
	image->y_size = height;
	image->x_orig = width;
	image->y_orig = height;
	image->mip_count = 1;
	image->type = format;
	image->next = 0;
	image->flags = 0;
	image->t.ctrl = 0;
	hbmp_convert(image->surface, flipped, format, RGB, width, height, 1, 1);
	mm_free_mem(flipped);
	mm_free_mem(data);
	goto done;
failed:
	image = (hbmp_t *)ci_alloc_mem(item, sizeof(hbmp_t) + 4);
	image->surface = image + 1;
	image->x_size = 1;
	image->y_size = 1;
	image->x_orig = 1;
	image->y_orig = 1;
	image->flags = 0;
	image->mip_count = 1;
	image->type = RGBA;
	*(unsigned long *)image->surface = 0xffff00ff;
done:
	item->flags |= CIF_MEM_VALID;
	ci_mlru_add(item);
	return image;
}


// Decodes a run length encoded 8 bit image; the palette is in front of the data.
void ld_bmp_unpack(unsigned char *dst, unsigned int width, unsigned int height, const unsigned char *src)
{
	const unsigned char *palette = src;
	unsigned int count = width * height;
	src += 1024;
	while (count--) {
		unsigned int color = *src * 4;
		dst[0] = palette[color + 2];
		dst[1] = palette[color + 1];
		dst[2] = palette[color];
		src++;
		dst += 3;
	}
}

void ld_bmp_init()
{
	ld_bmp_ops.hw_load = rend_hw_load;
	ld_bmp_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_bmp_ops);
}

c_item_t *ld_bmp_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "bmp")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_bmp_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}

void ld_bmp_unpack_rle(unsigned char *dst, unsigned int width, unsigned int height, const unsigned char *src)
{
	const unsigned char *palette = src;
	unsigned int left = width * height;
	unsigned int row = width * 3;
	src += 1024;
	while (left > 0) {
		unsigned int count = *src++;
		unsigned int code = *src++;
		if (count > 0) {
			left -= count;
			unsigned int k = count;
			do {
				dst[0] = palette[code * 4 + 2];
				dst[1] = palette[code * 4 + 1];
				dst[2] = palette[code * 4];
				dst += 3;
			} while (--k);
		} else if (code == 0) {
			unsigned int rest = left % width;
			dst += rest * 3;
		} else if (code == 1) {
			break;
		} else if (code == 2) {
			dst += (row + 3) * src[0];
			src += 2;
		} else {
			unsigned int odd = code & 1;
			left -= code;
			unsigned int k = code;
			do {
				unsigned int color = *src * 4;
				dst[0] = palette[color + 2];
				dst[1] = palette[color + 1];
				dst[2] = palette[color];
				src++;
				dst += 3;
			} while (--k);
			if (odd)
				src++;
		}
	}
}
