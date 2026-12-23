#ifndef PRISM3D_PML_H
#define PRISM3D_PML_H
// Text with markup, as the user interface draws it. Names: export table (pml_*); signatures: inferred from the bodies.
#include "prism3d/prism3d.h"
#include "p3/p3_pml.h"
#include "p3/p3_render.h"

void pml_init();       // name ours
void pml_shutdown();   // name ours
P3_EXPORT void pml_set_ref(float width, float height);
P3_EXPORT void pml_set_bounds(const rect_t *r);
P3_EXPORT void pml_get_bounds(const char *text, rect_t *r);
P3_EXPORT void pml_scissor(const rect_t *r);
P3_EXPORT void pml_scissor_pop();
P3_EXPORT void pml_render(const char *text);
P3_EXPORT void pml_flush();
P3_EXPORT void pml_reset();
P3_EXPORT r_pool_t *pml_rpool();
P3_EXPORT void pml_buffer_get(pml_buffer_t *b);
P3_EXPORT void pml_buffer_flush(pml_buffer_t *b, float x, float y);
P3_EXPORT void pml_localized(bool on);

#endif
