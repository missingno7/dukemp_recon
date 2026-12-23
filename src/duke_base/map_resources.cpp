// Loaders of the files of a map and the packets of its meshes. File name and all names are ours; see the header.
#include <stddef.h>
#include <malloc.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "game/map_resources.h"
#include "game/gen/map_e.h"
#include "p3/p3_collide.h"
#include "p3/p3_image.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"

#define GET_WORD(b) (unsigned short)(((unsigned short)(b)[1] << 8) + (unsigned short)(b)[0])
#define GET_LONG(b) (((((((b)[3] << 8) + (b)[2]) << 8) + (b)[1]) << 8) + (b)[0])
#define ALIGN4(n) (((n) + 3) & ~3)

void process_lock();	// 0xf95a0
void process_unlock();	// 0xf95b0

inline mesh_t *packet_mesh(const rpacket_t *packet)
{
	return ((mesh_table_t *)ci_get_mem_val(packet->get_item()))->meshes[(unsigned int)packet->user[0]];
}

const vec3_t *map_v_stream(const rpacket_t *packet, const r_proto_t *, unsigned int)
{
	return packet_mesh(packet)->vertices;
}

const unsigned short *map_i_stream(const rpacket_t *packet, const r_proto_t *)
{
	return packet_mesh(packet)->indexes;
}

const vec3_t *map_n_stream(const rpacket_t *packet, const r_proto_t *, unsigned int)
{
	return packet_mesh(packet)->normals;
}

const unsigned long *map_d_stream(const rpacket_t *packet, const r_proto_t *, unsigned int)
{
	return packet_mesh(packet)->colors;
}

const float *map_tc_stream(const rpacket_t *packet, const r_proto_t *, unsigned int layer)
{
	return packet_mesh(packet)->coords[layer];
}

const vec3_t *map_control_points(const rpacket_t *packet)
{
	return packet_mesh(packet)->control;
}

const vec4_t *map_equation(const rpacket_t *packet)
{
	return &packet_mesh(packet)->plane;
}

const vec3_t *map_bound(const rpacket_t *packet, const r_proto_t *, float *radius)
{
	mesh_t *mesh = packet_mesh(packet);
	*radius = mesh->radius;
	return &mesh->center;
}

const unsigned int map_v_count(const rpacket_t *packet)
{
	return packet_mesh(packet)->vertex_count;
}

const unsigned int map_i_count(const rpacket_t *packet)
{
	return packet_mesh(packet)->index_count;
}

const vptrlist_t *map_custom_lights(const rpacket_t *, const r_proto_t *)
{
	return 0;
}

r_packet_driver_t map_packet_driver = {
	"map_e",
	map_i_stream,
	map_v_stream,
	map_n_stream,
	map_d_stream,
	0,
	map_tc_stream,
	0,
	0,
	0,
	map_bound,
	map_custom_lights,
	0,
	0,
	map_control_points,
	map_equation,
	map_v_count,
	map_i_count,
	0,
	0
};

// type, flags (1: changes), size, stride, channel
static sdesc_t map_sdesc[] = {
	{ 1, 0, 12, 0, 0 },
	{ 2, 0, 12, 0, 0 },
	{ 3, 0, 4, 0, 0 },
	{ 4, 0, 8, 0, 0 },
	{ 4, 0, 8, 0, 1 },
	{ 0, 0, 2, 0, 0 },
	{ 3, 1, 4, 0, 0 },
};

static sdesc_t *map_vertex[] = { &map_sdesc[0] };
static sdesc_t *map_normal[] = { &map_sdesc[1] };
static sdesc_t *map_color[] = { &map_sdesc[2] };
static sdesc_t *map_light_color[] = { &map_sdesc[6] };
static sdesc_t *map_coord[] = { &map_sdesc[3], &map_sdesc[4] };
static sdesc_t *map_index[] = { &map_sdesc[5] };

extern const pdesc_t map_mesh_desc = { { { 1, map_index }, { 1, map_vertex }, { 1, map_normal }, { 1, map_color }, { 1, map_coord } } };
extern const pdesc_t map_mesh_light_desc = { { { 1, map_index }, { 1, map_vertex }, { 1, map_normal }, { 1, map_light_color }, { 1, map_coord } } };
extern const pdesc_t map_mesh_lmap_desc = { { { 1, map_index }, { 1, map_vertex }, { 1, map_normal }, { 1, map_color }, { 2, map_coord } } };

void *lightmap_load(c_item_t *item);

void *lightmap_load(c_item_t *item)
{
	char *mem = 0;
	mbio_t in, out;
	struct _stat st;

	if (item->parent) {
		char *base = (char *)ci_get_mem_nofail(item->parent);
		if (!base)
			return 0;
		item->mem_offset += (unsigned long)base;
		mem = (char *)item->mem_data;
		if (item->parent->first_child != item && !(item->group.prev->flags & CIF_MEM_VALID)) {
			item->group.prev->group.next = item->group.next;
			if (item->group.prev->group.next)
				item->group.next->group.prev = item->group.prev;
			item->group.next = item->parent->first_child;
			item->group.next->group.prev = item;
			item->group.prev = 0;
			item->parent->first_child = item;
		}
	} else {
		void *file = vfs_open(item->name, 0, 0666);
		if (!file)
			return 0;
		if (vfs_fstat(file, &st) > 0)
			return 0;
		void *source = mm_alloc_mem(st.st_size);
		if (!source) {
			error("unable to allocate lmap source block");
			return 0;
		}
		vfs_read(file, source, st.st_size);
		vfs_close(file);

		in.open(source, st.st_size);
		unsigned int size = 0;
		unsigned int count = 0;
		unsigned short index;
		while (in.read(&index, sizeof(index))) {
			unsigned char *p = (unsigned char *)in.read(2);
			unsigned short layers = GET_WORD(p);
			for (unsigned short i = 0; i != layers; i++) {
				p = (unsigned char *)in.read(2);
				unsigned short x_size = GET_WORD(p);
				p = (unsigned char *)in.read(2);
				unsigned short y_size = GET_WORD(p);
				in.seek(8, 1);
				unsigned int pixels = x_size * y_size;
				in.seek(pixels * 3, 1);
				size = ALIGN4(size + sizeof(hbmp_t) + pixels * 4);
			}
			count++;
			size = ALIGN4(size);
		}
		char *data = (char *)ci_alloc_mem(item, size);
		in.seek(0, 0);
		out.open(data, size);

		map_e *map = (map_e *)item->user_p;
		int sid = map->server->sid;
		mesh_table_t *table = (mesh_table_t *)ci_get_mem_nofail(map->mesh_item);
		for (unsigned int n = count; n != 0; n--) {
			unsigned char *p = (unsigned char *)in.read(2);
			index = GET_WORD(p);
			p = (unsigned char *)in.read(2);
			unsigned short i = 0;
			unsigned short bitmaps = GET_WORD(p);
			unsigned int layers = bitmaps;
			hbmp_t *last = 0;
			hbmp_t *first = 0;
			for (; i != bitmaps; i++) {
				p = (unsigned char *)in.read(2);
				unsigned short x_size = GET_WORD(p);
				p = (unsigned char *)in.read(2);
				unsigned short y_size = GET_WORD(p);
				p = (unsigned char *)in.read(2);
				unsigned short x_offset = GET_WORD(p);
				p = (unsigned char *)in.read(2);
				unsigned short y_offset = GET_WORD(p);
				p = (unsigned char *)in.read(4);
				int light_index = GET_LONG(p);
				hbmp_t *bitmap = (hbmp_t *)out.write(sizeof(hbmp_t));
				bitmap->x_size = x_size;
				bitmap->y_size = y_size;
				bitmap->x_offset = x_offset;
				bitmap->y_offset = y_offset;
				bitmap->type = (hbmp_type)2;
				bitmap->mip_count = 1;
				bitmap->flags = 5;
				memset(&bitmap->change, 0, sizeof(bitmap->change));
				out.align(4);
				bitmap->surface = out.write(bitmap->y_size * bitmap->x_size * 4);
				unsigned int pixels = bitmap->y_size * bitmap->x_size;
				rgb_rgba((unsigned char *)bitmap->surface, (const unsigned char *)in.read(pixels * 3), pixels);
				if (light_index == -1) {
					bitmap->l.ctrl = 0;
					bitmap->l.stamp = 0;
				} else {
					spawn_search("s=%d?t=%d", sid, 0x40);
					light_e *light;
					while ((light = (light_e *)spawn_search_get()) != 0) {
						if (light->mass.resource_idx == light_index) {
							bitmap->l.ctrl = light;
							bitmap->l.stamp = 0;
							break;
						}
					}
					spawn_search_stop();
					if (!light) {
						bitmap->l.ctrl = 0;
						bitmap->l.stamp = 0;
						error("can't map light controller %ld", light_index);
					}
				}
				if (!first)
					first = bitmap;
				if (last)
					last->next = bitmap;
				bitmap->next = 0;
				last = bitmap;
				out.align(4);
			}
			mesh_t *mesh = table->meshes[index];
			first->change.l = first->x_size;
			first->change.r = 0;
			first->change.t = first->y_size;
			first->change.b = 0;
			c_item_t *child = mm_get_new_anitem();
			process_lock();
			child->ci_ops = &lightmap_child_ops;
			child->size = first->y_size * first->x_size * 4;
			child->mem_offset = (char *)first - data;
			child->flags |= CIF_MEM_FIXED;
			child->im_data = 0;
			child->user_p = (void *)layers;
			ci_add_child(item, child);
			ci_dec_refs(child);
			mesh->lmap = child;
			if (!mesh->copy_lmap)
				mm_memcpy(mesh->colors, first->surface, mesh->vertex_count * 4);
		}
		mm_free_mem(source);
		item->flags |= CIF_MEM_VALID | CIF_MEM_READY;
		ci_mlru_add(item);
	}
	return mem;	// 0 after the first load, the caller reads mem_data
}

void lightmap_move(c_item_t *item, void *mem)
{
	mbio_t bio;
	int offset = (char *)mem - (char *)item->mem_data;

	mm_memcpy(mem, item->mem_data, item->size);
	bio.open(mem, item->size);
	hbmp_t *bitmap;
	while ((bitmap = (hbmp_t *)bio.read(sizeof(hbmp_t))) != 0) {
		bitmap->surface = (char *)bitmap->surface + offset;
		if (bitmap->next)
			bitmap->next = (hbmp_t *)((char *)bitmap->next + offset);
		bio.align(4);
		bio.seek(bitmap->y_size * bitmap->x_size * 4, 1);
		bio.align(4);
	}
	item->mem_data = mem;
	for (c_item_t *child = item->first_child; child && (child->flags & CIF_MEM_VALID); child = child->group.next)
		child->mem_offset += offset;
	V_ASSERT(item->mem_data == mem);  // condition ours
}

void lightmap_destroy(c_item_t *item)
{
	while (item->first_child) {
		c_item_t *child = item->first_child;
		ci_remove_child(child);
		child->flags &= ~CIF_MEM_FIXED;
	}
	if (item->parent) {
		ci_remove_child(item);
		item->flags &= ~CIF_MEM_FIXED;
	}
	process_unlock();
}

void mesh_table_move(c_item_t *item, void *mem)
{
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_nofail(item);
	int offset = (char *)mem - (char *)table;

	int count = table->count;
	for (int i = 0; i < count; i++) {
		mesh_t *mesh = table->meshes[i];
		if (mesh->colors)
			mesh->colors = (unsigned long *)((char *)mesh->colors + offset);
		if (mesh->coords[0])
			mesh->coords[0] = (float *)((char *)mesh->coords[0] + offset);
		if (mesh->coords[1])
			mesh->coords[1] = (float *)((char *)mesh->coords[1] + offset);
		if (mesh->normals)
			mesh->normals = (vec3_t *)((char *)mesh->normals + offset);
		if (mesh->vertices)
			mesh->vertices = (vec3_t *)((char *)mesh->vertices + offset);
		if (mesh->indexes)
			mesh->indexes = (unsigned short *)((char *)mesh->indexes + offset);
		table->meshes[i] = (mesh_t *)((char *)table->meshes[i] + offset);
	}
	mm_memcpy(mem, item->mem_data, item->size);
	item->mem_data = mem;
}

void *mesh_table_load(c_item_t *item)
{
	char path[256];
	struct _stat st;
	void *source = 0;
	map_e *map = (map_e *)item->user_p;

	v_snprintf(path, sizeof(path), "%s/%s", map->path, "textures");
	c_item_t *texture_item = mm_get_resource_fld(path, map, create_texture_table);
	if (!texture_item)
		return 0;
	const char *name = item->name;
	void *file = vfs_open(name, 0, 0666);
	if (!file)
		return 0;
	if (!vfs_fstat(file, &st)) {
		source = mm_alloc_mem(st.st_size);
		if (vfs_read(file, source, st.st_size) != st.st_size) {
			mm_free_mem(source);
			source = 0;
		}
	}
	vfs_close(file);
	if (!source)
		return 0;
	texture_table_t *textures = (texture_table_t *)ci_get_mem_fix(texture_item);
	if (memcmp(source, "GEOM0006", 8)) {
		error("<%s> wrong map version !", name);
		ci_unfix(texture_item);
		mm_free_mem(source);
		return 0;
	}
	unsigned int count = gdata_mesh_count(source);
	void **sizes = (void **)_alloca(count * sizeof(void *));
	int size = gdata_table_size(source, sizes);
	mesh_table_t *table = (mesh_table_t *)ci_alloc_mem(item, size);
	memset(table, 0, size);
	gdata_table_read(table, source, sizes);
	for (unsigned int i = 0; i < count; i++) {
		mesh_t *mesh = (mesh_t *)sizes[i];
		mesh->shader = textures->entries[(int)mesh->shader].item;
		ci_inc_refs(mesh->shader);
	}
	item->flags |= CIF_MEM_VALID | CIF_MEM_READY;
	ci_unfix(texture_item);
	ci_dec_refs(texture_item);
	ci_mlru_add(item);
	mm_free_mem(source);
	return table;
}

void mesh_table_free(c_item_t *item)
{
	mesh_table_t *table = (mesh_table_t *)ci_get_mem_val(item);

	unsigned int count = table->count;
	for (unsigned int i = 0; i < count; i++)
		ci_dec_refs(table->meshes[i]->shader);
	citem_gen_mem_free(item);
}

void *texture_table_load(c_item_t *item)
{
	texture_table_t *table = 0;
	struct _stat st;

	void *file = vfs_open(item->name, 0, 0666);
	if (!file)
		return 0;
	if (!vfs_fstat(file, &st)) {
		table = (texture_table_t *)ci_alloc_mem(item, st.st_size);
		if (vfs_read(file, table, st.st_size) == st.st_size) {
			item->flags |= CIF_MEM_VALID;
			ci_mlru_add(item);
			item->flags |= CIF_MEM_READY;
		} else {
			ci_free_mem(item);
			table = 0;
		}
	}
	vfs_close(file);
	if (!table)
		return 0;
	ci_lock(item);
	int count = table->count;
	for (int i = 0; i < count; i++) {
		texture_entry_t *entry = &table->entries[i];
		entry->item = mm_precache(entry->name);
	}
	ci_unlock(item);
	return table;
}

void texture_table_free(c_item_t *item)
{
	texture_table_t *table = (texture_table_t *)ci_get_mem_nofail(item);

	int count = table->count;
	for (int i = 0; i < count; i++)
		ci_dec_refs(table->entries[i].item);
	citem_gen_mem_free(item);
}

void move_sector_node(sector_node_t *node, int offset)
{
	if (node->back) {
		move_sector_node(node->back, offset);
		move_sector_node(node->front, offset);
		node->back = (sector_node_t *)((char *)node->back + offset);
		node->front = (sector_node_t *)((char *)node->front + offset);
	}
}

void visible_tree_move(c_item_t *item, void *mem)
{
	visible_tree_t *tree = (visible_tree_t *)ci_get_mem_nofail(item);
	int offset = (char *)mem - (char *)tree;
	int count = tree->count;

	for (int i = 0; i < count; i++) {
		move_sector_node(tree->sectors[i]->tree, offset);
		tree->sectors[i]->tree = (sector_node_t *)((char *)tree->sectors[i]->tree + offset);
		tree->sectors[i] = (sector_t *)((char *)tree->sectors[i] + offset);
	}
	tree->sectors = (sector_t **)((char *)tree->sectors + offset);
	move_sector_node((sector_node_t *)tree->root, offset);
	tree->root = (visible_node_t *)((char *)tree->root + offset);
	mm_memcpy(mem, item->mem_data, item->size);
	item->mem_data = mem;
}

int visible_node_size(mbio_t *in);
int sector_node_size(mbio_t *in);
sector_node_t *read_sector_node(mbio_t *in, mbio_t *out);
visible_node_t *read_visible_node(mbio_t *in, mbio_t *out);

void *visible_tree_load(c_item_t *item)
{
	void *source = 0;
	map_e *map = (map_e *)item->user_p;
	struct _stat st;

	void *file = vfs_open(item->name, 0, 0666);
	if (!file)
		return 0;
	if (!vfs_fstat(file, &st)) {
		source = mm_alloc_mem(st.st_size);
		if (vfs_read(file, source, st.st_size) != st.st_size) {
			mm_free_mem(source);
			source = 0;
		}
	}
	vfs_close(file);
	if (!source)
		return 0;

	mbio_t in, out;
	unsigned int count;
	unsigned int i;
	in.open(source, st.st_size);
	in.read(&count, sizeof(count));
	int size = sizeof(visible_tree_t) + count * sizeof(sector_t *);
	for (i = count; i != 0; i--)
		size += sizeof(sector_t) + sector_node_size(&in);
	size += visible_node_size(&in);
	visible_tree_t *tree = (visible_tree_t *)ci_alloc_mem(item, size);
	tree->sectors = (sector_t **)(tree + 1);
	tree->count = count;
	in.seek(4, 0);
	out.open(tree, size);
	out.seek(sizeof(visible_tree_t) + count * sizeof(sector_t *), 0);
	unsigned int n = count;
	for (i = 0; i < n; i++) {
		sector_t *sector = (sector_t *)out.write(sizeof(sector_t));
		tree->sectors[i] = sector;
		memset(sector, 0, sizeof(sector_t));
		sector->objects.init_mm(&map->server->object_mm);
		sector->tree = read_sector_node(&in, &out);
	}
	tree->root = read_visible_node(&in, &out);
	item->flags |= CIF_MEM_VALID | CIF_MEM_READY;
	ci_mlru_add(item);
	mm_free_mem(source);
	return tree;
}

int visible_node_size(mbio_t *in)
{
	bool inner;
	int size;

	in->read(&inner, sizeof(inner));
	if (inner) {
		in->seek(16, 1);
		size = sizeof(visible_node_t) + visible_node_size(in);
		size += visible_node_size(in);
	} else {
		unsigned short count;
		in->read(&count, sizeof(count));
		in->seek(count * 2, 1);
		size = ALIGN4(offsetof(visible_node_t, list.indexes) + count * 2);
	}
	return size;
}

int sector_node_size(mbio_t *in)
{
	bool inner;
	int size;

	in->read(&inner, sizeof(inner));
	in->seek(16, 1);
	if (inner) {
		size = offsetof(sector_node_t, list) + sector_node_size(in);
		size += sector_node_size(in);
	} else {
		unsigned short count;
		in->read(&count, sizeof(count));
		in->seek(count * 2, 1);
		size = ALIGN4(offsetof(sector_node_t, list.indexes) + count * 2);
	}
	return size;
}

sector_node_t *read_sector_node(mbio_t *in, mbio_t *out)
{
	bool inner;

	in->read(&inner, sizeof(inner));
	out->align(4);
	sector_node_t *node = (sector_node_t *)out->tell();
	in->read(&node->center, sizeof(node->center));
	in->read(&node->radius, sizeof(node->radius));
	out->seek(offsetof(sector_node_t, list), 1);
	if (inner) {
		node->back = read_sector_node(in, out);
		node->front = read_sector_node(in, out);
	} else {
		node->back = 0;
		node->front = 0;
		index_list_t *list = &node->list;
		in->read(&list->count, sizeof(list->count));
		in->read(list->indexes, list->count * 2);
		out->seek(2 + list->count * 2, 1);
	}
	return node;
}

visible_node_t *read_visible_node(mbio_t *in, mbio_t *out)
{
	bool inner;

	in->read(&inner, sizeof(inner));
	out->align(4);
	visible_node_t *node = (visible_node_t *)out->tell();
	out->seek(offsetof(visible_node_t, plane), 1);
	if (inner) {
		out->seek(16, 1);
		in->read(node->plane, sizeof(node->plane));
		node->back = read_visible_node(in, out);
		node->front = read_visible_node(in, out);
	} else {
		node->back = 0;
		node->front = 0;
		index_list_t *list = &node->list;
		in->read(&list->count, sizeof(list->count));
		in->read(list->indexes, list->count * 2);
		out->seek(2 + list->count * 2, 1);
	}
	return node;
}

int box_node_size(mbio_t *in);
box_node_t *read_box_node(mbio_t *in, mbio_t *out);

void *box_tree_load(c_item_t *item)
{
	void *source = 0;
	struct _stat st;

	void *file = vfs_open(item->name, 0, 0666);
	if (!file)
		return 0;
	if (!vfs_fstat(file, &st)) {
		source = mm_alloc_mem(st.st_size);
		if (vfs_read(file, source, st.st_size) != st.st_size) {
			mm_free_mem(source);
			source = 0;
		}
	}
	vfs_close(file);
	if (!source)
		return 0;

	mbio_t in, out;
	in.open(source, st.st_size);
	int size = box_node_size(&in);
	in.seek(0, 0);
	void *mem = ci_alloc_mem(item, size);
	out.open(mem, size);
	read_box_node(&in, &out);
	item->flags |= CIF_MEM_VALID;
	ci_mlru_add(item);
	mm_free_mem(source);
	return mem;
}

int box_node_size(mbio_t *in)
{
	bool inner;
	int size;

	in->read(&inner, sizeof(inner));
	in->seek(24, 1);
	if (inner) {
		size = offsetof(box_node_t, next) + box_node_size(in);
		size += box_node_size(in);
	} else {
		unsigned short count;
		in->read(&count, sizeof(count));
		in->seek(count * 4, 1);
		size = ALIGN4(offsetof(box_node_t, triangles) + count * 4);
	}
	return size;
}

box_node_t *read_box_node(mbio_t *in, mbio_t *out)
{
	bool inner;

	in->read(&inner, sizeof(inner));
	out->align(4);
	box_node_t *node = (box_node_t *)out->tell();
	out->seek(offsetof(box_node_t, next), 1);
	in->read(&node->min, sizeof(node->min));
	in->read(&node->max, sizeof(node->max));
	if (inner) {
		node->front = read_box_node(in, out);
		node->back = read_box_node(in, out);
	} else {
		box_leaf_t *leaf = (box_leaf_t *)&node->next;
		node->front = 0;
		node->back = 0;
		leaf->next = 0;
		leaf->count = 0;
		in->read(&leaf->count, 2);
		in->read(node->triangles, leaf->count * 4);
		out->seek(offsetof(box_node_t, triangles) - offsetof(box_node_t, next) + leaf->count * 4, 1);
	}
	return node;
}

void move_box_node(box_node_t *node, int offset)
{
	if (node->front) {
		move_box_node(node->front, offset);
		move_box_node(node->back, offset);
		node->front = (box_node_t *)((char *)node->front + offset);
		node->back = (box_node_t *)((char *)node->back + offset);
	}
}

void box_tree_move(c_item_t *item, void *mem)
{
	ci_get_mem_nofail(item);
	move_box_node((box_node_t *)item->mem_data, (char *)mem - (char *)item->mem_data);
	mm_memcpy(mem, item->mem_data, item->size);
	item->mem_data = mem;
}

c_item_ops lightmap_ops = { lightmap_load, 0, lightmap_move, 0, 0, lightmap_destroy, 1, -1 };
c_item_ops lightmap_child_ops = { 0, 0, 0, 0, 0, (void (*)(c_item_t *))process_unlock, 1, -1 };
c_item_ops mesh_table_ops = { mesh_table_load, mesh_table_free, mesh_table_move, 0, 0, (void (*)(c_item_t *))process_unlock, 1, -1 };
c_item_ops visible_tree_ops = { visible_tree_load, 0, visible_tree_move, 0, 0, (void (*)(c_item_t *))process_unlock, 1, -1 };
c_item_ops box_tree_ops = { box_tree_load, 0, box_tree_move, 0, 0, (void (*)(c_item_t *))process_unlock, 1, -1 };
c_item_ops texture_table_ops = { texture_table_load, texture_table_free, 0, 0, 0, (void (*)(c_item_t *))process_unlock, 1, -1 };

void init_lightmap_ops()
{
	lightmap_child_ops.hw_load = rend_hw_load;
	lightmap_child_ops.hw_free = rend_hw_free;
}

inline c_item_t *new_item(c_item_ops *ops, void *user, const char *name)
{
	c_item_t *item = mm_get_new_item();
	process_lock();
	ci_set_name(item, name);
	item->ci_ops = ops;
	item->user_p = user;
	return item;
}

c_item_t *create_lightmap(void *map, memory_manager *, const char *name)
{
	return new_item(&lightmap_ops, map, name);
}

c_item_t *create_mesh_table(void *map, memory_manager *, const char *name)
{
	return new_item(&mesh_table_ops, map, name);
}

c_item_t *create_visible_tree(void *map, memory_manager *, const char *name)
{
	return new_item(&visible_tree_ops, map, name);
}

c_item_t *create_box_tree(void *map, memory_manager *, const char *name)
{
	return new_item(&box_tree_ops, map, name);
}

c_item_t *create_texture_table(void *map, memory_manager *, const char *name)
{
	return new_item(&texture_table_ops, map, name);
}
