// Burning, electrified and glowing models: one effect for each part of the model (0xccaa0..0xcda00). The file name and all names are ours.
#include "game/effects.h"
#include "game/model_effect.h"
#include "pmd/engine_inline.h"

// Data of a skeletal model, as far as it is used here
struct effect_skin_t {
	char unk_0[0x100];
	int part_count;	// 0x100
	char unk_104[0x10];
	int *vertex_counts;	// 0x114
	unsigned int *index_counts;	// 0x118
};

model_electric_t::model_electric_t()
{
	part_count = 0;
	copy_delay = 0.0f;
	model = 0;
	spark_shader.set("shaders/particles/electric_finger_spark.shd");
	flash_shader.set("shaders/particles/electric_finger_flash.shd");
	finger_shader.set("shaders/particles/electric_finger.shd");
	sparks = true;
}

model_electric_t::~model_electric_t()
{
	for (int i = 0; i < part_count; i++) {
		mem_sys_free(parts[i].data);
		delete parts[i].effect;
	}
}

// Not more than twelve parts of the model get an effect.
void model_electric_t::set_model(skmod_model_t *source)
{
	if (!source)
		return;
	model = source;
	effect_skin_t *skin = (effect_skin_t *)((c_item_t *)source)->get_mem_fix();
	if (!skin)
		return;
	int count = skin->part_count;
	if (count >= 1) {
		int next = 0;
		for (int i = 0; i < count; i++) {
			if (count > 12) {
				if (i < next)
					continue;
				next += count / 12;
			}
			if (!skmod_get_part_visible(model, i))
				continue;
			model_effect_part_t<electric_effect_t> *part = &parts[part_count];
			int vertices = skin->vertex_counts[i];
			part->index = i;
			part->size = skmod_copy_mesh(model, i, 0, 0);
			part->data = (vec3_t *)mem_sys_alloc(part->size);
			part->vertex_count = vertices;
			part->effect = new electric_effect_t;
			electric_mesh_desc_t desc;
			desc.vertex_count = vertices;
			desc.index_count = skin->index_counts[i];
			desc.vertices = part->data;
			desc.normals = part->data + vertices;
			desc.indices = (unsigned short *)(part->data + vertices * 2);
			desc.finger_count = 1;
			desc.offset = 0.5f;
			desc.min_delay = 0.02f;
			desc.max_delay = 0.2f;
			desc.finger_shader = finger_shader;
			desc.flash_shader = flash_shader;
			desc.spark_shader = spark_shader;
			desc.sparks = sparks;
			desc.segments = 4;
			part->effect->init(desc);
			part->effect->set_interval(rand() % 400 * 0.001f + 0.3f);
			part_count++;
			if (part_count >= 12)
				break;
		}
		copy_parts();
	}
	((c_item_t *)model)->unfix(1);
}

void model_electric_t::copy_parts()
{
	for (int i = 0; i < part_count; i++)
		skmod_copy_mesh(model, parts[i].index, parts[i].data, parts[i].size);
}

void model_electric_t::stop()
{
	for (int i = 0; i < part_count; i++) {
		parts[i].effect->flash_interval = 200.0f;
		parts[i].effect->set_active(false);
	}
}

bool model_electric_t::active()
{
	for (int i = 0; i < part_count; i++) {
		if (parts[i].effect->is_active())
			return true;
	}
	return false;
}

void model_electric_t::update(entity_proc_t *server)
{
	copy_delay -= (float)server->loc_tdelta;
	if (copy_delay <= 0.0f) {
		copy_delay = 0.2f;
		copy_parts();
	}
	for (int i = 0; i < part_count; i++)
		parts[i].effect->update(server);
}

void model_electric_t::draw(const vec3_t &camera, float frame_time)
{
	for (int i = 0; i < part_count; i++)
		parts[i].effect->draw(camera);
}

model_fire_t::model_fire_t()
{
	part_count = 0;
	copy_delay = 0.0f;
	model = 0;
}

model_fire_t::~model_fire_t()
{
	for (int i = 0; i < part_count; i++) {
		mem_sys_free(parts[i].data);
		delete parts[i].effect;
	}
}

void model_fire_t::set_model(skmod_model_t *source)
{
	if (!source)
		return;
	model = source;
	effect_skin_t *skin = (effect_skin_t *)((c_item_t *)source)->get_mem_fix();
	if (!skin)
		return;
	int count = skin->part_count;
	if (count >= 1) {
		int next = 0;
		for (int i = 0; i < count; i++) {
			if (count > 12) {
				if (i < next)
					continue;
				next += count / 12;
			}
			if (!skmod_get_part_visible(model, i))
				continue;
			model_effect_part_t<fire_effect_t> *part = &parts[part_count];
			int vertices = skin->vertex_counts[i];
			part->index = i;
			part->size = skmod_copy_mesh(model, i, 0, 0);
			part->data = (vec3_t *)mem_sys_alloc(part->size);
			part->vertex_count = vertices;
			part->effect = new fire_effect_t;
			fire_mesh_desc_t desc;
			desc.vertex_count = vertices;
			desc.index_count = skin->index_counts[i];
			desc.vertices = part->data;
			desc.normals = part->data + vertices;
			desc.indices = (unsigned short *)(part->data + vertices * 2);
			desc.offset = 1.0f;
			part->effect->init(desc);
			part->effect->set_rate(0.04f);
			part_count++;
			if (part_count >= 12)
				break;
		}
		copy_parts();
	}
	((c_item_t *)model)->unfix(1);
}

void model_fire_t::copy_parts()
{
	for (int i = 0; i < part_count; i++)
		skmod_copy_mesh(model, parts[i].index, parts[i].data, parts[i].size);
}

void model_fire_t::stop()
{
	for (int i = 0; i < part_count; i++)
		parts[i].effect->set_rate(0.0f);
}

bool model_fire_t::active()
{
	for (int i = 0; i < part_count; i++) {
		if (parts[i].effect->active())
			return true;
	}
	return false;
}

void model_fire_t::update(entity_proc_t *server)
{
	copy_delay -= (float)server->loc_tdelta;
	if (copy_delay <= 0.0f) {
		copy_delay = 0.1f;
		copy_parts();
	}
	for (int i = 0; i < part_count; i++)
		parts[i].effect->update(server);
}

void model_fire_t::draw(const vec3_t &camera, float frame_time)
{
	for (int i = 0; i < part_count; i++)
		parts[i].effect->draw(camera, frame_time);
}

model_glow_t::model_glow_t()
{
	part_count = 0;
	copy_delay = 0.0f;
	model = 0;
}

model_glow_t::~model_glow_t()
{
	for (int i = 0; i < part_count; i++) {
		mem_sys_free(parts[i].data);
		delete parts[i].effect;
	}
}

void model_glow_t::set_model(skmod_model_t *source)
{
	if (!source)
		return;
	model = source;
	effect_skin_t *skin = (effect_skin_t *)((c_item_t *)source)->get_mem_fix();
	if (!skin)
		return;
	int count = skin->part_count;
	if (count >= 1) {
		int next = 0;
		for (int i = 0; i < count; i++) {
			if (count > 12) {
				if (i < next)
					continue;
				next += count / 12;
			}
			if (!skmod_get_part_visible(model, i))
				continue;
			model_effect_part_t<glow_effect_t> *part = &parts[part_count];
			int vertices = skin->vertex_counts[i];
			part->index = i;
			part->size = skmod_copy_mesh(model, i, 0, 0);
			part->data = (vec3_t *)mem_sys_alloc(part->size);
			part->vertex_count = vertices;
			part->effect = new glow_effect_t;
			glow_mesh_desc_t desc;
			desc.vertex_count = vertices;
			desc.index_count = skin->index_counts[i];
			desc.vertices = part->data;
			desc.normals = part->data + vertices;
			desc.indices = (unsigned short *)(part->data + vertices * 2);
			desc.offset = 2.0f;
			desc.shader.set("shaders/effects/glopp_burn.shd");
			part->effect->init(desc);
			part->effect->set_rate(0.04f);
			part_count++;
			if (part_count >= 12)
				break;
		}
		copy_parts();
	}
	((c_item_t *)model)->unfix(1);
}

void model_glow_t::copy_parts()
{
	for (int i = 0; i < part_count; i++)
		skmod_copy_mesh(model, parts[i].index, parts[i].data, parts[i].size);
}

void model_glow_t::stop()
{
	for (int i = 0; i < part_count; i++)
		parts[i].effect->set_rate(0.0f);
}

bool model_glow_t::active()
{
	for (int i = 0; i < part_count; i++) {
		if (parts[i].effect->active())
			return true;
	}
	return false;
}

void model_glow_t::update(entity_proc_t *server)
{
	copy_delay -= (float)server->loc_tdelta;
	if (copy_delay <= 0.0f) {
		copy_delay = 0.1f;
		copy_parts();
	}
	for (int i = 0; i < part_count; i++)
		parts[i].effect->update(server);
}

void model_glow_t::draw(const vec3_t &camera, float frame_time)
{
	for (int i = 0; i < part_count; i++)
		parts[i].effect->draw(camera, frame_time);
}
