// Operations on vertex streams of a compiled shader. All names in this file are ours; the texts are the original's.
#ifndef R_OPS_H
#define R_OPS_H
#include "p3/p3_render.h"

enum {
	OPS_DIFFUSE = 1,
	OPS_COORD,
	OPS_VERTEX,
	OPS_NORMAL
};

struct r_op_t {
	const char *name;
	const char *modifier;
	int stream;
	unsigned char generates;  // writes to the destination of the stream
	unsigned char uniform;    // one value for all vertices is enough
	int variant;
	bool (*function)(ireg_t *);
};

// Low half of sinst_t::opcode.
enum {
	OP_VERTEX_SELECT = 0x101,
	OP_VERTEX_ALLOC = 0x103,
	OP_UVMOD_SCALE = 0x202,
	OP_UVMOD_SCROLL = 0x203,
	OP_UVMOD_STRETCH = 0x204,
	OP_UVMOD_ROTATE = 0x206,
	OP_UVMOD_TURB = 0x207,
	OP_UVGEN_ENVIRONMENT = 0x208,
	OP_UVGEN_SELECT = 0x20a,
	OP_TEXCOORD = 0x20b,
	OP_TEXTURE = 0x20c,
	OP_LIGHTMAP = 0x20d,
	OP_TEXENV = 0x20e,
	OP_LOD_BIAS = 0x20f,
	OP_UVGEN_ALLOC = 0x210,
	OP_UVMOD_MTXOP = 0x211,
	OP_COLORGEN_WAVE = 0x302,
	OP_COLORGEN_MCENTER = 0x304,
	OP_COLORGEN_COLOR = 0x305,
	OP_COLORGEN_IDENTITY = 0x306,
	OP_COLORGEN_SELECT = 0x307,
	OP_COLORMOD_COLOR = 0x308,
	OP_COLORGEN_EVERTEX = 0x30a,
	OP_COLORMOD_EVERTEX = 0x30b,
	OP_COLORGEN_AVERTEX = 0x30c,
	OP_COLORMOD_AVERTEX = 0x30d,
	OP_COLORGEN_MCENTERI = 0x30e,
	OP_COLORMOD_WAVE = 0x30f,
	OP_COLORGEN_CONST = 0x310,
	OP_COLORGEN_PCONST = 0x311,
	OP_COLORMOD_MCENTER = 0x312,
	OP_COLORMOD_MCENTERI = 0x313,
	OP_COLORADD_EVERTEX = 0x314,
	OP_COLORADD_AVERTEX = 0x315,
	OP_COLORADD_WAVE = 0x316,
	OP_COLORADD_MCENTER = 0x317,
	OP_COLORADD_MCENTERI = 0x318,
	OP_COLORADD_COLOR = 0x319,
	OP_COLORGEN_ALLOC = 0x31a,
	OP_COLOR_EXPAND = 0x31b,
	OP_ALPHAGEN_WAVE = 0x402,
	OP_ALPHAGEN_DIRECT = 0x404,
	OP_ALPHAGEN_ENVIRONMENT = 0x405,
	OP_ALPHAGEN_IWAVE = 0x408,
	OP_ALPHAMOD_ENVIRONMENT = 0x409,
	OP_ALPHAMOD_WAVE = 0x40a,
	OP_ALPHAGEN_CONST = 0x40b,
	OP_ALPHAGEN_PCONST = 0x40c,
	OP_NORMAL_SELECT = 0x501,
	OP_NORMAL_ALLOC = 0x502,
	OP_CULL = 0x601,
	OP_BLEND = 0x602,
	OP_FOG = 0x603,
	OP_DEPTH_FUNC = 0x604,
	OP_ALPHA_FUNC = 0x605,
	OP_DEPTH_TEST = 0x606,
	OP_DEPTH_OFFSET = 0x60b,
	OP_LAYER = 0xaa01,
	OP_PASS = 0xaa02
};

// Streams of a compiled pass (names: ours); one uv and one texture stream for each unit.
enum {
	SS_STATE,
	SS_VERTEX,
	SS_NORMAL,
	SS_COLOR,
	SS_UV,
	SS_TEXTURE = 8
};

// inst_t::opcode of the shader source (names: ours)
enum {
	IC_UVMOD = 1,
	IC_UVGEN = 2,
	IC_RGBMOD = 3,
	IC_RGBGEN = 4,
	IC_ALPHAMOD = 5,
	IC_ALPHAGEN = 6,
	IC_FOG = 10,
	IC_LOD_BIAS = 11,
	IC_RGBADD = 12
};

// inst_t::command of the shader source (names: ours)
enum {
	IG_UV_SCALE = 1,
	IG_UV_SCROLL,
	IG_UV_TURB,
	IG_UV_STRETCH,
	IG_UV_ROTATE,
	IG_IDENTITY = 0x10,
	IG_COLOR,
	IG_WAVE,
	IG_IWAVE,
	IG_UV_ENVIRONMENT = 0x20,
	IG_UV_TEXCOORD,
	IG_AVERTEX = 0x31,
	IG_EVERTEX,
	IG_SELECT = 0x34,
	IG_UV_SELECT = 0x34,
	IG_ENVIRONMENT = 0x37,
	IG_MCENTER = 0x3a,
	IG_MCENTERI,
	IG_CONST,
	IG_PCONST
};

r_stream_t *r_stream_alloc();
void r_stream_free_all();
r_op_t *r_op_find(const char *name, const char *modifier, int variant);
#endif
