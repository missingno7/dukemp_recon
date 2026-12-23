// Names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/security_camera_e.h"
#include "p3/if_rend.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/game_process.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *classname_security_camera = "security_camera";

static bool def_manual_release = true;
static const char *def_overlay_script = "ui/scripts/scr_securitycam.sc";
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static vec3_t def_follow_offset(0.0f, 0.0f, 0.0f);
static float def_time_out = 0.0f;
static bool def_no_control = false;
static bool def_overlay = false;
static bool def_overlay_any_key = false;
static bool def_start_active = false;

evalue_def_t security_camera_e::evd_rotation = { &object_e::evd_useable, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(security_camera_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t security_camera_e::evd_time_out = { &security_camera_e::evd_rotation, "time_out", 0, &def_time_out, ET_REAL, 0x0, 4, -1, offsetof(security_camera_e, time_out), -1, -1, 0, ME_REAL, 0 };
evalue_def_t security_camera_e::evd_start_active = { &security_camera_e::evd_time_out, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_no_control = { &security_camera_e::evd_start_active, "no_control", 0, &def_no_control, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, no_control), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_manual_release = { &security_camera_e::evd_no_control, "manual_release", 0, &def_manual_release, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, manual_release), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay = { &security_camera_e::evd_manual_release, "overlay", 0, &def_overlay, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, overlay), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay_any_key = { &security_camera_e::evd_overlay, "overlay_any_key", 0, &def_overlay_any_key, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, overlay_any_key), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay_script = { &security_camera_e::evd_overlay_any_key, "overlay_script", 0, def_overlay_script, ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(security_camera_e, overlay_script), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t security_camera_e::evd_follow = { &security_camera_e::evd_overlay_script, "follow", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(security_camera_e, follow), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t security_camera_e::evd_follow_offset = { &security_camera_e::evd_follow, "follow_offset", 0, &def_follow_offset, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(security_camera_e, follow_offset), -1, -1, 0, ME_POINT, 0 };

security_camera_e::security_camera_e()
{
	active.assign((pin_assign_t)1);
	active.set_type((pin_type_t)0);
	regp(&active, "active");
	any_key.assign((pin_assign_t)2);
	any_key.set_type((pin_type_t)0);
	regp(&any_key, "any_key");
	mass.c_rotation = def_rotation;
	time_out = def_time_out;
	no_control = def_no_control;
	manual_release = def_manual_release;
	start_active = def_start_active;
	overlay = def_overlay;
	overlay_any_key = def_overlay_any_key;
	overlay_script.set(def_overlay_script);
	follow.set("");
	follow_offset = def_follow_offset;
	camera_target.set(0.0f, 0.0f, 0.0f);
	camera_pos.set(0.0f, 0.0f, 0.0f);
	have_pre_draw = true;
	release_time = 0.0f;
	any_key.value = 1;
}

security_camera_e::~security_camera_e()
{
}

void security_camera_e::init()
{
	class_137000::init();
	(&active)->receive(sid, uid, start_active);
	if (overlay) {
		show_overlay(true, false);
		show_overlay(false, false);
	}
}

void security_camera_e::destroy()
{
	if (overlay) {
		show_overlay(false, false);
	}
	class_137000::destroy();
}

void security_camera_e::show_overlay(bool show, bool switch_view)
{
	char command[1024];
	char path[64];
	const char *handler = "ui_handler_default";
	const char *flags = "s:l:f:b";
	strcpy(path, overlay_script.get_text());
	_strrev(path);
	char *slash = strchr(path, '/');
	if (slash)
		*slash = 0;
	_strrev(path);
	if (show) {
		if (overlay_any_key) {
			handler = "ui_hdl_security_cam";
			flags = "s:l:f:b:k";
		}
		sprintf(command, "ui %s %s:securitycam:%s %s", flags, path, handler, overlay_script.get_text());
		cmd_execute(command);
	} else {
		sprintf(command, "ui h %s:securitycam", path);
		cmd_execute(command);
	}
	if (switch_view) {
		ui_window_e *view = ui_wget("screen", "game_view", 0);
		if (view) {
			if (show)
				ui_whide(view);
			else
				ui_wshow(view, 0);
		}
	}
}

void security_camera_e::follow_target(entity_t *target, bool snap)
{
	vec3_t to;
	to = ((object_e *)target)->get_world_pos() + follow_offset;
	vec3_t from = get_world_pos();
	if ((target->type & 2) && (target->type_user & 0x10)) {
		camera_shot_t shot;
		((class_137378 *)target)->vf_99(&shot);
		from = from - shot.rotation;
		to = shot.rotation;
		from *= ((class_137378 *)target)->field_b50;
		from += shot.rotation;
	}
	if (snap) {
		camera_target = to;
		camera_pos = from;
		old_target = to;
		old_pos = from;
	} else {
		game_module->sub_e8ab0(&camera_target, camera_target, to, old_target, 4.0f, 0.1f, 25.0f, server->loc_tdelta);
		game_module->sub_e8ab0(&camera_pos, camera_pos, from, old_pos, 4.0f, 0.1f, 25.0f, server->loc_tdelta);
	}
}

void security_camera_e::process_input(int index)
{
	if (index < 0)
		return;
	game_base_proc_t *game = game_module->game;
	float delta = sys_get_timedelta(&game->timer);
	vec3_t move(0.0f, 0.0f, 0.0f);
	move[2] += inp_impulse_value(0x67, index);
	move[2] -= inp_impulse_value(0x68, index);
	move[0] += inp_impulse_value(0x66, index);
	move[0] -= inp_impulse_value(0x65, index);
	move *= v_atof(cvar_get("g_cam_fly_speed")->value) * delta;
	mult_vector_matrix(&move, &move, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
	mass.r_position += move;
	mass.c_rotation += vec3_t(inp_impulse_value(0xcc, index) - inp_impulse_value(0xcb, index), inp_impulse_value(0xc9, index) - inp_impulse_value(0xca, index), 0.0f);
	set_transforms_dirty();
}

void security_camera_e::build_camera_matrices(matrix_t *matrix, matrix_t *inverse)
{
	vec3_t shake_pos(0.0f, 0.0f, 0.0f);
	vec3_t shake_rotation(0.0f, 0.0f, 0.0f);
	vec3_t shake_roll(0.0f, 0.0f, 0.0f);
	axial_t axial;
	map_settings_e *settings = game_module->sub_e7020(server);
	update_transforms();
	vec3_t rotation;
	rotation = camera_target - camera_pos;
	cartes_2_ypr(&rotation, rotation);
	game_module->sub_e8fc0(server, &shake_pos, &shake_rotation, &shake_roll);
	float z_near, z_far, fov;
	rend_projection_get(&z_near, &z_far, &fov);
	if (atof(cvar_get("g_cam_near")->value) != z_near || atof(cvar_get("g_cam_far")->value) != z_far || atof(cvar_get("g_cam_fov")->value) != fov)
		rend_projection_change(atof(cvar_get("g_cam_near")->value), atof(cvar_get("g_cam_far")->value), atof(cvar_get("g_cam_fov")->value));
	if (settings && settings->far_clip != -1) {
		rend_projection_get(&z_near, &z_far, &fov);
		rend_projection_change(z_near, settings->far_clip, fov);
	}
	axial.unify();
	axial.translate(shake_pos + camera_pos);
	axial.rotate(rotation + shake_rotation);
	axial.rotate(shake_roll);
	*matrix = axial.matrix;
	*inverse = axial.inverse;
}

void security_camera_e::system()
{
	actor_player_e *player = game_module->sub_e7060(0);
	entity_t::system();
	update_transforms();
	if (overlay && overlay_any_key && active.value && !any_key.value && !ui_wget("securitycam", 0, 1))
		any_key.send(sid, uid, 1);
	if (active.changed && player) {
		active.reset();
		if (active.value) {
			game_module->game->sub_e55d0(this);
			any_key.value = 0;
			if (time_out > 0.0f)
				release_time = get_time() + time_out;
			if (no_control) {
				player->sub_77800(true);
				player->sub_77610(1);
				player->sub_775d0(0);
			}
			if (overlay)
				show_overlay(true, true);
			camera_pos = get_world_pos();
			ypr_2_cartes(&camera_target, mass.c_rotation);
			camera_target += camera_pos;
			if (follow.get_length() > 0) {
				spawn_search("s=%d?t=%d?n=%s", sid, 1, follow.get_text());
				entity_t *target = spawn_search_get();
				if (target)
					follow_target(target, false);
				spawn_search_stop();
			}
		} else {
			if (wm_get_object(0) == this) {
				game_base_proc_t *game = game_module->game;
				game->sub_e55d0(game_module->sub_e70e0(0));
				if (no_control && !player->field_a14)
					player->sub_775d0(3);
			}
			if (overlay)
				show_overlay(false, true);
		}
	}
}

void security_camera_e::c_handler()
{
	actor_player_e *player = game_module->sub_e7060(0);	// not used, but the call is in the original
	bool moved = false;
	class_137000::c_handler();
	if (wm_get_object(0) != this)
		return;
	if (last_position[0] != get_world_pos()[0] || last_position[1] != get_world_pos()[1] || last_position[2] != get_world_pos()[2]) {
		camera_pos = get_world_pos();
		ypr_2_cartes(&camera_target, mass.c_rotation);
		camera_target += camera_pos;
		moved = true;
	}
	if (follow.get_length() > 0) {
		spawn_search("s=%d?t=%d?n=%s", sid, 1, follow.get_text());
		entity_t *target = spawn_search_get();
		if (target)
			follow_target(target, moved);
		spawn_search_stop();
	}
	if (manual_release && active.value) {
		actor_player_e *user = game_module->sub_e7060(0);
		if (user && user->field_e00)
			active.send(sid, uid, 0);
	}
	if (active.value && time_out > 0.0f && get_time() >= release_time)
		active.send(sid, uid, 0);
	last_position = get_world_pos();
}

void security_camera_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &active.value, 4);
}

void security_camera_e::restore_user_state(void *file)
{
	unsigned long was_active = active.value;
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &active.value, 4);
	if (active.value != was_active) {
		active.changed = 1;
	}
}
