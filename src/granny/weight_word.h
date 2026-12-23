// One word of the weights of a mesh: a number or a weight. Names ours.
#ifndef GRANNY_WEIGHT_WORD_H
#define GRANNY_WEIGHT_WORD_H
#include "granny/granny_types.h"

// Runs of points, one after the other: number of points to skip, number of points, one real32 per point.
union weight_word {
	uint32 Number;
	real32 Weight;
};

#endif
