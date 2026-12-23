#ifndef P3_COLOR_H
#define P3_COLOR_H
#include <stdlib.h>
#include "p3/p3_asm.h"

// Packed colours, red in the lowest byte. p3shared and duke_base have the same out-of-line copies; names are ours.

inline unsigned long rgb_pack(float r, float g, float b)
{
	int ir = round_int(r);
	int ig = round_int(g);
	int ib = round_int(b);
	return (ib << 8 | ig) << 8 | ir;
}

inline unsigned long rgb_clamp(unsigned int r, unsigned int g, unsigned int b)
{
	unsigned int ir = __min(r, 255);
	unsigned int ig = __min(g, 255);
	unsigned int ib = __min(b, 255);
	return (ib << 8 | ig) << 8 | ir;
}

inline unsigned long rgb_clamp(float r, float g, float b)
{
	int ir = round_int(r);
	int ig = round_int(g);
	int ib = round_int(b);
	return rgb_clamp((unsigned int)ir, (unsigned int)ig, (unsigned int)ib);
}

#endif
