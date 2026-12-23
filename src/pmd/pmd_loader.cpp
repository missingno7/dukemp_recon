#include "pmd/pmd_model.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include "p3/if_vfs.h"
#include "p3/if_message.h"
#include "plugins/byte_order.h"
#include <fcntl.h>
#include <string.h>

#define ALIGN4(n) (((n) + 3) & ~3)

static const vec3_t *pmd_pd_vertex(const rpacket_t *pkt, const r_proto_t *p, unsigned int stream)
{
	model_inst_t *inst = (model_inst_t *)((c_item_t *)p->user[0])->get_mem_inval(true);
	return inst->vertices[(int)pkt->user[0]];
}

static const vec3_t *pmd_pd_normal(const rpacket_t *pkt, const r_proto_t *p, unsigned int stream)
{
	model_inst_t *inst = (model_inst_t *)((c_item_t *)p->user[0])->get_mem_inval(true);
	return inst->normals[(int)pkt->user[0]];
}

static const vec3_t *pmd_pd_bound(const rpacket_t *pkt, const r_proto_t *p, float *radius)
{
	int part = (int)pkt->user[0];
	model_inst_t *inst = (model_inst_t *)((c_item_t *)p->user[0])->get_mem_inval(true);

	*radius = inst->radiuses[part];
	return &inst->centers[part];
}

static const float *pmd_pd_tex(const rpacket_t *pkt, const r_proto_t *p, unsigned int stream)
{
	model_inst_t *inst = (model_inst_t *)((c_item_t *)p->user[0])->get_mem_inval(true);
	return (const float *)inst->model_data->texcoords[(int)pkt->user[0]];
}

static const unsigned short *pmd_pd_index(const rpacket_t *pkt, const r_proto_t *p)
{
	model_inst_t *inst = (model_inst_t *)((c_item_t *)p->user[0])->get_mem_inval(true);
	return inst->model_data->tri_indices[(int)pkt->user[0]];
}

static const vptrlist_t *pmd_pd_clights(const rpacket_t *pkt, const r_proto_t *p)
{
	return (const vptrlist_t *)p->user[1];
}

static const unsigned int pmd_pd_v_count(const rpacket_t *pkt)
{
	pmd_header_t *hdr = (pmd_header_t *)pkt->get_item()->get_mem_inval(true);
	int part = (int)pkt->user[0];

	return hdr->parts[part].num_vertices;
}

static const unsigned int pmd_pd_i_count(const rpacket_t *pkt)
{
	pmd_header_t *hdr = (pmd_header_t *)pkt->get_item()->get_mem_inval(true);
	int part = (int)pkt->user[0];

	return hdr->parts[part].num_triangles * 3;
}

static void pmd_pd_fetch(const rpacket_t *pkt, const r_proto_t *p)
{
	((c_item_t *)p->user[0])->get_mem_fix();
}

static void pmd_pd_flush(const rpacket_t *pkt, const r_proto_t *p)
{
	((c_item_t *)p->user[0])->unfix(1);
}

static r_packet_driver_t pmd_pd = {
	"pmd",
	pmd_pd_index,
	pmd_pd_vertex,
	pmd_pd_normal,
	NULL,  // d_stream
	NULL,  // s_stream
	pmd_pd_tex,
	NULL,  // fc_stream
	NULL,  // matrix_palette
	NULL,  // w_stream
	pmd_pd_bound,
	pmd_pd_clights,
	NULL,  // const_field_u32
	NULL,  // const_field_float
	NULL,  // control_points
	NULL,  // equation
	pmd_pd_v_count,
	pmd_pd_i_count,
	pmd_pd_fetch,
	pmd_pd_flush,
};

// type, flags (1: rebuilt every frame, 2: static), size, stride, channel
static sdesc_t pmd_desc_tbl[] = {
	{ 1, 1, 12, 0, 0 },
	{ 2, 1, 12, 0, 0 },
	{ 4, 2,  8, 0, 0 },
	{ 1, 2, 12, 0, 0 },
	{ 2, 2, 12, 0, 0 },
	{ 0, 2,  2, 0, 0 },
};

static sdesc_t *pmd_mesh_vertex[] = { &pmd_desc_tbl[0] };
static sdesc_t *pmd_mesh_normal[] = { &pmd_desc_tbl[1] };
static sdesc_t *pmd_mesh_coord[] = { &pmd_desc_tbl[2] };
static sdesc_t *pmd_mesh_vertex_st[] = { &pmd_desc_tbl[3] };
static sdesc_t *pmd_mesh_normal_st[] = { &pmd_desc_tbl[4] };
static sdesc_t *pmd_mesh_index[] = { &pmd_desc_tbl[5] };

// { index, vertex, normal, -, texture coordinates }: animated and single frame models
static const pdesc_t pmd_mesh_desc[2] = {
	{ {
		{ 1, pmd_mesh_index },
		{ 1, pmd_mesh_vertex },
		{ 1, pmd_mesh_normal },
		{ 0, NULL },
		{ 1, pmd_mesh_coord },
	} },
	{ {
		{ 1, pmd_mesh_index },
		{ 1, pmd_mesh_vertex_st },
		{ 1, pmd_mesh_normal_st },
		{ 0, NULL },
		{ 1, pmd_mesh_coord },
	} },
};

#define FIX_PTR(p, type) p = (type)((char *)(p) + diff)

static void pmd_memmove(c_item_t *item, void *newaddr)
{
	pmd_header_t *hdr = (pmd_header_t *)newaddr;
	int diff = (char *)newaddr - (char *)item->mem_data;
	unsigned int ii;

	mm_memcpy(newaddr, item->mem_data, item->size);

	item->mem_data = newaddr;

	FIX_PTR(hdr->parts, pmd_part_t *);
	FIX_PTR(hdr->animations, pmd_animation_t *);
	FIX_PTR(hdr->user_tags, char *);
	FIX_PTR(hdr->tri_indices, unsigned short **);
	// hdr->tri_tags is missing in the original too
	FIX_PTR(hdr->texcoords, vec2_t **);
	FIX_PTR(hdr->frames, pmd_packed_data_t **);

	for (ii = 0; ii < hdr->num_parts; ii++) {
		FIX_PTR(hdr->tri_indices[ii], unsigned short *);
		FIX_PTR(hdr->tri_tags[ii], unsigned short *);
		FIX_PTR(hdr->texcoords[ii], vec2_t *);
		FIX_PTR(hdr->frames[ii], pmd_packed_data_t *);
	}

	for (ii = 0; ii < hdr->num_animations; ii++) {
		FIX_PTR(hdr->animations[ii].frames, long *);
		FIX_PTR(hdr->animations[ii].times, float *);
	}
}

// The file stores the in-memory structures without the trailing pointers.
#define PMD_FILE_HEADER_SIZE    0x38
#define PMD_FILE_PART_SIZE      0x2c
#define PMD_FILE_ANIMATION_SIZE 0x28

#define FILE_HDR ((pmd_header_t *)pmd_file)

static void *pmd_mem_load(c_item_t *item)
{
	void *handle;
	struct _stat st;
	char *pmd_file;
	char *fptr;
	char *mptr;
	pmd_header_t *hdr;
	pmd_part_t *part;
	pmd_animation_t *anim;
	rpacket_t *packet;
	unsigned int ii;
	unsigned int ss;
	unsigned int num_parts;
	unsigned int num_frames;

	handle = vfs_open(item->name, _O_RDONLY, 0666);
	if (!handle) {
		handle = vfs_open("specials/notfound.pmd", _O_RDONLY, 0666);
		if (!handle) {
			error("<pmd> cannot find model %s", item->name);
			return NULL;
		}
	}

	vfs_fstat(handle, &st);

	pmd_file = (char *)mm_alloc_mem(st.st_size);

	if (vfs_read(handle, pmd_file, st.st_size) != st.st_size)
		goto read_error;

	FILE_HDR->version = LITTLE_LONG(FILE_HDR->version);
	FILE_HDR->num_parts = LITTLE_LONG(FILE_HDR->num_parts);
	FILE_HDR->num_frames = LITTLE_LONG(FILE_HDR->num_frames);
	FILE_HDR->num_animations = LITTLE_LONG(FILE_HDR->num_animations);
	FILE_HDR->user_tags_len = LITTLE_LONG(FILE_HDR->user_tags_len);
	num_parts = FILE_HDR->num_parts;
	num_frames = FILE_HDR->num_frames;
	if (FILE_HDR->version != PMD_VERSION) {
		error("<pmd> incorrect model version (%s)", item->name);
		goto read_error;
	}

	fptr = pmd_file + PMD_FILE_HEADER_SIZE;

	ss = sizeof(pmd_header_t) + ALIGN4(num_parts * sizeof(void *)) * 4;

	for (ii = 0; ii < num_parts; ii++) {
		part = (pmd_part_t *)fptr;
		fptr += PMD_FILE_PART_SIZE;
		ss += sizeof(pmd_part_t) +
			ALIGN4(LITTLE_LONG(part->num_triangles) * 3 * sizeof(short)) +
			ALIGN4(LITTLE_LONG(part->num_triangles) * sizeof(short)) +
			ALIGN4(LITTLE_LONG(part->num_vertices) * num_frames * sizeof(pmd_packed_data_t)) +
			ALIGN4(LITTLE_LONG(part->num_vertices) * sizeof(vec2_t));
	}
	for (ii = 0; ii < FILE_HDR->num_animations; ii++) {
		anim = (pmd_animation_t *)fptr;
		fptr += PMD_FILE_ANIMATION_SIZE;
		ss += sizeof(pmd_animation_t) +
			ALIGN4(LITTLE_LONG(anim->num_frames) * sizeof(long)) +
			ALIGN4(LITTLE_LONG(anim->num_frames) * sizeof(float));
	}
	ss += ALIGN4(FILE_HDR->user_tags_len);

	hdr = (pmd_header_t *)ci_alloc_mem_fix(item, ss);

	fptr = pmd_file;
	mptr = (char *)hdr;

	memcpy(hdr, fptr, PMD_FILE_HEADER_SIZE);
	fptr += PMD_FILE_HEADER_SIZE;
	mptr += sizeof(pmd_header_t);

	hdr->parts = (pmd_part_t *)mptr;
	mptr += ALIGN4(hdr->num_parts * sizeof(pmd_part_t));
	for (ii = 0; ii < hdr->num_parts; ii++) {
		memcpy(&hdr->parts[ii], fptr, PMD_FILE_PART_SIZE);
		fptr += PMD_FILE_PART_SIZE;
		hdr->parts[ii].num_triangles = LITTLE_LONG(hdr->parts[ii].num_triangles);
		hdr->parts[ii].num_vertices = LITTLE_LONG(hdr->parts[ii].num_vertices);
		hdr->parts[ii].flags = LITTLE_LONG(hdr->parts[ii].flags);
	}

	hdr->animations = (pmd_animation_t *)mptr;
	mptr += ALIGN4(hdr->num_animations * sizeof(pmd_animation_t));
	for (ii = 0; ii < hdr->num_animations; ii++) {
		memcpy(&hdr->animations[ii], fptr, PMD_FILE_ANIMATION_SIZE);
		fptr += PMD_FILE_ANIMATION_SIZE;
		hdr->animations[ii].num_frames = LITTLE_LONG(hdr->animations[ii].num_frames);
	}

	hdr->tri_indices = (unsigned short **)mptr;
	mptr += ALIGN4(hdr->num_parts * sizeof(void *));
	hdr->tri_tags = (unsigned short **)mptr;
	mptr += ALIGN4(hdr->num_parts * sizeof(void *));
	hdr->texcoords = (vec2_t **)mptr;
	mptr += ALIGN4(hdr->num_parts * sizeof(void *));
	hdr->frames = (pmd_packed_data_t **)mptr;
	mptr += ALIGN4(hdr->num_parts * sizeof(void *));

	for (ii = 0; ii < hdr->num_parts; ii++) {
		ss = hdr->parts[ii].num_triangles * 3 * sizeof(short);
		hdr->tri_indices[ii] = (unsigned short *)mptr;
		mptr += ALIGN4(ss);
		memcpy(hdr->tri_indices[ii], fptr, ss);
		fptr += ss;

		ss = hdr->parts[ii].num_triangles * sizeof(short);
		hdr->tri_tags[ii] = (unsigned short *)mptr;
		mptr += ALIGN4(ss);
		memcpy(hdr->tri_tags[ii], fptr, ss);
		fptr += ss;

		ss = hdr->parts[ii].num_vertices * hdr->num_frames * sizeof(pmd_packed_data_t);
		hdr->frames[ii] = (pmd_packed_data_t *)mptr;
		mptr += ALIGN4(ss);
		memcpy(hdr->frames[ii], fptr, ss);
		fptr += ss;

		ss = hdr->parts[ii].num_vertices * sizeof(vec2_t);
		hdr->texcoords[ii] = (vec2_t *)mptr;
		mptr += ALIGN4(ss);
		memcpy(hdr->texcoords[ii], fptr, ss);
		fptr += ss;

		packet = rend_alloc_packet();
		hdr->parts[ii].rpacket = packet;

		if (hdr->num_frames > 1)
			packet->desc = &pmd_mesh_desc[0];
		else
			packet->desc = &pmd_mesh_desc[1];
		packet->flags = 1;
		packet->driver = &pmd_pd;
		packet->set_item(item);
		packet->user[0] = (void *)ii;
	}

	for (ii = 0; ii < hdr->num_animations; ii++) {
		ss = hdr->animations[ii].num_frames * sizeof(long);
		hdr->animations[ii].frames = (long *)mptr;
		mptr += ALIGN4(ss);
		memcpy(hdr->animations[ii].frames, fptr, ss);
		fptr += ss;

		ss = hdr->animations[ii].num_frames * sizeof(float);
		hdr->animations[ii].times = (float *)mptr;
		mptr += ALIGN4(ss);
		memcpy(hdr->animations[ii].times, fptr, ss);
		fptr += ss;
	}

	hdr->user_tags = mptr;
	memcpy(hdr->user_tags, fptr, hdr->user_tags_len);

	mm_free_mem(pmd_file);
	item->flags |= CIF_MEM_VALID;
	item->unfix(1);
	vfs_close(handle);
	return hdr;

read_error:
	if (pmd_file)
		mm_free_mem(pmd_file);
	vfs_close(handle);
	error("<pmd> error reading geometry file (%s)", item->name);
	return NULL;
}

static void pmd_mem_free(c_item_t *item)
{
	pmd_header_t *hdr = (pmd_header_t *)item->mem_data;

	for (unsigned int ii = 0; ii < hdr->num_parts; ii++)
		hdr->parts[ii].rpacket->dec_refs();

	citem_gen_mem_free(item);
}


c_item_ops pmd_ops = {
	pmd_mem_load,
	pmd_mem_free,
	pmd_memmove,
	NULL,  // hw_load
	NULL,  // hw_free
	(void (*)(c_item_t *))pmd_dll_unlock,
	-1,
	-1,
};

void pmd_loader_init(void)
{
	ci_makeup_ops(&pmd_ops);
}

c_item_t *pmd_loader(void *loader, memory_manager *mm, const char *name)
{
	char ext[256];
	c_item_t *item;

	v_fnsplit(name, NULL, NULL, ext);
	if (!strcmp(ext, "pmd")) {
		item = mm_get_new_item();
		pmd_dll_lock();

		item->ci_ops = &pmd_ops;
		item->manager = mm;
		ci_set_name(item, name);

		return item;
	}
	return NULL;
}
