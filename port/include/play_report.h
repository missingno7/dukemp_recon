// For port/tests/play.py only: answers to its questions about the game, and a note of what happens in each frame. Read and called like
// touch_situation.h. Nothing here runs unless the environment variable DUKEMP_TALK is set, and only the question "place" changes the game.
#ifndef PLAY_REPORT_H
#define PLAY_REPORT_H
#include "game/gen/boss_mechnukem_e.h"
#include "game/gen/boss_mechnukem_head_e.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/boss_queenroach_e.h"
#include "game/gen/boss_wozma_e.h"
#include "game/gen/breakable_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/class_138490.h"
#include "game/gen/game_track_e.h"
#include "game/gen/obstacle_e.h"
#include "game/gen/roach_pod_e.h"
#include "game/gen/ui_hdl_letterbox_e.h"

static bool play_is(entity_t *e, const char *name) { return e->get_classname() && !strcmp(e->get_classname(), name); }

// Health of everything that has some; -1: has none. state: of monsters, bosses and the player
static float play_health(entity_t *e, int *state)
{
	*state = 0;
	if ((e->type & 2) && (e->type_user & 0x100)) {
		actor_player_e *p = (actor_player_e *)e;
		*state = p->field_b7c;
		return p->field_111c ? (float)p->field_111c->health : -1.0f;
	}
	if (play_is(e, "boss_porkchopper")) {
		*state = ((boss_porkchopper_e *)e)->started;
		return ((boss_porkchopper_e *)e)->health;
	}
	if (play_is(e, "boss_queenroach")) {
		*state = ((boss_queenroach_e *)e)->state;
		return ((boss_queenroach_e *)e)->health;
	}
	if (play_is(e, "boss_mechnukem_head")) {
		*state = ((boss_mechnukem_head_e *)e)->state;
		return ((boss_mechnukem_head_e *)e)->health;
	}
	if (play_is(e, "boss_wozma"))
		return ((boss_wozma_e *)e)->health;
	if (play_is(e, "roach_pod"))
		return ((roach_pod_e *)e)->health;
	if (play_is(e, "obstacle"))
		return (float)((obstacle_e *)e)->health;
	if (play_is(e, "breakable") || play_is(e, "breakable_adv") || play_is(e, "breakable_obstacle"))
		return (float)((breakable_e *)e)->health;
	if (!strncmp(e->get_classname() ? e->get_classname() : "", "monst_", 6) && (e->type_user & 0x20)) {
		*state = ((class_12b838 *)e)->state;
		return ((class_12b838 *)e)->health;
	}
	return -1.0f;
}

// Entities that only this side of the connection knows have the number -1: they go by their address
static const char *play_id(entity_t *e)
{
	static char text[4][24];
	static int n;
	char *t = text[n++ & 3];
	if (e->uid == -1)
		sprintf(t, "@%p", (void *)e);
	else
		sprintf(t, "%d", e->uid);
	return t;
}

static entity_t *play_find(const char *id)
{
	entity_proc_t *world = game_module->game->world;
	entity_t *e = 0;
	if (world) {
		spawn_search("s=%d", world->sid);
		while ((e = spawn_search_get()) != 0 && strcmp(play_id(e), id));
		spawn_search_stop();
	}
	return e;
}

static actor_player_e *play_player()
{
	return game_module->game->world ? game_module->sub_e7060(game_module->game->world) : 0;
}

static void play_say_entity(entity_t *e)
{
	int state;
	float health = play_health(e, &state);
	vec3_t pos(0.0f, 0.0f, 0.0f);
	float radius = 0.0f;
	// Objects of a world have a place; those of the interface and pure logic have none
	bool object = (e->type & 1) != 0;
	if (object) {
		pos = ((object_e *)e)->get_world_pos();
		radius = ((object_e *)e)->mass.bsphere.radius;
	}
	port_say("%s\t%s\t%s\t%x\t%x\t%.2f %.2f %.2f\t%.1f\t%.2f\t%d\t%s", play_id(e), e->get_classname(), e->name, e->type, e->type_user, pos[0], pos[1], pos[2], radius,
		health, state, e->owner ? e->owner->name : "");
}

// An area: active, its corners in the world, and points inside it that lie on a track of the player, each with the height of the ground below
static void play_area(class_1379c8 *a)
{
	vec3_t min, max, low, high, p, q;
	int found = 0;
	actor_player_e *player = play_player();
	a->update_transforms();
	a->get_range(&min, &max);
	for (int i = 0; i < 8; i++) {
		p = vec3_t(i & 1 ? max[0] : min[0], i & 2 ? max[1] : min[1], i & 4 ? max[2] : min[2]);
		a->mass.axial.matrix.mult_point(&p);
		for (int k = 0; k < 3; k++) {
			low[k] = !i || p[k] < low[k] ? p[k] : low[k];
			high[k] = !i || p[k] > high[k] ? p[k] : high[k];
		}
	}
	port_say("area\t%d\t%.1f %.1f %.1f\t%.1f %.1f %.1f", (int)a->area_active.value, low[0], low[1], low[2], high[0], high[1], high[2]);
	if (!player)
		return;
	vptrlist_t tracks;
	tracks.init_mm(16, &game_module->mm);
	spawn_search("s=%d?t=%d?Y=%d", a->sid, 0x20, 1);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get())
		if (((class_138490 *)e)->area_active.value)
			tracks.append(e);
	spawn_search_stop();
	enum { N = 7 };
	for (int n = 0; n < N * N * N && found < 400; n++) {
		static const float part[N] = { 0.5f, 0.35f, 0.65f, 0.2f, 0.8f, 0.05f, 0.95f };
		p = vec3_t(min[0] + (max[0] - min[0]) * part[n % N], min[1] + (max[1] - min[1]) * part[n / N % N], min[2] + (max[2] - min[2]) * part[n / N / N]);
		a->mass.axial.matrix.mult_point(&p);
		if (!a->inside(p))
			continue;
		for (vptrlist_t::node_t *node = tracks.get_first(); node; node = tracks.get_next(node)) {
			class_138490 *track = (class_138490 *)vptrlist_t::get_ptr(node);
			q = p;
			track->vf_123(&q);
			q[1] = p[1];
			if (!a->inside(q))
				continue;
			vec3_t to = q - vec3_t(0.0f, 1000.0f, 0.0f), hit = to;
			bool ground = phys_ray_collide(a->server, q, to, &hit, &player->mass.stop_matcher, &player->mass.stop_matcher);
			port_say("point\t%.1f %.1f %.1f\t%.1f\t%s", q[0], q[1], q[2], ground ? q[1] - hit[1] : -1.0f, track->name);
			found++;
		}
	}
	tracks.remove_all();
}

// Where a player on each track would be closest to a place
static void play_near(const vec3_t &place)
{
	actor_player_e *player = play_player();
	if (!player)
		return;
	vptrlist_t tracks;
	tracks.init_mm(16, &game_module->mm);
	spawn_search("s=%d?t=%d?Y=%d", player->sid, 0x20, 1);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get())
		if (((class_138490 *)e)->area_active.value)
			tracks.append(e);
	spawn_search_stop();
	for (vptrlist_t::node_t *node = tracks.get_first(); node; node = tracks.get_next(node)) {
		class_138490 *track = (class_138490 *)vptrlist_t::get_ptr(node);
		vec3_t q = place;
		track->vf_123(&q);
		q[1] = place[1];
		vec3_t to = q - vec3_t(0.0f, 1000.0f, 0.0f), hit = to;
		bool ground = phys_ray_collide(track->server, q, to, &hit, &player->mass.stop_matcher, &player->mass.stop_matcher);
		port_say("point\t%.1f %.1f %.1f\t%.1f\t%s", q[0], q[1], q[2], ground ? q[1] - hit[1] : -1.0f, track->name);
	}
	tracks.remove_all();
}

static void play_say_player(actor_player_e *p)
{
	const player_stats_t *s = p->field_111c;
	const vec3_t &pos = p->get_world_pos();
	port_say("uid\t%d", p->uid);
	port_say("pos\t%.2f %.2f %.2f", pos[0], pos[1], pos[2]);
	port_say("yaw\t%.1f", p->mass.c_rotation[1]);
	port_say("rotation\t%.1f %.1f %.1f", p->mass.c_rotation[0], p->mass.c_rotation[1], p->mass.c_rotation[2]);
	port_say("size\t%.1f %.1f %.1f", p->mass.dimensions[0], p->mass.dimensions[1], p->mass.dimensions[2]);
	port_say("state\t%d", p->field_b7c);
	port_say("anim\t%d", p->field_c10);
	port_say("busy\t%d", p->field_c1c);
	port_say("ground\t%d", (int)p->on_ground);
	port_say("held\t%d", (int)p->field_a14);
	port_say("ended\t%d", (int)p->field_ec0);
	port_say("track\t%s", p->field_b20 ? p->field_b20->name : "");
	port_say("restart\t%.2f", p->field_e0c);
	port_say("hand\t%d", p->field_df0 ? p->field_df0->weapon : -1);
	port_say("next\t%d", p->field_df4 ? p->field_df4->weapon : -1);
	if (!s)
		return;
	port_say("health\t%d", s->health);
	port_say("max_health\t%.0f", s->max_health);
	char have[16];
	for (int i = 0; i < 12; i++)
		have[i] = s->have_weapon[i] ? '1' : '0';
	have[12] = 0;
	port_say("weapons\t%s", have);
	port_say("ammo\t%d %d %d %d %d", s->ammo[0], s->ammo[1], s->ammo[2], s->ammo[3], s->ammo[4]);
	port_say("power\t%.2f %.2f %.2f", s->power[0], s->power[1], s->power[2]);
	port_say("keys\t%d %d %d", s->keys[0], s->keys[1], s->keys[2]);
	port_say("nukes\t%.0f", s->nukes);
	port_say("secrets\t%.0f", s->secrets);
	port_say("kills\t%.0f", s->kills);
	port_say("bombs\t%.0f", s->bombs);
	port_say("time\t%.3f", s->time);
}

static void play_say_game()
{
	game_base_proc_t *g = game_module->game;
	game_state_t *s = game_module->state;
	port_say("mode\t%d", g->mode);
	port_say("next_mode\t%d", g->next_mode);
	port_say("map\t%s", g->world ? g->world->name : "");
	port_say("entering\t%d", g->field_534);
	port_say("asleep\t%d", (int)g->maps_asleep);
	port_say("requests\t%d", g->requests.get_count());
	port_say("demo\t%d", g->field_568 != 0);
	port_say("skip\t%d", g->skipable_script != 0);
	port_say("credits\t%.1f", g->field_5b4);
	port_say("fade\t%.2f", game_module->sub_e71b0());
	port_say("letterbox\t%d", game_module->letterbox_count);
	port_say("loc_time\t%.3f", g->world ? g->world->loc_time : 0.0);
	for (vptrlist_t::node_t *node = g->maps.get_first(); node; node = node->next)
		port_say("loaded\t%s", ((entity_proc_t *)node->ptr)->name);
	port_say("name\t%s", s->name);
	port_say("difficulty\t%d", s->difficulty);
	port_say("cheated\t%d", (int)s->unk_24[s->difficulty]);
	port_say("checkpoint\t%s\t%s\t%d", s->checkpoint_map, s->checkpoint_name, s->checkpoint_track);
	port_say("started\t%d", (int)s->field_2a770);
	entity_t *view = wm_get_object(0);
	port_say("view\t%s\t%s", view ? view->get_classname() : "", view ? view->name : "");
	entity_t *input = wm_get_input(0);
	port_say("input\t%s\t%s", input ? input->get_classname() : "", input ? input->name : "");
	for (int d = 0; d < 3; d++)
		for (int i = 0; i < 8; i++)
			for (int k = 0; k < 3; k++)
				if (s->finished[d][i][k]) {
					const player_stats_t &r = s->results[d][i][k];
					port_say("finished\t%d %d %d\t%.0f %.0f %.0f %.1f", d, i, k, r.nukes, r.secrets, r.kills, r.time);
				}
}

static void play_ask(const char *what)
{
	entity_proc_t *world = game_module && game_module->game ? game_module->game->world : 0;
	actor_player_e *player;
	entity_t *e;
	float x, y, z, yaw;
	char id[64], name[64];

	if (!game_module || !game_module->game)
		return;
	if (!strcmp(what, "game"))
		play_say_game();
	else if (!strcmp(what, "player")) {
		if ((player = play_player()) != 0)
			play_say_player(player);
	} else if (!strcmp(what, "list")) {
		if (!world)
			return;
		spawn_search("s=%d", world->sid);
		while ((e = spawn_search_get()) != 0)
			play_say_entity(e);
		spawn_search_stop();
	} else if (sscanf(what, "entity %63s", id) == 1) {
		if ((e = play_find(id)) != 0)
			play_say_entity(e);
	} else if (sscanf(what, "area %63s", id) == 1) {
		if ((e = play_find(id)) != 0 && (e->type & 0x20))
			play_area((class_1379c8 *)e);
	} else if (sscanf(what, "track %63s", id) == 1) {
		if ((e = play_find(id)) != 0 && (play_is(e, "game_track") || play_is(e, "game_track_auto"))) {
			game_track_e *track = (game_track_e *)e;
			for (int i = 0; i < track->route_point_count; i++)
				port_say("%.1f %.1f %.1f", track->route_point[i][0], track->route_point[i][1], track->route_point[i][2]);
		}
	} else if (sscanf(what, "near %f %f %f", &x, &y, &z) == 3) {
		play_near(vec3_t(x, y, z));
	} else if (sscanf(what, "pins %63s", id) == 1) {
		if ((e = play_find(id)) != 0) {
			bool accessible;
			for (pin_t *p = e->next_pin(0, &accessible); p; p = e->next_pin(p, &accessible))
				port_say("%s\t%s\t%d", p->name, p->assignment == PA_output ? "out" : "in", (int)p->value);
		}
	} else if (sscanf(what, "get %63s %63s", id, name) == 2) {
		char text[512];
		if ((e = play_find(id)) != 0 && e->get_evalue_def(name)) {
			text[0] = 0;
			e->get_value(name, 0, text, sizeof(text));
			port_say("%s", text);
		}
	} else if (sscanf(what, "monster %63s", id) == 1) {
		int state;
		if ((e = play_find(id)) != 0 && !strncmp(e->get_classname(), "monst_", 6) && play_health(e, &state) != -1.0f) {
			class_12b838 *m = (class_12b838 *)e;
			port_say("sees\t%d", (int)m->flags.sees_player);
			port_say("alert\t%d", (int)m->flags.alert);
			port_say("dead\t%d", (int)m->flags.dead);
			port_say("dormant\t%d", (int)m->flags.dormant);
			port_say("boss\t%d", (int)m->flags.boss);
			port_say("anim\t%d", m->anim);
			port_say("state\t%d", m->state);
			port_say("health\t%.2f", m->health);
			port_say("max_health\t%.2f", m->max_health);
			port_say("ranged\t%.1f %.1f", m->damage_ranged, m->ranged_dist);
			port_say("melee\t%.1f %.1f", m->damage_melee, m->melee_dist);
			port_say("vision\t%.1f %.1f", m->vision_dist, m->vision_ang);
			port_say("yaw\t%.1f", m->mass.c_rotation[1]);
			port_say("size\t%.1f %.1f %.1f", m->mass.dimensions[0], m->mass.dimensions[1], m->mass.dimensions[2]);
		}
	} else if (sscanf(what, "place %f %f %f %f", &x, &y, &z, &yaw) == 4) {
		// The way of the game itself to bring the player to another place (map_change_e, area_teleport_e)
		if ((player = play_player()) != 0) {
			if (player->field_b7c != 3 && player->field_b7c != 13)
				player->sub_775d0(3);
			player->vf_134(vec3_t(x, y, z), vec3_t(0.0f, yaw, 0.0f));
		}
	}
}

// Notes what has come, gone and lost health since the last frame, in the present map
struct play_seen_t {
	entity_t *entity;
	int uid;
	unsigned int frame;
	float health;
	int state;
	char id[24], name[64], label[64];
};

static void play_watch(game_base_proc_t *game)
{
	enum { ROOM = 16384 };
	static play_seen_t *seen;
	static int sid = -1, used;
	static unsigned int frame;

	if (!port_talking())
		return;
	port_ask = play_ask;
	if (!seen)
		seen = (play_seen_t *)mem_sys_alloc(ROOM * sizeof(play_seen_t));
	int now = game->world ? game->world->sid : -1;
	bool fresh = now != sid || used > ROOM / 2;
	if (now != sid)
		port_note("map\t%s", game->world ? game->world->name : "");
	if (fresh) {
		memset(seen, 0, ROOM * sizeof(play_seen_t));
		used = 0;
	}
	sid = now;
	frame++;
	if (!game->world)
		return;
	spawn_search("s=%d", now);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get()) {
		unsigned int i = (unsigned int)((size_t)e >> 4) & (ROOM - 1);
		int state;
		float health = play_health(e, &state);
		for (; seen[i].entity && seen[i].entity != e; i = (i + 1) & (ROOM - 1));
		play_seen_t &s = seen[i];
		if (!s.entity)
			used++;
		if (!s.entity || !s.frame || s.uid != e->uid || strcmp(s.name, e->get_classname())) {
			if (s.frame)
				port_note("gone\t%s\t%s\t%s", s.id, s.name, s.label);
			s.entity = e;
			s.uid = e->uid;
			strcpy(s.id, play_id(e));
			v_strncpy0(s.name, e->get_classname(), sizeof(s.name));
			v_strncpy0(s.label, e->name, sizeof(s.label));
			if (!fresh) {
				vec3_t p(0.0f, 0.0f, 0.0f);
				if (e->type & 1)
					p = ((object_e *)e)->mass.r_position;
				port_note("born\t%s\t%s\t%s\t%.1f %.1f %.1f", s.id, s.name, s.label, p[0], p[1], p[2]);
			}
		} else {
			if (health != s.health)
				port_note("health\t%s\t%s\t%s\t%.2f\t%.2f", s.id, s.name, s.label, s.health, health);
			if (state != s.state)
				port_note("state\t%s\t%s\t%s\t%d\t%d", s.id, s.name, s.label, s.state, state);
		}
		s.health = health;
		s.state = state;
		s.frame = frame;
	}
	spawn_search_stop();
	for (int i = 0; i < ROOM; i++)
		if (seen[i].frame && seen[i].frame != frame) {
			port_note("gone\t%s\t%s\t%s", seen[i].id, seen[i].name, seen[i].label);
			seen[i].frame = 0;  // stays as a mark for the search
		}
}

#endif
