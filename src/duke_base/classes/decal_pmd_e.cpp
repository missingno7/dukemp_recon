// Names: see the header.
#include "game/gen/decal_pmd_e.h"
#include "p3/if_pmd.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <string.h>
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/if_decal.h"

static const bool def_clip2plane = false;
static vec3_t dimensions_default(2.0f, 2.0f, 2.0f);
static vec3_t model_rotation_default(0.0f, 0.0f, 0.0f);
static vec3_t model_scale_default(1.0f, 1.0f, 1.0f);

evalue_def_t decal_pmd_e::evd_dimensions = { &object_e::evd_useable, "dimensions", 0, &dimensions_default, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(decal_pmd_e, mass.dimensions), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_model_name = { &decal_pmd_e::evd_dimensions, "model_name", 0, "", ET_PMD, 0x0, 64, -1, offsetof(decal_pmd_e, model_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_model_skins = { &decal_pmd_e::evd_model_name, "model_skins", 0, "", ET_SKIN, 0x400, 64, 16, offsetof(decal_pmd_e, model_skins), -1, offsetof(decal_pmd_e, model_skins_count), 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_model_rotation = { &decal_pmd_e::evd_model_skins, "model_rotation", 0, &model_rotation_default, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(decal_pmd_e, model_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_model_scale = { &decal_pmd_e::evd_model_rotation, "model_scale", 0, &model_scale_default, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(decal_pmd_e, model_scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_play_animation = { &decal_pmd_e::evd_model_scale, "play_animation", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(decal_pmd_e, play_animation), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_rand_rotation = { &decal_pmd_e::evd_play_animation, "rand_rotation", 0, "", ET_STRING, 0x0, 3, -1, offsetof(decal_pmd_e, rand_rotation), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_clip2plane = { &decal_pmd_e::evd_rand_rotation, "clip2plane", 0, &def_clip2plane, ET_BOOL, 0x0, 1, -1, offsetof(decal_pmd_e, clip2plane), -1, -1, 0, ME_BOOL, 0 };

evalue_def_t *decal_pmd_e::get_evalue_root()
{
	return &evd_clip2plane;
}

decal_pmd_e::decal_pmd_e()
{
	model_skins_count = 0;
	model = 0;
	model_name[0] = 0;
	rand_rotation[0] = 0;
	for (int i = 0; i < 16; i++)
		model_skins[i][0] = 0;
	play_animation[0] = 0;
	model_rotation = model_rotation_default;
	model_scale = model_scale_default;
	clip2plane = false;
	model = 0;
	shards.init_mm(sizeof(pmd_shard_t), 16, &shard_mm);
}

void decal_pmd_e::destroy()
{
	if (model) {
		pmd_free(model);
		model = 0;
	}
	while (shards.get_count()) {
		((pmd_shard_t *)vdatalist_t::get_data(shards.get_first()))->parent->refs--;
		shards.remove_first();
	}
	decal_e::destroy();
}

// The names of the skins one behind the other, with an empty one at the end.
c_item_t *decal_pmd_e::load_model()
{
	char skins[1024];
	char *s = skins;
	for (int i = 0; i < 16; i++) {
		strcpy(s, model_skins[i]);
		s += strlen(s) + 1;
	}
	*s = 0;
	return pmd_alloc(model_name, skins);
}

void decal_pmd_e::init()
{
	decal_e::init();
	if (model_name[0]) {
		model = load_model();
		if (play_animation[0]) {
			pmd_set_anim_index(model, pmd_find_anim_name(model, play_animation));
			pmd_play(model, 1);
		}
	}
	rand_axes = 0;
	if (strchr(rand_rotation, 'x') || strchr(rand_rotation, 'X'))
		rand_axes |= 1;
	if (strchr(rand_rotation, 'y') || strchr(rand_rotation, 'Y'))
		rand_axes |= 2;
	if (strchr(rand_rotation, 'z') || strchr(rand_rotation, 'Z'))
		rand_axes |= 4;
}

void decal_pmd_e::draw(const vec3_t &)
{
	vdatalist_t::node_t *node = shards.get_first();
	while (model && node) {
		pmd_shard_t *shard = (pmd_shard_t *)vdatalist_t::get_data(node);
		rend_push();
		rend_translate(shard->parent->get_world_pos() + shard->position);
		rend_rotate(shard->direction);
		rend_rotate(shard->rotation);
		rend_scale(model_scale);
		pmd_draw_culled(model, 0);
		rend_pop();
		node = shards.get_next(node);
	}
}

void decal_pmd_e::handler()
{
	decal_e::handler();
	if (model) {
		pmd_update_time(model, server->loc_tdelta);
	}
}

void decal_pmd_e::new_at(const colldesc_t *collision, void *params, bool permanent)
{
	pmd_shard_t *shard = (pmd_shard_t *)vdatalist_t::get_data(shards.append());
	vec3_t direction;
	if (clip2plane)
		cartes_2_ypr(&direction, collision->plane * -1.0f);
	else
		cartes_2_ypr(&direction, collision->field_20);
	vec3_t rotation;
	rotation = model_rotation;
	if (rand_axes & 1)
		rotation[0] = sys_rand() * 360.0f;
	if (rand_axes & 2)
		rotation[1] = sys_rand() * 360.0f;
	if (rand_axes & 4)
		rotation[2] = sys_rand() * 360.0f;
	shard->permanent = permanent;
	shard->parent = (object_e *)collision->entity;
	shard->parent->refs++;
	shard->position.subm(collision->local_pos, shard->parent->get_world_pos());
	shard->direction = direction;
	shard->rotation = rotation;
	die_time = -1.0f;
}

bool decal_pmd_e::remove(int count)
{
	vdatalist_t::node_t *kept = 0;
	vdatalist_t::node_t *node;
	while ((node = shards.get_first()) != 0 && kept != node && count) {
		pmd_shard_t *shard = (pmd_shard_t *)vdatalist_t::get_data(node);
		count--;
		if (shard->permanent) {
			if (!kept)
				kept = node;
			shards.move_to_end(node);
			count++;
		} else {
			shard->parent->refs--;
			shards.remove_first();
		}
	}
	if (count)
		return false;
	if (!shards.get_count())
		die();
	return true;
}

int decal_pmd_e::remove_from(tmatcher_t *matcher)
{
	object_e *parent = 0;
	int removed = 0;
	vdatalist_t::node_t *dead = 0;
	for (vdatalist_t::node_t *node = shards.get_first(); node; node = shards.get_next(node)) {
		if (dead) {
			parent->refs--;
			shards.remove_pos(dead);
			dead = 0;
		}
		pmd_shard_t *shard = (pmd_shard_t *)vdatalist_t::get_data(node);
		if (!shard->permanent && matcher->validate(shard->parent)) {
			parent = shard->parent;
			removed++;
			dead = node;
		}
	}
	if (dead) {
		parent->refs--;
		shards.remove_pos(dead);
	}
	if (!shards.get_count())
		die();
	return removed;
}

void decal_pmd_e::die()
{
	decal_e::die();
	while (shards.get_count()) {
		((pmd_shard_t *)vdatalist_t::get_data(shards.get_first()))->parent->refs--;
		shards.remove_first();
	}
}

void decal_pmd_e::store_user_state(void *file)
{
	vfs_write(file, script, sizeof(script));
	int value = shards.get_count();
	vfs_write(file, &value, 4);
	for (vdatalist_t::node_t *node = shards.get_first(); node; node = shards.get_next(node)) {
		value = ((pmd_shard_t *)vdatalist_t::get_data(node))->parent->tid;
		vfs_write(file, &value, 4);
		vfs_write(file, vdatalist_t::get_data(node), sizeof(pmd_shard_t));
	}
}

void decal_pmd_e::restore_user_state(void *file)
{
	int count;
	vfs_read(file, script, sizeof(script));
	vfs_read(file, &count, 4);
	while (count--) {
		int id;
		pmd_shard_t *shard = (pmd_shard_t *)shards.append();
		vfs_read(file, &id, 4);
		vfs_read(file, shard, sizeof(pmd_shard_t));
		entity_t *entity;
		entity_t *parent = 0;
		spawn_search("s=%d?t=%d", sid, 1);
		do {
			entity = spawn_search_get();
			if (!entity)
				break;
			parent = entity->tid == id ? entity : 0;
		} while (!parent);
		spawn_search_stop();
		if (!parent) {
			message("cannot find parent for shard");
			shards.remove_last();
		} else {
			shard->parent = (object_e *)parent;
			parent->refs++;
		}
	}
	decal_register(server, this, shards.get_count());
}
