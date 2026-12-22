#define P3_API __declspec(dllexport)
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include <ctype.h>
#include <stdlib.h>

text_parser_t::text_parser_t()
{
	size = 0;
	start = end = "nonsense";
	line = 0;
	last_line = 0;
}

text_parser_t::~text_parser_t()
{
}

void text_parser_t::set_buffer(const void *text, unsigned long length)
{
	size = length;
	start = last_ptr = ptr = (const char *)text;
	end = start + length;
	line = 0;
	last_line = 0;
	skip_whitespace();
}

void text_parser_t::reset()
{
	last_ptr = ptr = start;
	line = 0;
	last_line = 0;
}

void text_parser_t::skip_spaces()
{
	while (ptr < end && (*ptr == ' ' || *ptr == '\t')) {
		ptr++;
		if (ptr >= end)
			break;
		if (*ptr == '\n' || *ptr == '\r')
			break;
	}
}

void text_parser_t::skip_whitespace()
{
	if (ptr >= end)
		return;
	if (*ptr == '#')
		skip_line();
	while (ptr < end && (*ptr == ' ' || *ptr == '\t' || *ptr == '\n' || *ptr == '\r')) {
		if (*ptr == '\n')
			line++;
		ptr++;
		if (ptr < end && *ptr == '#')
			skip_line();
	}
}

void text_parser_t::skip_line()
{
	while (ptr < end && *ptr != '\n')
		ptr++;
}

int text_parser_t::read_char()
{
	last_line = line;
	last_ptr = ptr;
	if (ptr == end)
		return -1;
	return (unsigned char)*ptr++;
}

unsigned long text_parser_t::read_token(char *buf, unsigned long max)
{
	last_line = line;
	last_ptr = ptr;
	unsigned long n = 0;
	skip_whitespace();
	while (ptr < end && *ptr != ' ' && *ptr != '\t' && *ptr != '#' && *ptr != '\r' && *ptr != '\n' && n < max) {
		*buf++ = *ptr++;
		n++;
	}
	*buf = '\0';
	skip_whitespace();
	return n;
}

unsigned long text_parser_t::read_one_line(char *buf, unsigned long max)
{
	last_line = line;
	last_ptr = ptr;
	char *text = buf;
	unsigned long n = 0;
	while (ptr < end && *ptr != '\n' && n < max) {
		*buf++ = *ptr++;
		n++;
	}
	*buf = '\0';
	line++;
	ptr++;
	return strlen(text);
}

unsigned long text_parser_t::read_line(char *buf, unsigned long max)
{
	last_line = line;
	last_ptr = ptr;
	char *text = buf;
	do {
		skip_spaces();
		if (!read_one_line(buf, max) && finished_reading()) {
			*buf = '\0';
			break;
		}
		char *comment = strchr(text, '#');
		if (comment)
			*comment = '\0';
		while (ptr < end && (*ptr == '\r' || *ptr == '\n')) {
			if (*ptr == '\n')
				line++;
			ptr++;
		}
	} while (!*buf);
	v_strclr(buf);
	int n = strlen(buf);
	while (n) {
		if (buf[n - 1] == ' ' || buf[n - 1] == '\t')
			buf[n - 1] = '\0';
		else
			break;
		n--;
	}
	return strlen(buf);
}

// Reads "< x y ... >"; returns the number of elements or -1.
int text_parser_t::read_vector(float *v, int min, int max)
{
	char buf[16];
	char *tail;
	last_line = line;
	last_ptr = ptr;
	if (!read_token(buf, sizeof(buf)))
		return -1;
	if (strcmp(buf, "<"))
		return -1;
	for (int i = 0; ; i++) {
		if (!read_token(buf, sizeof(buf)))
			return -1;
		if (!strcmp(buf, ">")) {
			if (i < min)
				return -1;
			return i;
		}
		if (i >= max)
			return -1;
		v[i] = strtod(buf, &tail);
		if (*tail)
			return -1;
	}
}

int text_parser_t::read_float(float *v, int n)
{
	char buf[16];
	char *tail;
	last_line = line;
	last_ptr = ptr;
	for (int i = 0; i < n; i++) {
		if (!read_token(buf, sizeof(buf)))
			return -1;
		v[i] = strtod(buf, &tail);
		if (*tail)
			return -1;
	}
	return n;
}

int text_parser_t::read_int(int *v, int n, int base)
{
	char buf[16];
	char *tail;
	last_line = line;
	last_ptr = ptr;
	for (int i = 0; i < n; i++) {
		if (!read_token(buf, sizeof(buf)))
			return -1;
		v[i] = strtol(buf, &tail, base);
		if (*tail)
			return -1;
	}
	return i;
}

// quote: the closing quote; ' ' for a bare word; 0: found out from the text.
int text_parser_t::read_string(char *buf, int max, char quote)
{
	last_line = line;
	last_ptr = ptr;
	if (ptr >= end)
		return -1;
	if (!quote) {
		skip_whitespace();
		if (*ptr == '\'') {
			quote = '\'';
			ptr++;
		} else if (*ptr == '"') {
			quote = '"';
			ptr++;
		} else
			quote = ' ';
	} else if (quote == ' ') {
		if (ptr >= end || isspace(*ptr)) {
			skip_whitespace();
			return 0;
		}
	}
	max--;
	for (int n = 0; ptr < end; n++) {
		if (quote == ' ' ? isspace(*ptr) : *ptr == quote) {
			ptr++;
			buf[n] = '\0';
			skip_whitespace();
			return n;
		}
		if (n == max) {
			buf[n] = quote;
			return n + 1;
		}
		char c;
		if (*ptr == '\\' && (quote == ' ' || quote == '"')) {
			ptr++;
			if (ptr >= end)
				break;
			c = *ptr;
		} else
			c = *ptr;
		ptr++;
		buf[n] = c;
	}
	return -1;
}

unsigned long text_parser_t::finished_reading()
{
	return ptr >= end;
}

int text_parser_t::report_current_line()
{
	return line;
}

void text_parser_t::undo_read()
{
	line = last_line;
	ptr = last_ptr;
}

const char *text_parser_t::report_parse_ptr()
{
	return ptr;
}

unsigned long text_parser_t::skip_block()
{
	char buf[0x400];
	int depth = 1;
	while (depth) {
		if (finished_reading())
			return false;
		read_token(buf, sizeof(buf));
		if (!strcmp("{", buf))
			depth++;
		if (!strcmp("}", buf))
			depth--;
	}
	return true;
}

unsigned long text_parser_t::measure_block()
{
	unsigned long n = 0;
	const char *p = ptr;
	if (skip_block())
		n = ptr - p;
	ptr = p;
	return n;
}
