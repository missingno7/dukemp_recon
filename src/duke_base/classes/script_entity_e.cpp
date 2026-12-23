// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/loop_forever.h"
#include "game/gen/script_entity_e.h"
#include "game/gen/actor_model_e.h"
#include "game/gen/utility_track_e.h"
#include "game/game_process.h"
#include "p3/if_rend.h"
#include "p3/p3_asm.h"
#include <float.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_script_entity = "script_entity";

static const int def_target_point = 0;
static const float def_target_time = 0.0f;
static const int def_target_type = 0;
static const int def_anim_loop = -1;
static const int def_wait_type = 0;
static const float def_wait_value = 0.0f;
static const float def_run_for = 0.0f;
static const int def_trigger_value = 0;
static const float def_trigger_delay = 0.0f;
static const bool def_skipable = false;
static const char *enum_target_type[] = { "NONE", (const char *)0, "POINT", (const char *)1, "TRACK", (const char *)2, 0 };
static const char *enum_wait_type[] = { "NONE", (const char *)0, "TIME", (const char *)1, "COMMAND", (const char *)2, "PIN", (const char *)3, 0 };
static vec3_t pointlist_default(0.0f, 0.0f, 0.0f);
static vec3_t target_orient_default(0.0f, 0.0f, 0.0f);
static bool def_letterbox = false;
static bool def_start_active = false;
static bool def_always_play = false;
static bool def_ground = false;

evalue_def_t script_entity_e::evd_letterbox = { &object_e::evd_useable, "letterbox", 0, &def_letterbox, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, letterbox), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_start_active = { &script_entity_e::evd_letterbox, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_skipable = { &script_entity_e::evd_start_active, "skipable", 0, &def_skipable, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, skipable), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_always_play = { &script_entity_e::evd_skipable, "always_play", 0, &def_always_play, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, always_play), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_pointlist = { &script_entity_e::evd_always_play, "pointlist", 0, &pointlist_default, ET_POINT, 0x282, sizeof(vec3_t), 8, offsetof(script_entity_e, pointlist), -1, offsetof(script_entity_e, pointlist_count), 0, ME_POINT, 0 };
evalue_def_t script_entity_e::evd_entity_name = { &script_entity_e::evd_pointlist, "entity_name", 0, "", ET_STRING, 0x102, sizeof(dstring_t), 8, offsetof(script_entity_e, entity_name), -1, offsetof(script_entity_e, entity_name_count), 0, ME_DSTRING, 0 };
evalue_def_t script_entity_e::evd_target_type = { &script_entity_e::evd_entity_name, "target_type", 0, &def_target_type, ET_ENUM, 0x102, sizeof(int), 8, offsetof(script_entity_e, target_type), -1, offsetof(script_entity_e, target_type_count), 0, ME_INT, (void *)enum_target_type };
evalue_def_t script_entity_e::evd_target_track = { &script_entity_e::evd_target_type, "target_track", 0, "", ET_STRING, 0x102, sizeof(dstring_t), 8, offsetof(script_entity_e, target_track), -1, offsetof(script_entity_e, target_track_count), 0, ME_DSTRING, 0 };
evalue_def_t script_entity_e::evd_target_point = { &script_entity_e::evd_target_track, "target_point", 0, &def_target_point, ET_INT, 0x102, sizeof(int), 8, offsetof(script_entity_e, target_point), -1, offsetof(script_entity_e, target_point_count), 0, ME_INT, 0 };
evalue_def_t script_entity_e::evd_target_orient = { &script_entity_e::evd_target_point, "target_orient", 0, &target_orient_default, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, offsetof(script_entity_e, target_orient), -1, offsetof(script_entity_e, target_orient_count), 0, ME_POINT, 0 };
evalue_def_t script_entity_e::evd_target_time = { &script_entity_e::evd_target_orient, "target_time", 0, &def_target_time, ET_REAL, 0x102, 4, 8, offsetof(script_entity_e, target_time), -1, offsetof(script_entity_e, target_time_count), 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_animation = { &script_entity_e::evd_target_time, "animation", 0, "", ET_FILE, 0x102, 64, 8, offsetof(script_entity_e, animation), -1, offsetof(script_entity_e, animation_count), 0, ME_STRING, (void *)".grn|/models/" };
evalue_def_t script_entity_e::evd_ground = { &script_entity_e::evd_animation, "ground", 0, &def_ground, ET_BOOL, 0x102, 1, 8, offsetof(script_entity_e, ground), -1, offsetof(script_entity_e, ground_count), 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_anim_loop = { &script_entity_e::evd_ground, "anim_loop", 0, &def_anim_loop, ET_INT, 0x102, sizeof(int), 8, offsetof(script_entity_e, anim_loop), -1, offsetof(script_entity_e, anim_loop_count), 0, ME_INT, 0 };
evalue_def_t script_entity_e::evd_wait_type = { &script_entity_e::evd_anim_loop, "wait_type", 0, &def_wait_type, ET_ENUM, 0x102, sizeof(int), 8, offsetof(script_entity_e, wait_type), -1, offsetof(script_entity_e, wait_type_count), 0, ME_INT, (void *)enum_wait_type };
evalue_def_t script_entity_e::evd_wait_value = { &script_entity_e::evd_wait_type, "wait_value", 0, &def_wait_value, ET_REAL, 0x102, 4, 8, offsetof(script_entity_e, wait_value), -1, offsetof(script_entity_e, wait_value_count), 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_run_for = { &script_entity_e::evd_wait_value, "run_for", 0, &def_run_for, ET_REAL, 0x102, 4, 8, offsetof(script_entity_e, run_for), -1, offsetof(script_entity_e, run_for_count), 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_trigger_value = { &script_entity_e::evd_run_for, "trigger_value", 0, &def_trigger_value, ET_INT, 0x102, sizeof(int), 8, offsetof(script_entity_e, trigger_value), -1, offsetof(script_entity_e, trigger_value_count), 0, ME_INT, 0 };
evalue_def_t script_entity_e::evd_trigger_delay = { &script_entity_e::evd_trigger_value, "trigger_delay", 0, &def_trigger_delay, ET_REAL, 0x102, 4, 8, offsetof(script_entity_e, trigger_delay), -1, offsetof(script_entity_e, trigger_delay_count), 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_commandlist = { &script_entity_e::evd_trigger_delay, "commandlist", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"entity_name target_type target_track target_point target_orient target_time ground animation anim_loop wait_type wait_value run_for trigger_value trigger_delay" };

script_command_t::script_command_t()
{
	triggered = false;
	anim = 0;
	finished = false;
	track_time = 0.0f;
	track_point = 0;
	track_step = 1;
	track_speed = 0.0f;
}

script_entity_e::script_entity_e()
{
	letterbox = def_letterbox;
	start_active = def_start_active;
	skipable = false;
	always_play = def_always_play;
	pointlist = 0;
	pointlist_count = 0;
	entity_name = 0;
	entity_name_count = 0;
	target_type = 0;
	target_type_count = 0;
	target_track = 0;
	target_track_count = 0;
	target_point = 0;
	target_point_count = 0;
	target_orient = 0;
	target_orient_count = 0;
	target_time = 0;
	target_time_count = 0;
	ground = 0;
	ground_count = 0;
	animation = 0;
	animations = 0;
	animation_count = 0;
	anim_loop = 0;
	anim_loop_count = 0;
	wait_type = 0;
	wait_type_count = 0;
	wait_value = 0;
	wait_value_count = 0;
	run_for = 0;
	run_for_count = 0;
	trigger_value = 0;
	trigger_value_count = 0;
	trigger_delay = 0;
	trigger_delay_count = 0;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	input.assign(PA_input);
	input.set_type(PT_logical);
	regp(&input, "input");
	finished.assign(PA_output);
	finished.set_type(PT_logical);
	regp(&finished, "finished");
	signal.assign(PA_output);
	signal.set_type(PT_analog);
	regp(&signal, "signal");
	skip.assign(PA_output);
	skip.set_type(PT_logical);
	regp(&skip, "skip");
	entities = 0;
	tracks = 0;
	animations = 0;
	started = false;
	type |= 0x200000;
	commands.init_mm(8, &game_module->mm);
}

script_entity_e::~script_entity_e()
{
	commands.remove_all();
	mem_sys_free(entity_name);
	mem_sys_free(entities);
	mem_sys_free(target_type);
	mem_sys_free(target_track);
	mem_sys_free(tracks);
	mem_sys_free(target_point);
	mem_sys_free(target_orient);
	mem_sys_free(target_time);
	mem_sys_free(ground);
	mem_sys_free(animation);
	mem_sys_free(animations);
	mem_sys_free(wait_type);
	mem_sys_free(wait_value);
	mem_sys_free(run_for);
	mem_sys_free(trigger_value);
	mem_sys_free(trigger_delay);
}

void script_entity_e::init()
{
	object_e::init();
	pending = false;
	playing = false;
	current = 0;
	start_time = 0.0f;
	command = 0;
	entities = (class_137000 **)mem_sys_alloc(entity_name_count * sizeof(class_137000 *));
	memset(entities, 0, entity_name_count * sizeof(class_137000 *));
	int i;
	for (i = 0; i < entity_name_count; i++) {
		if (entity_name[i].get_text()[0]) {
			spawn_search("s=%d?t=%d?n=%s", sid, 2, entity_name[i]);
			entities[i] = (class_137000 *)spawn_search_get();
			spawn_search_stop();
		}
	}
	tracks = (utility_track_e **)mem_sys_alloc(target_track_count * sizeof(utility_track_e *));
	memset(tracks, 0, target_track_count * sizeof(utility_track_e *));
	for (i = 0; i < target_track_count; i++) {
		if (target_track[i].get_text()[0]) {
			spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x200000, 0x80, target_track[i]);
			tracks[i] = (utility_track_e *)spawn_search_get();
			spawn_search_stop();
		}
	}
	animations = (skmod_anim_data_t **)mem_sys_alloc(animation_count * sizeof(skmod_anim_data_t *));
	for (i = 0; i < animation_count; i++) {
		if (animation[i][0])
			animations[i] = skmod_load_animation(animation[i]);
		else
			animations[i] = 0;
	}
	active.receive(sid, uid, start_active);
}

void script_entity_e::destroy()
{
	for (int i = 0; i < animation_count; i++) {
		if (animations[i])
			skmod_unload_animation(animations[i]);
	}
	if (playing) {
		game_module->letterbox_count--;
		finished.send(sid, uid, 1);
		if (letterbox)
			game_module->sub_e7d70();
	}
	mem_sys_free(animations);
	animations = 0;
	mem_sys_free(tracks);
	tracks = 0;
	mem_sys_free(entities);
	entities = 0;
	if (skipable && game_module->game->skipable_script == this)
		game_module->game->skipable_script = 0;
	entity_t::destroy();
}

void script_entity_e::handler()
{
	if ((!started || always_play) && active.changed && active.value) {
		active.changed = 0;
		started = true;
		pending = true;
	}
	if (pending) {
		spawn_search("s=%d?t=%d?Y=%d", sid, 2, 0x200);
		entity_t *camera = spawn_search_get();
		spawn_search_stop();
		if (camera) {
			start_time = command_time = get_time();
			pending = false;
			playing = true;
			game_module->letterbox_count++;
			if (letterbox)
				game_module->sub_e7d00();
			if (skipable)
				game_module->game->skipable_script = this;
		}
	}
	if (playing) {
		run_script();
		move_entities();
	}
}

void script_entity_e::sub_b40f0()
{
	pending = started = true;
	handler();
}

void script_entity_e::send_skip()
{
	if (playing)
		skip.send(sid, uid, 1);
}

void script_entity_e::run_script()
{
	vptrlist_t::node_t *node;
	for (node = commands.get_first(); node; node = node->next) {
		script_command_t *running = (script_command_t *)node->ptr;
		int index = running->index;
		if (running->finished && running->triggered && run_for[index] >= 0.0f && run_for[index] + running->start <= (float)server->loc_time) {
			if (running->anim)
				((actor_model_e *)entities[index])->anim = running->anim;
			commands.remove_pos(node);
			delete running;
		}
	}
	while (current < entity_name_count) {
		if (!entities[current] && entity_name[current].get_text()[0]) {
			spawn_search("s=%d?t=%d?n=%s", sid, 2, entity_name[current]);
			entities[current] = (class_137000 *)spawn_search_get();
			spawn_search_stop();
			if (!entities[current] && entity_name[current].get_text()[0]) {
				message("script target entity \"%s\" not found.", entity_name[current]);
				current++;
				continue;
			}
		}
		if (entities[current]) {
			for (node = commands.get_first(); node; node = node->next) {
				script_command_t *running = (script_command_t *)node->ptr;
				if (entities[running->index] == entities[current]) {
					if (run_for[running->index] < 0.0f && running->finished && running->triggered) {
						if (running->anim)
							((actor_model_e *)entities[running->index])->anim = running->anim;
						commands.remove_pos(node);
						delete running;
					} else {
						goto done;
					}
				}
			}
		}
		if (wait_type[current] == 1) {
			if ((wait_value[current] + command_time) > (float)server->loc_time)
				goto done;
		} else if (wait_type[current] == 2) {
			node = commands.get_first();
			while (node) {
				script_command_t *running = (script_command_t *)node->ptr;
				node = node->next;
				if (running->index == (int)wait_value[current])
					goto done;
			}

		} else if (wait_type[current] == 3) {
			if (!input.changed || !input.value)
				goto done;
			input.changed = 0;
		}
		command = new script_command_t;
		commands.append(command);
		command->start = command_time = (float)server->loc_time;
		command->index = current;
		if (trigger_value[current] == 0)
			command->triggered = true;
		if (entities[current] && entities[current]->type_user & 0x200)
			game_module->game->sub_e55d0(entities[current]);
		if (target_type[current] && entities[current]) {
			if (target_type[current] == 2) {
				entities[current]->mass.r_position = tracks[current]->route_point[0];
				tracks[current]->orient[0].get_ypr(&entities[current]->mass.c_rotation);
				entities[current]->set_transforms_dirty();
			} else if (target_type[current] == 1) {
				command->start_pos = entities[current]->mass.r_position;
				if (target_time[current] <= 0.0f) {
					if (ground_count > current && ground[current])
						entities[current]->vf_105(&entities[current]->mass.r_position, pointlist[target_point[current]]);
					else
						entities[current]->mass.r_position = pointlist[target_point[current]];
					entities[current]->mass.c_rotation = target_orient[current];
					command->finished = true;
				} else {
					if (ground_count > current && ground[current])
						entities[current]->vf_105(&entities[current]->mass.c_rotation, pointlist[target_point[current]]);
					else
						entities[current]->mass.c_rotation = pointlist[target_point[current]];
					entities[current]->mass.c_rotation -= entities[current]->mass.r_position;
					if (ground_count > current && ground[current])
						entities[current]->mass.c_rotation[1] = 0.0f;
					entities[current]->mass.c_rotation.rotate(target_orient[current]);
					cartes_2_ypr(&entities[current]->mass.c_rotation, entities[current]->mass.c_rotation);
				}
				entities[current]->set_transforms_dirty();
			}
		} else {
			command->finished = true;
		}
		if (entities[current]) {
			actor_model_e *model = (actor_model_e *)entities[current];
			if (!command->anim && animations[current] && model->type & 2 && model->type_user & 2) {
				if (model->anim)
					skmod_remove_anim(model->model_inst, model->anim);
				command->anim = skmod_add_animation(model->model_inst, animations[current]);
				skmod_anim_priority(model->model_inst, command->anim, 500.0);
				skmod_set_anim_parm(model->model_inst, command->anim, 3, anim_loop[current] == -1 ? loop_forever : (double)anim_loop[current]);
				skmod_set_anim_parm(model->model_inst, command->anim, 5, 1.0);
				skmod_set_anim_parm(model->model_inst, command->anim, 6, 0.0);
				skmod_set_anim_parm(model->model_inst, command->anim, 7, 1.0);
				skmod_set_anim_parm(model->model_inst, command->anim, 8, 0.0);
				skmod_set_anim_parm(model->model_inst, command->anim, 4, 1.0);
			}
			if (!entities[current]->field_a14)
				entities[current]->vf_95();
		}
		current++;
	}
done:
	if (current >= entity_name_count && commands.get_count() <= 0) {
		playing = false;
		if (skipable && game_module->game->skipable_script == this)
			game_module->game->skipable_script = 0;
		game_module->letterbox_count--;
		for (int i = 0; i < entity_name_count; i++) {
			if (entities[i] && entities[i]->field_a14)
				entities[i]->vf_96();
		}
		finished.send(sid, uid, 1);
		if (letterbox && wm_get_object(0) && wm_get_object(0)->server == server)
			game_module->sub_e7d70();
		if (always_play) {
			pending = false;
			playing = false;
			current = 0;
			start_time = 0.0f;
			command = 0;
		}
	}
}

void script_entity_e::move_entities()
{
	for (vptrlist_t::node_t *node = commands.get_first(); node; node = node->next) {
		script_command_t *running = (script_command_t *)node->ptr;
		int index = running->index;
		if (!running->finished) {
			bool skipped = false;
			if (entities[index] == (class_137000 *)game_module->sub_e70e0(server) && (entity_t *)game_module->sub_e70e0(server) == wm_get_input(0)) {
				skipped = true;
				running->finished = true;
			}
			if (target_type[index] == 1) {
				float t;
				vec3_t pos;
				if (target_time[index] > 0.0f) {
					t = ((float)server->loc_time - running->start) / target_time[index];
					if (t > 1.0f) {
						running->finished = true;
						t = 1.0f;
					}
				} else {
					t = 1.0f;
				}
				pos.lerp(running->start_pos, pointlist[target_point[index]], t);
				if (ground_count > index && ground[index])
					entities[index]->vf_105(&pos, pos);
				if (!skipped) {
					if (entities[index]->mass.physics) {
						entities[index]->set_delta(pos - entities[index]->get_world_pos());
					} else {
						entities[index]->mass.r_position = pos;
						entities[index]->set_transforms_dirty();
					}
				}
			} else if (target_type[index] == 2 && !skipped) {
				running->finished = tracks[index]->sub_b7c90(entities[index], &running->track_point, &running->track_time, &running->track_step, 0x61, &running->track_speed, 0) ? false : true;
			}
		}
		if (!running->triggered && trigger_delay[index] + running->start < get_time()) {
			running->triggered = true;
			signal.send(sid, uid, trigger_value[index]);
		}
	}
}

void script_entity_e::draw(const vec3_t &view)
{
	entity_t::draw(view);
	if (game_module->sub_e6eb0()) {
		for (int i = 1; i < pointlist_count; i++) {
			rend_set_projection_type(PM_FRUSTUM);
			rend_line_plain(0xffffffff, pointlist[i], pointlist[i - 1]);
		}
	}
}

void script_entity_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (stricmp(def->name, "pointlist") == 0) {
		if (pointlist_count == 1) {
			pointlist[index] = mass.r_position;
			pointlist[index][0] += 32.0f;
		} else if (index > 0 && index < pointlist_count - 1) {
			pointlist[index].lerp(pointlist[index - 1], pointlist[index + 1], 0.5f);
		} else {
			pointlist[index] = pointlist[index - 1];
			pointlist[index][0] += 32.0f;
		}
	}
}

int script_entity_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	return entity_base_t::edit_draw(commands, points, state, view);
}

void script_entity_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &started, 1);
}

void script_entity_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &started, 1);
}
