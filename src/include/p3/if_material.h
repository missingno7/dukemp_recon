#ifndef IF_MATERIAL_H
#define IF_MATERIAL_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(const char *, material_idx2name, (unsigned short));
P3_IF(unsigned short, material_name2idx, (const char *));  // signature: definition in p3shared and call sites
P3_IF(material_t *, material_get_data, (unsigned short));
P3_IF(void, material_set_data, (int, material_t *));
P3_IF(void, material_set_default_data, (material_t *));
P3_IF(void, material_db_request, ());
P3_IF(void, material_db_release, ());

#endif
