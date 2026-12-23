#ifndef IF_PML_H
#define IF_PML_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(void, pml_set_ref, (float, float));
P3_IF(void, pml_set_bounds, (const rect_t *));
P3_IF(void, pml_get_bounds, (const char *, rect_t *));
P3_IF(void, pml_scissor, (const rect_t *));
P3_IF(void, pml_scissor_pop, ());
P3_IF(void, pml_render, (const char *));
P3_IF_UNPROVEN(pml_flush);  // at least 0 argument words (callee)
P3_IF(void, pml_reset, ());
P3_IF_UNPROVEN(pml_rpool);  // at least 0 argument words (callee)
P3_IF(void, pml_buffer_get, (pml_buffer_t *));
P3_IF(void, pml_buffer_flush, (pml_buffer_t *, float, float));
P3_IF(void, pml_localized, (bool));

#endif
