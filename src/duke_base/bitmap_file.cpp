// Writes a picture as a .bmp file (0xc5e60). File name and names are ours.
#include "game/menu_command.h"
#include <windows.h>
#include "game/game.h"
#include "game/api.h"
#include "p3/p3_render.h"
#include "game/game.h"

bool write_bmp(void *file, const hbmp_t *bmp)
{
	if (bmp->type == RGB) {
		BITMAPFILEHEADER header;
		BITMAPINFO info;
		memset(&header, 0, sizeof(header));
		memset(&info, 0, sizeof(info));
		int pitch = (bmp->x_size * 3 + 3) & ~3;
		int size = bmp->y_size * pitch;
		header.bfType = 0x4d42;
		header.bfSize = size + sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
		header.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
		info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		info.bmiHeader.biWidth = bmp->x_size;
		info.bmiHeader.biHeight = bmp->y_size;
		info.bmiHeader.biBitCount = 24;
		info.bmiHeader.biPlanes = 1;
		vfs_write(file, &header, sizeof(BITMAPFILEHEADER));
		vfs_write(file, &info, sizeof(BITMAPINFOHEADER));
		unsigned char *pixels = (unsigned char *)mem_sys_alloc(size);
		if (pixels) {
			for (int y = 0; y < bmp->y_size; y++) {
				unsigned char *to = pixels + pitch * y;
				const unsigned char *from = (const unsigned char *)bmp->surface + size - pitch * (y + 1);
				for (int x = 0; x < bmp->x_size; x++) {
					to[0] = from[2];
					to[1] = from[1];
					to[2] = from[0];
					from += 3;
					to += 3;
				}
			}
			vfs_write(file, pixels, size);
			mem_sys_free(pixels);
			return true;
		}
	}
	return false;
}
