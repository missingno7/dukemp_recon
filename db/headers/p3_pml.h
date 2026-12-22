#ifndef P3_PML_H
#define P3_PML_H
#include "p3_types.h"

class pml_buffer_t {  // layout unknown
public:
    P3_API pml_buffer_t(int = 0);  // default arguments: `default constructor closure'
    P3_API ~pml_buffer_t();
    P3_API void append_from(const pml_buffer_t *);
    P3_API void copy_from(const pml_buffer_t *);
    P3_API pml_item_t *get();
    P3_API void get_bounds(rect_t *);
    P3_API pml_item_t *insert(unsigned char);
    P3_API void offset(float, float);
    P3_API void pop_state();
    P3_API void push_state();
    P3_API void reset();
    P3_API void set_position(int, char *);
    P3_API pml_item_t *unget();
};

#endif
