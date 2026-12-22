#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "p3/p3_defs.h"
#include "p3/if_cvar.h"
#include <ctype.h>
#include <string.h>

// Splits a line into words. Words may be quoted; with escape a backslash protects the next character, with expand
// $name and ${name} stand for the value of a console variable. A negative length means the whole text.
bool arg_t::separate(const char *text, char separator, int length, bool escape, bool expand)
{
	char quote = '\0';
	int n = length >= 0 ? length : strlen(text);
	argc = 0;
	char *d = buf;
	for (const char *s = text; n > 0; s++, n--) {
		if (!quote || quote == ' ') {
			if (*s == separator || (separator == ' ' && *s == '\t')) {
				if (quote == ' ') {
					quote = '\0';
					*d++ = '\0';
				}
				continue;
			}
			if (!quote) {
				if (argc == MAX_ARGS)
					goto overflow;
				if (d - buf == BUF_SIZE)
					goto overflow;
				argv[argc++] = d;
			}
			if (*s == '\'') {
				quote = '\'';
				continue;
			}
			if (*s == '"') {
				quote = '"';
				continue;
			}
			quote = ' ';
		} else if (quote == *s) {
			quote = ' ';
			continue;
		}
		if (quote != '\'') {
			if (*s == '\\' && escape) {
				s++;
				if (!--n) {
					*d++ = '\0';
					break;
				}
			} else if (*s == '$' && expand) {
				char name[32];
				char *p = name;
				n--;
				s++;
				if (*s == '{') {
					for (s++, n--; n > 0; s++, n--) {
						if (*s == '}')
							break;
						*p++ = *s;
						if (p - name == sizeof(name) - 1)
							break;
					}
				} else {
					for (; n > 0; s++, n--) {
						if (!isalnum(*s) && *s != '_')
							break;
						*p++ = *s;
						if (p - name == sizeof(name) - 1)
							break;
					}
					s--;
					n++;
				}
				*p = '\0';
				if (name[0]) {
					cvar_t *var = ((cvar_t *(__cdecl *)(const char *))cvar_get)(name);
					if (var) {
						int size = strlen(var->get_value());
						if (d - buf + size >= BUF_SIZE)
							goto overflow;
						memcpy(d, var->get_value(), size);
						d += size;
					}
				}
				continue;
			}
		}
		*d++ = *s;
		if (d - buf == BUF_SIZE)
			goto overflow;
	}
	if (quote)
		*d++ = '\0';
	return true;
overflow:
	buf[BUF_SIZE - 1] = '\0';
	return false;
}
