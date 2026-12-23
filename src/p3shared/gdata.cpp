// Geometry of a map (file mesh.gdt): turns the packed file into a table of mesh_t. Layout of the file from this code, all names of it ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_collide.h"
#include "p3/p3_containers.h"
#include "p3/p3_mesh.h"
#include "heap.h"
#include <string.h>

enum {	// gdata_mesh_t::flags
	GDATA_PLANAR = 1,	// one equation instead of normals
	GDATA_GEOMETRY = 4,
	GDATA_LMAP_COORDS = 0x20,	// second set of coordinates
	GDATA_MATERIAL = 0x100
};

struct gdata_mesh_t {	// size 0x1c
	unsigned long flags;	// 0x0
	unsigned short options;	// 0x4: 1 no vertex colors, control points follow; 2 always drawn
	unsigned short shader;	// 0x6
	unsigned long max_dist;	// 0x8
	vec3_t center;	// 0xc
	float radius;	// 0x18
};

struct gdata_geometry_t {	// size 0x4
	unsigned short vertex_count;	// 0x0
	unsigned short index_count;	// 0x2
};

unsigned int gdata_mesh_count(void *data)
{
	mbio_t in;
	unsigned int count;
	in.open(data, 0x7fffffff);
	in.seek(8, 0);
	in.read(&count, sizeof(count));
	return count;
}

// Bytes of the finished table; offsets receives the place of every mesh in it.
int gdata_table_size(void *data, void **offsets)
{
	mbio_t in;
	unsigned int count, size, i;
	if (memcmp(data, "GEOM0006", 8))
		return -1;
	in.open(data, 0x7fffffff);
	in.seek(8, 1);
	in.read(&count, sizeof(count));
	size = count * sizeof(mesh_t *) + sizeof(count);
	memset(offsets, 0, count * sizeof(void *));
	for (i = 0; i < count; i++) {
		offsets[i] = (void *)size;
		size += sizeof(mesh_t);
		gdata_mesh_t *mesh = (gdata_mesh_t *)in.read(sizeof(gdata_mesh_t));
		if (mesh->flags & GDATA_GEOMETRY) {
			gdata_geometry_t *g = (gdata_geometry_t *)in.read(sizeof(gdata_geometry_t));
			unsigned int vertex_size = 2 * sizeof(vec3_t) + sizeof(unsigned long) + sizeof(vec2_t);
			if (mesh->flags & GDATA_LMAP_COORDS)
				vertex_size += sizeof(vec2_t);
			size += g->vertex_count * vertex_size + g->index_count * sizeof(unsigned short);
			in.seek(g->index_count * sizeof(unsigned short), 1);
			in.seek(g->vertex_count * sizeof(vec3_t), 1);
			in.seek(g->vertex_count * sizeof(unsigned long), 1);
			in.seek(g->vertex_count * sizeof(vec2_t), 1);
			if (mesh->flags & GDATA_LMAP_COORDS)
				in.seek(g->vertex_count * sizeof(vec2_t), 1);
			if (mesh->flags & GDATA_PLANAR)
				in.seek(sizeof(vec4_t), 1);
			else
				in.seek(g->vertex_count * sizeof(vec3_t), 1);
			if (mesh->options & 1)
				in.seek(3 * sizeof(vec3_t), 1);
		}
		if (mesh->flags & GDATA_MATERIAL)
			in.seek(sizeof(unsigned short), 1);
		size = (size + 7) & ~3;
	}
	return size;
}

void gdata_table_read(void *table, void *data, void **offsets)
{
	mbio_t in, out;
	unsigned int count, total, i;
	int j;
	in.open(data, 0x7fffffff);
	in.seek(8, 1);
	in.read(&count, sizeof(count));
	total = count;
	for (i = 0; i < count; i++)
		offsets[i] = (char *)table + (int)offsets[i];
	out.open(table, 0x7fffffff);
	out.write(&total, sizeof(total));
	out.write(offsets, count * sizeof(void *));
	in.open(data, 0x7fffffff);
	in.seek(12, 0);
	for (i = 0; i < count; i++) {
		mesh_t *mesh = (mesh_t *)offsets[i];
		out.open(mesh, 0x7fffffff);
		out.seek(sizeof(mesh_t), 1);
		gdata_mesh_t *m = (gdata_mesh_t *)in.read(sizeof(gdata_mesh_t));
		mesh->center = m->center;
		mesh->radius = m->radius;
		mesh->max_dist = m->max_dist;
		if (m->options & 1)
			mesh->copy_lmap = 1;
		if (m->options & 2)
			mesh->always = 1;
		mesh->shader = (c_item_t *)m->shader;
		if (m->flags & GDATA_GEOMETRY) {
			gdata_geometry_t *g = (gdata_geometry_t *)in.read(sizeof(gdata_geometry_t));
			mesh->vertex_count = g->vertex_count;
			mesh->index_count = g->index_count;
			mesh->indexes = (unsigned short *)out.write(in.read(g->index_count * sizeof(unsigned short)), g->index_count * sizeof(unsigned short));
			out.set((void *)(((unsigned int)out.tell() + 3) & ~3));
			mesh->vertices = (vec3_t *)out.write(in.read(g->vertex_count * sizeof(vec3_t)), g->vertex_count * sizeof(vec3_t));
			mesh->colors = (unsigned long *)out.write(in.read(g->vertex_count * sizeof(unsigned long)), g->vertex_count * sizeof(unsigned long));
			mesh->coords[0] = (float *)out.write(in.read(g->vertex_count * sizeof(vec2_t)), g->vertex_count * sizeof(vec2_t));
			if (m->flags & GDATA_LMAP_COORDS)
				mesh->coords[1] = (float *)out.write(in.read(g->vertex_count * sizeof(vec2_t)), g->vertex_count * sizeof(vec2_t));
			if (m->flags & GDATA_PLANAR) {
				mesh->planar = 1;
				mesh->normals = (vec3_t *)out.tell();
				in.read(&mesh->plane, sizeof(vec4_t));
				for (j = 0; j < g->vertex_count; j++)
					out.write(&mesh->plane, sizeof(vec3_t));
			} else
				mesh->normals = (vec3_t *)out.write(in.read(g->vertex_count * sizeof(vec3_t)), g->vertex_count * sizeof(vec3_t));
			if (m->options & 1)
				in.read(mesh->control, sizeof(mesh->control));
		}
		if (m->flags & GDATA_MATERIAL) {
			unsigned short material;
			in.read(&material, sizeof(material));
			mesh->material = material;
		}
	}
}
