#ifndef IF_MATERIAL_H
#define IF_MATERIAL_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(material_idx2name);  // 1 argument words (call sites)
P3_IF(unsigned short, material_name2idx, (const char *));  // signature: definition in p3shared and call sites
P3_IF_UNPROVEN(material_get_data);  // 1 argument words (call sites)
P3_IF_UNPROVEN(material_set_data);  // 2 argument words (call sites)
P3_IF_UNPROVEN(material_set_default_data);  // 1 argument words (call sites)
P3_IF_UNPROVEN(material_db_request);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(material_db_release);  // 0 argument words (call sites and callee)

#endif
