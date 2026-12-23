#include "plugins/psm.h"
#include "plugins/p3_inl.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include "p3/if_vfs.h"
#include "p3/if_message.h"
#include "plugins/byte_order.h"
#include <fcntl.h>
#include <string.h>

#define ALIGN4(n) (((n) + 3) & ~3)

#define PSM_VERSION 4
#define PSA_VERSION 3

static int psm_adata_mem_size(const char *fptr, int file_size);
static psm_adata_t *psm_read_adata(char *mem, const char *fptr);
static void psm_reset_xforms(psm_xform_t *xforms, int count);
static void psm_adata_fix_pointers(psm_adata_t *adata, int diff);

static const vec3_t *psm_pd_vertex(const rpacket_t *pkt, const r_proto_t *p, unsigned int stream)
{
	c_item_t *item = (c_item_t *)p->user[0];
	int part = (int)pkt->user[0];
	psm_inst_t *inst = (psm_inst_t *)ci_get_mem_nofail(item);

	return inst->vertices[part];
}

static const vec3_t *psm_pd_normal(const rpacket_t *pkt, const r_proto_t *p, unsigned int stream)
{
	c_item_t *item = (c_item_t *)p->user[0];
	int part = (int)pkt->user[0];
	psm_inst_t *inst = (psm_inst_t *)ci_get_mem_nofail(item);

	return inst->normals[part];
}

static const vec3_t *psm_pd_bound(const rpacket_t *pkt, const r_proto_t *p, float *radius)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(pkt->get_item());
	psm_part_t *part = &data->parts[(int)pkt->user[0]];

	*radius = part->radius;
	return &part->center;
}

static const float *psm_pd_tex(const rpacket_t *pkt, const r_proto_t *p, unsigned int stream)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(pkt->get_item());
	return (const float *)data->parts[(int)pkt->user[0]].texcoords;
}

static const unsigned short *psm_pd_index(const rpacket_t *pkt, const r_proto_t *p)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(pkt->get_item());
	return data->parts[(int)pkt->user[0]].indices;
}

static const unsigned int psm_pd_v_count(const rpacket_t *pkt)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(pkt->get_item());
	return data->parts[(int)pkt->user[0]].num_vertices;
}

static const unsigned int psm_pd_i_count(const rpacket_t *pkt)
{
	psm_data_t *data = (psm_data_t *)ci_get_mem_nofail(pkt->get_item());
	return data->parts[(int)pkt->user[0]].num_triangles * 3;
}

static r_packet_driver_t psm_pd = {
	"psm",
	psm_pd_index,
	psm_pd_vertex,
	psm_pd_normal,
	NULL,  // d_stream
	NULL,  // s_stream
	psm_pd_tex,
	NULL,  // fc_stream
	NULL,  // matrix_palette
	NULL,  // w_stream
	psm_pd_bound,
	NULL,  // clights
	NULL,  // const_field_u32
	NULL,  // const_field_float
	NULL,  // control_points
	NULL,  // equation
	psm_pd_v_count,
	psm_pd_i_count,
	NULL,  // fetch
	NULL,  // flush
};

// type, flags (1: rebuilt every frame, 2: static), size, stride, channel
static sdesc_t psm_desc_tbl[] = {
	{ 1, 1, 12, 0, 0 },
	{ 2, 1, 12, 0, 0 },
	{ 4, 2,  8, 0, 0 },
	{ 1, 2, 12, 0, 0 },
	{ 2, 2, 12, 0, 0 },
	{ 0, 2,  2, 0, 0 },
};

static sdesc_t *psm_mesh_vertex[] = { &psm_desc_tbl[0] };
static sdesc_t *psm_mesh_normal[] = { &psm_desc_tbl[1] };
static sdesc_t *psm_mesh_coord[] = { &psm_desc_tbl[2] };
static sdesc_t *psm_mesh_vertex_st[] = { &psm_desc_tbl[3] };
static sdesc_t *psm_mesh_normal_st[] = { &psm_desc_tbl[4] };
static sdesc_t *psm_mesh_index[] = { &psm_desc_tbl[5] };

// { index, vertex, normal, -, texture coordinates }: animated and static parts
const pdesc_t psm_mesh_desc[2] = {
	{ {
		{ 1, psm_mesh_index },
		{ 1, psm_mesh_vertex },
		{ 1, psm_mesh_normal },
		{ 0, NULL },
		{ 1, psm_mesh_coord },
	} },
	{ {
		{ 1, psm_mesh_index },
		{ 1, psm_mesh_vertex_st },
		{ 1, psm_mesh_normal_st },
		{ 0, NULL },
		{ 1, psm_mesh_coord },
	} },
};

// Copies the next n bytes of the file to the end of the used memory and points ptr to the copy.
#define READ_BLOCK(ptr, type, n) \
	{ \
		ptr = (type *)mem; \
		size = n; \
		memcpy(mem, fptr, size); \
		fptr += size; \
		mem += ALIGN4(size); \
	}

// The same while the memory for it is still being counted.
#define SKIP_BLOCK(n) \
	{ \
		size = n; \
		fptr += size; \
		mem_size += ALIGN4(size); \
	}

#define FILE_HDR ((psm_header_t *)file)

static void *psm_mem_load(c_item_t *item)
{
	struct _stat st;
	char *file;
	char *fptr;
	char *end;
	char *mem;
	psm_data_t *data;
	unsigned int i, j;
	unsigned int mem_size;
	unsigned int size;
	int version;
	unsigned int num_skeletons;
	unsigned int num_parts;
	int user_tags_len;
	int adata_size;

	void *handle = vfs_open(item->name, _O_RDONLY, 0666);
	if (!handle)
		goto failed;
	if (vfs_fstat(handle, &st) < 0)
		goto close_file;

	file = (char *)mm_alloc_mem(st.st_size);
	if (vfs_read(handle, file, st.st_size) != st.st_size)
		goto free_file;

	end = file + st.st_size;
	fptr = file + sizeof(psm_header_t);
	version = LITTLE_LONG(FILE_HDR->version);
	num_skeletons = LITTLE_LONG(FILE_HDR->skeleton_count);
	num_parts = LITTLE_LONG(FILE_HDR->part_count);
	user_tags_len = LITTLE_LONG(FILE_HDR->user_tags_len);
	if (version != PSM_VERSION) {
		error("<psm> invalid version (file %s)", item->name);
		goto free_file;
	}

	mem_size = sizeof(psm_data_t) + num_skeletons * sizeof(psm_skeleton_t);
	for (i = 0; i < num_skeletons; i++) {
		if (fptr + sizeof(int) > end)
			goto eof;
		unsigned int count = LITTLE_LONG(*(unsigned int *)fptr);
		fptr += sizeof(int);
		SKIP_BLOCK(count * sizeof(psm_xform_t));
		size = count * sizeof(psm_xform_t);
		mem_size += ALIGN4(size);
		SKIP_BLOCK(count);
		SKIP_BLOCK(count * sizeof(float));
		SKIP_BLOCK(count * sizeof(psm_bone_t));
		size = count * sizeof(matrix_t);
		mem_size += ALIGN4(size);
		size = count * sizeof(matrix_t);
		mem_size += ALIGN4(size);
	}

	mem_size += num_parts * sizeof(psm_part_t);
	for (i = 0; i < num_parts; i++) {
		psm_part_t part;
		if (fptr + sizeof(psm_part_file_t) > end)
			goto eof;
		memcpy(&part, fptr, sizeof(psm_part_file_t));
		fptr += sizeof(psm_part_file_t);
		SKIP_BLOCK(part.num_vertices * sizeof(vec3_t));
		SKIP_BLOCK(part.num_weights * part.num_vertices);
		SKIP_BLOCK(part.num_weights * part.num_vertices * sizeof(float));
		SKIP_BLOCK(part.num_vertices * sizeof(vec3_t));
		SKIP_BLOCK(part.num_vertices * sizeof(vec2_t));
		SKIP_BLOCK(part.num_triangles * 3 * sizeof(short));
		SKIP_BLOCK(part.num_triangles * sizeof(short));
	}
	fptr += user_tags_len;
	mem_size += ALIGN4(user_tags_len) + num_parts;
	if (fptr > end) {
eof:
		error("<psm> invalid file format - eof (%s)", item->name);
		goto free_file;
	}

	adata_size = psm_adata_mem_size(fptr, end - fptr);
	if (adata_size < 0)
		goto free_file;

	data = (psm_data_t *)ci_alloc_mem_fix(item, adata_size + mem_size);
	fptr = file;
	mem = (char *)data;
	memcpy(mem, fptr, sizeof(psm_header_t));
	data->version = LITTLE_LONG(data->version);
	data->skeleton_count = LITTLE_LONG(data->skeleton_count);
	data->part_count = LITTLE_LONG(data->part_count);
	data->user_tags_len = LITTLE_LONG(data->user_tags_len);
	fptr += sizeof(psm_header_t);
	mem += sizeof(psm_data_t);

	data->skeletons = (psm_skeleton_t *)mem;
	mem += data->skeleton_count * sizeof(psm_skeleton_t);
	for (i = 0; i < data->skeleton_count; i++) {
		psm_skeleton_t *skel = &data->skeletons[i];

		skel->bone_count = *(unsigned int *)fptr;
		skel->bone_count = LITTLE_LONG(skel->bone_count);
		fptr += sizeof(int);
		READ_BLOCK(skel->base, psm_xform_t, skel->bone_count * sizeof(psm_xform_t));
		skel->ext = (psm_xform_t *)mem;
		mem += ALIGN4(skel->bone_count * sizeof(psm_xform_t));
		psm_reset_xforms(skel->ext, skel->bone_count);
		READ_BLOCK(skel->parents, unsigned char, skel->bone_count);
		READ_BLOCK(skel->scales, float, skel->bone_count * sizeof(float));
		READ_BLOCK(skel->bones, psm_bone_t, skel->bone_count * sizeof(psm_bone_t));
		skel->matrices = (matrix_t *)mem;
		mem += ALIGN4(skel->bone_count * sizeof(matrix_t));
		skel->inv_matrices = (matrix_t *)mem;
		mem += ALIGN4(skel->bone_count * sizeof(matrix_t));

		for (j = 0; j < skel->bone_count; j++) {
			matrix_t t;
			psm_xform_t *base = &skel->base[j];
			matrix_t *inv = &skel->inv_matrices[j];
			matrix_t *m = &skel->matrices[j];

			m->unify();
			base->scale_rotation.get_imatrix(&t);
			*m *= t;
			m->rscale(base->scale);
			base->scale_rotation.get_matrix(&t);
			*m *= t;
			base->rotation.get_matrix(&t);
			*m *= t;
			m->rscale(vec3_t(skel->scales[j], skel->scales[j], skel->scales[j]));
			m->rtranslate(base->position);
			if (skel->parents[j] != 0xff)
				mult_matrix_matrix_lo(m, *m, skel->matrices[skel->parents[j]]);

			inv->unify();
			inv->rtranslate(-base->position);
			inv->rscale(vec3_t(skel->scales[j], skel->scales[j], skel->scales[j]));
			base->rotation.get_imatrix(&t);
			*inv *= t;
			base->scale_rotation.get_imatrix(&t);
			*inv *= t;
			inv->rscale(vec3_t(1.0f / base->scale[0], 1.0f / base->scale[1], 1.0f / base->scale[2]));
			base->scale_rotation.get_matrix(&t);
			*inv *= t;
			if (skel->parents[j] != 0xff)
				mult_matrix_matrix_ro(inv, skel->inv_matrices[skel->parents[j]], *inv);
		}
	}

	data->parts = (psm_part_t *)mem;
	mem += data->part_count * sizeof(psm_part_t);
	for (i = 0; i < data->part_count; i++) {
		psm_part_t *part = &data->parts[i];

		memcpy(part, fptr, sizeof(psm_part_file_t));
		fptr += sizeof(psm_part_file_t);
		part->num_triangles = LITTLE_LONG(part->num_triangles);
		part->num_vertices = LITTLE_LONG(part->num_vertices);
		part->skeleton = LITTLE_LONG(part->skeleton);
		part->num_weights = LITTLE_LONG(part->num_weights);
		READ_BLOCK(part->vertices, vec3_t, part->num_vertices * sizeof(vec3_t));
		READ_BLOCK(part->bones, unsigned char, part->num_weights * part->num_vertices);
		READ_BLOCK(part->weights, float, part->num_weights * part->num_vertices * sizeof(float));
		READ_BLOCK(part->normals, vec3_t, part->num_vertices * sizeof(vec3_t));
		READ_BLOCK(part->texcoords, vec2_t, part->num_vertices * sizeof(vec2_t));
		READ_BLOCK(part->indices, unsigned short, part->num_triangles * 3 * sizeof(short));
		j = part->num_triangles * 3;
		while (--j)
			part->indices[j] = LITTLE_SHORT(part->indices[j]);
		READ_BLOCK(part->surfaces, unsigned short, part->num_triangles * sizeof(short));
		j = part->num_triangles;
		while (--j)
			part->surfaces[j] = LITTLE_SHORT(part->surfaces[j]);

		part->packet = rend_alloc_packet();
		part->packet->desc = &psm_mesh_desc[0];
		part->packet->set_item(item);
		part->packet->driver = &psm_pd;
		part->packet->user[0] = (void *)i;
	}

	{
		int size = data->user_tags_len;
		data->user_tags = mem;
		memcpy(mem, fptr, size);
		fptr += size;
		mem += ALIGN4(size);
	}

	for (i = 0; i < data->skeleton_count; i++) {
		psm_skeleton_t *skel = &data->skeletons[i];

		skel->part_count = 0;
		skel->parts = (unsigned char *)mem;
		for (int k = 0; k < data->part_count; k++) {
			if (data->parts[k].skeleton == i)
				skel->parts[skel->part_count++] = k;
		}
		mem += skel->part_count;
	}

	V_ASSERT(fptr < end);
	data->adata = psm_read_adata(mem, fptr);
	if (!data->adata) {
		error("<psm> error reading animation block (%s)", item->name);
		ci_free_mem(item);
	} else {
		mm_free_mem(file);
		item->flags |= CIF_MEM_VALID;
		ci_unfix(item);
		vfs_close(handle);
		return data;
	}

free_file:
	if (file)
		mm_free_mem(file);
close_file:
	vfs_close(handle);
failed:
	error("<psm> error reading geometry file (%s)", item->name);
	return NULL;
}

// Memory for the animation block of a file, < 0: error.
static int psm_adata_mem_size(const char *fptr, int file_size)
{
	psm_adata_t hdr;
	psm_animation_t anim;
	const char *end = fptr + file_size;
	int size, n;
	unsigned int i, j;

	if (fptr + sizeof(psm_adata_file_t) > end)
		goto eof;
	memcpy(&hdr, fptr, sizeof(psm_adata_file_t));
	fptr += sizeof(psm_adata_file_t);
	if (hdr.version != PSA_VERSION) {
		error("<psa> invalid version");
		return -1;
	}

	size = sizeof(psm_adata_t) + hdr.anim_count * sizeof(psm_animation_t);
	for (i = 0; i < hdr.anim_count; i++) {
		if (fptr + sizeof(psm_animation_file_t) > end)
			goto eof;
		memcpy(&anim, fptr, sizeof(psm_animation_file_t));
		fptr += sizeof(psm_animation_file_t);
		size += anim.num_skeletons * sizeof(psm_track_t);
		for (j = 0; j < anim.num_skeletons; j++) {
			if (fptr + sizeof(int) > end)
				goto eof;
			n = *(int *)fptr;
			fptr += sizeof(int);
			if (fptr + n > end)
				goto eof;
			fptr += n;
			size += ALIGN4(n);
			n = anim.num_frames * n * sizeof(psm_xform_t);
			if (fptr + n > end)
				goto eof;
			fptr += n;
			size += ALIGN4(n);
		}
		n = anim.num_frames * sizeof(float);
		if (fptr + n > end)
			goto eof;
		fptr += n;
		size += ALIGN4(n);
	}
	return size;

eof:
	error("<psa> failed to read animation block - eof");
	return -11;
}

// Not matched yet: the registers of fptr and anim are exchanged, and the original rounds the size of the frames before it copies them.
static psm_adata_t *psm_read_adata(char *mem, const char *fptr)
{
	psm_adata_t *adata = (psm_adata_t *)mem;
	int size;
	unsigned int i, j;

	memcpy(mem, fptr, sizeof(psm_adata_file_t));
	fptr += sizeof(psm_adata_file_t);
	mem += sizeof(psm_adata_t);
	adata->anims = (psm_animation_t *)mem;
	mem += adata->anim_count * sizeof(psm_animation_t);

	for (i = 0; i < adata->anim_count; i++) {
		psm_animation_t *anim = &adata->anims[i];

		memcpy(anim, fptr, sizeof(psm_animation_file_t));
		fptr += sizeof(psm_animation_file_t);
		anim->tracks = (psm_track_t *)mem;
		mem += anim->num_skeletons * sizeof(psm_track_t);
		anim->length = 0;
		for (j = 0; j < anim->num_skeletons; j++) {
			psm_track_t *track = &anim->tracks[j];

			track->bone_count = *(unsigned int *)fptr;
			fptr += sizeof(int);
			READ_BLOCK(track->bones, unsigned char, track->bone_count);
			track->frames = (psm_xform_t *)mem;
			memcpy(track->frames, fptr, anim->num_frames * track->bone_count * sizeof(psm_xform_t));
			fptr += anim->num_frames * track->bone_count * sizeof(psm_xform_t);
			mem += ALIGN4(anim->num_frames * track->bone_count * sizeof(psm_xform_t));
		}
		int times_size = anim->num_frames * sizeof(float);
		anim->frame_times = (float *)mem;
		memcpy(mem, fptr, times_size);
		fptr += times_size;
		mem += ALIGN4(times_size);
		for (j = 0; j < anim->num_frames; j++)
			anim->length += anim->frame_times[j];
	}
	return adata;
}

static void psm_reset_xforms(psm_xform_t *xforms, int count)
{
	for (int i = 0; i < count; i++) {
		xforms[i].position.set(0, 0, 0);
		xforms[i].scale.set(1.0f, 1.0f, 1.0f);
		xforms[i].rotation.set(0, 0, 0, 1.0f);
		xforms[i].scale_rotation.set(0, 0, 0, 1.0f);
	}
}

#define FIX_PTR(p, type) p = (type *)((char *)(p) + diff)

static void psm_memmove(c_item_t *item, void *newaddr)
{
	psm_data_t *data = (psm_data_t *)item->mem_data;
	int diff = (char *)newaddr - (char *)data;
	unsigned int i;

	for (i = 0; i < data->skeleton_count; i++) {
		psm_skeleton_t *skel = &data->skeletons[i];

		// skel->ext and skel->parts are missing in the original too
		FIX_PTR(skel->base, psm_xform_t);
		FIX_PTR(skel->parents, unsigned char);
		FIX_PTR(skel->scales, float);
		FIX_PTR(skel->bones, psm_bone_t);
		FIX_PTR(skel->matrices, matrix_t);
		FIX_PTR(skel->inv_matrices, matrix_t);
	}
	FIX_PTR(data->skeletons, psm_skeleton_t);

	for (i = 0; i < data->part_count; i++) {
		psm_part_t *part = &data->parts[i];

		FIX_PTR(part->vertices, vec3_t);
		FIX_PTR(part->bones, unsigned char);
		FIX_PTR(part->weights, float);
		FIX_PTR(part->normals, vec3_t);
		FIX_PTR(part->texcoords, vec2_t);
		FIX_PTR(part->indices, unsigned short);
		FIX_PTR(part->surfaces, unsigned short);
	}
	FIX_PTR(data->parts, psm_part_t);
	FIX_PTR(data->user_tags, char);
	psm_adata_fix_pointers(data->adata, diff);
	FIX_PTR(data->adata, psm_adata_t);

	memcpy(newaddr, item->mem_data, item->size);
	item->mem_data = newaddr;
}

static void psm_adata_fix_pointers(psm_adata_t *adata, int diff)
{
	for (unsigned int i = 0; i < adata->anim_count; i++) {
		psm_animation_t *anim = &adata->anims[i];

		for (unsigned int j = 0; j < anim->num_skeletons; j++) {
			psm_track_t *track = &anim->tracks[j];

			FIX_PTR(track->bones, unsigned char);
			FIX_PTR(track->frames, psm_xform_t);
		}
		FIX_PTR(anim->tracks, psm_track_t);
		FIX_PTR(anim->frame_times, float);
	}
	FIX_PTR(adata->anims, psm_animation_t);
}

static void psm_mem_free(c_item_t *item)
{
	psm_data_t *data = (psm_data_t *)item->mem_data;

	for (unsigned int i = 0; i < data->part_count; i++)
		data->parts[i].packet->dec_refs();

	citem_gen_mem_free(item);
}

static void *psm_anim_mem_load(c_item_t *item)
{
	struct _stat st;
	char *mem = NULL;
	void *handle = vfs_open(item->name, _O_RDONLY, 0666);

	if (handle) {
		if (vfs_fstat(handle, &st) >= 0) {
			char *file = (char *)mm_alloc_mem(st.st_size);
			if (vfs_read(handle, file, st.st_size) == st.st_size) {
				psm_adata_t *adata = NULL;
				int size = psm_adata_mem_size(file, st.st_size);
				if (size >= 0) {
					mem = (char *)ci_alloc_mem(item, size);
					adata = psm_read_adata(mem, file);
				}
				if (!adata) {
					error("<pska> error reading animation block (%s)", item->name);
					if (mem)
						ci_free_mem(item);
				} else {
					mm_free_mem(file);
					item->flags |= CIF_MEM_VALID;
					item->mem_data = mem;
					ci_mlru_add(item);
					vfs_close(handle);
					return item->mem_data;
				}
			}
			if (file)
				mm_free_mem(file);
		}
		vfs_close(handle);
	}
	return NULL;
}

static void psm_anim_memmove(c_item_t *item, void *newaddr)
{
	psm_adata_fix_pointers((psm_adata_t *)item->mem_data, (char *)newaddr - (char *)item->mem_data);
	memmove(newaddr, item->mem_data, item->size);
	item->mem_data = newaddr;
}

c_item_ops psm_ops = {
	psm_mem_load,
	psm_mem_free,
	psm_memmove,
	NULL,  // hw_load
	NULL,  // hw_free
	(void (*)(c_item_t *))psm_dll_unlock,
	-1,
	-1,
};

c_item_ops psm_anim_ops = {
	psm_anim_mem_load,
	NULL,
	psm_anim_memmove,
	NULL,  // hw_load
	NULL,  // hw_free
	(void (*)(c_item_t *))psm_dll_unlock,
	-1,
	-1,
};

c_item_t *psm_loader(void *user, memory_manager *manager, const char *name)
{
	const char *ext = strrchr(name, '.');

	if (ext && (!strcmp(ext, ".psm") || !strcmp(ext, ".pskm"))) {
		c_item_t *item = mm_get_new_item();
		psm_dll_lock();
		item->ci_ops = &psm_ops;
		item->manager = manager;
		ci_set_name(item, name);
		return item;
	}
	return NULL;
}

c_item_t *psm_anim_loader(void *user, memory_manager *manager, const char *name)
{
	const char *ext = strrchr(name, '.');

	if (ext && (!strcmp(ext, ".psa") || !strcmp(ext, ".pska"))) {
		c_item_t *item = mm_get_new_item();
		psm_dll_lock();
		item->ci_ops = &psm_anim_ops;
		item->manager = manager;
		ci_set_name(item, name);
		return item;
	}
	return NULL;
}
