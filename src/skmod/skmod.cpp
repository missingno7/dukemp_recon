// Skeletal models: instances, animations, poses and the render packet driver.
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <float.h>
#include "p3/p3_math.h"
#include "plugins/plugin.h"
#include "plugins/p3_inl.h"
#include "plugins/granny.h"
#include "plugins/skmod.h"
#include "p3/if_message.h"
#include "p3/if_vfs.h"
#include "p3/if_rend.h"
#include "p3/p3_system.h"

#define SKMOD_API extern "C" __declspec(dllexport)


void skmod_lock();
void skmod_unlock();

struct skmod_model_t {  // size 0x54
	granny_model_t model;      // 0x0
	int refs;                  // 0x8
	char **textures;           // 0xc
	int texture_count;         // 0x10
	char name[64];             // 0x14
};

struct skmod_anim_t {  // size 0x50
	granny_animation_t anim;   // 0x0
	int refs;                  // 0x8
	unsigned char hash;        // 0xc
	char name[64];             // 0xd
};

struct skmod_inst_t {  // size 0x140
	int current;               // 0x0  rendering state held in `state', -1: none
	skmod_model_t *model;      // 0x4
	granny_sequence_t sequence;   // 0x8
	granny_state_t state;      // 0x10
	granny_rendering_t rendering; // 0xdc
	bool unk_e4;               // 0xe4
	int control;               // 0xe8  last played animation
	vec3_t center;             // 0xec
	float radius;              // 0xf8
	c_item_t *item;            // 0xfc
	unsigned int part_count;   // 0x100
	unsigned int visible_count;   // 0x104
	int unk_108;               // 0x108
	int bucket;                // 0x10c
	unsigned int light_limit;  // 0x110
	unsigned int *v_counts;    // 0x114
	unsigned int *i_counts;    // 0x118
	unsigned long *colors;     // 0x11c
	vec2_t **tc_buffers;       // 0x120  owned
	vec2_t **tcoords;          // 0x124
	const char **part_names;   // 0x128
	bool *visible;             // 0x12c
	c_item_t **shaders;        // 0x130
	rpacket_t **s_packets;     // 0x134
	rpacket_t **d_packets;     // 0x138
	float *times;              // 0x13c
};

static float base_axes[9] = {
	1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f,
	0.0f, 1.0f, 0.0f
};

// All with an initializer: the variables stand in .bss in this order.
static vptrlist_t *skmod_models[256] = { 0 };
static char part_name[256] = "";
static granny_context_t granny = 0;
static float base_origin[3] = { 0.0f, 0.0f, 0.0f };  // no vec3_t: skmod.dll has no dynamic initialisation
static void *pool_solid = 0;
static void *pool_translucent = 0;
static void *pool_semitranslucent = 0;
static vptrlist_t *skmod_anims = 0;
static bmem_manager *skmod_mm = 0;
static int open_level = 0;

inline void skmod_error(int err)
{
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> granny error - %s", text);
	}
}

static const vec3_t *skmod_v_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int index)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	return inst->state.vertices;
}

static const vec3_t *skmod_n_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int index)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	return inst->state.normals;
}

static const vec3_t *skmod_bound(const rpacket_t *packet, const r_proto_t *proto, float *radius)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	*radius = inst->radius;
	return &inst->center;
}

static const float *skmod_tc_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int index)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	return (const float *)inst->tc_buffers[(int)packet->user[0]];
}

static const unsigned long *skmod_d_stream(const rpacket_t *packet, const r_proto_t *proto, unsigned int index)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	return (const unsigned long *)inst->colors[(int)packet->user[0]];
}

static const unsigned short *skmod_i_stream(const rpacket_t *packet, const r_proto_t *proto)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	return inst->state.indices;
}

static const unsigned int skmod_v_count(const rpacket_t *packet)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	return inst->v_counts[(int)packet->user[0]];
}

static const unsigned int skmod_i_count(const rpacket_t *packet)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	return inst->i_counts[(int)packet->user[0]];
}

static void skmod_fetch(const rpacket_t *packet, const r_proto_t *proto)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	if (inst->current < 0) {
		int err = GrannyLockSequenceForRendering(inst->sequence, 0x39, &inst->rendering);
		if (err) {
			skmod_error(err);
			return;
		}
	} else if (inst->current < (int)proto->user[0]) {
		GrannyUnlockRenderingState(&inst->state);
	}
	while (inst->current < (int)proto->user[0]) {
		skmod_error(GrannyLockNextRenderingState(inst->rendering, &inst->state));
		inst->current++;
		GrannyUnlockRenderingState(&inst->state);
	}
}

static void skmod_flush(const rpacket_t *packet, const r_proto_t *proto)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_val(packet->get_item());
	if (inst->current >= 0) {
		GrannyUnlockRenderingState(&inst->state);
		GrannyUnlockRendering(inst->rendering);
		inst->current = -1;
	}
}

static r_packet_driver_t skmod_driver = {
	"granny", skmod_i_stream, skmod_v_stream, skmod_n_stream, skmod_d_stream, 0, skmod_tc_stream, 0, 0, 0,
	skmod_bound, 0, 0, 0, 0, 0, skmod_v_count, skmod_i_count, skmod_fetch, skmod_flush
};

// type, flags (1: rebuilt every frame, 2: static), size, stride, channel
static sdesc_t skmod_desc_tbl[] = {
	{ 1, 1, 12, 0, 0 },
	{ 2, 1, 12, 0, 0 },
	{ 4, 2,  8, 0, 0 },
	{ 1, 2, 12, 0, 0 },
	{ 2, 2, 12, 0, 0 },
	{ 0, 2,  2, 0, 0 },
};

static sdesc_t *skmod_mesh_vertex[] = { &skmod_desc_tbl[0] };
static sdesc_t *skmod_mesh_normal[] = { &skmod_desc_tbl[1] };
static sdesc_t *skmod_mesh_coord[] = { &skmod_desc_tbl[2] };
static sdesc_t *skmod_mesh_vertex_st[] = { &skmod_desc_tbl[3] };
static sdesc_t *skmod_mesh_normal_st[] = { &skmod_desc_tbl[4] };
static sdesc_t *skmod_mesh_index[] = { &skmod_desc_tbl[5] };

// { index, vertex, normal, -, texture coordinates }: the streams shared by parts and the indices of one part
static const pdesc_t skmod_mesh_desc[2] = {
	{ {
		{ 0, NULL },
		{ 1, skmod_mesh_vertex },
		{ 1, skmod_mesh_normal },
		{ 0, NULL },
		{ 1, skmod_mesh_coord },
	} },
	{ {
		{ 1, skmod_mesh_index },
		{ 0, NULL },
		{ 0, NULL },
		{ 0, NULL },
		{ 0, NULL },
	} },
};

static const char *notfound_shaders[] = { "specials/grn_notfound.shd" };

unsigned char skmod_hash(const char *name)
{
	unsigned char hash = 0;
	for (const char *p = name; *p; p++) {
		char c = *p;
		if (c > '@' && c < '[')
			c += ' ';
		hash ^= (c - '@') << ((p - name) % 3);
	}
	return hash;
}

int __stdcall skmod_file_open(void *user, const char *name, void **file)
{
	if (file == 0)
		return 5;
	*file = vfs_open(name, 0, 0666);
	return *file ? 0 : 9;
}

int __stdcall skmod_file_close(void *user, void *file)
{
	vfs_close(file);
	return 0;
}

int __stdcall skmod_file_seek(void *user, void *file, int position)
{
	vfs_seek(file, position, 0);
	return 0;
}

int __stdcall skmod_file_read(void *user, void *file, unsigned int size, void *buffer)
{
	vfs_read(file, buffer, size);
	return 0;
}

bool skmod_open_model(granny_context_t context, const char *name, skmod_model_t *model, bool *missing)
{
	*missing = false;
	if (GrannyOpenModel(context, name, &model->model)) {
		if (++open_level == 1) {
			if (skmod_open_model(context, "specials/grn_notfound.grn", model, missing))
				*missing = true;
		} else
			return false;
	}
	open_level = 0;
	GrannyTransformModel(model->model, base_origin, base_axes);
	return true;
}

bool skmod_init()
{
	skmod_mm = new bmem_manager;
	skmod_anims = new vptrlist_t;
	skmod_anims->init_mm(64, skmod_mm);
	for (int i = 0; i < 256; i++) {
		skmod_models[i] = new vptrlist_t;
		skmod_models[i]->init_mm(32, skmod_mm);
	}
	if (GrannyOpenVersion("1.2b", "win32", "10-4-2000", "(C) Copyright 1999-2000 RAD Game Tools, Inc.  All Rights Reserved.", &granny) == 0 &&
		GrannySetFilesytem(granny, skmod_file_open, skmod_file_close, skmod_file_seek, skmod_file_read) == 0) {
		message("<granny> \\cver %s %s %s init OK", "1.2b", "win32", "10-4-2000");
		return true;
	}
	return false;
}

void skmod_shutdown()
{
	vptrlist_t *&list = skmod_anims;
	while (list->get_count()) {
		skmod_anim_t *anim = (skmod_anim_t *)vptrlist_t::get_ptr(list->get_first());
		GrannyCloseAnimation(anim->anim);
		delete anim;
		list->remove_first();
	}
	delete list;
	list = 0;
	for (int i = 0; i < 256; i++) {
		while (skmod_models[i]->get_count()) {
			skmod_model_t *model = (skmod_model_t *)vptrlist_t::get_ptr(skmod_models[i]->get_first());
			GrannyCloseModel(model->model);
			for (int j = 0; j < model->texture_count; j++)
				delete model->textures[j];
			delete model->textures;
			delete model;
			skmod_models[i]->remove_first();
		}
		delete skmod_models[i];
	}
	delete skmod_mm;
	GrannyResetFilesystem(granny);
	GrannyClose(granny);
}

SKMOD_API void skmod_flush_models()
{
	vptrlist_t::node_t *node, *cur;
	for (int i = 0; i < 256; i++) {
		node = skmod_models[i]->get_first();
		while (node) {
			skmod_model_t *model = (skmod_model_t *)vptrlist_t::get_ptr(node);
			cur = node;
			if (model->refs <= 0) {
				GrannyCloseModel(model->model);
				for (int j = 0; j < model->texture_count; j++)
					delete model->textures[j];
				delete model->textures;
				delete model;
				node = skmod_models[i]->get_next(node);
				skmod_models[i]->remove_pos(cur);
			} else {
				node = skmod_models[i]->get_next(node);
			}
		}
	}
	node = skmod_anims->get_first();
	while (node) {
		skmod_anim_t *anim = (skmod_anim_t *)vptrlist_t::get_ptr(skmod_anims->get_first());
		cur = node;
		node = skmod_anims->get_next(node);
		if (anim->refs <= 0) {
			GrannyCloseAnimation(anim->anim);
			delete anim;
			skmod_anims->remove_pos(cur);
		}
	}
}

SKMOD_API bool skmod_base_transform(const matrix_t *m)
{
	if (!m) {
		error("<skmod> skmod_base_transform: no base transformation provided");
		return false;
	}
	vec3_t origin;
	origin.set(0.0f, 0.0f, 0.0f);
	mult_point_matrix(&origin, &origin, m, 1, sizeof(vec3_t), sizeof(vec3_t));
	*(vec3_t *)base_origin = origin;
	base_axes[0] = m->data[0];
	base_axes[1] = m->data[1];
	base_axes[2] = m->data[2];
	base_axes[3] = m->data[4];
	base_axes[4] = m->data[5];
	base_axes[5] = m->data[6];
	base_axes[6] = m->data[8];
	base_axes[7] = m->data[9];
	base_axes[8] = m->data[10];
	return false;
}

SKMOD_API void skmod_update_time(double time)
{
	GrannyAdvanceTime(granny, time);
}

SKMOD_API double skmod_get_time()
{
	double time;
	GrannyGetCurrentTime(granny, &time);
	return time;
}

#define ALIGN4(n) (((n) + 3) & ~3)

SKMOD_API bool skmod_calc_dimensions(c_item_t *item, vec3_t *min, vec3_t *max);
SKMOD_API void skmod_set_shader_by_name(c_item_t *item, const char *name, int part);

SKMOD_API c_item_t *skmod_alloc(const char *name, const char **shaders, int shader_count)
{
	skmod_model_t *model;
	c_item_t *item;
	unsigned int hash = skmod_hash(name);
	bool missing = false;
	for (vptrlist_t::node_t *node = skmod_models[hash]->get_first(); node; node = skmod_models[hash]->get_next(node)) {
		model = (skmod_model_t *)vptrlist_t::get_ptr(node);
		if (model && stricmp(model->name, name) == 0)
			goto found;
	}
	model = (skmod_model_t *)mem_sys_alloc(sizeof(skmod_model_t));
	if (model) {
		memset(model, 0, sizeof(*model));
		v_strncpy(model->name, name, sizeof(model->name));
		if (skmod_open_model(granny, name, model, &missing)) {
			if (missing) {
				shaders = notfound_shaders;
				shader_count = 1;
			}
			skmod_models[hash]->append(model);
		} else {
			mem_sys_free(model);
			model = 0;
		}
	}
	if (!model)
		return 0;
found:
	model->refs++;
	item = mm_get_new_anitem();
	if (!item) {
		error("<skmod> cannot allocate instance of %s", name);
		return 0;
	}
	skmod_inst_t *inst = (skmod_inst_t *)ci_alloc_mem(item, sizeof(skmod_inst_t));
	item->flags |= CIF_MEM_VALID | CIF_MEM_READY;
	ci_lock(item);
	ci_fix(item);
	inst->current = -1;
	inst->model = model;
	inst->item = item;
	inst->unk_108 = 0;
	inst->control = -1;
	inst->bucket = 0;
	inst->light_limit = 0;
	if (GrannyOpenSequence(model->model, &inst->sequence)) {
		ci_unlock(inst->item);
		ci_unfix(item);
		ci_dec_refs(inst->item);
		model->refs--;
		return 0;
	}

	granny_rendering_t rendering;
	int count;
	granny_state_t state;
	if (GrannyLockSequenceForRendering(inst->sequence, 0x39, &rendering) == 0 &&
		GrannyGetRenderingStatesLeft(rendering, &inst->part_count) == 0) {
		GrannyUnlockRenderingState(&state);
		GrannyUnlockRendering(rendering);
	}

	unsigned int size = ALIGN4(inst->part_count * sizeof(void *)) * 6 + ALIGN4(inst->part_count * 8) * 2 + ALIGN4(inst->part_count);
	char *mem = (char *)mem_sys_alloc(size);
	memset(mem, 0, size);
	inst->v_counts = (unsigned int *)mem;
	mem += ALIGN4(inst->part_count * sizeof(unsigned int));
	inst->i_counts = (unsigned int *)mem;
	mem += ALIGN4(inst->part_count * sizeof(unsigned int));
	inst->tc_buffers = (vec2_t **)mem;
	mem += ALIGN4(inst->part_count * sizeof(vec2_t *));
	inst->tcoords = (vec2_t **)mem;
	mem += ALIGN4(inst->part_count * sizeof(vec2_t *));
	inst->part_names = (const char **)mem;
	mem += ALIGN4(inst->part_count * sizeof(const char *));
	inst->visible = (bool *)mem;
	mem += ALIGN4(inst->part_count * sizeof(bool));
	inst->colors = (unsigned long *)mem;
	mem += ALIGN4(inst->part_count * sizeof(unsigned long));
	inst->shaders = (c_item_t **)mem;
	mem += ALIGN4(inst->part_count * sizeof(c_item_t *));
	inst->s_packets = (rpacket_t **)mem;
	mem += ALIGN4(inst->part_count * sizeof(rpacket_t *));
	inst->d_packets = (rpacket_t **)mem;
	mem += ALIGN4(inst->part_count * sizeof(rpacket_t *));
	inst->times = (float *)mem;

	memset(inst->visible, 1, inst->part_count * sizeof(bool));
	memset(inst->colors, 0xff, inst->part_count * sizeof(unsigned long));
	int i;
	for (i = 0; i < inst->part_count; i++)
		inst->times[i] = -1.0f;
	inst->visible_count = inst->part_count;

	if (!model->textures) {
		GrannyAllowTextureFormat(granny, 0);
		if (GrannyGetNewTexturesLeft(granny, &count) == 0) {
			model->texture_count = count;
			model->textures = (char **)mem_sys_alloc(count * sizeof(char *));
			for (int j = 0; j < model->texture_count; j++) {
				granny_texture_t texture;
				if (GrannyLockNextNewTexture(granny, &texture) == 0) {
					model->textures[j] = (char *)mem_sys_alloc(strlen(texture.name) + 1);
					strcpy(model->textures[j], texture.name);
					strlwr(model->textures[j]);
					GrannyUnlockNewTexture(&texture, j);
				}
			}
		}
	}

	int err = 0;
	if (GrannyLockSequenceForRendering(inst->sequence, 0x39, &rendering) == 0) {
		if (GrannyGetRenderingStatesLeft(rendering, &inst->part_count) == 0) {
			const vec3_t *tcoords = 0;
			rpacket_t *last = 0;
			for (i = 0; i < inst->part_count; i++) {
				rpacket_t *packet;
				err = GrannyLockNextRenderingState(rendering, &state);
				if (err) {
					skmod_error(err);
				} else {
					inst->part_names[i] = model->textures[state.texture];
					const char *shader = 0;
					if (i < shader_count)
						shader = shaders[i];
					skmod_set_shader_by_name(item, shader, i);
					inst->v_counts[i] = state.vertex_count;
					inst->i_counts[i] = state.face_count * state.face_size;
					if (state.tcoords == tcoords) {
						inst->s_packets[i] = last;
						last->inc_refs();
						inst->tc_buffers[i] = 0;
						packet = last;
						inst->tcoords[i] = inst->tcoords[i - 1];
					} else {
						inst->s_packets[i] = rend_alloc_packet();
						packet = inst->s_packets[i];
						packet->flags = 7;
						packet->driver = &skmod_driver;
						packet->set_item(item);
						packet->user[0] = (void *)i;
						packet->desc = &skmod_mesh_desc[0];
						inst->tc_buffers[i] = (vec2_t *)mem_sys_alloc(state.vertex_count * sizeof(vec2_t));
						vec2_t *dst = inst->tc_buffers[i];
						inst->tcoords[i] = dst;
						const vec3_t *src = state.tcoords;
						for (unsigned int j = 0; j < state.vertex_count; j++, dst++) {
							(*dst)[0] = (*src)[0];
							(*dst)[1] = (*src)[1];
							src++;
						}
						tcoords = state.tcoords;
					}
					inst->d_packets[i] = rend_alloc_packet();
					rpacket_t *index_packet = inst->d_packets[i];
					index_packet->flags = 6;
					index_packet->driver = &skmod_driver;
					index_packet->set_item(item);
					index_packet->user[0] = (void *)i;
					index_packet->desc = &skmod_mesh_desc[1];
					last = packet;
				}
				GrannyUnlockRenderingState(&state);
			}
		} else {
			const char *text;
			GrannyExplainErrorCode(err, &text);
			error("<skmod> granny error - %s", text);
		}
		GrannyUnlockRendering(rendering);
	} else {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> granny error - %s", text);
	}

	vec3_t min, max;
	inst->center.set(0.0f, 0.0f, 0.0f);
	skmod_calc_dimensions(item, &min, &max);
	inst->radius = (max - min).length();
	inst->unk_e4 = true;
	skmod_lock();
	ci_unfix(item);
	return item;
}

SKMOD_API void skmod_free(c_item_t *item)
{
	if (!item)
		return;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	for (unsigned int i = 0; i < inst->part_count; i++) {
		inst->s_packets[i]->dec_refs();
		inst->d_packets[i]->dec_refs();
		ci_dec_refs(inst->shaders[i]);
		if (inst->tc_buffers[i])
			delete inst->tc_buffers[i];
	}
	inst->model->refs--;
	delete inst->v_counts;
	GrannyCloseSequence(inst->sequence);
	ci_unfix(item);
	ci_unlock(inst->item);
	ci_dec_refs(inst->item);
	skmod_unlock();
}

SKMOD_API void skmod_set_model_enabled(c_item_t *item, bool enabled)
{
	int on = enabled;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannySetSequenceEnabled(inst->sequence, on);
	ci_unfix(item);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_set_model_enabled : granny error - %s", text);
	}
}

SKMOD_API void skmod_set_light_limit(c_item_t *item, unsigned int limit)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	inst->light_limit = limit;
	ci_unfix(item);
}

SKMOD_API void skmod_set_model_position(c_item_t *item, const vec3_t *position)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannySetSequencePosition(inst->sequence, position);
	ci_unfix(item);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_set_model_position : granny error - %s", text);
	}
}

// Copies vertices, normals and indices of one part; returns the size of the data. Does not match yet (0x2f80, 4 bytes).
SKMOD_API unsigned int skmod_copy_mesh(c_item_t *item, int part, void *buffer, unsigned int size)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (part >= 0 && part <= inst->part_count - 1) {
		unsigned int bytes = inst->v_counts[part] * 2 * sizeof(vec3_t) + inst->i_counts[part] * sizeof(unsigned short);
		if (buffer && size >= bytes) {
			int err = GrannyLockSequenceForRendering(inst->sequence, 0x39, &inst->rendering);
			if (err) {
				skmod_error(err);
				ci_unfix(item);
				return 0;
			}
			for (int i = 0; i < part; i++) {
				skmod_error(GrannyLockNextRenderingState(inst->rendering, &inst->state));
				GrannyUnlockRenderingState(&inst->state);
			}
			skmod_error(GrannyLockNextRenderingState(inst->rendering, &inst->state));
			vec3_t *v = (vec3_t *)buffer;
			unsigned int n = inst->v_counts[part];
			mm_memcpy(v, inst->state.vertices, n * sizeof(vec3_t));
			v += n;
			n = inst->v_counts[part];
			mm_memcpy(v, inst->state.normals, n * sizeof(vec3_t));
			v += n;
			mm_memcpy(v, inst->state.indices, inst->i_counts[part] * sizeof(unsigned short));
			GrannyUnlockRenderingState(&inst->state);
			GrannyUnlockRendering(inst->rendering);
		}
		ci_unfix(item);
		return bytes;
	}
	ci_unfix(item);
	return 0;
}

inline void ray_error(int err)
{
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod_ray_collide> granny error - %s", text);
	}
}

SKMOD_API bool skmod_ray_collide(c_item_t *item, const vec3_t *from, const vec3_t *to, vec3_t *point, vec3_t *normal)
{
	granny_rays_t rays;
	unsigned int count;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	vec3_t dir;
	dir = *to - *from;
	bool hit = false;
	float length = dir.length();
	dir.normalize();
	int err = GrannyLockSequenceForRayIntersection(inst->sequence, from, &dir, &rays);
	if (err) {
		ray_error(err);
		ci_unfix(item);
		return false;
	}
	err = GrannyGetIntersectionsLeft(rays, &count);
	if (err) {
		ray_error(err);
		GrannyUnlockIntersection(rays);
		ci_unfix(item);
		return false;
	}
	for (; count > 0 && !hit; count--) {
		granny_intersection_t isect;
		ray_error(GrannyGetNextIntersection(rays, &isect));
		vec3_t p(isect.point[0], isect.point[1], isect.point[2]);
		vec3_t d = p - *from;
		if (sqrtf(V3_DOT(d, d)) <= length) {
			hit = true;
			if (point)
				point->set(isect.point[0], isect.point[1], isect.point[2]);
			if (normal)
				normal->set(isect.normal[0], isect.normal[1], isect.normal[2]);
		}
	}
	ray_error(GrannyUnlockIntersection(rays));
	ci_unfix(item);
	return hit;
}

SKMOD_API void skmod_set_color(c_item_t *item, int part, unsigned long color)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	V_ASSERT(part >= 0 && part < inst->part_count);  // condition ours
	inst->colors[part] = color;
	ci_unfix(item);
}

SKMOD_API void skmod_set_model_bucket(c_item_t *item, int bucket)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (!pool_solid || !pool_semitranslucent || !pool_translucent) {
		pool_solid = rend_get_pool("solid");
		pool_semitranslucent = rend_get_pool("semitranslucent");
		pool_translucent = rend_get_pool("translucent");
	}
	inst->bucket = bucket;
	ci_unfix(item);
}

SKMOD_API void skmod_set_model_draw_time(c_item_t *item, int part, float time)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	V_ASSERT(part >= 0 && part < inst->part_count);  // condition ours
	inst->times[part] = time;
	ci_unfix(item);
}

SKMOD_API unsigned long skmod_get_color(c_item_t *item, int part)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	V_ASSERT(part >= 0 && part < inst->part_count);  // condition ours
	unsigned long color = inst->colors[part];
	ci_unfix(item);
	return color;
}

SKMOD_API void skmod_draw(c_item_t *item)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (inst->visible_count) {
		r_proto_t **queue = (r_proto_t **)_alloca(inst->visible_count * sizeof(r_proto_t *));
		unsigned int count = 0;
		for (int i = inst->part_count - 1; i >= 0; i--) {
			if (inst->visible[i]) {
				r_proto_t *head = 0;
				unsigned int j;
				for (j = 0; j < count; j++) {
					if (queue[j]->shader_item == inst->shaders[i]) {
						head = queue[j];
						break;
					}
				}
				r_proto_t *proto = rend_alloc_proto(1);
				proto->set_packet(inst->s_packets[i]);
				proto->set_packet(inst->d_packets[i]);
				proto->set_shader(inst->shaders[i]);
				proto->uconst[0] = inst->colors[i];
				proto->flags |= 8;
				proto->ls_limit = inst->light_limit;
				proto->type = (g_type)0;
				proto->user[0] = (void *)i;
				if (inst->times[i] >= 0.0f) {
					proto->flags |= 2;
					proto->time = inst->times[i];
				}
				if (head) {
					proto->link_next(head);
					queue[j] = proto;
				} else {
					proto->flags |= 0x10;
					queue[count++] = proto;
				}
			}
		}
		for (unsigned int k = 0; k < count; k++) {
			r_proto_t *proto = queue[k];
			if (inst->bucket == 2)
				rend_queue_proto_pool(proto, pool_semitranslucent);
			else if (inst->bucket == 3)
				rend_queue_proto_pool(proto, pool_translucent);
			else
				rend_queue_proto(proto);
		}
	}
	ci_unfix(item);
}

SKMOD_API bool skmod_calc_dimensions(c_item_t *item, vec3_t *min, vec3_t *max)
{
	granny_state_t state;
	granny_rendering_t rendering;
	min->set(0.0f, 0.0f, 0.0f);
	max->set(0.0f, 0.0f, 0.0f);
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyLockSequenceForRendering(inst->sequence, 1, &rendering);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_calc_dimensions: granny error - %s", text);
	}
	for (unsigned int i = 0; i < inst->part_count; i++) {
		err = GrannyLockNextRenderingState(rendering, &state);
		if (err) {
			const char *text;
			GrannyExplainErrorCode(err, &text);
			error("<skmod> skmod_calc_dimensions: granny error - %s", text);
		} else {
			const float *v = state.vertices->dp();
			float *lo = min->dp();
			float *hi = max->dp();
			if (i == 0) {
				V3_COPY((*min), v);
				(*max) = (*min);
			}
			for (unsigned int j = 0; j < state.vertex_count; j++, v += 3) {
				if (v[0] < lo[0]) lo[0] = v[0];
				if (v[0] > hi[0]) hi[0] = v[0];
				if (v[1] < lo[1]) lo[1] = v[1];
				if (v[1] > hi[1]) hi[1] = v[1];
				if (v[2] < lo[2]) lo[2] = v[2];
				if (v[2] > hi[2]) hi[2] = v[2];
			}
		}
		err = GrannyUnlockRenderingState(&state);
	}
	GrannyUnlockRendering(rendering);
	ci_unfix(item);
	return err ? false : true;
}

SKMOD_API skmod_anim_t *skmod_load_animation(const char *name)
{
	skmod_anim_t *result = 0;
	skmod_anim_t *anim;
	int err;
	vptrlist_t::node_t *node;
	unsigned char hash = skmod_hash(name);
	for (node = skmod_anims->get_first(); node; node = skmod_anims->get_next(node)) {
		anim = (skmod_anim_t *)vptrlist_t::get_ptr(node);
		if (anim && anim->hash == hash && stricmp(anim->name, name) == 0)
			goto found;
	}
	if (name && *name) {
		anim = new skmod_anim_t;
		if (anim) {
			skmod_anims->append(anim);
			memset(anim, 0, sizeof(*anim));
			anim->hash = hash;
			v_strncpy(anim->name, name, sizeof(anim->name));
			err = GrannyOpenAnimation(granny, name, &anim->anim);
			if (err) {
				const char *text;
				GrannyExplainErrorCode(err, &text);
				error("<skmod> granny error - %s, file %s", text, name);
				return 0;
			}
			GrannyTransformAnimation(anim->anim, base_origin, base_axes);
found:
			result = anim;
			result->refs++;
		}
	}
	return result;
}

SKMOD_API bool skmod_unload_animation(skmod_anim_t *anim)
{
	if (anim && skmod_anims) {
		skmod_anim_t *found = 0;
		for (vptrlist_t::node_t *node = skmod_anims->get_first(); node; node = skmod_anims->get_next(node)) {
			skmod_anim_t *a = (skmod_anim_t *)vptrlist_t::get_ptr(node);
			if (a == anim) {
				found = a;
				break;
			}
		}
		if (found) {
			found->refs--;
			return true;
		}
		error("<skmod> skmod_unload_animation : animation [%08x] not found!", anim);
	}
	return false;
}

SKMOD_API void skmod_play_animation(c_item_t *item, skmod_anim_t *anim, int loops, float start_weight, float ease_in_time, float end_weight, float ease_out_time)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	granny_control_t control;
	control.context = granny;
	control.sequence = inst->sequence.id;
	control.control = inst->control;
	double value = 0.0;
	GrannyGetAnimationParameter(control, 3, &value);
	if (value == FLT_MAX)
		GrannySetAnimationParameter(control, 3, 1.0);
	GrannyReleaseControlledAnimation(control);
	int err = GrannyAddControlledAnimation(inst->sequence, anim->anim, &control);
	if (!err) {
		if (loops == -1)
			GrannySetAnimationParameter(control, 3, FLT_MAX);
		else
			GrannySetAnimationParameter(control, 3, loops);
		GrannySetAnimationParameter(control, 5, start_weight);
		GrannySetAnimationParameter(control, 6, ease_in_time);
		GrannySetAnimationParameter(control, 7, end_weight);
		GrannySetAnimationParameter(control, 8, ease_out_time);
		inst->control = control.control;
	} else {
		skmod_error(err);
	}
	ci_unfix(item);
}

SKMOD_API int skmod_add_animation(c_item_t *item, skmod_anim_t *anim)
{
	granny_control_t control;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int result = 0;
	if (anim) {
		int err = GrannyAddControlledAnimation(inst->sequence, anim->anim, &control);
		if (!err) {
			result = control.control;
		} else {
			const char *text;
			GrannyExplainErrorCode(err, &text);
			error("<skmod> skmod_add_animation : granny error - %s", text);
		}
	} else {
		error("<skmod> skmod_add_animation : NULL anim!");
	}
	ci_unfix(item);
	return result;
}

inline granny_control_t skmod_control(skmod_inst_t *inst, int index)
{
	granny_control_t control;
	control.context = granny;
	control.sequence = inst->sequence.id;
	control.control = index;
	if (!control.control)
		control.control = inst->control;
	return control;
}

SKMOD_API void skmod_release_anim(c_item_t *item, int index)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyReleaseControlledAnimation(skmod_control(inst, index));
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_release_anim(0x%08x, %d) : granny error - %s", item, index, text);
	}
	ci_unfix(item);
}

SKMOD_API void skmod_set_anim_parm(c_item_t *item, int index, int parm, double value)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannySetAnimationParameter(skmod_control(inst, index), parm, value);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_set_animation_parm : granny error - %s", text);
	}
	ci_unfix(item);
}

SKMOD_API double skmod_get_anim_parm(c_item_t *item, int index, int parm)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	granny_control_t control;
	control.context = granny;
	control.sequence = inst->sequence.id;
	double value = 0.0;
	control.control = index;
	if (!control.control)
		control.control = inst->control;
	int err = GrannyGetAnimationParameter(control, parm, &value);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_get_anim_parm : granny error - %s", text);
	}
	ci_unfix(item);
	return value;
}

SKMOD_API void skmod_anim_priority(c_item_t *item, int index, double priority)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	float value = (float)priority;
	int err = GrannySetControlPriority(skmod_control(inst, index), value);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_anim_priority : granny error - %s", text);
	}
	ci_unfix(item);
}

SKMOD_API void skmod_remove_anim(c_item_t *item, int index)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyRemoveControlledAnimation(skmod_control(inst, index));
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_remove_anim : granny error - %s", text);
	}
	ci_unfix(item);
}

SKMOD_API bool skmod_anim_finished(c_item_t *item, int index)
{
	int expired;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	GrannyHasControlExpired(skmod_control(inst, index), &expired);
	ci_unfix(item);
	return expired ? true : false;
}

inline granny_pose_t skmod_pose(int id)
{
	granny_pose_t pose;
	pose.context = granny;
	pose.id = id;
	return pose;
}

SKMOD_API int skmod_open_pose(int bone_count)
{
	granny_pose_t pose;
	int err = GrannyOpenPose(granny, bone_count, &pose);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_open_pose : granny error - %s", text);
	}
	return pose.id;
}

SKMOD_API void skmod_close_pose(int pose)
{
	int err = GrannyClosePose(skmod_pose(pose));
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_close_pose : granny error - %s", text);
	}
}

SKMOD_API void skmod_set_pose_bone_name(int pose, int bone, const char *name)
{
	int err = GrannySetPoseBoneName(skmod_pose(pose), bone, name);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_set_pose_bone_name : granny error - %s", text);
	}
}

SKMOD_API void skmod_set_pose_relative(int pose, bool relative)
{
	int err = GrannySetPoseRelative(skmod_pose(pose), relative);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_set_pose_relative : granny error - %s", text);
	}
}

SKMOD_API void skmod_copy_pose_bones(int pose, c_item_t *item)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyCopyPoseBonesFromSequence(skmod_pose(pose), inst->sequence);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_copy_pose_bones : granny error - %s", text);
	}
	ci_unfix(item);
}

SKMOD_API void skmod_set_pose_position(int pose, int bone, const vec3_t *position, int flags)
{
	granny_pose_t gp;
	gp.context = granny;
	gp.id = pose;
	vec3_t p;
	p = *position;
	int err = GrannySetPoseBonePosition(gp, bone, &p, flags);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_set_pose_position : granny error - %s", text);
	}
}

SKMOD_API void skmod_set_pose_rotation(int pose, int bone, const vec3_t *ypr, int flags)
{
	granny_pose_t gp;
	gp.context = granny;
	gp.id = pose;
	quat_t q;
	q.set_ypr(*ypr);
	quat_t r = q;
	int err = GrannySetPoseBoneOrientationQ(gp, bone, &r, flags);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_set_pose_rotation : granny error - %s", text);
	}
}

SKMOD_API int skmod_add_pose_animation(c_item_t *item, int pose, double time)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	granny_control_t control = { 0, 0, 0 };
	int err = GrannyAddControlledPose(inst->sequence, skmod_pose(pose), time, &control);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_add_pose_animation : granny error - %s", text);
	}
	ci_unfix(item);
	return control.control;
}

SKMOD_API void skmod_rmv_pose_animation(c_item_t *item, int index)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	granny_control_t control;
	control.context = granny;
	control.sequence = inst->sequence.id;
	control.control = index;
	int err = GrannyRemoveControlledAnimation(control);
	if (err) {
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_rmv_pose_animation : granny error - %s", text);
	}
	ci_unfix(item);
}

SKMOD_API int skmod_get_bone_index(c_item_t *item, const char *name)
{
	int index = 0;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyGetBoneIndexFromName(inst->sequence, name, &index);
	if (err) {
		message("<skmod> get_bone_index: cannot get bone index of \"%s\"", name);
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> get_bone_index: granny error - %s", text);
		ci_unfix(item);
		return -1;
	}
	ci_unfix(item);
	return index;
}

SKMOD_API int skmod_get_bone_count(c_item_t *item)
{
	int count = 0;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyGetBoneCount(inst->sequence, &count);
	if (err) {
		message("<skmod> skmod_get_bone_count: cannot get bone count");
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_get_bone_count: granny error - %s", text);
		ci_unfix(item);
		return -1;
	}
	ci_unfix(item);
	return count;
}

SKMOD_API bool skmod_get_bone_transform(c_item_t *item, int bone, matrix_t *m)
{
	bool result = false;
	granny_bone_t state;
	matrix_t rotation;
	matrix_t translation;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (m) {
		bool err = GrannyGetBoneState(inst->sequence, bone, 3, &state) != 0;
		if (err) {
			message("<skmod> skmod_get_bone_transform: cannot get bone transform state %d", bone);
			const char *text;
			GrannyExplainErrorCode(err, &text);
			error("<skmod> skmod_get_bone_transform: granny error - %s", text);
			ci_unfix(item);
			return err;
		}
		translation.unify();
		vec3_t position(state.position[0], state.position[1], state.position[2]);
		translation.translate(position);
		rotation.unify();
		rotation[0] = state.axes[0];
		rotation[1] = state.axes[1];
		rotation[2] = state.axes[2];
		rotation[4] = state.axes[3];
		rotation[5] = state.axes[4];
		rotation[6] = state.axes[5];
		rotation[8] = state.axes[6];
		rotation[9] = state.axes[7];
		rotation[10] = state.axes[8];
		m->unify();
		*m *= rotation;
		*m *= translation;
		result = true;
	}
	ci_unfix(item);
	return result;
}

SKMOD_API int skmod_get_bone_name(c_item_t *item, int bone, char *name, int size)
{
	granny_bone_t state;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyGetBoneState(inst->sequence, bone, 3, &state);
	if (err) {
		message("<skmod> skmod_get_bone_name: cannot get bone transform state %d", bone);
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> skmod_get_bone_name: granny error - %s", text);
		ci_unfix(item);
		return err;
	}
	if (name)
		v_strncpy(name, state.name, size);
	int length = strlen(state.name) + 1;
	if (size >= length)
		size = length;
	ci_unfix(item);
	return size;
}

SKMOD_API bool skmod_attach_model(c_item_t *parent, const char *parent_bone, c_item_t *child, const char *child_bone)
{
	int child_index = 0;
	int parent_index = 0;
	skmod_inst_t *p = (skmod_inst_t *)ci_get_mem_fix(parent);
	skmod_inst_t *c = (skmod_inst_t *)ci_get_mem_fix(child);
	int err;
	if (parent_bone && *parent_bone) {
		err = GrannyGetBoneIndexFromName(p->sequence, parent_bone, &parent_index);
		if (err) {
			message("<skmod> attach_model: cannot get parent bone index of \"%s\"", parent_bone);
			const char *text;
			GrannyExplainErrorCode(err, &text);
			error("<skmod> attach_model: granny error - %s", text);
		}
	}
	if (child_bone && *child_bone) {
		err = GrannyGetBoneIndexFromName(c->sequence, child_bone, &child_index);
		if (err) {
			message("<skmod> attach_model: cannot get child bone index of \"%s\"", child_bone);
			const char *text;
			GrannyExplainErrorCode(err, &text);
			error("<skmod> attach_model: granny error - %s", text);
		}
	}
	err = GrannyAttachSequence(c->sequence, child_index, p->sequence, parent_index, 0x1ff, 0x1ff);
	ci_unfix(parent);
	ci_unfix(child);
	if (err) {
		message("<skmod> attach_model: cannot attach sequence");
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> attach_model: granny error - %s", text);
		return false;
	}
	return true;
}

SKMOD_API bool skmod_detach_model(c_item_t *item)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyDetachSequence(inst->sequence);
	ci_unfix(item);
	return err ? false : true;
}

SKMOD_API bool skmod_overlay_model(c_item_t *parent, c_item_t *item)
{
	skmod_inst_t *p = (skmod_inst_t *)ci_get_mem_fix(parent);
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyWearSequence(inst->sequence, p->sequence);
	ci_unfix(parent);
	ci_unfix(item);
	if (err) {
		message("<skmod> overlay_model: cannot wear sequence");
		const char *text;
		GrannyExplainErrorCode(err, &text);
		error("<skmod> overlay_model: granny error - %s", text);
		return false;
	}
	return true;
}

SKMOD_API bool skmod_unoverlay_model(c_item_t *item)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	int err = GrannyStopWearingSequence(inst->sequence);
	ci_unfix(item);
	return err ? false : true;
}

SKMOD_API bool skmod_set_shader(c_item_t *item, c_item_t *shader, int part);

SKMOD_API void skmod_set_shader_by_name(c_item_t *item, const char *name, int part)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (part > -1 && part < inst->part_count) {
		c_item_t *shader = 0;
		if (name) {
			shader = mm_precache(name);
			if (shader && !shader->mem_data) {
				ci_dec_refs(shader);
				shader = 0;
			}
		}
		if (!shader)
			shader = mm_precache("specials/notfound.shd");
		skmod_set_shader(item, shader, part);
	}
	ci_unfix(item);
}

SKMOD_API bool skmod_set_shader(c_item_t *item, c_item_t *shader, int part)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (part > -1 && part < inst->part_count) {
		if (inst->shaders[part])
			ci_dec_refs(inst->shaders[part]);
		inst->shaders[part] = shader;
		ci_unfix(item);
		return true;
	}
	ci_unfix(item);
	return false;
}

SKMOD_API int skmod_get_part_count(c_item_t *item)
{
	int count;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (inst)
		count = inst->part_count;
	else
		count = 0;
	ci_unfix(item);
	return count;
}

SKMOD_API int skmod_get_part_index(c_item_t *item, const char *name)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	for (int i = 0; i < inst->part_count; i++) {
		if (stricmp(inst->part_names[i], name) == 0) {
			ci_unfix(item);
			return i;
		}
	}
	ci_unfix(item);
	return -1;
}

SKMOD_API const char *skmod_get_part_name(c_item_t *item, int part)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (part >= 0 && part < inst->part_count) {
		const char *src = inst->part_names[part];
		*v_stpncpy(part_name, src, sizeof(part_name) - 1) = 0;
		ci_unfix(item);
		return part_name;
	}
	ci_unfix(item);
	return 0;
}

SKMOD_API void skmod_set_part_visible_by_name(c_item_t *item, const char *name, bool visible)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	for (int i = 0; i < inst->part_count; i++) {
		if (stricmp(inst->part_names[i], name) == 0) {
			if (inst->visible[i] != visible) {
				inst->visible[i] = visible;
				if (visible)
					inst->visible_count++;
				else
					inst->visible_count--;
			}
		}
	}
	ci_unfix(item);
}

SKMOD_API bool skmod_get_part_visible_by_name(c_item_t *item, const char *name)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	for (int i = 0; i < inst->part_count; i++) {
		if (stricmp(inst->part_names[i], name) == 0) {
			ci_unfix(item);
			return inst->visible[i];
		}
	}
	ci_unfix(item);
	return false;
}

SKMOD_API void skmod_set_shader_by_part_name(c_item_t *item, const char *shader, const char *name)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	for (int i = 0; i < inst->part_count; i++) {
		if (stricmp(inst->part_names[i], name) == 0)
			skmod_set_shader_by_name(item, shader, i);
	}
	ci_unfix(item);
}

SKMOD_API void skmod_set_part_visible(c_item_t *item, int part, bool visible)
{
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (part >= 0 && part < inst->part_count) {
		if (inst->visible[part] != visible) {
			inst->visible[part] = visible;
			if (visible)
				inst->visible_count++;
			else
				inst->visible_count--;
		}
	}
	ci_unfix(item);
}

SKMOD_API bool skmod_get_part_visible(c_item_t *item, int part)
{
	bool visible;
	skmod_inst_t *inst = (skmod_inst_t *)ci_get_mem_fix(item);
	if (part >= 0 && part < inst->part_count)
		visible = inst->visible[part];
	else
		visible = false;
	ci_unfix(item);
	return visible;
}
