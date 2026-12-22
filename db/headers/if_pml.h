#ifndef IF_PML_H
#define IF_PML_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(pml_buffer_flush);  // 3 argument words (call sites)
P3_IF_UNPROVEN(pml_buffer_get);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(pml_flush);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(pml_get_bounds);  // 2 argument words (call sites)
P3_IF_UNPROVEN(pml_localized);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(pml_render);  // 1 argument words (call sites)
P3_IF_UNPROVEN(pml_reset);  // 0 argument words (call sites and callee)
P3_IF_UNPROVEN(pml_rpool);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(pml_scissor);  // 1 argument words (call sites)
P3_IF_UNPROVEN(pml_scissor_pop);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(pml_set_bounds);  // 1 argument words (call sites)
P3_IF_UNPROVEN(pml_set_ref);  // 2 argument words (call sites)

#endif
