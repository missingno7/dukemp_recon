// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <math.h>
#include <stdlib.h>
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_asm.h"
#include "p3/p3_defs.h"
#include "game/game_types.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include "game/game_process.h"
#include "plugins/p3_inl.h"

const char *classname_actor_camera = "actor_camera";

// The console variables of the camera with their values, updated once per frame. Names ours except those of the variables.
enum camera_var_id_t {
	CAM_VSPRING, CAM_VDAMP, CAM_HSPRING, CAM_HDAMP, CAM_RSPRING, CAM_RDAMP, CAM_SPEED, CAM_ACCEL_F, CAM_ACCEL_F_2, CAM_TRANS,
	CAM_FLY_SPEED, CAM_FLY_SPIN, CAM_NEAR, CAM_FAR, CAM_FOV, CAM_VARS
};

struct camera_var_t {	// size 0xc
	cvar_t *var;	// 0x0
	float value;	// 0x4
	const char *name;	// 0x8
};

static camera_var_t camera_vars[CAM_VARS] = {
	{ 0, -1.0f, "g_cam_vspring" },
	{ 0, -1.0f, "g_cam_vdamp" },
	{ 0, -1.0f, "g_cam_hspring" },
	{ 0, -1.0f, "g_cam_hdamp" },
	{ 0, -1.0f, "g_cam_rspring" },
	{ 0, -1.0f, "g_cam_rdamp" },
	{ 0, -1.0f, "g_cam_speed" },
	{ 0, -1.0f, "g_cam_accel_f" },
	{ 0, -1.0f, "g_cam_accel_f" },
	{ 0, -1.0f, "g_cam_trans" },
	{ 0, -1.0f, "g_cam_fly_speed" },
	{ 0, -1.0f, "g_cam_fly_spin" },
	{ 0, -1.0f, "g_cam_near" },
	{ 0, -1.0f, "g_cam_far" },
	{ 0, -1.0f, "g_cam_fov" }
};

actor_camera_e::actor_camera_e()
{
	type_user |= 0x200;
	storeable_state = 0;
	field_b2c = false;
	field_b3c.init_mm(16, &field_b50);
	sub_8c2f0();
}

actor_camera_e::~actor_camera_e()
{
	while (field_b3c.get_count())
		mem_sys_free(field_b3c.remove_first());
}

void actor_camera_e::sub_8c2f0()
{
	field_b7c.set(0.0f, 0.0f, 0.0f);
	field_b88.set(0.0f, 0.0f, 0.0f);
	field_b64.set(0.0f, 0.0f, 0.0f);
	field_b70.set(0.0f, 0.0f, 0.0f);
	field_ac4.clear();
	field_a64.clear();
	field_b24 = 0.0f;
	field_b28 = 0;
	field_b34 = 0;
	field_b38 = 0;
	while (field_b3c.get_count())
		mem_sys_free(field_b3c.remove_first());
	field_b30 = 0;
}

void actor_camera_e::init()
{
	sub_8c2f0();
	object_e::init();
}

void actor_camera_e::vf_97(entity_proc_t *new_server)
{
	class_137000::vf_97(new_server);
	vptrlist_t::node_t *prev;
	for (vptrlist_t::node_t *node = field_b3c.get_last(); node; node = prev) {
		camera_shot_t *shot = (camera_shot_t *)field_b3c.get_ptr(node);
		prev = field_b3c.get_prev(node);
		field_b3c.remove_pos(node);
		mem_sys_free(shot);
	}
	sub_8c2f0();
}

void actor_camera_e::vf_110()
{
	int i;
	for (i = 0; i < CAM_VARS; i++) {
		if (!camera_vars[i].var)
			camera_vars[i].var = cvar_get(camera_vars[i].name);
	}
	for (i = 0; i < CAM_VARS; i++) {
		if (camera_vars[i].var && (camera_vars[i].var->changed || camera_vars[i].value <= -1.0f)) {
			camera_vars[i].value = (float)atof(camera_vars[i].var->value);
			camera_vars[i].var->changed = false;
		}
	}
}

void actor_camera_e::build_camera_matrices(matrix_t *matrix, matrix_t *inverse)
{
	axial_t axial;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t rot(0.0f, 0.0f, 0.0f);
	vec3_t shake(0.0f, 0.0f, 0.0f);
	tmatcher_t match;	// not used; its constructor and destructor are in the original
	map_settings_e *settings = game_module->sub_e7020(server);
	axial.unify();
	update_transforms();
	float near_clip, far_clip, fov;
	rend_projection_get(&near_clip, &far_clip, &fov);
	if (camera_vars[CAM_NEAR].value != near_clip || camera_vars[CAM_FAR].value != far_clip || camera_vars[CAM_FOV].value != fov)
		rend_projection_change(camera_vars[CAM_NEAR].value, camera_vars[CAM_FAR].value, camera_vars[CAM_FOV].value);
	if (settings) {
		int clip = settings->far_clip;
		if (clip != -1)
			rend_projection_change(camera_vars[CAM_NEAR].value, (float)clip, camera_vars[CAM_FOV].value);
	}
	game_module->sub_e8fc0(server, &pos, &rot, &shake);
	vec3_t origin;
	origin = pos + get_world_pos();
	axial.translate(origin);
	axial.rotate(vec3_t(0.0f, field_b24 * 5.0f, 0.0f));
	axial.rotate(rot + mass.c_rotation);
	axial.rotate(shake);
	*matrix = axial.matrix;
	*inverse = axial.inverse;
}

void actor_camera_e::process_input(int input)
{
	if (input >= 0) {
		game_base_proc_t *game = game_module->game;
		float dt = sys_get_timedelta(&game->timer);
		vec3_t delta(0.0f, 0.0f, 0.0f);
		delta[0] += inp_impulse_value(0x66, input);
		delta[0] -= inp_impulse_value(0x65, input);
		delta[1] += inp_impulse_value(0x6f, input);
		delta[1] -= inp_impulse_value(0x70, input);
		delta[2] += inp_impulse_value(0x67, input);
		delta[2] -= inp_impulse_value(0x68, input);
		delta *= camera_vars[CAM_FLY_SPEED].value * dt;
		mass.axial.matrix.mult_vector(&delta);
		mass.r_position += delta;
		vec3_t turn(inp_impulse_value(0xcc, input) - inp_impulse_value(0xcb, input), inp_impulse_value(0xc9, input) - inp_impulse_value(0xca, input), 0.0f);
		mass.c_rotation += turn;
		set_transforms_dirty();
	}
}

void actor_camera_e::vf_95()
{
	class_137000::vf_95();
}

void actor_camera_e::vf_96()
{
	class_137000::vf_96();
	sub_8cc80(field_b34);
}

void actor_camera_e::c_handler()
{
	float dt = (float)server->loc_tdelta;
	class_137000::c_handler();
	vf_110();
	if (!field_a14 && field_b34 && field_b34 != this) {
		camera_shot_t shot;
		shot = field_a64;
		shot.field_21 = false;
		field_b34->vf_99(&shot);
		if (shot.field_20 && field_b38) {
			field_a64.duration = shot.duration;
			sub_8cbb0(&field_a64);
		}
		field_a64 = shot;
		field_a64.field_20 = false;
		field_a64.field_28 = false;
		if (field_a64.field_21)
			field_b38 = 0;
		if (field_a64.position.length_squared() > 0.001f && field_ac4.position.length_squared() > 0.001f) {
			field_a64.impulse = field_a64.position - field_ac4.position;
			field_a64.impulse /= dt;
		}
		if (field_a64.rotation.length_squared() > 0.001f && field_ac4.rotation.length_squared() > 0.001f) {
			field_a64.rotation_impulse = field_a64.rotation - field_ac4.rotation;
			field_a64.rotation_impulse /= dt;
		}
		vf_107();
		vf_108();
		vf_109();
	}
	field_ac4 = field_a64;
	field_b38 = field_b34;
	set_transforms_dirty();
}

void actor_camera_e::sub_8cbb0(camera_shot_t *new_shot)
{
	camera_shot_t *last = 0;
	if (field_b3c.get_first())
		last = (camera_shot_t *)field_b3c.get_ptr(field_b3c.get_first());
	camera_shot_t *shot = (camera_shot_t *)mem_sys_alloc(sizeof(camera_shot_t));
	memset(shot, 0, sizeof(camera_shot_t));
	if (field_b3c.get_count() == 0)
		field_b3c.append(shot);
	else
		field_b3c.insert(field_b3c.get_first(), shot);
	memcpy(shot, new_shot, sizeof(camera_shot_t));
	shot->start = (float)server->loc_time;
	if (last) {
		shot->impulse += last->velocity;
		shot->rotation_impulse += last->rotation_velocity;
	}
}

void actor_camera_e::sub_8cc80(class_137000 *target)
{
	sub_8c2f0();
	sub_8d590(target);
}

// Impulse after dt; stops at zero. Name ours.
#define SLOW_DOWN(v, a, b) \
	a = v; \
	a.negate(); \
	a.normalize(); \
	b = v + a * friction * dt; \
	if ((b - v).length() > v.length()) \
		v.reset(); \
	else \
		v = b;

// Runs the queued camera moves: every move blends from the one before it.
void actor_camera_e::vf_107()
{
	float dt = (float)server->loc_tdelta;
	float now = (float)server->loc_time;
	float friction = camera_vars[CAM_SPEED].value;
	vptrlist_t::node_t *pos = field_b3c.get_last();
	while (pos) {
		camera_shot_t *shot = (camera_shot_t *)field_b3c.get_ptr(pos);
		if (now - shot->start > shot->duration) {
			vptrlist_t::node_t *prev = field_b3c.get_prev(pos);
			field_b3c.remove_pos(pos);
			mem_sys_free(shot);
			pos = prev;
		} else
			pos = field_b3c.get_prev(pos);
	}
	camera_shot_t *shot = 0;
	for (pos = field_b3c.get_first(); pos; pos = field_b3c.get_next(pos)) {
		camera_shot_t *last = shot;
		shot = (camera_shot_t *)field_b3c.get_ptr(pos);
		double elapsed = now - shot->start;
		double t = 1.0;
		if (elapsed <= shot->duration)
			t = 1.0 - (cos(elapsed / shot->duration * 3.14159265f) + 1.0) * 0.5;
		vec3_t v[3];
		SLOW_DOWN(shot->impulse, v[0], v[1])
		SLOW_DOWN(shot->rotation_impulse, v[0], v[1])
		v[0] = shot->rotation;
		v[1] = shot->position;
		if (!last) {
			v[0].lerp(shot->rotation, field_a64.rotation, (float)t);
			v[1].lerp(shot->position, field_a64.position, (float)t);
		} else {
			v[0].lerp(shot->rotation, last->rotation, (float)t);
			v[1].lerp(shot->position, last->position, (float)t);
		}
		v[0] += shot->rotation_impulse * dt;
		v[1] += shot->impulse * dt;
		shot->rotation_velocity = (v[0] - shot->rotation) / dt;
		shot->velocity = (v[1] - shot->position) / dt;
		shot->rotation = v[0];
		shot->position = v[1];
	}
	pos = field_b3c.get_last();
	if (pos)
		field_a64 = *(camera_shot_t *)field_b3c.get_ptr(pos);
}

void actor_camera_e::vf_108()
{
	float dt = (float)server->loc_tdelta;
	if (field_b30 <= 3)
		field_b30++;
	if (field_b34 != field_b38) {
		field_b7c.set(0.0f, 0.0f, 0.0f);
		mass.r_position = field_a64.position;
		return;
	}
	float min_v = field_a64.field_1c + 0.001f;
	float min_h = field_a64.field_18 + 0.001f;
	vec3_t vert = mass.r_position;
	vec3_t horz = mass.r_position;
	game_module->sub_e8ab0(&horz, mass.r_position, field_a64.position, field_ac4.position, camera_vars[CAM_HSPRING].value, camera_vars[CAM_HDAMP].value, min_h, dt);
	game_module->sub_e8ab0(&vert, mass.r_position, field_a64.position, field_ac4.position, camera_vars[CAM_VSPRING].value, camera_vars[CAM_VDAMP].value, min_v, dt);
	mass.r_position[0] = horz[0];
	mass.r_position[2] = horz[2];
	mass.r_position[1] = vert[1];
}

// Two forms of the conversions, existence inferred: the inline sites that the budget of 0x8d3b0 needs. Names ours.
inline void to_cartes(vec3_t *r, const vec3_t &v) { ypr_2_cartes(r, v); }

inline void to_ypr(vec3_t *r, const vec3_t &v) { cartes_2_ypr(r, v); }

void actor_camera_e::vf_109()
{
	vec3_t dir;
	float dt = (float)server->loc_tdelta;
	if (field_b34 != field_b38) {
		field_b88.reset();
		dir = field_a64.rotation - mass.r_position;
		dir.normalize();
		if (dir.length_squared() < 0.0001f)
			mass.c_rotation.reset();
		else
			to_ypr(&mass.c_rotation, dir);
		return;
	}
	vec3_t target;
	target = field_a64.rotation - field_a64.position;
	vec3_normalize(&target);
	vec3_t old_dir;
	old_dir = field_ac4.rotation - field_ac4.position;
	old_dir.normalize();
	to_cartes(&mass.c_rotation, mass.c_rotation);
	game_module->sub_e8ab0(&mass.c_rotation, mass.c_rotation, target, old_dir, camera_vars[CAM_RSPRING].value, camera_vars[CAM_RDAMP].value, 0.001f, dt);
	to_ypr(&mass.c_rotation, mass.c_rotation);
}

class_137000 *actor_camera_e::sub_8d590(class_137000 *target)
{
	class_137000 *previous = field_b34;
	sub_8d5c0(previous);
	field_b34 = target;
	return previous;
}

void actor_camera_e::sub_8d5c0(class_137000 *target)
{
	if (field_b34 == target) {
		field_b34 = 0;
	}
}

void actor_camera_e::draw(const vec3_t &camera)
{
	if (!field_b2c) {
		const char *shaders[] = {
			"shaders/effects/pbe.shd",
			"shaders/effects/flame.shd",
			"shaders/effects/fire.shd",
			"shaders/particles/explo.shd",
			"shaders/effects/arrow.shd",
			"shaders/effects/arrow_ground.shd",
			0
		};
		const char **name = shaders;
		sprite_t sprite;
		sprite.color = 0xffffffff;
		sprite.size = 1.0f;
		sprite.rotation = 0.0f;
		sprite.uv0.set(0.0f, 0.0f);
		sprite.uv1.set(1.0f, 1.0f);
		rend_camera_inverse()->mult_point(&sprite.pos, vec3_t(0.0f, 0.0f, -100.0f));
		for (; *name; name++) {
			c_item_t *shader = mm_precache(*name);
			if (shader) {
				rend_sprite(shader, vec3_t(0.0f, 0.0f, 0.0f), 255.0f, 1, &sprite, 0.0001f, 0.0001f, false, -1.0f);
				ci_dec_refs(shader);
			}
		}
		field_b2c = true;
	}
}
