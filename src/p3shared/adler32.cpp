// Adler-32 checksum. A source file of its own: it stands between accel.cpp and area_e.cpp, the CRC functions follow cpu.cpp. File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_checksum.h"

#define ADLER_BASE 65521  // largest prime below 65536

void adler32_reset(unsigned long *adler)
{
	*adler = 1;
}

void adler32_add(unsigned long *adler, const void *data, unsigned int n)
{
	const unsigned char *p = (const unsigned char *)data;
	unsigned long s1 = *adler & 0xffff;
	unsigned long s2 = (*adler >> 16) & 0xffff;
	unsigned int i = 0;
	while (n--) {
		s1 = (s1 + p[i]) % ADLER_BASE;
		s2 = (s2 + s1) % ADLER_BASE;
		i++;
	}
	*adler = (s2 << 16) + s1;
}

unsigned long adler32_finish(unsigned long adler)
{
	return adler;
}
