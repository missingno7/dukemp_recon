// Granny 1.2b (10-4-2000), granny.dll. Basic types and the per-file constants every C++ file of the library starts with.
// The type names granny_real32, granny_real64, granny_uint32, granny_uint8 and granny_bool are original (parameter names of the error log, 0x6e228-0x6e610;
// "granny_uint8 *%s = new granny_uint8[%d]", 0x6f498). The names without prefix and the names of the constants are ours.
#ifndef GRANNY_TYPES_H
#define GRANNY_TYPES_H

typedef float real32;
typedef double real64;
typedef unsigned int uint32;
typedef unsigned char uint8;
typedef unsigned short uint16;
typedef int int32;

// 73 files of the library contain these six initialisers and constants: bit patterns copied into file-static variables at start-up.
static uint32 const Infinity32Bits = 0x7F800000;
static uint32 const Indefinite32Bits = 0xFFC00000;
static uint32 const NegativeInfinity32Bits = 0xFF800000;
static uint32 const Infinity64Bits[2] = {0x00000000, 0x7FF00000};
static uint32 const Indefinite64Bits[2] = {0x00000000, 0xFFF80000};
static uint32 const NegativeInfinity64Bits[2] = {0x00000000, 0xFFF00000};

static real32 const Infinity32 = *(real32 const *)&Infinity32Bits;
static real32 const Indefinite32 = *(real32 const *)&Indefinite32Bits;
static real32 const NegativeInfinity32 = *(real32 const *)&NegativeInfinity32Bits;
static real64 const Infinity64 = *(real64 const *)Infinity64Bits;
static real64 const Indefinite64 = *(real64 const *)Indefinite64Bits;
static real64 const NegativeInfinity64 = *(real64 const *)NegativeInfinity64Bits;

#endif
