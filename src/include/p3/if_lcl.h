#ifndef IF_LCL_H
#define IF_LCL_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(void, lcl_api_request, ());
P3_IF(void, lcl_api_release, ());
P3_IF(void, lcl_callback, (const char *(*)(const char *)));
P3_IF(const char *, lcl_translate, (const char *, char *, int));

#endif
