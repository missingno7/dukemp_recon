// Meshes of the map geometry. The names of the members are ours; layout from gdata_table_read and from the drawing and collision code of map_e.
#ifndef P3_MESH_H
#define P3_MESH_H
#include "p3_math.h"

class c_item_t;

class mesh_t {
public:
	int unk_0;	// 0x0
	unsigned int max_dist;	// 0x4: not drawn farther away, 0: always
	unsigned int stamp;	// 0x8: map_e::stamp of the last frame that drew it
	c_item_t *shader;	// 0xc: index in the table of the shaders in the file
	c_item_t *lmap;	// 0x10: light map
	int material;	// 0x14
	vec4_t plane;	// 0x18
	vec3_t center;	// 0x28
	float radius;	// 0x34
	unsigned long *colors;	// 0x38
	float *coords[2];	// 0x3c
	vec3_t *normals;	// 0x44
	vec3_t *vertices;	// 0x48
	unsigned short *indexes;	// 0x4c
	unsigned int vertex_count;	// 0x50
	unsigned int index_count;	// 0x54
	unsigned char planar : 1;	// 0x58.0: has an equation
	unsigned char copy_lmap : 1;	// 0x58.1: the colors are not taken from the vertices
	unsigned char always : 1;	// 0x58.2: drawn without the tree of the sectors
	vec3_t control[3];	// 0x5c
};	// size 0x80

// Face of a map polygon; layout: member code, member names ours except where a mangled name shows them.
class vface_t {
public:
    char unk_0[0x4c];
    vec4_t plane;  // 0x4c
    vec3_t normal;  // 0x5c
    char unk_68[0x10];
    unsigned int point_count;  // 0x78
    vec3_t *points[64];  // 0x7c, bound inferred
    char unk_17c[0xc];
    vec3_t offset;  // 0x188
};
#endif
