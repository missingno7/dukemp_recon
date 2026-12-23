// Script preprocessor: `$$ name = expression' lines set a variable, `$name' inserts its value.
// All names here are ours.
#include "p3/p3_math.h"
#include "p3/p3_defs.h"
#include "p3/p3_render.h"
#include "plugins/loaders.h"

// All with an initializer: the variables stand in .bss in this order.
static char *out_ptr = 0;
static int var_count = 0;
static float var_values[200] = { 0.0f };
static char var_names[200][33] = { 0 };
static int out_total = 0;

static bool preprocess(char *src, int size, char *out, int *out_size, int max_size)
{
	char number[256];
	char token[4096];
	char line[4096];
	text_parser_t *parser = new text_parser_t;
	text_parser_t *line_parser = new text_parser_t;

	parser->set_buffer(src, size);
	while (!parser->finished_reading()) {
		int length = parser->read_line(line, sizeof(line));
		if (!strncmp(line, "$$", 2)) {
			line_parser->set_buffer(line, length);
			line_parser->read_token(token, sizeof(token));
			int index = var_count;
			for (int i = 0; i < var_count; i++) {
				if (!strcmp(var_names[i], token + 2)) {
					index = i;
					var_count--;
					break;
				}
			}
			var_count++;
			v_strncpy(var_names[index], token + 2, 33);
			line_parser->read_token(token, sizeof(token));
			float value = 0;
			int op = 0;
			while (line_parser->read_token(token, sizeof(token))) {
				if (token[0] == '$') {
					int k;
					for (k = 0; k < var_count; k++) {
						if (!strcmp(var_names[k], token + 1))
							break;
					}
					if (k >= var_count)
						warning("<script> warning: referencing uninitialized variable %s", token + 1);
					else {
						switch (op) {
						case 0:
							value += var_values[k];
							break;
						case 1:
							value -= var_values[k];
							break;
						case 2:
							value *= var_values[k];
							break;
						case 3:
							value /= var_values[k];
							break;
						}
					}
				} else if (token[0] == '+' && !token[1])
					op = 0;
				else if (token[0] == '-' && !token[1])
					op = 1;
				else if (token[0] == '*' && !token[1])
					op = 2;
				else if (token[0] == '/' && !token[1])
					op = 3;
				else {
					switch (op) {
					case 0:
						value += v_atof(token);
						break;
					case 1:
						value -= v_atof(token);
						break;
					case 2:
						value *= v_atof(token);
						break;
					case 3:
						value /= v_atof(token);
						break;
					}
				}
			}
			var_values[index] = value;
		} else {
			char *end = line + length;
			char *p = line;
			while (p < end) {
				if (*p == '$') {
					int found = -1;
					for (int i = 0; i < var_count; i++) {
						if (!strncmp(var_names[i], p + 1, strlen(var_names[i]))) {
							found = i;
							break;
						}
					}
					if (found > -1) {
						sprintf(number, "%f", var_values[found]);
						if ((int)strlen(number) + out_total >= max_size)
							goto overflow;
						sprintf(out_ptr, "%s", number);
						out_ptr += strlen(number);
						out_total += strlen(number);
						p += strlen(var_names[found]) + 1;
					} else {
						if (out_total + 1 >= max_size)
							goto overflow;
						*out_ptr = *p;
						out_ptr++;
						p++;
					}
				} else {
					if (out_total + 1 >= max_size)
						goto overflow;
					*out_ptr = *p;
					out_ptr++;
					p++;
					out_total++;
				}
			}
			if (out_total + 2 >= max_size)
				goto overflow;
			sprintf(out_ptr, "\r\n");
			out_total += 2;
			out_ptr += 2;
		}
	}
	delete parser;
	delete line_parser;
	*out_size = out_total;
	return true;

overflow:
	warning("<script> preprocessor size limit hit");
	delete parser;
	delete line_parser;
	return false;
}

bool script_process(char *src, int size, char *out, int *out_size, int max_size)
{
	var_count = 0;
	out_ptr = out;
	out_total = 0;
	return preprocess(src, size, out, out_size, max_size);
}
