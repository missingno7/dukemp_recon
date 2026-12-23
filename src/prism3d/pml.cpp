// Text with markup: <font>, <align>, <img> and so on. The items of a text are collected in a buffer and drawn together. Also the
// transformation for windows inside the world. Addresses 0x15a00-0x19710. File name and names of what is not exported: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <math.h>
#include <string.h>
#include "prism3d/pml.h"
#include "prism3d/new.h"
#include "prism3d/rend.h"
#include "p3/p3_containers.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include "plugins/p3_inl.h"

P3_EXPORT const char *lcl_translate(const char *text, int, int);

#define PML_MIN(a, b) ((a) < (b) ? (a) : (b))
#define PML_MAX(a, b) ((a) > (b) ? (a) : (b))
#define PML_COPY(dst, src) (*v_stpncpy(dst, src, sizeof(dst) - 1) = 0)
#define PML_DEPTH 16
#define PML_FONTS 64

enum { PML_FONT = 0, PML_ALIGN = 1, PML_SCISSOR = 3 };                     // stacks
enum { ALIGN_LEFT = 0, ALIGN_CENTER = 1, ALIGN_RIGHT = 2 };                // horizontal
enum { ALIGN_MIDDLE = 4, ALIGN_TOP = 8, ALIGN_BOTTOM = 16 };               // vertical
enum { IMG_STRETCH_X = 1, IMG_STRETCH_Y = 2, IMG_REPEAT_X = 4, IMG_REPEAT_Y = 8 };
enum { ITEM_REPEAT_X = 2, ITEM_REPEAT_Y = 4, ITEM_HIDDEN = 8, ITEM_BLANK = 16 };
enum { USER_SHADER = 1, USER_FONT = 2 };                                   // first word of c_item_t::user_p

struct pml_font_t {  // state of <font>; size 0x58
	float xscale;        // 0x0
	float yscale;        // 0x4
	float spacing;       // 0x8
	bool blanks;         // 0xc  blanks fill the spacing
	int type;            // 0x10
	char face[64];       // 0x14
	unsigned short hash;  // 0x54
};

struct pml_align_t {  // state of <align>; size 0x10
	int h;               // 0x0
	int v;               // 0x4
	char *start;         // 0x8  in the buffer
	int count;           // 0xc  items of the current line
};

struct pml_scissor_t {  // size 0x14
	rect_t rect;         // 0x0
	bool on;             // 0x10
};

struct pml_res_t {  // font or shader in use; size 0x48
	char name[64];       // 0x0
	unsigned short hash;  // 0x40
	c_item_t *item;      // 0x44
};

static pml_scissor_t scissor;
static pml_align_t pml_align_list[PML_DEPTH];
static int cur_stack_count[4];
static rect_t image_coords;
static float cur_line_low;         // lower edge of the current line
static float pml_screen_w;
static float cur_saved_y;
static char img_file[64];
static pml_align_t alignment;
static rect_t pml_out_rect;
static pml_font_t cur_font_state;
static float pml_prev_x;
static pml_buffer_t *buffer;
static float pml_y_scale;          // height of a pixel
static float xunit;
static float pml_pen_y;
static float pml_pen_x;
static float ref_height;
static pml_scissor_t scissor_states[PML_DEPTH];
static pml_font_t pml_fonts[PML_DEPTH];
static int img_flags = 0;
static bool img_pending = false;
static bool verbatim = false;
static bool in_3d = false;
static r_pool_t *pool = 0;
static bool localized = false;
static bmem_manager pml_resources_mm;
vdatalist_t ui_item_list;

static unsigned long color = 0xffffffff;
static unsigned long img_color = 0xffffffff;

void pop(int what)
{
	if (cur_stack_count[what]) {
		int depth = cur_stack_count[what] - 1;
		cur_stack_count[what] = depth;
		switch (what) {
		case PML_SCISSOR:
			scissor = scissor_states[depth];
			break;
		case PML_ALIGN:
			alignment = pml_align_list[depth];
			break;
		case PML_FONT:
			cur_font_state = pml_fonts[depth];
			break;
		}
	}
}

void push(int what)
{
	if (cur_stack_count[what] < PML_DEPTH) {
		switch (what) {
		case PML_SCISSOR:
			scissor_states[cur_stack_count[PML_SCISSOR]] = scissor;
			scissor.on = false;
			break;
		case PML_ALIGN:
			pml_align_list[cur_stack_count[PML_ALIGN]] = alignment;
			alignment.count = 0;
			alignment.start = 0;
			break;
		case PML_FONT:
			pml_fonts[cur_stack_count[PML_FONT]] = cur_font_state;
			break;
		}
		cur_stack_count[what]++;
	}
}

void pml_init()
{
	buffer = new pml_buffer_t(0x20000);
	buffer->reset();
	pml_screen_w = 640.0f;
	ref_height = 480.0f;
	pml_pen_x = -1.0f;
	pml_pen_y = 1.0f;
	ui_item_list.init_mm(sizeof(pml_res_t), 64, &pml_resources_mm);
	scissor.on = false;
	pml_reset();
}

void pml_shutdown()
{
	vdatalist_t::node_t *n;

	while ((n = ui_item_list.get_first()) != 0) {
		ci_dec_refs(((pml_res_t *)vdatalist_t::get_data(n))->item);
		ui_item_list.remove_first();
	}
	delete buffer;
	buffer = 0;
}

static unsigned short hash_name(const char *name);

c_item_t *get_resource(const char *name, unsigned short hash)
{
	vdatalist_t::node_t *n;
	pml_res_t *r;

	if (!hash)
		hash = hash_name(name);
	for (n = ui_item_list.get_first(); n; n = ui_item_list.get_next(n)) {
		r = (pml_res_t *)vdatalist_t::get_data(n);
		if (r->hash == hash && !_stricmp(r->name, name))
			break;
	}
	if (!n) {
		if (ui_item_list.get_count() == PML_FONTS) {
			pml_res_t *first = (pml_res_t *)vdatalist_t::get_data(ui_item_list.get_first());
			if (first->item->size && *(int *)first->item->user_p == USER_FONT) {
				font_data_t *f = (font_data_t *)ci_get_mem_fix(first->item);
				if (f) {
					f->flush();
					ci_unfix(first->item);
				}
			}
			ci_dec_refs(first->item);
			ui_item_list.remove_first();
		}
		r = (pml_res_t *)vdatalist_t::get_data(ui_item_list.append());
		PML_COPY(r->name, name);
		r->hash = hash;
		r->item = mm_precache(r->name);
		return r->item;
	}
	return r->item;
}

#define CRC_BIT(crc) if ((crc) & 0x8000) crc = ((crc) << 1) ^ 0x1021; else crc <<= 1

static unsigned short hash_name(const char *name)
{
	unsigned int crc = 0;

	while (*name) {
		crc ^= *name++ << 8;
		CRC_BIT(crc);
		CRC_BIT(crc);
		CRC_BIT(crc);
		CRC_BIT(crc);
		CRC_BIT(crc);
		CRC_BIT(crc);
		CRC_BIT(crc);
		CRC_BIT(crc);
	}
	return crc;
}

// Moves the items of the finished line to the middle or to the right.
void align_line()
{
	float shift;
	int i;

	if (!alignment.count)
		return;
	if (alignment.h & ALIGN_CENTER)
		shift = (1.0f - pml_pen_x) / 2.0f;
	else if (alignment.h & ALIGN_RIGHT)
		shift = 1.0f - pml_pen_x;
	else
		return;
	if (shift == 0.0f)
		return;
	if (alignment.count < 0) {
		alignment.count = 0;
		return;
	}
	for (i = alignment.count; i; i--)
		buffer->unget();
	while (alignment.count) {
		pml_item_t *item = buffer->get();
		item->bounds.l += shift;
		item->bounds.r += shift;
		alignment.count--;
	}
}

// Moves everything since <align> down.
void align_block()
{
	if (!alignment.start || cur_line_low <= -1.0f)
		return;
	if (alignment.v & (ALIGN_MIDDLE | ALIGN_BOTTOM)) {
		float shift = 0.0f;
		int count = 0;
		while (buffer->position > alignment.start) {
			buffer->unget();
			count++;
		}
		if (alignment.v & ALIGN_BOTTOM)
			shift = cur_line_low + 1.0f;
		else if (alignment.v & ALIGN_MIDDLE)
			shift = (cur_line_low + 1.0f) / 2.0f;
		for (; count; count--) {
			pml_item_t *item = buffer->get();
			item->bounds.t -= shift;
			item->bounds.b -= shift;
			float bottom = item->bounds.b;
			pml_pen_y = PML_MIN(pml_pen_y, bottom);
		}
		cur_line_low = PML_MIN(cur_line_low, pml_pen_y);
		alignment.start = buffer->position;
	}
}

P3_EXPORT void pml_set_ref(float width, float height)
{
	pml_screen_w = width;
	ref_height = height;
}

P3_EXPORT void pml_set_bounds(const rect_t *r)
{
	float width = (r->r - r->l) * pml_screen_w * 0.5f;
	float height = (r->t - r->b) * ref_height * 0.5f;

	pml_out_rect = *r;
	xunit = 2.0f / width;
	pml_y_scale = 2.0f / height;
	pml_reset();
}

P3_EXPORT void pml_scissor(const rect_t *r)
{
	push(PML_SCISSOR);
	scissor.rect = *r;
	scissor.on = in_3d || r->l > -1.0f || r->r < 1.0f || r->b > -1.0f || r->t < 1.0f;
}

P3_EXPORT void pml_scissor_pop()
{
	pop(PML_SCISSOR);
}

static unsigned long escape_color(char c);

// Executes the tag at s. Returns what follows it, s when it is no tag, null at the end of the text.
// Not static: only then the first instructions of pml_render are those of the original.
const char *parse_tag(const char *s, bool *in_word)
{
	arg_t args, sub;
	char tmp[16];
	const char *end;
	float value;
	int i;

	if (!verbatim && *s == '\\') {
		const char *next = s + 1;
		if (*next != '\\') {
			color = escape_color(*next);
			return s + 2;
		}
		return next;
	}
	end = strchr(s, '>');
	if (s == end || !end)
		return 0;
	args.separate(s + 1, ' ', end - s - 1, true, false);
	if (!args.argc)
		return s;
	if (verbatim) {
		if (!_stricmp(args.argv[0], "/verbatim")) {
			verbatim = false;
			return end + 1;
		}
		return s;
	}
	if (!_stricmp(args.argv[0], "font")) {
		push(PML_FONT);
		for (i = 1; i < args.argc; i++) {
			sub.separate(args.argv[i], '=', -1, true, false);
			if (!_stricmp(sub.argv[0], "face") && sub.argc >= 2) {
				v_snprintf(cur_font_state.face, sizeof(cur_font_state.face), "fonts/%s", sub.argv[1]);
				cur_font_state.face[sizeof(cur_font_state.face) - 1] = 0;
				cur_font_state.hash = hash_name(cur_font_state.face);
				if (!get_resource(cur_font_state.face, cur_font_state.hash)) {
					PML_COPY(cur_font_state.face, "fonts/default.font");
					cur_font_state.hash = hash_name(cur_font_state.face);
				}
				cur_font_state.type = 0;
			} else if (!_stricmp(sub.argv[0], "type") && sub.argc >= 2)
				cur_font_state.type = v_atoi(sub.argv[1]);
			else if (!_stricmp(sub.argv[0], "xscale") && sub.argc >= 2)
				cur_font_state.xscale = v_atof(sub.argv[1]);
			else if (!_stricmp(sub.argv[0], "yscale") && sub.argc >= 2)
				cur_font_state.yscale = v_atof(sub.argv[1]);
			else if (!_stricmp(sub.argv[0], "spacing") && sub.argc >= 2)
				cur_font_state.spacing = v_atof(sub.argv[1]) * xunit;
			else if (!_stricmp(sub.argv[0], "blanks") && sub.argc >= 2) {
				if (!_stricmp(sub.argv[1], "true"))
					cur_font_state.blanks = true;
			}
		}
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "/font")) {
		pop(PML_FONT);
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "center")) {
		push(PML_ALIGN);
		alignment.h = ALIGN_CENTER;
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "/center")) {
		align_line();
		pop(PML_ALIGN);
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "right")) {
		push(PML_ALIGN);
		alignment.h = ALIGN_RIGHT;
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "/right")) {
		align_line();
		pop(PML_ALIGN);
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "align")) {
		push(PML_ALIGN);
		for (i = 1; i < args.argc; i++) {
			sub.separate(args.argv[i], '=', -1, true, false);
			if (!_stricmp(sub.argv[0], "hstyle") && sub.argc >= 2) {
				if (!_stricmp(sub.argv[1], "center"))
					alignment.h = ALIGN_CENTER;
				else if (!_stricmp(sub.argv[1], "right"))
					alignment.h = ALIGN_RIGHT;
				else if (!_stricmp(sub.argv[1], "left"))
					alignment.h = ALIGN_LEFT;
			}
			if (!_stricmp(sub.argv[0], "vstyle") && sub.argc >= 2) {
				if (!_stricmp(sub.argv[1], "center")) {
					alignment.v = ALIGN_MIDDLE;
					alignment.start = buffer->position;
				} else if (!_stricmp(sub.argv[1], "top")) {
					alignment.v = ALIGN_TOP;
					alignment.start = buffer->position;
				} else if (!_stricmp(sub.argv[1], "bottom")) {
					alignment.v = ALIGN_BOTTOM;
					alignment.start = buffer->position;
				}
			}
		}
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "/align")) {
		align_line();
		align_block();
		pop(PML_ALIGN);
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "br")) {
		value = 0.0f;
		*in_word = false;
		bool given = false;
		for (i = 1; i < args.argc; i++) {
			sub.separate(args.argv[i], '=', -1, true, false);
			if (!_stricmp(sub.argv[0], "offset") && sub.argc >= 2) {
				value = v_atof(sub.argv[1]);
				given = true;
			}
		}
		align_line();
		if (cur_line_low != pml_pen_y || value != 0.0f) {
			if (!given)
				value = 2.0f;
			pml_pen_x = -1.0f;
			pml_pen_y = cur_line_low - pml_y_scale * value;
			cur_line_low = pml_pen_y;
		}
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "ret")) {
		*in_word = false;
		align_line();
		align_block();
		cur_line_low = pml_pen_y = cur_saved_y;
		pml_pen_x = pml_prev_x;
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "offset")) {
		for (i = 1; i < args.argc; i++) {
			sub.separate(args.argv[i], '=', -1, true, false);
			if (!_stricmp(sub.argv[0], "hshift") && sub.argc >= 2)
				pml_pen_x += v_atof(sub.argv[1]) * xunit;
			if (!_stricmp(sub.argv[0], "vshift") && sub.argc >= 2)
				pml_pen_y -= v_atof(sub.argv[1]) * pml_y_scale;
		}
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "verbatim")) {
		verbatim = true;
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "color")) {
		for (i = 1; i < args.argc; i++) {
			sub.separate(args.argv[i], '=', -1, true, false);
			if (!_stricmp(sub.argv[0], "value") && sub.argc >= 2) {
				v_snprintf(tmp, sizeof(tmp), "0x%s", sub.argv[1]);
				tmp[sizeof(tmp) - 1] = 0;
				color = v_atoi(tmp);
			}
		}
		return end + 1;
	}
	if (!_stricmp(args.argv[0], "img")) {
		img_color = color;
		img_flags = 0;
		image_coords.l = 0.0f;
		image_coords.t = 0.0f;
		image_coords.r = 1.0f;
		image_coords.b = 1.0f;
		for (i = 1; i < args.argc; i++) {
			sub.separate(args.argv[i], '=', -1, true, false);
			if (!_stricmp(sub.argv[0], "src") && sub.argc >= 2) {
				PML_COPY(img_file, sub.argv[1]);
				img_pending = true;
			} else if (!_stricmp(sub.argv[0], "color") && sub.argc >= 2) {
				v_snprintf(tmp, sizeof(tmp), "0x%s", sub.argv[1]);
				tmp[sizeof(tmp) - 1] = 0;
				img_color = v_atoi(tmp);
			} else if (!_stricmp(sub.argv[0], "left") && sub.argc >= 2) {
				value = v_atof(sub.argv[1]);
				image_coords.l = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
			} else if (!_stricmp(sub.argv[0], "top") && sub.argc >= 2) {
				value = v_atof(sub.argv[1]);
				image_coords.t = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
			} else if (!_stricmp(sub.argv[0], "right") && sub.argc >= 2) {
				value = v_atof(sub.argv[1]);
				image_coords.r = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
			} else if (!_stricmp(sub.argv[0], "bottom") && sub.argc >= 2) {
				value = v_atof(sub.argv[1]);
				image_coords.b = value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
			} else if (!_stricmp(sub.argv[0], "xscale") && sub.argc >= 2) {
				img_flags &= ~(IMG_STRETCH_X | IMG_REPEAT_X);
				if (!_stricmp(sub.argv[1], "stretch"))
					img_flags |= IMG_STRETCH_X;
				else if (!_stricmp(sub.argv[1], "repeat"))
					img_flags |= IMG_REPEAT_X;
			} else if (!_stricmp(sub.argv[0], "yscale") && sub.argc >= 2) {
				img_flags &= ~(IMG_STRETCH_Y | IMG_REPEAT_Y);
				if (!_stricmp(sub.argv[1], "stretch"))
					img_flags |= IMG_STRETCH_Y;
				else if (!_stricmp(sub.argv[1], "repeat"))
					img_flags |= IMG_REPEAT_Y;
			}
		}
		return end + 1;
	}
	return s;
}

static unsigned long escape_color(char c)
{
	unsigned long rgb;

	switch (c) {
	case 'r':
		rgb = 0x0000ff;
		break;
	case 'g':
		rgb = 0x00ff00;
		break;
	case 'b':
		rgb = 0xff6464;
		break;
	case 'y':
		rgb = 0x00ffff;
		break;
	case 'c':
		rgb = 0xffff00;
		break;
	case 'w':
		rgb = 0xffffff;
		break;
	case 'm':
		rgb = 0xff00ff;
		break;
	case '0':
		rgb = 0;
		break;
	default:
		rgb = 0;
		break;
	}
	return rgb | 0xff000000;
}

P3_EXPORT void pml_localized(bool on)
{
	localized = on;
}

static inline bool is_blank(char c)
{
	return c == ' ' || c == '\t';
}

void pml_render(const char *text)
{
	char face[64];
	bool in_word = false;
	int letters = 0;
	char prev = 0;
	char *start = buffer->position;
	const char *s;
	pml_item_t *item;
	float dx, dy, shift, low;
	float width, height;
	int pixels_x, pixels_y;

	face[0] = 0;
	c_item_t *res = 0;
	pml_prev_x = pml_pen_x;
	cur_saved_y = pml_pen_y;
	alignment.count = 0;
	s = localized ? lcl_translate(text, 0, 0) : text;
	for (; *s; s++) {
		if (*s == '\r' || *s == '\n')
			continue;
		while (*s == '<' || *s == '\\') {
			const char *tag = s;
			s = parse_tag(s, &in_word);
			if (!s)
				return;
			if (s == tag)
				break;
			prev = 0;
			if (!img_pending)
				continue;
			if (!_stricmp(img_file, face)) {
				item = buffer->insert(0);
				if (!item) {
					message("<pml> buffer to small, dropping pml item.");
					goto done;
				}
			} else {
				item = buffer->insert(sizeof(pml_face_t));
				if (!item) {
					message("<pml> buffer to small, dropping pml item.");
					goto done;
				}
				pml_face_t *f = (pml_face_t *)item->text;
				PML_COPY(f->name, img_file);
				f->hash = hash_name(img_file);
				PML_COPY(face, img_file);
				unsigned short hash = f->hash;
				res = get_resource(face, hash);
			}
			pixels_x = 64;
			pixels_y = 64;
			shader_t *shader = (shader_t *)ci_get_mem_fix(res);
			if (shader) {
				shader->layer_sizes(&pixels_x, &pixels_y);
				ci_unfix(res);
			} else
				message("<pml> shader '%s/%s' not found !!", img_file, res->name);
			dx = (float)pixels_x * image_coords.width() * xunit;
			dy = (float)pixels_y * image_coords.height() * pml_y_scale;
			item->type = 0;
			item->bounds.l = pml_pen_x;
			item->bounds.t = pml_pen_y;
			item->bounds.r = pml_pen_x + dx;
			item->bounds.b = pml_pen_y - dy;
			item->color = img_color;
			item->uv = image_coords;
			item->flags = 0;
			if (!img_flags) {
				pml_pen_x += dx;
				alignment.count++;
				align_line();
				pml_pen_y -= dy;
				if (pml_pen_y < cur_line_low)
					cur_line_low = pml_pen_y;
				pml_pen_x = -1.0f;
			} else {
				item->flags = 0;
				if (img_flags & IMG_STRETCH_X) {
					item->bounds.r = 1.0f;
					pml_pen_y -= dy;
					if (pml_pen_y < cur_line_low)
						cur_line_low = pml_pen_y;
					pml_pen_x = -1.0f;
					alignment.count = 0;
				}
				if (img_flags & IMG_STRETCH_Y)
					item->bounds.b = -1.0f;
				if (img_flags & IMG_REPEAT_X) {
					item->flags |= ITEM_REPEAT_X;
					pml_pen_y -= dy;
					if (pml_pen_y < cur_line_low)
						cur_line_low = pml_pen_y;
					pml_pen_x = -1.0f;
					alignment.count = 0;
				}
				if (img_flags & IMG_REPEAT_Y)
					item->flags |= ITEM_REPEAT_Y;
				if (img_flags & (IMG_STRETCH_Y | IMG_REPEAT_Y)) {
					pml_pen_y = -1.0f;
					if (pml_pen_y < cur_line_low)
						cur_line_low = pml_pen_y;
					if (!(img_flags & (IMG_STRETCH_X | IMG_REPEAT_X))) {
						pml_pen_x += dx;
						alignment.count++;
						align_line();
					}
				}
			}
			img_pending = false;
			if (!*s || pml_pen_y < -1.0f)
				break;
		}
		if (!*s || pml_pen_y < -1.0f)
			break;
		if (is_blank(*s))
			in_word = false;
		else if (in_word) {
			if (is_blank(*s))
				in_word = false;
		} else if (!is_blank(*s)) {
			in_word = true;
			letters = 0;
		}
		if (!_stricmp(cur_font_state.face, face)) {
			item = buffer->insert(0);
			if (!item) {
				message("<pml> buffer to small, dropping pml item.");
				goto done;
			}
		} else {
			item = buffer->insert(sizeof(pml_face_t));
			if (!item) {
				message("<pml> buffer to small, dropping pml item.");
				goto done;
			}
			pml_face_t *f = (pml_face_t *)item->text;
			PML_COPY(f->name, cur_font_state.face);
			f->hash = cur_font_state.hash;
			PML_COPY(face, cur_font_state.face);
			unsigned short hash = f->hash;
			res = get_resource(face, hash);
		}
		alignment.count++;
		letters++;
		font_data_t *data = (font_data_t *)ci_get_mem_fix(res);
		if (!data) {
			message("<pml> cannot load font %s. Character '%c' skipped.", res->name, *s);
			continue;
		}
		data->char_info(*s, &item->uv, &width, &height);
		dx = cur_font_state.xscale * xunit * width;
		dy = cur_font_state.yscale * pml_y_scale * height;
		item->type = cur_font_state.type;
		item->bounds.l = pml_pen_x;
		item->bounds.t = pml_pen_y;
		item->bounds.r = pml_pen_x + dx;
		item->bounds.b = pml_pen_y - dy;
		item->color = color;
		item->flags = is_blank(*s) ? ITEM_BLANK : 0;
		pml_pen_x += dx;
		low = pml_pen_y - cur_font_state.yscale * data->height * pml_y_scale;
		if (low < cur_line_low)
			cur_line_low = low;
		if (prev) {
			shift = (float)data->char_kern(prev, *s) * cur_font_state.xscale * xunit;
			item->bounds.l += shift;
			item->bounds.r += shift;
			pml_pen_x += shift;
		}
		prev = *s;
		if (s[1] && cur_font_state.spacing > 0.0f) {
			if (cur_font_state.blanks) {
				item = buffer->insert(0);
				if (!item) {
					ci_unfix(res);
					message("<pml> buffer to small, dropping pml item.");
					goto done;
				}
				alignment.count++;
				letters++;
				data->char_info(' ', &item->uv, &width, &height);
				dx = cur_font_state.xscale * xunit * width;
				dy = cur_font_state.yscale * pml_y_scale * height;
				item->type = cur_font_state.type;
				item->bounds.l = pml_pen_x;
				item->bounds.t = pml_pen_y;
				item->bounds.r = pml_pen_x + dx;
				item->bounds.b = pml_pen_y - dy;
				item->uv.r = cur_font_state.spacing / dx * item->uv.width() + item->uv.l;
				item->color = color;
				item->flags = ITEM_BLANK;
			}
			pml_pen_x += cur_font_state.spacing;
			low = pml_pen_y - cur_font_state.yscale * data->height * pml_y_scale;
			if (low < cur_line_low)
				cur_line_low = low;
		}
		if (pml_pen_x > 1.0f) {
			int count = in_word && letters ? letters : 1;
			float line = (data->height + 1.0f) * cur_font_state.yscale * pml_y_scale;
			for (int i = count; i; i--)
				item = buffer->unget();
			float right = pml_pen_x;
			pml_pen_x = item->bounds.l;
			if (pml_pen_x <= -0.999f) {
				for (; count; count--)
					buffer->get();
				pml_pen_x = buffer->unget()->bounds.l;
				count = 1;
				letters = 1;
			}
			alignment.count -= count;
			align_line();
			alignment.count = count;
			shift = pml_pen_x + 1.0f;
			for (; count; count--) {
				item = buffer->get();
				if (item->flags & ITEM_BLANK) {
					shift += item->bounds.width();
					item->flags |= ITEM_HIDDEN;
				} else {
					item->bounds.offset(-shift, -line);
					float bottom = item->bounds.b;
					cur_line_low = PML_MIN(cur_line_low, bottom);
				}
			}
			pml_pen_x = right - shift;
			pml_pen_y -= line;
			if (pml_pen_y < cur_line_low)
				cur_line_low = pml_pen_y;
		}
		ci_unfix(res);
	}
done:
	align_line();
	align_block();
	buffer->set_position(2, start);
	face[0] = 0;
	res = 0;
	while ((item = buffer->get()) != 0) {
		if (item->length) {
			pml_face_t *f = (pml_face_t *)item->text;
			PML_COPY(face, f->name);
			unsigned short hash = f->hash;
			res = get_resource(face, hash);
		}
		float w = pml_out_rect.r - pml_out_rect.l;
		float h = pml_out_rect.t - pml_out_rect.b;
		item->bounds.l = (item->bounds.l + 1.0f) * w * 0.5f + pml_out_rect.l;
		item->bounds.r = (item->bounds.r + 1.0f) * w * 0.5f + pml_out_rect.l;
		item->bounds.t = (item->bounds.t + 1.0f) * h * 0.5f + pml_out_rect.b;
		item->bounds.b = (item->bounds.b + 1.0f) * h * 0.5f + pml_out_rect.b;
		if (!res->size)
			item->flags |= ITEM_HIDDEN;
		else {
			switch (*(int *)res->user_p) {
			case USER_SHADER:
				if ((item->flags & ITEM_REPEAT_X) && (item->uv.l != 0.0f || item->uv.r != 1.0))
					break;
				if ((item->flags & ITEM_REPEAT_Y) && (item->uv.t != 0.0f || item->uv.b != 1.0))
					break;
				float part;
				if (item->bounds.r > pml_out_rect.r) {
					part = (item->bounds.r - pml_out_rect.r) / item->bounds.width();
					item->bounds.r = pml_out_rect.r;
					item->uv.r -= item->uv.width() * part;
				}
				if (item->bounds.b < pml_out_rect.b) {
					part = (pml_out_rect.b - item->bounds.b) / item->bounds.height();
					item->bounds.b = pml_out_rect.b;
					item->uv.b -= item->uv.height() * part;
				}
				if ((item->flags & ITEM_REPEAT_X) && item->bounds.r < pml_out_rect.r) {
					part = pml_out_rect.r - item->bounds.l;
					item->uv.r = part / item->bounds.width();
					item->bounds.r = pml_out_rect.r;
					item->flags &= ~ITEM_REPEAT_X;
				}
				if ((item->flags & ITEM_REPEAT_Y) && item->bounds.b > pml_out_rect.b) {
					part = item->bounds.t - pml_out_rect.b;
					item->uv.b = part / item->bounds.height();
					item->bounds.b = pml_out_rect.b;
					item->flags &= ~ITEM_REPEAT_Y;
				}
				break;
			case USER_FONT:
				if (pml_out_rect.r + 0.001f < item->bounds.r)
					item->flags |= ITEM_HIDDEN;
				if (pml_out_rect.b - 0.001f > item->bounds.b)
					item->flags |= ITEM_HIDDEN;
				break;
			}
		}
		item->clip_b = pml_out_rect.b;
		item->clip_r = pml_out_rect.r;
	}
}

static inline r_pool_t *get_pool()
{
	if (!pool)
		pool = (r_pool_t *)rend_get_pool("translucent");
	return pool;
}

// Inline in the original: draw() has two expanded copies.
static inline void draw_image(c_item_t *item, const rect_t &r, const rect_t &uv, unsigned long c)
{
	if (!in_3d)
		rend_sub_bitmap(item, r, uv, c);
	else {
		vec3_t point[4];
		vec2_t coord[4];
		unsigned long diffuse[4];
		r_geomentry_t g;
		int width, height;

		shader_t *shader = (shader_t *)ci_get_mem_fix(item);
		shader->layer_sizes(&width, &height);
		ci_unfix(item);
		float offset = rend_texel_offset();
		float u = offset / (float)width;
		float v = offset / (float)height;
		point[0].set(r.l, r.b, 0.0f);
		point[1].set(r.l, r.t, 0.0f);
		point[2].set(r.r, r.b, 0.0f);
		point[3].set(r.r, r.t, 0.0f);
		coord[0].set(u + uv.l, uv.b + v);
		coord[1].set(u + uv.l, uv.t + v);
		coord[2].set(u + uv.r, uv.b + v);
		coord[3].set(u + uv.r, uv.t + v);
		diffuse[0] = diffuse[1] = diffuse[2] = diffuse[3] = c;
		g.vertex_flags = 0x45;
		g.packet_flags = 1;
		g.proto_flags = 0;
		g.time = -1.0f;
		g.type = G_TRIANGLE_STRIP;
		g.shader = item;
		g.vertex_count = 4;
		g.point[0] = point;
		g.diffuse[0] = diffuse;
		g.coord[0] = coord;
		g.center = point[0];
		g.radius = vec3_dist(point[0], point[2]);
		g.color = 0;
		g.index = 0;
		g.index_count = 0;
		rend_cache_data(&g, get_pool());
	}
}

static inline bool outside(const rect_t &r)
{
	return r.r < scissor.rect.l || r.l > scissor.rect.r || r.b > scissor.rect.t || r.t < scissor.rect.b;
}

// Cuts a rectangle and its texture coordinates at the scissor.
static inline void clip(rect_t &r, rect_t &uv)
{
	float part;

	if (r.r > scissor.rect.r) {
		part = (r.r - scissor.rect.r) / r.width();
		r.r = scissor.rect.r;
		uv.r -= uv.width() * part;
	}
	if (r.l < scissor.rect.l) {
		part = (scissor.rect.l - r.l) / r.width();
		r.l = scissor.rect.l;
		uv.l += uv.width() * part;
	}
	if (r.b < scissor.rect.b) {
		part = (scissor.rect.b - r.b) / r.height();
		r.b = scissor.rect.b;
		uv.b -= uv.height() * part;
	}
	if (r.t > scissor.rect.t) {
		part = (r.t - scissor.rect.t) / r.height();
		r.t = scissor.rect.t;
		uv.t += uv.height() * part;
	}
}

// Draws one character: with the text functions of the renderer, or as a rectangle of the world.
static inline void draw_char(font_data_t *data, int type, rect_t *r, rect_t *uv, unsigned long c)
{
	if (!in_3d)
		data->char_type(type, r, uv, c);
	else
		draw_image(data->report_shader(type), *r, *uv, c);
}

// 0x17e20. The size of this function decides which copies of draw_image() are expanded: the two for the tiles, not the one for a plain picture.
void draw(pml_buffer_t *b, float x, float y)
{
	char face[64];
	c_item_t *res = 0;
	pml_item_t *item;
	rect_t r, uv;

	face[0] = 0;
	b->set_position(0, 0);
	if (scissor.on) {
		b->get_bounds(&r);
		if (outside(r))
			return;
	}
	while ((item = b->get()) != 0) {
		if (item->length == sizeof(pml_face_t)) {
			pml_face_t *f = (pml_face_t *)item->text;
			PML_COPY(face, f->name);
			unsigned short hash = f->hash;
			res = get_resource(face, hash);
		}
		if (item->flags & ITEM_HIDDEN)
			continue;
		switch (*(int *)res->user_p) {
		case USER_FONT: {
			r = item->bounds;
			uv = item->uv;
			r.l += x;
			r.r += x;
			r.t += y;
			r.b += y;
			if (scissor.on) {
				if (r.r < scissor.rect.l || r.l > scissor.rect.r || r.b > scissor.rect.t || r.t < scissor.rect.b)
					break;
				clip(r, uv);
			}
			font_data_t *data = (font_data_t *)ci_get_mem_fix(res);
			if (!data) {
				message("<pml> cannot load font %s. Character '%c' skipped.", res->name, (char)item->type);
				break;
			}
			draw_char(data, item->type, &r, &uv, item->color);
			ci_unfix(res);
			break;
		}
		case USER_SHADER:
			if (((item->flags & ITEM_REPEAT_X) && (item->uv.l != 0.0f || item->uv.r != 1.0))
				|| ((item->flags & ITEM_REPEAT_Y) && (item->uv.t != 0.0f || item->uv.b != 1.0)) || scissor.on) {
				rect_t pos = item->bounds;
				pos.offset(x, y);
				rect_t tex = item->uv;
				float width = item->bounds.width();
				float height = item->bounds.height();
				while (pos.t >= item->clip_b) {
					pos.l = item->bounds.l;
					pos.r = item->bounds.r;
					tex.r = item->uv.r;
					tex.t = item->uv.t;
					while (pos.l <= item->clip_r) {
						if (pos.r > item->clip_r) {
							float part = (pos.r - item->clip_r) / pos.width();
							pos.r = item->clip_r;
							tex.r = tex.width() * (1.0f - part) + tex.l;
						}
						if (pos.b < item->clip_b) {
							float part = (item->clip_b - pos.b) / pos.height();
							pos.b = item->clip_b;
							tex.b -= tex.height() * part;
						}
						r = pos;
						uv = tex;
						if (scissor.on) {
							if (!(pos.r < scissor.rect.l || pos.l > scissor.rect.r || pos.b > scissor.rect.t || pos.t < scissor.rect.b)) {
								clip(r, uv);
								draw_image(res, r, uv, item->color);
							}
						} else
							draw_image(res, r, uv, item->color);
						pos.l += width;
						pos.r += width;
						if (!(item->flags & ITEM_REPEAT_X))
							pos.l = item->clip_r + 1.0f;
					}
					pos.t -= height;
					pos.b -= height;
					if (!(item->flags & ITEM_REPEAT_Y))
						pos.t = item->clip_b - 1.0f;
				}
			} else {
				rect_t pos = item->bounds;
				pos.offset(x, y);
				draw_image(res, pos, item->uv, item->color);
			}
			break;
		}
	}
	vdatalist_t::node_t *n = ui_item_list.get_first();
	while (n) {
		pml_res_t *p = (pml_res_t *)vdatalist_t::get_data(n);
		if (p->item->size && *(int *)p->item->user_p == USER_FONT) {
			font_data_t *data = (font_data_t *)ci_get_mem_fix(p->item);
			if (data) {
				data->flush();
				ci_unfix(p->item);
			}
		}
		n = ui_item_list.get_next(n);
	}
	if (!in_3d)
		rend_cache_flush();
}


P3_EXPORT void pml_flush()
{
	draw(buffer, 0.0f, 0.0f);
	buffer->reset();
	pml_reset();
}

P3_EXPORT void pml_buffer_get(pml_buffer_t *b)
{
	b->copy_from(buffer);
	buffer->reset();
}

P3_EXPORT void pml_buffer_flush(pml_buffer_t *b, float x, float y)
{
	draw(b, x, y);
	pml_reset();
}

P3_EXPORT void pml_get_bounds(const char *text, rect_t *r)
{
	bool first = true;
	char *start;
	pml_item_t *item;

	buffer->push_state();
	buffer->set_position(1, 0);
	start = buffer->position;
	pml_render(text);
	r->l = r->r = pml_out_rect.l;
	r->t = r->b = pml_out_rect.t;
	buffer->set_position(2, start);
	while ((item = buffer->get()) != 0) {
		if (!(item->flags & ITEM_HIDDEN)) {
			rect_t b = item->bounds;
			if (item->flags & ITEM_REPEAT_X)
				b.r = item->clip_r;
			if (item->flags & ITEM_REPEAT_Y)
				b.b = item->clip_b;
			if (first) {
				*r = b;
				first = false;
			} else {
				r->unite(&b);
			}
		}
	}
	buffer->pop_state();
	pml_reset();
}

P3_EXPORT void pml_reset()
{
	int i;

	for (i = PML_FONT; i <= PML_ALIGN; i++)
		cur_stack_count[i] = 0;
	strcpy(cur_font_state.face, "fonts/default.font");
	cur_font_state.xscale = 1.0f;
	cur_font_state.yscale = 1.0f;
	cur_font_state.spacing = 0.0f;
	cur_font_state.blanks = false;
	cur_font_state.type = 0;
	alignment.h = ALIGN_LEFT;
	alignment.v = ALIGN_TOP;
	alignment.count = 0;
	alignment.start = 0;
	color = 0xffffffff;
	img_pending = false;
	img_flags = 0;
	verbatim = false;
	pml_pen_x = -1.0f;
	pml_pen_y = 1.0f;
	cur_line_low = 1.0f;
}

P3_EXPORT r_pool_t *pml_rpool()
{
	if (in_3d)
		return get_pool();
	return 0;
}

void ui_end_3d()
{
	if (in_3d) {
		rend_pop();
		in_3d = false;
	}
}

// The window lies in the plane of right and up; the lengths of the two are its size. face_camera: they are given in the space of the camera.
void ui_begin_3d(vec3_t origin, vec3_t right, vec3_t up, bool face_camera)
{
	axial_t place, turn;

	in_3d = true;
	vec3_t scale(right.length(), up.length(), 1.0f);
	right.normalize();
	up.normalize();
	vec3_t normal;
	normal.cross_product(up, right);
	if (face_camera) {
		axial_t rend_camera;
		vec3_t v[3];  // axes of the camera
		v[0].set(1.0f, 0.0f, 0.0f);
		v[1].set(0.0f, 1.0f, 0.0f);
		v[2].set(0.0f, 0.0f, 1.0f);
		matrix_t m;
		mult_matrix_matrix_no(&m, *rend_camera_inverse(), *rend_get_inverse());
		m.mult_vector(&v[0]);
		m.mult_vector(&v[1]);
		m.mult_vector(&v[2]);
		rend_camera.set(v[0], v[1], v[2]);
		place.translate(origin);
		turn.set(right, up, normal);
		turn.mult(&rend_camera.matrix, &rend_camera.inverse);
		place.mult(&turn.inverse, &turn.matrix);
	} else {
		place.translate(origin);
		turn.set(right, up, normal);
		place.mult(&turn.inverse, &turn.matrix);
	}
	place.scale(scale);
	rend_push_mult(&place.matrix, &place.inverse);
}
