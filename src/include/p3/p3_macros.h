#ifndef P3_MACROS_H
#define P3_MACROS_H
#include "p3_types.h"
#include <math.h>

// Component macros. Their existence and do/while(0) shape are visible in p3builder.exe (an unoptimized build); the names are ours.
#define V3_COPY(d, s)     { (d)[0] = (s)[0]; (d)[1] = (s)[1]; (d)[2] = (s)[2]; }
#define V3_ADD(d, a, b)   do { (d)[0] = (a)[0] + (b)[0]; (d)[1] = (a)[1] + (b)[1]; (d)[2] = (a)[2] + (b)[2]; } while (0)
#define V3_SUB(d, a, b)   do { (d)[0] = (a)[0] - (b)[0]; (d)[1] = (a)[1] - (b)[1]; (d)[2] = (a)[2] - (b)[2]; } while (0)
#define V3_SCALE(d, a, f) do { (d)[0] = (a)[0] * (f); (d)[1] = (a)[1] * (f); (d)[2] = (a)[2] * (f); } while (0)
#define V3_MUL(d, f)      do { (d)[0] *= f; (d)[1] *= f; (d)[2] *= f; } while (0)
#define V3_INC(d, s)      do { (d)[0] += (s)[0]; (d)[1] += (s)[1]; (d)[2] += (s)[2]; } while (0)
#define V3_DEC(d, s)      do { (d)[0] -= (s)[0]; (d)[1] -= (s)[1]; (d)[2] -= (s)[2]; } while (0)
#define V3_DOT(a, b)      ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])
#define V3_DIST2(a, b)    (((a)[0] - (b)[0]) * ((a)[0] - (b)[0]) + ((a)[1] - (b)[1]) * ((a)[1] - (b)[1]) + ((a)[2] - (b)[2]) * ((a)[2] - (b)[2]))

#define V_MIN(a, b)      ((float)(a) < (float)(b) ? (float)(a) : (float)(b))
#define V_MAX(a, b)      ((float)(a) > (float)(b) ? (float)(a) : (float)(b))

#define DEG2RAD(a) ((a) * 0.01745329251994f)
#define RAD2DEG(a) ((a) * 57.295777918682049)

#ifndef V_ABS
#define V_ABS(x) ((x) < 0 ? -(x) : (x))
#endif

#endif
