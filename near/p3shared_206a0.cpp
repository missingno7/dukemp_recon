// not matched: 9 of 4276 bytes. Behaviour: same instructions as the original, only other scratch registers
// unit: src/p3shared/r_device.cpp
// before: void r_device_t::hw_shd_free(c_item_t *item)
struct build_stream_t {
	unsigned int size;
	sinst_t code[16];
	bool modify;
};

struct build_pass_t {
	unsigned int layer_count;
	build_stream_t s[12];
};

// Compiles the passes of a shader. Layers beyond the texture units of the hardware get passes of their own.
void r_device_t::hw_shd_load(c_item_t *item)
{
	build_pass_t build[8];
	unsigned int n = 0;
	int i, j, k;
	unsigned int p, q;
	sinst_t *inst;
	inst_t *code;
	memset(build, 0, sizeof(build));
	shader_t *shader = (shader_t *)item->get_mem_fix();
	for (i = 0; i < shader->pass_count; i++) {
		pass_t *pass = &shader->pass_table[i];
		bool color_ready = false;
		bool uniform = true;
		build_pass_t *b = &build[n++];
		if (pass->flags & 1)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_DEPTH_TEST, pass, NULL);
		if (pass->depth != 2)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_DEPTH_FUNC, pass, NULL);
		if (pass->alpha)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_ALPHA_FUNC, pass, NULL);
		if (pass->depth_offset)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_DEPTH_OFFSET, pass, NULL);
		if (pass->flags & 0xc)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_CULL, pass, NULL);
		if (pass->source != 1 || pass->dest)
			compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_BLEND, pass, NULL);
		compile_gp(&b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++], OP_VERTEX_ALLOC, NULL);
		inst = &b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++];
		compile_gp(inst, OP_VERTEX_SELECT, NULL);
		inst->buf.stream = 0;
		inst->buf.modify = false;
		compile_gp(&b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++], OP_NORMAL_ALLOC, NULL);
		inst = &b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++];
		compile_gp(inst, OP_NORMAL_SELECT, NULL);
		inst->buf.stream = 0;
		inst->buf.modify = false;
		for (k = 0, code = pass->code; k < pass->code_size; k++, code++) {
			switch (code->opcode) {
			case IC_FOG:
				compile_rs(&b->s[SS_STATE].code[b->s[SS_STATE].size++], OP_FOG, pass, code);
				break;
			case IC_RGBMOD:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_WAVE:
					compile_gp(inst, OP_COLORMOD_WAVE, code);
					break;
				case IG_COLOR:
					compile_gp(inst, OP_COLORMOD_COLOR, code);
					break;
				case IG_AVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORMOD_AVERTEX, code);
					break;
				case IG_EVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORMOD_EVERTEX, code);
					break;
				case IG_MCENTER:
					compile_gp(inst, OP_COLORMOD_MCENTER, code);
					break;
				case IG_MCENTERI:
					compile_gp(inst, OP_COLORMOD_MCENTERI, code);
					break;
				default:
					b->s[SS_COLOR].size--;
					break;
				}
				break;
			case IC_RGBADD:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_WAVE:
					compile_gp(inst, OP_COLORADD_WAVE, code);
					break;
				case IG_COLOR:
					compile_gp(inst, OP_COLORADD_COLOR, code);
					break;
				case IG_AVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORADD_AVERTEX, code);
					break;
				case IG_EVERTEX:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_COLORADD_EVERTEX, code);
					break;
				case IG_MCENTER:
					compile_gp(inst, OP_COLORADD_MCENTER, code);
					break;
				case IG_MCENTERI:
					compile_gp(inst, OP_COLORADD_MCENTERI, code);
					break;
				default:
					b->s[SS_COLOR].size--;
					break;
				}
				break;
			case IC_RGBGEN:
				if (!color_ready) {
					compile_gp(&b->s[SS_COLOR].code[b->s[SS_COLOR].size++], OP_COLORGEN_ALLOC, code);
					color_ready = true;
				}
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_COLOR:
					compile_gp(inst, OP_COLORGEN_COLOR, code);
					break;
				case IG_CONST:
					compile_gp(inst, OP_COLORGEN_CONST, code);
					inst->arg[0].i = code->arg[0].i;
					break;
				case IG_PCONST:
					compile_gp(inst, OP_COLORGEN_PCONST, code);
					inst->arg[0].i = code->arg[0].i;
					break;
				case IG_SELECT:
					compile_gp(inst, OP_COLORGEN_SELECT, code);
					inst->buf.stream = 0;
					uniform = false;
					break;
				case IG_AVERTEX:
					compile_gp(inst, OP_COLORGEN_AVERTEX, code);
					uniform = false;
					goto color_done;
				case IG_EVERTEX:
					compile_gp(inst, OP_COLORGEN_EVERTEX, code);
					uniform = false;
color_done:
					break;
				case IG_MCENTER:
					compile_gp(inst, OP_COLORGEN_MCENTER, code);
					break;
				case IG_MCENTERI:
					compile_gp(inst, OP_COLORGEN_MCENTERI, code);
					break;
				case IG_WAVE:
					compile_gp(inst, OP_COLORGEN_WAVE, code);
					break;
				case IG_IDENTITY:
					compile_gp(inst, OP_COLORGEN_IDENTITY, code);
					break;
				default:
					b->s[SS_COLOR].size--;
					break;
				}
				break;
			case IC_ALPHAGEN:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_COLOR:
					compile_gp(inst, OP_ALPHAGEN_DIRECT, code);
					break;
				case IG_CONST:
					compile_gp(inst, OP_ALPHAGEN_CONST, code);
					break;
				case IG_PCONST:
					compile_gp(inst, OP_ALPHAGEN_PCONST, code);
					break;
				case IG_IWAVE:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_ALPHAGEN_IWAVE, code);
					break;
				case IG_WAVE:
					compile_gp(inst, OP_ALPHAGEN_WAVE, code);
					break;
				case IG_SELECT:
					warning("<rnd> alphagen select not supported, defaulting to stream 0");
					break;
				case IG_ENVIRONMENT:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_ALPHAGEN_ENVIRONMENT, code);
					break;
				}
				break;
			case IC_ALPHAMOD:
				inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
				switch (code->command) {
				case IG_ENVIRONMENT:
					if (uniform) {
						compile_gp(inst, OP_COLOR_EXPAND, code);
						uniform = false;
						inst = &b->s[SS_COLOR].code[b->s[SS_COLOR].size++];
					}
					compile_gp(inst, OP_ALPHAMOD_ENVIRONMENT, code);
					break;
				case IG_WAVE:
					compile_gp(inst, OP_ALPHAMOD_WAVE, code);
					break;
				}
				break;
			}
		}
		int first = 0;
		int unit;
		for (j = 0, unit = 0; j < pass->layer_count; j++, unit++) {
			layer_t *layer = &pass->layers[j];
			bool matrix = true;
			if (j - first + 1 > tmu_count) {
				first = j;
				b = &build[n++];
				b->layer_count = 1;
				unit = 0;
				build_stream_t *s = &b->s[SS_UV];
				compile_gp(&s->code[s->size++], OP_UVGEN_ALLOC, NULL);
				compile_gp(&b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++], OP_VERTEX_ALLOC, NULL);
				inst = &b->s[SS_VERTEX].code[b->s[SS_VERTEX].size++];
				compile_gp(inst, OP_VERTEX_SELECT, NULL);
				inst->buf.stream = 0;
				inst->buf.modify = false;
				compile_gp(&b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++], OP_NORMAL_ALLOC, NULL);
				inst = &b->s[SS_NORMAL].code[b->s[SS_NORMAL].size++];
				compile_gp(inst, OP_NORMAL_SELECT, NULL);
				inst->buf.stream = 0;
				inst->buf.modify = false;
				switch (layer->envmode) {
				case 2:
					inst = &b->s[SS_STATE].code[b->s[SS_STATE].size++];
					compile_rs(inst, OP_BLEND, pass, NULL);
					inst->arg[0].i = 3;
					inst->arg[1].i = 0;
					inst = &b->s[SS_STATE].code[b->s[SS_STATE].size++];
					compile_rs(inst, OP_DEPTH_FUNC, pass, NULL);
					inst->arg[0].i = 3;
					break;
				}
				if (!b->s[SS_COLOR].size) {
					inst = &b->s[SS_TEXTURE].code[b->s[SS_TEXTURE].size++];
					compile_rs(inst, OP_TEXENV, pass, NULL);
					inst->arg[0].i = 1;
				}
			} else {
				b->layer_count++;
				compile_gp(&b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++], OP_UVGEN_ALLOC, NULL);
				if (unit == 0 && !b->s[SS_COLOR].size) {
					inst = &b->s[SS_TEXTURE].code[b->s[SS_TEXTURE].size++];
					compile_rs(inst, OP_TEXENV, pass, NULL);
					inst->arg[0].i = 1;
				} else {
					inst = &b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++];
					compile_rs(inst, OP_TEXENV, pass, NULL);
					inst->arg[0].i = layer->envmode;
				}
			}
			if (layer->flags & 1) {
				inst = &b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++];
				compile_rs(inst, OP_LIGHTMAP, pass, NULL);
				inst->arg[0].i = i;
				inst->arg[1].i = unit;
				inst->arg[2].i = layer->texture_quality;
				inst->arg[3].i = 0x20;
				inst->arg[4].i = 1;
				inst->arg[5].i = 1;
			} else {
				inst = &b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++];
				compile_rs(inst, OP_TEXTURE, pass, NULL);
				inst->arg[0].i = i;
				inst->arg[1].i = unit;
				inst->arg[2].i = layer->texture_quality;
				inst->arg[3].i = layer->flags;
				inst->arg[4].i = layer->min_filter;
				inst->arg[5].i = layer->mag_filter;
			}
			for (k = 0, code = layer->code; k < layer->code_size; k++, code++) {
				switch (code->opcode) {
				case IC_LOD_BIAS:
					compile_rs(&b->s[SS_TEXTURE + unit].code[b->s[SS_TEXTURE + unit].size++], OP_LOD_BIAS, pass, code);
					break;
				case IC_UVGEN:
					inst = &b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++];
					switch (code->command) {
					case IG_UV_SELECT:
						compile_gp(inst, OP_UVGEN_SELECT, code);
						inst->buf.stream = (unsigned char)code->arg[0].i;
						break;
					case IG_UV_TEXCOORD:
						compile_gp(inst, OP_TEXCOORD, code);
						break;
					case IG_UV_ENVIRONMENT:
						compile_gp(inst, OP_UVGEN_ENVIRONMENT, code);
						break;
					default:
						b->s[SS_UV + unit].size--;
						break;
					}
					break;
				case IC_UVMOD:
					inst = &b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++];
					switch (code->command) {
					case IG_UV_SCROLL:
						compile_gp(inst, OP_UVMOD_SCROLL, code);
						matrix = false;
						break;
					case IG_UV_SCALE:
						compile_gp(inst, OP_UVMOD_SCALE, code);
						matrix = false;
						break;
					case IG_UV_STRETCH:
						compile_gp(inst, OP_UVMOD_STRETCH, code);
						matrix = false;
						break;
					case IG_UV_ROTATE:
						compile_gp(inst, OP_UVMOD_ROTATE, code);
						matrix = false;
						break;
					case IG_UV_TURB:
						if (!matrix) {
							compile_gp(inst, OP_UVMOD_MTXOP, code);
							matrix = true;
							inst = &b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++];
						}
						compile_gp(inst, OP_UVMOD_TURB, code);
						break;
					default:
						b->s[SS_UV + unit].size--;
						break;
					}
					break;
				}
			}
			if (!matrix && r_acc_tmatrix->get_value()[0] == '0')
				compile_gp(&b->s[SS_UV + unit].code[b->s[SS_UV + unit].size++], OP_UVMOD_MTXOP, code);
		}
	}
	unsigned int code_size = 0;
	for (p = 0; p < n; p++)
		for (q = 0; q < 12; q++)
			code_size += build[p].s[q].size;
	code_size *= sizeof(sinst_t);
	unsigned int size = sizeof(cshader_t) + code_size + n * sizeof(cspass_t);
	cshader_t *cshader = (cshader_t *)mem_sys_alloc(size);
	memset(cshader, 0, size);
	cshader->pass_count = n;
	cshader->pass = (cspass_t *)((char *)(cshader + 1) + code_size);
	char *out = (char *)(cshader + 1);
	for (p = 0; p < n; p++) {
		cspass_t *cpass = &cshader->pass[p];
		build_pass_t *b = &build[p];
		cpass->layer_count = b->layer_count;
		if (r_acc_envmap->get_value()[0] != '0') {
			for (j = SS_UV; j < SS_UV + b->layer_count; j++) {
				if (b->s[j].code[0].opcode == OP_UVGEN_ENVIRONMENT) {
					for (k = b->s[j].size - 1; k > 0; k--) {
						if (b->s[j].code[0].opcode == OP_UVMOD_TURB)
							b->s[j].code[0].data = r_op_find("uvgen", "environment", 2);
					}
				}
			}
		}
		for (q = 0; q < 12; q++) {

			cpass->s[q].size = b->s[q].size;
			if (b->s[q].size) {
				cpass->s[q].modify = b->s[q].modify;
				int bytes = b->s[q].size * sizeof(sinst_t);
				cpass->s[q].code = (sinst_t *)out;
				memcpy(out, b->s[q].code, bytes);
				out += bytes;
			}
		}
	}
	item->flags |= CIF_HW_VALID;
	item->hw_data = cshader;
	ci_hwlru_add(item);
	process_get("__rend_proc")->lock();
	item->unfix(1);
}
