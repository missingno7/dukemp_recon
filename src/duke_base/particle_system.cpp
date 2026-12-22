// Particles of projectiles, dissolving monsters and debris (0xc6330..0xc8090). The file name and all names are ours; see the header.
#include <math.h>
#include "game/particle_system.h"
#include "pmd/engine_inline.h"

// Ours: the shape of the original macro is only known from its code.
#define MAKE_RGBA(r, g, b, a) \
	((((((unsigned char)(a) << 8) | (unsigned char)(r)) << 8 | (unsigned char)(g)) << 8) | (unsigned char)(b))

// Moves, fades and removes the particles; also finds their center.
void particle_system_t::sub_c6a60()
{
	if (particles) {
		psys_particle_t *p = first;
		psys_particle_t *prev = 0;
		center.set(0.0f, 0.0f, 0.0f);
		unsigned int n = 0;
		while (p) {
			p->life -= frame_time;
			if (p->life <= 0.0f) {
				psys_particle_t *next = p->next;
				sub_c6710(p);
				p = next;
				if (prev) {
					prev->next = p;
					prev->prev = p;
				}
			} else {
				switch (p->trail) {
				case 1:
					if (!p->is_trail) {
						p->trail_delay -= frame_time;
						if (p->trail_delay <= 0.0f) {
							p->trail_delay = 0.05f;
							sub_c6750(p);
						}
					}
					break;
				case 2:
					if (!p->is_trail)
						sub_c6970(p);
					break;
				}
				if (p->gravity == true)
					sub_c6d40(&p->velocity);
				switch (p->collision) {
				case 1:
					sub_c6d90(p);
					break;
				case 2:
					sub_c6e70(p);
					break;
				case 3:
					sub_c7110(p);
					break;
				case 4:
					sub_c71f0(p);
					break;
				}
				p->position += p->velocity * frame_time;
				center += p->position;
				n++;
				sub_c75f0(p->position);
				p->size -= p->shrink * frame_time;
				p->rotation = (float)fmod(p->spin * frame_time + p->rotation, 360.0);
				p->alpha -= p->fade * frame_time;
				if (p->alpha < 0.0f)
					p->alpha = 0.0f;
				if (p->alpha > 1.0f)
					p->alpha = 1.0f;
				unsigned long c;
				if (p->additive)
					c = MAKE_RGBA((int)((unsigned char)(color >> 16) * p->alpha), (int)((unsigned char)(color >> 8) * p->alpha), (int)((unsigned char)color * p->alpha), (int)(p->alpha * 255.0f));
				else
					c = ((int)(p->alpha * 255.0f) << 24) | color;
				p->color = c;
				prev = p;
				p = p->next;
			}
		}
		if (n > 0)
			center *= 1.0f / n;
	}
}

bool particle_system_t::sub_c7630()
{
	if (count > 0 || field_284 > 0)
		return true;
	return false;
}

P3_IF(int, skmod_copy_mesh, (c_item_t *, int, void *, unsigned int));

// Memory of a model instance of skmod.dll as this function reads it; names ours.
struct model_inst_t {
	char unk_0[256];
	int part_count;	// 0x100
	char unk_104[16];
	int *vertex_counts;	// 0x114
	int *index_counts;	// 0x118
	char unk_11c[20];
	int *shaders;	// 0x130
};

// Copies the geometry of all parts of a model
void particle_system_t::sub_c76a0(psys_mesh_t *mesh)
{
	if (mesh && mesh->item) {
		model_inst_t *inst = (model_inst_t *)mesh->item->get_mem_fix();
		psys_mesh_part_t *part = mesh->parts;
		int count = inst->part_count;
		for (int i = 0; i < count; i++) {
			int size = skmod_copy_mesh(mesh->item, i, 0, 0);
			if (size > 0) {
				if (!part) {
					part = (psys_mesh_part_t *)mem_sys_alloc(sizeof(psys_mesh_part_t));
					mesh->parts = part;
				} else {
					part->next = (psys_mesh_part_t *)mem_sys_alloc(sizeof(psys_mesh_part_t));
					part = part->next;
				}
				part->next = 0;
				part->index = i;
				part->vertex_count = inst->vertex_counts[i];
				part->index_count = inst->index_counts[i];
				part->size = size;
				part->data = mem_sys_alloc(size);
				part->shader = inst->shaders[i];
				skmod_copy_mesh(mesh->item, part->index, part->data, part->size);
			}
		}
		mesh->item->unfix(1);
	}
}
