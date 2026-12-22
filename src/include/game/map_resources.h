// Files of a map: geometry (mesh.gdt), light maps, tree of the visible sectors (vtree.bsp), tree of boxes (aabb.bsp)
// and table of shaders (textures). All names are ours except mesh_t, hbmp_t, rpacket_t, c_item_t (CodeView of the engine);
// layout from the readers and from the drawing and collision code of map_e.
#ifndef GAME_MAP_RESOURCES_H
#define GAME_MAP_RESOURCES_H
#include "game/game.h"
#include "p3/p3_memory.h"
#include "p3/p3_render.h"

enum {	// mesh_t::flags
	MESH_PLANAR = 1,	// has an equation
	MESH_COPY_LMAP = 2,	// the colors are not taken from the vertices
	MESH_ALWAYS = 4	// drawn without the tree of the sectors
};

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
	unsigned int flags;	// 0x58
	vec3_t control[1];	// 0x5c: number not known
};

struct mesh_table_t {	// mesh.gdt
	unsigned int count;	// 0x0
	mesh_t *meshes[1];	// 0x4
};

struct texture_entry_t {	// size 0x44, file "textures": number and entries
	char name[64];	// 0x0
	c_item_t *item;	// 0x40
};

struct texture_table_t {
	int count;	// 0x0
	texture_entry_t entries[1];	// 0x4
};

struct index_list_t {	// of a leaf
	unsigned short count;	// 0x0
	unsigned short indexes[1];	// 0x2
};

struct sector_node_t {	// tree of the spheres of a sector
	sector_node_t *front;	// 0x0
	sector_node_t *back;	// 0x4: 0 for a leaf
	vec3_t center;	// 0x8
	float radius;	// 0x14
	index_list_t list;	// 0x18: leaf only, meshes
};

struct sector_t {	// size 0x18
	vptrlist_t objects;	// 0x0
	sector_node_t *tree;	// 0x14
};

struct visible_node_t {	// tree of planes; a leaf lists the sectors that are visible from it, its own first
	visible_node_t *front;	// 0x0
	visible_node_t *back;	// 0x4: 0 for a leaf
	union {
		float plane[4];	// 0x8
		index_list_t list;	// 0x8: leaf only, sectors
	};
};

struct visible_tree_t {	// vtree.bsp
	unsigned int count;	// 0x0
	sector_t **sectors;	// 0x4
	visible_node_t *root;	// 0x8
};

struct box_node_t {	// aabb.bsp
	box_node_t *front;	// 0x0: 0 for a leaf
	box_node_t *back;	// 0x4
	vec3_t min;	// 0x8
	vec3_t max;	// 0x14
	box_node_t *next;	// 0x20: list of the boxes that a search found
	int count;	// 0x24: leaf only
	unsigned int triangles[1];	// 0x28: index of the mesh << 16 | first index of the triangle
};

extern const pdesc_t map_mesh_desc;	// 0x146050
extern const pdesc_t map_mesh_light_desc;	// 0x146078: colors change
extern const pdesc_t map_mesh_lmap_desc;	// 0x1460a0: with coordinates of a light map
extern r_packet_driver_t map_packet_driver;	// 0x178718
extern c_item_ops lightmap_ops;	// 0x1787a8
extern c_item_ops lightmap_child_ops;	// 0x1787c8
extern c_item_ops mesh_table_ops;	// 0x1787e8
extern c_item_ops visible_tree_ops;	// 0x178808
extern c_item_ops box_tree_ops;	// 0x178828
extern c_item_ops texture_table_ops;	// 0x178848

void init_lightmap_ops();	// 0xedd70
c_item_t *create_lightmap(void *map, memory_manager *manager, const char *name);	// 0xedd90
c_item_t *create_mesh_table(void *map, memory_manager *manager, const char *name);	// 0xeddc0
c_item_t *create_visible_tree(void *map, memory_manager *manager, const char *name);	// 0xeddf0
c_item_t *create_box_tree(void *map, memory_manager *manager, const char *name);	// 0xede20
c_item_t *create_texture_table(void *map, memory_manager *manager, const char *name);	// 0xede50

#endif
