#ifndef P3_RECT_H
#define P3_RECT_H
#include "p3_axial.h"

class rect_t {  // size 0x10, CV 0x147f
public:
    float l;  // 0x0
    float r;  // 0x4
    float t;  // 0x8
    float b;  // 0xc
    rect_t(void) {}
    rect_t(float _l, float _r, float _t, float _b) { l = _l; r = _r; t = _t; b = _b; }
    void unite(rect_t *other) { l = __min(l, other->l); b = __min(b, other->b); r = __max(r, other->r); t = __max(t, other->t); }
    float width(void) const { return (float)fabs(l - r); }
    float height(void) const { return (float)fabs(b - t); }
    unsigned char point_inside(float x, float y) const { return x >= l && x < r && y >= t && y < b; }  // bool? body ours
    rect_t &offset(float x, float y) { l += x; r += x; t += y; b += y; return *this; }
    void set(float _l, float _r, float _t, float _b) { l = _l; r = _r; t = _t; b = _b; }
    unsigned char clip(rect_t *); // bool?
};

class srect_t {  // size 0x8, CV 0x1507
public:
    unsigned short l;  // 0x0
    unsigned short t;  // 0x2
    unsigned short r;  // 0x4
    unsigned short b;  // 0x6
};

#endif
