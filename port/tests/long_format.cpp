// Check of port/include/long_format.h; port/tests/run.py format
#include <stdio.h>
#include "../include/long_format.h"

int main()
{
	static const char *const t[][2] = {
		{ "%lu", "%u" }, { "0x%8.8lx: %ld", "0x%8.8x: %d" }, { "%lf %f", "%lf %f" }, { "%lld %llu", "%lld %llu" }, { "100%% loud %s", "100%% loud %s" }, { "%%ld", "%%ld" },
		{ "%-*ld|", "%-*d|" }, { "%[^l]ld", "%[^l]ld" }, { "%", "%" }, { "%l", "%l" }, { "", "" }, { "all hail", "all hail" }, { "%hd%ld", "%hd%d" }, { "%+05li", "%+05i" },
	};
	char buf[64];
	int bad = 0;
	for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
		const char *r = long_format(buf, sizeof(buf), t[i][0]);
		if (strcmp(r, t[i][1])) {
			printf("%s gives %s, not %s\n", t[i][0], r, t[i][1]);
			bad++;
		}
	}
	printf("%d of %d formats\n", (int)(sizeof(t) / sizeof(t[0])) - bad, (int)(sizeof(t) / sizeof(t[0])));
	return bad;
}
