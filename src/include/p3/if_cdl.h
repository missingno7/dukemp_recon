#ifndef IF_CDL_H
#define IF_CDL_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(int, cdl_param, (const char *, int));
P3_IF(int, cdl_argc, ());
P3_IF(const char *, cdl_argv, (int));

#endif
