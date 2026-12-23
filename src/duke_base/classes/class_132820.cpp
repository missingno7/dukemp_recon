// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_132820.h"
#include "p3/if_ci.h"
#include <float.h>
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/class_130c50.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "p3/p3_system.h"

#define PACK_COLOR(r, g, b, a) (((((((a) << 8) | (r)) << 8) | (g)) << 8) | (b))	// name ours

static pickup_desc_t pickup_descs[32];	// models and skins of all kinds seen so far

class_132820::class_132820()
{
	type_user |= 0x1000;
	sprintf(name, "powerup");
	if (!pickup_descs[0].check)
		memset(pickup_descs, 0, sizeof(pickup_descs));
	mass.stop_matcher.reset_rules(false);
	mass.stop_matcher.accept_superset(0x100, 0, true);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.coll_matcher.reset_rules(false);
	mass.coll_matcher.accept_superset(0x100, 0, true);
	mass.coll_matcher.accept_superset(2, 0x100, true);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20, false);
	mass.stop_imatcher.accept_superset(0x100, 0, true);
	vf_98(vec3_t(16.0f, 16.0f, 16.0f));
	mass.rotation_velocity = vec3_t(0.0f, 150.0f, 0.0f);
	fade_stretch = 0;
	fade_glow = 0;
	fade_alpha = 0;
	animated = 0;
	mass.steady = true;
	stays = 0;
	fade_start = 0.0f;
	glow_shader = 0;
	respawn_shader = 0;
	respawn_fade_sound = 0;
	respawn_sound = 0;
	active_pin.assign((pin_assign_t)2);
	active_pin.set_type((pin_type_t)0);
	regp(&active_pin, "is_active");
	picked_up_pin.assign((pin_assign_t)2);
	picked_up_pin.set_type((pin_type_t)0);
	regp(&picked_up_pin, "picked_up");
	respawned_pin.assign((pin_assign_t)2);
	respawned_pin.set_type((pin_type_t)0);
	regp(&respawned_pin, "respawned");
	motes = (respawn_mote_t *)mem_sys_alloc(NUM_RESPAWN_MOTES * sizeof(respawn_mote_t));
	mote_sprites = (sprite_t *)mem_sys_alloc(NUM_RESPAWN_MOTES * sizeof(sprite_t));
	for (int i = 0; i < NUM_RESPAWN_MOTES; i++)
		motes[i].sprite = &mote_sprites[i];
	respawn_state = 0;
	pick_up_time = 0.0f;
	model_animation = 0;
	s_role = NET_authority;
	c_role = NET_simulated;
	field_b1c = false;
	kill_countdown = -1;
}

const char *class_132820::get_model_name()
{
	return "";
}

unsigned long class_132820::get_edit_color()
{
	return 0xffc000c0;
}

class_132820::~class_132820()
{
	mem_sys_free(motes);
	mem_sys_free(mote_sprites);
}

static const double FOREVER = FLT_MAX;	// name ours; an object in the read-only data of the original

void class_132820::init()
{
	pickup_desc_t *v1 = get_desc();
	class_137378::init();
	if (v1) {
		set_model_skin(v1->model, v1->skin);
		if (model_inst && v1->animation[0] && animated) {
			model_animation = skmod_load_animation(v1->animation);
			if (model_animation) {
				skmod_anim_t *v2 = skmod_add_animation(model_inst, model_animation);
				if (v2) {
					skmod_set_anim_parm(model_inst, v2, 3, FOREVER);
					skmod_release_anim(model_inst, v2);
				}
			}
		}
	}
	picked_up_pin.send(sid, uid, 0);
	respawn_shader = mm_precache("shaders/particles/pwrup_respawn.shd");
	respawn_fade_sound = snd_new("sounds/e01/powerups/respawn_fade.ogg", 1, server);
	respawn_sound = snd_new("sounds/e01/powerups/respawn.ogg", 1, server);
	if (model_inst)
		appear();
	else
		disappear();
}

void class_132820::destroy()
{
	get_desc();
	class_137378::destroy();
	if (glow_shader) {
		ci_dec_refs(glow_shader);
	}
	if (respawn_shader) {
		ci_dec_refs(respawn_shader);
	}
	if (respawn_fade_sound) {
		snd_delete(respawn_fade_sound);
	}
	if (respawn_sound) {
		snd_delete(respawn_sound);
	}
	if (model_animation) {
		skmod_unload_animation(model_animation);
	}
}

pickup_desc_t *class_132820::get_desc()
{
	pickup_desc_t *desc = pickup_descs;
	const char *model = get_model_name();
	unsigned char check = game_module->sub_e7720(model);
	while (desc->model[0]) {
		if (desc->check == check && strcmp(desc->name, model) == 0)
			return desc;
		desc++;
	}
	v_strncpy(desc->name, model, sizeof(desc->name));
	desc->check = check;
	set_desc(desc);
	return desc;
}

void class_132820::set_desc(pickup_desc_t *desc)
{
	const char *model = get_model_name();
	sprintf(desc->model, "models/e01/powerups/%s.grn", model);
	sprintf(desc->animation, "models/e01/powerups/%s_anim.grn", model);
	sprintf(desc->skin, "models/e01/powerups/%s.shd", model);
}

void class_132820::c_handler()
{
	run_respawn();
	if (mass.physics && !gravity_disabled && mass.position_velocity[1] < 0.0f) {
		tmatcher_t matcher;
		vec3_t from;
		vec3_t to;
		from = mass.r_position;
		float dy = (float)server->loc_tdelta * mass.position_velocity[1];
		dy -= mass.dimensions[1];
		dy -= 16.0f;
		to = from + vec3_t(0.0f, dy, 0.0f);
		matcher.reset_rules(false);
		matcher.accept_superset(0x100, 0, true);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		colldesc_t *hit = phys_ray_test(server, from, to, &matcher, &matcher);
		if (hit) {
			mass.r_position[1] = hit->local_pos[1] + mass.dimensions[1] + 16.0f;
			set_transforms_dirty();
			mass.position_velocity = vec3_t(0.0f, 0.0f, 0.0f);
			gravity_disabled = true;
			mass.steady = true;
		}
	}
	if (fade_start > 0.0f) {
		double t = (float)server->loc_time - fade_start;
		if (t >= 0.5) {
			disappear();
		} else if (t < 0.2) {
			double f = t * 5.0;
			unsigned char c = (unsigned char)(f * 255.0);
			glow.color = PACK_COLOR(c, c, c, 0xffffffff);
		} else {
			double f = (t - 0.2) * (1.0 / 0.3);
			unsigned char c = (unsigned char)(255.0 - f * 255.0);
			glow.color = PACK_COLOR(c, c, c, 0xffffffff);
			if (fade_stretch)
				model_scale[1] = f * 0.8 + 1.0;
			if (fade_alpha)
				set_alpha(c);
			glow_scale = 1.0 - f * 0.8;
		}
	}
	if (kill_countdown > -1 && kill_countdown-- <= 0 && !replicated)
		srv_kill(server, this);
}

void class_132820::touch(colldesc_t *a1)
{
	if ((a1->entity->type & 2) && (a1->entity->type_user & 0x100))
		pick_up((actor_player_e *)a1->entity);
}

int class_132820::pick_up(actor_player_e *player)
{
	pickup_desc_t *desc = get_desc();
	pick_up_time = server->loc_time;
	mass.physics = 0;
	if (!picked_up_pin.value)
		picked_up_pin.send(sid, uid, 1);
	if (!fade_stretch && !fade_glow && !fade_alpha) {
		disappear();
		return 1;
	}
	if (fade_start == 0.0f)
		fade_start = server->loc_time;
	return 0;
}

void class_132820::appear()
{
	pick_up_time = 0.0f;
	mass.physics = 1;
	mass.coll_matcher.accept_superset(2, 0x100, true);
	draw_enabled = true;
	active_pin.send(sid, uid, 1);
	picked_up_pin.send(sid, uid, 0);
	fade_start = 0.0f;
	glow_scale = 1.0f;
	glow.pos = vec3_t(0.0f, 0.0f, 0.0f);
	glow.rotation = 0.0f;
	glow.color = 0xff000000;
	glow.size = 0.5f;
	glow.uv0 = vec2_t(0.0f, 0.0f);
	glow.uv1 = vec2_t(1.0f, 1.0f);
}

void class_132820::disappear()
{
	fade_start = 0.0f;
	mass.physics = 0;
	mass.coll_matcher.reset_rules(false);
	draw_enabled = false;
	active_pin.send(sid, uid, 0);
	if (!stays) {
		kill_countdown = 1;
	}
}

int class_132820::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int n = 0;
	int nv = 0;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &n, points, &nv, get_edit_color());
	return n;
}

void class_132820::store_user_state(void *file)
{
	int version = 1;
	class_137378::store_user_state(file);
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &mass.physics, sizeof(mass.physics));
	float elapsed = pick_up_time;
	if (elapsed > 0.0f)
		elapsed = (float)server->loc_time - pick_up_time;
	vfs_write(file, &elapsed, sizeof(elapsed));
}

void class_132820::restore_user_state(void *file)
{
	int version;
	class_137378::restore_user_state(file);
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &mass.physics, sizeof(mass.physics));
	vfs_read(file, &pick_up_time, sizeof(pick_up_time));
	if (pick_up_time > 0.0f)
		pick_up_time = (float)server->loc_time - pick_up_time;
	if (!mass.physics)
		disappear();
}

void class_132820::start_respawn()
{
	for (int i = 0; i < NUM_RESPAWN_MOTES; i++) {
		if (i < NUM_RESPAWN_MOTES * 0.5f)
			motes[i].sprite->pos = vec3_t(0.0f, (float)(rand() % 20 + 30), (float)(rand() % 20));
		else
			motes[i].sprite->pos = vec3_t(0.0f, -(float)(rand() % 20 + 30), (float)(rand() % 20));
		motes[i].sprite->pos.rotate_yaw_rad(DEG2RAD((float)(rand() % 360)));
		motes[i].sprite->rotation = (float)(rand() % 360);
		motes[i].sprite->size = (rand() % 5) * 0.01f + 0.03f;
		motes[i].sprite->color = 0;
		motes[i].fade = 1.0f;
		motes[i].sprite->uv0 = vec2_t(0.0f, 0.0f);
		motes[i].sprite->uv1 = vec2_t(1.0f, 1.0f);
	}
	respawn_state = 1;
	if (respawn_fade_sound) {
		snd_position(respawn_fade_sound, get_world_pos());
		snd_play(respawn_fade_sound);
	}
	respawned_pin.send(sid, uid, 1);
}

void class_132820::run_respawn()
{
	float dt = get_tdelta();
	bool done = true;
	int i;
	switch (respawn_state) {
	case 1:
		for (i = 0; i < NUM_RESPAWN_MOTES; i++) {
			vec3_t pos;
			pos = motes[i].sprite->pos;
			if (i < NUM_RESPAWN_MOTES * 0.5f) {
				pos[1] -= dt * 30.0f;
				pos.rotate_yaw(dt * -400.0f);
			} else {
				pos[1] += dt * 30.0f;
				pos.rotate_yaw(dt * 400.0f);
			}
			motes[i].fade = V_MAX(0.0f, motes[i].fade - dt);
			unsigned char c = (unsigned char)((1.0f - motes[i].fade) * 255.0f);
			if (c < 255)
				done = false;
			motes[i].sprite->pos = pos;
			motes[i].sprite->color = PACK_COLOR(c, c, c, c);
		}
		if (done) {
			for (i = 0; i < NUM_RESPAWN_MOTES; i++)
				motes[i].fade = 1.0f;
			respawn_state = 2;
			if (respawn_sound) {
				snd_position(respawn_sound, get_world_pos());
				snd_play(respawn_sound);
			}
		}
		break;
	case 2:
		for (i = 0; i < NUM_RESPAWN_MOTES; i++) {
			unsigned char c = (unsigned char)(motes[i].fade * 255.0f);
			motes[i].fade = V_MAX(0.0f, motes[i].fade - dt * 0.75f);
			motes[i].sprite->color = PACK_COLOR(c, c, c, c);
			if (c > 0)
				done = false;
		}
		if (done)
			respawn_state = 0;
		break;
	}
}

void class_132820::draw(const vec3_t &a1)
{
	vec3_t origin(0.0f, 0.0f, 0.0f);
	class_137378::draw(a1);
	update_transforms();
	rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
	if (fade_glow && fade_start > 0.0f && glow_shader)
		rend_sprite(glow_shader, origin, 255.0f, 1, &glow, 1.0f, glow_scale, false, -1.0f);
	if (respawn_state > 0 && respawn_shader)
		rend_sprite(respawn_shader, origin, 255.0f, NUM_RESPAWN_MOTES, mote_sprites, 1.0f, 1.0f, false, -1.0f);
	rend_pop();
}

void class_132820::set_alpha(unsigned char alpha)
{
	if (model_inst) {
		unsigned long color = (alpha << 24) | 0xffffff;
		int n = skmod_get_part_count(model_inst);
		for (int i = 0; i < n; i++)
			skmod_set_color(model_inst, i, color);
	}
}

void class_132820::precache_weapon(const char *script)
{
	entity_t *entity = game_module->sub_e90e0(server, script, "powerup-precache");
	if (entity) {
		if ((entity->type & 2) && (entity->type_user & 0x800))
			((class_130c50 *)entity)->vf_128();
		srv_kill(server, entity);
	}
}
