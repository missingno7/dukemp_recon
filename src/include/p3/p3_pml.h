#ifndef P3_PML_H
#define P3_PML_H
#include "p3_types.h"
#include "p3_math.h"

#pragma pack(push, 1)
class pml_item_t {  // size 0x34; the text follows, and after it one byte with the size of both. Names of the members are ours
public:
    unsigned char field_0[0x14];
    rect_t bounds;           // 0x14
    unsigned char field_24[0xd];
    unsigned char length;    // 0x31  of the text
    unsigned char field_32[2];
};
#pragma pack(pop)

class pml_buffer_t {  // size 0x20, inferred from the member functions; names ours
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
private:
    int size;           // 0x0
    char *position;     // 0x4  where get() reads
    char *end;          // 0x8
    char *buffer;       // 0xc
    int count;          // 0x10
    bool pushed;        // 0x14
    char *old_position; // 0x18
    char *old_end;      // 0x1c
};

#endif
