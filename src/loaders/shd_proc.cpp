// Parser of shader files. All names here are ours except those of the types.
// The functions for layers, passes and whole shaders are not here yet, so the helpers they call are not static.
#include "p3/p3_math.h"
#include "p3/p3_defs.h"
#include "p3/p3_render.h"
#include "p3/p3_asm.h"
#include "p3/if_material.h"
#include "p3/if_rend.h"
#include "plugins/loaders.h"

enum shd_opcode_t {
	OP_UVMOD = 1,
	OP_UVGEN = 2,
	OP_COLORMOD = 3,
	OP_COLORGEN = 4,
	OP_ALPHAMOD = 5,
	OP_ALPHAGEN = 6,
	OP_FOGCOLOR = 9,
	OP_FOGDENSITY = 10,
	OP_MIPBIAS = 11,
	OP_COLORADD = 12,
};

enum shd_command_t {
	CMD_SCALE = 0x1,
	CMD_SCROLL = 0x2,
	CMD_TURB = 0x3,
	CMD_STRETCH = 0x4,
	CMD_ROTATE = 0x5,
	CMD_IDENTITY = 0x10,
	CMD_DIRECT = 0x11,
	CMD_WAVE = 0x12,
	CMD_IWAVE = 0x13,
	CMD_COPY = 0x14,
	CMD_ENVIRONMENT = 0x20,
	CMD_PLANE = 0x21,
	CMD_FOG = 0x30,
	CMD_VERTEX = 0x31,
	CMD_EVERTEX = 0x32,
	CMD_DOT = 0x33,
	CMD_SELECT = 0x34,
	CMD_DOTABS = 0x36,
	CMD_PLANEDOT = 0x37,
	CMD_PLANEDOTABS = 0x38,
	CMD_AREA = 0x39,
	CMD_MCENTER = 0x3a,
	CMD_MCENTERI = 0x3b,
	CMD_CONST = 0x3c,
	CMD_PCONST = 0x3d,
};

enum shd_function_t {
	FUNC_SIN = 1,
	FUNC_SQUARE,
	FUNC_TRIANGLE,
	FUNC_SAW,
	FUNC_CONST,
	FUNC_LINEAR,
	FUNC_INVERSESAW,
};

enum pass_flags_t {
	PASS_DEPTHMASK = 1,
	PASS_CULL_FRONT = 4,
	PASS_CULL_BACK = 8,
	PASS_CULL_BOTH = 0x10,
	PASS_TWO_SIDED = 0x20,
};

enum layer_flags_t {
	LAYER_LIGHTMAP = 1,
	LAYER_NOMIPS = 0x20,
	LAYER_NOCOMPRESS = 0x40,
	LAYER_TRANSPARENT = 0x80,
	LAYER_CLAMP = 0x100,
	LAYER_ANIMATED = 0x200,
};

enum shader_flags_t {
	SHADER_SOLID = 1,
	SHADER_TRANSLUCENT = 8,
	SHADER_ORTHO = 0x10,
};

int parse_command(const char *token)
{
	if (!_strnicmp(token, "wave", 4))
		return CMD_WAVE;
	if (!_strnicmp(token, "iwave", 5))
		return CMD_IWAVE;
	if (!_strnicmp(token, "stretch", 7))
		return CMD_STRETCH;
	if (!_strnicmp(token, "rotate", 6))
		return CMD_ROTATE;
	if (!_strnicmp(token, "scale", 5))
		return CMD_SCALE;
	if (!_strnicmp(token, "scroll", 6))
		return CMD_SCROLL;
	if (!_strnicmp(token, "copy", 4))
		return CMD_COPY;
	if (!_strnicmp(token, "identity", 8))
		return CMD_IDENTITY;
	if (!_strnicmp(token, "direct", 6))
		return CMD_DIRECT;
	if (!_strnicmp(token, "vertex", 6))
		return CMD_VERTEX;
	if (!_strnicmp(token, "evertex", 7))
		return CMD_EVERTEX;
	if (!_strnicmp(token, "mcenteri", 8))
		return CMD_MCENTERI;
	if (!_strnicmp(token, "mcenter", 7))
		return CMD_MCENTER;
	if (!_strnicmp(token, "select", 6))
		return CMD_SELECT;
	if (!_strnicmp(token, "const", 5))
		return CMD_CONST;
	if (!_strnicmp(token, "pconst", 6))
		return CMD_PCONST;
	if (!_strnicmp(token, "area", 4))
		return CMD_AREA;
	if (!_strnicmp(token, "environment", 11))
		return CMD_ENVIRONMENT;
	if (!_strnicmp(token, "fog", 3))
		return CMD_FOG;
	if (!_strnicmp(token, "turb", 4))
		return CMD_TURB;
	if (!_strnicmp(token, "dot", 3))
		return CMD_DOT;
	if (!_strnicmp(token, "dotabs", 6))
		return CMD_DOTABS;
	if (!_strnicmp(token, "planedotabs", 11))
		return CMD_PLANEDOTABS;
	if (!_strnicmp(token, "planedot", 8))
		return CMD_PLANEDOT;
	if (!_strnicmp(token, "plane", 5))
		return CMD_PLANE;
	return -1;
}

blend_func_t parse_blend(const char *token)
{
	if (!_strnicmp(token, "SRC_ALPHA", 9))
		return SRC_ALPHA;
	if (!_strnicmp(token, "ONE_MINUS_SRC_ALPHA", 19))
		return ONE_MINUS_SRC_ALPHA;
	if (!_strnicmp(token, "ONE_MINUS_SRC_COLOR", 19))
		return ONE_MINUS_SRC_COLOR;
	if (!_strnicmp(token, "ONE", 3))
		return ONE;
	if (!_strnicmp(token, "ZERO", 4))
		return ZERO;
	if (!_strnicmp(token, "SRC_COLOR", 9))
		return SRC_COLOR;
	if (!_strnicmp(token, "DST_COLOR", 9))
		return DST_COLOR;
	return ONE;
}

filter_t parse_filter(const char *token)
{
	if (!_strnicmp(token, "nearest", 7))
		return NEAREST;
	if (!_strnicmp(token, "linear", 6))
		return LINEAR;
	if (!_strnicmp(token, "nearest_mipmap_nearest", 22))
		return NEAREST_MIPMAP_NEAREST;
	if (!_strnicmp(token, "linear_mipmap_nearest", 21))
		return LINEAR_MIPMAP_NEAREST;
	if (!_strnicmp(token, "nearest_mipmap_linear", 21))
		return NEAREST_MIPMAP_LINEAR;
	if (!_strnicmp(token, "linear_mipmap_linear", 20))
		return LINEAR_MIPMAP_LINEAR;
	error("<shdproc> unknown filter!");
	return LINEAR;
}

void parse_color(text_parser_t *parser, inst_t *inst)
{
	char token[256];

	parser->read_token(token, sizeof(token));
	inst->arg[4].f = v_atof(token);
	parser->read_token(token, sizeof(token));
	inst->arg[5].f = v_atof(token);
	parser->read_token(token, sizeof(token));
	inst->arg[6].f = v_atof(token);
}

void parse_wave(text_parser_t *parser, inst_t *inst)
{
	char token[256];

	parser->read_token(token, sizeof(token));
	if (!_strnicmp(token, "sin", 4))
		inst->function = FUNC_SIN;
	else if (!_strnicmp(token, "square", 7))
		inst->function = FUNC_SQUARE;
	else if (!_strnicmp(token, "triangle", 9))
		inst->function = FUNC_TRIANGLE;
	else if (!_strnicmp(token, "saw", 4))
		inst->function = FUNC_SAW;
	else if (!_strnicmp(token, "inversesaw", 11))
		inst->function = FUNC_INVERSESAW;
	else if (!_strnicmp(token, "const", 6))
		inst->function = FUNC_CONST;
	else if (!_strnicmp(token, "linear", 7))
		inst->function = FUNC_LINEAR;
	parser->read_token(token, sizeof(token));
	inst->arg[0].f = v_atof(token);
	parser->read_token(token, sizeof(token));
	inst->arg[1].f = v_atof(token);
	parser->read_token(token, sizeof(token));
	inst->arg[2].f = v_atof(token);
	parser->read_token(token, sizeof(token));
	inst->arg[3].f = v_atof(token);
}

void parse_alpha(text_parser_t *parser, inst_t *inst)
{
	char token[256];

	parser->read_token(token, sizeof(token));
	inst->arg[4].f = v_atof(token);
}

equal_func_t parse_compare(const char *token)
{
	if (!_strnicmp(token, "EQUAL", 5))
		return EQUAL;
	if (!_strnicmp(token, "LEQUAL", 6))
		return LEQUAL;
	if (!_strnicmp(token, "GEQUAL", 6))
		return GEQUAL;
	if (!_strnicmp(token, "NOTEQUAL", 8))
		return NOTEQUAL;
	if (!_strnicmp(token, "LESS", 4))
		return LESS;
	if (!_strnicmp(token, "GREATER", 7))
		return GREATER;
	if (!_strnicmp(token, "NEVER", 5))
		return NEVER;
	return ALWAYS;
}

// Colour word with all the upper bits set.
static inline unsigned int pack_color(float red, float green, float blue)
{
	unsigned int r = round_int(red);
	unsigned int g = round_int(green);
	unsigned int b = round_int(blue);
	if (r >= 255)
		r = 255;
	if (g >= 255)
		g = 255;
	if (b >= 255)
		b = 255;
	return ((0xffffff00 | b) << 8 | g) << 8 | r;
}

void parse_common(text_parser_t *parser, shader_t *shader, const char *name)
{
	char token[4096];

	while (parser->read_token(token, sizeof(token))) {
		if (!_strnicmp(token, "{", 1))
			continue;
		if (!strncmp(token, "}", 1))
			break;
		if (!_strnicmp(token, "ortho", 5)) {
			shader->flags |= SHADER_ORTHO;
			shader->pool = rend_get_pool("ortho");
		} else if (!_strnicmp(token, "translucent", 11)) {
			shader->flags |= SHADER_TRANSLUCENT;
			shader->pool = rend_get_pool("translucent");
		} else if (!_strnicmp(token, "pool", 4)) {
			parser->read_token(token, sizeof(token));
			shader->pool = rend_get_pool(token);
		} else if (!_strnicmp(token, "priority", 8)) {
			parser->read_token(token, sizeof(token));
			shader->priority = v_atoi(token);
		} else if (!_strnicmp(token, "refx", 4)) {
			parser->read_token(token, sizeof(token));
			shader->refx = v_atoi(token);
		} else if (!_strnicmp(token, "refy", 4)) {
			parser->read_token(token, sizeof(token));
			shader->refy = v_atoi(token);
		} else if (!_strnicmp(token, "light_filter", 12)) {
			parser->read_token(token, sizeof(token));
			float r = v_atof(token);
			parser->read_token(token, sizeof(token));
			float g = v_atof(token);
			parser->read_token(token, sizeof(token));
			float b = v_atof(token);
			shader->light_filter = pack_color(r * 255.0f, g * 255.0f, b * 255.0f);
		} else if (!_strnicmp(token, "material", 8)) {
			parser->read_token(token, sizeof(token));
			material_db_request();
			shader->material_idx = ((unsigned short (*)(const char *))material_name2idx)(token);
			material_db_release();
		} else
			error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
	}
}

void parse_fog_density(pass_t *pass, inst_t *inst, text_parser_t *parser)
{
	char token[256];

	parser->read_token(token, sizeof(token));
	if (!_strnicmp(token, "direct", 6)) {
		parser->read_token(token, sizeof(token));
		if (!_strnicmp(token, "exp2", 4)) {
			pass->fog_mode = FOG_EXP2;
			parser->read_token(token, sizeof(token));
			pass->density = v_atof(token);
			inst->command = CMD_DIRECT;
		} else if (!_strnicmp(token, "exp", 3)) {
			pass->fog_mode = FOG_EXP;
			parser->read_token(token, sizeof(token));
			pass->density = v_atof(token);
			inst->command = CMD_DIRECT;
		} else if (!_strnicmp(token, "linear", 6)) {
			pass->fog_mode = FOG_LINEAR;
			parser->read_token(token, sizeof(token));
			pass->density_linear.start = v_atof(token);
			parser->read_token(token, sizeof(token));
			pass->density_linear.end = v_atof(token);
			inst->command = CMD_DIRECT;
		}
	} else if (!_strnicmp(token, "area", 5))
		inst->command = CMD_AREA;
}
