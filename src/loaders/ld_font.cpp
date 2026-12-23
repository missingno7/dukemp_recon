// Fonts: shaders and glyph rectangles.
#include <math.h>
#include <errno.h>
#include <new.h>
#include <sys/stat.h>
#include "p3/p3_math.h"
#include "p3/p3_defs.h"
#include "p3/p3_render.h"
#include "plugins/loaders.h"

struct kern_t {  // size 0x2
	char code;
	char offset;
};

struct glyph_t {  // size 0x20
	rect_t rect;           // 0x0
	int width;             // 0x10
	int height;            // 0x14
	kern_t *kern_first;    // 0x18
	kern_t *kern_last;     // 0x1c
};

struct font_t {  // size 0x2874, layout of font_data_t
	float unk_0[2];        // 0x0
	void *unk_8[4];        // 0x8
	c_item_t *shaders[16]; // 0x18
	glyph_t glyphs[256];   // 0x58
	kern_t kerns[1024];    // 0x2058
	int kern_count;        // 0x2858
	int unk_285c;          // 0x285c
	int shader_count;      // 0x2860
	void *unk_2864;          // 0x2864
	float width;           // 0x2868
	float height;          // 0x286c
	char default_kern;     // 0x2870
};

void *ld_font_load(c_item_t *item);
void ld_font_free(c_item_t *item);

c_item_ops ld_font_ops = { ld_font_load, ld_font_free, 0, 0, 0, ld_destroy, -1, -1 };

static int font_user_type = 2;

int ld_font_char_code(const char *text);
void ld_font_read_kern(const char *line, font_t *font);
void ld_font_read_glyph(const char *line, glyph_t *glyph);
void ld_font_auto_index(int width, int height, glyph_t *glyphs);

// Our names: the (float) round trip of the original shows inline functions that return float.
static inline float rect_width(const rect_t &r) { return (float)fabs(r.l - r.r); }
static inline float rect_height(const rect_t &r) { return (float)fabs(r.b - r.t); }

void *ld_font_load(c_item_t *item)
{
	text_parser_t parser;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("can't load : %s (%s)", item->name, strerror(errno));
		return 0;
	}
	struct _stat status;
	vfs_fstat(file, &status);
	unsigned long size = status.st_size;
	char *buffer = (char *)mm_alloc_mem(size);
	vfs_read(file, buffer, size);
	vfs_close(file);
	font_t *font = (font_t *)ci_alloc_mem(item, sizeof(font_t));
	new (font) font_data_t;
	parser.set_buffer(buffer, size);
	char line[256];
	arg_t arg;
	while (!parser.finished_reading()) {
		if (!parser.read_line(line, 256))
			continue;
		arg.separate(line, ':', -1, true, false);
		if (arg.argc <= 1)
			continue;
		if (!strnicmp(arg.argv[0], "image", 5))
			font->shaders[font->shader_count++] = mm_precache(arg.argv[1]);
		if (!strnicmp(arg.argv[0], "width", 5))
			font->width = v_atof(arg.argv[1]);
		if (!strnicmp(arg.argv[0], "height", 6))
			font->height = v_atof(arg.argv[1]);
		if (!strnicmp(arg.argv[0], "defkern", 7))
			font->default_kern = v_atoi(arg.argv[1]);
		if (!strnicmp(arg.argv[0], "kern", 4))
			ld_font_read_kern(line, font);
		else if (!strnicmp(arg.argv[0], "autoindex", 9)) {
			arg.separate(arg.argv[1], ',', -1, true, false);
			int size[2];
			size[0] = v_atoi(arg.argv[0]);
			size[1] = v_atoi(arg.argv[1]);
			ld_font_auto_index(size[0], size[1], font->glyphs);
		} else
			ld_font_read_glyph(line, &font->glyphs[ld_font_char_code(line)]);
	}
	if (!font->shader_count)
		font->shaders[font->shader_count++] = mm_precache(arg.argv[1]);
	int width, height;
	((shader_t *)ci_get_mem_nofail(font->shaders[0]))->layer_sizes(&width, &height);
	for (int k = 0; k < 256; k++) {
		font->glyphs[k].width = (int)rect_width(font->glyphs[k].rect);
		font->glyphs[k].height = (int)rect_height(font->glyphs[k].rect);
		font->glyphs[k].rect.l /= (float)width;
		font->glyphs[k].rect.t /= (float)height;
		font->glyphs[k].rect.r /= (float)width;
		font->glyphs[k].rect.b /= (float)height;
	}
	((font_data_t *)font)->select_shader(0);
	mm_free_mem(buffer);
	item->flags |= 8;
	ci_mlru_add(item);
	return font;
}

int ld_font_char_code(const char *text)
{
	arg_t arg;
	arg.separate(text, ':', -1, true, false);
	if (arg.argv[0][0] == '$') {
		if (arg.argv[0][1] == '$')
			return '$';
		return v_atoi(arg.argv[0] + 1);
	}
	return (unsigned char)arg.argv[0][0];
}

void ld_font_read_kern(const char *line, font_t *font)
{
	arg_t arg;
	arg.separate(line, ':', -1, true, false);
	arg.separate(arg.argv[1], ',', -1, true, false);
	glyph_t *glyph = &font->glyphs[ld_font_char_code(arg.argv[0])];
	if (arg.argc == 3) {
		if (font->kern_count < 1024) {
			if (!glyph->kern_first)
				glyph->kern_first = &font->kerns[font->kern_count];
			if (glyph->kern_last && glyph->kern_last + 1 != &font->kerns[font->kern_count]) {
				message("<font> kerning info in mixed order");
				return;
			}
			font->kerns[font->kern_count].code = ld_font_char_code(arg.argv[1]);
			font->kerns[font->kern_count].offset = v_atoi(arg.argv[2]);
			glyph->kern_last = &font->kerns[font->kern_count];
			font->kern_count++;
		} else
			message("<font> kerning table too small");
	}
}

void ld_font_read_glyph(const char *line, glyph_t *glyph)
{
	arg_t arg;
	arg.separate(line, ':', -1, true, false);
	arg.separate(arg.argv[1], ',', -1, true, false);
	if (arg.argc == 4) {
		glyph->rect.l = v_atof(arg.argv[0]);
		glyph->rect.t = v_atof(arg.argv[1]);
		glyph->rect.r = v_atof(arg.argv[2]);
		glyph->rect.b = v_atof(arg.argv[3]);
	}
}

void ld_font_auto_index(int width, int height, glyph_t *glyphs)
{
	int x = 0;
	int y = 0;
	for (int k = 0; k < 256; k++) {
		glyphs[k].rect.l = x;
		glyphs[k].rect.t = y;
		glyphs[k].rect.r = x + width;
		glyphs[k].rect.b = y + height;
		x += width;
		if (x >= width * 16) {
			x = 0;
			y += height;
		}
	}
}

void ld_font_free(c_item_t *item)
{
	ci_get_mem(item);
	((font_data_t *)item->mem_data)->~font_data_t();
	ci_mlru_remove(item);
	item->flags &= ~8;
	ci_free_mem(item);
}

void ld_font_init()
{
	ci_makeup_ops(&ld_font_ops);
}

c_item_t *ld_font_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "font")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_font_ops;
		item->manager = manager;
		item->user_p = &font_user_type;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
