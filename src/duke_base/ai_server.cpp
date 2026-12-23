// The scheduler of the monsters and the sounds of explosions (0xc4670..0xc53e6). The file name is ours; see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include <stdlib.h>
#include <string.h>
#include "game/ai_server.h"
#include "game/anim_set.h"
#include "game/api.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/camera_effect_explosion_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_system.h"

const char *classname_ai_server = "ai_server";

ai_server_t::ai_server_t()
{
	requests = (request_t *)mem_sys_alloc(64 * sizeof(request_t));
	request_count = 64;
	memset(requests, 0, 64 * sizeof(request_t));
	for (int i = 0; i < 256; i++)
		limits[i] = 1;
	max_limit = 0;
	queue = 0;
	update_limit();
	seen_time = 0.0f;
	time = 0.0f;
	sounds_started = false;
	memset(explosions, 0, sizeof(explosions));
	memset(explo_sounds, 0, sizeof(explo_sounds));
	targets.init_mm(8, &game_module->mm);
	anim_sets.init_mm(16, &game_module->mm);
	sounds = new delay_list_t;
}

ai_server_t::~ai_server_t()
{
	mem_sys_free(requests);
	mem_sys_free(queue);
	if (targets.get_count())
		targets.remove_all();
	if (anim_sets.get_count())
		anim_sets.remove_all();
	delete sounds;
	sounds = 0;
}

void ai_server_t::load_sounds()
{
	if (snd_new) {
		explo_sounds[0][0] = snd_new("sounds/e01/explo/explode01.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[0][1] = snd_new("sounds/e01/explo/explode02.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[0][2] = snd_new("sounds/e01/explo/explode03.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[0][3] = snd_new("sounds/e01/explo/explode04.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[0][4] = snd_new("sounds/e01/explo/explode05.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[1][0] = snd_new("sounds/e01/explo/barrel_explode01.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[1][1] = snd_new("sounds/e01/explo/barrel_explode02.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[1][2] = snd_new("sounds/e01/explo/barrel_explode03.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[2][0] = snd_new("sounds/e01/explo/crate_explode01.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[2][1] = snd_new("sounds/e01/explo/crate_explode02.ogg", 0, (entity_proc_t *)-1);
		explo_sounds[2][2] = snd_new("sounds/e01/explo/crate_explode03.ogg", 0, (entity_proc_t *)-1);
	}
	if (sounds && !sounds->initialized)
		sounds->init(0.1f);
}

void ai_server_t::free_sounds()
{
	for (int i = 0; i < EXPLO_KINDS; i++) {
		for (int j = 0; j < EXPLO_SOUNDS; j++) {
			if (explo_sounds[i][j])
				snd_delete(explo_sounds[i][j]);
			explo_sounds[i][j] = 0;
		}
	}
}

void ai_server_t::set_limit(unsigned char type, unsigned int limit)
{
	if (limit >= 1) {
		limits[type] = limit;
		update_limit();
	}
}

void ai_server_t::update_limit()
{
	unsigned int old = max_limit;
	for (int i = 0; i < 256; i++)
		max_limit = __max(max_limit, limits[i]);
	if (max_limit != old) {
		int *new_queue = (int *)mem_sys_alloc(max_limit * 256 * sizeof(int));
		if (queue)
			mem_sys_free(queue);
		queue = new_queue;
	}
}

void ai_server_t::serve(double now, request_t *request)
{
	if (request->pending) {
		request->pending = 0;
		if (request->entity->type & 2 && request->entity->type_user & 1 && request->entity->alive())
			((class_136e40 *)request->entity)->vf_107(now, request->type);
	}
}

// The same as serve_all.
inline void ai_server_t::serve_rest()
{
	unsigned int i;
	memset(queue, -1, max_limit * 256 * sizeof(int));
	for (i = 0; i < request_count; i++) {
		if (requests[i].entity && requests[i].pending && requests[i].entity->get_time() >= requests[i].time) {
			if (requests[i].type == 0) {
				serve(requests[i].entity->get_time(), &requests[i]);
			} else {
				int n = limits[requests[i].type];
				bool done = false;
				int *slot = &queue[max_limit * requests[i].type];
				while (n-- && !done) {
					if (*slot == -1) {
						*slot = i;
						done = true;
					} else if (requests[i].time < requests[*slot].time) {
						*slot = i;
					}
					slot++;
				}
			}
		}
	}
	for (i = 0; i < 256; i++) {
		int n = limits[i];
		int *slot = &queue[max_limit * i];
		while (n-- && *slot != -1) {
			serve(requests[*slot].entity->get_time(), &requests[*slot]);
			slot++;
		}
	}
}

void ai_server_t::update(double now)
{
	time = (float)now;
	play_explosions();
	serve_all();
	serve_rest();
}

// Every request without a limit, and of every type with a limit the oldest ones.
void ai_server_t::serve_all()
{
	unsigned int i;
	memset(queue, -1, max_limit * 256 * sizeof(int));
	for (i = 0; i < request_count; i++) {
		if (requests[i].entity && requests[i].pending && requests[i].entity->get_time() >= requests[i].time) {
			if (requests[i].type == 0) {
				serve(requests[i].entity->get_time(), &requests[i]);
			} else {
				int *slot = &queue[max_limit * requests[i].type];
				int n = limits[requests[i].type];
				bool done = false;
				while (n-- && !done) {
					if (*slot == -1) {
						*slot = i;
						done = true;
					} else if (requests[i].time < requests[*slot].time) {
						*slot = i;
					}
					slot++;
				}
			}
		}
	}
	for (i = 0; i < 256; i++) {
		int n = limits[i];
		int *slot = &queue[max_limit * i];
		while (n-- && *slot != -1) {
			serve(requests[*slot].entity->get_time(), &requests[*slot]);
			slot++;
		}
	}

}

// A sound for every few explosions, in random order, and one shake of the camera.
void ai_server_t::play_explosions()
{
	int total = 0;
	int i, j;
	if (!sounds_started) {
		for (i = 0; i < EXPLO_KINDS; i++) {
			for (j = 0; j < EXPLO_SOUNDS; j++) {
				if (explo_sounds[i][j]) {
					snd_volume(explo_sounds[i][j], 0.0f);
					snd_play(explo_sounds[i][j]);
				}
			}
		}
		sounds_started = true;
	}
	for (i = 0; i < EXPLO_KINDS; i++) {
		int order[EXPLO_SOUNDS];
		memset(order, -1, sizeof(order));
		int count = 0;
		for (j = 0; j < EXPLO_SOUNDS; j++)
			count += explo_sounds[i][j] != 0;
		int n = 0;
		if (explosions[i] > 0) {
			if (explosions[i] <= 1)
				n = 1;
			else if (explosions[i] <= 3)
				n = 2;
			else if (explosions[i] <= 5)
				n = 3;
			else
				n = explosions[i] > 9 ? 5 : 4;
			total += explosions[i];
			explosions[i] = 0;
		}
		n = __min(n, count);
		for (j = 0; j < count; j++)
			order[j] = j;
		for (j = 0; j < count; j++) {
			int k = rand() % count;
			int t = order[j];
			order[j] = order[k];
			order[k] = t;
		}
		for (j = 0; j < n; j++) {
			snd_volume(explo_sounds[i][order[j]], 1.0f);
			snd_play(explo_sounds[i][order[j]]);
		}
		if (total > 5 && rand() % 4 == 0) {
			actor_player_e *player = game_module->sub_e7060(0);
			if (player)
				player->sub_77fb0("holycrap", 0.5f, false, false);
		}
	}
	if (total > 0) {
		if (game_module->game->world) {
			game_base_proc_t *game = game_module->game;
			camera_effect_explosion_e *effect = (camera_effect_explosion_e *)game_module->sub_e9120(game->world, classname_camera_effect_explosion, 0);
			if (effect) {
				effect->strength = __min(10.0f, (float)total);
				effect->init();
				effect->vf_64();
			}
		}
	}
}

void ai_server_t::add_request(entity_t *entity, double when, unsigned char type)
{
	unsigned int i;
	for (i = 0; i < request_count; i++) {
		if (requests[i].pending && requests[i].entity == entity && requests[i].type == type)
			return;
	}
	int slot = -1;
	for (i = 0; i < request_count; i++) {
		if (!requests[i].pending) {
			slot = i;
			break;
		}
	}
	if (slot == -1) {
		request_t *grown = (request_t *)mem_sys_alloc((request_count + 32) * sizeof(request_t));
		memset(grown, 0, (request_count + 32) * sizeof(request_t));
		memcpy(grown, requests, request_count * sizeof(request_t));
		slot = request_count;
		mem_sys_free(requests);
		requests = grown;
		request_count += 32;
	}
	if (slot >= 0) {
		requests[slot].entity = entity;
		requests[slot].time = when;
		requests[slot].type = type;
		requests[slot].pending = 1;
	}
}

void ai_server_t::remove_requests(entity_t *entity)
{
	for (unsigned int i = 0; i < request_count; i++) {
		if (requests[i].entity == entity)
			requests[i].pending = 0;
	}
}

void ai_server_t::add_explosions(int count, int kind)
{
	explosions[kind] += count;
}

// Counts what happens to the monsters of a class; the player comments on it now and then.
void ai_server_t::monster_seen(entity_t *monst, int kind)
{
	game_state_t *state = game_module->state;
	actor_player_e *player = game_module->sub_e7060(0);
	if (!player || !(monst->type & 2) || !(monst->type_user & 0x20))
		return;
	if (kind == 1) {
		seen_time = time;
		return;
	}
	if (kind != 0 && kind != 2 && kind != 3)
		return;
	if (((class_12b838 *)monst)->flags.shrunk)
		return;
	char name[16];
	v_strncpy(name, monst->get_classname(), 15);
	name[12] = 0;
	unsigned char id = game_module->sub_e7720(name);
	if (++state->kill_counts[id][kind] > 0) {
		int n = player->sub_7bbe0(monst, kind);
		state->kill_counts[id][kind] -= rand() % n + n;
	}
	if (kind == 2 || kind == 3) {
		memmove(&state->kill_times[1], &state->kill_times[0], 7 * sizeof(float));
		state->kill_times[0] = sys_get_time();
		if ((float)sys_get_time() - state->kill_times[4] <= 1.0f && rand() % 2 == 0)
			player->sub_7bbe0(monst, 5);
	}
}

void ai_server_t::set_target(object_e *object, bool add)
{
	if (add)
		targets.append(object);
	else
		targets.remove_ptr(object);
}

void ai_server_t::add_anim_set(anim_set_t *set)
{
	if (!anim_sets.find_ptr_try(set, 0))
		anim_sets.append(set);
}

void ai_server_t::unload_anim_sets(bool all)
{
	for (vptrlist_t::node_t *node = anim_sets.get_first(); node; node = anim_sets.get_next(node)) {
		anim_set_t *set = (anim_set_t *)vptrlist_t::get_ptr(node);
		if (set->refs > 0 && !all)
			continue;
		if (set->loaded)
			set->unload(1);
	}
}

object_e *ai_server_t::nearest_target(object_e *from)
{
	float best = 3.37e38f;
	object_e *nearest = 0;
	for (vptrlist_t::node_t *node = targets.get_first(); node; node = targets.get_next(node)) {
		object_e *object = (object_e *)vptrlist_t::get_ptr(node);
		float d = object->get_world_pos().dist_squared(from->get_world_pos());
		if (d < best) {
			best = d;
			nearest = object;
		}
	}
	return nearest;
}
