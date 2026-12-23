// Parser of shader files. All names here are ours except those of the types.
// The parse functions have external linkage: shd_parse keeps the cursors it passes by address in registers, which this compiler does only when
// it has seen the called function and that function is not static.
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
			shader->material_idx = material_name2idx(token);
			material_db_release();
		} else
			error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
	}
}

void parse_fog_density(pass_t *pass, inst_t *inst, text_parser_t *parser);

// One layer { ... } of a pass.
void parse_layer(text_parser_t *parser, layer_t *layer, inst_t **insts, c_item_t ***resources, const char *name)
{
	char token[4096];
	arg_t arg;
	inst_t *inst;

	layer->resources = *resources;
	layer->resource_count = 0;
	layer->code = *insts;
	layer->code_size = 0;
	while (parser->read_token(token, sizeof(token))) {
		if (!_strnicmp(token, "{", 1))
			continue;
		if (!_strnicmp(token, "}", 1))
			break;
		if (!_strnicmp(token, "source", 6)) {
			parser->read_line(token, sizeof(token));
			arg.separate(token, ' ', -1, true, false);
			if (arg.argc == 1) {
				if (arg.argv[0][0] == '$') {
					if (!_strnicmp(arg.argv[0] + 1, "lightmap", 8))
						layer->flags |= LAYER_LIGHTMAP | LAYER_NOMIPS | LAYER_NOCOMPRESS;
				} else {
					if (strrchr(arg.argv[0], '/'))
						layer->resources[layer->resource_count++] = mm_precache(arg.argv[0]);
					else {
						char path[64];
						strcpy(path, name);
						strcpy(strrchr(path, '/') + 1, arg.argv[0]);
						layer->resources[layer->resource_count++] = mm_precache(path);
					}
					(*resources)++;
				}
				layer->anim_rate = 0;
			} else {
				layer->anim_rate = v_atof(arg.argv[0]);
				for (int i = 1; i < arg.argc; i++) {
					if (strrchr(arg.argv[i], '/'))
						layer->resources[layer->resource_count++] = mm_precache(arg.argv[i]);
					else {
						char path[64];
						const char *file = arg.argv[i];
						strcpy(path, name);
						strcpy(strrchr(path, '/') + 1, file);
						layer->resources[layer->resource_count++] = mm_precache(path);
					}
					(*resources)++;
				}
				layer->flags |= LAYER_ANIMATED;
			}
		} else if (!_strnicmp(token, "transparent", 11)) {
			layer->flags |= LAYER_TRANSPARENT;
		} else if (!_strnicmp(token, "nocompress", 10)) {
			layer->flags |= LAYER_NOCOMPRESS;
		} else if (!_strnicmp(token, "select", 6)) {
			inst = &layer->code[layer->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			parser->read_token(token, sizeof(token));
			inst->opcode = OP_UVGEN;
			inst->command = CMD_SELECT;
			inst->arg[0].i = v_atoi(token);
		} else if (!_strnicmp(token, "texenv", 6)) {
			parser->read_token(token, sizeof(token));
			if (!strncmp(token, "modulate", 8))
				layer->envmode = ENV_MODULATE;
			else if (!strncmp(token, "replace", 7))
				layer->envmode = ENV_REPLACE;
			else if (!strncmp(token, "replace", 3))
				layer->envmode = ENV_ADD;
		} else if (!_strnicmp(token, "tquality", 8)) {
			parser->read_token(token, sizeof(token));
			if (!strncmp(token, "low", 3))
				layer->texture_quality = TQ_LOW;
			else if (!strncmp(token, "high", 4))
				layer->texture_quality = TQ_HIGH;
			else
				layer->texture_quality = TQ_AUTO;
		} else if (!_strnicmp(token, "minfilter", 9)) {
			parser->read_token(token, sizeof(token));
			layer->min_filter = parse_filter(token);
		} else if (!_strnicmp(token, "magfilter", 9)) {
			parser->read_token(token, sizeof(token));
			layer->mag_filter = parse_filter(token);
		} else if (!_strnicmp(token, "UVMod", 5)) {
			parser->read_token(token, sizeof(token));
			inst = &layer->code[layer->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_UVMOD;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_TURB:
				parser->read_token(token, sizeof(token));
				inst->arg[0].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[1].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[2].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[3].f = v_atof(token);
				break;
			case CMD_SCALE:
			case CMD_SCROLL:
			case CMD_STRETCH:
			case CMD_ROTATE:
				parse_wave(parser, inst);
				parser->read_token(token, sizeof(token));
				inst->arg[4].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[5].f = v_atof(token);
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
		} else if (!_strnicmp(token, "UVGen", 5)) {
			parser->read_token(token, sizeof(token));
			inst = &layer->code[layer->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_UVGEN;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_ENVIRONMENT:
			case CMD_FOG:
				break;
			case CMD_SELECT:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = v_atoi(token);
				break;
			case CMD_PLANE:
				parser->read_token(token, sizeof(token));
				inst->arg[0].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[1].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[2].f = v_atof(token);
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
		} else if (!_strnicmp(token, "clamp", 5)) {
			layer->flags |= LAYER_CLAMP;
		} else if (!_strnicmp(token, "nomips", 6)) {
			layer->flags |= LAYER_NOMIPS;
		} else if (!_strnicmp(token, "mipbias", 7)) {
			parser->read_token(token, sizeof(token));
			inst = &layer->code[layer->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_MIPBIAS;
			inst->arg[0].f = v_atof(token);
		} else
			error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
	}
}

// One pass { ... } of a shader.
void parse_pass(text_parser_t *parser, pass_t *pass, layer_t **layers, inst_t **insts, c_item_t ***resources, const char *name)
{
	char token[4096];
	inst_t *inst;

	pass->layers = *layers;
	pass->layer_count = 0;
	pass->code = *insts;
	pass->code_size = 0;
	while (parser->read_token(token, sizeof(token))) {
		if (!_strnicmp(token, "{", 1))
			continue;
		if (!_strnicmp(token, "}", 1))
			break;
		if (!_strnicmp(token, "cull", 4)) {
			parser->read_token(token, sizeof(token));
			if (!_strnicmp(token, "back", 4))
				pass->flags |= PASS_CULL_BACK;
			else if (!_strnicmp(token, "frontandback", 12))
				pass->flags |= PASS_CULL_BOTH;
			else if (!_strnicmp(token, "frontthenback", 13))
				pass->flags |= PASS_TWO_SIDED;
			else if (!_strnicmp(token, "front", 5))
				pass->flags |= PASS_CULL_FRONT;
			else if (!_strnicmp(token, "none", 4))
				pass->flags &= ~(PASS_CULL_BACK | PASS_CULL_BOTH | PASS_TWO_SIDED | PASS_CULL_FRONT);
		} else if (!_strnicmp(token, "layer", 5)) {
			parse_layer(parser, &pass->layers[pass->layer_count++], insts, resources, name);
			(*layers)++;
		} else if (!_strnicmp(token, "blendfunc", 9)) {
			parser->read_token(token, sizeof(token));
			pass->source = parse_blend(token);
			parser->read_token(token, sizeof(token));
			pass->dest = parse_blend(token);
		} else if (!_strnicmp(token, "depthmask", 9)) {
			parser->read_token(token, sizeof(token));
			if (!_strnicmp(token, "true", 4))
				pass->flags |= PASS_DEPTHMASK;
			else if (!_strnicmp(token, "false", 5))
				pass->flags &= ~PASS_DEPTHMASK;
		} else if (!_strnicmp(token, "depthoffset", 11)) {
			parser->read_token(token, sizeof(token));
			pass->depth_offset = v_atoi(token);
		} else if (!_strnicmp(token, "alphafunc", 9)) {
			parser->read_token(token, sizeof(token));
			pass->alpha = parse_compare(token);
			parser->read_token(token, sizeof(token));
			pass->alpha_ref = v_atof(token);
		} else if (!_strnicmp(token, "depthfunc", 9)) {
			parser->read_token(token, sizeof(token));
			pass->depth = parse_compare(token);
		} else if (!_strnicmp(token, "fogcolor", 8)) {
			parser->read_token(token, sizeof(token));
			inst = &pass->code[pass->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_FOGCOLOR;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_DIRECT:
				parse_color(parser, inst);
				break;
			case CMD_AREA:
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
		} else if (!_strnicmp(token, "fogdensity", 10)) {
			inst = &pass->code[pass->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_FOGDENSITY;
			parse_fog_density(pass, inst, parser);
		} else if (!_strnicmp(token, "ColorGen", 8)) {
			parser->read_token(token, sizeof(token));
			inst = &pass->code[pass->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_COLORGEN;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_IDENTITY:
			case CMD_AREA:
				break;
			case CMD_VERTEX:
			case CMD_EVERTEX:
			case CMD_MCENTER:
			case CMD_MCENTERI:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = 0;
				if (!_stricmp(token, "dynamic"))
					inst->arg[0].i = 1;
				else
					parser->undo_read();
				break;
			case CMD_SELECT:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = v_atoi(token);
				break;
			case CMD_CONST:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = v_atoi(token);
				break;
			case CMD_PCONST:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = v_atoi(token);
				break;
			case CMD_DIRECT:
				parse_color(parser, inst);
				break;
			case CMD_WAVE:
			case CMD_DOT:
			case CMD_DOTABS:
			case CMD_PLANEDOT:
			case CMD_PLANEDOTABS:
				parse_wave(parser, inst);
				parse_color(parser, inst);
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
		} else if (!_strnicmp(token, "ColorMod", 8)) {
			parser->read_token(token, sizeof(token));
			inst = &pass->code[pass->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_COLORMOD;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_IDENTITY:
				break;
			case CMD_VERTEX:
			case CMD_EVERTEX:
			case CMD_MCENTER:
			case CMD_MCENTERI:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = 0;
				if (!_stricmp(token, "dynamic"))
					inst->arg[0].i = 1;
				else
					parser->undo_read();
				break;
			case CMD_DIRECT:
				parse_color(parser, inst);
				break;
			case CMD_WAVE:
			case CMD_DOT:
			case CMD_DOTABS:
			case CMD_PLANEDOT:
			case CMD_PLANEDOTABS:
				parse_wave(parser, inst);
				parse_color(parser, inst);
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
		} else if (!_strnicmp(token, "ColorAdd", 8)) {
			parser->read_token(token, sizeof(token));
			inst = &pass->code[pass->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_COLORADD;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_VERTEX:
			case CMD_EVERTEX:
			case CMD_MCENTER:
			case CMD_MCENTERI:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = 0;
				if (!_stricmp(token, "dynamic"))
					inst->arg[0].i = 1;
				else
					parser->undo_read();
				break;
			case CMD_DIRECT:
				parse_color(parser, inst);
				break;
			case CMD_WAVE:
				parse_wave(parser, inst);
				parse_color(parser, inst);
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
		} else if (!_strnicmp(token, "alphaMod", 8)) {
			parser->read_token(token, sizeof(token));
			inst = &pass->code[pass->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_ALPHAMOD;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_WAVE:
			case CMD_IWAVE:
				parse_wave(parser, inst);
				parse_alpha(parser, inst);
				break;
			case CMD_PLANEDOT:
			case CMD_PLANEDOTABS:
				parse_wave(parser, inst);
				parse_color(parser, inst);
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
		} else if (!_strnicmp(token, "alphaGen", 8)) {
			parser->read_token(token, sizeof(token));
			inst = &pass->code[pass->code_size++];
			memset(inst, 0, sizeof(inst_t));
			(*insts)++;
			inst->opcode = OP_ALPHAGEN;
			inst->command = parse_command(token);
			switch (inst->command) {
			case CMD_IDENTITY:
			case CMD_SELECT:
				parser->read_token(token, sizeof(token));
				inst->arg[0].i = v_atoi(token);
				break;
			case CMD_DIRECT:
				parser->read_token(token, sizeof(token));
				inst->arg[0].f = v_atof(token);
				break;
			case CMD_PLANEDOT:
			case CMD_PLANEDOTABS:
				parse_wave(parser, inst);
				parser->read_token(token, sizeof(token));
				inst->arg[4].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[5].f = v_atof(token);
				parser->read_token(token, sizeof(token));
				inst->arg[6].f = v_atof(token);
				break;
			case CMD_WAVE:
			case CMD_IWAVE:
				parse_wave(parser, inst);
				break;
			case CMD_DOT:
			case CMD_DOTABS:
				parse_wave(parser, inst);
				parse_alpha(parser, inst);
				break;
			default:
				error("unexpected token '%s' in shader %s on line %d", token, name, parser->report_current_line());
				break;
			}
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

// Parses a shader file and packs the passes, layers, instructions and resources behind the shader in one block.
bool shd_parse(c_item_t *item, const char *text, int size, const char *name)
{
	char token[4096];
	layer_t layers[64];
	pass_t passes[64];
	inst_t insts[64];
	c_item_t *resources[64];
	c_item_t **resource = resources;
	shader_t shader;
	pass_t *pass = passes;
	layer_t *layer = layers;
	inst_t *inst = insts;
	text_parser_t parser;
	int i, j;

	memset(&shader, 0, sizeof(shader));
	for (i = 0; i < 64; i++) {
		layer_t *l = &layers[i];
		l->flags = 0;
		l->resource_count = 0;
		l->resources = 0;
		l->envmode = ENV_MODULATE;
		l->min_filter = DEFAULT;
		l->mag_filter = DEFAULT;
		l->texture_quality = TQ_AUTO;
	}
	for (i = 0; i < 64; i++) {
		pass_t *p = &passes[i];
		p->source = ONE;
		p->dest = ZERO;
		p->code = 0;
		p->code_size = 0;
		p->depth = LEQUAL;
		p->depth_offset = 0;
		p->alpha = ALWAYS;
		p->alpha_ref = 0;
		p->flags = PASS_DEPTHMASK | PASS_CULL_BACK;
		p->layer_count = 0;
		p->layers = 0;
		p->fog_mode = FOG_NONE;
		p->density = 0;
	}
	parser.set_buffer(text, size);
	while (parser.read_token(token, sizeof(token))) {
		if (!_strnicmp(token, "common", 6))
			parse_common(&parser, &shader, name);
		else if (!_strnicmp(token, "pass", 4))
			parse_pass(&parser, pass++, &layer, &inst, &resource, name);
	}
	if (!shader.pool) {
		shader.flags |= SHADER_SOLID;
		shader.pool = rend_get_pool("solid");
	}

	int resource_count = resource - resources;
	int resource_size = resource_count * sizeof(c_item_t *);
	int pass_count = pass - passes;
	int layer_count = layer - layers;
	int inst_count = inst - insts;
	int inst_size = inst_count * sizeof(inst_t);
	int pass_size = pass_count * sizeof(pass_t);
	int layer_size = layer_count * sizeof(layer_t);
	int total = sizeof(shader_t) + pass_size + layer_size + inst_size + resource_size;
	shader_t *result = (shader_t *)ci_alloc_mem(item, total);
	memset(result, 0, total);
	*result = shader;
	result->pass_count = pass_count;
	result->resource_count = resource_count;
	result->pool = shader.pool;
	result->pass_table = (pass_t *)(result + 1);
	result->layer_table = (layer_t *)((char *)result->pass_table + pass_size);
	result->code_table = (inst_t *)((char *)result->layer_table + layer_size);
	result->resource_table = (c_item_t **)((char *)result->code_table + inst_size);
	memcpy(result->pass_table, passes, pass_size);
	memcpy(result->layer_table, layers, layer_size);
	memcpy(result->resource_table, resources, resource_size);
	memcpy(result->code_table, insts, inst_size);

	// the pointers still lead into the arrays on the stack
	int inst_delta = (char *)insts - (char *)result->code_table;
	int layer_delta = (char *)layers - (char *)result->layer_table;
	int resource_delta = (char *)resources - (char *)result->resource_table;
	for (i = 0; i < result->pass_count; i++) {
		pass_t *p = &result->pass_table[i];
		p->layers = (layer_t *)((char *)p->layers - layer_delta);
		p->code = (inst_t *)((char *)p->code - inst_delta);
		for (j = 0; j < p->layer_count; j++) {
			layer_t *l = &p->layers[j];
			l->code = (inst_t *)((char *)l->code - inst_delta);
			l->resources = (c_item_t **)((char *)l->resources - resource_delta);
		}
	}
	return true;
}
